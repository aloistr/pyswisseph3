#!/usr/bin/env python3
# -*- coding: utf-8 -*-

import pickle
import swisseph3 as swe
import unittest

from tests.helpers import SweTestCase

JD = 2451545.0


class TestResults(SweTestCase):
    """Functions with serr in the C API return swisseph3.Result (a tuple) or
    swisseph3.FloatResult (a float) with the attribute serr; they unpack,
    compare and print like a plain tuple or float."""

    def test_result_is_tuple(self):
        res = swe.calc_ut(JD, swe.SE_SUN)
        self.assertIsInstance(res, swe.Result)
        self.assertIsInstance(res, tuple)
        xx, rc = res
        self.assertEqual(len(xx), 6)
        self.assertEqual(res, (xx, rc))
        self.assertEqual(repr(res), repr((xx, rc)))
        self.assertEqual(res.serr, '')

    def test_float_result(self):
        dt = swe.deltat_ex(JD, swe.SEFLG_SWIEPH)
        self.assertIsInstance(dt, swe.FloatResult)
        self.assertIsInstance(dt, float)
        self.assertEqual(dt, float(dt))
        self.assertEqual(repr(dt), repr(float(dt)))
        self.assertEqual(dt.serr, '')

    def test_pickle(self):
        for res in (swe.calc_ut(JD, swe.SE_MOON), swe.deltat_ex(JD, swe.SEFLG_SWIEPH)):
            with self.subTest(type=type(res).__name__):
                back = pickle.loads(pickle.dumps(res))
                self.assertEqual(back, res)

    def test_serr_warning(self):
        # houses within the polar circle: Porphyry cusps with the reason
        res = swe.houses(JD, 70.0, 20.0, b'P')
        self.assertIn('Porphyry', res.serr)

    def test_functions_without_serr(self):
        # functions without serr in the C API return plain types
        self.assertIs(type(swe.revjul(JD)), tuple)
        self.assertIs(type(swe.julday(2000, 1, 1)), float)
        self.assertIs(type(swe.get_planet_name(swe.SE_SUN)), str)

    def test_cusps_c_indexing(self):
        # cusps[0] is not used; cusp n is cusps[n], as in the C API
        cusps, ascmc = swe.houses(JD, 47.37, 8.55, b'P')
        self.assertEqual(len(cusps), 13)
        self.assertEqual(cusps[0], 0.0)
        self.assertEqual(cusps[1], ascmc[0])
        self.assertEqual(cusps[10], ascmc[1])


if __name__ == '__main__':
    unittest.main()

# vi: sw=4 ts=4 et
