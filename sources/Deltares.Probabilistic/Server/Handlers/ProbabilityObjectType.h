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

#include <string>

namespace Deltares::Server
{
    enum class ProbabilityObjectType {
        ProbabilityValue,
        Project,
        LimitStateFunction,
        CombinedLimitStateFunction,
        ProbabilityLimitStateFunction,
        Stochast,
        DiscreteValue,
        HistogramValue,
        FragilityValue,
        ContributingStochast,
        ConditionalValue,
        CorrelationMatrix,
        Scenario,
        Settings,
        StochastSettings,
        StochastPoint,
        DesignPoint,
        Alpha,
        FragilityCurve,
        FragilityCurveProject,
        FragilityCurveSettings,
        CombineProject,
        CombineSettings,
        ExcludingCombineProject,
        ExcludingCombineSettings,
        SelfCorrelationMatrix,
        UncertaintyProject,
        UncertaintySettings,
        UncertaintyResult,
        SensitivityProject,
        SensitivitySettings,
        SensitivityResult,
        SensitivityValue,
        LengthEffectProject,
        RunProject,
        RunProjectSettings,
        ReliabilityResult,
        ConvergenceResult,
        CopulaCorrelation,
        ConvergenceReport,
        ProxySettings,
        ProxyCoefficient,
        ProxyCoefficientSet,
        ProxyModelProject,
        ProxyReliabilityProject,
        ProxyRunProject,
    };

    /// <summary>
    /// Helper class for ProjectHandler
    /// </summary>
    class ProbabilityObjectTypeConverter
    {
    public:
        /// <summary>
        /// Converts a probability object type to string
        /// </summary>
        /// <param name="type"> type to be converted </param>
        /// <returns> type converted to string </returns>
        static std::string ConvertToString(const ProbabilityObjectType type);
    };
}
