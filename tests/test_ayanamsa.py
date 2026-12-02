#!/usr/bin/env python3
# -*- coding: utf-8 -*-

import swisseph3 as swe
import unittest

from tests import setest_values as V
from tests.helpers import SweTestCase


class TestAyanamsa(SweTestCase):

    def test_get_ayanamsa(self):
        for case in V.AYANAMSA:
            with self.subTest(sid_mode=case['sid_mode'], jd=case['jd']):
                swe.set_sid_mode(case['sid_mode'], case['t0'], case['ayan_t0'])
                self.assertClose(swe.get_ayanamsa_ut(case['jd']), case['daya_ut'])
                self.assertClose(swe.get_ayanamsa(case['jd']), case['daya'])

    def test_get_ayanamsa_ex(self):
        for case in V.AYANAMSA_EX:
            with self.subTest(sid_mode=case['sid_mode'], jd=case['jd']):
                swe.set_sid_mode(case['sid_mode'], case['t0'], case['ayan_t0'])
                res = swe.get_ayanamsa_ex_ut(case['jd'], case['iephe'])
                # (retflags, ayanamsa): the reverse order of calc_ut
                self.assertEqual(res[0], case['rc_aya_ex_ut'])
                self.assertClose(res[1], case['daya_ex_ut'])
                self.assertEqual(res.serr, case['serr_ex_ut'])
                res = swe.get_ayanamsa_ex(case['jd'], case['iephe'])
                self.assertEqual(res[0], case['rc_aya_ex'])
                self.assertClose(res[1], case['daya_ex'])
                self.assertEqual(res.serr, case['serr_ex'])

    def test_sidereal_longitude(self):
        # sidereal longitude = tropical longitude - ayanamsa
        jd = 2451545.0
        for mode in (swe.SE_SIDM_FAGAN_BRADLEY, swe.SE_SIDM_LAHIRI,
                     swe.SE_SIDM_KRISHNAMURTI):
            with self.subTest(mode=mode):
                swe.set_sid_mode(mode)
                trop = swe.calc_ut(jd, swe.SE_MARS)[0][0]
                sid = swe.calc_ut(jd, swe.SE_MARS, swe.SEFLG_SIDEREAL)[0][0]
                aya = swe.get_ayanamsa_ex_ut(jd, 0)[1]
                self.assertClose(sid, swe.degnorm(trop - aya))

    def test_user_defined(self):
        # SE_SIDM_USER: the ayanamsa at t0 is ayan_t0
        swe.set_sid_mode(swe.SE_SIDM_USER, 2451545.0, 23.5)
        self.assertClose(swe.get_ayanamsa(2451545.0), 23.5)

    def test_name(self):
        for case in V.AYANAMSA_NAME:
            with self.subTest(sid_mode=case['sid_mode']):
                self.assertEqual(swe.get_ayanamsa_name(case['sid_mode']), case['name'])


if __name__ == '__main__':
    unittest.main()

# vi: sw=4 ts=4 et
