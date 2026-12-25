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
import unittest

from probabilistic_library.utils import FrozenList, FrozenObject
from probabilistic_library.reliability import DesignPoint, DesignPointMethod, ReliabilityMethod
from probabilistic_library.project import CombineProject, ReliabilityProject, LengthEffectProject
from probabilistic_library.statistic import Stochast, DistributionType, StandardNormal

import project_builder

margin = 0.02

class Test_Length_Effect(unittest.TestCase):
    def test_length_effect(self):
        q = 0.01;

        project = LengthEffectProject()

        values = [100.0, 200.0]
        project.correlation_lengths = values
        project.length = 2000

        beta = StandardNormal.get_u_from_q(q)
        dp1 = project_builder.get_design_point_with_name(beta, 2, ["a", "b"])
        project.design_point_cross_section = dp1

        values = [0.45, 0.55]
        project.correlation_matrix['a'] = values[0]
        project.correlation_matrix['b'] = values[1]

        project.run()

        design_point_upscaled = project.design_point
        self.assertAlmostEqual(design_point_upscaled.reliability_index, 1.2014, delta=margin)
        for alpha in design_point_upscaled.alphas:
            self.assertAlmostEqual(alpha.alpha, -0.7071, delta=margin)
            self.assertAlmostEqual(alpha.x, 0.8, delta=margin)

        ref_message = "Intermediate results: Delta L = 132.379987; rhoZ = 0.500000; dZ = 122.859023"
        self.assertEqual(1, len(design_point_upscaled.messages))
        self.assertEqual(ref_message, design_point_upscaled.messages[0].text)

    def test_length_effect_no_self_correlation(self):
        q = 0.01;

        project = LengthEffectProject()

        values = [100.0, 200.0]
        project.correlation_lengths = values
        project.length = 2000

        beta = StandardNormal.get_u_from_q(q)
        dp1 = project_builder.get_design_point_with_name(beta, 2, ["a", "b"])
        project.design_point_cross_section = dp1

        values = [0.0, 0.0]
        project.correlation_matrix['a'] = values[0]
        project.correlation_matrix['b'] = values[1]

        project.run()

        design_point_upscaled = project.design_point
        self.assertAlmostEqual(design_point_upscaled.reliability_index, 0.8220, delta=margin)

    def test_combine_length_effect_design_points(self):
        beta = StandardNormal.get_u_from_q(0.01)

        combine_project = CombineProject()

        for length in [1000.0, 2000.0]:
            project = LengthEffectProject()
            dp1 = project_builder.get_design_point_with_name(beta, 2, ["a", "b"])
            project.design_point_cross_section = dp1
            project.correlation_lengths = [100.0, 200.0]
            project.correlation_matrix['a'] = 0.45
            project.correlation_matrix['b'] = 0.55
            project.length = length
            project.run()

            contributing_design_points = project.design_point.contributing_design_points
            self.assertEqual(1, len(contributing_design_points))
            self.assertIs(dp1, contributing_design_points[0])

            combine_project.design_points.append(project.design_point)

        combine_project.run()

        # a series system is not more reliable than its weakest element
        beta_sections = [dp.reliability_index for dp in combine_project.design_points]
        self.assertLess(combine_project.design_point.reliability_index, min(beta_sections))

    def test_settings(self):
        q = 0.01;

        project = LengthEffectProject()

        values = [100.0, 200.0]
        project.correlation_lengths = values
        for i in range(2):
            self.assertEqual(values[i], project.correlation_lengths[i])
        project.length = 2000.0
        self.assertEqual(project.length, 2000.0)

        beta = StandardNormal.get_u_from_q(q)
        dp1 = project_builder.get_design_point_with_name(beta, 2, ["a", "b"])
        project.design_point_cross_section = dp1

        values = [0.4, 0.6]
        project.correlation_matrix['a'] = values[0]
        project.correlation_matrix['b'] = values[1]
        self.assertEqual(values[0], project.correlation_matrix["a"])
        self.assertEqual(values[1], project.correlation_matrix["b"])

        self.assertEqual(project.design_point_cross_section.reliability_index, beta)

if __name__ == '__main__':
    unittest.main()

