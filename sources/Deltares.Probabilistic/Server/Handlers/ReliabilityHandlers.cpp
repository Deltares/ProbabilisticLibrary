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
#include "ReliabilityHandlers.h"

#include <unordered_map>
#include "ObjectHandler.h"

namespace Deltares::Server
{
    void ReliabilityHandlers::InitializeHandlers(std::vector<ObjectHandler*>& handlers, ModelHandlers* modelHandlers, StatisticsHandlers* statisticsHandlers)
    {
        fragilityCurveHandler.SetBaseHandler(&statisticsHandlers->stochastHandler);

        probabilityLimitStateFunctionHandler.fragilityCurveHandler = &fragilityCurveHandler;

        combinedLimitStateFunctionHandler.SetBaseHandler(&limitStateFunctionHandler);
        probabilityLimitStateFunctionHandler.SetBaseHandler(&limitStateFunctionHandler);

        designPointHandler.convergenceReportHandler = &convergenceReportHandler;
        designPointHandler.evaluationHandler = &modelHandlers->evaluationHandler;
        designPointHandler.reliabilityResultHandler = &reliabilityResultHandler;
        designPointHandler.messageHandler = &modelHandlers->messageHandler;
        designPointHandler.alphaHandler = &statisticsHandlers->alphaHandler;

        reliabilityResultHandler.SetBaseHandler(&modelHandlers->convergenceResultHandler);

        reliabilitySettingsHandler.SetBaseHandler(&statisticsHandlers->modelProjectSettingsHandler);
        reliabilitySettingsHandler.stochastSettingsHandler = &statisticsHandlers->stochastSettingsHandler; 
        reliabilitySettingsHandler.designPointCallback = [this](const int id) {return this->designPointHandler.GetObject(id); };

        combineProjectHandler.combineSettingsHandler = &combineSettingsHandler;
        combineProjectHandler.designPointHandler = &designPointHandler;
        combineProjectHandler.baseCorrelationMatrixHandler = &statisticsHandlers->baseCorrelationMatrixHandler;
        combineProjectHandler.selfCorrelationMatrixHandler = &statisticsHandlers->selfCorrelationMatrixHandler;
        combineProjectHandler.validationReportHandler = &modelHandlers->validationReportHandler;

        excludingCombineProjectHandler.excludingCombineSettingsHandler = &excludingCombineSettingsHandler;
        excludingCombineProjectHandler.designPointHandler = &designPointHandler;
        excludingCombineProjectHandler.scenarioHandler = &statisticsHandlers->scenarioHandler;
        excludingCombineProjectHandler.validationReportHandler = &modelHandlers->validationReportHandler;

        lengthEffectProjectHandler.designPointHandler = &designPointHandler;
        lengthEffectProjectHandler.selfCorrelationMatrixHandler = &statisticsHandlers->selfCorrelationMatrixHandler;

        fragilityCurveProjectHandler.designPointHandler = &designPointHandler;
        fragilityCurveProjectHandler.stochastHandler = &statisticsHandlers->stochastHandler;
        fragilityCurveProjectHandler.fragilityCurveHandler = &fragilityCurveHandler;
        fragilityCurveProjectHandler.fragilityCurveSettingsHandler = &fragilityCurveSettingsHandler;

        reliabilityProjectHandler.reliabilitySettingsHandler = &reliabilitySettingsHandler;
        reliabilityProjectHandler.limitStateFunctionHandler = &limitStateFunctionHandler;
        reliabilityProjectHandler.designPointHandler = &designPointHandler;

        handlers.push_back(&fragilityCurveHandler);
        handlers.push_back(&limitStateFunctionHandler);
        handlers.push_back(&probabilityLimitStateFunctionHandler);
        handlers.push_back(&combinedLimitStateFunctionHandler);
        handlers.push_back(&reliabilityResultHandler);
        handlers.push_back(&convergenceReportHandler);
        handlers.push_back(&designPointHandler);
        handlers.push_back(&reliabilitySettingsHandler);
        handlers.push_back(&fragilityCurveSettingsHandler);
        handlers.push_back(&combineSettingsHandler);
        handlers.push_back(&excludingCombineSettingsHandler);
        handlers.push_back(&combineProjectHandler);
        handlers.push_back(&excludingCombineProjectHandler);
        handlers.push_back(&lengthEffectProjectHandler);
        handlers.push_back(&fragilityCurveProjectHandler);
        handlers.push_back(&reliabilityProjectHandler);
    }
}

