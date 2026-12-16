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

#include "../../Deltares.Probabilistic/Proxies/ProxyModel.h"
#include "../../Deltares.Probabilistic/Reliability/ProxyReliabilityProject.h"
#include "../../Deltares.Probabilistic/Utils/ProbabilisticLibraryException.h"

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

    TEST(ProxyReliabilityProjectTest, RetrainsAroundDesignPointUntilTrueModelConverges)
    {
        Reliability::ProxyReliabilityProject wrapper;
        auto project = wrapper.reliabilityProject;
        project->stochasts.push_back(ProjectBuilder::getNormalStochast());
        project->correlation = std::make_shared<Statistics::CorrelationMatrix>(true);
        project->correlation->Init(project->stochasts);
        std::vector<double> calls;
        project->model = std::make_shared<Models::ZModel>([&calls](Models::ModelSample& sample)
        {
            calls.push_back(sample.Values[0]);
            sample.Z = 3.0 - sample.Values[0] - 0.1 * sample.Values[0] * sample.Values[0];
        });
        auto originalModel = project->model;
        auto originalConverter = originalModel->zValueConverter;
        wrapper.zTolerance = 1e-5;
        wrapper.run();

        ASSERT_TRUE(wrapper.converged);
        ASSERT_GT(wrapper.designPoints.size(), 1u);
        ASSERT_EQ(wrapper.designPoints.size() * 3, calls.size());
        EXPECT_EQ(wrapper.modelRuns, static_cast<int>(calls.size()));
        EXPECT_EQ(project->model, originalModel);
        EXPECT_EQ(originalModel->zValueConverter, originalConverter);
        EXPECT_EQ(project->designPoint, wrapper.designPoint);
        EXPECT_NEAR(wrapper.designPoints[0]->Alphas[0]->U, calls[4], 1e-7);
        EXPECT_NEAR(3.0 - calls.back() - 0.1 * calls.back() * calls.back(), 0.0, wrapper.zTolerance);
        EXPECT_EQ(wrapper.designPoint->ContributingDesignPoints.size(), wrapper.designPoints.size() - 1);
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

        wrapper.proxySettings->InitializationType = Proxies::ProxyInitializationType::Random;
        EXPECT_THROW(wrapper.run(), Reliability::ProbabilisticLibraryException);
        EXPECT_EQ(wrapper.designPoint, nullptr);
        EXPECT_EQ(project->designPoint, nullptr);
        EXPECT_TRUE(wrapper.designPoints.empty());
    }
}

