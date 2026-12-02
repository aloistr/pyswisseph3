#!/usr/bin/env python3
# -*- coding: utf-8 -*-

import swisseph3 as swe
import unittest

from tests import setest_values as V
from tests.helpers import SweTestCase


def geopos(case):
    return (case['geolon'], case['geolat'], case['altitude'])


def body(case):
    """Planet number, or the star name if ipl is -1."""
    return case['star'] if case['ipl'] == -1 else case['ipl']


def atmo(case):
    return (case['atpress'], case['attemp'], case['athumid'], case['atktot'])


def observer(case):
    return (case['obsage'], case['obsSN'], 0, 0, 0, 0)


class TestRise(SweTestCase):

    def test_rise_trans(self):
        for case in V.RISE_TRANS:
            with self.subTest(jd=case['jd'], body=body(case), ifltype=case['ifltype']):
                rc, tret = swe.rise_trans(case['jd'], body(case),
                                          case['ifltype'] | case['method'], geopos(case),
                                          case['atpress'], case['attemp'], case['iephe'])
                self.assertEqual(rc, case['rc'])
                self.assertClose(tret[0], case['tret'])

    def test_rise_trans_true_hor(self):
        for case in V.RISE_TRANS_TRUE_HOR:
            with self.subTest(jd=case['jd'], body=body(case), ifltype=case['ifltype']):
                rc, tret = swe.rise_trans_true_hor(
                    case['jd'], body(case), case['ifltype'] | case['method'],
                    geopos(case), case['atpress'], case['attemp'], case['horhgt'],
                    case['iephe'])
                self.assertEqual(rc, case['rc'])
                self.assertClose(tret[0], case['tret'])

    def test_lapse_rate(self):
        # sunrise for a horizon 100 m below the observer, with a lapse rate
        for case in V.LAPSE_RATE:
            with self.subTest(lapse_rate=case['lapse_rate']):
                swe.set_lapse_rate(case['lapse_rate'])
                rc, tret = swe.rise_trans_true_hor(
                    case['jd'], swe.SE_SUN, swe.SE_CALC_RISE,
                    (case['geolon'], case['geolat'], case['geoalt']), 1013.25, 15, -100)
                self.assertEqual(rc, case['rc'])
                self.assertClose(tret[0], case['tret'])

    def test_rise_before_set(self):
        jd, geo = 2451545.0, (8.55, 47.37, 400)
        rc, rise = swe.rise_trans(jd, swe.SE_SUN, swe.SE_CALC_RISE, geo)
        rc, sett = swe.rise_trans(rise[0], swe.SE_SUN, swe.SE_CALC_SET, geo)
        rc, transit = swe.rise_trans(rise[0], swe.SE_SUN, swe.SE_CALC_MTRANSIT, geo)
        self.assertLess(rise[0], transit[0])
        self.assertLess(transit[0], sett[0])

    def test_heliacal_ut(self):
        for case in V.HELIACAL_UT:
            with self.subTest(object=case['object'], evtype=case['evtype']):
                res = swe.heliacal_ut(case['jd'], geopos(case), atmo(case), observer(case),
                                      case['object'], case['evtype'], case['helflag'])
                self.assertClose(res, case['xxtret'])

    def test_heliacal_pheno_ut(self):
        for case in V.HELIACAL_PHENO_UT:
            with self.subTest(object=case['object'], evtype=case['evtype']):
                res = swe.heliacal_pheno_ut(case['jd'], geopos(case), atmo(case),
                                            observer(case), case['object'],
                                            case['evtype'], case['helflag'])
                self.assertClose(res[:3], case['xxtret'])

    def test_vis_limit_mag(self):
        for case in V.VIS_LIMIT_MAG:
            with self.subTest(object=case['object']):
                rc, dret = swe.vis_limit_mag(case['jd'], geopos(case), atmo(case),
                                             observer(case), case['object'],
                                             case['helflag'])
                self.assertEqual(rc, case['rc'])
                self.assertClose(dret[:3], case['xxtret'])


if __name__ == '__main__':
    unittest.main()

# vi: sw=4 ts=4 et
