#!/usr/bin/env python3
# -*- coding: utf-8 -*-

import swisseph as swe
import unittest

class TestSweLunEclipse(unittest.TestCase):

    @classmethod
    def setUpClass(cls):
        swe.set_ephe_path()

    def test_01(self):
        jd = 2454466.5
        flags = swe.FLG_SWIEPH
        geopos = (12.1, 49.0, 330)

        rflags, tret = swe.lun_eclipse_when(jd, flags, 0)

        self.assertEqual(rflags, 4)
        self.assertEqual(len(tret), 10)
        t1 = (2454517.6430935757, 0.0, 2454517.571723353, 2454517.714418864,
                2454517.6258038636, 2454517.66035083, 2454517.5253891367,
                2454517.7608553898, 0.0, 0.0)
        for i in range(10):
            self.assertAlmostEqual(tret[i], t1[i])

        tjdut = tret[0]
        rflags, tret, attr = swe.lun_eclipse_when_loc(tjdut, geopos, flags)

        self.assertEqual(rflags, 29584)
        self.assertEqual(len(tret), 10)
        t1 = (2454695.3820180283, 0.0, 2454695.3167103427, 2454695.4473902737,
                0.0, 0.0, 2454695.2672055527, 2454695.4967975197, 0.0, 0.0)
        for i in range(10):
            self.assertAlmostEqual(tret[i], t1[i])

        self.assertEqual(len(attr), 20)
        t1 = (0.8076115374188602, 1.8366488283396845, 0.0, 0.0,
                326.97716942152374, 21.35818995497462, 21.397859497250796,
                0.5301609245756254, 0.8076115374188602, 138.0, 28.0, 0.0,
                0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0)
        for i in range(20):
            self.assertAlmostEqual(attr[i], t1[i])

        rflags, attr = swe.lun_eclipse_how(tjdut, geopos, flags)

        self.assertEqual(rflags, 4)
        self.assertEqual(len(attr), 20)
        t1 = (1.1061084340135854, 2.1451336653081996, 0.0, 0.0,
                73.82742712211905, 26.29374904808672, 26.325166435203155,
                0.38016241280874397, 1.1061084340135854, 133.0, 26.0, 0.0,
                0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0)
        for i in range(20):
            self.assertAlmostEqual(attr[i], t1[i])

if __name__ == '__main__':
    unittest.main()

# vi: sw=4 ts=4 et
