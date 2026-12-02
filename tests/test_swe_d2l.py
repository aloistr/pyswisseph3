#!/usr/bin/env python3
# -*- coding: utf-8 -*-

import swisseph3 as swe
import unittest

class TestSweD2l(unittest.TestCase):

    def test_01(self):
        self.assertEqual(swe.d2l(90.4), 90)

    def test_02(self):
        self.assertEqual(swe.d2l(90.5), 91)

    def test_negative(self):
        # swe_d2l() returns int32; the wrapper must not return 2**32 + x
        self.assertEqual(swe.d2l(-90.5), -91)
        self.assertEqual(swe.d2l(-0.5), -1)
        self.assertEqual(swe.d2l(-90.4), -90)

if __name__ == '__main__':
    unittest.main()

# vi: sw=4 ts=4 et
