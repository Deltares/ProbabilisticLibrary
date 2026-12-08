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
#include "StoredObjectHandler.h"
#include "../../Reliability/ConvergenceReport.h"
#include "ProbabilityObjectType.h"

namespace Deltares::Server
{
    /**
     * \brief Handles properties and methods of class ConvergenceReport
     */
    class ConvergenceReportHandler : public StoredObjectHandler<Reliability::ConvergenceReport>
    {
    public:

        std::string GetIdentifier() override
        {
            return ProbabilityObjectTypeConverter::ConvertToString(ProbabilityObjectType::ConvergenceReport);
        }

        double GetValue(const std::shared_ptr<Reliability::ConvergenceReport>& convergence_report, const std::string& property_) override
        {
            if (property_ == "convergence") return convergence_report->Convergence;
            else if (property_ == "fail_fraction") return convergence_report->FailFraction;
            else if (property_ == "fail_weight") return convergence_report->FailWeight;
            else if (property_ == "max_weight") return convergence_report->MaxWeight;
            else if (property_ == "relaxation_factor") return convergence_report->RelaxationFactor;
            else if (property_ == "variance_factor") return convergence_report->VarianceFactor;
            else if (property_ == "z_margin") return convergence_report->ZMargin;
            else return StoredObjectHandler::GetValue(convergence_report, property_);
        }

        void SetValue(const std::shared_ptr<Reliability::ConvergenceReport>& convergence_report, const std::string& property_, double value) override
        {
            if (property_ == "convergence") convergence_report->Convergence = value;
            else if (property_ == "fail_fraction") convergence_report->FailFraction = value;
            else if (property_ == "fail_weight") convergence_report->FailWeight = value;
            else if (property_ == "max_weight") convergence_report->MaxWeight = value;
            else if (property_ == "relaxation_factor") convergence_report->RelaxationFactor = value;
            else if (property_ == "variance_factor") convergence_report->VarianceFactor = value;
            else if (property_ == "z_margin") convergence_report->ZMargin = value;
            else StoredObjectHandler::SetValue(convergence_report, property_, value);
        }

        int GetIntValue(const std::shared_ptr<Reliability::ConvergenceReport>& convergence_report, const std::string& property_) override
        {
            if (property_ == "failed_samples") return convergence_report->FailedSamples;
            else return StoredObjectHandler::GetIntValue(convergence_report, property_);
        }

        void SetIntValue(const std::shared_ptr<Reliability::ConvergenceReport>& convergence_report, const std::string& property_, int value) override
        {
            if (property_ == "failed_samples") convergence_report->FailedSamples = value;
            else return StoredObjectHandler::SetIntValue(convergence_report, property_, value);
        }

        bool GetBoolValue(const std::shared_ptr<Reliability::ConvergenceReport>& convergence_report, const std::string& property_) override
        {
            if (property_ == "is_converged") return convergence_report->IsConverged;
            else return StoredObjectHandler::GetBoolValue(convergence_report, property_);
        }

        void SetBoolValue(const std::shared_ptr<Reliability::ConvergenceReport>& convergence_report, const std::string& property_, bool value) override
        {
            if (property_ == "is_converged") convergence_report->IsConverged = value;
            else StoredObjectHandler::SetBoolValue(convergence_report, property_, value);
        }
    };
}

