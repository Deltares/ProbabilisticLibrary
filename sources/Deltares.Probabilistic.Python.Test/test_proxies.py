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
import gc
import unittest

from probabilistic_library import (
    DesignPoint, DistributionType, ProxyConvergenceFunctionType, ProxyInitializationType,
    ProxyKernelType, ProxyLearnFunctionType, ProxyMethodType, ProxyQualitativeValue,
    ProxyReliabilityProject, ProxySettings, ReliabilityMethod, ReliabilityProject,
)
from probabilistic_library import interface


class TestProxies(unittest.TestCase):
    def create_project(self, state=None):
        if state is None:
            state = {'offset': 0.0, 'intercept': 2.0}

        def model(x):
            return state['intercept'] + state['offset'] * 0.25 - x

        project = ReliabilityProject()
        project.model = model
        project.variables['x'].distribution = DistributionType.normal
        project.variables['x'].mean = 0
        project.variables['x'].deviation = 1
        project.settings.reliability_method = ReliabilityMethod.form
        project.settings.save_convergence = True
        return project

    def configure_callbacks(self, proxy, state=None):
        proxy.build_proxy = lambda: None
        proxy.check_design_point = lambda: None
        proxy.process_design_point = lambda: None
        proxy.can_update_proxy = lambda: False
        proxy.update_proxy = lambda: None
        proxy.set_uncertainty_offset = lambda offset: None
        if state is not None:
            proxy.set_uncertainty_offset = lambda offset: state.update(offset=offset)

    def test_settings_numeric_and_boolean_roundtrip(self):
        settings = ProxySettings()
        floats = {'threshold_offset': 0.2, 'variance_factor': 1.5,
                  'low_definition': 0.1, 'high_definition': 0.9, 'uncertainty_band': 0.05}
        integers = {'number_of_runs': 4, 'seed': 12345, 'stable_iterations': 3}
        for name, value in {**floats, **integers}.items():
            with self.subTest(setting=name):
                setattr(settings, name, value)
                self.assertEqual(value, getattr(settings, name))
                getter = interface.GetValue if name in floats else interface.GetIntValue
                self.assertEqual(value, getter(settings._id, name))
        for name in ('is_proxy_model', 'is_updatable_proxy_model', 'should_update_final_steps',
                     'disturbed', 'add_full_factorial', 'use_noise', 'calculate_uncertainty'):
            for value in (True, False):
                with self.subTest(setting=name, value=value):
                    setattr(settings, name, value)
                    self.assertIs(value, getattr(settings, name))
                    self.assertIs(value, interface.GetBoolValue(settings._id, name))

    def test_all_enum_values_roundtrip(self):
        settings = ProxySettings()
        enums = {'direction': ProxyQualitativeValue,
                 'initialization_type': ProxyInitializationType,
                 'method_type': ProxyMethodType, 'kernel_type': ProxyKernelType,
                 'learn_function_type': ProxyLearnFunctionType,
                 'convergence_function_type': ProxyConvergenceFunctionType}
        for name, enum_type in enums.items():
            for value in enum_type:
                with self.subTest(setting=name, value=value):
                    setattr(settings, name, value)
                    self.assertIs(value, getattr(settings, name))
                    self.assertEqual(value.value, interface.GetStringValue(settings._id, name))

    def test_native_training_and_shared_cached_result(self):
        project = self.create_project()
        project.settings.reuse_calculations = False
        project.run()
        cached = project.design_point
        settings = ProxySettings()
        settings.number_of_runs = 2
        settings.disturbed = False
        proxy = ProxyReliabilityProject(project, settings)
        proxy.z_tolerance = 1e-4

        proxy.run()

        self.assertTrue(proxy.converged)
        self.assertEqual(1e-4, proxy.z_tolerance)
        self.assertAlmostEqual(2, proxy.design_point.reliability_index, delta=1e-4)
        self.assertEqual(3, proxy.total_model_runs)
        self.assertEqual(1, len(proxy.design_points))
        self.assertIs(proxy.design_point, proxy.design_points[0])
        self.assertIs(project.design_point, proxy.design_point)
        self.assertIsNot(cached, project.design_point)
        self.assertIs(project.variables['x'], proxy.design_point.alphas[0].variable)
        self.assertIsNone(proxy.low_design_point)
        self.assertIsNone(proxy.high_design_point)

        proxy.run()
        self.assertEqual(1, len(proxy.design_points))
        self.assertAlmostEqual(2, proxy.design_point.reliability_index, delta=1e-4)

    def test_gaussian_training_through_server(self):
        project = self.create_project()
        proxy = ProxyReliabilityProject(project)
        proxy.settings.method_type = ProxyMethodType.gpr
        proxy.settings.number_of_runs = 3
        proxy.settings.disturbed = False
        proxy.z_tolerance = 0

        proxy.run()

        self.assertEqual(3, len(proxy.design_points))
        self.assertEqual(5, proxy.total_model_runs)
        self.assertAlmostEqual(2, proxy.design_point.reliability_index, delta=1e-4)
        self.assertFalse(proxy.converged)
        self.assertIs(project.design_point, proxy.design_point)

    def test_external_bounded_updates_and_callback_lifetime(self):
        for updates in (0, 2):
            with self.subTest(updates=updates):
                proxy = ProxyReliabilityProject(self.create_project())
                proxy.settings.number_of_runs = updates
                self.configure_callbacks(proxy)
                calls = []
                results = []
                proxy.build_proxy = lambda: calls.append('build')
                proxy.can_update_proxy = lambda: True

                def update():
                    calls.append('update')
                    gc.collect()

                proxy.update_proxy = update
                proxy.process_design_point = lambda: results.append(proxy.design_point.reliability_index)
                proxy.run_with_external_proxy()

                self.assertEqual(['build'] + ['update'] * updates, calls)
                self.assertEqual(updates, proxy.iteration)
                self.assertEqual(updates + 1, len(results))
                self.assertEqual(updates + 1, len(proxy.design_points))
                for beta in results:
                    self.assertAlmostEqual(2, beta, delta=1e-4)
                self.assertGreater(proxy.total_model_runs, 0)
                self.assertEqual(proxy.total_model_runs, proxy.reliability_project.total_model_runs)

    def test_external_early_convergence(self):
        proxy = ProxyReliabilityProject(self.create_project())
        proxy.settings.number_of_runs = 10
        self.configure_callbacks(proxy)
        proxy.can_update_proxy = lambda: proxy.iteration < 1

        proxy.run_with_external_proxy()

        self.assertEqual(1, proxy.iteration)
        self.assertEqual(2, len(proxy.design_points))
        self.assertAlmostEqual(2, proxy.design_point.reliability_index, delta=1e-4)

    def test_resume_with_and_without_updates(self):
        for initial_iteration in (1, 2):
            with self.subTest(iteration=initial_iteration):
                project = self.create_project()
                project.run()
                cached = project.design_point
                proxy = ProxyReliabilityProject(project)
                proxy.settings.number_of_runs = 2
                self.configure_callbacks(proxy)
                initial = DesignPoint()
                initial._set_reliability_index(1.5)
                proxy.initial_design_point = initial
                proxy.iteration = initial_iteration
                calls = []
                proxy.build_proxy = lambda: calls.append('build')
                proxy.process_design_point = lambda: calls.append('process')
                proxy.can_update_proxy = lambda: True

                proxy.run_with_external_proxy()

                self.assertEqual(['process'] * (2 - initial_iteration), calls)
                self.assertEqual(2, proxy.iteration)
                self.assertIs(initial, proxy.design_points[0])
                self.assertAlmostEqual(1.5 if initial_iteration == 2 else 2,
                                       proxy.design_point.reliability_index, delta=1e-4)
                self.assertIs(project.design_point, proxy.design_point)
                self.assertIsNot(cached, project.design_point)
                proxy.initial_design_point = None
                self.assertIsNone(proxy.initial_design_point)

    def test_uncertainty_bands_and_offset_reset(self):
        state = {'offset': 0.0, 'intercept': 2.0}
        proxy = ProxyReliabilityProject(self.create_project(state))
        proxy.settings.number_of_runs = 1
        proxy.settings.calculate_uncertainty = True
        proxy.settings.uncertainty_band = 0.05
        self.configure_callbacks(proxy, state)
        proxy.can_update_proxy = lambda: True
        results = []
        proxy.process_design_point = lambda: results.append((
            proxy.design_point.reliability_index, proxy.low_design_point.reliability_index,
            proxy.high_design_point.reliability_index, state['offset']))

        proxy.run_with_external_proxy()

        self.assertEqual(2, len(results))
        for mean, low, high, offset in results:
            self.assertAlmostEqual(2, mean, delta=1e-4)
            self.assertAlmostEqual(1.5887866, low, delta=1e-4)
            self.assertAlmostEqual(2.4112134, high, delta=1e-4)
            self.assertEqual(0, offset)
        self.assertEqual(0, state['offset'])
        self.assertAlmostEqual(2, proxy.reliability_project.design_point.reliability_index, delta=1e-4)
        rows = proxy.design_point.reliability_results
        self.assertGreater(len(rows), 0)
        self.assertAlmostEqual(1.5887866, rows[-1].low_reliability, delta=1e-4)
        self.assertAlmostEqual(2.4112134, rows[-1].high_reliability, delta=1e-4)

    def test_original_callback_error_and_subsequent_run(self):
        state = {'offset': 0.0, 'intercept': 2.0}
        proxy = ProxyReliabilityProject(self.create_project(state))
        proxy.settings.number_of_runs = 0
        proxy.settings.calculate_uncertainty = True
        self.configure_callbacks(proxy, state)
        error = RuntimeError('Python training failed')

        def set_offset(offset):
            state['offset'] = offset
            if offset != 0:
                raise error

        proxy.set_uncertainty_offset = set_offset
        with self.assertRaises(RuntimeError) as raised:
            proxy.run_with_external_proxy()
        self.assertIs(error, raised.exception)
        self.assertEqual(0, state['offset'])

        self.configure_callbacks(proxy, state)
        proxy.run_with_external_proxy()
        self.assertAlmostEqual(2, proxy.design_point.reliability_index, delta=1e-4)
        self.assertEqual(0, state['offset'])

    def test_callback_error_is_preserved_if_cleanup_also_fails(self):
        proxy = ProxyReliabilityProject(self.create_project())
        self.configure_callbacks(proxy)
        error = RuntimeError('training failed')
        cleanup_error = RuntimeError('offset reset failed')

        def build():
            raise error

        def reset(offset):
            raise cleanup_error

        proxy.build_proxy = build
        proxy.set_uncertainty_offset = reset
        with self.assertRaises(RuntimeError) as raised:
            proxy.run_with_external_proxy()
        self.assertIs(error, raised.exception)
        self.assertIs(cleanup_error, raised.exception.__cause__)

    def test_invalid_configuration_is_reported(self):
        proxy = ProxyReliabilityProject(self.create_project())
        with self.assertRaisesRegex(ValueError, 'callbacks must be configured'):
            proxy.run_with_external_proxy()
        proxy.settings.number_of_runs = 0
        with self.assertRaisesRegex(ValueError, 'Invalid proxy iteration or training settings'):
            proxy.run()
        proxy.settings.number_of_runs = 1
        self.configure_callbacks(proxy)
        proxy.settings.calculate_uncertainty = True
        proxy.settings.uncertainty_band = 0
        with self.assertRaisesRegex(ValueError, 'Invalid proxy uncertainty band'):
            proxy.run_with_external_proxy()
        with self.assertRaises(TypeError):
            proxy.initial_design_point = 42
        with self.assertRaises(TypeError):
            ProxyReliabilityProject(None)


if __name__ == '__main__':
    unittest.main()
