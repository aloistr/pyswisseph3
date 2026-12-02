#!/usr/bin/env python3
# -*- coding: utf-8 -*-

import swisseph3 as swe
import unittest

geo = (12.1, 49.0, 330)
tjdut = 2454503.06
atpress = 0
attemp = 30
flags = swe.FLG_SWIEPH

class TestSweAzaltRefrac(unittest.TestCase):

    @classmethod
    def setUpClass(cls):
        swe.set_ephe_path()

    def test_01(self):
        pl = swe.SUN
        xx, retflags = swe.calc_ut(tjdut, pl, flags)

        az, true_alt, app_alt = swe.azalt(tjdut, swe.ECL2HOR, geo, atpress,
                                          attemp, xx[:3])
        self.assertAlmostEqual(az, 31.000507828984723)
        self.assertAlmostEqual(true_alt, 19.97972529083575)
        self.assertAlmostEqual(app_alt, 20.019721913594616)

        lon, lat = swe.azalt_rev(tjdut, swe.HOR2ECL, geo, az, true_alt)
        self.assertAlmostEqual(lon, 317.13145047477445)
        self.assertAlmostEqual(lat, -8.175569897079862e-05)

        appalt = swe.refrac(true_alt, atpress, attemp, swe.TRUE_TO_APP)
        self.assertAlmostEqual(appalt, 19.97972529083575)

        appalt, dret = swe.refrac_extended(true_alt, geo[2], atpress, attemp,
                                           10, swe.TRUE_TO_APP)
        self.assertAlmostEqual(appalt, 19.97613859321168)
        self.assertEqual(len(dret), 4)
        self.assertAlmostEqual(dret[0], 19.97972529083575)
        self.assertAlmostEqual(dret[1], 19.97613859321168)
        self.assertAlmostEqual(dret[2], -0.0035866976240694435)
        self.assertAlmostEqual(dret[3], -0.582825192933965)

if __name__ == '__main__':
    unittest.main()

# vi: sw=4 ts=4 et
