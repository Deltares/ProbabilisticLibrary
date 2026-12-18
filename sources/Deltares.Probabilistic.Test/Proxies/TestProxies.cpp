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
#include "TestProxies.h"

#include "../ProjectBuilder.h"

#include "../../Deltares.Probabilistic/Optimization/BFGS.h"
#include "../../Deltares.Probabilistic/Proxies/GaussianProcess.h"
#include "../../Deltares.Probabilistic/Proxies/GaussianProxyModel.h"
#include "../../Deltares.Probabilistic/Proxies/ProxyModel.h"
#include "../../Deltares.Probabilistic/Proxies/LinearProxyMethod.h"
#include "../../Deltares.Probabilistic/Proxies/SecondOrderProxyModel.h"
#include "../../Deltares.Probabilistic/Reliability/ProxyReliabilityProject.h"
#include "../../Deltares.Probabilistic/Utils/ProbabilisticLibraryException.h"

#include <cmath>
#include <gtest/gtest.h>

namespace Deltares::Probabilistic::Test
{

    void TestProxies::testLinearModel() const
    {
        std::shared_ptr<Proxies::ProxyModelRunner> modelRunner = ProjectBuilder::BuildLinearProxyProject(2);

        Models::Sample sample = Models::Sample(std::vector<double> {1.0, 0.5});

        modelRunner->ProxySettings->InitializationType = Proxies::ProxyInitializationType::Single;
        modelRunner->ProxySettings->MethodType = Proxies::ProxyMethodType::FirstOrder;

        testProxy(modelRunner, sample);
    }

    void TestProxies::testLinearOutputOnlyModel() const
    {
        std::shared_ptr<Proxies::ProxyModelRunner> modelRunner = ProjectBuilder::BuildLinearOutputOnlyProxyProject();

        Models::Sample sample = Models::Sample(std::vector<double> {1.0, 0.5});

        modelRunner->ProxySettings->InitializationType = Proxies::ProxyInitializationType::Single;
        modelRunner->ProxySettings->MethodType = Proxies::ProxyMethodType::FirstOrder;

        testProxy(modelRunner, sample);
    }

    void TestProxies::testProxy(std::shared_ptr<Proxies::ProxyModelRunner> modelRunner, Models::Sample& sample) const
    {
        modelRunner->setAllowProxy(false);

        Models::Evaluation eval1 = modelRunner->getEvaluation(sample);

        modelRunner->setAllowProxy(true);

        modelRunner->initializeForRun();

        Models::Evaluation eval2 = modelRunner->getEvaluation(sample);

        EXPECT_FALSE(eval1.usedProxy);
        EXPECT_TRUE(eval2.usedProxy);

        for (size_t i = 0; i < eval1.OutputValues.size(); i++)
        {
            EXPECT_NEAR(eval1.OutputValues[i], eval2.OutputValues[i], margin);
        }

        if (!std::isnan(eval1.Z))
        {
            EXPECT_NEAR(eval1.Z, eval2.Z, margin);
        }
    }

    class CountingProxyMethod : public Proxies::LinearProxyMethod
    {
    public:
        explicit CountingProxyMethod(int& count) : count(count) {}

        Proxies::ProxyCoefficients train(std::vector<Models::ModelSample*>& samples) override
        {
            ++count;
            return LinearProxyMethod::train(samples);
        }

    private:
        int& count;
    };

    TEST(ProxyModelTest, UsesExplicitlyTrainedMethodWithoutRetrainingOnInitialization)
    {
        auto model = std::make_shared<Models::ZModel>();
        Proxies::ProxyModel proxy(model);
        proxy.trainingSamples.emplace_back(std::vector<double>{0.0});
        proxy.trainingSamples.back().Z = 2.0;
        proxy.trainingSamples.emplace_back(std::vector<double>{1.0});
        proxy.trainingSamples.back().Z = 1.0;
        auto samples = proxy.prepareTrainingSamples();
        int trainingCount = 0;
        auto method = std::make_unique<CountingProxyMethod>(trainingCount);
        auto coefficients = method->train(samples);
        proxy.setTrainedProxy(std::move(method), std::move(coefficients));

        proxy.initializeForRun();
        proxy.initializeForRun();
        Models::ModelSample sample(std::vector<double>{0.5});
        proxy.invoke(sample);
        EXPECT_EQ(trainingCount, 1);
        EXPECT_TRUE(sample.UsedProxy);
        EXPECT_NEAR(sample.Z, 1.5, 1e-10);
        EXPECT_THROW(proxy.setTrainedProxy(nullptr, Proxies::ProxyCoefficients()), Reliability::ProbabilisticLibraryException);
    }

    TEST(BFGSTest, MaximizesWithinBounds)
    {
        auto optimum = Optimization::BFGS::findMaximum(
            [](const std::vector<double>& values) { return -(values[0] - 2.0) * (values[0] - 2.0); },
            [](const std::vector<double>& values) { return std::vector<double>{-2.0 * (values[0] - 2.0)}; },
            {0.0}, {5.0}, {0.0});
        ASSERT_EQ(optimum.size(), 1u);
        EXPECT_NEAR(optimum[0], 2.0, 1e-5);
    }

    TEST(GaussianProcessTest, RegressionPredictsTrainingValues)
    {
        Proxies::ProxySettings settings;
        Proxies::GaussianProcessRegression regression(settings);
        regression.train({
            Proxies::GaussianRegressionSample({0.0}, 0.0),
            Proxies::GaussianRegressionSample({0.5}, 0.5),
            Proxies::GaussianRegressionSample({1.0}, 1.0)});

        const auto prediction = regression.predict({0.5});
        EXPECT_NEAR(prediction.Prediction, 0.5, 0.05);
        EXPECT_GE(prediction.Variance, 0.0);
    }

    TEST(GaussianProcessTest, ClassificationRecognizesMissingResponses)
    {
        Proxies::ProxySettings settings;
        Proxies::GaussianProcessClassification classification(settings);
        classification.train({
            Proxies::GaussianClassificationSample({0.0}, 0),
            Proxies::GaussianClassificationSample({0.5}, 1),
            Proxies::GaussianClassificationSample({1.0}, 1)});

        EXPECT_EQ(classification.predict({1.0}).Prediction, 1);
    }

    TEST(ProxyMethodTest, SecondOrderRegressionIncludesQuadraticAndCrossTerms)
    {
        auto model = std::make_shared<Models::ZModel>([](Models::ModelSample& sample)
        {
            sample.Z = 1.0 + 2.0 * sample.Values[0] + 3.0 * sample.Values[1]
                + 4.0 * sample.Values[0] * sample.Values[0]
                + 5.0 * sample.Values[1] * sample.Values[1]
                + 6.0 * sample.Values[0] * sample.Values[1];
        });
        Proxies::ProxyModel proxy(model);

        const std::vector<std::vector<double>> values = {
            {-1.0, -1.0}, {-1.0, 0.0}, {-1.0, 1.0},
            {0.0, -1.0}, {0.0, 0.0}, {0.0, 1.0},
            {1.0, -1.0}, {1.0, 0.0}, {1.0, 1.0}
        };
        for (const auto& value : values)
        {
            Models::ModelSample sample(value);
            model->invoke(sample);
            proxy.trainingSamples.push_back(sample);
        }

        proxy.settings->MethodType = Proxies::ProxyMethodType::SecondOrder;
        auto trainingSamples = proxy.prepareTrainingSamples();
        auto method = proxy.createProxyMethod();
        auto coefficients = method->train(trainingSamples);
        Models::ModelSample sample(std::vector<double>{0.25, -0.5});
        method->invoke(sample, coefficients);

        const double expected = 1.0 + 2.0 * 0.25 + 3.0 * -0.5
            + 4.0 * 0.25 * 0.25 + 5.0 * -0.5 * -0.5
            + 6.0 * 0.25 * -0.5;
        EXPECT_NEAR(sample.Z, expected, 1e-10);
    }

    TEST(SecondOrderProxyModelTest, TrainsWeightedLinearFallbackForZAndOutputs)
    {
        auto model = std::make_shared<Models::ZModel>();
        Proxies::SecondOrderProxyModel proxy(model);
        proxy.trainingSamples.emplace_back(std::vector<double>{0.0, 0.0});
        proxy.trainingSamples.emplace_back(std::vector<double>{1.0, 0.0});
        proxy.trainingSamples.emplace_back(std::vector<double>{0.0, 1.0});
        proxy.trainingSamples.emplace_back(std::vector<double>{0.0, 0.0});
        const std::vector<double> responses = {0.0, 1.0, 1.0, 4.0};
        for (size_t i = 0; i < responses.size(); ++i)
        {
            proxy.trainingSamples[i].Z = responses[i];
            proxy.trainingSamples[i].OutputValues = {2.0 * responses[i]};
        }
        proxy.trainingSamples.back().Weight = 2.0;
        auto samples = proxy.prepareTrainingSamples();
        auto method = proxy.createProxyMethod();
        auto coefficients = method->train(samples);
        Models::ModelSample result(std::vector<double>{0.0, 0.0});
        method->invoke(result, coefficients);

        EXPECT_EQ(coefficients.zCoefficients.coefficients.size(), 3u);
        EXPECT_NEAR(result.Z, 3.2, 1e-10);
        ASSERT_EQ(result.OutputValues.size(), 1u);
        EXPECT_NEAR(result.OutputValues[0], 6.4, 1e-10);
    }

    TEST(SecondOrderProxyModelTest, EnablesTermsWhenEnoughSamplesAreAvailable)
    {
        const std::vector<std::vector<double>> points = {
            {0.0, 0.0}, {1.0, 0.0}, {0.0, 1.0}, {-1.0, 0.0}, {0.0, -1.0}, {1.0, 1.0}
        };
        for (size_t count : {3u, 5u, 6u})
        {
            SCOPED_TRACE(count);
            std::vector<Models::ModelSample> storage;
            for (size_t i = 0; i < count; ++i)
            {
                storage.emplace_back(points[i]);
                const double x = points[i][0];
                const double y = points[i][1];
                storage.back().Z = 1.0 + 2.0 * x + 3.0 * y;
                if (count >= 5) storage.back().Z += 4.0 * x * x + 5.0 * y * y;
                if (count >= 6) storage.back().Z += 6.0 * x * y;
            }
            std::vector<Models::ModelSample*> samples;
            for (auto& sample : storage) samples.push_back(&sample);
            Proxies::SecondOrderProxyMethod method;
            auto coefficients = method.train(samples);
            Models::ModelSample result(std::vector<double>{0.25, 0.5});
            method.invoke(result, coefficients);
            double expected = 1.0 + 2.0 * 0.25 + 3.0 * 0.5;
            if (count >= 5) expected += 4.0 * 0.25 * 0.25 + 5.0 * 0.5 * 0.5;
            if (count >= 6) expected += 6.0 * 0.25 * 0.5;
            EXPECT_EQ(coefficients.zCoefficients.coefficients.size(), count);
            EXPECT_NEAR(result.Z, expected, 1e-10);
        }
    }

    TEST(SecondOrderProxyModelTest, RejectsInvalidTrainingSamples)
    {
        Proxies::SecondOrderProxyMethod method;
        std::vector<Models::ModelSample*> samples;
        EXPECT_THROW(method.train(samples), Reliability::ProbabilisticLibraryException);
        Models::ModelSample first(std::vector<double>{0.0});
        samples.push_back(&first);
        EXPECT_THROW(method.train(samples), Reliability::ProbabilisticLibraryException);
        Models::ModelSample second(std::vector<double>{0.0, 1.0});
        samples.push_back(&second);
        EXPECT_THROW(method.train(samples), Reliability::ProbabilisticLibraryException);
        samples[1] = nullptr;
        EXPECT_THROW(method.train(samples), Reliability::ProbabilisticLibraryException);
    }

    TEST(GaussianProxyModelTest, TrainsAndReturnsPredictionUncertainty)
    {
        auto model = std::make_shared<Models::ZModel>([](Models::ModelSample& sample)
        {
            sample.Z = sample.Values[0];
        });
        Proxies::GaussianProxyModel proxy(model);
        proxy.settings->CalculateUncertainty = true;
        proxy.trainingSamples.emplace_back(std::vector<double>{0.0});
        proxy.trainingSamples.back().Z = 0.0;
        proxy.trainingSamples.emplace_back(std::vector<double>{0.5});
        proxy.trainingSamples.back().Z = 0.5;
        proxy.trainingSamples.emplace_back(std::vector<double>{1.0});
        proxy.trainingSamples.back().Z = 1.0;

        auto trainingSamples = proxy.prepareTrainingSamples();
        auto method = proxy.createProxyMethod();
        auto coefficients = method->train(trainingSamples);
        Models::ModelSample sample(std::vector<double>{0.5});
        method->invoke(sample, coefficients);

        EXPECT_NEAR(sample.Z, 0.5, 0.05);
        EXPECT_TRUE(std::isfinite(sample.ZDeviation));
    }

    void testCumulativeProxyTraining(bool useOutput)
    {
        Reliability::ProxyReliabilityProject wrapper;
        auto project = wrapper.reliabilityProject;
        project->stochasts.push_back(ProjectBuilder::getNormalStochast());
        project->correlation = std::make_shared<Statistics::CorrelationMatrix>(true);
        project->correlation->Init(project->stochasts);
        std::vector<double> calls;
        project->model = std::make_shared<Models::ZModel>([&calls, useOutput](Models::ModelSample& sample)
        {
            calls.push_back(sample.Values[0]);
            double z = 3.0 - sample.Values[0] - 0.1 * sample.Values[0] * sample.Values[0];
            if (useOutput)
            {
                sample.OutputValues[0] = z;
            }
            else
            {
                sample.Z = z;
            }
        });
        if (useOutput)
        {
            project->model->outputParameters.push_back(std::make_shared<Models::ModelInputParameter>("result"));
        }
        auto originalModel = project->model;
        auto originalConverter = originalModel->zValueConverter;
        wrapper.proxySettings->NumberOfRuns = 3;
        wrapper.zTolerance = 0;
        wrapper.run();

        ASSERT_FALSE(wrapper.converged);
        ASSERT_EQ(wrapper.designPoints.size(), 3u);
        ASSERT_EQ(calls.size(), 5u);
        EXPECT_EQ(wrapper.modelRuns, 5);
        EXPECT_EQ(project->model, originalModel);
        EXPECT_EQ(originalModel->zValueConverter, originalConverter);
        EXPECT_EQ(project->designPoint, wrapper.designPoint);
        EXPECT_EQ(wrapper.designPoint->ContributingDesignPoints.size(), 2u);
        EXPECT_NEAR(calls[0], 0.1, 1e-7);
        EXPECT_NEAR(calls[1], 0.5, 1e-7);

        for (size_t iteration = 0; iteration < wrapper.designPoints.size(); ++iteration)
        {
            EXPECT_NEAR(calls[iteration + 2], wrapper.designPoints[iteration]->Alphas[0]->X, 1e-7);
            double meanX = 0;
            double meanZ = 0;
            const size_t count = iteration + 2;
            for (size_t i = 0; i < count; ++i)
            {
                meanX += calls[i];
                meanZ += 3.0 - calls[i] - 0.1 * calls[i] * calls[i];
            }
            meanX /= count;
            meanZ /= count;
            double covariance = 0;
            double variance = 0;
            for (size_t i = 0; i < count; ++i)
            {
                const double dx = calls[i] - meanX;
                const double z = 3.0 - calls[i] - 0.1 * calls[i] * calls[i];
                covariance += dx * (z - meanZ);
                variance += dx * dx;
            }
            const double slope = covariance / variance;
            const double expectedDesignPoint = meanX - meanZ / slope;
            EXPECT_NEAR(wrapper.designPoints[iteration]->Alphas[0]->X, expectedDesignPoint, 1e-4);
        }
    }

    TEST(ProxyReliabilityProjectTest, UsesGaussianProxyModelForGprSettings)
    {
        Reliability::ProxyReliabilityProject wrapper;
        auto project = wrapper.reliabilityProject;
        project->stochasts.push_back(ProjectBuilder::getNormalStochast());
        project->correlation = std::make_shared<Statistics::CorrelationMatrix>(true);
        project->correlation->Init(project->stochasts);
        project->model = std::make_shared<Models::ZModel>([](Models::ModelSample& sample)
        {
            sample.Z = 3.0 - sample.Values[0] - 0.1 * sample.Values[0] * sample.Values[0];
        });
        wrapper.proxySettings->MethodType = Proxies::ProxyMethodType::GPR;
        wrapper.proxySettings->NumberOfRuns = 1;
        wrapper.zTolerance = 0;

        wrapper.run();

        EXPECT_FALSE(wrapper.converged);
        ASSERT_EQ(wrapper.designPoints.size(), 1u);
        EXPECT_EQ(wrapper.modelRuns, 3);
    }

    TEST(ProxyReliabilityProjectTest, AccumulatesZOnlyDesignPoints)
    {
        testCumulativeProxyTraining(false);
    }

    TEST(ProxyReliabilityProjectTest, AccumulatesOutputDesignPoints)
    {
        testCumulativeProxyTraining(true);
    }

    TEST(ProxyReliabilityProjectTest, SupportsOutputModelsAndFreshRepeatedRuns)
    {
        Reliability::ProxyReliabilityProject wrapper;
        auto project = wrapper.reliabilityProject;
        project->stochasts.push_back(ProjectBuilder::getNormalStochast());
        project->correlation = std::make_shared<Statistics::CorrelationMatrix>(true);
        project->correlation->Init(project->stochasts);
        int calls = 0;
        project->model = std::make_shared<Models::ZModel>([&calls](Models::ModelSample& sample)
        {
            ++calls;
            sample.OutputValues[0] = 2.0 - sample.Values[0];
        });
        project->model->outputParameters.push_back(std::make_shared<Models::ModelInputParameter>("result"));

        wrapper.run();
        ASSERT_TRUE(wrapper.converged);
        ASSERT_EQ(wrapper.designPoints.size(), 1u);
        EXPECT_NEAR(wrapper.designPoint->Beta, 2.0, 1e-4);
        EXPECT_EQ(wrapper.modelRuns, 3);
        EXPECT_EQ(calls, 3);

        wrapper.run();
        EXPECT_TRUE(wrapper.converged);
        EXPECT_EQ(wrapper.designPoints.size(), 1u);
        EXPECT_EQ(wrapper.modelRuns, 3);
        EXPECT_EQ(calls, 6);
    }

    TEST(ProxyReliabilityProjectTest, UsesCorrelatedInputs)
    {
        Reliability::ProxyReliabilityProject wrapper;
        auto project = wrapper.reliabilityProject;
        project->stochasts.push_back(ProjectBuilder::getNormalStochast());
        project->stochasts.push_back(ProjectBuilder::getNormalStochast());
        project->correlation = std::make_shared<Statistics::CorrelationMatrix>(true);
        project->correlation->Init(project->stochasts);
        project->correlation->SetCorrelation(0, 1, 0.4, CorrelationType::Gaussian);
        project->model = std::make_shared<Models::ZModel>([](Models::ModelSample& sample)
        {
            sample.Z = 2.0 - sample.Values[0] - sample.Values[1];
        });

        wrapper.run();
        ASSERT_TRUE(wrapper.converged);
        EXPECT_NEAR(wrapper.designPoint->Beta, 2.0 / std::sqrt(2.8), 1e-4);
        EXPECT_EQ(wrapper.modelRuns, 4);
    }

    TEST(ProxyReliabilityProjectTest, StopsAtIterationLimitAndRejectsUnsupportedTraining)
    {
        Reliability::ProxyReliabilityProject wrapper;
        auto project = wrapper.reliabilityProject;
        project->stochasts.push_back(ProjectBuilder::getNormalStochast());
        project->correlation = std::make_shared<Statistics::CorrelationMatrix>(true);
        project->correlation->Init(project->stochasts);
        project->model = std::make_shared<Models::ZModel>([](Models::ModelSample& sample)
        {
            sample.Z = 3.0 - sample.Values[0] - 0.1 * sample.Values[0] * sample.Values[0];
        });
        wrapper.proxySettings->NumberOfRuns = 1;
        wrapper.zTolerance = 0;
        wrapper.run();
        EXPECT_FALSE(wrapper.converged);
        EXPECT_EQ(wrapper.designPoints.size(), 1u);
        EXPECT_EQ(wrapper.modelRuns, 3);

        wrapper.proxySettings->InitializationType = static_cast<Proxies::ProxyInitializationType>(-1);
        EXPECT_THROW(wrapper.run(), Reliability::ProbabilisticLibraryException);
        EXPECT_EQ(wrapper.designPoint, nullptr);
        EXPECT_EQ(project->designPoint, nullptr);
        EXPECT_TRUE(wrapper.designPoints.empty());
    }
}

