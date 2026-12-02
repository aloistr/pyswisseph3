#!/usr/bin/env python3
# -*- coding: utf-8 -*-

import swisseph3 as swe
import unittest

from tests import setest_values as V
from tests.helpers import SweTestCase


class TestCalc(SweTestCase):

    def check(self, res, case):
        xx, rc = res
        self.assertClose(xx, case['xx'], 'xx')
        self.assertEqual(rc, case['rc'])
        self.assertEqual(res.serr, case['serr'])

    def test_calc(self):
        for case in V.CALC:
            with self.subTest(**{k: case[k] for k in ('jd', 'ipl', 'iflag')}):
                self.check(swe.calc(case['jd'], case['ipl'],
                                    case['iflag'] | case['iephe']), case)

    def test_calc_ut(self):
        for case in V.CALC_UT:
            with self.subTest(**{k: case[k] for k in ('jd', 'ipl', 'iflag')}):
                self.check(swe.calc_ut(case['jd'], case['ipl'],
                                       case['iflag'] | case['iephe']), case)

    def test_calc_topocentric(self):
        for case in V.CALC_TOPO:
            with self.subTest(**{k: case[k] for k in ('jd', 'ipl', 'iflag')}):
                swe.set_topo(case['geolon'], case['geolat'], case['altitude'])
                self.check(swe.calc(case['jd'], case['ipl'],
                                    case['iflag'] | case['iephe']), case)

    def test_calc_pctr(self):
        for case in V.CALC_PCTR:
            with self.subTest(**{k: case[k] for k in ('jd', 'ipl', 'iplctr')}):
                self.check(swe.calc_pctr(case['jd'], case['ipl'], case['iplctr'],
                                         case['iflag'] | case['iephe']), case)

    def test_calc_sidereal(self):
        for case in V.CALC_SIDEREAL:
            with self.subTest(**{k: case[k] for k in ('jd', 'ipl', 'sid_mode')}):
                swe.set_sid_mode(case['sid_mode'], case['t0'], case['ayan_t0'])
                self.check(swe.calc(case['jd'], case['ipl'], case['iflag']), case)

    def test_calc_ut_equals_calc_at_et(self):
        # calc_ut(jd) = calc(jd + Delta T)
        for jd in (2305447.5, 2451545.0, 2524593.5):
            for ipl in (swe.SE_SUN, swe.SE_MOON, swe.SE_MARS, swe.SE_CHIRON):
                with self.subTest(jd=jd, ipl=ipl):
                    ut = swe.calc_ut(jd, ipl)
                    et = swe.calc(jd + swe.deltat(jd), ipl)
                    self.assertClose(ut[0], et[0])

    def test_user_delta_t(self):
        for case in V.DELTA_T_USERDEF:
            with self.subTest(jd=case['jd'], dt_user=case['dt_user']):
                swe.set_delta_t_userdef(case['dt_user'])
                self.assertClose(swe.deltat(case['jd']), case['dt_user'])
                xx, rc = swe.calc_ut(case['jd'], case['ipl'], swe.SEFLG_SPEED)
                self.assertClose(xx, case['xx'])
                self.assertEqual(rc, case['rc'])
                et = swe.calc(case['jd'] + case['dt_user'], case['ipl'],
                              swe.SEFLG_SPEED)
                self.assertClose(xx, et[0])


if __name__ == '__main__':
    unittest.main()

# vi: sw=4 ts=4 et
