#!/usr/bin/env python3
# -*- coding: utf-8 -*-

# Copyright (C) 2026 Astrodienst AG, Switzerland.  All rights reserved.
#
# This file is part of pyswisseph3, the Python extension to Swiss Ephemeris,
# maintained by Astrodienst AG.
#
# License: Swiss Ephemeris dual license, either the GNU Affero General Public
# License (AGPL) or the Swiss Ephemeris Professional License; see the file
# LICENSE for the conditions. Distributed with NO WARRANTY OF ANY KIND.
#
# Based on pyswisseph by Stanislas Marquis,
# https://github.com/astrorigin/pyswisseph
# Copyright (c) 2007-2023 Stanislas Marquis

# Build of the extension module "swisseph3". The metadata is in pyproject.toml.
# The SE3 C library is compiled into the module from the sources in libswe/
# (the SE3 repository); a system libswe of Swiss Ephemeris 2.x is never used.

import re
import sys
from setuptools import setup, Extension

# The package version is defined once, in pyswisseph3.c (PYSWE3_RELEASE),
# so that it always equals swisseph3.__release__
with open('pyswisseph3.c') as f:
    version = re.search(r'#define PYSWE3_RELEASE\s+"([^"]+)"', f.read()).group(1)

# SE3 library sources, as SWEOBJ in the SE3 makefile;
# sepl_18.c and sepl_12.c hold the compiled-in planetary ephemeris 1200-2400
swe_sources = [
    'libswe/swecl.c',
    'libswe/swedate.c',
    'libswe/swehel.c',
    'libswe/swehouse.c',
    'libswe/swejpl.c',
    'libswe/swemmoon.c',
    'libswe/swemplan.c',
    'libswe/sweph.c',
    'libswe/swephlib.c',
    'libswe/swecross.c',
    'libswe/swefixstar.c',
    'libswe/swesid.c',
    'libswe/swefile.c',
    'libswe/sweapp.c',
    'libswe/sepl_18.c',
    'libswe/sepl_12.c',
    'libswe/sefstars_dat.c',
    'libswe/seorbel_dat.c',
]

# SE3 headers: a change in one of them rebuilds the module
swe_depends = [
    'libswe/swedll.h',
    'libswe/swehouse.h',
    'libswe/swejpl.h',
    'libswe/swenut2000a.h',
    'libswe/sweodef.h',
    'libswe/sweph.h',
    'libswe/swephexp.h',
    'libswe/swephlib.h',
]

# Compiler flags per platform
cflags = []
if sys.platform == 'win32':  # Windows, 32 and 64 bit
    cflags.append('-D_CRT_SECURE_NO_WARNINGS')
elif sys.platform == 'darwin':  # macOS
    cflags.append('-Wno-error=unused-command-line-argument-hard-error-in-future')

swemodule = Extension(
    'swisseph3',
    sources=['pyswisseph3.c'] + swe_sources,
    depends=swe_depends,
    include_dirs=['libswe'],
    extra_compile_args=cflags,
)

setup(version=version, ext_modules=[swemodule])

# vi: set fenc=utf-8 ff=unix et sw=4 ts=4 sts=4 :
