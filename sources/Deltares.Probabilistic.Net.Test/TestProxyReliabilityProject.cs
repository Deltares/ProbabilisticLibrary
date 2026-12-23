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
using System.Linq;
using Deltares.Probabilistic.Model;
using Deltares.Probabilistic.Proxies;
using Deltares.Probabilistic.Reliability;
using Deltares.Probabilistic.Statistics;
using NUnit.Framework;

namespace Deltares.Probabilistic.Test;

[TestFixture]
public class TestProxyReliabilityProject
{
    private static ReliabilityProject CreateProject(Func<double> offset = null)
    {
        var project = new ReliabilityProject();
        project.Stochasts.Add(new Stochast
        {
            Name = "x",
            DistributionType = DistributionType.Normal,
            Mean = 0,
            Deviation = 1
        });
        project.CorrelationMatrix.Initialize(project.Stochasts);
        project.Settings.SaveConvergence = true;
        project.Settings.ModelReturnType = ModelReturnType.ZValue;
        project.Settings.UseZFromSample = true;
        project.ZFunction = sample => sample.Z = 2 + (offset?.Invoke() ?? 0) * 0.25 - sample.Values[0];
        return project;
    }

    [Test]
    public void LinearGridUsesPerStochastValuesThroughServer()
    {
        var project = CreateProject();
        var modelValues = new List<double>();
        project.ZFunction = sample =>
        {
            modelValues.Add(sample.Values[0]);
            sample.Z = 2 - sample.Values[0];
        };
        var settings = new ProxySettings { MethodType = ProxyMethodType.LinearGrid, NumberOfRuns = 1 };
        var stochastSettings = new StochastSettings { Stochast = project.Stochasts[0], ProxyGridValues = new[] { -3.0, 0.0, 4.0, 6.0 } };
        settings.StochastSettings.Add(stochastSettings);
        Assert.That(stochastSettings.ProxyGridValues, Is.EqualTo(new[] { -3.0, 0.0, 4.0, 6.0 }));
        using var proxy = new ProxyReliabilityProject(project, settings);

        proxy.Run();

        Assert.That(modelValues, Does.Contain(-3.0));
        Assert.That(modelValues, Does.Contain(0.0));
        Assert.That(modelValues, Does.Contain(4.0));
        Assert.That(modelValues, Does.Contain(6.0));
        Assert.That(proxy.DesignPoint.Beta, Is.EqualTo(2.0).Within(1e-4));
    }

    [Test]
    public void RunsNativeTrainingThroughServer()
    {
        var project = CreateProject();
        project.Settings.ReuseCalculations = false;
        project.Run();
        var cachedPoint = project.DesignPoint;
        var settings = new ProxySettings { NumberOfRuns = 2, Disturbed = false };
        using var proxy = new ProxyReliabilityProject(project, settings);

        proxy.Run();

        Assert.That(proxy.Converged, Is.True);
        Assert.That(proxy.DesignPoint.Beta, Is.EqualTo(2).Within(1e-4));
        Assert.That(proxy.TotalModelRuns, Is.EqualTo(3));
        Assert.That(project.DesignPoint.Beta, Is.EqualTo(proxy.DesignPoint.Beta));
        Assert.That(project.DesignPoint, Is.Not.SameAs(cachedPoint));
    }

    [Test]
    public void RunsSecondOrderTrainingThroughNativeProxyReliabilityProject()
    {
        var project = CreateProject();
        project.Run();
        var settings = new ProxySettings
        {
            NumberOfRuns = 1,
            MethodType = ProxyMethodType.SecondOrder,
            InitializationType = ProxyInitializationType.Single
        };
        using var proxy = new ProxyReliabilityProject(project, settings);

        proxy.Run();

        Assert.That(proxy.Converged, Is.True);
        Assert.That(proxy.DesignPoint.Beta, Is.EqualTo(2).Within(1e-4));
        Assert.That(proxy.TotalModelRuns, Is.GreaterThan(0));
    }

    [TestCase(0, 1)]
    [TestCase(2, 3)]
    public void RunsInitialCalculationAndBoundedUpdates(int updates, int calculations)
    {
        var project = CreateProject();
        using var proxy = new ProxyReliabilityProject(project, new ProxySettings { NumberOfRuns = updates });
        int builds = 0;
        int updateCalls = 0;
        var results = new List<double>();

        Assert.That(builds, Is.EqualTo(1));
        Assert.That(updateCalls, Is.EqualTo(updates));
        Assert.That(results, Has.Count.EqualTo(calculations));
        Assert.That(results, Is.EqualTo(Enumerable.Repeat(2.0, calculations)).Within(1e-4));
    }
}
