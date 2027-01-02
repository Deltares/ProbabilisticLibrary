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

#include "BaseProjectHandler.h"
#include "../Reliability/ReliabilityProject.h"
#include "../Model/RunProject.h"

#include "Handlers/ModelHandlers.h"
#include "Handlers/OptimizationHandlers.h"
#include "Handlers/SensitivityResultHandler.h"
#include "Handlers/SensitivityValueHandler.h"
#include "Handlers/UncertaintyResultHandler.h"
#include "Handlers/ReliabilityHandlers.h"
#include "Handlers/SensitivitySettingsHandler.h"
#include "Handlers/UncertaintySettingsHandler.h"
#include "Handlers/SensitivityProjectHandler.h"
#include "Handlers/StatisticsHandlers.h"
#include "Handlers/UncertaintyProjectHandler.h"
#include "Handlers/ProxySettingsHandler.h"
#include "Handlers/ProxyCoefficientHandler.h"
#include "Handlers/ProxyCoefficientSetHandler.h"
#include "Handlers/ProxyModelProjectHandler.h"
#include "Handlers/ProxyReliabilityProjectHandler.h"
#include "Handlers/ProxyRunProjectHandler.h"

namespace Deltares::Server
{
    class ProjectHandler : public BaseProjectHandler
    {
    public:
        ProjectHandler();

        ModelHandlers modelHandlers;
        StatisticsHandlers statisticsHandlers;
        ReliabilityHandlers reliabilityHandlers;
        OptimizationHandlers optimizationHandlers;

    protected:
        virtual std::shared_ptr<Reliability::DesignPointIds> GetDesignPointIds(int id);
    private:

        void InitializeHandlers();

        UncertaintyResultHandler uncertaintyResultHandler;
        SensitivityResultHandler sensitivityResultHandler;
        SensitivityValueHandler sensitivityValueHandler;
        SensitivitySettingsHandler sensitivitySettingsHandler;
        UncertaintySettingsHandler uncertaintySettingsHandler;
        SensitivityProjectHandler sensitivityProjectHandler;
        UncertaintyProjectHandler uncertaintyProjectHandler;
        ProxySettingsHandler proxySettingsHandler;
        ProxyCoefficientHandler proxyCoefficientHandler;
        ProxyCoefficientSetHandler proxyCoefficientSetHandler;
        ProxyReliabilityProjectHandler proxyReliabilityProjectHandler;
        ProxyRunProjectHandler proxyRunProjectHandler;
        ProxyModelProjectHandler proxyModelProjectHandler;
    };
}
