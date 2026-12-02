#!/usr/bin/env python3
# -*- coding: utf-8 -*-

import math
import unittest

import swisseph3 as swe

# Tolerance for comparisons with the values of setest (tests/setest_values.py):
# 3e-8 is 0.1 milliarcsecond in degrees, the tolerance of setest for angles.
# The module calls the same library, so the values agree much better; larger
# values (Julian days) are compared relative to their size.
ABS_TOL = 3e-8
REL_TOL = 1e-12


class SweTestCase(unittest.TestCase):
    """unittest.TestCase with a comparison of numbers and tuples of numbers,
    and the library settings restored after each test."""

    def tearDown(self):
        swe.set_sid_mode(swe.SE_SIDM_FAGAN_BRADLEY, 0, 0)
        swe.set_tid_acc(swe.SE_TIDAL_AUTOMATIC)
        swe.set_delta_t_userdef(swe.SE_DELTAT_AUTOMATIC)
        swe.set_lapse_rate(0.0065)
        swe.set_topo(0, 0, 0)

    def assertClose(self, actual, expected, msg=None):
        """Compare numbers, or sequences of numbers of the same length."""
        if isinstance(expected, (tuple, list)):
            self.assertEqual(len(actual), len(expected), msg)
            for i, (a, e) in enumerate(zip(actual, expected)):
                self.assertClose(a, e, '%s[%d]' % (msg or '', i))
            return
        if not math.isclose(actual, expected, rel_tol=REL_TOL, abs_tol=ABS_TOL):
            self.fail('%s: %r != %r (difference %.3g)'
                      % (msg or 'value', actual, expected, actual - expected))


def hsys(ihsy):
    """House system as bytes, from the character code in setest_values."""
    return bytes([ihsy])

# vi: sw=4 ts=4 et
