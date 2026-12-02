#!/usr/bin/env python3
# -*- coding: utf-8 -*-

import swisseph3 as swe
import unittest

class TestGetAyanamsaName(unittest.TestCase):

    def test_01(self):
        name = swe.get_ayanamsa_name(swe.SIDM_FAGAN_BRADLEY)
        self.assertEqual(name, 'Fagan/Bradley')

    def test_notfound(self):
        name = swe.get_ayanamsa_name(99999)
        self.assertEqual(name, '')

    def test_negative(self):
        # the library reads outside its name table for a negative mode
        self.assertEqual(swe.get_ayanamsa_name(-1), '')
        self.assertEqual(swe.get_ayanamsa_name(-255), '')


if __name__ == '__main__':
    unittest.main()

# vi: sw=4 ts=4 et
