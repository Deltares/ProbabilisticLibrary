// Copyright (C) Stichting Deltares. All rights reserved.
//
#include "LinearGridProxyTrainer.h"

namespace Deltares::Proxies
{
    std::vector<Models::ModelSample> LinearGridProxyTrainer::getTrainingSet()
    {
        const int nStochasts = uConverter->getVaryingStochastCount();

        const std::vector<double> levels =
        {
            getUValue(QualitativeValue::Low),
            getUValue(QualitativeValue::Medium),
            getUValue(QualitativeValue::High)
        };

        size_t combinations = 1;
        for (int i = 0; i < nStochasts; ++i)
        {
            combinations *= levels.size();
        }

        std::vector<Models::ModelSample> samples;
        samples.reserve(combinations == 0 ? 1 : combinations);

        if (nStochasts == 0)
        {
            samples.push_back(createSampleFromU({}));
            return samples;
        }

        for (size_t combination = 0; combination < combinations; ++combination)
        {
            size_t state = combination;
            std::vector<double> u(static_cast<size_t>(nStochasts));

            for (int dimension = nStochasts - 1; dimension >= 0; --dimension)
            {
                const size_t levelIndex = state % levels.size();
                u[static_cast<size_t>(dimension)] = levels[levelIndex];
                state /= levels.size();
            }

            samples.push_back(createSampleFromU(u));
        }

        return samples;
    }
}