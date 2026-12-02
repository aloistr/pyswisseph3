#!/usr/bin/env python3
# -*- coding: utf-8 -*-

import swisseph3 as swe
import unittest

from tests import setest_values as V
from tests.helpers import SweTestCase

JD = 2451545.0


class TestFixstar(SweTestCase):

    def test_fixstar(self):
        for case in V.FIXSTAR:
            with self.subTest(star=case['star'], jd=case['jd']):
                res = swe.fixstar(case['star'], case['jd'], case['iflag'])
                xx, name, rc = res
                self.assertClose(xx, case['xx'])
                self.assertEqual(rc, case['rc'])
                self.assertEqual(res.serr, case['serr'])

    def test_fixstar2(self):
        for case in V.FIXSTAR2:
            with self.subTest(star=case['star'], jd=case['jd']):
                if case['rc'] < 0:
                    with self.assertRaises(swe.Error) as cm:
                        swe.fixstar2(case['star'], case['jd'], case['iflag'])
                    self.assertIn(case['serr'], str(cm.exception))
                    continue
                xx, name, rc = swe.fixstar2(case['star'], case['jd'], case['iflag'])
                self.assertClose(xx, case['xx'])
                self.assertEqual(rc, case['rc'])

    def test_fixstar_mag(self):
        for case in V.FIXSTAR_MAG:
            with self.subTest(star=case['star']):
                mag, name = swe.fixstar_mag(case['star'])
                self.assertClose(mag, case['mag'])

    def test_fixstar2_mag(self):
        # swe_fixstar2_mag() and swe_fixstar_mag() give the same result
        for case in V.FIXSTAR2_MAG:
            with self.subTest(star=case['star']):
                if case['rc'] < 0:
                    for func in (swe.fixstar2_mag, swe.fixstar_mag):
                        with self.assertRaises(swe.Error):
                            func(case['star'])
                    continue
                mag, name = swe.fixstar2_mag(case['star'])
                self.assertClose(mag, case['mag'])
                self.assertEqual(name, case['sname'])
                self.assertClose(swe.fixstar_mag(case['star'])[0], case['mag'])

    def test_name_and_designation(self):
        # the returned name is "traditional name,nomenclature name"
        xx, name, rc = swe.fixstar2('Spica', JD)
        self.assertEqual(name, 'Spica,alVir')
        self.assertEqual(swe.fixstar2(',alVir', JD)[0], xx)
        self.assertEqual(swe.fixstar('Spica', JD)[0], xx)

    def test_ut_equals_et(self):
        # fixstar_ut(jd) = fixstar(jd + Delta T)
        et = JD + swe.deltat(JD)
        for star in ('Aldebaran', 'Regulus', 'Sirius'):
            with self.subTest(star=star):
                self.assertClose(swe.fixstar_ut(star, JD)[0],
                                 swe.fixstar(star, et)[0])
                self.assertClose(swe.fixstar2_ut(star, JD)[0],
                                 swe.fixstar2(star, et)[0])


if __name__ == '__main__':
    unittest.main()

# vi: sw=4 ts=4 et
