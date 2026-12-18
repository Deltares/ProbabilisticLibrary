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

#include <vector>

#include "ProxyTrainer.h"

namespace Deltares::Proxies
{
    class ExperimentalDesignProxyTrainer : public ProxyTrainer
    {
    public:
        std::vector<Models::ModelSample> getTrainingSet() override;

    private:
        static bool isExperimentalDesign(const std::vector<QualitativeValue>& input,
                                         const std::vector<std::vector<bool>>& filters);
        static std::vector<std::vector<bool>> getFilters(int number);
        static std::vector<bool> multiplyGenerators(const std::vector<std::vector<bool>>& generators);
        static std::vector<std::vector<bool>> getGenerators(int number);
        static std::vector<int> getExceptionValues(int size, int index);
    };
}
