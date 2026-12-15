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
#include <gtest/gtest.h>

#include "../ProjectBuilder.h"
#include "../../Deltares.Probabilistic/Model/ModelSampleStruct.h"
#include "../../Deltares.Probabilistic/Server/Handlers/CombineProjectHandler.h"
#include "../../Deltares.Probabilistic/Server/Handlers/ModelProjectHandler.h"
#include "../../Deltares.Probabilistic/Utils/ProbabilisticLibraryException.h"

namespace Deltares::Probabilistic::Test
{
    TEST(ProgressCallbacksTest, HandlersKeepCallbacksAfterRegistration)
    {
        auto verifyCallbacks = [](auto& handler, const auto& project)
        {
            double observedProgress = -1.0;
            int observedStep = -1;
            int observedLoop = -1;
            double observedReliability = -1.0;
            double observedConvergence = -1.0;
            int observedType = -1;
            std::string observedText;

            {
                Models::ProgressCallback progress = [&](double value) { observedProgress = value; };
                Models::DetailedProgressCallback detailed = [&](int step, int loop, double reliability, double convergence)
                {
                    observedStep = step;
                    observedLoop = loop;
                    observedReliability = reliability;
                    observedConvergence = convergence;
                };
                Models::TextualProgressCallback textual = [&](int type, const char* text)
                {
                    observedType = type;
                    observedText = text;
                };
                handler.SetProgressCallBacks(project, progress, detailed, textual);
            }

            ASSERT_NE(project->progressIndicator, nullptr);
            project->progressIndicator->doProgress(0.5);
            project->progressIndicator->doDetailedProgress(2, 3, 1.25, 0.125);
            project->progressIndicator->doTextualProgress(Models::Detailed, "working");

            EXPECT_DOUBLE_EQ(observedProgress, 0.5);
            EXPECT_EQ(observedStep, 2);
            EXPECT_EQ(observedLoop, 3);
            EXPECT_DOUBLE_EQ(observedReliability, 1.25);
            EXPECT_DOUBLE_EQ(observedConvergence, 0.125);
            EXPECT_EQ(observedType, Models::Detailed);
            EXPECT_EQ(observedText, "working");
        };

        Server::ModelProjectHandler modelHandler;
        verifyCallbacks(modelHandler, std::make_shared<Models::ModelProject>());
        Server::CombineProjectHandler combineHandler;
        verifyCallbacks(combineHandler, std::make_shared<Reliability::CombineProject>());
    }

    TEST(ModelCallbacksTest, CapturingCallbacksAreOwnedAndCanBeCleared)
    {
        Server::ModelProjectHandler handler;
        auto project = std::make_shared<Models::ModelProject>();
        int singleCalls = 0;
        int multipleCalls = 0;
        int nextCalls = 0;
        std::weak_ptr<int> runLifetime;
        {
            Models::ZValuesCallback single = [&](const double* input, int size, double* output)
            {
                EXPECT_EQ(size, 1);
                ++singleCalls;
                output[0] = input[0] + 2.0;
            };
            Models::ZValuesMultipleCallback multiple = [&](int count, double** input, int size, double** output)
            {
                EXPECT_EQ(count, 2);
                EXPECT_EQ(size, 1);
                ++multipleCalls;
                for (int i = 0; i < count; ++i)
                {
                    output[i][0] = input[i][0] + 4.0;
                }
            };
            auto runState = std::make_shared<int>(42);
            runLifetime = runState;
            Models::EmptyCallback run = [runState]() {};
            Models::EmptyCallback next = [&]() { ++nextCalls; };
            handler.SetCallBack(project, "model", single);
            handler.SetMultipleCallBack(project, "model", multiple);
            handler.SetEmptyCallBack(project, "run_samples", run);
            handler.SetEmptyCallBack(project, "next", next);
        }

        ASSERT_NE(project->model, nullptr);
        EXPECT_FALSE(runLifetime.expired());
        project->model->inputParameters.push_back(std::make_shared<Models::ModelInputParameter>());
        project->model->outputParameters.push_back(std::make_shared<Models::ModelInputParameter>());
        project->model->setAllowRepository(false);
        project->model->setUseZFromSample(true);
        project->model->initializeForRun();
        Models::ModelSample first(std::vector<double>{3.0});
        Models::ModelSample second(std::vector<double>{5.0});
        project->model->invoke(first);
        ASSERT_EQ(first.OutputValues.size(), 1u);
        EXPECT_DOUBLE_EQ(first.OutputValues[0], 5.0);
        EXPECT_EQ(singleCalls, 1);

        std::vector<Models::ModelSample*> samples{&first, &second};
        project->model->invoke(samples);
        ASSERT_EQ(second.OutputValues.size(), 1u);
        EXPECT_DOUBLE_EQ(first.OutputValues[0], 7.0);
        EXPECT_DOUBLE_EQ(second.OutputValues[0], 9.0);
        EXPECT_EQ(multipleCalls, 1);
        project->model->next();
        EXPECT_EQ(nextCalls, 1);

        handler.SetEmptyCallBack(project, "run_samples", nullptr);
        handler.SetEmptyCallBack(project, "next", nullptr);
        EXPECT_TRUE(runLifetime.expired());
        project->model->next();
        EXPECT_EQ(nextCalls, 1);
        handler.SetMultipleCallBack(project, "model", nullptr);
        project->model->setMaxProcesses(1);
        project->model->invoke(samples);
        EXPECT_EQ(multipleCalls, 1);
        EXPECT_EQ(singleCalls, 3);
        EXPECT_DOUBLE_EQ(first.OutputValues[0], 5.0);
        EXPECT_DOUBLE_EQ(second.OutputValues[0], 7.0);
    }

    TEST(ModelCallbacksTest, EmptySingleCallbackReportsMissingCallback)
    {
        Models::ZModel model(Models::ZValuesCallback{});
        EXPECT_FALSE(model.callbackAssigned());
        Models::ModelSample sample(std::vector<double>{1.0});
        EXPECT_THROW(model.invoke(sample), Reliability::ProbabilisticLibraryException);
    }

    TEST(ModelCallbacksTest, SampleCallbackCanBeReassignedAfterClearing)
    {
        Server::ModelProjectHandler handler;
        auto project = ProjectBuilder::getRunProject(ProjectBuilder::getTriangularLinearProject());
        project->settings->RunSettings->UseZFromSample = true;
        handler.SetCallBack(project, "model", nullptr);
        ASSERT_FALSE(project->model->callbackAssigned());
        project->run();
        EXPECT_EQ(project->evaluation, nullptr);

        auto callback = +[](Models::ModelSampleStruct* sample) { sample->Z = 42.0; };
        handler.SetModelSampleCallBack(project, "model", callback);
        ASSERT_TRUE(project->model->callbackAssigned());
        project->run();
        ASSERT_NE(project->evaluation, nullptr);
        EXPECT_DOUBLE_EQ(project->evaluation->Z, 42.0);

        handler.SetModelSampleCallBack(project, "model", nullptr);
        EXPECT_FALSE(project->model->callbackAssigned());
        Models::ModelSample sample(std::vector<double>{1.0});
        EXPECT_THROW(project->model->invoke(sample), Reliability::ProbabilisticLibraryException);
        project->run();
        EXPECT_EQ(project->evaluation, nullptr);

        handler.SetModelSampleCallBack(project, "model", callback);
        ASSERT_TRUE(project->model->callbackAssigned());
        project->run();
        ASSERT_NE(project->evaluation, nullptr);
        EXPECT_DOUBLE_EQ(project->evaluation->Z, 42.0);
    }
}
