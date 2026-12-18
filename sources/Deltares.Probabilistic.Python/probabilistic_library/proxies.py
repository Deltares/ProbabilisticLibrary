# Copyright (C) Stichting Deltares. All rights reserved.
#
# This file is part of the Probabilistic Library.
#
# The Probabilistic Library is free software: you can redistribute it and/or modify
# it under the terms of the GNU Lesser General Public License as published by
# the Free Software Foundation, either version 3 of the License, or
# (at your option) any later version.
#
# This program is distributed in the hope that it will be useful,
# but WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
# GNU Lesser General Public License for more details.
#
# You should have received a copy of the GNU Lesser General Public License
# along with this program. If not, see <http://www.gnu.org/licenses/>.
#
# All names, logos, and references to "Deltares" are registered trademarks of
# Stichting Deltares and remain full property of Stichting Deltares at all times.
# All rights reserved.
#
"""Settings for native proxy training and proxy reliability orchestration."""

from enum import Enum

from . import interface
from .utils import FrozenObject

if not interface.IsLibraryLoaded():
    interface.LoadDefaultLibrary()


class ProxyQualitativeValue(Enum):
    low = 'low'
    medium = 'medium'
    high = 'high'

    def __str__(self):
        return self.value


class ProxyInitializationType(Enum):
    single = 'single'
    single_and_full_factorial = 'single_and_full_factorial'
    double = 'double'
    experimental_design = 'experimental_design'
    full_factorial = 'full_factorial'
    random = 'random'

    def __str__(self):
        return self.value


class ProxyMethodType(Enum):
    first_order = 'first_order'
    second_order = 'second_order'
    linear_grid = 'linear_grid'
    gpr = 'gpr'

    def __str__(self):
        return self.value


class ProxyKernelType(Enum):
    squared_exponential = 'squared_exponential'
    matern12 = 'matern12'
    matern32 = 'matern32'
    matern52 = 'matern52'

    def __str__(self):
        return self.value


class ProxyLearnFunctionType(Enum):
    fail_qualification = 'fail_qualification'
    variance = 'variance'
    weighted = 'weighted'

    def __str__(self):
        return self.value


class ProxyConvergenceFunctionType(Enum):
    stable = 'stable'
    qualification = 'qualification'
    probability = 'probability'
    beta = 'beta'

    def __str__(self):
        return self.value


class ProxySettings(FrozenObject):
    """Server-backed proxy settings, including Gaussian-process training options.

    Settings are shared with the native project, not copied. Native training currently
    supports single initialization with first-order or Gaussian-process proxies.
    Other training strategies require an external proxy adapter.
    """

    def __init__(self):
        self._id = interface.Create('proxy_settings')
        super()._freeze()

    def __del__(self):
        interface.Destroy(self._id)

    def __dir__(self):
        return ['threshold_offset', 'variance_factor', 'low_definition', 'high_definition',
                'uncertainty_band', 'number_of_runs', 'seed', 'stable_iterations',
                'is_proxy_model', 'is_updatable_proxy_model', 'should_update_final_steps',
                'disturbed', 'add_full_factorial', 'use_noise', 'calculate_uncertainty',
                'direction', 'initialization_type', 'method_type', 'kernel_type',
                'learn_function_type', 'convergence_function_type']

    @property
    def threshold_offset(self) -> float:
        return interface.GetValue(self._id, 'threshold_offset')

    @threshold_offset.setter
    def threshold_offset(self, value: float):
        interface.SetValue(self._id, 'threshold_offset', value)

    @property
    def variance_factor(self) -> float:
        return interface.GetValue(self._id, 'variance_factor')

    @variance_factor.setter
    def variance_factor(self, value: float):
        interface.SetValue(self._id, 'variance_factor', value)

    @property
    def low_definition(self) -> float:
        return interface.GetValue(self._id, 'low_definition')

    @low_definition.setter
    def low_definition(self, value: float):
        interface.SetValue(self._id, 'low_definition', value)

    @property
    def high_definition(self) -> float:
        return interface.GetValue(self._id, 'high_definition')

    @high_definition.setter
    def high_definition(self, value: float):
        interface.SetValue(self._id, 'high_definition', value)

    @property
    def uncertainty_band(self) -> float:
        """Lower-tail probability for external proxy uncertainty runs, in (0, 0.5]."""
        return interface.GetValue(self._id, 'uncertainty_band')

    @uncertainty_band.setter
    def uncertainty_band(self, value: float):
        interface.SetValue(self._id, 'uncertainty_band', value)

    @property
    def number_of_runs(self) -> int:
        """Maximum native calculations, or updates after the initial external calculation."""
        return interface.GetIntValue(self._id, 'number_of_runs')

    @number_of_runs.setter
    def number_of_runs(self, value: int):
        interface.SetIntValue(self._id, 'number_of_runs', value)

    @property
    def seed(self) -> int:
        return interface.GetIntValue(self._id, 'seed')

    @seed.setter
    def seed(self, value: int):
        interface.SetIntValue(self._id, 'seed', value)

    @property
    def stable_iterations(self) -> int:
        return interface.GetIntValue(self._id, 'stable_iterations')

    @stable_iterations.setter
    def stable_iterations(self, value: int):
        interface.SetIntValue(self._id, 'stable_iterations', value)

    @property
    def is_proxy_model(self) -> bool:
        return interface.GetBoolValue(self._id, 'is_proxy_model')

    @is_proxy_model.setter
    def is_proxy_model(self, value: bool):
        interface.SetBoolValue(self._id, 'is_proxy_model', value)

    @property
    def is_updatable_proxy_model(self) -> bool:
        return interface.GetBoolValue(self._id, 'is_updatable_proxy_model')

    @is_updatable_proxy_model.setter
    def is_updatable_proxy_model(self, value: bool):
        interface.SetBoolValue(self._id, 'is_updatable_proxy_model', value)

    @property
    def should_update_final_steps(self) -> bool:
        return interface.GetBoolValue(self._id, 'should_update_final_steps')

    @should_update_final_steps.setter
    def should_update_final_steps(self, value: bool):
        interface.SetBoolValue(self._id, 'should_update_final_steps', value)

    @property
    def disturbed(self) -> bool:
        return interface.GetBoolValue(self._id, 'disturbed')

    @disturbed.setter
    def disturbed(self, value: bool):
        interface.SetBoolValue(self._id, 'disturbed', value)

    @property
    def add_full_factorial(self) -> bool:
        return interface.GetBoolValue(self._id, 'add_full_factorial')

    @add_full_factorial.setter
    def add_full_factorial(self, value: bool):
        interface.SetBoolValue(self._id, 'add_full_factorial', value)

    @property
    def use_noise(self) -> bool:
        return interface.GetBoolValue(self._id, 'use_noise')

    @use_noise.setter
    def use_noise(self, value: bool):
        interface.SetBoolValue(self._id, 'use_noise', value)

    @property
    def calculate_uncertainty(self) -> bool:
        return interface.GetBoolValue(self._id, 'calculate_uncertainty')

    @calculate_uncertainty.setter
    def calculate_uncertainty(self, value: bool):
        interface.SetBoolValue(self._id, 'calculate_uncertainty', value)

    @property
    def direction(self) -> ProxyQualitativeValue:
        return ProxyQualitativeValue(interface.GetStringValue(self._id, 'direction'))

    @direction.setter
    def direction(self, value: ProxyQualitativeValue):
        interface.SetStringValue(self._id, 'direction', value.value)

    @property
    def initialization_type(self) -> ProxyInitializationType:
        return ProxyInitializationType(interface.GetStringValue(self._id, 'initialization_type'))

    @initialization_type.setter
    def initialization_type(self, value: ProxyInitializationType):
        interface.SetStringValue(self._id, 'initialization_type', value.value)

    @property
    def method_type(self) -> ProxyMethodType:
        return ProxyMethodType(interface.GetStringValue(self._id, 'method_type'))

    @method_type.setter
    def method_type(self, value: ProxyMethodType):
        interface.SetStringValue(self._id, 'method_type', value.value)

    @property
    def kernel_type(self) -> ProxyKernelType:
        return ProxyKernelType(interface.GetStringValue(self._id, 'kernel_type'))

    @kernel_type.setter
    def kernel_type(self, value: ProxyKernelType):
        interface.SetStringValue(self._id, 'kernel_type', value.value)

    @property
    def learn_function_type(self) -> ProxyLearnFunctionType:
        return ProxyLearnFunctionType(interface.GetStringValue(self._id, 'learn_function_type'))

    @learn_function_type.setter
    def learn_function_type(self, value: ProxyLearnFunctionType):
        interface.SetStringValue(self._id, 'learn_function_type', value.value)

    @property
    def convergence_function_type(self) -> ProxyConvergenceFunctionType:
        return ProxyConvergenceFunctionType(interface.GetStringValue(self._id, 'convergence_function_type'))

    @convergence_function_type.setter
    def convergence_function_type(self, value: ProxyConvergenceFunctionType):
        interface.SetStringValue(self._id, 'convergence_function_type', value.value)
