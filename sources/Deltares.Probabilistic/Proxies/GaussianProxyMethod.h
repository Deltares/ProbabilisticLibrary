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

#include "GaussianProcess.h"
#include "ProxyModel.h"
#include "ProxySettings.h"

namespace Deltares::Proxies
{
    class GaussianProxyMethod : public ProxyMethod
    {
    public:
        explicit GaussianProxyMethod() = default;

        ProxySettings settings;

        std::vector<std::string> getCoefficientNames(const std::vector<std::string>& stochastNames) override;
        ProxyCoefficientSet train(std::vector<Models::ModelSample*>& trainingSamples,
            const std::vector<std::string>& stochastNames) override;

        void invoke(Models::ModelSample& sample, ProxyCoefficientSet& proxyCoefficients) override;

        bool updateFinal() override
        {
            return false;
        }

        double getLearnValue(const Models::ModelSample& sample) override
        {
            return std::abs(sample.Z / sample.ZDeviation);
        }


    protected:
        ProxyCoefficient trainValue(const std::vector<Models::ModelSample*>&,
            const std::vector<double>&,
            const std::vector<std::string>&) override
        {
            throw Reliability::ProbabilisticLibraryException("Gaussian proxy training uses Gaussian process models.");
        }

        double invokeValue(const std::vector<double>&, const ProxyCoefficient&) override
        {
            throw Reliability::ProbabilisticLibraryException("Gaussian proxy predictions require Gaussian process models.");
        }

    private:
        std::vector<std::unique_ptr<GaussianProcessClassification>> outputClassifiers;
        std::vector<std::unique_ptr<GaussianProcessRegression>> outputRegressions;
        std::unique_ptr<GaussianProcessClassification> zClassifier;
        std::unique_ptr<GaussianProcessRegression> zRegression;

        template<typename Selector>
        void trainResponse(const std::vector<Models::ModelSample*>& samples,
            Selector select,
            std::unique_ptr<GaussianProcessClassification>& classifier,
            std::unique_ptr<GaussianProcessRegression>& regression);

        double predict(const std::vector<double>& values,
            const GaussianProcessClassification* classifier,
            const GaussianProcessRegression* regression,
            std::vector<double>& variances) const;
    };
}
