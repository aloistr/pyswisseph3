#!/usr/bin/env python3
# -*- coding: utf-8 -*-

import swisseph3 as swe
import unittest

from tests import setest_values as V
from tests.helpers import SweTestCase


class TestDates(SweTestCase):

    def test_julday(self):
        for case in V.JULDAY:
            with self.subTest(year=case['year'], month=case['month'], day=case['day']):
                jd = swe.julday(case['year'], case['month'], case['day'],
                                case['hour'], case['gregflag'])
                self.assertClose(jd, case['jd'])

    def test_revjul(self):
        for case in V.REVJUL:
            with self.subTest(jd=case['jd'], gregflag=case['gregflag']):
                y, m, d, ut = swe.revjul(case['jd'], case['gregflag'])
                self.assertEqual((y, m, d), (case['year'], case['month'], case['day']))
                self.assertClose(ut, case['ut'])

    def test_julday_revjul_round_trip(self):
        for date in ((1200, 1, 1, 0.0), (1582, 10, 15, 12.0), (2024, 2, 29, 23.75),
                     (2400, 12, 31, 6.5)):
            with self.subTest(date=date):
                jd = swe.julday(*date)
                y, m, d, h = swe.revjul(jd)
                self.assertEqual((y, m, d), date[:3])
                self.assertAlmostEqual(h, date[3], delta=1e-8)

    def test_date_conversion(self):
        for case in V.DATE_CONVERSION:
            with self.subTest(year=case['year'], month=case['month'], day=case['day']):
                valid, jd, dt = swe.date_conversion(
                    case['year'], case['month'], case['day'], case['hour'],
                    bytes([case['cal']]))
                self.assertEqual(valid, case['rc'] == 0)
                if valid:
                    self.assertClose(jd, case['tjd'])

    def test_day_of_week(self):
        for case in V.DAY_OF_WEEK:
            with self.subTest(jd=case['jd']):
                self.assertEqual(swe.day_of_week(case['jd']), case['dow'])

    def test_deltat(self):
        for case in V.DELTAT:
            with self.subTest(jd=case['jd'], iephe=case['iephe']):
                if case['iephe'] > 0:
                    dt = swe.deltat_ex(case['jd'], case['iephe'])
                    self.assertEqual(dt.serr, '')
                else:
                    dt = swe.deltat(case['jd'])
                self.assertClose(dt, case['deltat'])

    def test_deltat_ex(self):
        for case in V.DELTAT_EX:
            with self.subTest(jd=case['jd']):
                dt = swe.deltat_ex(case['jd'], case['iephe'])
                self.assertClose(dt, case['deltat'])
                self.assertEqual(dt.serr, case['serr'])

    def test_tidal_acceleration(self):
        for case in V.TID_ACC:
            with self.subTest(tidacc=case['tidacc_in']):
                swe.set_tid_acc(case['tidacc_in'])
                self.assertClose(swe.get_tid_acc(), case['tidacc'])
                self.assertClose(swe.deltat(case['jd']), case['deltat'])

    def test_time_equ(self):
        for case in V.TIME_EQU:
            with self.subTest(jd=case['jd']):
                self.assertClose(swe.time_equ(case['jd']), case['E'])

    def test_lmt_lat(self):
        for case in V.LMT_TO_LAT:
            with self.subTest(jd=case['tjd_lmt']):
                lat = swe.lmt_to_lat(case['tjd_lmt'], case['geolon'])
                self.assertClose(lat, case['tjd_lat'])
                self.assertEqual(lat.serr, case['serr'])
        for case in V.LAT_TO_LMT:
            with self.subTest(jd=case['tjd_lat']):
                lmt = swe.lat_to_lmt(case['tjd_lat'], case['geolon'])
                self.assertClose(lmt, case['tjd_lmt'])

    def test_sidtime(self):
        for case in V.SIDTIME:
            with self.subTest(jd=case['jd']):
                jd = case['jd']
                self.assertClose(swe.sidtime(jd), case['sidt'])
                nut = swe.calc(jd + swe.deltat(jd), swe.SE_ECL_NUT, 0)[0]
                self.assertClose(swe.sidtime0(jd, nut[0], nut[2]), case['sidt'])
                self.assertClose(swe.sidtime0(jd, nut[0], 0), case['sidt_mean'])

    def test_utc_to_jd(self):
        for case in V.UTC_TO_JD:
            date = tuple(case[k] for k in ('year', 'month', 'day', 'hour', 'min', 'sec'))
            with self.subTest(date=date):
                if case['rc'] < 0:
                    with self.assertRaises(swe.Error):
                        swe.utc_to_jd(*date, case['gregflag'])
                    continue
                res = swe.utc_to_jd(*date, case['gregflag'])
                self.assertClose(res, case['dret'])
                self.assertEqual(res.serr, case['serr'])
                if case['roundtrip']:
                    for back in (swe.jdet_to_utc(res[0], case['gregflag']),
                                 swe.jdut1_to_utc(res[1], case['gregflag'])):
                        self.assertEqual(back[:5], date[:5])
                        self.assertAlmostEqual(back[5], date[5], delta=1e-4)

    def test_utc_time_zone(self):
        for case in V.UTC_TIME_ZONE:
            date = tuple(case[k] for k in ('year', 'month', 'day', 'hour', 'min', 'sec'))
            with self.subTest(date=date, tz=case['tz']):
                res = swe.utc_time_zone(*date, case['tz'])
                expected = tuple(case[k] for k in ('ry', 'rm', 'rd', 'rh', 'rmi', 'rsec'))
                self.assertEqual(res[:5], expected[:5])
                self.assertAlmostEqual(res[5], expected[5], delta=1e-4)
                back = swe.utc_time_zone(*res, -case['tz'])
                self.assertEqual(back[:5], date[:5])
                self.assertAlmostEqual(back[5], date[5], delta=1e-4)


if __name__ == '__main__':
    unittest.main()

# vi: sw=4 ts=4 et
