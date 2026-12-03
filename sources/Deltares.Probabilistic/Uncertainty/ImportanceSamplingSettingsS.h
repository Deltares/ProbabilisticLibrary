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
#pragma once

#include "../Model/RandomSettings.h"
#include "../Model/RunSettings.h"
#include "../Model/RandomSampleSettings.h"

namespace Deltares::Uncertainty
{
    class ImportanceSamplingSettingsS
    {
    public:
        /**
         * \brief Indicates whether correlations should be calculated
         */
        bool CalculateCorrelations = false;

        /**
         * \brief Indicates whether correlations with input variables should be calculated
         */
        bool CalculateInputCorrelations = false;

        /**
         * \brief The minimum number of samples to be examined
         */
        int MinimumSamples = 1000;

        /**
         * \brief The maximum number of samples to be examined
         */
        int MaximumSamples = 10000;

        /**
         * \brief The importance sampling algorithm stops when the calculated variation coefficient is less than this value
         */
        double VariationCoefficient = 0.05;

        /**
         * \brief The probability which is used to check whether the calculation has converged
         */
        double ProbabilityForConvergence = 0.05;

        /**
         * \brief Indicates whether the number of samples should be derived from the variation coefficient at the probability for convergence
         */
        bool DeriveSamplesFromVariationCoefficient = false;

        /**
         * \brief Settings for generating random values
         */
        std::shared_ptr<Deltares::Models::RandomSampleSettings> randomSettings = std::make_shared<Deltares::Models::RandomSampleSettings>();

        /**
         * \brief Quantiles which should be calculated
         */
        std::vector<std::shared_ptr<Statistics::ProbabilityValue>> RequestedQuantiles;

        /**
         * \brief Settings for performing model runs
         */
        std::shared_ptr<Models::RunSettings> RunSettings = std::make_shared<Models::RunSettings>();

        /**
         * \brief Settings for individual stochastic variables, such as the start value
         */
        std::shared_ptr<Reliability::StochastSettingsSet> StochastSet = std::make_shared<Reliability::StochastSettingsSet>();

        /**
         * \brief Reports whether the settings have valid values
         * \param report Report in which the validity is reported
         */
        void validate(Logging::ValidationReport& report) const
        {
            Logging::ValidationSupport::checkMinimumInt(report, 1, MinimumSamples, "minimum samples");
            Logging::ValidationSupport::checkMinimumInt(report, MinimumSamples, MaximumSamples, "maximum samples");

            RunSettings->validate(report);
        }

        /**
         * \brief gets the normalized probability for convergence
         */
        double normalizedProbabilityForConvergence() const
        {
            return std::min(ProbabilityForConvergence, 1.0 - ProbabilityForConvergence);
        }

    private:
        double getStartPointWeight();
    };
}