#!/usr/bin/env python3
# -*- coding: utf-8 -*-

import swisseph3 as swe
import unittest

class TestSweGetOrbitalElements(unittest.TestCase):

    @classmethod
    def setUpClass(cls):
        swe.set_ephe_path()

    def test_01(self):
        tjdet = 2452275.5
        pl = swe.MERCURY
        flags = swe.FLG_SWIEPH | swe.FLG_HELCTR
        elem = swe.get_orbital_elements(tjdet, pl, flags)
        self.assertEqual(len(elem), 50)
        results = (0.3870973228753661,
                0.20564082134634137,
                7.004832425127041,
                48.32860539462295,
                29.134004490721523,
                77.46260988534448,
                284.23850657539583,
                260.5580849372794,
                272.4670762237541,
                1.7011164607403089,
                0.2408502500412788,
                4.092359916327627,
                0.24085769995511933,
                -115.87663620854059,
                2452206.0441084392,
                0.30749431145830586,
                0.4667003342924263,
                0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0,
                0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0,
                0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0)
        for i in range(50):
            self.assertAlmostEqual(elem[i], results[i])

if __name__ == '__main__':
    unittest.main()

# vi: sw=4 ts=4 et
