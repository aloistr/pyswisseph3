#!/usr/bin/env python3
# -*- coding: utf-8 -*-

import swisseph3 as swe
import unittest

from tests import setest_values as V
from tests.helpers import ATTR_AT_MAX_TOL, ABS_TOL, SweTestCase


def geopos(case):
    return (case['geolon'], case['geolat'], case['altitude'])


def body(case):
    """Planet number, or the star name if ipl is -1."""
    return case['star'] if case['ipl'] == -1 else case['ipl']


class TestEclipses(SweTestCase):

    def check(self, actual, expected, msg, abs_tol=ABS_TOL):
        # setest stores only the elements the C function documents
        self.assertClose(actual[:len(expected)], expected, msg, abs_tol)

    def test_sol_eclipse_when_glob(self):
        for case in V.SOL_ECLIPSE_WHEN_GLOB:
            with self.subTest(jd=case['jd'], ifltype=case['ifltype']):
                rc, tret = swe.sol_eclipse_when_glob(case['jd'], case['iephe'],
                                                     case['ifltype'], case['backward'])
                self.assertEqual(rc, case['rc'])
                self.check(tret, case['xxtret'], 'tret')

    def test_sol_eclipse_where(self):
        for case in V.SOL_ECLIPSE_WHERE:
            with self.subTest(jd=case['jd']):
                rc, geo, attr = swe.sol_eclipse_where(case['jd'], case['iephe'])
                self.assertEqual(rc, case['rc'])
                self.check(geo, case['xxgeopos'], 'geopos')
                self.check(attr, case['xxattr'], 'attr')

    def test_sol_eclipse_when_loc(self):
        for case in V.SOL_ECLIPSE_WHEN_LOC:
            with self.subTest(jd=case['jd'], backward=case['backward']):
                rc, tret, attr = swe.sol_eclipse_when_loc(
                    case['jd'], geopos(case), case['iephe'], case['backward'])
                self.assertEqual(rc, case['rc'])
                self.check(tret, case['xxtret'], 'tret')
                self.check(attr, case['xxattr'], 'attr', ATTR_AT_MAX_TOL)

    def test_sol_eclipse_how(self):
        for case in V.SOL_ECLIPSE_HOW:
            with self.subTest(jd=case['jd']):
                rc, attr = swe.sol_eclipse_how(case['jd'], geopos(case), case['iephe'])
                self.assertEqual(rc, case['rc'])
                self.check(attr, case['xxattr'], 'attr')

    def test_lun_occult_when_glob(self):
        for case in V.LUN_OCCULT_WHEN_GLOB:
            with self.subTest(jd=case['jd'], body=body(case)):
                rc, tret = swe.lun_occult_when_glob(case['jd'], body(case), case['iephe'],
                                                    case['ifltype'], case['backward'])
                self.assertEqual(rc, case['rc'])
                self.check(tret, case['xxtret'], 'tret')

    def test_lun_occult_where(self):
        for case in V.LUN_OCCULT_WHERE:
            with self.subTest(jd=case['jd'], body=body(case)):
                rc, geo, attr = swe.lun_occult_where(case['jd'], body(case), case['iephe'])
                self.check(geo, case['xxgeopos'], 'geopos')
                self.check(attr, case['xxattr'], 'attr')

    def test_lun_occult_when_loc(self):
        for case in V.LUN_OCCULT_WHEN_LOC:
            with self.subTest(jd=case['jd'], body=body(case)):
                rc, tret, attr = swe.lun_occult_when_loc(
                    case['jd'], body(case), geopos(case), case['iephe'], case['backward'])
                self.assertEqual(rc, case['rc'])
                self.check(tret, case['xxtret'], 'tret')
                # attr[10] (saros member number) is not set for occultations;
                # setest's value is left over from an earlier call
                self.check(attr, case['xxattr'][:10], 'attr', ATTR_AT_MAX_TOL)

    def test_lun_eclipse_when(self):
        for case in V.LUN_ECLIPSE_WHEN:
            with self.subTest(jd=case['jd'], ifltype=case['ifltype']):
                rc, tret = swe.lun_eclipse_when(case['jd'], case['iephe'],
                                                case['ifltype'], case['backward'])
                self.assertEqual(rc, case['rc'])
                self.check(tret, case['xxtret'], 'tret')

    def test_lun_eclipse_when_loc(self):
        for case in V.LUN_ECLIPSE_WHEN_LOC:
            with self.subTest(jd=case['jd'], backward=case['backward']):
                rc, tret, attr = swe.lun_eclipse_when_loc(
                    case['jd'], geopos(case), case['iephe'], case['backward'])
                self.assertEqual(rc, case['rc'])
                self.check(tret, case['xxtret'], 'tret')
                self.check(attr, case['xxattr'], 'attr', ATTR_AT_MAX_TOL)

    def test_lun_eclipse_how(self):
        for case in V.LUN_ECLIPSE_HOW:
            with self.subTest(jd=case['jd']):
                rc, attr = swe.lun_eclipse_how(case['jd'], geopos(case), case['iephe'])
                self.assertEqual(rc, case['rc'])
                self.check(attr, case['xxattr'], 'attr')

    def test_how_at_maximum(self):
        # at the maximum found by sol_eclipse_when_glob(), sol_eclipse_where()
        # gives the place where sol_eclipse_how() has the same magnitude
        rc, tret = swe.sol_eclipse_when_glob(2451545.0)
        rc, geo, attr = swe.sol_eclipse_where(tret[0])
        rc2, attr2 = swe.sol_eclipse_how(tret[0], (geo[0], geo[1], 0))
        self.assertAlmostEqual(attr2[0], attr[0], delta=1e-4)



class TestTopoKept(SweTestCase):
    """Since Swiss Ephemeris 3.01.00 the eclipse, occultation, rise and set
    and heliacal functions keep the position set with set_topo() (until
    3.00.01 they set their own geopos as the observer position)."""

    def test_topo_kept(self):
        t = 2460676.5
        geo = (-46.6, -23.5, 760)
        datm = (1013.25, 15, 40, 0)
        dobs = (36, 1, 0, 1, 0, 0)
        fl = swe.FLG_SWIEPH | swe.FLG_TOPOCTR
        calls = (
            ('sol_eclipse_when_glob', lambda: swe.sol_eclipse_when_glob(t)),
            ('sol_eclipse_how', lambda: swe.sol_eclipse_how(t, geo)),
            ('lun_occult_where', lambda: swe.lun_occult_where(t, swe.VENUS)),
            ('lun_eclipse_how', lambda: swe.lun_eclipse_how(t, geo)),
            ('rise_trans', lambda: swe.rise_trans(t, swe.SUN, swe.CALC_RISE, geo)),
            ('heliacal_ut', lambda: swe.heliacal_ut(t, geo, datm, dobs, 'Venus', 1, swe.FLG_SWIEPH)),
        )
        for name, call in calls:
            with self.subTest(func=name):
                swe.set_topo(8.55, 47.38, 400)
                before = swe.calc_ut(t, swe.MOON, fl)[0]
                call()
                self.assertEqual(swe.calc_ut(t, swe.MOON, fl)[0], before)


if __name__ == '__main__':
    unittest.main()

# vi: sw=4 ts=4 et
