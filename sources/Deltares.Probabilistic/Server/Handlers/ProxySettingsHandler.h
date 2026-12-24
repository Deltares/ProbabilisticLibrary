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

#include <initializer_list>
#include <string>
#include <utility>

#include "StoredObjectHandler.h"
#include "StochastSettingsHandler.h"
#include "ProbabilityObjectType.h"
#include "../../Proxies/ProxySettings.h"

namespace Deltares::Server
{
	class ProxySettingsHandler : public StoredObjectHandler<Proxies::ProxySettings>
	{
	private:
		template<typename T>
		static std::string ToString(const T value, const std::initializer_list<std::pair<T, const char*>>& values)
		{
			for (const auto& entry : values)
			{
				if (entry.first == value)
				{
					return entry.second;
				}
			}
			throw Reliability::ProbabilisticLibraryException("Unknown proxy setting enum value");
		}

		template<typename T>
		static T FromString(const std::string& value, const std::initializer_list<std::pair<T, const char*>>& values)
		{
			for (const auto& entry : values)
			{
				if (value == entry.second)
				{
					return entry.first;
				}
			}
			throw Reliability::ProbabilisticLibraryException("Unknown proxy setting value: " + value);
		}

	public:
		std::string GetIdentifier() override
		{
			return ProbabilityObjectTypeConverter::ConvertToString(ProbabilityObjectType::ProxySettings);
		}

		double GetValue(const std::shared_ptr<Proxies::ProxySettings>& settings, const std::string& property_) override
		{
			if (property_ == "threshold_offset") return settings->ThresholdOffset;
			else if (property_ == "variance_factor") return settings->VarianceFactor;
			else if (property_ == "low_definition") return settings->LowDefinition;
			else if (property_ == "high_definition") return settings->HighDefinition;
			else if (property_ == "uncertainty_band") return settings->UncertaintyBand;
			else return StoredObjectHandler::GetValue(settings, property_);
		}

		void SetValue(const std::shared_ptr<Proxies::ProxySettings>& settings, const std::string& property_, double value) override
		{
			if (property_ == "threshold_offset") settings->ThresholdOffset = value;
			else if (property_ == "variance_factor") settings->VarianceFactor = value;
			else if (property_ == "low_definition") settings->LowDefinition = value;
			else if (property_ == "high_definition") settings->HighDefinition = value;
			else if (property_ == "uncertainty_band") settings->UncertaintyBand = value;
			else StoredObjectHandler::SetValue(settings, property_, value);
		}

		int GetIntValue(const std::shared_ptr<Proxies::ProxySettings>& settings, const std::string& property_) override
		{
			if (property_ == "number_of_runs") return settings->NumberOfRuns;
			else if (property_ == "seed") return settings->Seed;
			else if (property_ == "stable_iterations") return settings->StableIterations;
			else if (property_ == "stochast_settings_count") return static_cast<int>(settings->StochastSettings.size());
			else return StoredObjectHandler::GetIntValue(settings, property_);
		}

		StochastSettingsHandler* stochastSettingsHandler = nullptr;

		int GetIndexedIdValue(const std::shared_ptr<Proxies::ProxySettings>& settings, const std::string& property_, int index) override
		{
			if (property_ == "stochast_settings") return stochastSettingsHandler->GetObjectId(settings->StochastSettings.at(index));
			else return StoredObjectHandler::GetIndexedIdValue(settings, property_, index);
		}

		void SetArrayIntValue(const std::shared_ptr<Proxies::ProxySettings>& settings, const std::string& property_, int* values, int size) override
		{
			if (property_ == "stochast_settings") stochastSettingsHandler->SetIdValues(settings->StochastSettings, values, size);
			else StoredObjectHandler::SetArrayIntValue(settings, property_, values, size);
		}

		void SetIntValue(const std::shared_ptr<Proxies::ProxySettings>& settings, const std::string& property_, int value) override
		{
			if (property_ == "number_of_runs") settings->NumberOfRuns = value;
			else if (property_ == "seed") settings->Seed = value;
			else if (property_ == "stable_iterations") settings->StableIterations = value;
			else StoredObjectHandler::SetIntValue(settings, property_, value);
		}

		bool GetBoolValue(const std::shared_ptr<Proxies::ProxySettings>& settings, const std::string& property_) override
		{
			if (property_ == "is_proxy_model") return settings->IsProxyModel;
			else if (property_ == "is_updatable_proxy_model") return settings->IsUpdatableProxyModel;
			else if (property_ == "should_update_final_steps") return settings->ShouldUpdateFinalSteps;
			else if (property_ == "disturbed") return settings->Disturbed;
			else if (property_ == "add_full_factorial") return settings->AddFullFactorial;
			else if (property_ == "use_noise") return settings->UseNoise;
			else if (property_ == "calculate_uncertainty") return settings->CalculateUncertainty;
			else if (property_ == "save_proxy_evaluations") return settings->SaveProxyEvaluations;
			else return StoredObjectHandler::GetBoolValue(settings, property_);
		}

		void SetBoolValue(const std::shared_ptr<Proxies::ProxySettings>& settings, const std::string& property_, bool value) override
		{
			if (property_ == "is_proxy_model") settings->IsProxyModel = value;
			else if (property_ == "is_updatable_proxy_model") settings->IsUpdatableProxyModel = value;
			else if (property_ == "should_update_final_steps") settings->ShouldUpdateFinalSteps = value;
			else if (property_ == "disturbed") settings->Disturbed = value;
			else if (property_ == "add_full_factorial") settings->AddFullFactorial = value;
			else if (property_ == "use_noise") settings->UseNoise = value;
			else if (property_ == "calculate_uncertainty") settings->CalculateUncertainty = value;
			else if (property_ == "save_proxy_evaluations") settings->SaveProxyEvaluations = value;
			else StoredObjectHandler::SetBoolValue(settings, property_, value);
		}

		std::string GetStringValue(const std::shared_ptr<Proxies::ProxySettings>& settings, const std::string& property_) override
		{
			if (property_ == "direction") return ToString(settings->Direction, {
				{ Proxies::QualitativeValue::Low, "low" },
				{ Proxies::QualitativeValue::Medium, "medium" },
				{ Proxies::QualitativeValue::High, "high" }
			});
			else if (property_ == "initialization_type") return ToString(settings->InitializationType, {
				{ Proxies::ProxyInitializationType::Single, "single" },
				{ Proxies::ProxyInitializationType::SingleAndFullFactorial, "single_and_full_factorial" },
				{ Proxies::ProxyInitializationType::Double, "double" },
				{ Proxies::ProxyInitializationType::ExperimentalDesign, "experimental_design" },
				{ Proxies::ProxyInitializationType::FullFactorial, "full_factorial" },
				{ Proxies::ProxyInitializationType::Random, "random" }
			});
			else if (property_ == "method_type") return ToString(settings->MethodType, {
				{ Proxies::ProxyMethodType::FirstOrder, "first_order" },
				{ Proxies::ProxyMethodType::SecondOrder, "second_order" },
				{ Proxies::ProxyMethodType::LinearGrid, "linear_grid" },
				{ Proxies::ProxyMethodType::GPR, "gpr" }
			});
			else if (property_ == "kernel_type") return ToString(settings->KernelType, {
				{ Proxies::KernelType::SquaredExponential, "squared_exponential" },
				{ Proxies::KernelType::Matern12, "matern12" },
				{ Proxies::KernelType::Matern32, "matern32" },
				{ Proxies::KernelType::Matern52, "matern52" }
			});
			else if (property_ == "learn_function_type") return ToString(settings->LearnFunctionType, {
				{ Proxies::LearnFunctionType::FailQualification, "fail_qualification" },
				{ Proxies::LearnFunctionType::Variance, "variance" },
				{ Proxies::LearnFunctionType::Weighted, "weighted" }
			});
			else if (property_ == "convergence_function_type") return ToString(settings->ConvergenceFunctionType, {
				{ Proxies::ConvergenceFunctionType::Stable, "stable" },
				{ Proxies::ConvergenceFunctionType::Qualification, "qualification" },
				{ Proxies::ConvergenceFunctionType::Probability, "probability" },
				{ Proxies::ConvergenceFunctionType::Beta, "beta" }
			});
			else return StoredObjectHandler::GetStringValue(settings, property_);
		}

		void SetStringValue(const std::shared_ptr<Proxies::ProxySettings>& settings, const std::string& property_, const std::string& value) override
		{
			if (property_ == "direction") settings->Direction = FromString<Proxies::QualitativeValue>(value, {
				{ Proxies::QualitativeValue::Low, "low" },
				{ Proxies::QualitativeValue::Medium, "medium" },
				{ Proxies::QualitativeValue::High, "high" }
			});
			else if (property_ == "initialization_type") settings->InitializationType = FromString<Proxies::ProxyInitializationType>(value, {
				{ Proxies::ProxyInitializationType::Single, "single" },
				{ Proxies::ProxyInitializationType::SingleAndFullFactorial, "single_and_full_factorial" },
				{ Proxies::ProxyInitializationType::Double, "double" },
				{ Proxies::ProxyInitializationType::ExperimentalDesign, "experimental_design" },
				{ Proxies::ProxyInitializationType::FullFactorial, "full_factorial" },
				{ Proxies::ProxyInitializationType::Random, "random" }
			});
			else if (property_ == "method_type") settings->MethodType = FromString<Proxies::ProxyMethodType>(value, {
				{ Proxies::ProxyMethodType::FirstOrder, "first_order" },
				{ Proxies::ProxyMethodType::SecondOrder, "second_order" },
				{ Proxies::ProxyMethodType::LinearGrid, "linear_grid" },
				{ Proxies::ProxyMethodType::GPR, "gpr" }
			});
			else if (property_ == "kernel_type") settings->KernelType = FromString<Proxies::KernelType>(value, {
				{ Proxies::KernelType::SquaredExponential, "squared_exponential" },
				{ Proxies::KernelType::Matern12, "matern12" },
				{ Proxies::KernelType::Matern32, "matern32" },
				{ Proxies::KernelType::Matern52, "matern52" }
			});
			else if (property_ == "learn_function_type") settings->LearnFunctionType = FromString<Proxies::LearnFunctionType>(value, {
				{ Proxies::LearnFunctionType::FailQualification, "fail_qualification" },
				{ Proxies::LearnFunctionType::Variance, "variance" },
				{ Proxies::LearnFunctionType::Weighted, "weighted" }
			});
			else if (property_ == "convergence_function_type") settings->ConvergenceFunctionType = FromString<Proxies::ConvergenceFunctionType>(value, {
				{ Proxies::ConvergenceFunctionType::Stable, "stable" },
				{ Proxies::ConvergenceFunctionType::Qualification, "qualification" },
				{ Proxies::ConvergenceFunctionType::Probability, "probability" },
				{ Proxies::ConvergenceFunctionType::Beta, "beta" }
			});
			else StoredObjectHandler::SetStringValue(settings, property_, value);
		}
	};
}
