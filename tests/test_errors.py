#!/usr/bin/env python3
# -*- coding: utf-8 -*-

import swisseph3 as swe
import unittest

from tests.helpers import SweTestCase

JD = 2451545.0
GEOPOS = (8.55, 47.37, 400.0)


class TestLibraryErrors(SweTestCase):
    """An error of the C function (return code ERR) raises swisseph3.Error,
    with the message of the library."""

    def test_error_class(self):
        self.assertTrue(issubclass(swe.Error, Exception))

    def test_unknown_star(self):
        for func in (swe.fixstar, swe.fixstar_ut, swe.fixstar2, swe.fixstar2_ut):
            with self.subTest(func=func.__name__):
                with self.assertRaises(swe.Error) as cm:
                    func('xyz7', JD)
                self.assertIn('xyz7', str(cm.exception))
        for func in (swe.fixstar_mag, swe.fixstar2_mag):
            with self.subTest(func=func.__name__):
                with self.assertRaises(swe.Error):
                    func('xyz7')

    def test_invalid_body(self):
        for func in (swe.calc, swe.calc_ut):
            with self.subTest(func=func.__name__):
                with self.assertRaises(swe.Error) as cm:
                    func(JD, -2)
                self.assertTrue(str(cm.exception).startswith('swisseph3.'))

    def test_date_outside_built_in_data(self):
        # the tests have no ephemeris files: the built-in data cover 1200 - 2400
        with self.assertRaises(swe.Error) as cm:
            swe.calc_ut(swe.julday(1000, 1, 1), swe.SE_SUN)
        self.assertIn('not found', str(cm.exception))

    def test_invalid_date(self):
        with self.assertRaises(swe.Error):
            swe.utc_to_jd(2026, 13, 1, 0, 0, 0)
        valid, jd, dt = swe.date_conversion(2023, 2, 29)
        self.assertFalse(valid)

    def test_heliacal_beyond_latitude_limit(self):
        # since Swiss Ephemeris 3.00.01: no heliacal events beyond about 66 deg
        # latitude (90 - obliquity - 0.6), where the Sun does not always rise
        jd = swe.julday(2026, 12, 10)
        args = ((1013.25, 15, 40, 0), (25, 1, 0, 0, 0, 0), 'Venus',
                swe.SE_HELIACAL_RISING, swe.SE_HELFLAG_HIGH_PRECISION)
        swe.heliacal_ut(jd, (8.55, 65.0, 400), *args)
        with self.assertRaises(swe.Error) as cm:
            swe.heliacal_ut(jd, (8.55, 70.0, 400), *args)
        self.assertIn('latitude', str(cm.exception))


class TestArgumentErrors(SweTestCase):
    """Wrong argument types raise TypeError, invalid values ValueError."""

    def test_wrong_number_type(self):
        with self.assertRaises(TypeError):
            swe.calc_ut('2451545', swe.SE_SUN)
        with self.assertRaises(TypeError):
            swe.calc_ut(JD, 0.5)

    def test_missing_argument(self):
        with self.assertRaises(TypeError):
            swe.calc_ut(JD)

    def test_unknown_keyword(self):
        with self.assertRaises(TypeError):
            swe.calc_ut(JD, swe.SE_SUN, flag=0)

    def test_keyword_arguments(self):
        self.assertEqual(swe.calc_ut(tjdut=JD, planet=swe.SE_SUN, flags=2),
                         swe.calc_ut(JD, swe.SE_SUN, 2))

    def test_house_system_must_be_bytes(self):
        with self.assertRaises(TypeError):
            swe.houses(JD, 47.37, 8.55, 'P')
        with self.assertRaises(TypeError):
            swe.houses(JD, 47.37, 8.55, b'PK')

    def test_calendar_flag(self):
        with self.assertRaises(ValueError):
            swe.date_conversion(2020, 4, 23, 12.0, b'z')
        with self.assertRaises(TypeError):
            swe.date_conversion(2020, 4, 23, 12.0, 'g')

    def test_separator_must_be_one_byte(self):
        with self.assertRaises(TypeError):
            swe.cs2timestr(0, b'::', True)
        with self.assertRaises(TypeError):
            swe.cs2lonlatstr(0, ' ', b'.')

    def test_geopos_sequence(self):
        with self.assertRaises(TypeError):
            swe.sol_eclipse_how(JD, 8.55)
        with self.assertRaises(TypeError):
            swe.sol_eclipse_how(JD, (8.55, 47.37))
        with self.assertRaises(TypeError):
            swe.sol_eclipse_how(JD, (8.55, 'x', 400))

    def test_body_type(self):
        # a planet number or a star name; nothing else
        with self.assertRaises(TypeError):
            swe.rise_trans(JD, 1.5, swe.SE_CALC_RISE, GEOPOS)
        with self.assertRaises(TypeError):
            swe.rise_trans(JD, b'Sirius', swe.SE_CALC_RISE, GEOPOS)

    def test_body_number_out_of_range(self):
        # a body number outside the range of a C int; the C function is
        # not called
        for ipl in (2**31, -2**31 - 1, 2**70):
            with self.subTest(ipl=ipl):
                with self.assertRaises(OverflowError) as cm:
                    swe.rise_trans(JD, ipl, swe.SE_CALC_RISE, GEOPOS)
                self.assertEqual(str(cm.exception),
                    'swisseph3.rise_trans: body number out of range')
                with self.assertRaises(OverflowError):
                    swe.lun_occult_where(JD, ipl)

    def test_body_name_not_utf8(self):
        # a str that cannot be encoded in UTF-8 (a lone surrogate)
        with self.assertRaises(UnicodeEncodeError):
            swe.rise_trans(JD, '\ud800', swe.SE_CALC_RISE, GEOPOS)
        with self.assertRaises(UnicodeEncodeError):
            swe.gauquelin_sector(JD, '\ud800', 0, GEOPOS)

    def test_sequence_item_error(self):
        # an exception raised while reading a sequence item is passed on
        class BadSeq:
            def __len__(self):
                return 3
            def __getitem__(self, i):
                raise RuntimeError('item error')
        with self.assertRaises(RuntimeError):
            swe.sol_eclipse_how(JD, BadSeq())


if __name__ == '__main__':
    unittest.main()

# vi: sw=4 ts=4 et
