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
#include "RandomProxyTrainer.h"

#include <cstdint>

#include "../Statistics/StandardNormal.h"

namespace Deltares::Proxies
{
    std::vector<Models::ModelSample> RandomProxyTrainer::getTrainingSet()
    {
        const int nStochasts = uConverter->getStochastCount();
        const int sampleCount = settings.NumberOfRuns;

        uint64_t state = static_cast<uint64_t>(settings.Seed) + 1ULL;
        auto next01 = [&state]()
        {
            state = state * 6364136223846793005ULL + 1ULL;
            const uint64_t mantissa = (state >> 11) & ((1ULL << 53) - 1ULL);
            return static_cast<double>(mantissa) / static_cast<double>(1ULL << 53);
        };

        std::vector<Models::ModelSample> samples;
        samples.reserve(static_cast<size_t>(sampleCount));

        for (int i = 0; i < sampleCount; ++i)
        {
            std::vector<double> u(nStochasts);
            for (int j = 0; j < nStochasts; ++j)
            {
                u[j] = Statistics::StandardNormal::getUFromP(next01()) * settings.VarianceFactor;
            }
            samples.push_back(createSampleFromU(u));
        }

        return samples;
    }
}
