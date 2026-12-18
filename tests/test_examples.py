#!/usr/bin/env python3
# -*- coding: utf-8 -*-

import os
import subprocess
import sys
import unittest

import swisseph3

EXAMPLE = os.path.join(os.path.dirname(os.path.dirname(
    os.path.abspath(__file__))), 'examples', 'chart_basic.py')


class TestExamples(unittest.TestCase):
    """The chart example of the documentation ("Calculating a chart")."""

    @unittest.skipUnless(os.path.exists(EXAMPLE),
                         'examples/ is not in the source package')
    def test_chart_basic(self):
        # the Swiss Ephemeris birth chart; values as in the chart printed
        # by Astrodienst (https://www.astro.com/swisseph/swephchart_e.htm)
        # the child imports the same module as these tests (built in
        # place in the development tree, installed from a wheel elsewhere)
        env = dict(os.environ)
        env['PYTHONPATH'] = os.pathsep.join(
            [os.path.dirname(swisseph3.__file__)]
            + [p for p in [env.get('PYTHONPATH')] if p])
        out = subprocess.run([sys.executable, EXAMPLE], capture_output=True,
                             text=True, check=True, env=env).stdout.splitlines()
        self.assertEqual(len(out), 25)
        self.assertEqual(out[0], 'Sun         7 Lib 26\'31"')
        self.assertEqual(out[11], 'house  1   20 Cap 26\'09"')
        self.assertEqual(out[24], 'MC         20 Sco 22\'39"')


if __name__ == '__main__':
    unittest.main()

# vi: sw=4 ts=4 et
