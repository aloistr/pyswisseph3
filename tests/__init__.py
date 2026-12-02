#!/usr/bin/env python3
# -*- coding: utf-8 -*-

import os

# The tests use only the data compiled into the library (1200 - 2400 CE) and
# the star file tests/sefstars.txt. SE_EPHE_PATH must be set before swisseph3
# is imported: the import calls swe_set_ephe_path(NULL), which reads it.
os.environ['SE_EPHE_PATH'] = os.path.dirname(os.path.abspath(__file__))

# vi: sw=4 ts=4 et
