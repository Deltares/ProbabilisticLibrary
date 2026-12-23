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
        converged = false;
        modelRuns = 0;

        reliabilityProject->designPoint = nullptr;
        reliabilityProject->modelRuns = 0;

        std::vector<std::shared_ptr<DesignPoint>> designPoints;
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
        reliabilityProject->model = proxy;

        for (int iteration = 0; iteration < proxySettings->NumberOfRuns; ++iteration)
        {
            if (iteration == 0)
            {
                proxy->initializeForRun();
            }
            else
            {
                designPoint->Identifier = "Response surface iteration " + std::to_string(iteration);
                designPoints.push_back(this->designPoint);

                proxy->trainProxyMethod();
            }

            proxy->resetMostUncertainSample();
            reliabilityProject->run();

            designPoint = reliabilityProject->designPoint;

            for (const auto& result : designPoint->ReliabilityResults)
            {
                result->ProxyIteration = iteration;
            }

            if (reliabilityProject->runSettings->SaveEvaluations)
            {
                for (const auto& trainingSample : proxy->trainingSamples)
                {
                    designPoint->Evaluations.push_back(std::make_shared<Models::Evaluation>(trainingSample));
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
            sample.AllowProxy = false;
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

        for (size_t i = 0; i < designPoints.size(); ++i)
        {
            designPoint->ContributingDesignPoints.push_back(designPoints[i]);
        }

        // reset the original model
        reliabilityProject->model = model;
    }
}
