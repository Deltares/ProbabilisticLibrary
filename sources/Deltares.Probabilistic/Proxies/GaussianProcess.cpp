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
#include "GaussianProcess.h"

#include "../Optimization/BFGS.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <numeric>
#include <stdexcept>
#include <utility>

namespace Deltares::Proxies
{
    namespace
    {
        using Matrix = std::vector<std::vector<double>>;
        using Vector = std::vector<double>;

        double dot(const Vector& left, const Vector& right)
        {
            return std::inner_product(left.begin(), left.end(), right.begin(), 0.0);
        }

        bool cholesky(const Matrix& matrix, Matrix& lower)
        {
            const size_t size = matrix.size();
            lower.assign(size, Vector(size, 0.0));
            for (size_t row = 0; row < size; ++row)
            {
                for (size_t column = 0; column <= row; ++column)
                {
                    double value = matrix[row][column];
                    for (size_t k = 0; k < column; ++k)
                    {
                        value -= lower[row][k] * lower[column][k];
                    }
                    if (row == column)
                    {
                        if (!(value > 0) || !std::isfinite(value))
                        {
                            return false;
                        }
                        lower[row][column] = std::sqrt(value);
                    }
                    else
                    {
                        lower[row][column] = value / lower[column][column];
                    }
                }
            }
            return true;
        }

        bool stableCholesky(const Matrix& matrix, Matrix& lower)
        {
            if (cholesky(matrix, lower))
            {
                return true;
            }
            Matrix strengthened = matrix;
            for (size_t i = 0; i < strengthened.size(); ++i)
            {
                strengthened[i][i] += 1e-4;
            }
            return cholesky(strengthened, lower);
        }

        Vector solveLower(const Matrix& lower, const Vector& right)
        {
            Vector result(right.size(), 0.0);
            for (size_t row = 0; row < right.size(); ++row)
            {
                double value = right[row];
                for (size_t column = 0; column < row; ++column)
                {
                    value -= lower[row][column] * result[column];
                }
                result[row] = value / lower[row][row];
            }
            return result;
        }

        Vector solveCholesky(const Matrix& lower, const Vector& right)
        {
            Vector result = solveLower(lower, right);
            for (size_t offset = 0; offset < result.size(); ++offset)
            {
                const size_t row = result.size() - offset - 1;
                double value = result[row];
                for (size_t column = row + 1; column < result.size(); ++column)
                {
                    value -= lower[column][row] * result[column];
                }
                result[row] = value / lower[row][row];
            }
            return result;
        }

        double baseCovariance(KernelType type, const Vector& left, const Vector& right, const Vector& lengths)
        {
            if (left.size() != right.size() || left.size() != lengths.size())
            {
                throw std::invalid_argument("Gaussian process input dimensions do not match.");
            }

            double distanceSquared = 0;
            for (size_t i = 0; i < left.size(); ++i)
            {
                const double scaled = (left[i] - right[i]) / lengths[i];
                distanceSquared += scaled * scaled;
            }
            const double distance = std::sqrt(distanceSquared);
            switch (type)
            {
            case KernelType::SquaredExponential:
                return std::exp(-0.5 * distanceSquared);
            case KernelType::Matern12:
                return std::exp(-distance);
            case KernelType::Matern32:
            {
                const double scaled = std::sqrt(3.0) * distance;
                return (1.0 + scaled) * std::exp(-scaled);
            }
            case KernelType::Matern52:
            {
                const double scaled = std::sqrt(5.0) * distance;
                return (1.0 + scaled + (5.0 / 3.0) * distanceSquared) * std::exp(-scaled);
            }
            default:
                throw std::invalid_argument("Unsupported Gaussian process kernel.");
            }
        }

        struct RegressionParameters
        {
            double signal;
            double noise;
            Vector lengths;
        };

        RegressionParameters decodeRegressionParameters(const Vector& values, bool useNoise)
        {
            size_t index = 0;
            RegressionParameters result;
            result.noise = useNoise ? values[index++] : 0.0;
            result.signal = values[index++];
            result.lengths.assign(values.begin() + static_cast<std::ptrdiff_t>(index), values.end());
            return result;
        }

        Matrix regressionCovariance(const std::vector<Vector>& locations,
                                    KernelType type,
                                    const RegressionParameters& parameters,
                                    bool includeNoise)
        {
            Matrix result(locations.size(), Vector(locations.size()));
            for (size_t row = 0; row < locations.size(); ++row)
            {
                for (size_t column = 0; column < locations.size(); ++column)
                {
                    result[row][column] = parameters.signal * baseCovariance(type, locations[row], locations[column], parameters.lengths);
                    if (includeNoise && row == column)
                    {
                        result[row][column] += parameters.noise;
                    }
                }
            }
            return result;
        }

        double regressionLogLikelihood(const std::vector<Vector>& locations,
                                       const Vector& observations,
                                       KernelType type,
                                       bool useNoise,
                                       const Vector& loggedParameters)
        {
            Vector parameters(loggedParameters.size());
            std::transform(loggedParameters.begin(), loggedParameters.end(), parameters.begin(), [](double value) { return std::exp(value); });
            const RegressionParameters decoded = decodeRegressionParameters(parameters, useNoise);
            Matrix lower;
            if (!stableCholesky(regressionCovariance(locations, type, decoded, true), lower))
            {
                return -1e100;
            }

            const Vector alpha = solveCholesky(lower, observations);
            double logDeterminantHalf = 0;
            for (size_t i = 0; i < lower.size(); ++i)
            {
                logDeterminantHalf += std::log(lower[i][i]);
            }
            const double result = -0.5 * dot(observations, alpha) - logDeterminantHalf
                - 0.5 * static_cast<double>(observations.size()) * std::log(2.0 * std::acos(-1.0));
            return std::isfinite(result) ? result : -1e100;
        }

        Vector finiteDifferenceGradient(const Optimization::BFGS::Objective& objective, const Vector& values)
        {
            Vector result(values.size());
            for (size_t i = 0; i < values.size(); ++i)
            {
                Vector lower = values;
                Vector upper = values;
                const double step = 1e-4 * std::max(1.0, std::abs(values[i]));
                lower[i] -= step;
                upper[i] += step;
                result[i] = (objective(upper) - objective(lower)) / (2.0 * step);
            }
            return result;
        }

        double logistic(double value)
        {
            if (value >= 0)
            {
                const double e = std::exp(-value);
                return 1.0 / (1.0 + e);
            }
            const double e = std::exp(value);
            return e / (1.0 + e);
        }

        struct ClassificationState
        {
            Vector probabilities;
            Vector squareRootWeights;
            Vector alpha;
            Matrix lower;
            double logLikelihood = -1e100;
        };

        bool getClassificationState(const Matrix& covariance, const Vector& observations, ClassificationState& state)
        {
            const size_t size = observations.size();
            Vector latent(size, 0.0);
            double previousLikelihood = -std::numeric_limits<double>::infinity();
            for (int iteration = 0; iteration < 100; ++iteration)
            {
                state.probabilities.resize(size);
                state.squareRootWeights.resize(size);
                Vector weights(size);
                for (size_t i = 0; i < size; ++i)
                {
                    state.probabilities[i] = logistic(latent[i]);
                    weights[i] = state.probabilities[i] * (1.0 - state.probabilities[i]);
                    state.squareRootWeights[i] = std::sqrt(weights[i]);
                }

                Matrix system(size, Vector(size));
                for (size_t row = 0; row < size; ++row)
                {
                    for (size_t column = 0; column < size; ++column)
                    {
                        system[row][column] = state.squareRootWeights[row] * covariance[row][column] * state.squareRootWeights[column];
                    }
                    system[row][row] += 1.0;
                }
                if (!stableCholesky(system, state.lower))
                {
                    return false;
                }

                Vector right(size);
                for (size_t i = 0; i < size; ++i)
                {
                    right[i] = weights[i] * latent[i] + observations[i] - state.probabilities[i];
                }
                Vector covarianceProduct(size, 0.0);
                for (size_t row = 0; row < size; ++row)
                {
                    for (size_t column = 0; column < size; ++column)
                    {
                        covarianceProduct[row] += covariance[row][column] * right[column];
                    }
                    covarianceProduct[row] *= state.squareRootWeights[row];
                }
                const Vector solved = solveCholesky(state.lower, covarianceProduct);
                state.alpha.resize(size);
                for (size_t i = 0; i < size; ++i)
                {
                    state.alpha[i] = right[i] - state.squareRootWeights[i] * solved[i];
                }

                Vector nextLatent(size, 0.0);
                for (size_t row = 0; row < size; ++row)
                {
                    for (size_t column = 0; column < size; ++column)
                    {
                        nextLatent[row] += covariance[row][column] * state.alpha[column];
                    }
                }
                latent = std::move(nextLatent);

                double likelihood = -0.5 * dot(state.alpha, latent);
                for (size_t i = 0; i < size; ++i)
                {
                    const double signedValue = (2.0 * observations[i] - 1.0) * latent[i];
                    likelihood -= signedValue > 0
                        ? std::log1p(std::exp(-signedValue))
                        : -signedValue + std::log1p(std::exp(signedValue));
                    likelihood -= std::log(state.lower[i][i]);
                }
                if (!std::isfinite(likelihood))
                {
                    return false;
                }
                if (likelihood - previousLikelihood < 1e-10)
                {
                    state.logLikelihood = previousLikelihood;
                    return std::isfinite(previousLikelihood);
                }
                previousLikelihood = likelihood;
            }
            state.logLikelihood = previousLikelihood;
            return std::isfinite(previousLikelihood);
        }

        double classificationLogLikelihood(const std::vector<Vector>& locations,
                                           const Vector& observations,
                                           const Vector& loggedParameters)
        {
            Vector parameters(loggedParameters.size());
            std::transform(loggedParameters.begin(), loggedParameters.end(), parameters.begin(), [](double value) { return std::exp(value); });
            const double signal = parameters.front();
            Vector lengths(parameters.begin() + 1, parameters.end());
            Matrix covariance(locations.size(), Vector(locations.size()));
            for (size_t row = 0; row < locations.size(); ++row)
            {
                for (size_t column = 0; column < locations.size(); ++column)
                {
                    covariance[row][column] = signal * baseCovariance(KernelType::SquaredExponential, locations[row], locations[column], lengths);
                }
            }
            ClassificationState state;
            return getClassificationState(covariance, observations, state) ? state.logLikelihood : -1e100;
        }
    }

    Vector GaussianProcess::getStartValues(size_t dimension)
    {
        return Vector(dimension, 1.0);
    }

    Vector GaussianProcess::fit(const std::function<double(const Vector&)>& likelihood,
                                const std::function<Vector(const Vector&)>& likelihoodGradient,
                                const Vector& lowerBounds,
                                const Vector& upperBounds,
                                const Vector& initialValues)
    {
        Vector optimized = Optimization::BFGS::findMaximum(likelihood, likelihoodGradient,
            lowerBounds, upperBounds, initialValues);
        std::transform(optimized.begin(), optimized.end(), optimized.begin(), [](double value) { return std::exp(value); });
        return optimized;
    }

    GaussianRegressionSample::GaussianRegressionSample(std::vector<double> location, double observation)
        : Location(std::move(location)), Observation(observation)
    {
    }

    void GaussianRegressionSample::setResults(double prediction, double variance)
    {
        Prediction = prediction;
        Variance = variance;
    }

    GaussianClassificationSample::GaussianClassificationSample(std::vector<double> location, int observation)
        : Location(std::move(location)), Observation(observation)
    {
    }

    void GaussianClassificationSample::setResults(int prediction, double variance)
    {
        Prediction = prediction;
        Variance = variance;
    }

    class GaussianProcessRegression::Implementation
    {
    public:
        explicit Implementation(const ProxySettings& proxySettings) : settings(proxySettings) {}

        ProxySettings settings;
        std::vector<Vector> locations;
        Vector observations;
        Vector parameters;
        Matrix lower;
        Vector alpha;
        bool trained = false;

        void updateState()
        {
            const RegressionParameters decoded = decodeRegressionParameters(parameters, settings.UseNoise);
            if (!stableCholesky(regressionCovariance(locations, settings.KernelType, decoded, true), lower))
            {
                throw std::runtime_error("Unable to factor the Gaussian process covariance matrix.");
            }
            alpha = solveCholesky(lower, observations);
        }
    };

    GaussianProcessRegression::GaussianProcessRegression(const ProxySettings& settings)
        : implementation(std::make_unique<Implementation>(settings))
    {
    }

    GaussianProcessRegression::~GaussianProcessRegression() = default;
    GaussianProcessRegression::GaussianProcessRegression(GaussianProcessRegression&&) noexcept = default;
    GaussianProcessRegression& GaussianProcessRegression::operator=(GaussianProcessRegression&&) noexcept = default;

    void GaussianProcessRegression::train(const std::vector<GaussianRegressionSample>& samples)
    {
        if (samples.empty())
        {
            throw std::invalid_argument("Gaussian process regression requires training samples.");
        }
        const size_t dimension = samples.front().Location.size();
        if (dimension == 0)
        {
            throw std::invalid_argument("Gaussian process regression requires at least one input dimension.");
        }

        implementation->locations.clear();
        implementation->observations.clear();
        for (const auto& sample : samples)
        {
            if (sample.Location.size() != dimension || !std::isfinite(sample.Observation))
            {
                throw std::invalid_argument("Gaussian process regression training data are invalid.");
            }
            implementation->locations.push_back(sample.Location);
            implementation->observations.push_back(sample.Observation);
        }

        const size_t parameterCount = dimension + 1 + (implementation->settings.UseNoise ? 1 : 0);
        implementation->parameters = getStartValues(parameterCount);
        size_t index = 0;
        if (implementation->settings.UseNoise)
        {
            implementation->parameters[index++] = 1e-5;
        }
        implementation->parameters[index++] = 1.0;

        Vector lowerBounds(parameterCount);
        Vector upperBounds(parameterCount);
        for (size_t i = 0; i < parameterCount; ++i)
        {
            const bool noiseParameter = implementation->settings.UseNoise && i == 0;
            const bool signalParameter = i == (implementation->settings.UseNoise ? 1u : 0u);
            lowerBounds[i] = std::log(noiseParameter ? 1e-10 : (signalParameter ? 0.01 : 0.001));
            upperBounds[i] = std::log(noiseParameter ? 0.01 : (signalParameter ? 1000.0 : 10000.0));
        }

        Vector loggedParameters(parameterCount);
        std::transform(implementation->parameters.begin(), implementation->parameters.end(), loggedParameters.begin(), [](double value) { return std::log(value); });
        auto objective = [&](const Vector& values)
        {
            return regressionLogLikelihood(implementation->locations, implementation->observations,
                implementation->settings.KernelType, implementation->settings.UseNoise, values);
        };
        implementation->parameters = fit(objective,
            [&](const Vector& values) { return finiteDifferenceGradient(objective, values); },
            lowerBounds, upperBounds, loggedParameters);
        implementation->updateState();
        implementation->trained = true;
    }

    GaussianRegressionSample GaussianProcessRegression::predict(const std::vector<double>& location) const
    {
        if (implementation->parameters.empty() || location.size() != implementation->parameters.size() - 1 - (implementation->settings.UseNoise ? 1 : 0))
        {
            throw std::invalid_argument("Gaussian process regression is not trained for this input dimension.");
        }

        const RegressionParameters decoded = decodeRegressionParameters(implementation->parameters, implementation->settings.UseNoise);
        double mean = 0;
        double variance = decoded.signal + decoded.noise;
        if (implementation->trained)
        {
            Vector crossCovariance(implementation->locations.size());
            for (size_t i = 0; i < implementation->locations.size(); ++i)
            {
                crossCovariance[i] = decoded.signal * baseCovariance(implementation->settings.KernelType,
                    location, implementation->locations[i], decoded.lengths);
            }
            mean = dot(crossCovariance, implementation->alpha);
            const Vector projected = solveLower(implementation->lower, crossCovariance);
            variance -= dot(projected, projected);
        }
        GaussianRegressionSample result(location, std::numeric_limits<double>::quiet_NaN());
        result.setResults(mean, std::max(0.0, variance));
        return result;
    }

    class GaussianProcessClassification::Implementation
    {
    public:
        explicit Implementation(const ProxySettings& proxySettings) : settings(proxySettings) {}

        ProxySettings settings;
        std::vector<Vector> locations;
        Vector observations;
        Vector parameters;
        ClassificationState state;
    };

    GaussianProcessClassification::GaussianProcessClassification(const ProxySettings& settings)
        : implementation(std::make_unique<Implementation>(settings))
    {
    }

    GaussianProcessClassification::~GaussianProcessClassification() = default;
    GaussianProcessClassification::GaussianProcessClassification(GaussianProcessClassification&&) noexcept = default;
    GaussianProcessClassification& GaussianProcessClassification::operator=(GaussianProcessClassification&&) noexcept = default;

    void GaussianProcessClassification::train(const std::vector<GaussianClassificationSample>& samples)
    {
        if (samples.empty())
        {
            throw std::invalid_argument("Gaussian process classification requires training samples.");
        }
        const size_t dimension = samples.front().Location.size();
        if (dimension == 0)
        {
            throw std::invalid_argument("Gaussian process classification requires at least one input dimension.");
        }

        implementation->locations.clear();
        implementation->observations.clear();
        for (const auto& sample : samples)
        {
            if (sample.Location.size() != dimension || (sample.Observation != 0 && sample.Observation != 1))
            {
                throw std::invalid_argument("Gaussian process classification training data are invalid.");
            }
            implementation->locations.push_back(sample.Location);
            implementation->observations.push_back(static_cast<double>(sample.Observation));
        }

        const size_t parameterCount = dimension + 1;
        implementation->parameters.assign(parameterCount, 1.0);
        Vector initialParameters = getStartValues(parameterCount);
        initialParameters[0] = 10.0;
        Vector lowerBounds(parameterCount, std::log(0.001));
        Vector upperBounds(parameterCount, std::log(10000.0));
        lowerBounds[0] = std::log(0.01);
        upperBounds[0] = std::log(1000.0);
        Vector loggedParameters(parameterCount);
        std::transform(initialParameters.begin(), initialParameters.end(), loggedParameters.begin(), [](double value) { return std::log(value); });

        auto objective = [&](const Vector& values)
        {
            return classificationLogLikelihood(implementation->locations, implementation->observations, values);
        };
        implementation->parameters = fit(objective,
            [&](const Vector& values) { return finiteDifferenceGradient(objective, values); },
            lowerBounds, upperBounds, loggedParameters);

        Vector lengths(implementation->parameters.begin() + 1, implementation->parameters.end());
        Matrix covariance(implementation->locations.size(), Vector(implementation->locations.size()));
        for (size_t row = 0; row < covariance.size(); ++row)
        {
            for (size_t column = 0; column < covariance.size(); ++column)
            {
                covariance[row][column] = implementation->parameters[0] * baseCovariance(KernelType::SquaredExponential,
                    implementation->locations[row], implementation->locations[column], lengths);
            }
        }
        if (!getClassificationState(covariance, implementation->observations, implementation->state))
        {
            throw std::runtime_error("Unable to fit Gaussian process classification model.");
        }
    }

    GaussianClassificationSample GaussianProcessClassification::predict(const std::vector<double>& location) const
    {
        if (implementation->parameters.empty() || location.size() != implementation->parameters.size() - 1)
        {
            throw std::invalid_argument("Gaussian process classification is not trained for this input dimension.");
        }
        const double signal = implementation->parameters.front();
        Vector lengths(implementation->parameters.begin() + 1, implementation->parameters.end());
        double latent = 0;
        for (size_t i = 0; i < implementation->locations.size(); ++i)
        {
            const double covariance = signal * baseCovariance(KernelType::SquaredExponential,
                location, implementation->locations[i], lengths);
            latent += covariance * (implementation->observations[i] - implementation->state.probabilities[i]);
        }
        GaussianClassificationSample result(location);
        result.setResults(latent > 0 ? 1 : 0, 0.0);
        return result;
    }
}
