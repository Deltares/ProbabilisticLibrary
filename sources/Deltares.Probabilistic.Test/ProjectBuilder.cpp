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
#include "ProjectBuilder.h"
#include "../Deltares.Probabilistic/Model/DefaultValueConverter.h"
#include <iostream>

#include "../Deltares.Probabilistic/Proxies/ProxyModel.h"
#include "../Deltares.Probabilistic/Proxies/ProxyModelRunner.h"

#include "DefaultProgressIndicator.h"
#include "../Deltares.Probabilistic/Statistics/CopulaCorrelation.h"

namespace Deltares::Probabilistic::Test
{
    std::shared_ptr<Models::ModelRunner> ProjectBuilder::BuildProject() const
    {
        auto z = std::make_shared<Models::ZModel>([this](Models::ModelSample& v) { return zfunc(v); });
        auto stochast = std::vector<std::shared_ptr<Statistics::Stochast>>();
        auto dist = Statistics::DistributionType::Normal;
        std::vector<double> params{ 0.0, 1.0 };
        std::shared_ptr<Statistics::Stochast> s = std::make_shared<Statistics::Stochast>(dist, params);
        stochast.push_back(s);
        stochast.push_back(s);
        std::shared_ptr<Statistics::CorrelationMatrix> corr = std::make_shared<Statistics::CorrelationMatrix>(true);
        std::shared_ptr<Models::UConverter> uConverter = std::make_shared<Models::UConverter>(stochast, corr);
        uConverter->initializeForRun();
        std::shared_ptr<Models::ModelRunner> m = std::make_shared<Models::ModelRunner>(z, uConverter);
        return m;
    }

    std::shared_ptr<Models::ModelRunner> ProjectBuilder::BuildLinearProject(size_t nStochasts)
    {
        auto z = std::make_shared<Models::ZModel>([](Models::ModelSample& v) { return linearAutoStart(v); });
        return CreateModelRunner(nStochasts, z);
    }

    std::shared_ptr<Proxies::ProxyModelRunner> ProjectBuilder::BuildLinearProxyProject(size_t nStochasts)
    {
        auto z = std::make_shared<Models::ZModel>([](Models::ModelSample& v) { return linearAutoStart(v); });
        auto p = std::make_shared<Proxies::ProxyModel>(z);
        return CreateProxyModelRunner(nStochasts, p);
    }

    std::shared_ptr<Models::ModelRunner> ProjectBuilder::BuildLinearProjectProgress(size_t nStochasts, DefaultProgressIndicator* progress)
    {
        auto z = std::make_shared<Models::ZModel>([](Models::ModelSample& v) { return linearAutoStart(v); });
        return CreateModelRunner(nStochasts, z, progress);
    }

    std::shared_ptr<Models::ModelRunner> ProjectBuilder::BuildLinearProbabilityProject(size_t nStochasts)
    {
        auto z = std::make_shared<Models::ZModel>([](Models::ModelSample& v) { linearProbability(v); });
        return CreateModelRunner(nStochasts, z);
    }

    std::shared_ptr<Models::ModelRunner> ProjectBuilder::BuildLinearProbabilityInverseProject(size_t nStochasts)
    {
        auto z = std::make_shared<Models::ZModel>([](Models::ModelSample& v) { linearProbability(v); v.Z = 1.0 - v.Z; });
        return CreateModelRunner(nStochasts, z);
    }

    std::shared_ptr<Models::ModelRunner> ProjectBuilder::BuildLinearReliabilityProject(size_t nStochasts)
    {
        auto z = std::make_shared<Models::ZModel>([](Models::ModelSample& v) { linearReliability(v); });
        return CreateModelRunner(nStochasts, z);
    }

    std::shared_ptr<Models::ModelRunner> ProjectBuilder::BuildLinearReliabilityInverseProject(size_t nStochasts)
    {
        auto z = std::make_shared<Models::ZModel>([](Models::ModelSample& v) { linearReliability(v); v.Z = - v.Z; });
        return CreateModelRunner(nStochasts, z);
    }

    std::shared_ptr<Models::ModelRunner> ProjectBuilder::BuildLinearOutputOnlyProject()
    {
        auto zModel = std::make_shared<Models::ZModel>([](Models::ModelSample& sample) { return linearOutputOnly(sample); });
        zModel->zValueConverter = std::make_shared<Deltares::Models::DefaultValueConverter>();

        return CreateModelRunner(2, zModel);
    }

    std::shared_ptr<Proxies::ProxyModelRunner> ProjectBuilder::BuildLinearOutputOnlyProxyProject()
    {
        auto zModel = std::make_shared<Models::ZModel>([](Models::ModelSample& sample) { return linearOutputOnly(sample); });
        auto pModel = std::make_shared<Proxies::ProxyModel>(zModel);
        pModel->zValueConverter = std::make_shared<Deltares::Models::DefaultValueConverter>();

        return CreateProxyModelRunner(2, pModel);
    }

    std::shared_ptr<Models::ModelRunner> ProjectBuilder::BuildLinearOutputProject()
    {
        std::shared_ptr<Models::ZModel> z = std::make_shared<Models::ZModel>([](Models::ModelSample& v) { return linearMultiple(v); });
        return CreateModelRunner(2, z);
    }

    std::shared_ptr<Models::ModelRunner> ProjectBuilder::CreateModelRunner(size_t nStochasts, std::shared_ptr<Models::ZModel> zModel, DefaultProgressIndicator* progress)
    {
        auto stochasts = std::vector<std::shared_ptr<Statistics::Stochast>>();
        auto dist = Statistics::DistributionType::Uniform;
        std::vector<double> params{ -1.0, 1.0 };
        std::shared_ptr<Statistics::Stochast> s = std::make_shared<Statistics::Stochast>(dist, params);
        for (size_t i = 0; i < nStochasts; i++)
        {
            stochasts.push_back(s);
        }
        std::shared_ptr<Statistics::CorrelationMatrix> corr = std::make_shared<Statistics::CorrelationMatrix>(true);
        std::shared_ptr<Models::UConverter> uConverter = std::make_shared<Models::UConverter>(stochasts, corr);
        uConverter->initializeForRun();

        std::shared_ptr<Models::ProgressIndicator> progress_indicator = getProgressIndicator(progress);
        std::shared_ptr<Models::ModelRunner> modelRunner = std::make_shared<Models::ModelRunner>(zModel, uConverter, progress_indicator);
        return modelRunner;
    }

    std::shared_ptr<Proxies::ProxyModelRunner> ProjectBuilder::CreateProxyModelRunner(size_t nStochasts, std::shared_ptr<Proxies::ProxyModel> zModel, DefaultProgressIndicator* progress)
    {
        auto stochasts = std::vector<std::shared_ptr<Statistics::Stochast>>();
        auto dist = Statistics::DistributionType::Uniform;
        std::vector<double> params{ -1.0, 1.0 };
        std::shared_ptr<Statistics::Stochast> s = std::make_shared<Statistics::Stochast>(dist, params);
        for (size_t i = 0; i < nStochasts; i++)
        {
            stochasts.push_back(s);
        }
        std::shared_ptr<Statistics::CorrelationMatrix> corr = std::make_shared<Statistics::CorrelationMatrix>(true);
        std::shared_ptr<Models::UConverter> uConverter = std::make_shared<Models::UConverter>(stochasts, corr);
        uConverter->initializeForRun();

        std::shared_ptr<Models::ProgressIndicator> progress_indicator = getProgressIndicator(progress);
        std::shared_ptr<Proxies::ProxyModelRunner> modelRunner = std::make_shared<Proxies::ProxyModelRunner>(zModel, uConverter, progress_indicator);
        return modelRunner;
    }

    std::shared_ptr<Models::ModelRunner> ProjectBuilder::BuildLinearArrayProject()
    {
        auto z = std::make_shared<Models::ZModel>([](Models::ModelSample& v) { return linear(v); });
        auto stochast = std::vector<std::shared_ptr<Statistics::Stochast>>();
        auto dist = Statistics::DistributionType::Uniform;
        std::vector<double> params{ -1.0, 1.0 };
        std::shared_ptr<Statistics::Stochast> s = std::make_shared<Statistics::Stochast>(dist, params);
        s->modelParameter->isArray = true;
        s->modelParameter->arraySize = 5;
        stochast.push_back(s);
        stochast.push_back(s);
        std::shared_ptr<Statistics::CorrelationMatrix> corr = std::make_shared<Statistics::CorrelationMatrix>(true);
        std::shared_ptr<Models::UConverter> uConverter = std::make_shared<Models::UConverter>(stochast, corr);
        uConverter->initializeForRun();
        std::shared_ptr<Models::ModelRunner> m = std::make_shared<Models::ModelRunner>(z, uConverter);
        return m;
    }

    std::shared_ptr<Models::ModelRunner> ProjectBuilder::BuildLinearVaryingArrayProject()
    {
        std::shared_ptr<Models::ZModel> z = std::make_shared<Models::ZModel>([](Models::ModelSample& v) { return linear(v); });
        auto stochasts = std::vector<std::shared_ptr<Statistics::Stochast>>();
        std::shared_ptr<Statistics::Stochast> s = std::make_shared<Statistics::Stochast>();
        s->modelParameter->isArray = true;
        s->modelParameter->arraySize = 5;
        s->name = "s";
        for (int i = 0; i < s->modelParameter->arraySize; i++)
        {
            std::shared_ptr<Statistics::Stochast> s1 = std::make_shared<Statistics::Stochast>();
            s1->setDistributionType(Statistics::DistributionType::Uniform);
            s1->getProperties()->Minimum = i - 3;
            s1->getProperties()->Maximum = i - 1;
            s->ArrayVariables.push_back(s1);
        }
        stochasts.push_back(s);
        stochasts.push_back(s);
        std::shared_ptr<Statistics::CorrelationMatrix> corr = std::make_shared<Statistics::CorrelationMatrix>(true);
        std::shared_ptr<Models::UConverter> uConverter = std::make_shared<Models::UConverter>(stochasts, corr);
        uConverter->initializeForRun();
        std::shared_ptr<Models::ModelRunner> m = std::make_shared<Models::ModelRunner>(z, uConverter);
        return m;
    }

    std::shared_ptr<Models::ModelRunner> ProjectBuilder::BuildQuadraticProject()
    {
        auto z = std::make_shared<Models::ZModel>([](Models::ModelSample& v) { return quadratic(v); });
        auto stochast = std::vector<std::shared_ptr<Statistics::Stochast>>();
        auto dist = Statistics::DistributionType::Uniform;
        std::vector<double> params{ -1.0, 1.0 };
        std::shared_ptr<Statistics::Stochast> s = std::make_shared<Statistics::Stochast>(dist, params);
        s->modelParameter->isArray = false;
        s->modelParameter->arraySize = 1;
        stochast.push_back(s);
        stochast.push_back(s);
        std::shared_ptr<Statistics::CorrelationMatrix> corr = std::make_shared<Statistics::CorrelationMatrix>(true);
        std::shared_ptr<Models::UConverter> uConverter = std::make_shared<Models::UConverter>(stochast, corr);
        uConverter->initializeForRun();
        std::shared_ptr<Models::ModelRunner> m = std::make_shared<Models::ModelRunner>(z, uConverter);
        return m;
    }

    std::shared_ptr<Models::ModelRunner> ProjectBuilder::getQualitativeProject()
    {
        auto z = std::make_shared<Models::ZModel>([](Models::ModelSample& v) { return zfuncDiscrete(v); });
        std::shared_ptr<Reliability::ReliabilityProject> project = std::make_shared<Reliability::ReliabilityProject>();

        project->stochasts.push_back(getUniformStochast());
        project->stochasts.push_back(getUniformStochast());

        std::vector<double> values = { };
        auto qualitativeStochast = std::make_shared<Statistics::Stochast>(Statistics::DistributionType::Qualitative, values);
        auto props = qualitativeStochast->getProperties();
        props->DiscreteValues.push_back(std::make_shared<Statistics::DiscreteValue>(5, 0.35));
        props->DiscreteValues.push_back(std::make_shared<Statistics::DiscreteValue>(6, 0.2));
        props->DiscreteValues.push_back(std::make_shared<Statistics::DiscreteValue>(7, 0.45));
        project->stochasts.push_back(qualitativeStochast);

        std::shared_ptr<Statistics::CorrelationMatrix> corr = std::make_shared<Statistics::CorrelationMatrix>(true);
        std::shared_ptr<Models::UConverter> uConverter = std::make_shared<Models::UConverter>(project->stochasts, corr);
        uConverter->initializeForRun();
        std::shared_ptr<Models::ModelRunner> m = std::make_shared<Models::ModelRunner>(z, uConverter);
        return m;
    }

    std::shared_ptr<Models::ModelRunner> ProjectBuilder::BuildProjectWithDeterminist(double valueDeterminist) const
    {
        auto z = std::make_shared<Models::ZModel>([this](Models::ModelSample& v)
        { return zfuncWithDeterminist(v); });
        auto stochast = std::vector<std::shared_ptr<Statistics::Stochast>>();
        stochast.push_back(getNormalStochast(0.0, 1.0));
        stochast.push_back(getDeterministicStochast(valueDeterminist));
        stochast.push_back(getNormalStochast(0.0, 1.0));
        auto corr = std::make_shared<Statistics::CorrelationMatrix>(true);
        auto uConverter = std::make_shared<Models::UConverter>(stochast, corr);
        uConverter->initializeForRun();
        auto m = std::make_shared<Models::ModelRunner>(z, uConverter);
        return m;
    }

    std::shared_ptr<Models::ModelRunner> ProjectBuilder::BuildProjectWithDeterministAndProgress(
        double valueDeterminist, DefaultProgressIndicator *progress) const
    {
        auto z = std::make_shared<Models::ZModel>([this](Models::ModelSample& v)
        { return zfuncWithDeterminist(v); });
        auto stochast = std::vector<std::shared_ptr<Statistics::Stochast>>();
        stochast.push_back(getNormalStochast(0.0, 1.0));
        stochast.push_back(getDeterministicStochast(valueDeterminist));
        stochast.push_back(getNormalStochast(0.0, 1.0));
        auto corr = std::make_shared<Statistics::CorrelationMatrix>(true);
        auto uConverter = std::make_shared<Models::UConverter>(stochast, corr);
        uConverter->initializeForRun();

        auto progress_indicator = getProgressIndicator(progress);

        auto m = std::make_shared<Models::ModelRunner>(z, uConverter, progress_indicator);
        return m;
    }

    std::shared_ptr<Models::ModelRunner> ProjectBuilder::BuildProjectWithDeterministAndCopula(double valueDeterminist) const
    {
        auto z = std::make_shared<Models::ZModel>([this](Models::ModelSample& v)
        { return zfuncWithDeterminist(v); });
        auto stochast = std::vector<std::shared_ptr<Statistics::Stochast>>();
        stochast.push_back(getNormalStochast(0.0, 1.0));
        stochast.push_back(getDeterministicStochast(valueDeterminist));
        stochast.push_back(getNormalStochast(0.0, 1.0));
        auto corr = std::make_shared<Statistics::CopulaCorrelation>();
        corr->Init(3);
        corr->SetCorrelation(0, 2, 0.5, CorrelationType::Frank);
        auto uConverter = std::make_shared<Models::UConverter>(stochast, corr);
        uConverter->initializeForRun();
        auto m = std::make_shared<Models::ModelRunner>(z, uConverter);
        return m;
    }

    std::shared_ptr<Models::ModelRunner> ProjectBuilder::BuildProjectWithPolynome() const
    {
        auto z = std::make_shared<Models::ZModel>([this](Models::ModelSample& v)
        { return zfuncPolynome(v); });
        auto stochast = std::vector<std::shared_ptr<Statistics::Stochast>>();
        stochast.push_back(getDeterministicStochast(1.0));
        stochast.push_back(getDeterministicStochast(1.0));
        stochast.push_back(getLogNormalStochast(1.0, 0.5));
        stochast.push_back(getLogNormalStochast(1.0, 0.5));
        auto corr = std::make_shared<Statistics::CorrelationMatrix>(true);
        auto uConverter = std::make_shared<Models::UConverter>(stochast, corr);
        uConverter->initializeForRun();
        auto m = std::make_shared<Models::ModelRunner>(z, uConverter);
        return m;
    }

    std::shared_ptr<Models::ModelRunner> ProjectBuilder::BuildProjectWithPolynome2() const
    {
        auto z = std::make_shared<Models::ZModel>([this](Models::ModelSample& v)
        { return zfuncPolynome(v); });
        auto stochast = std::vector<std::shared_ptr<Statistics::Stochast>>();
        stochast.push_back(getLogNormalStochast(1.0, 0.5));
        stochast.push_back(getLogNormalStochast(1.0, 0.5));
        stochast.push_back(getLogNormalStochast(1.0, 0.5));
        stochast.push_back(getLogNormalStochast(1.0, 0.5));
        auto corr = std::make_shared<Statistics::CorrelationMatrix>(true);
        auto uConverter = std::make_shared<Models::UConverter>(stochast, corr);
        uConverter->initializeForRun();
        auto m = std::make_shared<Models::ModelRunner>(z, uConverter);
        return m;
    }

    std::shared_ptr<Models::ModelRunner> ProjectBuilder::BuildProjectTwoBranches(bool useProxy) const
    {
        std::shared_ptr<Models::ZModel> z;
        if (useProxy)
        {
            z = std::make_shared<Models::ZModel>([this](Models::ModelSample& v)
            { return zfuncTwoBranchesProxy(v); });
        }
        else
        {
            z = std::make_shared<Models::ZModel>([this](Models::ModelSample& v)
            { return zfuncTwoBranches(v); });
        }

        auto stochast = std::vector<std::shared_ptr<Statistics::Stochast>>();
        stochast.push_back(getNormalStochast(10.0, 0.5));
        stochast.push_back(getNormalStochast(0.0, 1.0));
        stochast.push_back(getNormalStochast(4.0, 1.0));
        auto corr = std::make_shared<Statistics::CorrelationMatrix>(true);
        auto uConverter = std::make_shared<Models::UConverter>(stochast, corr);
        uConverter->initializeForRun();
        const auto m = std::make_shared<Models::ModelRunner>(z, uConverter);
        return m;
    }

    std::shared_ptr<Reliability::FragilityCurve> ProjectBuilder::BuildFragilityCurve()
    {
        std::shared_ptr<Reliability::FragilityCurve> fragilityCurve = std::make_shared<Reliability::FragilityCurve>();

        std::shared_ptr<Statistics::FragilityValue> value1 = std::make_shared<Statistics::FragilityValue>();
        value1->X = 0;
        value1->Reliability = 4.2;

        fragilityCurve->getProperties()->FragilityValues.push_back(value1);

        std::shared_ptr<Statistics::FragilityValue> value2 = std::make_shared<Statistics::FragilityValue>();
        value2->X = 10;
        value2->Reliability = 2.6;

        fragilityCurve->getProperties()->FragilityValues.push_back(value2);

        return fragilityCurve;
    }

    void ProjectBuilder::sum(Models::ModelSample& sample)
    {
        sample.Z = 0.0;
        for (double value : sample.Values)
        {
            sample.Z += value;
        }
    }

    void ProjectBuilder::linear(Models::ModelSample& sample)
    {
        sample.Z = 1.8;
        for (double value : sample.Values)
        {
            sample.Z -= value;
        }
    }

    void ProjectBuilder::linearAutoStart(Models::ModelSample& sample)
    {
        sample.Z = sample.Values.size() * 0.9;
        for (double value : sample.Values)
        {
            sample.Z -= value;
        }
    }

    void ProjectBuilder::linearProbability(Models::ModelSample& sample)
    {
        double val = 2.7;
        for (double value : sample.Values)
        {
            val -= value;
        }

        sample.Z = (1.0 - val) / 2.0;

        if (sample.Z < 0)
        {
            sample.Z = 0.0;
        }
        else if (sample.Z > 1.0)
        {
            sample.Z = 1.0;
        }
    }

    void ProjectBuilder::linearReliability(Models::ModelSample& sample)
    {
        linearProbability(sample);
        sample.Z = Statistics::StandardNormal::getUFromQ(sample.Z);
    }

    void ProjectBuilder::linearOutputOnly(Models::ModelSample& sample)
    {
        double z = 1.8;
        for (double value : sample.Values)
        {
            z -= value;
        }

        sample.OutputValues.resize(1);
        sample.OutputValues[0] = z;
    }

    void ProjectBuilder::linearMultiple(Models::ModelSample& sample)
    {
        sample.Z = 1.8;
        for (double value : sample.Values)
        {
            sample.Z -= value;
        }

        // register twice in output values
        sample.OutputValues.resize(2);
        sample.OutputValues[0] = sample.Z;
        sample.OutputValues[1] = sample.Z;
    }

    void ProjectBuilder::quadratic(Models::ModelSample& sample)
    {
        sample.Z = 1.0;
        for (double value : sample.Values)
        {
            sample.Z -= value * value;
        }
    }

    void ProjectBuilder::zfunc(Models::ModelSample& sample) const
    {
        sample.Z = 3.0 + sample.Values[1] - 1.25 * sample.Values[0];
        if (logZtoScreen)
        {
            std::cout << "u, z = " << sample.Values[0] << " , " << sample.Values[1] << " , " << sample.Z << std::endl;
        }
    }

    void ProjectBuilder::zfuncWithDeterminist(Models::ModelSample& sample) const
    {
        sample.Z = sample.Values[1] + sample.Values[0] - 1.25 * sample.Values[2];
        if (logZtoScreen)
        {
            std::cout << "u, z = " << sample.Values[0] << " , " << sample.Values[1] << " , " << sample.Z << std::endl;
        }
    }

    void ProjectBuilder::zfuncPolynome(Models::ModelSample& sample) const
    {
        double x = sample.Values[0];
        double y = sample.Values[1];
        double z = sample.Values[2];
        double u = sample.Values[3];

        double p = x + 0.3 * y * y + 0.2 * z * z * z + 0.125 * u * u * u * u;

        sample.Z = 24 - p;
    }

    void ProjectBuilder::zfuncTwoBranches(Models::ModelSample& sample) const
    {
        double a = sample.Values[0];
        double b = sample.Values[1];
        double c = sample.Values[2];
        sample.Z = c <= 5.0 ? a - b - c : c - b;
    }

    void ProjectBuilder::zfuncTwoBranchesProxy(Models::ModelSample& sample) const
    {
        const std::vector coeff = { 215.49, -41.012, -1.1379, -2.652, 2.0742, -0.53193, 0.23794 };
        double z = coeff[0];
        for (size_t i = 0; i < sample.Values.size(); i++)
        {
            auto x = sample.Values[i];
            z += coeff[i + 1] * x + coeff[i + 4] * pow(x, 2);
        }
        sample.Z = z;
    }

    void ProjectBuilder::zfuncDiscrete(Models::ModelSample& sample)
    {
        double a = sample.Values[0];
        double b = sample.Values[1];
        double scen = sample.Values[2];
        double z;
        if (scen == 1.0)
        {
            z = a + b;
        }
        else if (scen == 2.0)
        {
            z = 2.5 * a - 0.5 * b;
        }
        else
        {
            z = 2.2 - (a + b);
        }
        sample.Z = 1.8 - z;
    }

    std::shared_ptr<Uncertainty::UncertaintyProject> ProjectBuilder::getUncertaintyProject(std::shared_ptr<Reliability::ReliabilityProject> project)
    {
        std::shared_ptr<Uncertainty::UncertaintyProject> uncertaintyProject = std::make_shared<Uncertainty::UncertaintyProject>();

        for (std::shared_ptr<Statistics::Stochast> stochast : project->stochasts)
        {
            uncertaintyProject->stochasts.push_back(stochast);
        }

        uncertaintyProject->correlation = project->correlation;
        uncertaintyProject->model = project->model;

        return uncertaintyProject;
    }

    std::shared_ptr<Sensitivity::SensitivityProject> ProjectBuilder::getSensitivityProject(std::shared_ptr<Reliability::ReliabilityProject> project)
    {
        std::shared_ptr<Sensitivity::SensitivityProject> sensitivityProject = std::make_shared<Sensitivity::SensitivityProject>();

        for (std::shared_ptr<Statistics::Stochast> stochast : project->stochasts)
        {
            sensitivityProject->stochasts.push_back(stochast);
        }

        sensitivityProject->correlation = project->correlation;
        sensitivityProject->model = project->model;

        return sensitivityProject;
    }

    std::shared_ptr<Models::RunProject> ProjectBuilder::getRunProject(std::shared_ptr<Reliability::ReliabilityProject> project)
    {
        std::shared_ptr<Models::RunProject> runProject = std::make_shared<Models::RunProject>();

        for (std::shared_ptr<Statistics::Stochast> stochast : project->stochasts)
        {
            runProject->stochasts.push_back(stochast);
        }

        runProject->correlation = project->correlation;
        runProject->model = project->model;

        return runProject;
    }

    std::shared_ptr<Reliability::ReliabilityProject> ProjectBuilder::getAddOneProject()
    {
        std::shared_ptr<Reliability::ReliabilityProject> project = std::make_shared<Reliability::ReliabilityProject>();

        project->stochasts.push_back(getDeterministicStochast(1));
        project->stochasts.push_back(getUniformStochast(-1));

        project->correlation = std::make_shared<Statistics::CorrelationMatrix>(true);
        project->correlation->Init(project->stochasts);

        project->model = std::make_shared<Models::ZModel>(ProjectBuilder::sum);

        return project;
    }

    std::shared_ptr<Reliability::ReliabilityProject> ProjectBuilder::getLinearProject()
    {
        std::shared_ptr<Reliability::ReliabilityProject> project = std::make_shared<Reliability::ReliabilityProject>();

        project->stochasts.push_back(getUniformStochast(-1));
        project->stochasts.push_back(getUniformStochast(-1));

        project->correlation = std::make_shared<Statistics::CorrelationMatrix>(true);
        project->correlation->Init(project->stochasts);

        project->model = std::make_shared<Models::ZModel>(linear);

        return project;
    }

    std::shared_ptr<Reliability::ReliabilityProject> ProjectBuilder::getLinearOutputProject()
    {
        std::shared_ptr<Reliability::ReliabilityProject> project = std::make_shared<Reliability::ReliabilityProject>();

        project->stochasts.push_back(getUniformStochast(-1));
        project->stochasts.push_back(getUniformStochast(-1));

        project->correlation = std::make_shared<Statistics::CorrelationMatrix>(true);
        project->correlation->Init(project->stochasts);

        project->model = std::make_shared<Models::ZModel>(ProjectBuilder::linearMultiple);
        project->model->outputParameters.push_back(std::make_shared<Models::ModelInputParameter>("Result1"));
        project->model->outputParameters.push_back(std::make_shared<Models::ModelInputParameter>("Result2"));

        return project;
    }

    std::shared_ptr<Reliability::ReliabilityProject> ProjectBuilder::getTriangularLinearProject()
    {
        std::shared_ptr<Reliability::ReliabilityProject> project = std::make_shared<Reliability::ReliabilityProject>();

        project->stochasts.push_back(getTriangularStochast(0, 0, 1));
        project->stochasts.push_back(getTriangularStochast(0, 0, 1));

        project->correlation = std::make_shared<Statistics::CorrelationMatrix>(true);
        project->correlation->Init(project->stochasts);

        project->model = std::make_shared<Models::ZModel>(ProjectBuilder::linear);

        return project;
    }

    std::shared_ptr<Reliability::ReliabilityProject> ProjectBuilder::getArrayVariableProject()
    {
        std::shared_ptr<Reliability::ReliabilityProject> project = std::make_shared<Reliability::ReliabilityProject>();

        std::shared_ptr<Statistics::Stochast> a = getUniformStochast(0, 1);
        std::shared_ptr<Statistics::Stochast> b = getUniformVariableStochast(a, 0, 1);

        a->modelParameter->isArray = true;
        a->modelParameter->arraySize = 5;

        b->modelParameter->isArray = true;
        b->modelParameter->arraySize = 5;

        project->stochasts.push_back(a);
        project->stochasts.push_back(b);

        project->correlation = std::make_shared<Statistics::CorrelationMatrix>(true);
        project->correlation->Init(project->stochasts);

        project->model = std::make_shared<Models::ZModel>(ProjectBuilder::sum);

        return project;
    }

    std::shared_ptr<Statistics::Stochast> ProjectBuilder::getDeterministicStochast(double mean)
    {
        std::vector<double> values = { mean };
        return std::make_shared<Statistics::Stochast>(Statistics::DistributionType::Deterministic, values);
    }

    std::shared_ptr<Statistics::Stochast>  ProjectBuilder::getNormalStochast(double mean, double stddev)
    {
        std::vector<double> values = { mean, stddev };
        return std::make_shared<Statistics::Stochast>(Statistics::DistributionType::Normal, values);
    }

    std::shared_ptr<Statistics::Stochast>  ProjectBuilder::getUniformStochast(double min, double max)
    {
        std::vector<double> values = { min, max };
        return std::make_shared<Statistics::Stochast>(Statistics::DistributionType::Uniform, values);
    }

    std::shared_ptr<Statistics::Stochast>  ProjectBuilder::getUniformVariableStochast(const std::shared_ptr<Statistics::Stochast>& source, double min, double max)
    {
        std::vector<double> values = { min, max };
        double diff = max - min;

        auto stochast =  std::make_shared<Statistics::Stochast>(Statistics::DistributionType::Uniform, values);

        stochast->IsVariableStochast = true;
        stochast->VariableSource = source;

        auto value1 = std::make_shared<Statistics::VariableStochastValue>();
        value1->X = 0.2;
        value1->Stochast->Minimum = min + 0.1 * diff;
        value1->Stochast->Maximum = min + 0.3 * diff;
        stochast->ValueSet->StochastValues.push_back(value1);

        auto value2 = std::make_shared<Statistics::VariableStochastValue>();
        value2->X = 0.8;
        value2->Stochast->Minimum = max - 0.3 * diff;
        value2->Stochast->Maximum = max - 0.1 * diff;
        stochast->ValueSet->StochastValues.push_back(value2);

        return stochast;
    }

    std::shared_ptr<Statistics::Stochast>  ProjectBuilder::getTriangularStochast(double min, double top, double max)
    {
        std::vector<double> values = { min, top, max };
        return std::make_shared<Statistics::Stochast>(Statistics::DistributionType::Triangular, values);
    }

    std::shared_ptr<Statistics::Stochast> ProjectBuilder::getLogNormalStochast(double mean, double stddev, double shift)
    {
        std::vector<double> values = { mean, stddev, shift };
        return std::make_shared<Statistics::Stochast>(Statistics::DistributionType::LogNormal, values);
    }

    std::shared_ptr<Statistics::Stochast> ProjectBuilder::getGumbelStochast(double mean, double stddev)
    {
        std::vector<double> values = { mean, stddev };
        return std::make_shared<Statistics::Stochast>(Statistics::DistributionType::Gumbel, values);
    }

    std::shared_ptr<Models::ProgressIndicator> ProjectBuilder::getProgressIndicator(DefaultProgressIndicator* progress)
    {
        if (progress == nullptr)
        {
            return nullptr;
        }
        else
        {
            Models::ProgressCallback progress_lambda = [progress](double value) {progress->doProgress(value); };
            Models::DetailedProgressCallback detailed_lambda = [progress](int step, int max_steps, double reliability, double convergence) {progress->doDetailedProgress(step, max_steps, reliability, convergence); };
            Models::TextualProgressCallback textual_lambda = [progress](int type, const char* text) {progress->doTextualProgress(static_cast<Models::ProgressType>(type), text); };

            auto progress_indicator = std::make_shared<Models::ProgressIndicator>(progress_lambda, detailed_lambda, textual_lambda);

            return progress_indicator;
        }
    }
}
