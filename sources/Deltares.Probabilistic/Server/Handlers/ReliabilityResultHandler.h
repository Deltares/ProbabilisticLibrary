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
#include "DerivedObjectHandler.h"
#include "../../Reliability/ReliabilityResult.h"
#include "ProbabilityObjectType.h"

namespace Deltares::Server
{
    /**
     * \brief Handles properties and methods of class ReliabilityResult
     */
    class ReliabilityResultHandler : public DerivedObjectHandler<Reliability::ReliabilityResult, Models::ConvergenceResult>
    {
    public:

        std::string GetIdentifier() override
        {
            return ProbabilityObjectTypeConverter::ConvertToString(ProbabilityObjectType::ReliabilityResult);
        }

        double GetValue(const std::shared_ptr<Reliability::ReliabilityResult>& result, const std::string& property_) override
        {
            if (property_ == "reliability_index") return result->Reliability;
            else if (property_ == "convergence") return std::isnan(result->ConvBeta) ? result->Variation : result->ConvBeta;
            else if (property_ == "variation") return result->Variation;
            else if (property_ == "contribution") return result->Contribution;
            else if (property_ == "low_reliability") return result->LowReliability;
            else if (property_ == "high_reliability") return result->HighReliability;
            else return DerivedObjectHandler::GetValue(result, property_);
        }

        void SetValue(const std::shared_ptr<Reliability::ReliabilityResult>& result, const std::string& property_, double value) override
        {
            if (property_ == "reliability_index") result->Reliability = value;
            else if (property_ == "convergence") result->ConvBeta = value;
            else if (property_ == "variation") result->Variation = value;
            else if (property_ == "contribution") result->Contribution = value;
            else DerivedObjectHandler::SetValue(result, property_, value);
        }
    };
}

