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
#include "../../Reliability/ProxyReliabilityProject.h"

namespace Deltares::Server
{
    class ProxyReliabilityProjectHandler : public StoredObjectHandler<Reliability::ProxyReliabilityProject>
    {
    public:
        ReliabilityProjectHandler* reliabilityProjectHandler = nullptr;
        ProxySettingsHandler* proxySettingsHandler = nullptr;
        DesignPointHandler* designPointHandler = nullptr;

        std::string GetIdentifier() override
        {
            return ProbabilityObjectTypeConverter::ConvertToString(ProbabilityObjectType::ProxyReliabilityProject);
        }

        int GetIdValue(const std::shared_ptr<Reliability::ProxyReliabilityProject>& project, const std::string& property_) override
        {
            if (property_ == "reliability_project") return reliabilityProjectHandler->GetObjectId(project->reliabilityProject);
            else if (property_ == "proxy_settings") return proxySettingsHandler->GetObjectId(project->proxySettings);
            else if (property_ == "design_point") return designPointHandler->GetObjectId(project->designPoint);
            else if (property_ == "low_design_point") return designPointHandler->GetObjectId(project->lowDesignPoint);
            else if (property_ == "high_design_point") return designPointHandler->GetObjectId(project->highDesignPoint);
            else return StoredObjectHandler::GetIdValue(project, property_);
        }

        int GetIntValue(const std::shared_ptr<Reliability::ProxyReliabilityProject>& project, const std::string& property_) override
        {
            if (property_ == "iteration") return project->iteration;
            else if (property_ == "total_model_runs") return project->modelRuns;
            else if (property_ == "design_points_count") return static_cast<int>(project->designPoints.size());
            else return StoredObjectHandler::GetIntValue(project, property_);
        }

        void SetIntValue(const std::shared_ptr<Reliability::ProxyReliabilityProject>& project, const std::string& property_, int value) override
        {
            if (property_ == "reliability_project")
            {
                auto reliabilityProject = reliabilityProjectHandler->GetObject(value);
                if (!reliabilityProject) throw Reliability::ProbabilisticLibraryException("Unknown reliability project.");
                project->reliabilityProject = reliabilityProject;
            }
            else if (property_ == "proxy_settings")
            {
                auto settings = proxySettingsHandler->GetObject(value);
                if (!settings) throw Reliability::ProbabilisticLibraryException("Unknown proxy settings.");
                project->proxySettings = settings;
            }
            else if (property_ == "initial_design_point")
            {
                auto point = designPointHandler->GetObject(value);
                if (value != 0 && !point) throw Reliability::ProbabilisticLibraryException("Unknown initial design point.");
                project->initialDesignPoint = point;
            }
            else if (property_ == "iteration") project->iteration = value;
            else StoredObjectHandler::SetIntValue(project, property_, value);
        }

        double GetValue(const std::shared_ptr<Reliability::ProxyReliabilityProject>& project, const std::string& property_) override
        {
            if (property_ == "z_tolerance") return project->zTolerance;
            else if (property_ == "uncertainty_offset") return project->uncertaintyOffset;
            else return StoredObjectHandler::GetValue(project, property_);
        }

        void SetValue(const std::shared_ptr<Reliability::ProxyReliabilityProject>& project, const std::string& property_, double value) override
        {
            if (property_ == "z_tolerance") project->zTolerance = value;
            else StoredObjectHandler::SetValue(project, property_, value);
        }

        bool GetBoolValue(const std::shared_ptr<Reliability::ProxyReliabilityProject>& project, const std::string& property_) override
        {
            if (property_ == "converged") return project->converged;
            else return StoredObjectHandler::GetBoolValue(project, property_);
        }

        void SetBoolValue(const std::shared_ptr<Reliability::ProxyReliabilityProject>& project, const std::string& property_, bool value) override
        {
            if (property_ == "update_required") project->updateRequired = value;
            else if (property_ == "callback_failed") project->callbackFailed = value;
            else StoredObjectHandler::SetBoolValue(project, property_, value);
        }

        int GetIndexedIdValue(const std::shared_ptr<Reliability::ProxyReliabilityProject>& project, const std::string& property_, int index) override
        {
            if (property_ == "design_points") return designPointHandler->GetObjectId(project->designPoints.at(index));
            else return StoredObjectHandler::GetIndexedIdValue(project, property_, index);
        }

        void SetEmptyCallBack(const std::shared_ptr<Reliability::ProxyReliabilityProject>& project, const std::string& property_, Models::EmptyCallBack callback) override
        {
            if (property_ == "build_proxy") project->buildProxy = callback;
            else if (property_ == "check_design_point") project->checkDesignPoint = callback;
            else if (property_ == "process_design_point") project->processDesignPoint = callback;
            else if (property_ == "check_update") project->checkUpdate = callback;
            else if (property_ == "update_proxy") project->updateProxy = callback;
            else if (property_ == "set_uncertainty_offset") project->setUncertaintyOffset = callback;
            else StoredObjectHandler::SetEmptyCallBack(project, property_, callback);
        }

        void Execute(const std::shared_ptr<Reliability::ProxyReliabilityProject>& project, const std::string& method_) override
        {
            if (method_ == "run") project->run();
            else if (method_ == "run_with_external_proxy") project->runWithExternalProxy();
            else if (method_ == "stop") project->reliabilityProject->stop();
            else StoredObjectHandler::Execute(project, method_);
        }
    };
}
