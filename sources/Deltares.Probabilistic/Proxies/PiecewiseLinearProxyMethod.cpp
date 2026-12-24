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
#include "PiecewiseLinearProxyMethod.h"

#include "../Math/Matrix.h"
#include "../Math/Vector1D.h"

namespace Deltares::Proxies
{
    std::vector<std::string> PiecewiseLinearProxyMethod::getCoefficientNames(const std::vector<std::string>& stochastNames)
    {
        std::vector<std::string> names;
        names.reserve(1 + 3 * stochastNames.size());
        names.push_back("constant");

        for (size_t i = 0; i < stochastNames.size(); ++i)
        {
            const std::string baseName = stochastNames[i].empty() ? "x" + std::to_string(i + 1) : stochastNames[i];
            names.push_back("slope_high(" + baseName + ")");
        }

        for (size_t i = 0; i < stochastNames.size(); ++i)
        {
            const std::string baseName = stochastNames[i].empty() ? "x" + std::to_string(i + 1) : stochastNames[i];
            names.push_back("slope_low(" + baseName + ")");
        }

        for (size_t i = 0; i < stochastNames.size(); ++i)
        {
            const std::string baseName = stochastNames[i].empty() ? "x" + std::to_string(i + 1) : stochastNames[i];
            names.push_back("threshold(" + baseName + ")");
        }

        return names;
    }

    ProxyCoefficient PiecewiseLinearProxyMethod::trainValue(const std::vector<Models::ModelSample*>& trainingSamples, const std::vector<double>& proxyValues, const std::vector<std::string>& stochastNames)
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

    double PiecewiseLinearProxyMethod::invokeValue(const std::vector<double>& inputValues, const ProxyCoefficient& proxyCoefficient)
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
}