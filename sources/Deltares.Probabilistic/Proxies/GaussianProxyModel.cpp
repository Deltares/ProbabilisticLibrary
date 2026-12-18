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
#include "GaussianProxyModel.h"

#include "GaussianProcess.h"

#include <algorithm>
#include <cmath>
#include <memory>
#include <stdexcept>

namespace Deltares::Proxies
{
    namespace
    {
        class GaussianProxyMethod : public ProxyMethod
        {
        public:
            explicit GaussianProxyMethod(const ProxySettings& settings) : settings(settings) {}

            ProxyCoefficients train(std::vector<Models::ModelSample*>& trainingSamples) override
            {
                if (trainingSamples.empty())
                {
                    throw Reliability::ProbabilisticLibraryException("Gaussian proxy training set is empty.");
                }

                if (trainingSamples.front() == nullptr)
                {
                    throw Reliability::ProbabilisticLibraryException("Gaussian proxy training sample is null.");
                }
                const size_t outputCount = trainingSamples.front()->OutputValues.size();
                for (const Models::ModelSample* sample : trainingSamples)
                {
                    if (sample == nullptr || sample->OutputValues.size() != outputCount)
                    {
                        throw Reliability::ProbabilisticLibraryException("Gaussian proxy training samples have inconsistent output sizes.");
                    }
                }

                outputClassifiers.clear();
                outputRegressions.clear();
                outputClassifiers.resize(outputCount);
                outputRegressions.resize(outputCount);
                for (size_t outputIndex = 0; outputIndex < outputCount; ++outputIndex)
                {
                    trainResponse(trainingSamples, [outputIndex](const Models::ModelSample& sample) { return sample.OutputValues[outputIndex]; },
                        outputClassifiers[outputIndex], outputRegressions[outputIndex]);
                }
                trainResponse(trainingSamples, [](const Models::ModelSample& sample) { return sample.Z; },
                    zClassifier, zRegression);
                return {};
            }

            void invoke(Models::ModelSample& sample, ProxyCoefficients&) override
            {
                if (sample.OutputValues.size() != outputRegressions.size())
                {
                    sample.OutputValues.resize(outputRegressions.size());
                }

                std::vector<double> variances;
                for (size_t i = 0; i < sample.OutputValues.size(); ++i)
                {
                    sample.OutputValues[i] = predict(sample.Values, outputClassifiers[i].get(), outputRegressions[i].get(), variances);
                }

                sample.Z = predict(sample.Values, zClassifier.get(), zRegression.get(), variances);
                if (settings.CalculateUncertainty && !variances.empty())
                {
                    double meanVariance = 0.0;
                    for (double variance : variances)
                    {
                        meanVariance += variance;
                    }
                    sample.ZDeviation = std::sqrt(std::max(0.0, meanVariance / variances.size()));
                }
                else
                {
                    sample.ZDeviation = std::nan("");
                }
            }

        protected:
            ProxyCoefficient trainValue(const std::vector<Models::ModelSample*>&, const std::vector<double>&) override
            {
                throw Reliability::ProbabilisticLibraryException("Gaussian proxy training uses Gaussian process models.");
            }

            double invokeValue(const std::vector<double>&, const ProxyCoefficient&) override
            {
                throw Reliability::ProbabilisticLibraryException("Gaussian proxy predictions require Gaussian process models.");
            }

        private:
            ProxySettings settings;
            std::vector<std::unique_ptr<GaussianProcessClassification>> outputClassifiers;
            std::vector<std::unique_ptr<GaussianProcessRegression>> outputRegressions;
            std::unique_ptr<GaussianProcessClassification> zClassifier;
            std::unique_ptr<GaussianProcessRegression> zRegression;

            template<typename Selector>
            void trainResponse(const std::vector<Models::ModelSample*>& samples,
                               Selector select,
                               std::unique_ptr<GaussianProcessClassification>& classifier,
                               std::unique_ptr<GaussianProcessRegression>& regression)
            {
                bool hasMissing = false;
                bool hasFinite = false;
                std::vector<GaussianClassificationSample> classificationSamples;
                std::vector<GaussianRegressionSample> regressionSamples;
                classificationSamples.reserve(samples.size());
                regressionSamples.reserve(samples.size());
                for (const Models::ModelSample* sample : samples)
                {
                    const double observation = select(*sample);
                    hasMissing = hasMissing || std::isnan(observation);
                    if (std::isfinite(observation))
                    {
                        hasFinite = true;
                        regressionSamples.emplace_back(sample->Values, observation);
                    }
                    classificationSamples.emplace_back(sample->Values, std::isnan(observation) ? 1 : 0);
                }

                if (hasMissing)
                {
                    classifier = std::make_unique<GaussianProcessClassification>(settings);
                    classifier->train(classificationSamples);
                }
                if (hasFinite)
                {
                    regression = std::make_unique<GaussianProcessRegression>(settings);
                    regression->train(regressionSamples);
                }
            }

            double predict(const std::vector<double>& values,
                           const GaussianProcessClassification* classifier,
                           const GaussianProcessRegression* regression,
                           std::vector<double>& variances) const
            {
                if (classifier != nullptr)
                {
                    const GaussianClassificationSample classification = classifier->predict(values);
                    if (classification.Prediction == 1)
                    {
                        variances.push_back(classification.Variance);
                        return std::nan("");
                    }
                }
                if (regression != nullptr)
                {
                    const GaussianRegressionSample prediction = regression->predict(values);
                    variances.push_back(prediction.Variance);
                    return prediction.Prediction;
                }
                return std::nan("");
            }
        };
    }

    std::unique_ptr<ProxyMethod> GaussianProxyModel::createProxyMethod() const
    {
        if (!settings)
        {
            throw Reliability::ProbabilisticLibraryException("Proxy settings are not set.");
        }
        return std::make_unique<GaussianProxyMethod>(*settings);
    }
}
