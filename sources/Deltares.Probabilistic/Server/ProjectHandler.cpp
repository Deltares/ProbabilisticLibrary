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

    void ProjectHandler::InitializeHandlers()
    {
        modelHandlers.InitializeHandlers(this);
        statisticsHandlers.InitializeHandlers(this, &modelHandlers);
        reliabilityHandlers.InitializeHandlers(this, &modelHandlers, &statisticsHandlers);
        optimizationHandlers.InitializeHandlers(this, &modelHandlers);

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

        proxySettingsHandler.stochastSettingsHandler = &statisticsHandlers.stochastSettingsHandler;

        proxyCoefficientSetHandler.proxyCoefficientHandler = &proxyCoefficientHandler;

        proxyModelProjectHandler.proxySettingsHandler = &proxySettingsHandler;
        proxyModelProjectHandler.proxyCoefficientSetHandler = &proxyCoefficientSetHandler;

        proxyReliabilityProjectHandler.reliabilityProjectHandler = &reliabilityHandlers.reliabilityProjectHandler;
        proxyReliabilityProjectHandler.designPointHandler = &reliabilityHandlers.designPointHandler;
        proxyReliabilityProjectHandler.SetBaseHandler(&proxyModelProjectHandler);

        proxyRunProjectHandler.runProjectHandler = &statisticsHandlers.runProjectHandler;
        proxyRunProjectHandler.evaluationHandler = &modelHandlers.evaluationHandler;
        proxyRunProjectHandler.SetBaseHandler(&proxyModelProjectHandler);

        Register(&uncertaintyResultHandler);
        Register(&sensitivityResultHandler);
        Register(&sensitivityValueHandler);
        Register(&sensitivitySettingsHandler);
        Register(&uncertaintySettingsHandler);
        Register(&sensitivityProjectHandler);
        Register(&uncertaintyProjectHandler);
        Register(&proxySettingsHandler);
        Register(&proxyCoefficientHandler);
        Register(&proxyCoefficientSetHandler);
        Register(&proxyReliabilityProjectHandler);
        Register(&proxyRunProjectHandler);
    }

    std::shared_ptr<Reliability::DesignPointIds> ProjectHandler::GetDesignPointIds(int id)
    {
        return nullptr;
    }
}

