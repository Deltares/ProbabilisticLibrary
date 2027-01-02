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

#include "DerivedObjectHandler.h"
#include "RunProjectHandler.h"
#include "EvaluationHandler.h"
#include "../../Proxies/ProxyRunProject.h"

namespace Deltares::Server
{
    class ProxyRunProjectHandler : public DerivedObjectHandler<Proxies::ProxyRunProject, Proxies::ProxyModelProject>
    {
    public:
        RunProjectHandler* runProjectHandler = nullptr;
        EvaluationHandler* evaluationHandler = nullptr;

        std::string GetIdentifier() override
        {
            return ProbabilityObjectTypeConverter::ConvertToString(ProbabilityObjectType::ProxyRunProject);
        }

        int GetIdValue(const std::shared_ptr<Proxies::ProxyRunProject>& project, const std::string& property_) override
        {
            if (property_ == "run_project") return runProjectHandler->GetObjectId(project->runProject);
            else if (property_ == "evaluation") return evaluationHandler->GetObjectId(project->evaluation);
            else return DerivedObjectHandler::GetIdValue(project, property_);
        }

        void SetIntValue(const std::shared_ptr<Proxies::ProxyRunProject>& project, const std::string& property_, int value) override
        {
            if (property_ == "run_project") project->runProject = runProjectHandler->GetObject(value);
            else DerivedObjectHandler::SetIntValue(project, property_, value);
        }
    };
}