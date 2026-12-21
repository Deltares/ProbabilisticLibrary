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
#include "LinearGridProxyMethod.h"

#include <cmath>
#include <limits>

#include "../Utils/ProbabilisticLibraryException.h"

namespace Deltares::Proxies
{
    ProxyCoefficients LinearGridProxyMethod::train(std::vector<Models::ModelSample*>& trainingSamples)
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

    void LinearGridProxyMethod::invoke(Models::ModelSample& sample, ProxyCoefficients&)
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

    ProxyCoefficient LinearGridProxyMethod::trainValue(const std::vector<Models::ModelSample*>&,
        const std::vector<double>&)
    {
        return {};
    }

    double LinearGridProxyMethod::invokeValue(const std::vector<double>&, const ProxyCoefficient&)
    {
        return std::nan("");
    }
}