// Copyright (C) Stichting Deltares. All rights reserved.
//
#include "LinearGridProxyTrainer.h"

#include <algorithm>
#include <cmath>
#include <limits>

#include "../Reliability/StochastSettingsSet.h"
#include "../Utils/ProbabilisticLibraryException.h"

namespace Deltares::Proxies
{
    std::vector<Models::ModelSample> LinearGridProxyTrainer::getTrainingSet()
    {
        const int nStochasts = uConverter->getVaryingStochastCount();

        if (!settings.StochastSettings.empty())
        {
            if (!uConverter->supportsCartesianXGrid())
            {
                throw Reliability::ProbabilisticLibraryException("X-space proxy grids do not support conditional or fully correlated stochasts.");
            }
            for (const auto& stochast : settings.StochastSettings)
            {
                if (!stochast || !stochast->stochast)
                {
                    throw Reliability::ProbabilisticLibraryException("Proxy grid stochast settings must identify a stochast.");
                }
            }
            auto stochastSet = std::make_shared<Reliability::StochastSettingsSet>();
            stochastSet->stochastSettings = settings.StochastSettings;
            uConverter->updateStochastSettings(stochastSet);

            size_t combinations = 1;
            for (const auto& stochast : stochastSet->VaryingStochastSettings)
            {
                auto values = stochast->ProxyGridValues;
                if (values.empty() || !std::all_of(values.begin(), values.end(), [](double value) { return std::isfinite(value); }))
                {
                    throw Reliability::ProbabilisticLibraryException("Each varying stochast must have finite proxy grid values.");
                }
                std::sort(values.begin(), values.end());
                for (size_t i = 1; i < values.size(); ++i)
                {
                    const double scale = std::max(1.0, std::max(std::abs(values[i - 1]), std::abs(values[i])));
                    if (values[i] - values[i - 1] <= 1e-12 * scale)
                    {
                        throw Reliability::ProbabilisticLibraryException("Proxy grid values must be distinct.");
                    }
                }
                if (combinations > std::numeric_limits<size_t>::max() / values.size())
                {
                    throw Reliability::ProbabilisticLibraryException("Proxy grid has too many combinations.");
                }
                combinations *= values.size();
            }

            Models::Sample origin(nStochasts);
            const std::vector<double> baseValues = uConverter->getXValues(origin);
            std::vector<Models::ModelSample> samples;
            samples.reserve(combinations);
            for (size_t combination = 0; combination < combinations; ++combination)
            {
                size_t state = combination;
                std::vector<double> x = baseValues;
                for (size_t dimension = stochastSet->VaryingStochastSettings.size(); dimension-- > 0;)
                {
                    const auto& stochast = stochastSet->VaryingStochastSettings[dimension];
                    const auto& values = stochast->ProxyGridValues;
                    x[stochast->StochastIndex] = values[state % values.size()];
                    state /= values.size();
                }
                samples.emplace_back(x);
            }
            return samples;
        }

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