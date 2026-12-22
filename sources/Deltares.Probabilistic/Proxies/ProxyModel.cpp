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
#include "ProxyModel.h"

#include <cmath>
#include <ranges>

#include "DoubleProxyTrainer.h"
#include "ExperimentalDesignProxyTrainer.h"
#include "FirstOrderLinearProxyMethod.h"
#include "FullFactorialProxyTrainer.h"
#include "GaussianProxyMethod.h"
#include "LinearGridProxyMethod.h"
#include "PiecewiseLinearProxyMethod.h"
#include "ProxyTrainer.h"
#include "RandomProxyTrainer.h"
#include "SecondOrderProxyMethod.h"
#include "SingleProxyTrainer.h"
#include "../Model/ModelSample.h"
#include "../Utils/ProbabilisticLibraryException.h"

namespace Deltares::Proxies
{
    void ProxyModel::initializeForRun()
    {
        if (trainingSamples.empty())
        {
            initializeTrainingSamples();
        }

        proxyMethod = createProxyMethod();
        trainProxyMethod();
    }

    void ProxyModel::trainProxyMethod()
    {
        calculateTrainingSamples();

        std::vector<Models::ModelSample> varyingTrainingSamples;
        varyingTrainingSamples.reserve(trainingSamples.size());

        for (const Models::ModelSample& trainingSample : trainingSamples)
        {
            Models::ModelSample varyingSample = trainingSample.clone();
            varyingSample.Values = uConverter->getVaryingValues(varyingSample.Values);
            varyingTrainingSamples.push_back(std::move(varyingSample));
        }

        std::vector<Models::ModelSample*> samplesForTraining;
        samplesForTraining.reserve(varyingTrainingSamples.size());
        for (Models::ModelSample& trainingSample : varyingTrainingSamples)
        {
            samplesForTraining.push_back(&trainingSample);
        }

        proxyCoefficients = proxyMethod->train(samplesForTraining);
    }

    void ProxyModel::resetMostUncertainSample()
    {
        std::lock_guard lock(mostUncertainSampleMutex);
        mostUncertainSample.reset();
    }

    std::optional<Models::ModelSample> ProxyModel::getMostUncertainSample() const
    {
        std::lock_guard lock(mostUncertainSampleMutex);
        return mostUncertainSample;
    }

    void ProxyModel::initializeTrainingSamples()
    {
        trainingSamples.clear();

        std::unique_ptr<ProxyTrainer> proxyTrainer = getProxyTrainer();
        proxyTrainer->uConverter = this->uConverter;
        proxyTrainer->settings = *this->settings;

        std::vector<Models::ModelSample> initialSamples = proxyTrainer->getTrainingSet();

        for (auto newSample : initialSamples)
        {
            this->trainingSamples.push_back(newSample);
        }
    }

    void ProxyModel::calculateTrainingSamples()
    {
        std::vector<Models::ModelSample*> samplesToCalculate;

        for (Models::ModelSample& trainingSample : trainingSamples)
        {
            if (trainingSample.OutputValues.empty() && (std::isnan(trainingSample.Z) || !model->outputParameters.empty()))
            {
                for (const auto& parameter : model->outputParameters)
                {
                    trainingSample.OutputValues.resize(trainingSample.OutputValues.size() + (parameter->isArray ? parameter->arraySize : 1));
                }
                samplesToCalculate.push_back(&trainingSample);
            }
        }

        model->invoke(samplesToCalculate);
    }

    std::unique_ptr<ProxyMethod> ProxyModel::createProxyMethod() const
    {
        switch (settings->MethodType)
        {
        case ProxyMethodType::FirstOrder:
            if (settings->InitializationType == ProxyInitializationType::Double)
            {
                return std::make_unique<PiecewiseLinearProxyMethod>();
            }
            return std::make_unique<FirstOrderLinearProxyMethod>();
        case ProxyMethodType::SecondOrder:
            return std::make_unique<SecondOrderProxyMethod>();
        case ProxyMethodType::LinearGrid:
            return std::make_unique<LinearGridProxyMethod>();
        case ProxyMethodType::GPR:
            std::unique_ptr<GaussianProxyMethod> method = std::make_unique<GaussianProxyMethod>();
            method->settings = *settings;
            return method;
        }
    }

    std::unique_ptr<ProxyTrainer> ProxyModel::getProxyTrainer() const
    {
        switch (settings->InitializationType)
        {
        case ProxyInitializationType::Single:
        {
            auto trainer = std::make_unique<SingleProxyTrainer>();
            trainer->settings = *settings;
            return trainer;
        }
        case ProxyInitializationType::SingleAndFullFactorial:
        {
            auto trainer = std::make_unique<SingleProxyTrainer>();
            trainer->settings = *settings;
            trainer->settings.AddFullFactorial = true;
            return trainer;
        }
        case ProxyInitializationType::Double:
        {
            auto trainer = std::make_unique<DoubleProxyTrainer>();
            trainer->settings = *settings;
            return trainer;
        }
        case ProxyInitializationType::ExperimentalDesign:
        {
            auto trainer = std::make_unique<ExperimentalDesignProxyTrainer>();
            trainer->settings = *settings;
            return trainer;
        }
        case ProxyInitializationType::FullFactorial:
        {
            auto trainer = std::make_unique<FullFactorialProxyTrainer>();
            trainer->settings = *settings;
            return trainer;
        }
        case ProxyInitializationType::Random:
        {
            auto trainer = std::make_unique<RandomProxyTrainer>();
            trainer->settings = *settings;
            return trainer;
        }
        default:
            throw Reliability::ProbabilisticLibraryException("Proxy trainer is not implemented.");
        }
    }

    void ProxyModel::invoke(Models::ModelSample& sample)
    {
        if (sample.AllowProxy)
        {
            Models::ModelSample proxySample = sample.clone();
            proxySample.Values = uConverter->getVaryingValues(sample.Values);

            proxyMethod->invoke(proxySample, proxyCoefficients);

            sample.OutputValues = proxySample.OutputValues;
            sample.Z = proxySample.Z;
            sample.ZDeviation = proxySample.ZDeviation;

            if (settings->MethodType == ProxyMethodType::GPR && std::isfinite(sample.ZDeviation))
            {
                std::lock_guard lock(mostUncertainSampleMutex);
                if (!mostUncertainSample || sample.ZDeviation > mostUncertainSample->ZDeviation)
                {
                    mostUncertainSample = sample.clone();
                }
            }

            if (!sample.OutputValues.empty())
            {
                this->model->zValueConverter->updateZValue(sample);
            }

            sample.UsedProxy = true;
        }
        else
        {
            model->invoke(sample);
        }
    }

    void ProxyModel::invoke(const std::vector<Models::ModelSample*>& samples)
    {
        if (std::ranges::any_of(samples, [](const auto& sample) { return sample->AllowProxy; }))
        {
            for (const auto sample : samples)
            {
                invoke(*sample);
            }
        }
        else
        {
            model->invoke(samples);
        }
    }

    void ProxyModel::validate(Logging::ValidationReport& report, const std::string& subject) const
    {
        settings->validate(report);
    }
}

