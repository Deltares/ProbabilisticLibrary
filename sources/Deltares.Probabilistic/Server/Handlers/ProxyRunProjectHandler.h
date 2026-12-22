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
#include "RunProjectHandler.h"
#include "ProxySettingsHandler.h"
#include "EvaluationHandler.h"
#include "../../Reliability/ProxyRunProject.h"

namespace Deltares::Server
{
    class ProxyRunProjectHandler : public StoredObjectHandler<Reliability::ProxyRunProject>
    {
    public:
        RunProjectHandler* runProjectHandler = nullptr;
        ProxySettingsHandler* proxySettingsHandler = nullptr;
        EvaluationHandler* evaluationHandler = nullptr;

        std::string GetIdentifier() override
        {
            return ProbabilityObjectTypeConverter::ConvertToString(ProbabilityObjectType::ProxyRunProject);
        }

        int GetIdValue(const std::shared_ptr<Reliability::ProxyRunProject>& project, const std::string& property_) override
        {
            if (property_ == "run_project") return runProjectHandler->GetObjectId(project->runProject);
            else if (property_ == "proxy_settings") return proxySettingsHandler->GetObjectId(project->proxySettings);
            else if (property_ == "evaluation") return evaluationHandler->GetObjectId(project->evaluation);
            else return StoredObjectHandler::GetIdValue(project, property_);
        }

        int GetIntValue(const std::shared_ptr<Reliability::ProxyRunProject>& project, const std::string& property_) override
        {
            if (property_ == "total_model_runs") return project->modelRuns;
            else return StoredObjectHandler::GetIntValue(project, property_);
        }

        void SetIntValue(const std::shared_ptr<Reliability::ProxyRunProject>& project, const std::string& property_, int value) override
        {
            if (property_ == "run_project")
            {
                auto runProject = runProjectHandler->GetObject(value);
                if (!runProject) throw Reliability::ProbabilisticLibraryException("Unknown run project.");
                project->runProject = runProject;
            }
            else if (property_ == "proxy_settings")
            {
                auto settings = proxySettingsHandler->GetObject(value);
                if (!settings) throw Reliability::ProbabilisticLibraryException("Unknown proxy settings.");
                project->proxySettings = settings;
            }
            else StoredObjectHandler::SetIntValue(project, property_, value);
        }

        double GetValue(const std::shared_ptr<Reliability::ProxyRunProject>& project, const std::string& property_) override
        {
            if (property_ == "z_tolerance") return project->zTolerance;
            else return StoredObjectHandler::GetValue(project, property_);
        }

        void SetValue(const std::shared_ptr<Reliability::ProxyRunProject>& project, const std::string& property_, double value) override
        {
            if (property_ == "z_tolerance") project->zTolerance = value;
            else StoredObjectHandler::SetValue(project, property_, value);
        }

        bool GetBoolValue(const std::shared_ptr<Reliability::ProxyRunProject>& project, const std::string& property_) override
        {
            if (property_ == "converged") return project->converged;
            else return StoredObjectHandler::GetBoolValue(project, property_);
        }

        void Execute(const std::shared_ptr<Reliability::ProxyRunProject>& project, const std::string& method_) override
        {
            if (method_ == "run") project->run();
            else if (method_ == "stop") project->stop();
            else StoredObjectHandler::Execute(project, method_);
        }
    };
}