#!/usr/bin/env python3
# -*- coding: utf-8 -*-

import swisseph3 as swe
import unittest

from tests import setest_values as V
from tests.helpers import NUM_SPEED_TOL, SweTestCase


class TestOrbits(SweTestCase):

    def check_nod_aps(self, res, case):
        for x, key, msg in zip(res, ('xxnasc', 'xxndsc', 'xxperi', 'xxaphe'),
                               ('ascending node', 'descending node',
                                'perihelion', 'aphelion')):
            # positions strictly, speeds (numerical differences) with
            # NUM_SPEED_TOL
            self.assertClose(x[:3], case[key][:3], msg)
            self.assertClose(x[3:], case[key][3:], msg + ' speed', NUM_SPEED_TOL)
        self.assertEqual(res.serr, case['serr'])

    def test_nod_aps(self):
        for case in V.NOD_APS:
            with self.subTest(jd=case['jd'], ipl=case['ipl'], method=case['method']):
                self.check_nod_aps(swe.nod_aps(case['jd'], case['ipl'], case['method'],
                                               case['iflag'] | case['iephe']), case)

    def test_nod_aps_ut(self):
        for case in V.NOD_APS_UT:
            with self.subTest(jd=case['jd'], ipl=case['ipl'], method=case['method']):
                self.check_nod_aps(swe.nod_aps_ut(case['jd'], case['ipl'], case['method'],
                                                  case['iflag'] | case['iephe']), case)

    def test_get_orbital_elements(self):
        for case in V.ORBITAL_ELEMENTS:
            with self.subTest(jd=case['jd'], ipl=case['ipl']):
                res = swe.get_orbital_elements(case['jd'], case['ipl'],
                                               case['iflag'] | case['iephe'])
                n = len(case['xxdret'])
                self.assertClose(res[:n], case['xxdret'])
                self.assertEqual(res.serr, case['serr'])

    def test_orbit_max_min_true_distance(self):
        for case in V.ORBIT_DISTANCES:
            with self.subTest(jd=case['jd'], ipl=case['ipl']):
                res = swe.orbit_max_min_true_distance(case['jd'], case['ipl'],
                                                      case['iflag'] | case['iephe'])
                self.assertClose(res, (case['dmax'], case['dmin'], case['dtrue']))
                self.assertEqual(res.serr, case['serr'])


if __name__ == '__main__':
    unittest.main()

# vi: sw=4 ts=4 et
