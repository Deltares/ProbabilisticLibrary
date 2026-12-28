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

#include "StoredObjectHandler.h"
#include "ReliabilityProjectHandler.h"
#include "ProxySettingsHandler.h"
#include "ProxyCoefficientSetHandler.h"
#include "../../Reliability/ProxyReliabilityProject.h"

namespace Deltares::Server
{
    class ProxyReliabilityProjectHandler : public StoredObjectHandler<Reliability::ProxyReliabilityProject>
    {
    public:
        ReliabilityProjectHandler* reliabilityProjectHandler = nullptr;
        ProxySettingsHandler* proxySettingsHandler = nullptr;
        ProxyCoefficientSetHandler* proxyCoefficientSetHandler = nullptr;
        DesignPointHandler* designPointHandler = nullptr;

        std::string GetIdentifier() override
        {
            return ProbabilityObjectTypeConverter::ConvertToString(ProbabilityObjectType::ProxyReliabilityProject);
        }

        int GetIdValue(const std::shared_ptr<Reliability::ProxyReliabilityProject>& project, const std::string& property_) override
        {
            if (property_ == "reliability_project") return reliabilityProjectHandler->GetObjectId(project->reliabilityProject);
            else if (property_ == "proxy_settings") return proxySettingsHandler->GetObjectId(project->proxySettings);
            else if (property_ == "proxy_coefficients") return proxyCoefficientSetHandler->GetObjectId(project->proxyCoefficients);
            else if (property_ == "design_point") return designPointHandler->GetObjectId(project->designPoint);
            else if (property_ == "low_design_point") return designPointHandler->GetObjectId(project->lowDesignPoint);
            else if (property_ == "high_design_point") return designPointHandler->GetObjectId(project->highDesignPoint);
            else return StoredObjectHandler::GetIdValue(project, property_);
        }

        int GetIntValue(const std::shared_ptr<Reliability::ProxyReliabilityProject>& project, const std::string& property_) override
        {
            if (property_ == "total_model_runs") return project->modelRuns;
            else return StoredObjectHandler::GetIntValue(project, property_);
        }

        void SetIntValue(const std::shared_ptr<Reliability::ProxyReliabilityProject>& project, const std::string& property_, int value) override
        {
            if (property_ == "reliability_project") project->reliabilityProject = reliabilityProjectHandler->GetObject(value);
            else if (property_ == "proxy_settings") project->proxySettings = proxySettingsHandler->GetObject(value);
            else if (property_ == "proxy_coefficients") project->proxyCoefficients = proxyCoefficientSetHandler->GetObject(value);
            else StoredObjectHandler::SetIntValue(project, property_, value);
        }

        double GetValue(const std::shared_ptr<Reliability::ProxyReliabilityProject>& project, const std::string& property_) override
        {
            if (property_ == "uncertainty_offset") return project->uncertaintyOffset;
            else return StoredObjectHandler::GetValue(project, property_);
        }

        void SetValue(const std::shared_ptr<Reliability::ProxyReliabilityProject>& project, const std::string& property_, double value) override
        {
            if (property_ == "uncertainty_offset") project->uncertaintyOffset = value;
            else StoredObjectHandler::SetValue(project, property_, value);
        }

        bool GetBoolValue(const std::shared_ptr<Reliability::ProxyReliabilityProject>& project, const std::string& property_) override
        {
            if (property_ == "converged") return project->converged;
            else return StoredObjectHandler::GetBoolValue(project, property_);
        }

        void Execute(const std::shared_ptr<Reliability::ProxyReliabilityProject>& project, const std::string& method_) override
        {
            if (method_ == "run") project->run();
            else if (method_ == "stop") project->reliabilityProject->stop();
            else StoredObjectHandler::Execute(project, method_);
        }
    };
}
