# Sphinx configuration of the pyswisseph3 documentation, published on
# https://www.astro.com/swisseph/bindings/python/ (tools/build-docs.sh).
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

# version and tag in the bar of every page (docs/_templates/layout.html);
# tools/build-docs.sh sets PYSWE3_DOCS_TAG to the release tag, e.g.
# "v3.02.00", or to a note for a preview of an unreleased state
tag = os.environ.get('PYSWE3_DOCS_TAG', 'not released')
html_context = {'se3_bar': '%s (%s)' % (release, tag)}
templates_path = ['_templates']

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
exclude_patterns = ['_build']

# {{ release }} and {{ se_version }} in the pages
myst_enable_extensions = ['substitution']
myst_substitutions = {'release': release, 'se_version': swisseph3.version}

# web pages end in .htm (Astrodienst); the top address shows index.htm
html_file_suffix = '.htm'
html_link_suffix = '.htm'
# no copies of the page sources on the web site
html_copy_source = False
html_show_sourcelink = False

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


def c_function(app, what, name, obj, options, lines):
    # every module function calls the C function swe_ + its name (checked
    # for all 100 against swephexp.h); name it at the end of the docstring
    if what == 'function' and name.startswith('swisseph3.'):
        lines.extend(['', 'C function: ``swe_%s()``' % name.split('.')[-1]])


def setup(app):
    if plain_docstrings:
        app.connect('autodoc-process-docstring', plain_docstring)
    app.connect('autodoc-process-docstring', c_function)
    app.connect('autodoc-process-signature', named_defaults)
html_title = 'Python binding for Swiss Ephemeris 3 - pyswisseph3 ' + release
html_short_title = 'pyswisseph3 (Python)'

# vi: set fenc=utf-8 ff=unix et sw=4 ts=4 sts=4 :
