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
#include "BaseProjectHandler.h"
#include "../Utils/ProbabilisticLibraryException.h"

namespace Deltares::Server
{
    BaseProjectHandler::BaseProjectHandler()
    {
    }

    bool BaseProjectHandler::CanHandle(const std::string& object_type_string)
    {
        return handlers.contains(object_type_string);
    }

    int BaseProjectHandler::GetNewId()
    {
        return admin.GetNewId();
    }

    int BaseProjectHandler::Create(const std::string& object_type_string)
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

    void BaseProjectHandler::Destroy(int id)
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

    void BaseProjectHandler::DestroyObjects()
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

    bool BaseProjectHandler::ShouldClose()
    {
        return admin.IsEmpty();
    }

    double BaseProjectHandler::GetValue(int id, const std::string& property_)
    {
        return admin.GetObjectHandler(id)->GetValue(id, property_);
    }

    void BaseProjectHandler::SetValue(int id, const std::string& property_, double value)
    {
        admin.GetObjectHandler(id)->SetValue(id, property_, value);
    }

    std::string BaseProjectHandler::GetStringValue(int id, const std::string& property_)
    {
        return admin.GetObjectHandler(id)->GetStringValue(id, property_);
    }

    std::string BaseProjectHandler::GetIndexedStringValue(int id, const std::string& property_, int index)
    {
        return admin.GetObjectHandler(id)->GetIndexedStringValue(id, property_, index);
    }

    void BaseProjectHandler::SetStringValue(int id, const std::string& property_, const std::string& value)
    {
        admin.GetObjectHandler(id)->SetStringValue(id, property_, value);
    }

    int BaseProjectHandler::GetIntValue(int id, const std::string& property_)
    {
        return admin.GetObjectHandler(id)->GetIntValue(id, property_);
    }

    int BaseProjectHandler::GetIdValue(int id, const std::string& property_)
    {
        return admin.GetObjectHandler(id)->GetIdValue(id, property_);
    }

    void BaseProjectHandler::SetIntValue(int id, const std::string& property_, int value)
    {
        admin.GetObjectHandler(id)->SetIntValue(id, property_, value);
    }

    bool BaseProjectHandler::GetBoolValue(int id, const std::string& property_)
    {
        return admin.GetObjectHandler(id)->GetBoolValue(id, property_);
    }

    void BaseProjectHandler::SetBoolValue(int id, const std::string& property_, bool value)
    {
        admin.GetObjectHandler(id)->SetBoolValue(id, property_, value);
    }

    double BaseProjectHandler::GetIntArgValue(int id1, int id2, const std::string& property_)
    {
        return admin.GetObjectHandler(id1)->GetIntArgValue(id1, id2, property_);
    }

    void BaseProjectHandler::SetIntArgValue(int id1, int id2, const std::string& property_, double value)
    {
        return admin.GetObjectHandler(id1)->SetIntArgValue(id1, id2, property_, value);
    }

    int BaseProjectHandler::GetIndexedIntValue(int id, const std::string& property_, int index)
    {
        return admin.GetObjectHandler(id)->GetIndexedIntValue(id, property_, index);
    }

    int BaseProjectHandler::GetIndexedIdValue(int id, const std::string& property_, int index)
    {
        return admin.GetObjectHandler(id)->GetIndexedIdValue(id, property_, index);
    }

    void BaseProjectHandler::SetArrayValue(int id, const std::string& property_, double* values, int size)
    {
        admin.GetObjectHandler(id)->SetArrayValue(id, property_, values, size);
    }

    void BaseProjectHandler::GetArrayValue(int id, const std::string& property_, double* values, int size)
    {
        admin.GetObjectHandler(id)->GetArrayValue(id, property_, values, size);
    }

    void BaseProjectHandler::GetArrayIntValue(int id, const std::string& property_, int* values, int size)
    {
        admin.GetObjectHandler(id)->GetArrayIntValue(id, property_, values, size);
    }

    void BaseProjectHandler::SetArrayIntValue(int id, const std::string& property_, int* values, int size)
    {
        admin.GetObjectHandler(id)->SetArrayIntValue(id, property_, values, size);
    }

    void BaseProjectHandler::GetArrayIdValue(int id, const std::string& property_, int* values, int size)
    {
        admin.GetObjectHandler(id)->GetArrayIdValue(id, property_, values, size);
    }

    void BaseProjectHandler::GetArgValues(int id, const std::string& property_, double* values, int size, double* outputValues)
    {
        admin.GetObjectHandler(id)->GetArgValues(id, property_, values, size, outputValues);
    }

    double BaseProjectHandler::GetArgValue(int id, const std::string& property_, double argument)
    {
        return admin.GetObjectHandler(id)->GetArgValue(id, property_, argument);
    }

    void BaseProjectHandler::SetArgValue(int id, const std::string& property_, double argument, double value)
    {
        admin.GetObjectHandler(id)->SetArgValue(id, property_, argument, value);
    }

    double BaseProjectHandler::GetIndexedValue(int id, const std::string& property_, int index)
    {
        return admin.GetObjectHandler(id)->GetIndexedValue(id, property_, index);
    }

    void BaseProjectHandler::SetIndexedValue(int id, const std::string& property_, int index, double value)
    {
        // not needed yet
    }

    double BaseProjectHandler::GetIndexedIndexedValue(int id, const std::string& property_, int index1, int index2)
    {
        return admin.GetObjectHandler(id)->GetIndexedIndexedValue(id, property_, index1, index2);
    }

    void BaseProjectHandler::SetIndexedIndexedValue(int id, const std::string& property_, int index1, int index2, double value)
    {
        return admin.GetObjectHandler(id)->SetIndexedIndexedValue(id, property_, index1, index2, value);
    }

    void BaseProjectHandler::SetIndexedIndexedIntValue(int id, const std::string& property_, int index1, int index2, int value)
    {
        return admin.GetObjectHandler(id)->SetIndexedIndexedIntValue(id, property_, index1, index2, value);
    }

    void BaseProjectHandler::Execute(int id, const std::string& method_)
    {
        admin.GetObjectHandler(id)->Execute(id, method_);
    }

    void BaseProjectHandler::SetProgressCallBacks(int id, Models::ProgressCallBack progress, Models::DetailedProgressCallBack detailed, Models::TextualProgressCallBack textual)
    {
        admin.GetObjectHandler(id)->SetProgressCallBacks(id, progress, detailed, textual);
    }

    void BaseProjectHandler::SetCallBack(int id, const std::string& property_, Models::ZValuesCallBack callback)
    {
        admin.GetObjectHandler(id)->SetCallBack(id, property_, callback);
    }

    void BaseProjectHandler::SetMultipleCallBack(int id, const std::string& property_, Models::ZValuesMultipleCallBack callback)
    {
        admin.GetObjectHandler(id)->SetMultipleCallBack(id, property_, callback);
    }

    void BaseProjectHandler::SetEmptyCallBack(int id, const std::string& property_, Models::EmptyCallBack callback)
    {
        admin.GetObjectHandler(id)->SetEmptyCallBack(id, property_, callback);
    }

    void BaseProjectHandler::SetModelSampleCallBack(int id, const std::string& property_, Models::ModelSampleCallback callback)
    {
        admin.GetObjectHandler(id)->SetModelSampleCallBack(id, property_, callback);
    }

    void BaseProjectHandler::SetMultipleModelSampleCallBack(int id, const std::string& property_, Models::MultipleModelSampleCallback callback)
    {
        admin.GetObjectHandler(id)->SetMultipleModelSampleCallBack(id, property_, callback);
    }

    int BaseProjectHandler::GetStatus(const std::string& command) const
    {
        if (command == "count_entries")
        {
            return admin.GetSize();
        }
        else if (command == "count_types")
        {
            return static_cast<int>(handlers.size());
        }

        return -1;
    }

    void BaseProjectHandler::Register(ObjectHandler* handler)
    {
        handler->SetAdmin(&this->admin);
        handlers[handler->GetIdentifier()] = handler;
    }
}

