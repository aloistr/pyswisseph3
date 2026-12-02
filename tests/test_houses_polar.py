#!/usr/bin/env python3
# -*- coding: utf-8 -*-

import swisseph3 as swe
import unittest

# Within the polar circle the library returns ERR but fills Porphyry cusps;
# pyswisseph3 returns them with the reason in the attribute serr (pyswisseph
# raised swisseph3.Error). Sunshine houses with an invalid Sun declination
# still raise swisseph3.Error (the library sets all values to 0).
JD, LAT, LON = 2461000.5, 70.0, 20.0

class TestHousesPolar(unittest.TestCase):

    def test_houses(self):
        res = swe.houses(JD, LAT, LON, b'P')
        porphyry = swe.houses(JD, LAT, LON, b'O')
        self.assertEqual(res[0], porphyry[0])
        self.assertIn('polar circle', res.serr)
        self.assertEqual(porphyry.serr, '')

    def test_houses_ex_koch(self):
        res = swe.houses_ex(JD, LAT, LON, b'K')
        self.assertEqual(res[0], swe.houses_ex(JD, LAT, LON, b'O')[0])
        self.assertIn('polar circle', res.serr)

    def test_houses_ex2(self):
        cusps, ascmc, csp, asp = res = swe.houses_ex2(JD, LAT, LON, b'P')
        self.assertEqual(cusps, swe.houses_ex2(JD, LAT, LON, b'O')[0])
        self.assertIn('polar circle', res.serr)

    def test_gauquelin(self):
        res = swe.houses(JD, LAT, LON, b'G')
        self.assertEqual(len(res[0]), 37)
        self.assertEqual(res[0][1:13], swe.houses(JD, LAT, LON, b'O')[0][1:13])
        self.assertEqual(res[0][13:], (0.0,) * 24)
        self.assertIn('polar circle', res.serr)

    def test_houses_armc(self):
        cusps, ascmc = swe.houses(JD, LAT, LON, b'O')
        eps = swe.calc_ut(JD, swe.SE_ECL_NUT)[0][0]
        res = swe.houses_armc(ascmc[2], LAT, eps, b'P')
        self.assertIn('polar circle', res.serr)
        res = swe.houses_armc_ex2(ascmc[2], LAT, eps, b'P')
        self.assertIn('polar circle', res.serr)

    def test_sunshine_invalid_declination(self):
        eps = swe.calc_ut(JD, swe.SE_ECL_NUT)[0][0]
        with self.assertRaises(swe.Error):
            swe.houses_armc(100.0, 47.37, eps, b'I', 30.0)
        with self.assertRaises(swe.Error):
            swe.houses_armc_ex2(100.0, 47.37, eps, b'I', 30.0)

    def test_normal_no_warning(self):
        res = swe.houses(JD, 47.37, 8.55, b'P')
        self.assertEqual(res.serr, '')
        cusps, ascmc = res
        self.assertEqual(len(cusps), 13)

if __name__ == '__main__':
    unittest.main()

# vi: sw=4 ts=4 et
