#!/usr/bin/env python3
# -*- coding: utf-8 -*-

import swisseph3 as swe
import unittest

from tests import setest_values as V
from tests.helpers import SweTestCase


class TestCrossings(SweTestCase):

    def check_cross(self, jx, calc, ipl, case):
        self.assertClose(jx, case['jx'])
        self.assertEqual(jx.serr, case['serr'])
        # at the time found the body is at the longitude searched
        xx, rc = calc(jx, ipl, case['iephe'])
        self.assertEqual(rc, case['rc'])
        self.assertAlmostEqual(swe.difdeg2n(xx[0], case['xcross']), 0, delta=1e-6)

    def test_solcross(self):
        for case in V.SOLCROSS:
            with self.subTest(jd=case['jd'], xcross=case['xcross']):
                jx = swe.solcross(case['xcross'], case['jd'], case['iephe'])
                self.check_cross(jx, swe.calc, swe.SE_SUN, case)

    def test_solcross_ut(self):
        for case in V.SOLCROSS_UT:
            with self.subTest(jd=case['jd'], xcross=case['xcross']):
                jx = swe.solcross_ut(case['xcross'], case['jd'], case['iephe'])
                self.check_cross(jx, swe.calc_ut, swe.SE_SUN, case)

    def test_mooncross(self):
        for case in V.MOONCROSS:
            with self.subTest(jd=case['jd'], xcross=case['xcross']):
                jx = swe.mooncross(case['xcross'], case['jd'], case['iephe'])
                self.check_cross(jx, swe.calc, swe.SE_MOON, case)

    def test_mooncross_ut(self):
        for case in V.MOONCROSS_UT:
            with self.subTest(jd=case['jd'], xcross=case['xcross']):
                jx = swe.mooncross_ut(case['xcross'], case['jd'], case['iephe'])
                self.check_cross(jx, swe.calc_ut, swe.SE_MOON, case)

    def check_node(self, res, calc, case):
        jx, xlon, xlat = res
        self.assertClose((jx, xlon, xlat), (case['jx'], case['xlon'], case['xlat']))
        self.assertEqual(res.serr, case['serr'])
        # at the time found the latitude of the Moon is 0
        xx, rc = calc(jx, swe.SE_MOON, case['iephe'])
        self.assertEqual(rc, case['rc'])
        self.assertAlmostEqual(xx[1], 0, delta=1e-6)

    def test_mooncross_node(self):
        for case in V.MOONCROSS_NODE:
            with self.subTest(jd=case['jd']):
                self.check_node(swe.mooncross_node(case['jd'], case['iephe']),
                                swe.calc, case)

    def test_mooncross_node_ut(self):
        for case in V.MOONCROSS_NODE_UT:
            with self.subTest(jd=case['jd']):
                self.check_node(swe.mooncross_node_ut(case['jd'], case['iephe']),
                                swe.calc_ut, case)

    def test_helio_cross(self):
        for func, cases in ((swe.helio_cross, V.HELIO_CROSS),
                            (swe.helio_cross_ut, V.HELIO_CROSS_UT)):
            for case in cases:
                with self.subTest(func=func.__name__, ipl=case['ipl'], dir=case['dir']):
                    jx = func(case['ipl'], case['xcross'], case['jd'], case['iephe'],
                              case['dir'] < 0)
                    self.assertClose(jx, case['jx'])
                    self.assertEqual(jx.serr, case['serr'])


if __name__ == '__main__':
    unittest.main()

# vi: sw=4 ts=4 et
