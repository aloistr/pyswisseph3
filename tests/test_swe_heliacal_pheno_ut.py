#!/usr/bin/env python3
# -*- coding: utf-8 -*-

import swisseph3 as swe
import unittest

class TestSweHeliacalPhenoUt(unittest.TestCase):

    @classmethod
    def setUpClass(cls):
        swe.set_ephe_path()

    def test_01(self):
        jd = 2452275.5
        geopos = (121.34, 43.57, 100)
        atmo = (0, 0, 0, 0)
        observ = (0, 0, 0, 0, 0, 0)
        objnam = 'Venus'
        eventflg = swe.HELIACAL_RISING
        helflg = swe.FLG_SWIEPH | swe.HELFLAG_OPTICAL_PARAMS
        dret = swe.heliacal_pheno_ut(jd, geopos, atmo, observ, objnam,
                                     eventflg, helflg)
        self.assertEqual(len(dret), 50)
        results = (5.416663745452835,
                5.5635519058912655,
                5.4180860750097,
                130.26229199498533,
                3.943499534770455,
                127.36538525213524,
                1.4731642106823801,
                1.4745865402392453,
                -2.896906742850092,
                3.250326273151166,
                0.2666957382692506,
                -14.14203621134163,
                2452275.478566518,
                2452275.478567518,
                99999999.0,
                99999999.0,
                0.0,
                0.0,
                0.0,
                0.001422329556865165,
                -3.9127293180719827,
                2452275.4713436686,
                2452275.478913715,
                -0.007570046931505203,
                99999999.0,
                0.0,
                3.247819566866987,
                99.85299626832239,
                0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0,
                0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0)
        for i in range(50):
            self.assertAlmostEqual(dret[i], results[i])

if __name__ == '__main__':
    unittest.main()

# vi: sw=4 ts=4 et
