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
#include <vector>

#include "StoredObjectHandler.h"
#include "ProxyCoefficientHandler.h"
#include "ProbabilityObjectType.h"
#include "../../Proxies/ProxyCoefficientSet.h"
#include "../../Utils/StringSupport.h"

namespace Deltares::Server
{
    class ProxyCoefficientSetHandler : public StoredObjectHandler<Proxies::ProxyCoefficientSet>
    {
    private:
        static std::string GetIndexedStringValue(const std::shared_ptr<Proxies::ProxyCoefficientSet>& coefficientSet, const std::string& property_, int index)
        {
            if (property_ == "names") return coefficientSet->names.at(index);
            return "";
        }

    public:
        ProxyCoefficientHandler* proxyCoefficientHandler = nullptr;

        std::string GetIdentifier() override
        {
            return ProbabilityObjectTypeConverter::ConvertToString(ProbabilityObjectType::ProxyCoefficientSet);
        }

        int GetIntValue(const std::shared_ptr<Proxies::ProxyCoefficientSet>& coefficientSet, const std::string& property_) override
        {
            if (property_ == "names_count") return static_cast<int>(coefficientSet->names.size());
            else if (property_ == "coefficients_count") return static_cast<int>(coefficientSet->coefficients.size());
            else return StoredObjectHandler::GetIntValue(coefficientSet, property_);
        }

        int GetIdValue(const std::shared_ptr<Proxies::ProxyCoefficientSet>& coefficientSet, const std::string& property_) override
        {
            if (property_ == "z_coefficients") return proxyCoefficientHandler->GetObjectId(coefficientSet->zCoefficients);
            else return StoredObjectHandler::GetIdValue(coefficientSet, property_);
        }

        void SetIntValue(const std::shared_ptr<Proxies::ProxyCoefficientSet>& coefficientSet, const std::string& property_, int value) override
        {
            if (property_ == "z_coefficients") coefficientSet->zCoefficients = proxyCoefficientHandler->GetObject(value);
            else StoredObjectHandler::SetIntValue(coefficientSet, property_, value);
        }

        int GetIndexedIdValue(const std::shared_ptr<Proxies::ProxyCoefficientSet>& coefficientSet, const std::string& property_, int index) override
        {
            if (property_ == "coefficients") return proxyCoefficientHandler->GetObjectId(coefficientSet->coefficients.at(index));
            else return StoredObjectHandler::GetIndexedIdValue(coefficientSet, property_, index);
        }

        std::string GetIndexedStringValue(int id, const std::string& property_, int index) override
        {
            std::shared_ptr<Proxies::ProxyCoefficientSet> coefficientSet = this->GetObject(id);
            return GetIndexedStringValue(coefficientSet, property_, index);
        }

        void SetArrayIntValue(const std::shared_ptr<Proxies::ProxyCoefficientSet>& coefficientSet, const std::string& property_, int* values, int size) override
        {
            if (property_ == "coefficients") proxyCoefficientHandler->SetIdValues(coefficientSet->coefficients, values, size);
            else StoredObjectHandler::SetArrayIntValue(coefficientSet, property_, values, size);
        }

        std::string GetStringValue(const std::shared_ptr<Proxies::ProxyCoefficientSet>& coefficientSet, const std::string& property_) override
        {
            if (property_ == "names") return Reliability::StringSupport::JoinNames(coefficientSet->names);
            else return StoredObjectHandler::GetStringValue(coefficientSet, property_);
        }

        void SetStringValue(const std::shared_ptr<Proxies::ProxyCoefficientSet>& coefficientSet, const std::string& property_, const std::string& value) override
        {
            if (property_ == "names") coefficientSet->names = Reliability::StringSupport::SplitNames(value);
            else StoredObjectHandler::SetStringValue(coefficientSet, property_, value);
        }
    };
}