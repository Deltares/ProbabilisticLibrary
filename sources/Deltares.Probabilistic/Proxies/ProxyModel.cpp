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
#include "LinearGridProxyTrainer.h"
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

        std::vector<std::string> inputNames = uConverter->getVaryingStochastNames();
        std::vector<std::string> outputNames;
        for (auto& parameter : this->outputParameters)
        {
            outputNames.push_back(parameter->name);
        }

        for (const Models::ModelSample& trainingSample : trainingSamples)
        {
            Models::ModelSample varyingSample = trainingSample.clone();
            varyingSample.Values = getVaryingValues(varyingSample.Values);
            varyingTrainingSamples.push_back(std::move(varyingSample));
        }

        std::vector<Models::ModelSample*> samplesForTraining;
        samplesForTraining.reserve(varyingTrainingSamples.size());
        for (Models::ModelSample& trainingSample : varyingTrainingSamples)
        {
            samplesForTraining.push_back(&trainingSample);
        }

        proxyCoefficients = proxyMethod->train(samplesForTraining, inputNames, outputNames);
    }

    void ProxyModel::initializeTrainingSamples()
    {
        trainingSamples.clear();

        std::unique_ptr<ProxyTrainer> proxyTrainer = getProxyTrainer();
        proxyTrainer->uConverter = this->uConverter;
        proxyTrainer->settings = *this->settings;

        std::vector<Models::ModelSample> initialSamples = proxyTrainer->getTrainingSet();

        for (const auto& newSample : initialSamples)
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
        {
            if (settings->InitializationType == ProxyInitializationType::Double)
            {
                return std::make_unique<PiecewiseLinearProxyMethod>();
            }
            return std::make_unique<FirstOrderLinearProxyMethod>();
        }
        case ProxyMethodType::SecondOrder:
            return std::make_unique<SecondOrderProxyMethod>();
        case ProxyMethodType::LinearGrid:
            return std::make_unique<LinearGridProxyMethod>();
        case ProxyMethodType::GPR:
        {
            auto method = std::make_unique<GaussianProxyMethod>();
            method->settings = *settings;
            return method;
        }
        default:  // NOLINT(clang-diagnostic-covered-switch-default)
            throw Reliability::ProbabilisticLibraryException("Unsupported ProxyMethodType: ",
                static_cast<int>(settings->MethodType));
        }
    }

    std::vector<double> ProxyModel::getVaryingValues(const std::vector<double>& values) const
    {
        return uConverter == nullptr ? values : uConverter->getVaryingValues(values);
    }

    std::unique_ptr<ProxyTrainer> ProxyModel::getProxyTrainer() const
    {
        if (settings->MethodType == ProxyMethodType::LinearGrid)
        {
            auto trainer = std::make_unique<LinearGridProxyTrainer>();
            trainer->settings = *settings;
            return trainer;
        }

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
        default:  // NOLINT(clang-diagnostic-covered-switch-default)
            throw Reliability::ProbabilisticLibraryException("Proxy trainer is not implemented.");
        }
    }

    void ProxyModel::invoke(Models::ModelSample& sample)
    {
        sample.OutputValues.resize(this->outputParameters.size());
        Models::ModelSample proxySample = sample.clone();

        proxySample.Values = getVaryingValues(sample.Values);

        proxyMethod->invoke(proxySample, proxyCoefficients);

        sample.OutputValues = proxySample.OutputValues;
        sample.Z = proxySample.Z;
        sample.ZDeviation = proxySample.ZDeviation;

        this->model->zValueConverter->updateZValue(sample);

        if (!std::isnan(sample.ZDeviation))
        {
            double newLearn = proxyMethod->getLearnValue(sample);
            if (!std::isnan(newLearn) && newLearn > learn && !this->hasTrained(sample))
            {
                learn = newLearn;
                newTrainingSamples.push_back(sample.clone());
            }
        }

        sample.UsedProxy = true;
    }

    void ProxyModel::invoke(const std::vector<Models::ModelSample*>& samples)
    {
        for (const auto sample : samples)
        {
            invoke(*sample);
        }
    }

    bool ProxyModel::hasTrained(const Models::ModelSample& sample) const
    {
        const double tolerance = 1E-4;

        for (const auto& trainedSample : trainingSamples)
        {
            if (trainedSample.hasSameValues(sample, tolerance))
            {
                return true;
            }
        }

        return false;
    }

    bool ProxyModel::pushNewTrainingSamples()
    {
        bool hasAdded = false;

        for (const auto& sample : newTrainingSamples)
        {
            trainingSamples.push_back(sample);
            hasAdded = true;
        }

        newTrainingSamples.clear();
        learn = 0.0;
        return hasAdded;
    }


    void ProxyModel::validate(Logging::ValidationReport& report, const std::string& subject) const
    {
        settings->validate(report);
    }
}

