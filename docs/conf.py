# Sphinx configuration of the pyswisseph3 documentation (draft).
# Build from the repository root, with the module built in place for the
# Python that runs Sphinx (needs sphinx and myst-parser):
#   python -m sphinx -b html docs build/docs
import os
import sys

# the module swisseph built in place in the repository root
sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
import swisseph

project = 'pyswisseph3'
author = 'Astrodienst AG'
copyright = '2026, Astrodienst AG'
release = swisseph.__release__
version = release

# Docstrings are shown as plain text, exactly as help() shows them. With
# plain_docstrings = False, sphinx.ext.napoleon formats the sections (Args,
# Returns, ...); the docstrings then need blank lines before nested lists
# (e.g. the elements of tret and attr), or docutils reports about 130
# warnings and some lists render badly.
plain_docstrings = True

extensions = ['myst_parser', 'sphinx.ext.autodoc']
if not plain_docstrings:
    extensions.append('sphinx.ext.napoleon')
source_suffix = {'.md': 'markdown'}
exclude_patterns = ['_build']

# the docstrings use the Google style (Args, Returns, Raises, Example)
napoleon_google_docstring = True
napoleon_numpy_docstring = False

html_theme = 'alabaster'


def plain_docstring(app, what, name, obj, options, lines):
    # the whole docstring as a literal block
    if lines:
        text = lines[:]
        lines[:] = ['::', ''] + ['    ' + line for line in text]


def setup(app):
    if plain_docstrings:
        app.connect('autodoc-process-docstring', plain_docstring)
html_title = 'pyswisseph3 ' + release

# vi: set fenc=utf-8 ff=unix et sw=4 ts=4 sts=4 :
