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
#include "ExperimentalDesignProxyTrainer.h"

#include <cmath>

#include "../Utils/ProbabilisticLibraryException.h"

namespace Deltares::Proxies
{
    std::vector<Models::ModelSample> ExperimentalDesignProxyTrainer::getTrainingSet()
    {
        const int nStochasts = uConverter->getStochastCount();
        const int combinations = 1 << nStochasts;

        std::vector<std::vector<bool>> filters = getFilters(nStochasts);
        std::vector<Models::ModelSample> samples;
        samples.reserve(static_cast<size_t>(1 + combinations));

        std::vector<double> center(nStochasts);
        for (int j = 0; j < nStochasts; ++j)
        {
            center[j] = getUValue(QualitativeValue::Medium);
        }
        samples.push_back(createSampleFromU(center));

        for (int i = 0; i < combinations; ++i)
        {
            std::vector<QualitativeValue> inputRecord(nStochasts, QualitativeValue::Low);
            for (int j = 0; j < nStochasts; ++j)
            {
                const bool high = ((i / (1 << (nStochasts - j - 1))) % 2) == 1;
                inputRecord[j] = high ? QualitativeValue::High : QualitativeValue::Low;
            }

            if (isExperimentalDesign(inputRecord, filters))
            {
                std::vector<double> u(nStochasts);
                for (int j = 0; j < nStochasts; ++j)
                {
                    u[j] = getUValue(inputRecord[j]);
                }
                samples.push_back(createSampleFromU(u));
            }
        }

        return samples;
    }

    bool ExperimentalDesignProxyTrainer::isExperimentalDesign(const std::vector<QualitativeValue>& input,
                                                               const std::vector<std::vector<bool>>& filters)
    {
        for (const auto& filter : filters)
        {
            int product = 1;
            for (size_t i = 0; i < input.size(); ++i)
            {
                if (filter[i])
                {
                    product *= input[i] == QualitativeValue::Low ? -1 : 1;
                }
            }

            if (product == -1)
            {
                return false;
            }
        }

        return true;
    }

    std::vector<std::vector<bool>> ExperimentalDesignProxyTrainer::getFilters(const int number)
    {
        std::vector<std::vector<bool>> filters;
        std::vector<std::vector<bool>> generators = getGenerators(number);

        const int combinations = 1 << static_cast<int>(generators.size());
        for (int i = 0; i < combinations; ++i)
        {
            std::vector<std::vector<bool>> factors;

            for (size_t j = 0; j < generators.size(); ++j)
            {
                const bool isOdd = ((i / (1 << (static_cast<int>(generators.size()) - static_cast<int>(j) - 1))) % 2) == 1;
                if (isOdd)
                {
                    factors.push_back(generators[j]);
                }
            }

            if (!factors.empty())
            {
                filters.push_back(multiplyGenerators(factors));
            }
        }

        return filters;
    }

    std::vector<bool> ExperimentalDesignProxyTrainer::multiplyGenerators(const std::vector<std::vector<bool>>& generators)
    {
        std::vector<bool> multiplied(generators.front().size(), false);

        for (size_t i = 0; i < multiplied.size(); ++i)
        {
            bool add = false;
            for (const auto& generator : generators)
            {
                if (generator[i])
                {
                    add = !add;
                }
            }
            multiplied[i] = add;
        }

        return multiplied;
    }

    std::vector<std::vector<bool>> ExperimentalDesignProxyTrainer::getGenerators(const int number)
    {
        const int count = static_cast<int>(std::log2(static_cast<double>(number))) + 1;

        std::vector<std::vector<bool>> filters;

        if (number >= 3 && number <= 4)
        {
            std::vector<bool> values(number, true);
            filters.push_back(values);
        }
        else
        {
            for (int i = 0; i < number - count; ++i)
            {
                const std::vector<int> exceptions = getExceptionValues(count, i);
                std::vector<bool> values(count, true);
                for (int index : exceptions)
                {
                    if (index >= 0 && index < count)
                    {
                        values[index] = false;
                    }
                }

                std::vector<bool> appendValues(number - count, false);
                if (i >= 0 && i < number - count)
                {
                    appendValues[i] = true;
                }

                values.insert(values.end(), appendValues.begin(), appendValues.end());
                filters.push_back(values);
            }
        }

        return filters;
    }

    std::vector<int> ExperimentalDesignProxyTrainer::getExceptionValues(const int size, const int index)
    {
        std::vector<std::vector<int>> values;

        for (int i = 0; i <= size; ++i)
        {
            values.push_back({size - i - 1});
        }

        if (static_cast<int>(values.size()) > index)
        {
            return values[index];
        }

        for (int i = 0; i < size; ++i)
        {
            for (int j = i + 1; j < size; ++j)
            {
                values.push_back({size - i - 1, size - j - 1});
            }
        }

        if (static_cast<int>(values.size()) > index)
        {
            return values[index];
        }

        for (int i = 0; i < size; ++i)
        {
            for (int j = i + 1; j < size; ++j)
            {
                for (int k = j + 1; k < size; ++k)
                {
                    values.push_back({size - i - 1, size - j - 1, size - k - 1});
                }
            }
        }

        if (static_cast<int>(values.size()) > index)
        {
            return values[index];
        }

        for (int i = 0; i < size; ++i)
        {
            for (int j = i + 1; j < size; ++j)
            {
                for (int k = j + 1; k < size; ++k)
                {
                    for (int l = k + 1; l < size; ++l)
                    {
                        values.push_back({size - i - 1, size - j - 1, size - k - 1, size - l - 1});
                    }
                }
            }
        }

        if (static_cast<int>(values.size()) > index)
        {
            return values[index];
        }

        throw Reliability::ProbabilisticLibraryException("Experimental design out of range.");
    }
}
