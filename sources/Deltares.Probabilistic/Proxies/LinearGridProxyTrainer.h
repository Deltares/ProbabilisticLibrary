// Copyright (C) Stichting Deltares. All rights reserved.
//
#pragma once

#include <vector>

#include "ProxyTrainer.h"
#include "../Model/ModelSample.h"

namespace Deltares::Proxies
{
    class LinearGridProxyTrainer final : public ProxyTrainer
    {
    public:
        void checkValues(std::vector<double> values);
        std::vector<Models::ModelSample> getTrainingSet() override;
    };
}