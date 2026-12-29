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

#include <algorithm>
#include <cmath>
#include <format>

#include "../Model/UConverter.h"
#include "../Utils/ProbabilisticLibraryException.h"

namespace
{
    bool areClose(const double lhs, const double rhs)
    {
        const double scale = std::max(1.0, std::max(std::abs(lhs), std::abs(rhs)));
        return std::abs(lhs - rhs) <= 1e-12 * scale;
    }
}

namespace Deltares::Proxies
{
    ProxyCoefficientSet LinearGridProxyMethod::train(std::vector<Models::ModelSample*>& trainingSamples,  const std::vector<std::string>& stochastNames, const std::vector<std::string>& outputNames)
    {
        if (trainingSamples.empty())
        {
            throw Reliability::ProbabilisticLibraryException("Proxy training set is empty.");
        }

        samples.clear();
        outputValues.clear();
        zValues.clear();
        gridAxes.clear();
        gridStrides.clear();
        gridSampleIndices.clear();

        const size_t inputCount = trainingSamples.front()->Values.size();
        const size_t outputCount = trainingSamples.front()->OutputValues.size();

        samples.reserve(trainingSamples.size());
        outputValues.reserve(trainingSamples.size());
        zValues.reserve(trainingSamples.size());

        for (const Models::ModelSample* trainingSample : trainingSamples)
        {
            if (trainingSample->Values.size() != inputCount)
            {
                throw Reliability::ProbabilisticLibraryException("Inconsistent input dimension in training samples.");
            }

            if (trainingSample->OutputValues.size() != outputCount)
            {
                throw Reliability::ProbabilisticLibraryException("Inconsistent output dimension in training samples.");
            }

            samples.push_back(trainingSample->Values);
            outputValues.push_back(trainingSample->OutputValues);
            zValues.push_back(trainingSample->Z);
        }

        gridAxes.assign(inputCount, {});
        for (size_t j = 0; j < inputCount; ++j)
        {
            gridAxes[j].reserve(samples.size());
            for (const std::vector<double>& values : samples)
            {
                gridAxes[j].push_back(values[j]);
            }

            std::sort(gridAxes[j].begin(), gridAxes[j].end());
            gridAxes[j].erase(std::unique(gridAxes[j].begin(), gridAxes[j].end(),
                               [](const double a, const double b) { return areClose(a, b); }),
                gridAxes[j].end());
        }

        gridStrides.resize(inputCount, 1);
        size_t totalGridPoints = 1;
        for (size_t j = inputCount; j-- > 0;)
        {
            gridStrides[j] = totalGridPoints;
            totalGridPoints *= gridAxes[j].size();
        }

        if (totalGridPoints != samples.size())
        {
            throw Reliability::ProbabilisticLibraryException("Training samples do not form a complete Cartesian grid.");
        }

        gridSampleIndices.assign(totalGridPoints, InvalidSampleIndex);
        for (size_t i = 0; i < samples.size(); ++i)
        {
            size_t linearIndex = 0;
            for (size_t j = 0; j < inputCount; ++j)
            {
                const std::vector<double>& axis = gridAxes[j];
                const auto it = std::lower_bound(axis.begin(), axis.end(), samples[i][j]);
                if (it == axis.end() || !areClose(*it, samples[i][j]))
                {
                    throw Reliability::ProbabilisticLibraryException("Sample value not found on constructed grid axis.");
                }

                const size_t axisIndex = static_cast<size_t>(it - axis.begin());
                linearIndex += axisIndex * gridStrides[j];
            }

            if (gridSampleIndices[linearIndex] != InvalidSampleIndex)
            {
                throw Reliability::ProbabilisticLibraryException("Duplicate sample detected on grid.");
            }

            gridSampleIndices[linearIndex] = i;
        }

        ProxyCoefficientSet coefficientSet;
        coefficientSet.coefficients.resize(inputCount + outputCount);

        for (size_t i = 0; i < inputCount; i++)
        {
            std::shared_ptr<ProxyCoefficient> coefficient = std::make_shared<ProxyCoefficient>();
            coefficient->name = stochastNames[i];
            coefficient->coefficients = Numeric::Vector1D(samples.size());
            for (size_t j = 0; j < samples.size(); j++)
            {
                coefficient->coefficients(j) = samples[j][i];
            }

            coefficient->valid = true;

            coefficientSet.coefficients[i] = coefficient;
        }

        for (size_t i = 0; i < outputCount; i++)
        {
            std::shared_ptr<ProxyCoefficient> coefficient = std::make_shared<ProxyCoefficient>();
            coefficient->name = outputNames[i];
            coefficient->coefficients = Numeric::Vector1D(outputValues.size());
            for (size_t j = 0; j < outputValues.size(); j++)
            {
                coefficient->coefficients(j) = outputValues[j][i];
            }

            coefficient->valid = true;

            coefficientSet.coefficients[i + inputCount] = coefficient;
        }

        if (outputCount == 0)
        {
            coefficientSet.zCoefficients = std::make_shared<ProxyCoefficient>();
            coefficientSet.zCoefficients->valid = true;
            coefficientSet.zCoefficients->coefficients = Numeric::Vector1D(zValues.size());
            for (size_t j = 0; j < zValues.size(); j++)
            {
                coefficientSet.zCoefficients->coefficients(j) = zValues[j];
            }

            coefficientSet.zCoefficients->valid = true;
        }

        coefficientSet.names.resize(samples.size());
        for (size_t i = 0; i < samples.size(); i++)
        {
            coefficientSet.names[i] = getCoefficientName(stochastNames, samples[i]);
        }

        return coefficientSet;
    }

    void LinearGridProxyMethod::invoke(Models::ModelSample& sample, ProxyCoefficientSet&)
    {
        if (samples.empty())
        {
            throw Reliability::ProbabilisticLibraryException("Grid proxy is not trained.");
        }

        const size_t inputCount = gridAxes.size();
        if (sample.Values.size() != inputCount)
        {
            throw Reliability::ProbabilisticLibraryException("Input dimension does not match trained grid.");
        }

        if (inputCount >= sizeof(size_t) * 8)
        {
            throw Reliability::ProbabilisticLibraryException("Input dimension too large for multilinear interpolation.");
        }

        std::vector<size_t> lowerIndices(inputCount);
        std::vector<size_t> upperIndices(inputCount);
        std::vector<double> fractions(inputCount, 0.0);

        for (size_t j = 0; j < inputCount; ++j)
        {
            const std::vector<double>& axis = gridAxes[j];
            const double value = sample.Values[j];

            if (value <= axis.front())
            {
                lowerIndices[j] = 0;
                upperIndices[j] = 0;
                fractions[j] = 0.0;
            }
            else if (value >= axis.back())
            {
                lowerIndices[j] = axis.size() - 1;
                upperIndices[j] = axis.size() - 1;
                fractions[j] = 0.0;
            }
            else
            {
                const auto upperIt = std::upper_bound(axis.begin(), axis.end(), value);
                const size_t upperIndex = static_cast<size_t>(upperIt - axis.begin());
                const size_t lowerIndex = upperIndex - 1;

                lowerIndices[j] = lowerIndex;
                upperIndices[j] = upperIndex;

                const double lowerValue = axis[lowerIndex];
                const double upperValue = axis[upperIndex];
                const double denominator = upperValue - lowerValue;
                fractions[j] = denominator > 0.0 ? (value - lowerValue) / denominator : 0.0;
            }
        }

        const size_t outputCount = outputValues.front().size();
        sample.OutputValues.assign(outputCount, 0.0);
        sample.Z = 0.0;

        const size_t cornerCount = static_cast<size_t>(1) << inputCount;
        for (size_t mask = 0; mask < cornerCount; ++mask)
        {
            double weight = 1.0;
            size_t linearIndex = 0;

            for (size_t j = 0; j < inputCount; ++j)
            {
                size_t axisIndex = lowerIndices[j];
                if (lowerIndices[j] != upperIndices[j])
                {
                    if ((mask & (static_cast<size_t>(1) << j)) == 0)
                    {
                        weight *= (1.0 - fractions[j]);
                        axisIndex = lowerIndices[j];
                    }
                    else
                    {
                        weight *= fractions[j];
                        axisIndex = upperIndices[j];
                    }
                }

                linearIndex += axisIndex * gridStrides[j];
            }

            if (weight == 0.0)
            {
                continue;
            }

            const size_t sampleIndex = gridSampleIndices[linearIndex];
            if (sampleIndex == InvalidSampleIndex)
            {
                throw Reliability::ProbabilisticLibraryException("Grid corner sample missing for interpolation.");
            }

            for (size_t k = 0; k < outputCount; ++k)
            {
                sample.OutputValues[k] += weight * outputValues[sampleIndex][k];
            }

            sample.Z += weight * zValues[sampleIndex];
        }
    }

    ProxyCoefficient LinearGridProxyMethod::trainValue(const std::vector<Models::ModelSample*>&, const std::vector<double>&)
    {
        return {};
    }

    double LinearGridProxyMethod::invokeValue(const std::vector<double>&, const ProxyCoefficient&)
    {
        return std::nan("");
    }

    std::vector<std::string> LinearGridProxyMethod::getCoefficientNames(const std::vector<std::string>& stochastNames)
    {
        std::vector<std::string> names;
        names.reserve(stochastNames.size());

        for (size_t i = 0; i < stochastNames.size(); ++i)
        {
            const std::string baseName = stochastNames[i].empty() ? "x" + std::to_string(i + 1) : stochastNames[i];
            names.push_back(baseName);
        }

        return names;
    }

    std::string LinearGridProxyMethod::getCoefficientName(const std::vector<std::string>& stochastNames, std::vector<double>& values)
    {
        std::string name;

        for (size_t k = 0; k < values.size(); k++)
        {
            if (k > 0)
            {
                name += ", ";
            }

            name += stochastNames[k] + " = " + std::format("{:.5g}", values[k]);
        }

        return name;
    }
}