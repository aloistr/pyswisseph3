# pyswisseph3

Official Python wrapper for Swiss Ephemeris 3 (SE3), maintained by Astrodienst AG.

## About

pyswisseph3 gives Python programs access to the Swiss Ephemeris 3 C library.

- The SE3 C library is compiled into the module. In this repository it is the git submodule `libswe` (https://github.com/aloistr/swisseph3); the source package on PyPI contains its C sources.
- The C API of SE3 is the same as that of Swiss Ephemeris 2.x, except that the Moshier ephemeris has been removed.
- Ephemeris data for the years 1200 to 2400 is compiled into the library, so no ephemeris files need to be installed for that period.
- The Python functions follow the C API, for example in the indexing of house cusps.

## Usage

```
pip install pyswisseph3
```

pyswisseph3 needs Python 3.9 or newer. PyPI has ready-built packages for Linux, Windows and macOS, so no C compiler is needed.

```python
import swisseph3 as swe
```

The module is called `swisseph3`. pyswisseph and pysweph install a module called `swisseph`, so they can stay installed beside pyswisseph3. A program written for them uses pyswisseph3 when its import line is changed from `import swisseph as swe` to `import swisseph3 as swe`; the other differences are listed in the quickstart of the documentation.

Constants have the names of the Swiss Ephemeris C library, as in the Swiss Ephemeris manual, e.g. `swe.SE_SUN`, `swe.SEFLG_SPEED`, `swe.SE_GREG_CAL`. The shorter names of pyswisseph (`swe.SUN`, `swe.FLG_SPEED`, `swe.GREG_CAL`) remain available for compatibility.

Settings such as `swe.set_sid_mode()` apply only in the thread that makes them. `swe.Context()` gives a state of its own with its own settings, valid in every thread; its methods are the module functions that use the settings (see the quickstart, "Several settings and threads: contexts").

## Documentation

- On astro.com, as a web page and as PDF: https://www.astro.com/swisseph/doc/pyswisseph3.htm and https://www.astro.com/swisseph/doc/pyswisseph3.pdf
- In this repository, in one file: https://github.com/aloistr/pyswisseph3/blob/main/docs/pyswisseph3.md
- In Python, for each function: `help(swe.calc_ut)`

The quickstart in the documentation lists the differences from pyswisseph and pysweph, among them the indexing of house cusps.

## Questions and bug reports

On the Swiss Ephemeris mailing list: https://groups.io/g/swisseph

## License

pyswisseph3 is released under the same dual license as Swiss Ephemeris: the GNU Affero General Public License (AGPL), or the Swiss Ephemeris Professional License of Astrodienst. See the file LICENSE.

## Credits

Author: Alois Treindl, Astrodienst AG.

Based on pyswisseph version 2.10.03.2 by Stanislas Marquis, https://github.com/astrorigin/pyswisseph
