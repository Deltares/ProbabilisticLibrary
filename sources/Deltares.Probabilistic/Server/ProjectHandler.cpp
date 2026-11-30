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
#include "ProjectHandler.h"

namespace Deltares::Server
{
    ProjectHandler::ProjectHandler()
    {
        InitializeHandlers();
    }

    bool ProjectHandler::CanHandle(const std::string& object_type_string)
    {
        return handlers.contains(object_type_string);
    }

    int ProjectHandler::GetNewId()
    {
        return admin.GetNewId();
    }

    int ProjectHandler::Create(const std::string& object_type_string)
    {
        if (!CanHandle(object_type_string))
        {
            throw Reliability::ProbabilisticLibraryException("type not supported: " + object_type_string);
        }

        if (isMultiThread)
        {
            DestroyObjects();
        }

        return handlers[object_type_string]->Create();
    }

    void ProjectHandler::Destroy(int id)
    {
        // The project handler is single threaded with one possible exception: A garbage collector can run in another thread (true for .Net, false for Python)
        // It is assumed that a garbage collector always runs in the same thread
        if (!isMultiThreadDetected)
        {
            isMultiThread = std::this_thread::get_id() != mainThreadId;
            isMultiThreadDetected = true;
        }

        // if running in another thread, sore the objects to be destroyed and destroy them in the next Create call
        if (isMultiThread)
        {
            std::lock_guard lock(mtx);
            destroyObjects.push_back(id);
        }
        else
        {
            if (admin.Contains(id))
            {
                admin.GetObjectHandler(id)->Destroy(id);
            }
        }
    }

    void ProjectHandler::DestroyObjects()
    {
        std::lock_guard lock(mtx);

        if (!destroyObjects.empty())
        {
            for (int id : destroyObjects)
            {
                if (admin.Contains(id))
                {
                    admin.GetObjectHandler(id)->Destroy(id);
                }
            }

            destroyObjects.clear();
        }
    }

    bool ProjectHandler::ShouldClose()
    {
        return admin.IsEmpty();
    }

    double ProjectHandler::GetValue(int id, const std::string& property_)
    {
        return admin.GetObjectHandler(id)->GetValue(id, property_);
    }

    void ProjectHandler::SetValue(int id, const std::string& property_, double value)
    {
        admin.GetObjectHandler(id)->SetValue(id, property_, value);
    }

    std::string ProjectHandler::GetStringValue(int id, const std::string& property_)
    {
        return admin.GetObjectHandler(id)->GetStringValue(id, property_);
    }

    void ProjectHandler::SetStringValue(int id, const std::string& property_, const std::string& value)
    {
        admin.GetObjectHandler(id)->SetStringValue(id, property_, value);
    }

    int ProjectHandler::GetIntValue(int id, const std::string& property_)
    {
        return admin.GetObjectHandler(id)->GetIntValue(id, property_);
    }

    int ProjectHandler::GetIdValue(int id, const std::string& property_)
    {
        return admin.GetObjectHandler(id)->GetIdValue(id, property_);
    }

    void ProjectHandler::SetIntValue(int id, const std::string& property_, int value)
    {
        admin.GetObjectHandler(id)->SetIntValue(id, property_, value);
    }

    bool ProjectHandler::GetBoolValue(int id, const std::string& property_)
    {
        return admin.GetObjectHandler(id)->GetBoolValue(id, property_);
    }

    void ProjectHandler::SetBoolValue(int id, const std::string& property_, bool value)
    {
        admin.GetObjectHandler(id)->SetBoolValue(id, property_, value);
    }

    double ProjectHandler::GetIntArgValue(int id1, int id2, const std::string& property_)
    {
        return admin.GetObjectHandler(id1)->GetIntArgValue(id1, id2, property_);
    }

    void ProjectHandler::SetIntArgValue(int id1, int id2, const std::string& property_, double value)
    {
        return admin.GetObjectHandler(id1)->SetIntArgValue(id1, id2, property_, value);
    }

    int ProjectHandler::GetIndexedIntValue(int id, const std::string& property_, int index)
    {
        return admin.GetObjectHandler(id)->GetIndexedIntValue(id, property_, index);
    }

    int ProjectHandler::GetIndexedIdValue(int id, const std::string& property_, int index)
    {
        return admin.GetObjectHandler(id)->GetIndexedIdValue(id, property_, index);
    }

    void ProjectHandler::SetArrayValue(int id, const std::string& property_, double* values, int size)
    {
        admin.GetObjectHandler(id)->SetArrayValue(id, property_, values, size);
    }

    std::vector<int> ProjectHandler::GetArrayIntValue(int id, const std::string& property_)
    {
        return std::vector<int>(0);
    }

    void ProjectHandler::SetArrayIntValue(int id, const std::string& property_, int* values, int size)
    {
        admin.GetObjectHandler(id)->SetArrayIntValue(id, property_, values, size);
    }

    double ProjectHandler::GetArgValue(int id, const std::string& property_, double argument)
    {
        return admin.GetObjectHandler(id)->GetArgValue(id, property_, argument);
    }

    void ProjectHandler::SetArgValue(int id, const std::string& property_, double argument, double value)
    {
        admin.GetObjectHandler(id)->SetArgValue(id, property_, argument, value);
    }

    double ProjectHandler::GetIndexedValue(int id, const std::string& property_, int index)
    {
        return admin.GetObjectHandler(id)->GetIndexedValue(id, property_, index);
    }

    void ProjectHandler::SetIndexedValue(int id, const std::string& property_, int index, double value)
    {
        // not needed yet
    }

    double ProjectHandler::GetIndexedIndexedValue(int id, const std::string& property_, int index1, int index2)
    {
        return admin.GetObjectHandler(id)->GetIndexedIndexedValue(id, property_, index1, index2);
    }

    void ProjectHandler::SetIndexedIndexedValue(int id, const std::string& property_, int index1, int index2, double value)
    {
        return admin.GetObjectHandler(id)->SetIndexedIndexedValue(id, property_, index1, index2, value);
    }

    void ProjectHandler::SetIndexedIndexedIntValue(int id, const std::string& property_, int index1, int index2, int value)
    {
        return admin.GetObjectHandler(id)->SetIndexedIndexedIntValue(id, property_, index1, index2, value);
    }

    void ProjectHandler::Execute(int id, const std::string& method_)
    {
        admin.GetObjectHandler(id)->Execute(id, method_);
    }

    void ProjectHandler::SetProgressCallBacks(int id, Models::ProgressCallBack progress, Models::DetailedProgressCallBack detailed, Models::TextualProgressCallBack textual)
    {
        admin.GetObjectHandler(id)->SetProgressCallBacks(id, progress, detailed, textual);
    }

    void ProjectHandler::SetCallBack(int id, const std::string& property_, Models::ZValuesCallBack callback)
    {
        admin.GetObjectHandler(id)->SetCallBack(id, property_, callback);
    }

    void ProjectHandler::SetMultipleCallBack(int id, const std::string& property_, Models::ZValuesMultipleCallBack callback)
    {
        admin.GetObjectHandler(id)->SetMultipleCallBack(id, property_, callback);
    }

    void ProjectHandler::SetEmptyCallBack(int id, const std::string& property_, Models::EmptyCallBack callback)
    {
        admin.GetObjectHandler(id)->SetEmptyCallBack(id, property_, callback);
    }

    void ProjectHandler::SetModelSampleCallBack(int id, const std::string& property_, Models::ModelSampleCallback callback)
    {
        admin.GetObjectHandler(id)->SetModelSampleCallBack(id, property_, callback);
    }

    void ProjectHandler::SetMultipleModelSampleCallBack(int id, const std::string& property_, Models::MultipleModelSampleCallback callback)
    {
        admin.GetObjectHandler(id)->SetMultipleModelSampleCallBack(id, property_, callback);
    }

    int ProjectHandler::GetStatus(const std::string& command) const
    {
        if (command == "count_entries")
        {
            return admin.GetSize();
        }
        return -1;
    }

    void ProjectHandler::InitializeHandlers()
    {
        std::vector<ObjectHandler*> newHandlers;

        modelHandlers.InitializeHandlers(newHandlers);
        statisticsHandlers.InitializeHandlers(newHandlers, &modelHandlers);
        reliabilityHandlers.InitializeHandlers(newHandlers, &modelHandlers, &statisticsHandlers);
        optimizationHandlers.InitializeHandlers(newHandlers, &modelHandlers);

        reliabilityHandlers.fragilityCurveHandler.designPointIdCallback = [this](const std::shared_ptr<Reliability::DesignPoint>& designPoint) {return this->reliabilityHandlers.designPointHandler.GetObjectId(designPoint); };

        statisticsHandlers.fragilityValueHandler.designPointCallback = [this](const int id) {return this->reliabilityHandlers.designPointHandler.GetObject(id); };
        statisticsHandlers.fragilityValueHandler.designPointIdCallback = [this](const std::shared_ptr<Reliability::DesignPoint>& designPoint) {return this->reliabilityHandlers.designPointHandler.GetObjectId(designPoint); };

        statisticsHandlers.alphaHandler.fragilityCurveHandler = &reliabilityHandlers.fragilityCurveHandler;

        reliabilityHandlers.designPointHandler.designPointIdsCallback = [this](const int id) {return this->GetDesignPointIds(id); };

        reliabilityHandlers.reliabilityProjectHandler.SetBaseHandler(&statisticsHandlers.modelProjectHandler);

        uncertaintyResultHandler.stochastHandler = &statisticsHandlers.stochastHandler;
        uncertaintyResultHandler.evaluationHandler = &modelHandlers.evaluationHandler;
        uncertaintyResultHandler.messageHandler = &modelHandlers.messageHandler;

        sensitivityResultHandler.sensitivityValueHandler = &sensitivityValueHandler;
        sensitivityResultHandler.evaluationHandler = &modelHandlers.evaluationHandler;
        sensitivityResultHandler.messageHandler = &modelHandlers.messageHandler;

        sensitivityValueHandler.stochastHandler = &statisticsHandlers.stochastHandler;

        sensitivitySettingsHandler.SetBaseHandler(&statisticsHandlers.modelProjectSettingsHandler);

        uncertaintySettingsHandler.SetBaseHandler(&statisticsHandlers.modelProjectSettingsHandler);
        uncertaintySettingsHandler.stochastSettingsHandler = &statisticsHandlers.stochastSettingsHandler;
        uncertaintySettingsHandler.probabilityValueHandler = &statisticsHandlers.probabilityValueHandler;

        sensitivityProjectHandler.sensitivitySettingsHandler = &sensitivitySettingsHandler;
        sensitivityProjectHandler.sensitivityResultHandler = &sensitivityResultHandler;
        sensitivityProjectHandler.modelParameterHandler = &modelHandlers.modelParameterHandler;
        sensitivityProjectHandler.SetBaseHandler(&statisticsHandlers.modelProjectHandler);

        uncertaintyProjectHandler.modelParameterHandler = &modelHandlers.modelParameterHandler;
        uncertaintyProjectHandler.uncertaintySettingsHandler = &uncertaintySettingsHandler;
        uncertaintyProjectHandler.uncertaintyResultHandler = &uncertaintyResultHandler;
        uncertaintyProjectHandler.stochastHandler = &statisticsHandlers.stochastHandler;
        uncertaintyProjectHandler.correlationMatrixHandler = &statisticsHandlers.correlationMatrixHandler;
        uncertaintyProjectHandler.SetBaseHandler(&statisticsHandlers.modelProjectHandler);

        optimizationHandlers.optimizationProjectHandler.SetBaseHandler(&statisticsHandlers.modelProjectHandler);
        optimizationHandlers.optimizationSettingsHandler.SetBaseHandler(&statisticsHandlers.modelProjectSettingsHandler);

        newHandlers.push_back(&uncertaintyResultHandler);
        newHandlers.push_back(&sensitivityResultHandler);
        newHandlers.push_back(&sensitivityValueHandler);
        newHandlers.push_back(&sensitivitySettingsHandler);
        newHandlers.push_back(&uncertaintySettingsHandler);
        newHandlers.push_back(&sensitivityProjectHandler);
        newHandlers.push_back(&uncertaintyProjectHandler);

        for (auto* handler : newHandlers)
        {
            handler->SetAdmin(&this->admin);
            handlers[handler->GetIdentifier()] = handler;
        }
    }

    std::shared_ptr<Reliability::DesignPointIds> ProjectHandler::GetDesignPointIds(int id)
    {
        return nullptr;
    }
}

