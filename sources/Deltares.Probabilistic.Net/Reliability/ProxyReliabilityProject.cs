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
using System.Collections.Generic;
using System.Runtime.ExceptionServices;
using Deltares.Probabilistic.Proxies;
using Deltares.Probabilistic.Utils;

namespace Deltares.Probabilistic.Reliability;

/// <summary>
/// Runs proxy reliability iterations on the native server. External proxy callbacks retain
/// application-specific training and presentation while C++ owns iteration and uncertainty runs.
/// </summary>
public sealed class ProxyReliabilityProject : IDisposable
{
    private int id;
    private readonly ReliabilityProject reliabilityProject;
    private readonly ProxySettings proxySettings;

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

    public double ZTolerance
    {
        get => Interface.GetValue(id, "z_tolerance");
        set => Interface.SetValue(id, "z_tolerance", value);
    }

    public int Iteration
    {
        get => Interface.GetIntValue(id, "iteration");
        set => Interface.SetIntValue(id, "iteration", value);
    }

    public DesignPoint InitialDesignPoint
    {
        set => Interface.SetIntValue(id, "initial_design_point", value?.GetId() ?? 0);
    }

    public DesignPoint DesignPoint => GetDesignPoint("design_point");
    public DesignPoint LowDesignPoint => GetDesignPoint("low_design_point");
    public DesignPoint HighDesignPoint => GetDesignPoint("high_design_point");

    /// <summary>Whether Run reached the native true-model z tolerance.</summary>
    public bool Converged => Interface.GetBoolValue(id, "converged");
    public int TotalModelRuns => Interface.GetIntValue(id, "total_model_runs");

    public Action BuildProxy { get; set; }
    public Action CheckDesignPoint { get; set; }
    public Action ProcessDesignPoint { get; set; }
    public Func<bool> CanUpdateProxy { get; set; }
    public Action UpdateProxy { get; set; }
    public Action<double> SetUncertaintyOffset { get; set; }

    /// <summary>Trains and iterates a native proxy without an external proxy adapter.</summary>
    public void Run()
    {
        reliabilityProject.InvalidateDesignPoint();
        try
        {
            Interface.Execute(id, "run");
        }
        finally
        {
            GC.KeepAlive(reliabilityProject);
            GC.KeepAlive(proxySettings);
        }
    }

    /// <summary>
    /// Runs an initial calculation followed by at most NumberOfRuns external proxy updates.
    /// Set InitialDesignPoint and Iteration to resume; CanUpdateProxy includes the caller's convergence check.
    /// </summary>
    public void RunWithExternalProxy()
    {
        if (BuildProxy == null || CheckDesignPoint == null || ProcessDesignPoint == null ||
            CanUpdateProxy == null || UpdateProxy == null || SetUncertaintyOffset == null)
        {
            throw new InvalidOperationException("External proxy callbacks must be configured before running.");
        }

        var actions = new Dictionary<string, Action>
        {
            ["build_proxy"] = BuildProxy,
            ["check_design_point"] = CheckDesignPoint,
            ["process_design_point"] = ProcessDesignPoint,
            ["check_update"] = () => Interface.SetBoolValue(id, "update_required", CanUpdateProxy()),
            ["update_proxy"] = UpdateProxy,
            ["set_uncertainty_offset"] = () => SetUncertaintyOffset(Interface.GetValue(id, "uncertainty_offset"))
        };
        var callbacks = new List<NativeInterface.EmptyCallback>();
        ExceptionDispatchInfo callbackException = null;
        try
        {
            foreach (var action in actions)
            {
                NativeInterface.EmptyCallback callback = () =>
                {
                    try
                    {
                        action.Value();
                    }
                    catch (Exception exception)
                    {
                        // Never unwind a managed exception through the native server stack.
                        callbackException = ExceptionDispatchInfo.Capture(exception);
                        Interface.SetBoolValue(id, "callback_failed", true);
                    }
                    return IntPtr.Zero;
                };
                callbacks.Add(callback);
                Interface.SetEmptyCallback(id, action.Key, callback);
            }
            reliabilityProject.InvalidateDesignPoint();
            Interface.Execute(id, "run_with_external_proxy");
        }
        catch (Exception) when (callbackException != null)
        {
            callbackException.Throw();
            throw;
        }
        finally
        {
            foreach (string property in actions.Keys)
            {
                Interface.SetEmptyCallback(id, property, null);
            }
            reliabilityProject.InvalidateDesignPoint();
            SetUncertaintyOffset(0);
            GC.KeepAlive(callbacks);
            GC.KeepAlive(reliabilityProject);
            GC.KeepAlive(proxySettings);
        }
    }

    public void Stop() => Interface.Execute(id, "stop");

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
