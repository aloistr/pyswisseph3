#!/usr/bin/env python3
# -*- coding: utf-8 -*-

import swisseph3 as swe
import unittest

from tests import setest_values as V
from tests.helpers import SweTestCase


class TestOrbits(SweTestCase):

    def check_nod_aps(self, res, case):
        nasc, ndsc, peri, aphe = res
        self.assertClose(nasc, case['xxnasc'], 'ascending node')
        self.assertClose(ndsc, case['xxndsc'], 'descending node')
        self.assertClose(peri, case['xxperi'], 'perihelion')
        self.assertClose(aphe, case['xxaphe'], 'aphelion')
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
