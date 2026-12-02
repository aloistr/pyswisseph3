#!/usr/bin/env python3
# -*- coding: utf-8 -*-

import swisseph3 as swe
import unittest

class TestSweFixstar2(unittest.TestCase):

    @classmethod
    def setUpClass(cls):
        swe.set_ephe_path()

    def test_01(self):
        flags = swe.FLG_SWIEPH | swe.FLG_SPEED
        xx, retnam, retflags = swe.fixstar2('Sirius', 2452275.5, flags)
        self.assertIsInstance(xx, tuple)
        self.assertEqual(len(xx), 6)
        self.assertAlmostEqual(xx[0], 104.11214970801196)
        self.assertAlmostEqual(xx[1], -39.605526331540325)
        self.assertAlmostEqual(xx[2], 543929.857183149)
        self.assertAlmostEqual(xx[3], 8.311440313706283e-05)
        self.assertAlmostEqual(xx[4], -6.474292565465183e-05)
        self.assertAlmostEqual(xx[5], -0.004040669669553021, places=3)
        self.assertEqual(retnam, 'Sirius,alCMa')
        self.assertEqual(retflags, 258)
        self.assertEqual(retflags, flags)

    def test_notfound(self):
        with self.assertRaises(swe.Error):
            xx, retnam, retflags = swe.fixstar2('xyz7', 2452275.5)

if __name__ == '__main__':
    unittest.main()

# vi: sw=4 ts=4 et
