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
#include "DoubleProxyTrainer.h"

namespace Deltares::Proxies
{
    std::vector<Models::ModelSample> DoubleProxyTrainer::getTrainingSet()
    {
        const int nStochasts = uConverter->getVaryingStochastCount();
        std::vector<Models::ModelSample> samples;
        samples.reserve(static_cast<size_t>(1 + 2 * nStochasts));

        std::vector<double> center(nStochasts);
        for (int j = 0; j < nStochasts; ++j)
        {
            center[j] = getUValue(QualitativeValue::Medium);
        }
        samples.push_back(createSampleFromU(center));

        for (int i = 0; i < nStochasts; ++i)
        {
            std::vector<double> high = center;
            std::vector<double> low = center;

            high[i] = getUValue(QualitativeValue::High);
            low[i] = getUValue(QualitativeValue::Low);

            samples.push_back(createSampleFromU(high));
            samples.push_back(createSampleFromU(low));
        }

        return samples;
    }
}
