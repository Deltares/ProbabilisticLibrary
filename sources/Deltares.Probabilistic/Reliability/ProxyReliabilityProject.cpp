// Copyright (C) Stichting Deltares. All rights reserved.
//
// This file is part of the Probabilistic Library.
//
// The Probabilistic Library is free software: you can redistribute it and/or modify
// it under the terms of the GNU Lesser General Public License as published by
// the Free Software Foundation, either version 3 of the License, or
// (at your option) any later version.
//
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
// GNU Lesser General Public License for more details.
//
// You should have received a copy of the GNU Lesser General Public License
// along with this program. If not, see <http://www.gnu.org/licenses/>.
//
// All names, logos, and references to "Deltares" are registered trademarks of
// Stichting Deltares and remain full property of Stichting Deltares at all times.
// All rights reserved.
//
#include "ProxyReliabilityProject.h"

#include <cmath>

#include "../Proxies/ProxyModel.h"
#include "../Utils/ProbabilisticLibraryException.h"

namespace Deltares::Reliability
{
    void ProxyReliabilityProject::invokeProxyCallback(const std::function<void()>& callback)
    {
        callback();
        if (callbackFailed)
        {
            throw ProbabilisticLibraryException("External proxy callback failed.");
        }
    }

    void ProxyReliabilityProject::calculateExternalDesignPoint()
    {
        lowDesignPoint.reset();
        highDesignPoint.reset();
        uncertaintyOffset = 0;
        invokeProxyCallback(setUncertaintyOffset);
        reliabilityProject->model->clearRepository();
        reliabilityProject->run();
        modelRuns += reliabilityProject->modelRuns;
        designPoint = reliabilityProject->designPoint;
        invokeProxyCallback(checkDesignPoint);

        if (proxySettings->CalculateUncertainty && designPoint)
        {
            uncertaintyOffset = Statistics::StandardNormal::getUFromP(proxySettings->UncertaintyBand);
            invokeProxyCallback(setUncertaintyOffset);
            reliabilityProject->model->clearRepository();
            reliabilityProject->run();
            modelRuns += reliabilityProject->modelRuns;
            lowDesignPoint = reliabilityProject->designPoint;

            uncertaintyOffset = -uncertaintyOffset;
            invokeProxyCallback(setUncertaintyOffset);
            reliabilityProject->model->clearRepository();
            reliabilityProject->run();
            modelRuns += reliabilityProject->modelRuns;
            highDesignPoint = reliabilityProject->designPoint;

            for (size_t i = 0; i < designPoint->ReliabilityResults.size(); ++i)
            {
                if (lowDesignPoint && i < lowDesignPoint->ReliabilityResults.size())
                {
                    designPoint->ReliabilityResults[i]->LowReliability = lowDesignPoint->ReliabilityResults[i]->Reliability;
                }
                if (highDesignPoint && i < highDesignPoint->ReliabilityResults.size())
                {
                    designPoint->ReliabilityResults[i]->HighReliability = highDesignPoint->ReliabilityResults[i]->Reliability;
                }
            }
        }

        uncertaintyOffset = 0;
        invokeProxyCallback(setUncertaintyOffset);
        reliabilityProject->model->clearRepository();
        reliabilityProject->designPoint = designPoint;
        designPoints.push_back(designPoint);
        invokeProxyCallback(processDesignPoint);
    }

    void ProxyReliabilityProject::runWithExternalProxy()
    {
        if (!reliabilityProject || !reliabilityProject->model || !reliabilityProject->settings ||
            !proxySettings || !buildProxy || !checkDesignPoint || !processDesignPoint ||
            !checkUpdate || !updateProxy || !setUncertaintyOffset)
        {
            throw ProbabilisticLibraryException("External proxy reliability project is not fully configured.");
        }
        if (iteration < 0 || proxySettings->NumberOfRuns < 0)
        {
            throw ProbabilisticLibraryException("Invalid external proxy iteration settings.");
        }
        if (proxySettings->CalculateUncertainty && (!std::isfinite(proxySettings->UncertaintyBand) ||
            proxySettings->UncertaintyBand <= 0 || proxySettings->UncertaintyBand > 0.5))
        {
            throw ProbabilisticLibraryException("Invalid proxy uncertainty band.");
        }

        designPoints.clear();
        lowDesignPoint.reset();
        highDesignPoint.reset();
        modelRuns = 0;
        converged = false;
        designPoint = initialDesignPoint;
        callbackFailed = false;
        if (designPoint)
        {
            designPoints.push_back(designPoint);
        }
        else
        {
            invokeProxyCallback(buildProxy);
            calculateExternalDesignPoint();
        }

        while (iteration < proxySettings->NumberOfRuns)
        {
            updateRequired = false;
            invokeProxyCallback(checkUpdate);
            if (!updateRequired)
            {
                break;
            }
            ++iteration;
            if (designPoint)
            {
                designPoint->Identifier = "Response surface iteration " + std::to_string(iteration);
            }
            invokeProxyCallback(updateProxy);
            calculateExternalDesignPoint();
        }
        reliabilityProject->designPoint = designPoint;
        reliabilityProject->modelRuns = modelRuns;
    }

    void ProxyReliabilityProject::run()
    {
        designPoints.clear();
        designPoint = nullptr;
        lowDesignPoint.reset();
        highDesignPoint.reset();
        converged = false;
        modelRuns = 0;

        reliabilityProject->designPoint = nullptr;
        reliabilityProject->modelRuns = 0;

        const double trainingDirection = proxySettings->GetQualitativeValue(proxySettings->Direction);

        if (proxySettings->NumberOfRuns < 1 || !std::isfinite(zTolerance) || zTolerance < 0 ||
            !std::isfinite(trainingDirection) || trainingDirection == proxySettings->GetQualitativeValue(Proxies::QualitativeValue::Medium))
        {
            throw ProbabilisticLibraryException("Invalid proxy iteration or training settings.");
        }

        auto converter = std::make_shared<Models::UConverter>(reliabilityProject->stochasts, reliabilityProject->correlation);
        converter->initializeForRun();
        if (converter->getVaryingStochastCount() == 0)
        {
            throw ProbabilisticLibraryException("Proxy reliability requires varying stochastic inputs.");
        }

        // keep the original model
        auto model = reliabilityProject->model;

        model->zValueConverter = reliabilityProject->limitStateFunction;
        model->applyRunSettings(reliabilityProject->settings->RunSettings);
        model->initializeForRun();

        std::shared_ptr<Proxies::ProxyModel> proxy = std::make_shared<Proxies::ProxyModel>(model);

        proxy->settings = proxySettings;
        proxy->inputParameters = model->inputParameters;
        proxy->outputParameters = model->outputParameters;
        proxy->zValueConverter = reliabilityProject->limitStateFunction;
        proxy->setConverter(converter);

        // replace the model by the proxy model
        bool saveEvaluations = reliabilityProject->settings->RunSettings->SaveEvaluations;
        reliabilityProject->model = proxy;
        reliabilityProject->settings->RunSettings->SaveEvaluations = proxySettings->SaveProxyEvaluations;

        for (int iteration = 0; iteration < proxySettings->NumberOfRuns; ++iteration)
        {
            if (iteration == 0)
            {
                proxy->initializeForRun();
            }
            else
            {
                designPoint->Identifier = "Response surface iteration " + std::to_string(iteration);
                designPoints.push_back(designPoint);

                proxy->trainProxyMethod();
            }

            proxy->resetMostUncertainSample();
            reliabilityProject->run();

            designPoint = reliabilityProject->designPoint;

            for (const auto& result : designPoint->ReliabilityResults)
            {
                result->ProxyIteration = iteration;
            }

            if (saveEvaluations)
            {
                if (designPoint->Evaluations.empty())
                {
                    for (const auto& trainingSample : proxy->trainingSamples)
                    {
                        designPoint->Evaluations.push_back(std::make_shared<Models::Evaluation>(trainingSample));
                    }
                }
                else
                {
                    std::vector<std::shared_ptr<Models::Evaluation>> trainingEvaluations;
                    trainingEvaluations.reserve(proxy->trainingSamples.size());
                    for (const auto& trainingSample : proxy->trainingSamples)
                    {
                        trainingEvaluations.push_back(std::make_shared<Models::Evaluation>(trainingSample));
                    }

                    designPoint->Evaluations.insert(
                        designPoint->Evaluations.begin(),
                        trainingEvaluations.begin(),
                        trainingEvaluations.end());
                }
            }

            Models::Sample uSample = designPoint->getSample();

            Models::ModelSample sample(converter->getXValues(uSample));
            if (proxySettings->MethodType == Proxies::ProxyMethodType::GPR)
            {
                const auto mostUncertainSample = proxy->getMostUncertainSample();
                if (mostUncertainSample.has_value())
                {
                    sample = Models::ModelSample(mostUncertainSample->Values);
                }
            }

            sample.OutputValues.clear();
            for (const auto& parameter : model->outputParameters)
            {
                sample.OutputValues.resize(sample.OutputValues.size() + (parameter->isArray ? parameter->arraySize : 1));
            }
            sample.UsedProxy = false;
            sample.ZDeviation = std::nan("");
            model->invoke(sample);

            modelRuns = model->getModelRuns();

            if (std::abs(sample.Z) <= zTolerance || !proxy->canUpdate())
            {
                converged = true;
                break;
            }

            proxy->trainingSamples.push_back(std::move(sample));
        }

        for (size_t i = 0; i + 1 < designPoints.size(); ++i)
        {
            designPoint->ContributingDesignPoints.push_back(designPoints[i]);
        }

        // reset the original model
        reliabilityProject->model = model;
        reliabilityProject->settings->RunSettings->SaveEvaluations = saveEvaluations;
    }
}
