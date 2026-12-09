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

#include "../../Deltares.Probabilistic/Server/Handlers/CombineProjectHandler.h"
#include "../../Deltares.Probabilistic/Server/Handlers/ModelProjectHandler.h"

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
}
