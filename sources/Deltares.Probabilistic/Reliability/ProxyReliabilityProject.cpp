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
            reliabilityProject->settings->RunSettings->UseZFromSample)
        {
            throw ProbabilisticLibraryException("Proxy reliability requires a design point and a z-value model.");
        }
        if (proxySettings->InitializationType != Proxies::ProxyInitializationType::Single ||
            (proxySettings->MethodType != Proxies::ProxyMethodType::FirstOrder &&
             proxySettings->MethodType != Proxies::ProxyMethodType::GPR))
        {
            throw ProbabilisticLibraryException("Proxy reliability supports single training with first-order or Gaussian process proxies.");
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
