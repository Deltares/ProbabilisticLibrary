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
#include "GaussianProxyMethod.h"
#include "GaussianProcess.h"

#include <algorithm>
#include <cmath>
#include <memory>
#include <stdexcept>

namespace Deltares::Proxies
{
    ProxyCoefficients GaussianProxyMethod::train(std::vector<Models::ModelSample*>& trainingSamples)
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

    void GaussianProxyMethod::invoke(Models::ModelSample& sample, ProxyCoefficients& proxyCoefficients)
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

}
