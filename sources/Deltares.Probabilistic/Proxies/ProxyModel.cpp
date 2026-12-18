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

#include <any>
#include <limits>

#include "DoubleProxyTrainer.h"
#include "ExperimentalDesignProxyTrainer.h"
#include "FullFactorialProxyTrainer.h"
#include "LinearProxyMethod.h"
#include "ProxyTrainer.h"
#include "RandomProxyTrainer.h"
#include "SingleProxyTrainer.h"
#include "../Math/Matrix.h"
#include "../Math/Vector1D.h"
#include "../Model/ModelSample.h"
#include "../Utils/ProbabilisticLibraryException.h"

namespace Deltares::Proxies
{
    namespace
    {
        class FirstOrderLinearProxyMethod final : public ProxyMethod
        {
        protected:
            ProxyCoefficient trainValue(const std::vector<Models::ModelSample*>& trainingSamples,
                const std::vector<double>& proxyValues) override
            {
                Numeric::Vector1D results(trainingSamples.size());
                Numeric::Vector1D weights(trainingSamples.size());

                for (size_t i = 0; i < trainingSamples.size(); i++)
                {
                    weights(i) = trainingSamples[i]->Weight;
                    results(i) = proxyValues[i] * trainingSamples[i]->Weight;
                }

                const size_t sampleCount = trainingSamples.size();
                const size_t variableCount = trainingSamples[0]->Values.size() + 1;

                Numeric::Matrix xValues(sampleCount, variableCount);
                for (size_t i = 0; i < sampleCount; i++)
                {
                    xValues(i, 0) = 1.0 * weights(i);
                    for (size_t j = 1; j < variableCount; j++)
                    {
                        xValues(i, j) = trainingSamples[i]->Values[j - 1] * weights(i);
                    }
                }

                Numeric::QRMatrix qr = xValues.qr_decompose();
                Numeric::Vector1D solution = qr.solve(results);

                ProxyCoefficient proxyCoefficient;
                proxyCoefficient.valid = true;
                proxyCoefficient.coefficients = solution;
                return proxyCoefficient;
            }

            double invokeValue(const std::vector<double>& inputValues, const ProxyCoefficient& proxyCoefficient) override
            {
                double z = proxyCoefficient.coefficients(0);
                for (size_t j = 0; j < inputValues.size(); j++)
                {
                    z += inputValues[j] * proxyCoefficient.coefficients(j + 1);
                }

                return z;
            }
        };

        class PiecewiseLinearProxyMethod final : public ProxyMethod
        {
        protected:
            ProxyCoefficient trainValue(const std::vector<Models::ModelSample*>& trainingSamples,
                const std::vector<double>& proxyValues) override
            {
                const size_t sampleCount = trainingSamples.size();
                const size_t inputCount = trainingSamples.front()->Values.size();

                std::vector<double> thresholds = trainingSamples.front()->Values;

                Numeric::Vector1D results(sampleCount);
                Numeric::Matrix xValues(sampleCount, 1 + 2 * inputCount);

                for (size_t i = 0; i < sampleCount; ++i)
                {
                    const double weight = trainingSamples[i]->Weight;
                    results(i) = proxyValues[i] * weight;
                    xValues(i, 0) = weight;

                    for (size_t j = 0; j < inputCount; ++j)
                    {
                        const double value = trainingSamples[i]->Values[j];
                        xValues(i, j + 1) = value >= thresholds[j] ? value * weight : 0.0;
                        xValues(i, j + 1 + inputCount) = value < thresholds[j] ? value * weight : 0.0;
                    }
                }

                Numeric::QRMatrix qr = xValues.qr_decompose();
                Numeric::Vector1D solution = qr.solve(results);

                ProxyCoefficient coefficient;
                coefficient.valid = true;
                coefficient.coefficients = Numeric::Vector1D(1 + 3 * inputCount);
                for (size_t i = 0; i < 1 + 2 * inputCount; ++i)
                {
                    coefficient.coefficients(i) = solution(i);
                }
                for (size_t i = 0; i < inputCount; ++i)
                {
                    coefficient.coefficients(1 + 2 * inputCount + i) = thresholds[i];
                }

                return coefficient;
            }

            double invokeValue(const std::vector<double>& inputValues, const ProxyCoefficient& proxyCoefficient) override
            {
                const size_t inputCount = inputValues.size();
                const size_t thresholdOffset = 1 + 2 * inputCount;

                double z = proxyCoefficient.coefficients(0);
                for (size_t j = 0; j < inputCount; ++j)
                {
                    const double threshold = proxyCoefficient.coefficients(thresholdOffset + j);
                    if (inputValues[j] >= threshold)
                    {
                        z += inputValues[j] * proxyCoefficient.coefficients(j + 1);
                    }
                    else
                    {
                        z += inputValues[j] * proxyCoefficient.coefficients(j + 1 + inputCount);
                    }
                }

                return z;
            }
        };

        class SecondOrderProxyMethod final : public ProxyMethod
        {
        protected:
            ProxyCoefficient trainValue(const std::vector<Models::ModelSample*>& trainingSamples,
                const std::vector<double>& proxyValues) override
            {
                const size_t sampleCount = trainingSamples.size();
                const size_t inputCount = trainingSamples.front()->Values.size();

                const size_t requiredLinear = 1 + inputCount;
                const size_t requiredQuadratic = 1 + 2 * inputCount;
                const size_t requiredCross = requiredQuadratic + (inputCount * inputCount - inputCount) / 2;

                const bool withQuadratic = requiredQuadratic <= sampleCount;
                const bool withCross = requiredCross <= sampleCount;

                size_t featureCount = requiredLinear;
                if (withQuadratic)
                {
                    featureCount += inputCount;
                }
                if (withCross)
                {
                    featureCount += (inputCount * inputCount - inputCount) / 2;
                }

                Numeric::Vector1D results(sampleCount);
                Numeric::Matrix xValues(sampleCount, featureCount);

                for (size_t i = 0; i < sampleCount; ++i)
                {
                    const double weight = trainingSamples[i]->Weight;
                    const auto& values = trainingSamples[i]->Values;

                    results(i) = proxyValues[i] * weight;

                    size_t column = 0;
                    xValues(i, column++) = 1.0 * weight;

                    for (size_t j = 0; j < inputCount; ++j)
                    {
                        xValues(i, column++) = values[j] * weight;
                    }

                    if (withQuadratic)
                    {
                        for (size_t j = 0; j < inputCount; ++j)
                        {
                            xValues(i, column++) = values[j] * values[j] * weight;
                        }
                    }

                    if (withCross)
                    {
                        for (size_t j = 0; j < inputCount; ++j)
                        {
                            for (size_t k = 0; k < j; ++k)
                            {
                                xValues(i, column++) = values[j] * values[k] * weight;
                            }
                        }
                    }
                }

                Numeric::QRMatrix qr = xValues.qr_decompose();
                Numeric::Vector1D solution = qr.solve(results);

                ProxyCoefficient coefficient;
                coefficient.valid = true;
                coefficient.coefficients = solution;
                return coefficient;
            }

            double invokeValue(const std::vector<double>& inputValues, const ProxyCoefficient& proxyCoefficient) override
            {
                const size_t inputCount = inputValues.size();
                const size_t coefficientCount = proxyCoefficient.coefficients.size();

                double z = proxyCoefficient.coefficients(0);

                size_t index = 1;
                for (size_t j = 0; j < inputCount && index < coefficientCount; ++j)
                {
                    z += inputValues[j] * proxyCoefficient.coefficients(index++);
                }

                if (coefficientCount > 1 + inputCount)
                {
                    for (size_t j = 0; j < inputCount && index < coefficientCount; ++j)
                    {
                        z += inputValues[j] * inputValues[j] * proxyCoefficient.coefficients(index++);
                    }
                }

                for (size_t j = 0; j < inputCount && index < coefficientCount; ++j)
                {
                    for (size_t k = 0; k < j && index < coefficientCount; ++k)
                    {
                        z += inputValues[j] * inputValues[k] * proxyCoefficient.coefficients(index++);
                    }
                }

                return z;
            }
        };

        class LinearGridProxyMethod final : public ProxyMethod
        {
        public:
            ProxyCoefficients train(std::vector<Models::ModelSample*>& trainingSamples) override
            {
                if (trainingSamples.empty())
                {
                    throw Reliability::ProbabilisticLibraryException("Proxy training set is empty.");
                }

                samples.clear();
                outputValues.clear();
                zValues.clear();

                const size_t outputCount = trainingSamples.front()->OutputValues.size();
                samples.reserve(trainingSamples.size());
                outputValues.reserve(trainingSamples.size());
                zValues.reserve(trainingSamples.size());

                for (const Models::ModelSample* sample : trainingSamples)
                {
                    samples.push_back(sample->Values);
                    outputValues.push_back(sample->OutputValues);
                    zValues.push_back(sample->Z);
                }

                ProxyCoefficients coefficients;
                coefficients.coefficients.resize(outputCount);
                for (auto& coefficient : coefficients.coefficients)
                {
                    coefficient.valid = true;
                }
                coefficients.zCoefficients.valid = true;
                return coefficients;
            }

            void invoke(Models::ModelSample& sample, ProxyCoefficients&) override
            {
                if (samples.empty())
                {
                    throw Reliability::ProbabilisticLibraryException("Grid proxy is not trained.");
                }

                size_t bestIndex = 0;
                double bestDistance = std::numeric_limits<double>::infinity();
                for (size_t i = 0; i < samples.size(); ++i)
                {
                    double distance = 0.0;
                    for (size_t j = 0; j < sample.Values.size(); ++j)
                    {
                        const double diff = sample.Values[j] - samples[i][j];
                        distance += diff * diff;
                    }

                    if (distance < bestDistance)
                    {
                        bestDistance = distance;
                        bestIndex = i;
                    }
                }

                sample.OutputValues = outputValues[bestIndex];
                sample.Z = zValues[bestIndex];
            }

        protected:
            ProxyCoefficient trainValue(const std::vector<Models::ModelSample*>&,
                const std::vector<double>&) override
            {
                return {};
            }

            double invokeValue(const std::vector<double>&, const ProxyCoefficient&) override
            {
                return std::nan("");
            }

        private:
            std::vector<std::vector<double>> samples;
            std::vector<std::vector<double>> outputValues;
            std::vector<double> zValues;
        };
    }

    void ProxyModel::initializeForRun()
    {
        if (!externallyTrained)
        {
            this->proxyMethod = createProxyMethod();
            auto samples = prepareTrainingSamples();
            proxyCoefficients = proxyMethod->train(samples);
        }
    }

    void ProxyModel::setTrainedProxy(std::unique_ptr<ProxyMethod> method, ProxyCoefficients coefficients)
    {
        if (!method)
        {
            throw Reliability::ProbabilisticLibraryException("Trained proxy method is not set.");
        }
        proxyMethod = std::move(method);
        proxyCoefficients = std::move(coefficients);
        externallyTrained = true;
    }

    std::vector<Models::ModelSample*> ProxyModel::prepareTrainingSamples()
    {
        if (!model || !settings || (trainingSamples.empty() && !uConverter))
        {
            throw Reliability::ProbabilisticLibraryException("Proxy training is not fully configured.");
        }
        if (this->trainingSamples.empty())
        {
            std::unique_ptr<ProxyTrainer> proxyTrainer = getProxyTrainer();
            proxyTrainer->uConverter = this->uConverter;
            proxyTrainer->settings = *this->settings;

            std::vector<Models::ModelSample> initialSamples = proxyTrainer->getTrainingSet();

            for (auto newSample : initialSamples)
            {
                this->trainingSamples.push_back(newSample);
            }
        }

        std::vector<Models::ModelSample*> samplesToCalculate;
        std::vector<Models::ModelSample*> proxyTrainingSamples;

        for (Models::ModelSample& trainingSample : trainingSamples)
        {
            if (trainingSample.OutputValues.empty() && (std::isnan(trainingSample.Z) || !model->outputParameters.empty()))
            {
                trainingSample.AllowProxy = false;
                for (const auto& parameter : model->outputParameters)
                {
                    trainingSample.OutputValues.resize(trainingSample.OutputValues.size() + (parameter->isArray ? parameter->arraySize : 1));
                }
                samplesToCalculate.push_back(&trainingSample);
            }
            proxyTrainingSamples.push_back(&trainingSample);
        }

        if (proxyTrainingSamples.empty())
        {
            throw Reliability::ProbabilisticLibraryException("Proxy training set is empty.");
        }

        invoke(samplesToCalculate);

        return proxyTrainingSamples;
    }

    std::unique_ptr<ProxyMethod> ProxyModel::createProxyMethod() const
    {
        if (!settings)
        {
            throw Reliability::ProbabilisticLibraryException("Proxy settings are not set.");
        }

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
        default:
            throw Reliability::ProbabilisticLibraryException("Proxy method is not implemented.");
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
            proxyMethod->invoke(sample, proxyCoefficients);
            this->model->zValueConverter->updateZValue(sample);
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

