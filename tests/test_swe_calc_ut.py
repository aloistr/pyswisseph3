#!/usr/bin/env python3
# -*- coding: utf-8 -*-

import swisseph3 as swe
import unittest

class TestSweCalcUt(unittest.TestCase):

    @classmethod
    def setUpClass(cls):
        swe.set_ephe_path()

    def test_01(self):
        flags = swe.FLG_SWIEPH | swe.FLG_SPEED
        xx, retflags = swe.calc_ut(2452275.499255786, swe.SUN, flags)
        self.assertIsInstance(xx, tuple)
        self.assertIsInstance(retflags, int)
        self.assertEqual(len(xx), 6)
        self.assertEqual(retflags, 258)
        self.assertEqual(retflags, flags)
        self.assertAlmostEqual(xx[0], 280.3829682819146)
        self.assertAlmostEqual(xx[1], 0.00014963800181648935)
        self.assertAlmostEqual(xx[2], 0.9832978394817509)
        self.assertAlmostEqual(xx[3], 1.0188773400199251)
        self.assertAlmostEqual(xx[4], 3.3144084193111595e-05)
        self.assertAlmostEqual(xx[5], -1.0220803652507662e-05)

    def test_exception(self):
        with self.assertRaises(swe.Error):
            swe.calc_ut(2452275.499255786, -2)

if __name__ == '__main__':
    unittest.main()

# vi: sw=4 ts=4 et
