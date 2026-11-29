#!/usr/bin/env python3
# -*- coding: utf-8 -*-

import swisseph as swe
import unittest

# Constants exist under their C names (SE_SUN, SEFLG_SPEED, as in the Swiss
# Ephemeris manual) and under the shorter pyswisseph names (SUN, FLG_SPEED),
# with the same value.
SAME_NAME = ('SE_FNAME_DE431', 'TJD_INVALID', 'NSE_MODELS')

class TestConstantNames(unittest.TestCase):

    def test_examples(self):
        self.assertEqual(swe.SE_SUN, swe.SUN)
        self.assertEqual(swe.SE_SUN, 0)
        self.assertEqual(swe.SEFLG_SPEED, swe.FLG_SPEED)
        self.assertEqual(swe.SEFLG_SPEED, 256)
        self.assertEqual(swe.SE_GREG_CAL, swe.GREG_CAL)
        self.assertEqual(swe.SE_AUNIT_TO_KM, swe.AUNIT_TO_KM)
        self.assertEqual(swe.SE_FNAME_DFT, swe.FNAME_DFT)

    def test_every_pyswisseph_name_has_c_name(self):
        n = 0
        for name in dir(swe):
            if not name.isupper() or name.startswith('SE') or name in SAME_NAME:
                continue
            value = getattr(swe, name)
            if not isinstance(value, (int, float, str)):
                continue
            cnames = [c for c in ('SE_' + name, 'SE' + name) if hasattr(swe, c)]
            self.assertEqual(len(cnames), 1, name)
            self.assertEqual(getattr(swe, cnames[0]), value, name)
            n += 1
        # 337 constants in pyswisseph3.c, 13 of them (SE_HELIACAL_*) in an
        # "#if 0" block, i.e. not in the module
        self.assertEqual(n, 324)

    def test_all_se3_constants(self):
        # every constant of the SE3 header swephexp.h is in the module
        import os, re
        h = os.path.join(os.path.dirname(os.path.dirname(
            os.path.abspath(__file__))), 'libswe', 'swephexp.h')
        if not os.path.exists(h):
            self.skipTest('libswe/swephexp.h not found')
        src = re.sub(r'/\*.*?\*/', ' ', open(h).read(), flags=re.S)
        names = re.findall(r'^\s*#\s*define\s+(SE[A-Z0-9_]*)\s+\S', src,
                           flags=re.M)
        self.assertEqual([n for n in names if not hasattr(swe, n)], [])

if __name__ == '__main__':
    unittest.main()

# vi: sw=4 ts=4 et
