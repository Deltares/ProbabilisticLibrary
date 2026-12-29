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
#include <optional>
#include <string>
#include <vector>

#include "ProxyCoefficientSet.h"
#include "../Model/ModelSample.h"

namespace Deltares::Proxies
{
    /**
     * \brief Combines a proxy model and settings
     */
    class ProxyMethod
    {
    public:
        virtual ~ProxyMethod() = default;

        /**
         * \brief Calculates the result of a sample using the proxy method
         * \param sample Sample for which the model results will be calculated
         * \param proxyCoefficients The coefficients needed for the proxy to calculate the output values
         */
        virtual void invoke(Models::ModelSample& sample, ProxyCoefficientSet& proxyCoefficients);

        /**
         * \brief Gets the names of the coefficients for the proxy method
         * \param stochastNames Names of the varying stochasts aligned with sample values
         * \return Names of the coefficients for the proxy method
         */
        virtual std::vector<std::string> getCoefficientNames(const std::vector<std::string>& stochastNames)
        {
            return {};
        }

        /**
         * \brief Trains the proxy method
         * \param trainingSamples Samples which are used for training
         * \param stochastNames Names of the varying stochasts aligned with sample values
         * \param outputNames Names of the output parameters
         */
        virtual ProxyCoefficientSet train(std::vector<Models::ModelSample*>& trainingSamples, const std::vector<std::string>& stochastNames, const std::vector<std::string>& outputNames);

        /**
         * \brief Gets a training sample for refinement if available.
         * \return Empty optional when no sample is available (default behavior).
         */
        virtual std::optional<Models::ModelSample> getTrainingSample() const
        {
            return std::nullopt;
        }

        /**
         * \brief Indicates whether the proxy can be updated with new training samples
         */
        virtual bool canUpdate()
        {
            return true;
        }

        /**
         * \brief Indicates whether the final result should be added for update
         */
        virtual bool updateFinal()
        {
            return true;
        }

        /**
         * \brief Gets an indication how important it is that the sample should be added to the training samples
         * \return Learn indication, where a higher value indicates a higher importance
         */
        virtual double getLearnValue(const Models::ModelSample& sample)
        {
            return std::nan("");
        }

    protected:
        /**
         * \brief Trains the proxy method for one particular output value
         * \param trainingSamples Samples which are used for training
         * \param proxyValues Values to be proxied
         * \param stochastNames Names of the varying stochasts aligned with sample values
         */
        virtual ProxyCoefficient trainValue(const std::vector<Models::ModelSample*>& trainingSamples,  const std::vector<double>& proxyValues) = 0;

        /**
         * \brief Gets the output value for one particular output value calculated by the proxy
         * \param inputValues Input values of the sample
         * \param coefficients Coefficients for the output value
         */
        virtual double invokeValue(const std::vector<double>& inputValues, const ProxyCoefficient& coefficients) = 0;
    };
}


