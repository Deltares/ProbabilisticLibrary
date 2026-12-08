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
    void StatisticsHandlers::InitializeHandlers(BaseProjectHandler* handler, ModelHandlers* modelHandlers)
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

        handler->Register(&histogramValueHandler);
        handler->Register(&discreteValueHandler);
        handler->Register(&fragilityValueHandler);
        handler->Register(&probabilityValueHandler);
        handler->Register(&standardNormalHandler);
        handler->Register(&stochastHandler);
        handler->Register(&scenarioHandler);
        handler->Register(&contributingStochastHandler);
        handler->Register(&correlationMatrixHandler);
        handler->Register(&copulaCorrelationHandler);
        handler->Register(&selfCorrelationMatrixHandler);
        handler->Register(&stochastSettingsHandler);
        handler->Register(&alphaHandler);
        handler->Register(&stochastPointHandler);
        handler->Register(&conditionalValueHandler);
        handler->Register(&runProjectSettingsHandler);
        handler->Register(&runProjectHandler);
    }
}

