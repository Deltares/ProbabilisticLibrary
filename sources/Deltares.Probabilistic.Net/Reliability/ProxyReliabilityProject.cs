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
    private readonly ReliabilityProject reliabilityProject = null;
    private readonly ProxySettings proxySettings = null;
    private ProxyCoefficientSet proxyCoefficients = null;
    private DesignPoint designPoint = null;
    private DesignPoint lowDesignPoint = null;
    private DesignPoint highDesignPoint = null;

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
            if (proxyCoefficients == null)
            {
                int coefficientSetId = Interface.GetIdValue(id, "proxy_coefficients");
                proxyCoefficients = ObjectFactory.GetObject<ProxyCoefficientSet>(coefficientSetId);
            }

            return proxyCoefficients;
        }
        set
        {
            Interface.SetIntValue(id, "proxy_coefficients", value?.GetId() ?? 0);
            proxyCoefficients = value;
        }
    }

    public DesignPoint DesignPoint
    {
        get
        {
            if (designPoint == null)
            {
                int designPointId = Interface.GetIdValue(id, "design_point");
                designPoint = ObjectFactory.GetObject<DesignPoint>(designPointId);
                designPoint.SetTagRepository(reliabilityProject.ResultTags);
            }

            return designPoint;
        }
    }

    public DesignPoint LowDesignPoint
    {
        get
        {
            if (lowDesignPoint == null)
            {
                int designPointId = Interface.GetIdValue(id, "low_design_point");
                lowDesignPoint = ObjectFactory.GetObject<DesignPoint>(designPointId);
                lowDesignPoint.SetTagRepository(reliabilityProject.ResultTags);
            }

            return lowDesignPoint;
        }
    }

    public DesignPoint HighDesignPoint
    {
        get
        {
            if (highDesignPoint == null)
            {
                int designPointId = Interface.GetIdValue(id, "high_design_point");
                highDesignPoint = ObjectFactory.GetObject<DesignPoint>(designPointId);
                highDesignPoint.SetTagRepository(reliabilityProject.ResultTags);
            }

            return highDesignPoint;
        }
    }

    public bool Converged => Interface.GetBoolValue(id, "converged");

    public int TotalModelRuns => Interface.GetIntValue(id, "total_model_runs");

    public void Run()
    {
        designPoint = null;
        lowDesignPoint = null;
        highDesignPoint = null;
        proxyCoefficients = null;
        Interface.Execute(id, "run");
        GC.KeepAlive(reliabilityProject);
        GC.KeepAlive(proxySettings);
    }

    public void Stop()
    {
        Interface.Execute(id, "stop");
    }
}
