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
using System;
using Deltares.Probabilistic.Proxies;
using Deltares.Probabilistic.Utils;

namespace Deltares.Probabilistic.Reliability;

public sealed class ProxyReliabilityProject : IDisposable
{
    private int id;
    private readonly ReliabilityProject reliabilityProject;
    private readonly ProxySettings proxySettings;
    private ProxyCoefficientSet proxyCoefficients;

    public ProxyReliabilityProject(ReliabilityProject reliabilityProject, ProxySettings proxySettings)
    {
        this.reliabilityProject = reliabilityProject ?? throw new ArgumentNullException(nameof(reliabilityProject));
        this.proxySettings = proxySettings ?? throw new ArgumentNullException(nameof(proxySettings));

        id = Interface.Create("proxy_reliability_project");
        Interface.SetIntValue(id, "reliability_project", reliabilityProject.ServerId);
        Interface.SetIntValue(id, "proxy_settings", proxySettings.GetId());
    }

    ~ProxyReliabilityProject()
    {
        Dispose();
    }

    public void Dispose()
    {
        if (id != 0)
        {
            Interface.Destroy(id);
            id = 0;
        }

        GC.SuppressFinalize(this);
    }

    public ReliabilityProject ReliabilityProject
    {
        get => reliabilityProject;
    }

    public ProxySettings ProxySettings
    {
        get => proxySettings;
    }

    public ProxyCoefficientSet ProxyCoefficients
    {
        get
        {
            int coefficientSetId = Interface.GetIdValue(id, "proxy_coefficients");
            proxyCoefficients = ObjectFactory.GetObject<ProxyCoefficientSet>(coefficientSetId);
            return proxyCoefficients;
        }
        set
        {
            Interface.SetIntValue(id, "proxy_coefficients", value?.GetId() ?? 0);
            proxyCoefficients = value;
        }
    }

    public DesignPoint DesignPoint => GetDesignPoint("design_point");

    public DesignPoint LowDesignPoint => GetDesignPoint("low_design_point");

    public DesignPoint HighDesignPoint => GetDesignPoint("high_design_point");

    public bool Converged => Interface.GetBoolValue(id, "converged");

    public int TotalModelRuns => Interface.GetIntValue(id, "total_model_runs");

    public void Run()
    {
        reliabilityProject.InvalidateDesignPoint();
        Interface.Execute(id, "run");
        GC.KeepAlive(reliabilityProject);
        GC.KeepAlive(proxySettings);
    }

    public void Stop()
    {
        Interface.Execute(id, "stop");
    }

    private DesignPoint GetDesignPoint(string property)
    {
        int pointId = Interface.GetIdValue(id, property);
        if (pointId == 0)
        {
            return null;
        }

        DesignPoint point = ObjectFactory.GetObject<DesignPoint>(pointId);
        point.SetTagRepository(reliabilityProject.ResultTags);
        return point;
    }
}
