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
        std::vector<Models::ModelSample> getTrainingSet() override;
    };
}