#!/usr/bin/env python3
# -*- coding: utf-8 -*-

import swisseph3 as swe
import unittest

from tests import setest_values as V
from tests.helpers import SweTestCase


class TestCoordinates(SweTestCase):

    def test_pheno(self):
        for func, cases in ((swe.pheno, V.PHENO), (swe.pheno_ut, V.PHENO_UT)):
            for case in cases:
                with self.subTest(func=func.__name__, jd=case['jd'], ipl=case['ipl']):
                    res = func(case['jd'], case['ipl'], case['iephe'] | case['iflag'])
                    self.assertClose(res[:5], case['xpheno'])
                    self.assertEqual(res.serr, case['serr'])

    def test_azalt(self):
        for flag, back, cases, keys in (
                (swe.SE_ECL2HOR, swe.SE_HOR2ECL, V.AZALT_ECL, ('lon', 'lat')),
                (swe.SE_EQU2HOR, swe.SE_HOR2EQU, V.AZALT_EQU, ('ra', 'decl'))):
            for case in cases:
                xin = (case[keys[0]], case[keys[1]], 1)
                with self.subTest(flag=flag, xin=xin):
                    geo = (case['geolon'], case['geolat'], case['geoalt'])
                    xaz = swe.azalt(case['jd'], flag, geo, case['atpress'],
                                    case['attemp'], xin)
                    self.assertClose(xaz, case['xaz'])
                    # and back from azimuth and true altitude
                    x = swe.azalt_rev(case['jd'], back, geo, xaz[0], xaz[1])
                    self.assertAlmostEqual(swe.difdeg2n(x[0], xin[0]), 0, delta=1e-7)
                    self.assertAlmostEqual(x[1], xin[1], delta=1e-7)

    def test_refrac(self):
        for case in V.REFRAC:
            with self.subTest(alt=case['inalt'], calc_flag=case['calc_flag']):
                alt = swe.refrac(case['inalt'], case['atpress'], case['attemp'],
                                 case['calc_flag'])
                self.assertClose(alt, case['alt'])

    def test_refrac_extended(self):
        for case in V.REFRAC_EXTENDED:
            with self.subTest(alt=case['inalt'], calc_flag=case['calc_flag']):
                alt, xrefr = swe.refrac_extended(
                    case['inalt'], case['geoalt'], case['atpress'], case['attemp'],
                    case['lapse_rate'], case['calc_flag'])
                self.assertClose(alt, case['alt'])
                self.assertClose(xrefr, case['xrefr'])

    def test_refrac_round_trip(self):
        # apparent altitude of a true altitude, and back
        for true_alt in (0.5, 5.0, 30.0):
            with self.subTest(alt=true_alt):
                app = swe.refrac(true_alt, 1013.25, 15, swe.SE_TRUE_TO_APP)
                self.assertGreater(app, true_alt)
                back = swe.refrac(app, 1013.25, 15, swe.SE_APP_TO_TRUE)
                self.assertAlmostEqual(back, true_alt, delta=3e-3)

    def test_cotrans(self):
        for case in V.COTRANS:
            xpo = (case['lon'], case['lat'], case['dist'])
            with self.subTest(xpo=xpo, eps=case['eps']):
                xpn = swe.cotrans(xpo, case['eps'])
                self.assertClose(xpn, case['xpn'])
                back = swe.cotrans(xpn, -case['eps'])
                self.assertAlmostEqual(swe.difdeg2n(back[0], xpo[0]), 0, delta=1e-10)
                self.assertClose(back[1:], xpo[1:])

    def test_cotrans_sp(self):
        for case in V.COTRANS_SP:
            xpo = tuple(case[k] for k in ('lon', 'lat', 'dist', 'lonspeed',
                                          'latspeed', 'distspeed'))
            with self.subTest(xpo=xpo, eps=case['eps']):
                xpn = swe.cotrans_sp(xpo, case['eps'])
                self.assertClose(xpn, case['xpn'])
                back = swe.cotrans_sp(xpn, -case['eps'])
                self.assertAlmostEqual(swe.difdeg2n(back[0], xpo[0]), 0, delta=1e-10)
                self.assertClose(back[1:], xpo[1:])


if __name__ == '__main__':
    unittest.main()

# vi: sw=4 ts=4 et
