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
    void ProxyReliabilityProject::run()
    {
        designPoint = nullptr;
        lowDesignPoint.reset();
        highDesignPoint.reset();
        proxyCoefficients.reset();
        modelRuns = 0;

        reliabilityProject->designPoint = nullptr;
        reliabilityProject->modelRuns = 0;

        const double trainingDirection = proxySettings->GetQualitativeValue(proxySettings->Direction);

        if (proxySettings->NumberOfRuns < 1 || !std::isfinite(trainingDirection) || trainingDirection == proxySettings->GetQualitativeValue(Proxies::QualitativeValue::Medium))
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

        std::vector<std::shared_ptr<DesignPoint>> designPoints;
        converged = false;

        for (int iteration = 0; !converged; ++iteration)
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

            converged = true;

            if (iteration < proxySettings->NumberOfRuns && proxy->canUpdate())
            {
                if (proxy->updateFinal())
                {
                    Models::ModelSample trainingSample = designPoint->getModelSample();

                    if (!proxy->hasTrained(trainingSample))
                    {
                        model->invoke(trainingSample);
                        if (std::abs(trainingSample.Z) > designPoint->convergenceReport->ZMargin)
                        {
                            converged = false;
                            proxy->trainingSamples.push_back(std::move(trainingSample));
                        }
                    }
                }
                else
                {
                    converged = !proxy->pushNewTrainingSamples();
                }
            }
        }

        for (size_t i = 0; i < designPoints.size(); ++i)
        {
            designPoint->ContributingDesignPoints.push_back(designPoints[i]);
        }

        modelRuns = model->getModelRuns();
        proxyCoefficients = std::make_shared<Proxies::ProxyCoefficientSet>(proxy->proxyCoefficients);

        // reset the original model
        reliabilityProject->model = model;
        reliabilityProject->settings->RunSettings->SaveEvaluations = saveEvaluations;
    }
}
