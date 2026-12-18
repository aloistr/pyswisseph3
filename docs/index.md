# Python binding for Swiss Ephemeris 3

pyswisseph3 is the Python binding for Swiss Ephemeris 3, maintained by
Astrodienst AG. The module is called `swisseph3`:

```
pip install pyswisseph3
```

```python
import swisseph3 as swe

# Julian day of 30 Sep 1997, 14:00 UT
jd = swe.julday(1997, 9, 30, 14.0)
# the Sun: geocentric, tropical
xx, retflags = swe.calc_ut(jd, swe.SE_SUN)
print(xx[0])        # longitude 187.44...
```

An ordinary chart needs no data files: the ephemeris of the planets, the
Moon and six asteroids for the years 1200 to 2400 is built into the
library, and so are the fixed stars. pyswisseph3 needs Python 3.9 or newer;
ready-built packages for Linux, Windows and macOS are on PyPI.

Version {{ release }}, with Swiss Ephemeris {{ se_version }}. Every function
calls the C function of the same name, `swe_` + name (e.g. `calc_ut()` calls
`swe_calc_ut()`), described in the programmer's manual
<https://www.astro.com/swisseph/doc/swephprg3.htm>.

## Calculating a chart

{doc}`chart`: a complete, tested example (Julian day, the planets,
houses) and the functions it uses.

## Asteroids

{doc}`asteroids`: Chiron, Pholus, Ceres, Pallas, Juno and Vesta, built into
the library.

## More

- {doc}`cusps`: `cusps[1]` is house 1
- {doc}`dates`: Universal Time, Terrestrial Time, calendars
- {doc}`files`: when files are needed and where to get them
- {doc}`contexts`: settings in several threads, `swisseph3.Context`
- {doc}`errors`: `swisseph3.Error` and the attribute `serr`
- {doc}`pyswisseph`: for programs written for pyswisseph or pysweph

## Other functions

{doc}`other`: all other functions on one page, by subject: numbered
asteroids, sidereal zodiac, more house functions, crossings, time and
Delta T, settings, conversions; last the astronomical functions (fixed
stars, eclipses, rising and setting, heliacal events, orbits).

```{toctree}
:hidden:

chart
asteroids
cusps
dates
files
contexts
errors
pyswisseph
other
```

Questions and bug reports: on the Swiss Ephemeris mailing list,
<https://groups.io/g/swisseph>. The source code is on GitHub,
<https://github.com/aloistr/pyswisseph3>; the package on PyPI,
<https://pypi.org/project/pyswisseph3/>.
