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
#include "../../Deltares.Probabilistic/Model/RandomSampleGenerator.h"
#include "../../Deltares.Probabilistic/Proxies/FullFactorialProxyTrainer.h"
#include "../../Deltares.Probabilistic/Proxies/GaussianProcess.h"
#include "../../Deltares.Probabilistic/Proxies/LinearGridProxyMethod.h"
#include "../../Deltares.Probabilistic/Proxies/LinearGridProxyTrainer.h"
#include "../../Deltares.Probabilistic/Proxies/ProxyModel.h"
#include "../../Deltares.Probabilistic/Proxies/RandomProxyTrainer.h"
#include "../../Deltares.Probabilistic/Statistics/StandardNormal.h"
#include "../../Deltares.Probabilistic/Proxies/LinearProxyMethod.h"
#include "../../Deltares.Probabilistic/Proxies/SecondOrderProxyMethod.h"
#include "../../Deltares.Probabilistic/Reliability/ProxyReliabilityProject.h"
#include "../../Deltares.Probabilistic/Utils/ProbabilisticLibraryException.h"

#include <cmath>
#include <gtest/gtest.h>

namespace Deltares::Probabilistic::Test
{
    TEST(ProxyTrainerTest, RandomSamplesUseSeededSampleGenerator)
    {
        std::vector<std::shared_ptr<Statistics::Stochast>> stochasts{
            ProjectBuilder::getNormalStochast(), ProjectBuilder::getDeterministicStochast(4.0),
            ProjectBuilder::getNormalStochast(2.0, 3.0)};
        auto correlation = std::make_shared<Statistics::CorrelationMatrix>(true);
        correlation->Init(stochasts);
        auto converter = std::make_shared<Models::UConverter>(stochasts, correlation);
        converter->initializeForRun();

        Proxies::RandomProxyTrainer trainer;
        trainer.uConverter = converter;
        trainer.settings.Seed = 314;
        trainer.settings.NumberOfRuns = 4;
        trainer.settings.VarianceFactor = 1.7;
        const auto actual = trainer.getTrainingSet();
        const auto repeated = trainer.getTrainingSet();
        ASSERT_EQ(actual.size(), 4u);
        ASSERT_EQ(repeated.size(), actual.size());

        auto randomSettings = std::make_shared<Models::RandomSampleSettings>();
        randomSettings->Seed = trainer.settings.Seed;
        randomSettings->SkipUnvaryingParameters = false;
        converter->updateStochastSettings(randomSettings->StochastSet);
        Models::RandomSampleGenerator generator(randomSettings, randomSettings->StochastSet);
        for (size_t i = 0; i < actual.size(); ++i)
        {
            auto u = generator.getRandomSample();
            for (double& value : u.Values)
            {
                value *= trainer.settings.VarianceFactor;
            }
            const auto expected = converter->getXValues(u);
            ASSERT_EQ(actual[i].Values.size(), expected.size());
            EXPECT_EQ(repeated[i].Values, actual[i].Values);
            for (size_t j = 0; j < expected.size(); ++j)
            {
                EXPECT_NEAR(actual[i].Values[j], expected[j], 1e-12);
            }
        }

        trainer.settings.Seed++;
        const auto differentSeed = trainer.getTrainingSet();
        ASSERT_EQ(differentSeed.size(), actual.size());
        EXPECT_NE(differentSeed[0].Values, actual[0].Values);
    }

    TEST(ProxyTrainerTest, FactorialPerturbationsUseRepeatableValueGenerator)
    {
        std::vector<std::shared_ptr<Statistics::Stochast>> stochasts{ProjectBuilder::getNormalStochast(), ProjectBuilder::getNormalStochast()};
        auto correlation = std::make_shared<Statistics::CorrelationMatrix>(true);
        correlation->Init(stochasts);
        auto converter = std::make_shared<Models::UConverter>(stochasts, correlation);
        converter->initializeForRun();

        Proxies::FullFactorialProxyTrainer trainer;
        trainer.uConverter = converter;
        for (bool disturbed : {false, true})
        {
            trainer.settings.Disturbed = disturbed;
            const auto actual = trainer.getTrainingSet();
            ASSERT_EQ(actual.size(), 5u);
            Numeric::RandomValueGenerator random;
            random.initialize();
            for (size_t i = 0; i < actual.size(); ++i)
            {
                std::vector<double> u(2, 0.0);
                if (i > 0)
                {
                    for (int j = 0; j < 2; ++j)
                    {
                        const bool high = (((i - 1) >> (1 - j)) & 1) != 0;
                        const double p = (high ? trainer.settings.HighDefinition : trainer.settings.LowDefinition)
                            + (disturbed ? random.next() * 0.1 - 0.05 : 0.0);
                        u[j] = Statistics::StandardNormal::getUFromP(p);
                    }
                }
                Models::Sample sample(u);
                const auto expected = converter->getXValues(sample);
                ASSERT_EQ(actual[i].Values.size(), expected.size());
                for (size_t j = 0; j < expected.size(); ++j)
                {
                    EXPECT_NEAR(actual[i].Values[j], expected[j], 1e-12);
                }
            }
            trainer.settings.Seed++;
            const auto repeated = trainer.getTrainingSet();
            ASSERT_EQ(repeated.size(), actual.size());
            for (size_t i = 0; i < actual.size(); ++i)
            {
                EXPECT_EQ(repeated[i].Values, actual[i].Values);
            }
        }
    }

    TEST(ProxyTrainerTest, LinearGridUsesConfiguredXValuesWithCorrelatedInputs)
    {
        std::vector<std::shared_ptr<Statistics::Stochast>> stochasts{
            ProjectBuilder::getNormalStochast(), ProjectBuilder::getDeterministicStochast(4.0),
            ProjectBuilder::getNormalStochast(2.0, 3.0)};
        auto correlation = std::make_shared<Statistics::CorrelationMatrix>(true);
        correlation->Init(stochasts);
        correlation->SetCorrelation(0, 2, 0.4, CorrelationType::Gaussian);
        auto converter = std::make_shared<Models::UConverter>(stochasts, correlation);
        converter->initializeForRun();

        auto first = std::make_shared<Reliability::StochastSettings>();
        first->stochast = stochasts[0];
        first->ProxyGridValues = {-2.0, 1.0};
        auto second = std::make_shared<Reliability::StochastSettings>();
        second->stochast = stochasts[2];
        second->ProxyGridValues = {3.0, 7.0, 11.0};
        Proxies::LinearGridProxyTrainer trainer;
        trainer.uConverter = converter;
        trainer.settings.StochastSettings = {second, first};
        const auto samples = trainer.getTrainingSet();
        ASSERT_EQ(samples.size(), 6u);
        for (size_t i = 0; i < samples.size(); ++i)
        {
            ASSERT_EQ(samples[i].Values.size(), 3u);
            EXPECT_DOUBLE_EQ(samples[i].Values[0], first->ProxyGridValues[i / 3]);
            EXPECT_DOUBLE_EQ(samples[i].Values[1], 4.0);
            EXPECT_DOUBLE_EQ(samples[i].Values[2], second->ProxyGridValues[i % 3]);
        }

        second->ProxyGridValues.clear();
        EXPECT_THROW(trainer.getTrainingSet(), Reliability::ProbabilisticLibraryException);
        second->ProxyGridValues = {3.0, 3.0};
        EXPECT_THROW(trainer.getTrainingSet(), Reliability::ProbabilisticLibraryException);
        second->ProxyGridValues = {std::numeric_limits<double>::quiet_NaN()};
        EXPECT_THROW(trainer.getTrainingSet(), Reliability::ProbabilisticLibraryException);
        trainer.settings.StochastSettings = {first};
        EXPECT_THROW(trainer.getTrainingSet(), Reliability::ProbabilisticLibraryException);
        trainer.settings.StochastSettings = {nullptr};
        EXPECT_THROW(trainer.getTrainingSet(), Reliability::ProbabilisticLibraryException);
    }

    TEST(ProxyTrainerTest, LinearGridRejectsFullyCorrelatedInputs)
    {
        std::vector<std::shared_ptr<Statistics::Stochast>> stochasts{ProjectBuilder::getNormalStochast(), ProjectBuilder::getNormalStochast()};
        auto correlation = std::make_shared<Statistics::CorrelationMatrix>(true);
        correlation->Init(stochasts);
        correlation->SetCorrelation(0, 1, 1.0, CorrelationType::Gaussian);
        auto converter = std::make_shared<Models::UConverter>(stochasts, correlation);
        converter->initializeForRun();
        auto stochast = std::make_shared<Reliability::StochastSettings>();
        stochast->stochast = stochasts[0];
        stochast->ProxyGridValues = {-1.0, 1.0};
        Proxies::LinearGridProxyTrainer trainer;
        trainer.uConverter = converter;
        trainer.settings.StochastSettings = {stochast};
        EXPECT_THROW(trainer.getTrainingSet(), Reliability::ProbabilisticLibraryException);
    }

    TEST(ProxyTrainerTest, LinearGridInterpolatesSingletonAndClampedAxes)
    {
        Models::ModelSample first(std::vector<double>{2.0, 1.0});
        Models::ModelSample second(std::vector<double>{2.0, 3.0});
        first.Z = 5.0;
        second.Z = 9.0;
        first.OutputValues = {10.0};
        second.OutputValues = {18.0};
        std::vector<Models::ModelSample*> samples{&first, &second};
        Proxies::LinearGridProxyMethod method;
        auto coefficients = method.train(samples);
        Models::ModelSample interpolated(std::vector<double>{2.0, 2.0});
        method.invoke(interpolated, coefficients);
        EXPECT_DOUBLE_EQ(interpolated.Z, 7.0);
        ASSERT_EQ(interpolated.OutputValues.size(), 1u);
        EXPECT_DOUBLE_EQ(interpolated.OutputValues[0], 14.0);
        Models::ModelSample clamped(std::vector<double>{8.0, -1.0});
        method.invoke(clamped, coefficients);
        EXPECT_DOUBLE_EQ(clamped.Z, 5.0);
        EXPECT_DOUBLE_EQ(clamped.OutputValues[0], 10.0);
    }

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

    TEST(ProxyModelTest, UsesExplicitlyTrainedMethodWithoutRetrainingOnInitialization)
    {
        auto model = std::make_shared<Models::ZModel>();
        Proxies::ProxyModel proxy(model);
        proxy.trainingSamples.emplace_back(std::vector<double>{0.0});
        proxy.trainingSamples.back().Z = 2.0;
        proxy.trainingSamples.emplace_back(std::vector<double>{1.0});
        proxy.trainingSamples.back().Z = 1.0;

        proxy.settings->MethodType = Proxies::ProxyMethodType::FirstOrder;
        proxy.initializeForRun();

        Models::ModelSample sample(std::vector<double>{0.5});
        proxy.invoke(sample);
        EXPECT_TRUE(sample.UsedProxy);
        EXPECT_NEAR(sample.Z, 1.5, 1e-10);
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
        proxy.initializeForRun();

        Models::ModelSample sample(std::vector<double>{0.25, -0.5});
        proxy.invoke(sample);

        const double expected = 1.0 + 2.0 * 0.25 + 3.0 * -0.5
            + 4.0 * 0.25 * 0.25 + 5.0 * -0.5 * -0.5
            + 6.0 * 0.25 * -0.5;
        EXPECT_NEAR(sample.Z, expected, 1e-10);
    }

    TEST(SecondOrderProxyModelTest, TrainsWeightedLinearFallbackForZAndOutputs)
    {
        auto model = std::make_shared<Models::ZModel>();
        Proxies::ProxyModel proxy(model);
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

        proxy.initializeForRun();
        Models::ModelSample result(std::vector<double>{0.0, 0.0});
        proxy.invoke(result);

        EXPECT_EQ(proxy.proxyCoefficients.zCoefficients.coefficients.size(), 3u);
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
        Proxies::ProxyModel proxy(model);

        proxy.trainingSamples.emplace_back(std::vector<double>{0.0});
        proxy.trainingSamples.back().Z = 0.0;
        proxy.trainingSamples.emplace_back(std::vector<double>{0.5});
        proxy.trainingSamples.back().Z = 0.5;
        proxy.trainingSamples.emplace_back(std::vector<double>{1.0});
        proxy.trainingSamples.back().Z = 1.0;

        proxy.settings->MethodType = Proxies::ProxyMethodType::GPR;

        proxy.initializeForRun();

        Models::ModelSample sample(std::vector<double>{0.5});
        proxy.invoke(sample);

        EXPECT_NEAR(sample.Z, 0.5, 0.05);
        EXPECT_TRUE(std::isfinite(sample.ZDeviation));
    }

    void testCumulativeProxyTraining(bool useOutput)
    {
        Reliability::ProxyReliabilityProject wrapper = Reliability::ProxyReliabilityProject();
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
        project->model->inputParameters.push_back(std::make_shared<Models::ModelInputParameter>("X"));
        if (useOutput)
        {
            project->model->outputParameters.push_back(std::make_shared<Models::ModelInputParameter>("result"));
        }

        wrapper.proxySettings->MethodType = Proxies::ProxyMethodType::SecondOrder;
        wrapper.proxySettings->NumberOfRuns = 3;

        auto originalModel = project->model;
        auto originalConverter = originalModel->zValueConverter;
        wrapper.zTolerance = 0;
        wrapper.run();

        ASSERT_FALSE(wrapper.converged);
        ASSERT_EQ(wrapper.designPoint->ContributingDesignPoints.size(), 2);
        ASSERT_EQ(wrapper.designPoints.size(), 3u);
        EXPECT_EQ(wrapper.designPoints[0], wrapper.designPoint->ContributingDesignPoints[0]);
        EXPECT_EQ(wrapper.designPoints[1], wrapper.designPoint->ContributingDesignPoints[1]);
        EXPECT_EQ(wrapper.designPoints[2], wrapper.designPoint);
        ASSERT_EQ(calls.size(), 5u);
        EXPECT_EQ(wrapper.modelRuns, 5);
        EXPECT_EQ(project->designPoint, wrapper.designPoint);
        EXPECT_EQ(wrapper.designPoint->ContributingDesignPoints.size(), 2u);
        EXPECT_NEAR(wrapper.designPoint->Beta, 2.41, 0.01);
    }

    TEST(GaussianProxyModelTest, TracksSampleWithHighestPredictionUncertainty)
    {
        auto stochasts = std::vector<std::shared_ptr<Statistics::Stochast>>{ProjectBuilder::getNormalStochast()};
        auto correlation = std::make_shared<Statistics::CorrelationMatrix>(true);
        correlation->Init(stochasts);
        auto converter = std::make_shared<Models::UConverter>(stochasts, correlation);
        converter->initializeForRun();

        Proxies::ProxyModel proxy(std::make_shared<Models::ZModel>());
        proxy.setConverter(converter);
        for (double uValue : {-2.0, 0.0, 2.0})
        {
            Models::Sample uSample(std::vector<double>{uValue});
            proxy.trainingSamples.emplace_back(converter->getXValues(uSample));
            proxy.trainingSamples.back().Z = uValue;
        }
        proxy.settings->MethodType = Proxies::ProxyMethodType::GPR;
        proxy.initializeForRun();

        double highestDeviation = -1.0;
        double expectedValue = 0.0;
        for (double uValue : {-1.5, 0.25, 1.5})
        {
            Models::Sample uSample(std::vector<double>{uValue});
            Models::ModelSample sample(converter->getXValues(uSample));
            proxy.invoke(sample);
            ASSERT_TRUE(std::isfinite(sample.ZDeviation));
            if (sample.ZDeviation > highestDeviation)
            {
                highestDeviation = sample.ZDeviation;
                expectedValue = sample.Values[0];
            }
        }

        const auto mostUncertainSample = proxy.getMostUncertainSample();
        ASSERT_TRUE(mostUncertainSample.has_value());
        EXPECT_DOUBLE_EQ(mostUncertainSample->Values[0], expectedValue);

        proxy.resetMostUncertainSample();
        EXPECT_FALSE(proxy.getMostUncertainSample().has_value());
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
        ASSERT_EQ(wrapper.designPoint->ContributingDesignPoints.size(), 0);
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
        Reliability::ProxyReliabilityProject wrapper = Reliability::ProxyReliabilityProject();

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

        wrapper.proxySettings->MethodType = Proxies::ProxyMethodType::SecondOrder;
        wrapper.proxySettings->NumberOfRuns = 3;

        wrapper.run();
        ASSERT_TRUE(wrapper.converged);
        ASSERT_EQ(wrapper.designPoint->ContributingDesignPoints.size(), 0);
        EXPECT_NEAR(wrapper.designPoint->Beta, 2.0, 1e-4);
        EXPECT_EQ(wrapper.modelRuns, 3);
        EXPECT_EQ(calls, 3);

        wrapper.run();
        EXPECT_TRUE(wrapper.converged);
        EXPECT_EQ(wrapper.designPoint->ContributingDesignPoints.size(), 0);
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

        wrapper.proxySettings->MethodType = Proxies::ProxyMethodType::SecondOrder;
        wrapper.proxySettings->NumberOfRuns = 3;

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
        wrapper.proxySettings->MethodType = Proxies::ProxyMethodType::SecondOrder;
        wrapper.proxySettings->NumberOfRuns = 1;
        wrapper.zTolerance = 0;
        wrapper.run();
        EXPECT_FALSE(wrapper.converged);
        EXPECT_EQ(wrapper.designPoint->ContributingDesignPoints.size(), 0);
        EXPECT_EQ(wrapper.modelRuns, 3);
    }
}

