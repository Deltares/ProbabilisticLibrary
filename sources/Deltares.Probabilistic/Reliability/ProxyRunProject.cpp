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
#include "ProxyRunProject.h"

#include <cmath>

#include "../Proxies/ProxyModel.h"
#include "../Model/UConverter.h"
#include "../Model/ModelSample.h"
#include "../Utils/ProbabilisticLibraryException.h"

namespace Deltares::Reliability
{
    void ProxyRunProject::run()
    {
        evaluation = nullptr;
        converged = false;
        modelRuns = 0;

        runProject->evaluation = nullptr;
        runProject->modelRuns = 0;

        const double trainingDirection = proxySettings->GetQualitativeValue(proxySettings->Direction);
        if (!std::isfinite(trainingDirection) || trainingDirection == proxySettings->GetQualitativeValue(Proxies::QualitativeValue::Medium))
        {
            throw ProbabilisticLibraryException("Invalid proxy iteration or training settings.");
        }

        auto converter = std::make_shared<Models::UConverter>(runProject->stochasts, runProject->correlation);
        converter->initializeForRun();
        if (converter->getVaryingStochastCount() == 0)
        {
            throw ProbabilisticLibraryException("Proxy run project requires varying stochastic inputs.");
        }

        // keep the original model
        auto model = runProject->model;
        model->applyRunSettings(runProject->settings->RunSettings);
        model->initializeForRun();

        std::shared_ptr<Proxies::ProxyModel> proxy = std::make_shared<Proxies::ProxyModel>(model);
        proxy->settings = proxySettings;
        proxy->inputParameters = model->inputParameters;
        proxy->outputParameters = model->outputParameters;
        proxy->zValueConverter = model->zValueConverter;
        proxy->setConverter(converter);

        runProject->model = proxy;

        proxy->initializeForRun();

        runProject->run();
        evaluation = runProject->evaluation;
        modelRuns = model->getModelRuns();

        // restore the original model
        runProject->model = model;
    }
}