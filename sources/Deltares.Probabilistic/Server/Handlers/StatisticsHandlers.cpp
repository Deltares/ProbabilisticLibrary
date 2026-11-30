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
#include "StatisticsHandlers.h"

namespace Deltares::Server
{
    void StatisticsHandlers::InitializeHandlers(std::vector<ObjectHandler*>& handlers, ModelHandlers* modelHandlers)
    {
        stochastHandler.validationReportHandler = &modelHandlers->validationReportHandler;
        stochastHandler.discreteValueHandler = &discreteValueHandler;
        stochastHandler.histogramValueHandler = &histogramValueHandler;
        stochastHandler.fragilityValueHandler = &fragilityValueHandler;
        stochastHandler.conditionalValueHandler = &conditionalValueHandler;
        stochastHandler.contributingStochastHandler = &contributingStochastHandler;

        baseCorrelationMatrixHandler.stochastHandler = &stochastHandler;
        copulaCorrelationHandler.stochastHandler = &stochastHandler;
        selfCorrelationMatrixHandler.stochastHandler = &stochastHandler;

        correlationMatrixHandler.SetBaseHandler(&baseCorrelationMatrixHandler);
        copulaCorrelationHandler.SetBaseHandler(&baseCorrelationMatrixHandler);

        contributingStochastHandler.stochastCallback = [this](const int id) {return this->stochastHandler.GetObject(id); };
        contributingStochastHandler.stochastIdCallback = [this](const std::shared_ptr<Statistics::Stochast>& stochast) {return this->stochastHandler.GetObjectId(stochast); };

        scenarioHandler.stochastHandler = &stochastHandler;

        alphaHandler.stochastHandler = &stochastHandler;

        stochastPointHandler.alphaHandler = &alphaHandler;

        stochastSettingsHandler.stochastHandler = &stochastHandler;

        modelProjectSettingsHandler.validationReportHandler = &modelHandlers->validationReportHandler;

        runProjectSettingsHandler.SetBaseHandler(&modelProjectSettingsHandler);

        modelProjectHandler.validationReportHandler = &modelHandlers->validationReportHandler;
        modelProjectHandler.modelParameterHandler = &modelHandlers->modelParameterHandler;
        modelProjectHandler.stochastHandler = &stochastHandler;
        modelProjectHandler.baseCorrelationMatrixHandler = &baseCorrelationMatrixHandler;
        modelProjectHandler.correlationMatrixHandler = &correlationMatrixHandler;
        modelProjectHandler.copulaCorrelationHandler = &copulaCorrelationHandler;

        runProjectHandler.runProjectSettingsHandler = &runProjectSettingsHandler;
        runProjectHandler.evaluationHandler = &modelHandlers->evaluationHandler;
        runProjectHandler.SetBaseHandler(&modelProjectHandler);

        handlers.push_back(&histogramValueHandler);
        handlers.push_back(&discreteValueHandler);
        handlers.push_back(&fragilityValueHandler);
        handlers.push_back(&probabilityValueHandler);
        handlers.push_back(&standardNormalHandler);
        handlers.push_back(&stochastHandler);
        handlers.push_back(&scenarioHandler);
        handlers.push_back(&contributingStochastHandler);
        handlers.push_back(&correlationMatrixHandler);
        handlers.push_back(&copulaCorrelationHandler);
        handlers.push_back(&selfCorrelationMatrixHandler);
        handlers.push_back(&stochastSettingsHandler);
        handlers.push_back(&alphaHandler);
        handlers.push_back(&stochastPointHandler);
        handlers.push_back(&conditionalValueHandler);
        handlers.push_back(&runProjectSettingsHandler);
        handlers.push_back(&runProjectHandler);
    }
}

