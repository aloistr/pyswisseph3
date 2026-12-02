#!/usr/bin/env python3
# -*- coding: utf-8 -*-

import math
import swisseph3 as swe
import unittest

from tests import setest_values as V
from tests.helpers import SweTestCase


class TestAngles(SweTestCase):

    def test_degnorm_radnorm(self):
        for case in V.DEGNORM:
            with self.subTest(x=case['x']):
                self.assertClose(swe.degnorm(case['x']), case['dn'])
                self.assertClose(swe.radnorm(math.radians(case['x'])), case['rn'])
        self.assertEqual(swe.degnorm(-30.0), 330.0)
        self.assertEqual(swe.degnorm(720.5), 0.5)

    def test_differences_and_midpoints(self):
        for case in V.DIFDEG:
            p1, p2 = case['p1'], case['p2']
            with self.subTest(p1=p1, p2=p2):
                self.assertClose(swe.difdegn(p1, p2), case['dn'])
                self.assertClose(swe.difdeg2n(p1, p2), case['d2n'])
                self.assertClose(swe.difrad2n(math.radians(p1), math.radians(p2)),
                                 case['r2n'])
                self.assertClose(swe.deg_midp(p1, p2), case['mid'])
                self.assertClose(swe.rad_midp(math.radians(p1), math.radians(p2)),
                                 case['rmid'])
        self.assertEqual(swe.difdeg2n(10.0, 350.0), 20.0)
        self.assertEqual(swe.deg_midp(350.0, 10.0), 0.0)

    def test_centiseconds(self):
        for case in V.CENTISEC:
            c1, c2 = case['c1'], case['c2']
            with self.subTest(c1=c1, c2=c2):
                self.assertEqual(swe.csnorm(c1), case['csn'])
                self.assertEqual(swe.difcsn(c1, c2), case['difcsn'])
                self.assertEqual(swe.difcs2n(c1, c2), case['difcs2n'])
                self.assertEqual(swe.csroundsec(c1), case['csr'])
                self.assertEqual(swe.d2l(c1 / 100.0 + 0.5), case['d2l'])
        self.assertEqual(swe.d2l(-2.5), -3)

    def test_split_deg(self):
        for case in V.SPLIT_DEG:
            with self.subTest(ddeg=case['ddeg'], roundflag=case['roundflag']):
                ideg, imin, isec, secfr, isgn = swe.split_deg(case['ddeg'],
                                                              case['roundflag'])
                self.assertEqual((ideg, imin, isec, isgn),
                                 (case['ideg'], case['imin'], case['isec'], case['isgn']))
                self.assertClose(secfr, case['dsecfr'])

    def test_strings(self):
        for case in V.CS2STR:
            c1 = case['c1']
            with self.subTest(cs=c1):
                self.assertEqual(swe.cs2timestr(c1, b':', False), case['stime'])
                self.assertEqual(swe.cs2timestr(c1, b':', True), case['stime0'])
                self.assertEqual(swe.cs2lonlatstr(c1, b'N', b'S'), case['slonlat'])
                # the string begins with spaces, which setest_values drops
                self.assertEqual(swe.cs2degstr(c1).strip(), case['sdeg'])


class TestNames(SweTestCase):

    def test_planet_name(self):
        for case in V.PLANET_NAME:
            with self.subTest(ipl=case['ipl']):
                self.assertEqual(swe.get_planet_name(case['ipl']), case['name'])

    def test_version(self):
        self.assertTrue(swe.version.startswith('3.'))
        self.assertIsInstance(swe.__release__, str)
        self.assertTrue(swe.get_library_path())


if __name__ == '__main__':
    unittest.main()

# vi: sw=4 ts=4 et
