#!/usr/bin/env python3
# -*- coding: utf-8 -*-

import os

# The tests use only the data compiled into the library: the planets of
# 1200 - 2400 CE and, since Swiss Ephemeris 3.02, the fixed stars of
# sefstars.txt; the folder tests/ has no ephemeris file, so no file in the
# ephemeris path replaces the built-in data. SE_EPHE_PATH must be set before
# swisseph3 is imported: the import calls swe_set_ephe_path(NULL), which reads it.
os.environ['SE_EPHE_PATH'] = os.path.dirname(os.path.abspath(__file__))

# vi: sw=4 ts=4 et
