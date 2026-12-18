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
#include "BFGS.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace Deltares::Optimization
{
    namespace
    {
        using Vector = std::vector<double>;

        double dot(const Vector& left, const Vector& right)
        {
            double result = 0;
            for (size_t i = 0; i < left.size(); ++i)
            {
                result += left[i] * right[i];
            }
            return result;
        }

        Vector multiply(const std::vector<Vector>& matrix, const Vector& vector)
        {
            Vector result(vector.size(), 0.0);
            for (size_t row = 0; row < matrix.size(); ++row)
            {
                for (size_t column = 0; column < vector.size(); ++column)
                {
                    result[row] += matrix[row][column] * vector[column];
                }
            }
            return result;
        }

        Vector subtract(const Vector& left, const Vector& right)
        {
            Vector result(left.size());
            for (size_t i = 0; i < left.size(); ++i)
            {
                result[i] = left[i] - right[i];
            }
            return result;
        }

        Vector addScaled(const Vector& values, const Vector& direction, double scale)
        {
            Vector result(values.size());
            for (size_t i = 0; i < values.size(); ++i)
            {
                result[i] = values[i] + scale * direction[i];
            }
            return result;
        }

        void updateInverseHessian(std::vector<Vector>& inverseHessian,
                                  const Vector& step,
                                  const Vector& gradientChange)
        {
            const double curvature = dot(step, gradientChange);
            if (!(curvature > 1e-12))
            {
                return;
            }

            const double rho = 1.0 / curvature;
            const Vector hessianGradient = multiply(inverseHessian, gradientChange);
            const double factor = (1.0 + rho * dot(gradientChange, hessianGradient)) * rho;

            for (size_t row = 0; row < step.size(); ++row)
            {
                for (size_t column = 0; column < step.size(); ++column)
                {
                    inverseHessian[row][column] += factor * step[row] * step[column]
                        - rho * (step[row] * hessianGradient[column] + hessianGradient[row] * step[column]);
                }
            }
        }
    }

    std::vector<double> BFGS::findMaximum(const Objective& objective,
                                          const Gradient& gradient,
                                          const std::vector<double>& lowerBounds,
                                          const std::vector<double>& upperBounds,
                                          const std::vector<double>& initialValues)
    {
        const size_t dimension = initialValues.size();
        if (dimension == 0 || lowerBounds.size() != dimension || upperBounds.size() != dimension)
        {
            throw std::invalid_argument("BFGS requires non-empty, equally sized values and bounds.");
        }

        Vector values = initialValues;
        for (size_t i = 0; i < dimension; ++i)
        {
            if (!std::isfinite(lowerBounds[i]) || !std::isfinite(upperBounds[i]) || lowerBounds[i] > upperBounds[i])
            {
                throw std::invalid_argument("BFGS bounds must be finite and ordered.");
            }
            values[i] = std::clamp(values[i], lowerBounds[i], upperBounds[i]);
        }

        auto evaluate = [&](const Vector& point)
        {
            const double value = objective(point);
            if (!std::isfinite(value))
            {
                throw std::runtime_error("BFGS objective returned a non-finite value.");
            }
            Vector derivative = gradient(point);
            if (derivative.size() != dimension ||
                std::ranges::any_of(derivative, [](double item) { return !std::isfinite(item); }))
            {
                throw std::runtime_error("BFGS gradient returned invalid values.");
            }
            for (double& item : derivative)
            {
                item = -item;
            }
            return std::pair<double, Vector>(-value, std::move(derivative));
        };

        auto [currentValue, currentGradient] = evaluate(values);
        std::vector<Vector> inverseHessian(dimension, Vector(dimension, 0.0));
        for (size_t i = 0; i < dimension; ++i)
        {
            inverseHessian[i][i] = 1.0;
        }

        constexpr int maximumIterations = 200;
        constexpr double gradientTolerance = 1e-7;
        for (int iteration = 0; iteration < maximumIterations; ++iteration)
        {
            Vector direction = multiply(inverseHessian, currentGradient);
            for (double& item : direction)
            {
                item = -item;
            }
            for (size_t i = 0; i < dimension; ++i)
            {
                if ((values[i] <= lowerBounds[i] && direction[i] < 0) ||
                    (values[i] >= upperBounds[i] && direction[i] > 0))
                {
                    direction[i] = 0;
                }
            }

            double slope = dot(currentGradient, direction);
            if (std::sqrt(dot(currentGradient, currentGradient)) < gradientTolerance)
            {
                break;
            }
            if (!(slope < 0))
            {
                direction = currentGradient;
                slope = dot(currentGradient, direction);
                inverseHessian.assign(dimension, Vector(dimension, 0.0));
                for (size_t i = 0; i < dimension; ++i)
                {
                    inverseHessian[i][i] = 1.0;
                }
            }

            double scale = 1.0;
            Vector nextValues;
            double nextValue = currentValue;
            Vector nextGradient;
            bool accepted = false;
            for (int lineSearch = 0; lineSearch < 40; ++lineSearch)
            {
                nextValues = addScaled(values, direction, scale);
                for (size_t i = 0; i < dimension; ++i)
                {
                    nextValues[i] = std::clamp(nextValues[i], lowerBounds[i], upperBounds[i]);
                }
                if (nextValues == values)
                {
                    scale *= 0.5;
                    continue;
                }

                auto evaluated = evaluate(nextValues);
                nextValue = evaluated.first;
                nextGradient = std::move(evaluated.second);
                const Vector actualStep = subtract(nextValues, values);
                if (nextValue <= currentValue + 1e-4 * dot(currentGradient, actualStep))
                {
                    accepted = true;
                    break;
                }
                scale *= 0.5;
            }

            if (!accepted)
            {
                break;
            }

            const Vector step = subtract(nextValues, values);
            const Vector gradientChange = subtract(nextGradient, currentGradient);
            updateInverseHessian(inverseHessian, step, gradientChange);
            values = std::move(nextValues);
            currentValue = nextValue;
            currentGradient = std::move(nextGradient);
        }

        return values;
    }
}
