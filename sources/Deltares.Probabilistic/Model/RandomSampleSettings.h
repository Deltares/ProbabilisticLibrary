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

#include "RandomSettings.h"
#include "../Reliability/StochastSettingsSet.h"

namespace Deltares::Models
{
    /**
     * \brief Settings for generating random samples
     */
    class RandomSampleSettings : public RandomSettings
    {
    public:
        /**
         * \brief Indicates whether random sequences are always the same for stochastic variables with the same names
         */
        bool IsStochastRepeatableRandom = false;

        /**
         * \brief Indicates whether a dummy random value is generated for non-varying variables (true) or not (false)
         * \remark Skipping unvarying parameters is useful when changing a variable from varying to non-varying. Then the same random values are generated for other (varying) variables.
         */
        bool SkipUnvaryingParameters = true;

        /**
         * \brief Settings for individual stochastic variables
         */
        std::shared_ptr<Reliability::StochastSettingsSet> StochastSet = std::make_shared<Reliability::StochastSettingsSet>();
    };
}

