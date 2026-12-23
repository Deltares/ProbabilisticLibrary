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

#include "ReliabilityProject.h"
#include "ProxyModelProject.h"

#include <functional>

namespace Deltares::Reliability
{
    /**
     * \brief Iteratively trains a proxy and runs a reliability project on it.
     */
    class ProxyReliabilityProject : public ProxyModelProject
    {
    public:
        std::shared_ptr<ReliabilityProject> reliabilityProject = std::make_shared<ReliabilityProject>();

        /** Results of the most recent run, in iteration order. */
        std::vector<std::shared_ptr<DesignPoint>> designPoints;
        std::shared_ptr<DesignPoint> designPoint = nullptr;

        /** Run at most proxySettings->NumberOfRuns reliability calculations. */
        void run() override;
        void runWithExternalProxy();

        void stop() override
        {
            reliabilityProject->stop();
        }

        std::function<void()> buildProxy;
        std::function<void()> checkDesignPoint;
        std::function<void()> processDesignPoint;
        std::function<void()> checkUpdate;
        std::function<void()> updateProxy;
        std::function<void()> setUncertaintyOffset;
        std::shared_ptr<DesignPoint> initialDesignPoint;
        std::shared_ptr<DesignPoint> lowDesignPoint;
        std::shared_ptr<DesignPoint> highDesignPoint;
        int iteration = 0;
        bool updateRequired = false;
        bool callbackFailed = false;
        double uncertaintyOffset = 0;

    private:
        void invokeProxyCallback(const std::function<void()>& callback);
        void calculateExternalDesignPoint();
    };
}
