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
using Deltares.Probabilistic.Reliability;
using Deltares.Probabilistic.Utils;

namespace Deltares.Probabilistic.Proxies;

public enum ProxyInitializationType
{
    Single,
    SingleAndFullFactorial,
    Double,
    ExperimentalDesign,
    FullFactorial,
    Random
}

public enum ProxyMethodType
{
    FirstOrder,
    SecondOrder,
    LinearGrid,
    GPR
}

public enum ProxyQualitativeValue
{
    Low,
    Medium,
    High
}

public enum ProxyKernelType
{
    SquaredExponential,
    Matern12,
    Matern32,
    Matern52
}

public enum ProxyLearnFunctionType
{
    FailQualification,
    Variance,
    Weighted
}

public enum ProxyConvergenceFunctionType
{
    Stable,
    Qualification,
    Probability,
    Beta
}

public class ProxySettings
{
    private readonly int id;
    private CallBackList<StochastSettings> stochastSettings;

    public ProxySettings()
    {
        id = Interface.Create("proxy_settings");
    }

    internal ProxySettings(int id)
    {
        this.id = id;
    }

    ~ProxySettings()
    {
        Interface.Destroy(id);
    }

    internal int GetId() => id;

    /// <summary>Per-stochast X-space values for linear-grid training.</summary>
    /// <remarks>When specified, every varying stochast needs grid values. Conditional and fully correlated stochasts are not supported. An empty list uses the default grid.</remarks>
    public IList<StochastSettings> StochastSettings
    {
        get
        {
            if (stochastSettings == null)
            {
                stochastSettings = new CallBackList<StochastSettings>(StochastSettingsChanged);
                foreach (int settingsId in Interface.GetArrayIdValue(id, "stochast_settings"))
                {
                    stochastSettings.AddWithoutCallBack(new StochastSettings(settingsId));
                }
            }
            return stochastSettings;
        }
    }

    private void StochastSettingsChanged(ListOperationType operation, StochastSettings item)
    {
        Interface.SetArrayIntValue(id, "stochast_settings", stochastSettings.Select(p => p.GetId()).ToArray());
    }

    public bool IsProxyModel
    {
        get => Interface.GetBoolValue(id, "is_proxy_model");
        set => Interface.SetBoolValue(id, "is_proxy_model", value);
    }

    public bool IsUpdatableProxyModel
    {
        get => Interface.GetBoolValue(id, "is_updatable_proxy_model");
        set => Interface.SetBoolValue(id, "is_updatable_proxy_model", value);
    }

    public bool ShouldUpdateFinalSteps
    {
        get => Interface.GetBoolValue(id, "should_update_final_steps");
        set => Interface.SetBoolValue(id, "should_update_final_steps", value);
    }

    public double ThresholdOffset
    {
        get => Interface.GetValue(id, "threshold_offset");
        set => Interface.SetValue(id, "threshold_offset", value);
    }

    public double VarianceFactor
    {
        get => Interface.GetValue(id, "variance_factor");
        set => Interface.SetValue(id, "variance_factor", value);
    }

    public bool Disturbed
    {
        get => Interface.GetBoolValue(id, "disturbed");
        set => Interface.SetBoolValue(id, "disturbed", value);
    }

    public int NumberOfRuns
    {
        get => Interface.GetIntValue(id, "number_of_runs");
        set => Interface.SetIntValue(id, "number_of_runs", value);
    }

    public int Seed
    {
        get => Interface.GetIntValue(id, "seed");
        set => Interface.SetIntValue(id, "seed", value);
    }

    public bool AddFullFactorial
    {
        get => Interface.GetBoolValue(id, "add_full_factorial");
        set => Interface.SetBoolValue(id, "add_full_factorial", value);
    }

    public ProxyQualitativeValue Direction
    {
        get => ReadEnum<ProxyQualitativeValue>("direction");
        set => WriteEnum("direction", value);
    }

    public double LowDefinition
    {
        get => Interface.GetValue(id, "low_definition");
        set => Interface.SetValue(id, "low_definition", value);
    }

    public double HighDefinition
    {
        get => Interface.GetValue(id, "high_definition");
        set => Interface.SetValue(id, "high_definition", value);
    }

    public ProxyInitializationType InitializationType
    {
        get => ReadEnum<ProxyInitializationType>("initialization_type");
        set => WriteEnum("initialization_type", value);
    }

    public ProxyMethodType MethodType
    {
        get => ReadEnum<ProxyMethodType>("method_type");
        set => WriteEnum("method_type", value);
    }

    public ProxyKernelType KernelType
    {
        get => ReadEnum<ProxyKernelType>("kernel_type");
        set => WriteEnum("kernel_type", value);
    }

    public ProxyLearnFunctionType LearnFunctionType
    {
        get => ReadEnum<ProxyLearnFunctionType>("learn_function_type");
        set => WriteEnum("learn_function_type", value);
    }

    public ProxyConvergenceFunctionType ConvergenceFunctionType
    {
        get => ReadEnum<ProxyConvergenceFunctionType>("convergence_function_type");
        set => WriteEnum("convergence_function_type", value);
    }

    public bool UseNoise
    {
        get => Interface.GetBoolValue(id, "use_noise");
        set => Interface.SetBoolValue(id, "use_noise", value);
    }

    public bool CalculateUncertainty
    {
        get => Interface.GetBoolValue(id, "calculate_uncertainty");
        set => Interface.SetBoolValue(id, "calculate_uncertainty", value);
    }

    public bool SaveProxyEvaluations
    {
        get => Interface.GetBoolValue(id, "save_proxy_evaluations");
        set => Interface.SetBoolValue(id, "save_proxy_evaluations", value);
    }

    public double UncertaintyBand
    {
        get => Interface.GetValue(id, "uncertainty_band");
        set => Interface.SetValue(id, "uncertainty_band", value);
    }

    public int StableIterations
    {
        get => Interface.GetIntValue(id, "stable_iterations");
        set => Interface.SetIntValue(id, "stable_iterations", value);
    }

    private T ReadEnum<T>(string property) where T : struct, Enum
    {
        string name = Interface.GetStringValue(id, property);
        string enumName = string.Concat(name.Split('_').Select(part => char.ToUpperInvariant(part[0]) + part.Substring(1)));
        if (Enum.TryParse(enumName, true, out T value) && Enum.IsDefined(value))
        {
            return value;
        }

        throw new ArgumentException($"Unknown {typeof(T).Name} value: '{name}'", nameof(property));
    }

    private void WriteEnum<T>(string property, T value) where T : struct, Enum
    {
        if (!Enum.IsDefined(value))
        {
            throw new ArgumentOutOfRangeException(nameof(value), value, null);
        }

        string name = value.ToString();
        string wireValue = name == "GPR"
            ? "gpr"
            : string.Concat(name.Select((character, index) => index > 0 && char.IsUpper(character)
                ? "_" + char.ToLowerInvariant(character)
                : char.ToLowerInvariant(character).ToString()));
        Interface.SetStringValue(id, property, wireValue);
    }
}
