# Sphinx configuration of the pyswisseph3 documentation.
# Build from the repository root, with the module built in place for the
# Python that runs Sphinx (needs sphinx and myst-parser):
#   python -m sphinx -b html docs build/docs
import os
import re
import sys

# the module swisseph3 built in place in the repository root
sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
import swisseph3

project = 'pyswisseph3'
author = 'Astrodienst AG'
copyright = '2026, Astrodienst AG'
release = swisseph3.__release__
version = release

# Docstrings are formatted by sphinx.ext.napoleon (sections Args, Returns,
# ...); they write lists with "- " and blank lines around them (see the
# style guide). With plain_docstrings = True they are shown as plain text,
# exactly as help() shows them.
plain_docstrings = False

# keep straight quotes in code such as b'P' (Sphinx would make them curly)
smartquotes = False

extensions = ['myst_parser', 'sphinx.ext.autodoc']
if not plain_docstrings:
    extensions.append('sphinx.ext.napoleon')
source_suffix = {'.md': 'markdown'}
# pyswisseph3.md: the whole documentation in one file, for reading on GitHub
exclude_patterns = ['_build', 'pyswisseph3.md']

# the docstrings use the Google style (Args, Returns, Raises, Example)
napoleon_google_docstring = True
napoleon_numpy_docstring = False

html_theme = 'alabaster'


def plain_docstring(app, what, name, obj, options, lines):
    # the whole docstring as a literal block
    if lines:
        text = lines[:]
        lines[:] = ['::', ''] + ['    ' + line for line in text]


def named_defaults(app, what, name, obj, options, signature, return_annotation):
    # show a numeric default by the constant names its docstring gives, e.g.
    # "Default: SEFLG_SWIEPH | SEFLG_SPEED (258)" turns flags=258 into
    # flags=SEFLG_SWIEPH|SEFLG_SPEED (help() keeps the number)
    if not signature or not getattr(obj, '__doc__', None):
        return None
    doc = ' '.join(obj.__doc__.split())

    def by_name(m):
        pat = (r'\b%s \([^)]*\): (?:(?!\b\w+ \([^)]*\): ).)*?Default: '
               r'([A-Z][A-Z0-9_]*(?: \| [A-Z][A-Z0-9_]*)*) \(%s\)'
               % (re.escape(m.group(1)), re.escape(m.group(2))))
        d = re.search(pat, doc)
        return m.group(1) + '=' + d.group(1).replace(' ', '') if d else m.group(0)
    return re.sub(r'\b(\w+)=(-?\d+)\b', by_name, signature), return_annotation


def setup(app):
    if plain_docstrings:
        app.connect('autodoc-process-docstring', plain_docstring)
    app.connect('autodoc-process-signature', named_defaults)
html_title = 'pyswisseph3 ' + release

# vi: set fenc=utf-8 ff=unix et sw=4 ts=4 sts=4 :
