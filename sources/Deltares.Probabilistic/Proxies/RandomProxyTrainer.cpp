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

#include "../Model/RandomSampleGenerator.h"

namespace Deltares::Proxies
{
    std::vector<Models::ModelSample> RandomProxyTrainer::getTrainingSet()
    {
        const int sampleCount = settings.NumberOfRuns;

        auto randomSettings = std::make_shared<Models::RandomSampleSettings>();
        randomSettings->Seed = settings.Seed;
        randomSettings->SkipUnvaryingParameters = false;
        uConverter->updateStochastSettings(randomSettings->StochastSet);
        Models::RandomSampleGenerator generator(randomSettings, randomSettings->StochastSet);

        std::vector<Models::ModelSample> samples;
        samples.reserve(static_cast<size_t>(sampleCount));

        for (int i = 0; i < sampleCount; ++i)
        {
            Models::Sample u = generator.getRandomSample();
            for (double& value : u.Values)
            {
                value *= settings.VarianceFactor;
            }
            samples.push_back(createSampleFromU(u.Values));
        }

        return samples;
    }
}
