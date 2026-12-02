#!/usr/bin/env python3
# -*- coding: utf-8 -*-

import swisseph3 as swe
import unittest

from tests import setest_values as V
from tests.helpers import SweTestCase, hsys


def eps_of(jd_ut):
    """True obliquity as setest computes it (swe_calc with jd_ut)."""
    return swe.calc(jd_ut, swe.SE_ECL_NUT, 0)[0][0]


def subtest_args(case):
    return {k: case[k] for k in ('jd_ut', 'armc', 'geolat', 'ihsy') if k in case}


class TestHouses(SweTestCase):

    def check(self, res, case):
        cusps, ascmc = res[:2]
        # C indexing: cusps[0] is not used, cusps[1] to cusps[12]
        self.assertEqual(len(cusps), 13)
        self.assertClose(cusps, case['cusps'], 'cusps')
        n = len(case['ascmc'])
        self.assertClose(ascmc[:n], case['ascmc'], 'ascmc')
        if len(res) == 4:
            self.assertClose(res[2], case['cusp_speed'], 'cusp_speed')
            if 'ascmc_speed' in case:
                self.assertClose(res[3][:n], case['ascmc_speed'], 'ascmc_speed')
        if case['rc'] < 0:
            self.assertNotEqual(res.serr, '')
        else:
            self.assertEqual(res.serr, case.get('serr', ''))

    def test_houses(self):
        for case in V.HOUSES:
            with self.subTest(**subtest_args(case)):
                self.check(swe.houses(case['jd_ut'], case['geolat'],
                                      case['geolon'], hsys(case['ihsy'])), case)

    def test_houses_ex(self):
        for case in V.HOUSES_EX:
            with self.subTest(**subtest_args(case), iflag=case['iflag']):
                self.check(swe.houses_ex(case['jd_ut'], case['geolat'],
                                         case['geolon'], hsys(case['ihsy']),
                                         case['iflag']), case)

    def test_houses_ex_sidereal(self):
        for case in V.HOUSES_EX_SIDEREAL:
            with self.subTest(**subtest_args(case), isid=case['isid']):
                swe.set_sid_mode(case['isid'], 0, 0)
                self.check(swe.houses_ex(case['jd_ut'], case['geolat'],
                                         case['geolon'], hsys(case['ihsy']),
                                         case['iflag']), case)

    def test_houses_ex2(self):
        for case in V.HOUSES_EX2:
            with self.subTest(**subtest_args(case), iflag=case['iflag']):
                self.check(swe.houses_ex2(case['jd_ut'], case['geolat'],
                                          case['geolon'], hsys(case['ihsy']),
                                          case['iflag']), case)

    def test_houses_armc(self):
        for case in V.HOUSES_ARMC:
            with self.subTest(**subtest_args(case)):
                eps = eps_of(case['jd'] + case['ut'] / 24)
                self.check(swe.houses_armc(case['armc'], case['geolat'], eps,
                                           hsys(case['ihsy'])), case)

    def test_houses_armc_ex2(self):
        for case in V.HOUSES_ARMC_EX2:
            with self.subTest(**subtest_args(case)):
                eps = eps_of(case['jd'] + case['ut'] / 24)
                self.check(swe.houses_armc_ex2(case['armc'], case['geolat'], eps,
                                               hsys(case['ihsy'])), case)

    def test_houses_polar(self):
        # within the polar circle: Porphyry cusps with the reason in serr
        for case in V.HOUSES_POLAR:
            with self.subTest(**subtest_args(case)):
                self.check(swe.houses_armc_ex2(case['armc'], case['geolat'],
                                               23.4392911, hsys(case['ihsy'])),
                           case)

    def test_house_pos(self):
        for case in V.HOUSE_POS:
            with self.subTest(**subtest_args(case)):
                jd_ut = case['jd'] + case['ut'] / 24
                sun = swe.calc(jd_ut, swe.SE_SUN, 0)[0]
                self.assertClose(sun[0], case['xx'][0])
                hp = swe.house_pos(case['armc'], case['geolat'], eps_of(jd_ut),
                                   sun[:2], hsys(case['ihsy']))
                self.assertClose(hp, case['hp'])

    def test_house_pos_of_cusps(self):
        # the house position of cusp n is n
        armc, lat, eps = 123.4, 47.4, 23.44
        for ihsy in b'PKEW':
            cusps = swe.houses_armc(armc, lat, eps, bytes([ihsy]))[0]
            for n in range(1, 13):
                with self.subTest(hsys=chr(ihsy), cusp=n):
                    hp = swe.house_pos(armc, lat, eps, (cusps[n], 0.0),
                                       bytes([ihsy]))
                    self.assertAlmostEqual(hp, n, delta=1e-7)

    def test_houses_ex_equals_houses_armc(self):
        # houses_ex() = houses_armc() with the ARMC of the date and true obliquity
        jd, lat, lon = 2451545.25, 47.4, 8.55
        armc = swe.degnorm(swe.sidtime(jd) * 15 + lon)
        eps = swe.calc(jd + swe.deltat(jd), swe.SE_ECL_NUT, 0)[0][0]
        for ihsy in b'PKEW':
            with self.subTest(hsys=chr(ihsy)):
                a = swe.houses_ex(jd, lat, lon, bytes([ihsy]))
                b = swe.houses_armc(armc, lat, eps, bytes([ihsy]))
                self.assertClose(a[0][1:], b[0][1:])

    def test_house_name(self):
        for case in V.HOUSE_NAME:
            with self.subTest(ihsy=case['ihsy']):
                self.assertEqual(swe.house_name(hsys(case['ihsy'])), case['sp'])


if __name__ == '__main__':
    unittest.main()

# vi: sw=4 ts=4 et
