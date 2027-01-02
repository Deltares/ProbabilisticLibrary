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
#include "ProbabilityObjectType.h"
#include "../../Utils/ProbabilisticLibraryException.h"

namespace Deltares::Server
{
    std::string ProbabilityObjectTypeConverter::ConvertToString(const ProbabilityObjectType type)
    {
        using Server::ProbabilityObjectType;

        switch (type)
        {
        case ProbabilityObjectType::ProbabilityValue: return "probability_value";
        case ProbabilityObjectType::Project: return "project";
        case ProbabilityObjectType::LimitStateFunction: return "limit_state_function";
        case ProbabilityObjectType::CombinedLimitStateFunction: return "combined_limit_state_function";
        case ProbabilityObjectType::ProbabilityLimitStateFunction: return "probability_limit_state_function";
        case ProbabilityObjectType::Stochast: return "stochast";
        case ProbabilityObjectType::DiscreteValue: return "discrete_value";
        case ProbabilityObjectType::HistogramValue: return "histogram_value";
        case ProbabilityObjectType::FragilityValue: return "fragility_value";
        case ProbabilityObjectType::ContributingStochast: return "contributing_stochast";
        case ProbabilityObjectType::ConditionalValue: return "conditional_value";
        case ProbabilityObjectType::CorrelationMatrix: return "correlation_matrix";
        case ProbabilityObjectType::Scenario: return "scenario";
        case ProbabilityObjectType::Settings: return "settings";
        case ProbabilityObjectType::StochastSettings: return "stochast_settings";
        case ProbabilityObjectType::StochastPoint: return "stochast_point";
        case ProbabilityObjectType::DesignPoint: return "design_point";
        case ProbabilityObjectType::Alpha: return "alpha";
        case ProbabilityObjectType::FragilityCurve: return "fragility_curve";
        case ProbabilityObjectType::FragilityCurveProject: return "fragility_curve_project";
        case ProbabilityObjectType::FragilityCurveSettings: return "fragility_curve_settings";
        case ProbabilityObjectType::CombineProject: return "combine_project";
        case ProbabilityObjectType::CombineSettings: return "combine_settings";
        case ProbabilityObjectType::ExcludingCombineProject: return "excluding_combine_project";
        case ProbabilityObjectType::ExcludingCombineSettings: return "excluding_combine_settings";
        case ProbabilityObjectType::SelfCorrelationMatrix: return "self_correlation_matrix";
        case ProbabilityObjectType::UncertaintyProject: return "uncertainty_project";
        case ProbabilityObjectType::UncertaintySettings: return "uncertainty_settings";
        case ProbabilityObjectType::UncertaintyResult: return "uncertainty_result";
        case ProbabilityObjectType::SensitivityProject: return "sensitivity_project";
        case ProbabilityObjectType::SensitivitySettings: return "sensitivity_settings";
        case ProbabilityObjectType::SensitivityResult: return "sensitivity_result";
        case ProbabilityObjectType::SensitivityValue: return "sensitivity_value";
        case ProbabilityObjectType::LengthEffectProject: return "length_effect_project";
        case ProbabilityObjectType::RunProject: return "run_project";
        case ProbabilityObjectType::RunProjectSettings: return "run_project_settings";
        case ProbabilityObjectType::ReliabilityResult: return "reliability_result";
        case ProbabilityObjectType::ConvergenceResult: return "convergence_result";
        case ProbabilityObjectType::CopulaCorrelation: return "copula_correlation";
        case ProbabilityObjectType::ConvergenceReport: return "convergence_report";
        case ProbabilityObjectType::ProxySettings: return "proxy_settings";
        case ProbabilityObjectType::ProxyCoefficient: return "proxy_coefficient";
        case ProbabilityObjectType::ProxyCoefficientSet: return "proxy_coefficients";
        case ProbabilityObjectType::ProxyModelProject: return "proxy_model_project";
        case ProbabilityObjectType::ProxyReliabilityProject: return "proxy_reliability_project";
        case ProbabilityObjectType::ProxyRunProject: return "proxy_run_project";
        default: throw Reliability::ProbabilisticLibraryException("probability object type");
        }
    }
}
