#!/usr/bin/env python3
# -*- coding: utf-8 -*-

import swisseph3 as swe
import unittest

from tests.helpers import SweTestCase

JD = 2451545.0


class TestEphemeris(SweTestCase):
    """Ephemeris path, built-in data and files. tests/__init__.py sets
    SE_EPHE_PATH to the folder tests, which holds only sefstars.txt."""

    def tearDown(self):
        swe.close()
        swe.set_ephe_path(None)
        super().tearDown()

    def test_built_in_data(self):
        # without planet files the data compiled into the library are used;
        # the file name has no directory then
        swe.calc_ut(JD, swe.SE_SUN)
        fname, start, end, denum = swe.get_current_file_data(0)
        self.assertEqual(fname, 'sepl_18.se3')
        self.assertLessEqual(start, JD)
        self.assertGreaterEqual(end, JD)
        self.assertEqual(denum, 441)

    def test_environment_has_priority(self):
        # SE_EPHE_PATH (set in tests/__init__.py) is used instead of the
        # argument of set_ephe_path(); sefstars.txt is still found
        swe.close()
        swe.set_ephe_path('/nonexistent')
        self.assertEqual(swe.fixstar2('Aldebaran', JD)[1], 'Aldebaran,alTau')

    def test_jpl_file_missing(self):
        swe.set_jpl_file('de441.eph')
        with self.assertRaises(swe.Error) as cm:
            swe.calc_ut(JD, swe.SE_SUN, swe.SEFLG_JPLEPH)
        self.assertIn('de441.eph', str(cm.exception))

    def test_close(self):
        # the library works again after close()
        before = swe.calc_ut(JD, swe.SE_MOON)
        swe.close()
        self.assertEqual(swe.calc_ut(JD, swe.SE_MOON), before)


if __name__ == '__main__':
    unittest.main()

# vi: sw=4 ts=4 et
