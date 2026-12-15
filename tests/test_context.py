#!/usr/bin/env python3
# -*- coding: utf-8 -*-

import threading
import unittest

import swisseph3 as swe

from tests.helpers import SweTestCase

JD = swe.julday(2026, 12, 15, 12.0)


class TestContext(SweTestCase):
    """swisseph3.Context: a state of its own, swe_ctx_X()."""

    def test_same_results_as_module(self):
        ctx = swe.Context()
        self.assertEqual(ctx.calc_ut(JD, swe.SE_MOON), swe.calc_ut(JD, swe.SE_MOON))
        self.assertEqual(ctx.calc(JD, swe.SE_MARS), swe.calc(JD, swe.SE_MARS))
        self.assertEqual(ctx.houses_ex(JD, 47.37, 8.55, b'P'),
                         swe.houses_ex(JD, 47.37, 8.55, b'P'))
        self.assertIsInstance(ctx.calc_ut(JD, swe.SE_SUN), swe.Result)

    def test_contexts_are_independent(self):
        a, b = swe.Context(), swe.Context()
        a.set_sid_mode(swe.SE_SIDM_LAHIRI)
        b.set_sid_mode(swe.SE_SIDM_RAMAN)
        swe.set_sid_mode(swe.SE_SIDM_FAGAN_BRADLEY)
        self.assertNotEqual(a.get_ayanamsa_ut(JD), b.get_ayanamsa_ut(JD))
        swe.set_sid_mode(swe.SE_SIDM_LAHIRI)
        self.assertEqual(a.get_ayanamsa_ut(JD), swe.get_ayanamsa_ut(JD))
        swe.set_sid_mode(swe.SE_SIDM_RAMAN)
        self.assertEqual(b.get_ayanamsa_ut(JD), swe.get_ayanamsa_ut(JD))

    def test_settings_in_other_thread(self):
        # module settings apply only in the calling thread, a context's
        # settings in every thread
        ctx = swe.Context()
        ctx.set_sid_mode(swe.SE_SIDM_LAHIRI)
        swe.set_sid_mode(swe.SE_SIDM_LAHIRI)
        here = ctx.get_ayanamsa_ut(JD)
        res = {}

        def work():
            res['ctx'] = ctx.get_ayanamsa_ut(JD)
            res['module'] = swe.get_ayanamsa_ut(JD)
        t = threading.Thread(target=work)
        t.start()
        t.join()
        self.assertEqual(res['ctx'], here)
        self.assertNotEqual(res['module'], here)

    def test_topocentric(self):
        ctx = swe.Context()
        ctx.set_topo(8.55, 47.37, 400)
        swe.set_topo(8.55, 47.37, 400)
        flags = swe.SEFLG_SPEED | swe.SEFLG_TOPOCTR
        self.assertEqual(ctx.calc_ut(JD, swe.SE_MOON, flags),
                         swe.calc_ut(JD, swe.SE_MOON, flags))

    def test_error_and_close(self):
        ctx = swe.Context()
        # the tests have no ephemeris files: the built-in data cover 1200 - 2400
        with self.assertRaises(swe.Error) as cm:
            ctx.calc_ut(swe.julday(1000, 1, 1), swe.SE_SUN)
        self.assertTrue(str(cm.exception).startswith('swisseph3.calc_ut:'))
        ctx.close()
        ctx.set_ephe_path()
        self.assertEqual(ctx.calc_ut(JD, swe.SE_SUN), swe.calc_ut(JD, swe.SE_SUN))

    def test_methods(self):
        # every module function that uses the state of the library is a
        # method with the same signature; the 27 others are not (they have
        # no context version in Swiss Ephemeris 3, swephprg3 20.2)
        import inspect
        methods = [m for m in dir(swe.Context) if not m.startswith('_')]
        self.assertEqual(len(methods), 73)
        for m in methods:
            with self.subTest(method=m):
                mod = inspect.signature(getattr(swe, m))
                meth = inspect.signature(getattr(swe.Context(), m))
                self.assertEqual(meth, mod)
        for f in ('julday', 'revjul', 'degnorm', 'cotrans', 'house_name',
                  'get_ayanamsa_name', 'utc_time_zone', 'get_library_path'):
            self.assertFalse(hasattr(swe.Context, f), f)

    def test_arguments(self):
        with self.assertRaises(TypeError):
            swe.Context(1)
        with self.assertRaises(TypeError):
            swe.Context().calc_ut(JD)


if __name__ == '__main__':
    unittest.main()

# vi: sw=4 ts=4 et
