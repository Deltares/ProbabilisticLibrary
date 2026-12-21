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

    private static void ConfigureCallbacks(ProxyReliabilityProject proxy)
    {
        proxy.BuildProxy = () => { };
        proxy.CheckDesignPoint = () => { };
        proxy.ProcessDesignPoint = () => { };
        proxy.CanUpdateProxy = () => false;
        proxy.UpdateProxy = () => { };
        proxy.SetUncertaintyOffset = _ => { };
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
        ConfigureCallbacks(proxy);
        int builds = 0;
        int updateCalls = 0;
        var results = new List<double>();
        proxy.BuildProxy = () => ++builds;
        proxy.CanUpdateProxy = () => true;
        proxy.UpdateProxy = () =>
        {
            ++updateCalls;
            GC.Collect();
            GC.WaitForPendingFinalizers();
        };
        proxy.ProcessDesignPoint = () => results.Add(proxy.DesignPoint.Beta);

        proxy.RunWithExternalProxy();

        Assert.That(builds, Is.EqualTo(1));
        Assert.That(updateCalls, Is.EqualTo(updates));
        Assert.That(proxy.Iteration, Is.EqualTo(updates));
        Assert.That(results, Has.Count.EqualTo(calculations));
        Assert.That(results, Is.EqualTo(Enumerable.Repeat(2.0, calculations)).Within(1e-4));
    }

    [Test]
    public void StopsUpdatingWhenExternalProxyConverges()
    {
        using var proxy = new ProxyReliabilityProject(CreateProject(), new ProxySettings { NumberOfRuns = 10 });
        ConfigureCallbacks(proxy);
        int updates = 0;
        proxy.CanUpdateProxy = () => updates < 1;
        proxy.UpdateProxy = () => ++updates;

        proxy.RunWithExternalProxy();

        Assert.That(updates, Is.EqualTo(1));
        Assert.That(proxy.Iteration, Is.EqualTo(1));
        Assert.That(proxy.DesignPoint.Beta, Is.EqualTo(2).Within(1e-4));
    }

    [TestCase(1, 1)]
    [TestCase(2, 0)]
    public void ResumesWithoutBuildingOrRecalculatingTheInitialPoint(int initialIteration, int calculations)
    {
        var project = CreateProject();
        project.Run();
        var cachedPoint = project.DesignPoint;
        using var proxy = new ProxyReliabilityProject(project, new ProxySettings { NumberOfRuns = 2 });
        ConfigureCallbacks(proxy);
        int builds = 0;
        int processes = 0;
        proxy.BuildProxy = () => ++builds;
        proxy.ProcessDesignPoint = () => ++processes;
        proxy.CanUpdateProxy = () => true;
        proxy.Iteration = initialIteration;
        proxy.InitialDesignPoint = new DesignPoint { Beta = 1.5 };

        proxy.RunWithExternalProxy();

        Assert.That(builds, Is.Zero);
        Assert.That(processes, Is.EqualTo(calculations));
        Assert.That(proxy.Iteration, Is.EqualTo(2));
        Assert.That(proxy.DesignPoint.Beta, Is.EqualTo(calculations == 0 ? 1.5 : 2).Within(1e-4));
        Assert.That(project.DesignPoint.Beta, Is.EqualTo(proxy.DesignPoint.Beta));
        Assert.That(project.DesignPoint, Is.Not.SameAs(cachedPoint));
    }

    [Test]
    public void ComputesUncertaintyBandsAndResetsOffsetBetweenIterations()
    {
        double offset = 0;
        var project = CreateProject(() => offset);
        var settings = new ProxySettings { NumberOfRuns = 1, CalculateUncertainty = true, UncertaintyBand = 0.05 };
        using var proxy = new ProxyReliabilityProject(project, settings);
        ConfigureCallbacks(proxy);
        proxy.SetUncertaintyOffset = value => offset = value;
        proxy.CanUpdateProxy = () => true;
        var meanBetas = new List<double>();
        proxy.ProcessDesignPoint = () =>
        {
            var mean = proxy.DesignPoint;
            meanBetas.Add(mean.Beta);
            Assert.That(proxy.LowDesignPoint.Beta, Is.EqualTo(1.5887866).Within(1e-4));
            Assert.That(proxy.HighDesignPoint.Beta, Is.EqualTo(2.4112134).Within(1e-4));
            Assert.That(mean.ReliabilityResults.Last().LowReliability, Is.EqualTo(proxy.LowDesignPoint.Beta).Within(1e-4));
            Assert.That(mean.ReliabilityResults.Last().HighReliability, Is.EqualTo(proxy.HighDesignPoint.Beta).Within(1e-4));
        };

        proxy.RunWithExternalProxy();

        Assert.That(meanBetas, Is.EqualTo(new[] { 2.0, 2.0 }).Within(1e-4));
        Assert.That(offset, Is.Zero);
        Assert.That(project.DesignPoint.Beta, Is.EqualTo(2).Within(1e-4));
    }

    [Test]
    public void PropagatesCallbackExceptionsAndCanRunAgain()
    {
        using var proxy = new ProxyReliabilityProject(CreateProject(), new ProxySettings { NumberOfRuns = 0 });
        ConfigureCallbacks(proxy);
        var expected = new InvalidOperationException("Training failed");
        proxy.BuildProxy = () => throw expected;
        double offset = 1;
        proxy.SetUncertaintyOffset = value => offset = value;

        var actual = Assert.Throws<InvalidOperationException>(() => proxy.RunWithExternalProxy());

        Assert.That(actual, Is.SameAs(expected));
        Assert.That(offset, Is.Zero);
        proxy.BuildProxy = () => { };
        proxy.RunWithExternalProxy();
        Assert.That(proxy.DesignPoint.Beta, Is.EqualTo(2).Within(1e-4));
    }
}
