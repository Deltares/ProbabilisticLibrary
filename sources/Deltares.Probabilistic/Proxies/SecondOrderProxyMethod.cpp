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
#include "SecondOrderProxyMethod.h"

#include <cmath>

#include "../Utils/ProbabilisticLibraryException.h"
#include "../Math/NumericSupport.h"

namespace Deltares::Proxies
{
    std::vector<std::string> SecondOrderProxyMethod::getCoefficientNames(const std::vector<std::string>& stochastNames)
    {
        std::vector<std::string> names;
        const size_t n = stochastNames.size();
        names.reserve(1 + 2 * n + (n * n - n) / 2);
        names.push_back("constant");

        for (size_t j = 0; j < n; ++j)
        {
            const std::string baseName = stochastNames[j].empty() ? "x" + std::to_string(j + 1) : stochastNames[j];
            names.push_back("linear(" + baseName + ")");
        }

        for (size_t j = 0; j < n; ++j)
        {
            const std::string baseName = stochastNames[j].empty() ? "x" + std::to_string(j + 1) : stochastNames[j];
            names.push_back("quadratic(" + baseName + ")");
        }

        for (size_t j = 0; j < n; ++j)
        {
            const std::string nameJ = stochastNames[j].empty() ? "x" + std::to_string(j + 1) : stochastNames[j];
            for (size_t k = 0; k < j; ++k)
            {
                const std::string nameK = stochastNames[k].empty() ? "x" + std::to_string(k + 1) : stochastNames[k];
                names.push_back("cross(" + nameJ + "," + nameK + ")");
            }
        }

        return names;
    }

    ProxyCoefficientSet SecondOrderProxyMethod::train(std::vector<Models::ModelSample*>& trainingSamples, const std::vector<std::string>& stochastNames)
    {
        if (trainingSamples.empty() || !trainingSamples.front())
        {
            throw Reliability::ProbabilisticLibraryException("Second-order proxy training set is empty or invalid.");
        }
        const size_t inputCount = trainingSamples.front()->Values.size();
        const size_t outputCount = trainingSamples.front()->OutputValues.size();
        if (trainingSamples.size() < inputCount + 1)
        {
            throw Reliability::ProbabilisticLibraryException("Second-order proxy requires enough samples for its linear terms.");
        }
        for (const auto* sample : trainingSamples)
        {
            if (!sample || sample->Values.size() != inputCount || sample->OutputValues.size() != outputCount)
            {
                throw Reliability::ProbabilisticLibraryException("Second-order proxy training samples have inconsistent dimensions.");
            }
        }
        return ProxyMethod::train(trainingSamples, stochastNames);
    }

    ProxyCoefficient SecondOrderProxyMethod::trainValue(const std::vector<Models::ModelSample*>& trainingSamples,
        const std::vector<double>& proxyValues,
        const std::vector<std::string>&)
    {
        const size_t sampleCount = trainingSamples.size();
        const size_t inputCount = trainingSamples.front()->Values.size();
        if (inputCount == 0)
        {
            double sum = 0;
            double weightSum = 0;
            for (size_t i = 0; i < sampleCount; ++i)
            {
                const double weight = trainingSamples[i]->Weight;
                sum += proxyValues[i] * weight * weight;
                weightSum += weight * weight;
            }
            if (!std::isfinite(sum) || !std::isfinite(weightSum) || weightSum == 0)
                throw Reliability::ProbabilisticLibraryException("Invalid second-order proxy weights or responses.");
            ProxyCoefficient coefficient;
            coefficient.valid = true;
            coefficient.coefficients = Numeric::Vector1D(1);
            coefficient.coefficients(0) = sum / weightSum;
            return coefficient;
        }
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

        std::vector<double> results(sampleCount);
        std::vector<double> xValues(sampleCount * featureCount);
        for (size_t i = 0; i < sampleCount; ++i)
        {
            const double weight = trainingSamples[i]->Weight;
            const auto& values = trainingSamples[i]->Values;
            results[i] = proxyValues[i] * weight;

            size_t column = i * featureCount;
            xValues[column++] = weight;
            for (size_t j = 0; j < inputCount; ++j)
            {
                xValues[column++] = values[j] * weight;
            }
            if (withQuadratic)
            {
                for (size_t j = 0; j < inputCount; ++j)
                {
                    xValues[column++] = values[j] * values[j] * weight;
                }
            }
            if (withCross)
            {
                for (size_t j = 0; j < inputCount; ++j)
                {
                    for (size_t k = 0; k < j; ++k)
                    {
                        xValues[column++] = values[j] * values[k] * weight;
                    }
                }
            }
        }

        // Apply Householder reflectors in place to avoid constructing a sampleCount-by-sampleCount Q matrix.
        std::vector<double> reflector(sampleCount);
        for (size_t column = 0; column < featureCount; ++column)
        {
            double norm = 0;
            for (size_t row = column; row < sampleCount; ++row)
                norm = std::hypot(norm, xValues[row * featureCount + column]);
            if (!std::isfinite(norm) || norm == 0)
                throw Reliability::ProbabilisticLibraryException("Second-order proxy fit is singular or contains invalid values.");
            const double diagonal = xValues[column * featureCount + column];
            const double alpha = -std::copysign(norm, diagonal);
            for (size_t row = column; row < sampleCount; ++row)
                reflector[row] = xValues[row * featureCount + column] / norm;
            reflector[column] -= alpha / norm;
            double reflectorNorm = 0;
            for (size_t row = column; row < sampleCount; ++row)
                reflectorNorm = std::hypot(reflectorNorm, reflector[row]);
            for (size_t row = column; row < sampleCount; ++row) reflector[row] /= reflectorNorm;

            for (size_t j = column; j < featureCount; ++j)
            {
                double product = 0;
                for (size_t row = column; row < sampleCount; ++row)
                    product += reflector[row] * xValues[row * featureCount + j];
                for (size_t row = column; row < sampleCount; ++row)
                    xValues[row * featureCount + j] -= 2 * reflector[row] * product;
            }
            double product = 0;
            for (size_t row = column; row < sampleCount; ++row) product += reflector[row] * results[row];
            for (size_t row = column; row < sampleCount; ++row) results[row] -= 2 * reflector[row] * product;
        }

        ProxyCoefficient coefficient;
        coefficient.valid = true;
        coefficient.coefficients = Numeric::Vector1D(featureCount);
        for (size_t i = featureCount; i-- > 0;)
        {
            double value = results[i];
            for (size_t j = i + 1; j < featureCount; ++j)
                value -= xValues[i * featureCount + j] * coefficient.coefficients(j);
            coefficient.coefficients(i) = value / xValues[i * featureCount + i];
            coefficient.coefficients(i) = Numeric::NumericSupport::reduceSmallValueToZero(coefficient.coefficients(i));
            if (!std::isfinite(coefficient.coefficients(i)))
                throw Reliability::ProbabilisticLibraryException("Second-order proxy fit is singular or contains invalid values.");
        }

        return coefficient;
    }

    double SecondOrderProxyMethod::invokeValue(const std::vector<double>& inputValues, const ProxyCoefficient& coefficient)
    {
        const size_t inputCount = inputValues.size();
        const size_t coefficientCount = coefficient.coefficients.size();
        double z = coefficient.coefficients(0);
        size_t index = 1;
        for (size_t j = 0; j < inputCount && index < coefficientCount; ++j)
        {
            z += inputValues[j] * coefficient.coefficients(index++);
        }
        if (coefficientCount > 1 + inputCount)
        {
            for (size_t j = 0; j < inputCount && index < coefficientCount; ++j)
            {
                z += inputValues[j] * inputValues[j] * coefficient.coefficients(index++);
            }
        }
        for (size_t j = 0; j < inputCount && index < coefficientCount; ++j)
        {
            for (size_t k = 0; k < j && index < coefficientCount; ++k)
            {
                z += inputValues[j] * inputValues[k] * coefficient.coefficients(index++);
            }
        }
        return z;
    }
}
