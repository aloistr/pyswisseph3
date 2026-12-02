#!/usr/bin/env python3
# -*- coding: utf-8 -*-

import swisseph3 as swe
import unittest

class TestSweLunOccult(unittest.TestCase):

    @classmethod
    def setUpClass(cls):
        swe.set_ephe_path()

    def test_01(self):
        jd = 2454466.5
        pl = swe.VENUS
        flags = swe.FLG_SWIEPH

        rflags, tret = swe.lun_occult_when_glob(jd, pl, flags, 0)

        self.assertEqual(rflags, 5)
        self.assertEqual(len(tret), 10)
        t1 = (2454531.2969446164, 2454531.3051413903, 2454531.1986107472,
                2454531.3951519183, 2454531.1988857933, 2454531.3948779246,
                2454531.220595811, 2454531.373183743, 0.0, 0.0)
        for i in range(10):
            self.assertAlmostEqual(tret[i], t1[i])

        tjdut = tret[0]
        rflags, geopos, attr = swe.lun_occult_where(tjdut, pl, flags)

        self.assertEqual(rflags, 5)
        self.assertEqual(len(geopos), 10)
        t1 = (-132.44828219733583, -3.2243430654727505, 0.0, 0.0, 0.0, 0.0,
                0.0, 0.0, 0.0, 0.0)
        # values at a found maximum: they change by up to 5.8e-7 when the
        # maximum moves by 1e-9 days (differs between machines)
        for i in range(10):
            self.assertAlmostEqual(geopos[i], t1[i], delta=1e-5)

        self.assertEqual(len(attr), 20)
        t1 = (86.76029230083721, 172.3817535624277, 29765.45392134111,
                -3458.988835226528, 336.20448868084856, 76.84496243580249,
                76.84875298355108, 9.388094742507246e-06, 0.0, 0.0, 0.0,
                0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0)
        # values at a found maximum: they change by up to 3.1e-5 when the
        # maximum moves by 1e-9 days (differs between machines)
        for i in range(20):
            self.assertAlmostEqual(attr[i], t1[i], delta=2e-4)

        rflags, tret, attr = swe.lun_occult_when_loc(jd, pl, geopos[:3], flags)

        self.assertEqual(rflags, 32644)
        self.assertEqual(len(tret), 10)
        t1 = (2454531.296943491, 2454531.2598335156, 2454531.2602924206,
                2454531.3328165575, 2454531.333255735, 0.0, 0.0, 0.0, 0.0, 0.0)
        for i in range(10):
            self.assertAlmostEqual(tret[i], t1[i])

        self.assertEqual(len(attr), 20)
        t1 = (86.76081083645012, 172.38174848030877, 29765.452166264713, -3458.988834960204,
                336.2029301448637, 76.8447990115071, 76.84858960804053,
                7.781908188200929e-06, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0,
                0.0, 0.0, 0.0, 0.0, 0.0)
        # values at a found maximum: they change by up to 3.1e-5 when the
        # maximum moves by 1e-9 days (differs between machines)
        for i in range(20):
            self.assertAlmostEqual(attr[i], t1[i], delta=2e-4)

if __name__ == '__main__':
    unittest.main()

# vi: sw=4 ts=4 et
