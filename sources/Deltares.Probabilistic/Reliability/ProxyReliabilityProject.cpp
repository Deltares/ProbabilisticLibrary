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

#include "../Proxies/GaussianProxyModel.h"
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
        // Predictions from a different proxy fit or uncertainty offset cannot be reused.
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
        converged = false;
        modelRuns = 0;
        if (reliabilityProject)
        {
            reliabilityProject->designPoint = nullptr;
            reliabilityProject->modelRuns = 0;
        }

        if (!reliabilityProject || !reliabilityProject->model || !reliabilityProject->settings ||
            !reliabilityProject->settings->RunSettings || !reliabilityProject->limitStateFunction ||
            !reliabilityProject->correlation || !proxySettings)
        {
            throw ProbabilisticLibraryException("Proxy reliability project is not fully configured.");
        }
        if (reliabilityProject->settings->ReliabilityResult != ReliabilityResultType::ResultDesignPoint ||
            reliabilityProject->settings->RunSettings->modelReturnType != Models::ModelReturnType::ZValue ||
            !reliabilityProject->settings->RunSettings->UseZFromSample)
        {
            throw ProbabilisticLibraryException("Proxy reliability requires a design point and a z-value model.");
        }
        switch (proxySettings->InitializationType)
        {
        case Proxies::ProxyInitializationType::Single:
        case Proxies::ProxyInitializationType::SingleAndFullFactorial:
        case Proxies::ProxyInitializationType::Double:
        case Proxies::ProxyInitializationType::ExperimentalDesign:
        case Proxies::ProxyInitializationType::FullFactorial:
        case Proxies::ProxyInitializationType::Random:
            break;
        default:
            throw ProbabilisticLibraryException("Proxy reliability supports only implemented proxy initialization types.");
        }
        switch (proxySettings->MethodType)
        {
        case Proxies::ProxyMethodType::FirstOrder:
        case Proxies::ProxyMethodType::SecondOrder:
        case Proxies::ProxyMethodType::LinearGrid:
        case Proxies::ProxyMethodType::GPR:
            break;
        default:
            throw ProbabilisticLibraryException("Proxy reliability supports only implemented proxy methods.");
        }
        const double trainingDirection = proxySettings->GetQualitativeValue(proxySettings->Direction);
        if (proxySettings->NumberOfRuns < 1 || !std::isfinite(zTolerance) || zTolerance < 0 ||
            !std::isfinite(trainingDirection) || trainingDirection == proxySettings->GetQualitativeValue(Proxies::QualitativeValue::Medium))
        {
            throw ProbabilisticLibraryException("Invalid proxy iteration or training settings.");
        }

        auto converter = std::make_shared<Models::UConverter>(reliabilityProject->stochasts, reliabilityProject->correlation);
        converter->initializeForRun();
        if (converter->getStochastCount() == 0 || converter->getStochastCount() != converter->getVaryingStochastCount())
        {
            throw ProbabilisticLibraryException("Proxy reliability requires varying stochastic inputs.");
        }

        auto model = reliabilityProject->model;
        const auto originalConverter = model->zValueConverter;
        struct RestoreConverter
        {
            std::shared_ptr<Models::ZModel> model;
            std::shared_ptr<Models::ZValueConverter> converter;
            ~RestoreConverter() { model->zValueConverter = converter; }
        } restoreConverter{model, originalConverter};

        model->zValueConverter = reliabilityProject->limitStateFunction;
        model->setMaxProcesses(reliabilityProject->settings->RunSettings->MaxParallelProcesses);
        model->setHandleInvalidType(reliabilityProject->settings->RunSettings->handleInvalidType);
        model->setAllowRepository(reliabilityProject->settings->RunSettings->AllowRepository);
        model->setUseZFromSample(reliabilityProject->settings->RunSettings->UseZFromSample);
        model->resetModelRuns();
        model->initializeForRun();
        if (!reliabilityProject->settings->RunSettings->ReuseCalculations)
        {
            model->clearRepository();
        }

        std::shared_ptr<Proxies::ProxyModel> proxy;
        if (proxySettings->MethodType == Proxies::ProxyMethodType::GPR)
        {
            proxy = std::make_shared<Proxies::GaussianProxyModel>(model);
        }
        else
        {
            proxy = std::make_shared<Proxies::ProxyModel>(model);
        }
        proxy->settings = proxySettings;
        proxy->inputParameters = model->inputParameters;
        proxy->outputParameters = model->outputParameters;
        proxy->zValueConverter = reliabilityProject->limitStateFunction;
        proxy->setConverter(converter);

        ReliabilityProject project = *reliabilityProject;
        project.model = proxy;

        for (int iteration = 0; iteration < proxySettings->NumberOfRuns; ++iteration)
        {
            auto trainingSamples = proxy->prepareTrainingSamples();
            auto proxyMethod = proxy->createProxyMethod();
            auto coefficients = proxyMethod->train(trainingSamples);
            proxy->setTrainedProxy(std::move(proxyMethod), std::move(coefficients));

            project.run();
            if (!project.designPoint || !std::isfinite(project.designPoint->Beta) ||
                project.designPoint->Alphas.size() != static_cast<size_t>(converter->getStochastCount()))
            {
                throw ProbabilisticLibraryException("Reliability calculation did not produce a valid design point.");
            }
            if (!project.designPoint->convergenceReport || !project.designPoint->convergenceReport->IsConverged)
            {
                throw ProbabilisticLibraryException("Proxy calculation did not converge.");
            }

            designPoint = project.designPoint;
            designPoints.push_back(designPoint);
            for (const auto& result : designPoint->ReliabilityResults)
            {
                result->ProxyIteration = iteration;
            }

            Models::Sample uSample = converter->getSampleFromStochastPoint(designPoint);
            for (double value : uSample.Values)
            {
                if (!std::isfinite(value))
                {
                    throw ProbabilisticLibraryException("Design point contains a non-finite coordinate.");
                }
            }
            Models::ModelSample sample(converter->getXValues(uSample));
            for (const auto& parameter : model->outputParameters)
            {
                sample.OutputValues.resize(sample.OutputValues.size() + (parameter->isArray ? parameter->arraySize : 1));
            }
            sample.AllowProxy = false;
            model->invoke(sample);
            if (!std::isfinite(sample.Z))
            {
                throw ProbabilisticLibraryException("Model did not return a valid z-value at the proxy design point.");
            }
            modelRuns = model->getModelRuns();
            if (std::abs(sample.Z) <= zTolerance)
            {
                converged = true;
                break;
            }
            proxy->trainingSamples.push_back(std::move(sample));
        }

        std::vector<std::shared_ptr<ReliabilityResult>> results;
        for (size_t i = 0; i + 1 < designPoints.size(); ++i)
        {
            designPoint->ContributingDesignPoints.push_back(designPoints[i]);
            results.insert(results.end(), designPoints[i]->ReliabilityResults.begin(), designPoints[i]->ReliabilityResults.end());
        }
        results.insert(results.end(), designPoint->ReliabilityResults.begin(), designPoint->ReliabilityResults.end());
        designPoint->ReliabilityResults = std::move(results);
        reliabilityProject->designPoint = designPoint;
        reliabilityProject->modelRuns = modelRuns;
    }
}
