#!/usr/bin/env python3
# -*- coding: utf-8 -*-

import swisseph3 as swe
import unittest

class TestSweGetCurrentFileData(unittest.TestCase):

    @classmethod
    def setUpClass(cls):
        swe.set_ephe_path()

    def test_01(self):
        xx, retflags = swe.calc(2452275.5, swe.SUN, swe.FLG_SWIEPH)
        # SE3: planets and Moon in one file, sepl_18.se3 (file number 0)
        path, start, end, denum = swe.get_current_file_data(0)
        self.assertIn("sepl_18.se3", path)
        self.assertAlmostEqual(start, 2378496.5)
        self.assertAlmostEqual(end, 2597651.3591467496)
        self.assertEqual(denum, 441)

if __name__ == '__main__':
    unittest.main()

# vi: sw=4 ts=4 et
