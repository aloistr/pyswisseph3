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

```python
import swisseph as swe
```

The module is called `swisseph`, as in pyswisseph and pysweph. Uninstall those packages first, so that only one `swisseph` module is installed:

```
pip uninstall pyswisseph pysweph
```

Constants have the names of the Swiss Ephemeris C library, as in the Swiss Ephemeris manual, e.g. `swe.SE_SUN`, `swe.SEFLG_SPEED`, `swe.SE_GREG_CAL`. The shorter names of pyswisseph (`swe.SUN`, `swe.FLG_SPEED`, `swe.GREG_CAL`) remain available for compatibility.

## License

pyswisseph3 will be released under the same dual license as Swiss Ephemeris: the GNU Affero General Public License (AGPL), or the Astrodienst commercial license.

## Credits

Based on pyswisseph by Stanislas Marquis, https://github.com/astrorigin/pyswisseph

With changes from pysweph by sailorfe, https://github.com/sailorfe/pysweph
