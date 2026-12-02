#!/usr/bin/env python3
# -*- coding: utf-8 -*-

import swisseph3 as swe
import unittest

class TestSweVisLimitMag(unittest.TestCase):

    @classmethod
    def setUpClass(cls):
        swe.set_ephe_path()

    def test_01(self):
        jd = 2452275.5
        geopos = (121.34, 43.57, 100)
        atmo = (0, 0, 0, 0)
        obs = (0, 0, 0, 0, 0, 0)
        obj = 'Venus'
        flags = swe.FLG_SWIEPH | swe.HELFLAG_OPTICAL_PARAMS
        res, dret = swe.vis_limit_mag(jd, geopos, atmo, obs, obj, flags)
        self.assertEqual(res, 0)
        self.assertEqual(len(dret), 10)
        t1 = (-8.216269176659482, 5.416663745452835, 130.26229199498533,
                3.943499534770455, 127.36538525213524, 9.190665948418314,
                291.859544695315, -3.9127293180719827, 0.0, 0.0)
        for i in range(10):
            self.assertAlmostEqual(dret[i], t1[i])

    def test_name_unchanged(self):
        # the C function lowercases the object name; the wrapper must pass
        # a copy, not the buffer of the (immutable, possibly shared) str
        name = ''.join(['Ve', 'nus'])
        res, dret = swe.vis_limit_mag(2452275.5, (121.34, 43.57, 100),
            (0, 0, 0, 0), (0, 0, 0, 0, 0, 0), name, swe.FLG_SWIEPH)
        self.assertEqual(name, 'Venus')
        self.assertIsInstance(res, int)

if __name__ == '__main__':
    unittest.main()

# vi: sw=4 ts=4 et
