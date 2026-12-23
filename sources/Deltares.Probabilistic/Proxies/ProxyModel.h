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

#include <memory>
#include <mutex>
#include <optional>
#include <vector>

#include "../Model/ModelSample.h"
#include "../Model/UConverter.h"
#include "../Model/ZModel.h"
#include "ProxyMethod.h"
#include "ProxySettings.h"
#include "ProxyTrainer.h"

namespace Deltares::Proxies
{
    /**
     * \brief Model which retrieves model results by a proxy
     */
    class ProxyModel : public Models::ZModel
    {
    public:

        explicit ProxyModel(const std::shared_ptr<Models::ZModel>& model) : model(model) {}

        /**
         * \brief Proxy settings
         */
        std::shared_ptr<ProxySettings> settings = std::make_shared<ProxySettings>();

        /**
         * \brief Coefficients for the proxy model
         */
        ProxyCoefficients proxyCoefficients;

        /**
         * \brief Sets the underlying model
         * \param zModel The underlying model
         */
        void setModel(const std::shared_ptr<Models::ZModel>& zModel)
        {
            this->model = zModel;
        }

        /**
         * \brief Sets the converter
         * \param converter Converter to be set
         */
        void setConverter(const std::shared_ptr<Models::UConverter>& converter)
        {
            this->uConverter = converter;
        }

        void setEnabled(bool enabled)
        {
            this->enabled = enabled;
        }

        /**
         * \brief Initializes the proxy for running
         */
        void initializeForRun() override;

        /**
         * \brief Trains the proxy method and stores it in this model.
         * \remark Trained method and coefficients are retained for subsequent runs.
         */
        void trainProxyMethod();

        /*
         * Indicates whether the proxy can be updated with new training samples
         */
        bool canUpdate() const
        {
            return proxyMethod->canUpdate();
        }

        void resetMostUncertainSample();
        std::optional<Models::ModelSample> getMostUncertainSample() const;

        /**
         * \brief Gets the underlying model
         */
        std::shared_ptr<ZModel> getZModel() { return model; }

        /**
         * \brief List of training samples
         */
        std::vector<Models::ModelSample> trainingSamples;

        /**
         * \brief Calculates a sample
         */
        void invoke(Models::ModelSample& sample) override;

        /**
         * \brief Calculates a number of samples
         */
        void invoke(const std::vector<Models::ModelSample*>& samples) override;

        /**
         * \brief Reports whether these settings have valid values
         * \param report Report in which the validity is reported
         * \param subject String describing the validated object
         */
        void validate(Logging::ValidationReport& report, const std::string& subject) const override;

    private:

        std::shared_ptr<Models::UConverter> uConverter = nullptr;

        std::shared_ptr<Models::ZModel> model = nullptr;

        bool enabled = true;
        std::unique_ptr<ProxyMethod> proxyMethod = nullptr;
        mutable std::mutex mostUncertainSampleMutex;
        std::optional<Models::ModelSample> mostUncertainSample;

        std::vector<double> getVaryingValues(const std::vector<double>& values) const;
        std::unique_ptr<ProxyTrainer> getProxyTrainer() const;

        /**
         * \brief Generates initial samples if needed and evaluates uncalculated samples
         */
        void initializeTrainingSamples();

        /**
         * \brief Calculates all training samples which have not been trained before
         */
        void calculateTrainingSamples();

        /**
         * \brief Creates the proxy method selected by the settings
         */
        std::unique_ptr<ProxyMethod> createProxyMethod() const;
    };
}


