#!/usr/bin/env python3
# -*- coding: utf-8 -*-

import swisseph3 as swe
import unittest

class TestSweSolEclipse(unittest.TestCase):

    @classmethod
    def setUpClass(cls):
        swe.set_ephe_path()

    def test_01(self):
        jd = 2454466.5
        flags = swe.FLG_SWIEPH

        res, tret = swe.sol_eclipse_when_glob(jd, flags, 0)

        self.assertEqual(res, 9)
        self.assertEqual(len(tret), 10)
        t1 = (2454503.6632520724, 2454503.6311451714, 2454503.5685221576,
                2454503.7582485313, 2454503.6387156975, 2454503.6880892455,
                2454503.6416405304, 2454503.685200682, 0.0, 0.0)
        for i in range(10):
            self.assertAlmostEqual(tret[i], t1[i])

        tjdut = tret[0]
        rflags, geopos, attr = swe.sol_eclipse_where(tjdut, flags)

        self.assertEqual(rflags, 9)
        self.assertEqual(len(geopos), 10)
        t1 = (-150.49880855673015, -67.5773228193584,
                0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0)
        # values at a found maximum: they change by up to 1.4e-6 when the
        # maximum moves by 1e-9 days (differs between machines)
        for i in range(10):
            self.assertAlmostEqual(geopos[i], t1[i], delta=1e-5)

        self.assertEqual(len(attr), 20)
        t1 = (0.982893048920948, 0.9649798403379108, 0.9327524582382855,
                126.37778182837341, 88.77621975966701, 16.31284763486742,
                16.367770065114527, 1.3534283233789106e-06, 0.9649798403379108,
                121.0, 60.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0)
        # values at a found maximum: they change by up to 1.4e-6 when the
        # maximum moves by 1e-9 days (differs between machines)
        for i in range(20):
            self.assertAlmostEqual(attr[i], t1[i], delta=1e-5)

        rflags, tret, attr = swe.sol_eclipse_when_loc(jd, geopos[:3], flags)

        self.assertEqual(rflags, 8072)
        self.assertEqual(len(tret), 10)
        t1 = (2454503.6632496146, 2454503.619510737, 2454503.662490263,
                2454503.6640140563, 2454503.7051311145,
                0.0, 0.0, 0.0, 0.0, 0.0)
        for i in range(10):
            self.assertAlmostEqual(tret[i], t1[i])

        self.assertEqual(len(attr), 20)
        t1 = (0.9828407895304667, 0.9649799071248192, 0.9327525873511491,
                126.37789014549595, 88.77703519944214, 16.313185738745798,
                16.36810704176782, 2.9623543060900096e-05, 0.9649799071248192,
                121.0, 60.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0)
        # values at a found maximum: they change by up to 1.4e-6 when the
        # maximum moves by 1e-9 days (differs between machines)
        for i in range(20):
            self.assertAlmostEqual(attr[i], t1[i], delta=1e-5)

        rflags, attr = swe.sol_eclipse_how(tjdut, geopos[:3], flags)

        self.assertEqual(rflags, 137)
        self.assertEqual(len(attr), 20)
        t1 = (0.982893048920948, 0.9649798403379108, 0.9327524582382855,
                126.37778182837341, 88.77621975966701, 16.31284763486742,
                16.367770065114527, 1.3534283233789106e-06, 0.9649798403379108,
                121.0, 60.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0)
        # values at a found maximum: they change by up to 1.4e-6 when the
        # maximum moves by 1e-9 days (differs between machines)
        for i in range(20):
            self.assertAlmostEqual(attr[i], t1[i], delta=1e-5)

if __name__ == '__main__':
    unittest.main()

# vi: sw=4 ts=4 et
