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

#include <functional>
#include <memory>
#include <vector>

#include "ProxySettings.h"

namespace Deltares::Proxies
{
    class GaussianProcess
    {
    protected:
        static std::vector<double> getStartValues(size_t dimension);
        static std::vector<double> fit(const std::function<double(const std::vector<double>&)>& likelihood,
                                       const std::function<std::vector<double>(const std::vector<double>&)>& likelihoodGradient,
                                       const std::vector<double>& lowerBounds,
                                       const std::vector<double>& upperBounds,
                                       const std::vector<double>& initialValues);
    };

    struct GaussianRegressionSample
    {
        std::vector<double> Location;
        double Observation;
        double Prediction = 0;
        double Variance = 0;

        explicit GaussianRegressionSample(std::vector<double> location, double observation);
        void setResults(double prediction, double variance);
    };

    struct GaussianClassificationSample
    {
        std::vector<double> Location;
        int Observation;
        int Prediction = -1;
        double Variance = 0;

        explicit GaussianClassificationSample(std::vector<double> location, int observation = -1);
        void setResults(int prediction, double variance);
    };

    class GaussianProcessRegression : public GaussianProcess
    {
    public:
        explicit GaussianProcessRegression(const ProxySettings& settings);
        ~GaussianProcessRegression();
        GaussianProcessRegression(GaussianProcessRegression&&) noexcept;
        GaussianProcessRegression& operator=(GaussianProcessRegression&&) noexcept;
        GaussianProcessRegression(const GaussianProcessRegression&) = delete;
        GaussianProcessRegression& operator=(const GaussianProcessRegression&) = delete;

        void train(const std::vector<GaussianRegressionSample>& samples);
        GaussianRegressionSample predict(const std::vector<double>& location) const;

    private:
        class Implementation;
        std::unique_ptr<Implementation> implementation;
    };

    class GaussianProcessClassification : public GaussianProcess
    {
    public:
        explicit GaussianProcessClassification(const ProxySettings& settings);
        ~GaussianProcessClassification();
        GaussianProcessClassification(GaussianProcessClassification&&) noexcept;
        GaussianProcessClassification& operator=(GaussianProcessClassification&&) noexcept;
        GaussianProcessClassification(const GaussianProcessClassification&) = delete;
        GaussianProcessClassification& operator=(const GaussianProcessClassification&) = delete;

        void train(const std::vector<GaussianClassificationSample>& samples);
        GaussianClassificationSample predict(const std::vector<double>& location) const;

    private:
        class Implementation;
        std::unique_ptr<Implementation> implementation;
    };
}
