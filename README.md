# pyswisseph3

Official Python wrapper for Swiss Ephemeris 3 (SE3), maintained by Astrodienst AG.

**Status:** in preparation. There is no release yet, and the package is not yet on PyPI.

## About

pyswisseph3 gives Python programs access to the Swiss Ephemeris 3 C library.

- The SE3 C library will be included as a git submodule, pinned to an SE3 release tag.
- The C API of SE3 is the same as that of Swiss Ephemeris 2.x, except that the Moshier ephemeris has been removed.
- Ephemeris data for the years 1200 to 2400 is compiled into the library, so no ephemeris files need to be installed for that period.
- The Python functions follow the C API, for example in the indexing of house cusps.

## Usage

```
pip install pyswisseph3
```

pyswisseph3 needs Python 3.9 or newer.

```python
import swisseph3 as swe
```

The module is called `swisseph3`. pyswisseph and pysweph install a module called `swisseph`, so they can stay installed beside pyswisseph3. A program written for them uses pyswisseph3 when its import line is changed from `import swisseph as swe` to `import swisseph3 as swe`; the other differences are listed in the quickstart of the documentation.

Constants have the names of the Swiss Ephemeris C library, as in the Swiss Ephemeris manual, e.g. `swe.SE_SUN`, `swe.SEFLG_SPEED`, `swe.SE_GREG_CAL`. The shorter names of pyswisseph (`swe.SUN`, `swe.FLG_SPEED`, `swe.GREG_CAL`) remain available for compatibility.

## License

pyswisseph3 will be released under the same dual license as Swiss Ephemeris: the GNU Affero General Public License (AGPL), or the Astrodienst commercial license.

## Credits

Based on pyswisseph version 2.10.03.2 by Stanislas Marquis, https://github.com/astrorigin/pyswisseph
