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
#include "ProbabilityObjectType.h"
#include "../../Proxies/ProxyCoefficient.h"

namespace Deltares::Server
{
    class ProxyCoefficientHandler : public StoredObjectHandler<Proxies::ProxyCoefficient>
    {
    public:
        std::string GetIdentifier() override
        {
            return ProbabilityObjectTypeConverter::ConvertToString(ProbabilityObjectType::ProxyCoefficient);
        }

        int GetIntValue(const std::shared_ptr<Proxies::ProxyCoefficient>& coefficient, const std::string& property_) override
        {
            if (property_ == "coefficients_count") return static_cast<int>(coefficient->coefficients.size());
            else return StoredObjectHandler::GetIntValue(coefficient, property_);
        }

        double GetIndexedValue(const std::shared_ptr<Proxies::ProxyCoefficient>& coefficient, const std::string& property_, int index) override
        {
            if (property_ == "coefficients") return coefficient->coefficients(index);
            else return StoredObjectHandler::GetIndexedValue(coefficient, property_, index);
        }

        void SetArrayValue(const std::shared_ptr<Proxies::ProxyCoefficient>& coefficient, const std::string& property_, double* values, int size) override
        {
            if (property_ == "coefficients")
            {
                coefficient->coefficients = Numeric::Vector1D(static_cast<size_t>(size));
                for (int i = 0; i < size; i++)
                {
                    coefficient->coefficients(i) = values[i];
                }
            }
            else
            {
                StoredObjectHandler::SetArrayValue(coefficient, property_, values, size);
            }
        }

        bool GetBoolValue(const std::shared_ptr<Proxies::ProxyCoefficient>& coefficient, const std::string& property_) override
        {
            if (property_ == "valid") return coefficient->valid;
            else return StoredObjectHandler::GetBoolValue(coefficient, property_);
        }

        void SetBoolValue(const std::shared_ptr<Proxies::ProxyCoefficient>& coefficient, const std::string& property_, bool value) override
        {
            if (property_ == "valid") coefficient->valid = value;
            else StoredObjectHandler::SetBoolValue(coefficient, property_, value);
        }

        std::string GetStringValue(const std::shared_ptr<Proxies::ProxyCoefficient>& coefficient, const std::string& property_) override
        {
            if (property_ == "name") return coefficient->name;
            else return StoredObjectHandler::GetStringValue(coefficient, property_);
        }

        void SetStringValue(const std::shared_ptr<Proxies::ProxyCoefficient>& coefficient, const std::string& property_, const std::string& value) override
        {
            if (property_ == "name") coefficient->name = value;
            else StoredObjectHandler::SetStringValue(coefficient, property_, value);
        }
    };
}