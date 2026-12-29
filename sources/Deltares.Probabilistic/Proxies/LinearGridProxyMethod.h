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

#include <limits>
#include <vector>

#include "ProxyMethod.h"

namespace Deltares::Proxies
{
    class LinearGridProxyMethod final : public ProxyMethod
    {
    public:
        std::vector<std::string> getCoefficientNames(const std::vector<std::string>& stochastNames) override;
        ProxyCoefficientSet train(std::vector<Models::ModelSample*>& trainingSamples, const std::vector<std::string>& stochastNames, const std::vector<std::string>& outputNames) override;
        void invoke(Models::ModelSample& sample, ProxyCoefficientSet& proxyCoefficients) override;

        bool canUpdate() override
        {
            return false;
        }

    protected:
        ProxyCoefficient trainValue(const std::vector<Models::ModelSample*>& trainingSamples, const std::vector<double>& proxyValues) override;

        double invokeValue(const std::vector<double>& inputValues, const ProxyCoefficient& proxyCoefficient) override;

    private:
        std::vector<std::vector<double>> samples;
        std::vector<std::vector<double>> outputValues;
        std::vector<double> zValues;

        std::vector<std::vector<double>> gridAxes;
        std::vector<size_t> gridStrides;
        std::vector<size_t> gridSampleIndices;

        std::string getCoefficientName(const std::vector<std::string>& stochastNames, std::vector<double>& values);

        static constexpr size_t InvalidSampleIndex = std::numeric_limits<size_t>::max();
    };
}