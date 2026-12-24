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
#include "FirstOrderLinearProxyMethod.h"

#include "../Math/Matrix.h"
#include "../Math/Vector1D.h"

namespace Deltares::Proxies
{
    std::vector<std::string> FirstOrderLinearProxyMethod::getCoefficientNames(const std::vector<std::string>& stochastNames)
    {
        std::vector<std::string> names;
        names.reserve(1 + stochastNames.size());
        names.push_back("constant");

        for (size_t i = 0; i < stochastNames.size(); ++i)
        {
            const std::string baseName = stochastNames[i].empty() ? "x" + std::to_string(i + 1) : stochastNames[i];
            names.push_back("linear(" + baseName + ")");
        }

        return names;
    }

    ProxyCoefficient FirstOrderLinearProxyMethod::trainValue(const std::vector<Models::ModelSample*>& trainingSamples,
        const std::vector<double>& proxyValues,
        const std::vector<std::string>& stochastNames)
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

    double FirstOrderLinearProxyMethod::invokeValue(const std::vector<double>& inputValues, const ProxyCoefficient& proxyCoefficient)
    {
        double z = proxyCoefficient.coefficients(0);
        for (size_t j = 0; j < inputValues.size(); j++)
        {
            z += inputValues[j] * proxyCoefficient.coefficients(j + 1);
        }

        return z;
    }
}