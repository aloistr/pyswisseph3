#!/usr/bin/env python3
# -*- coding: utf-8 -*-

import os

# Ephemeris files of the SE3 sources (libswe/ephe), e.g. sefstars.txt for
# the fixed star tests. swe_set_ephe_path() gives SE_EPHE_PATH priority.
os.environ.setdefault('SE_EPHE_PATH',
    os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))),
        'libswe', 'ephe'))

# vi: sw=4 ts=4 et
