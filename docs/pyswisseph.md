# Differences from pyswisseph and pysweph

A program written for pyswisseph or pysweph uses pyswisseph3 when its
import line

```python
import swisseph as swe
```

is changed to

```python
import swisseph3 as swe
```

pyswisseph and pysweph install a module called `swisseph`, so they can stay
installed beside pyswisseph3. The other differences:

- **Module name**: `import swisseph3 as swe` instead of
  `import swisseph as swe`. The error class is `swisseph3.Error`.
- **House cusps** follow the C library: `cusps` has 13 values, `cusps[0]`
  is unused and house n is `cusps[n]` (37 values for Gauquelin sectors).
  pyswisseph returned 12 values with house 1 in `cusps[0]` (see {doc}`cusps`).
- **Within the polar circle**, the house functions return Porphyry houses
  with a warning in `serr`; pyswisseph raised `swisseph.Error`.
- **Warnings** are in the attribute `serr` of the result. pysweph returned
  them as an additional tuple element of `calc`, `calc_ut`, `calc_pctr` and
  `deltat_ex`; in pyswisseph3 `xx, retflags = swe.calc_ut(...)` works as in
  pyswisseph. To get the warning, keep the result in a variable (see also
  {doc}`errors`):

  ```python
  res = swe.calc_ut(jd, swe.SE_SUN)
  xx, retflags = res
  print(res.serr)                          # "" if there is no warning
  dt = swe.deltat_ex(jd, swe.SEFLG_SWIEPH)
  print(dt, dt.serr)                       # a float with the same attribute
  ```
- **Constants** have the names of the C library (`SE_SUN`, `SEFLG_SPEED`,
  `SE_GREG_CAL`); the pyswisseph names (`SUN`, `FLG_SPEED`, `GREG_CAL`)
  remain available.
- **Moshier ephemeris** is removed in Swiss Ephemeris 3. `SEFLG_MOSEPH`
  still exists for old programs, but equals `SEFLG_SWIEPH`;
  `TIDAL_MOSEPH`, `FNAME_DFT2` and `SIMULATE_VICTORVB` are gone.
- `vis_limit_mag()` returns its result code as an int (pyswisseph: float).
- **Invalid body arguments** give a clear error: a body number outside the
  range of a C int raises `OverflowError`, a star name that cannot be
  encoded in UTF-8 raises `UnicodeEncodeError`; pyswisseph raised
  `SystemError`.
- Bugs of pyswisseph are fixed, among them: `mooncross_node_ut()` returned
  Terrestrial Time instead of Universal Time; `lun_eclipse_when_loc()`
  returned wrong values in `attr[11]` to `attr[19]`;
  `lun_occult_when_loc()` limited `attr[0]` and `attr[2]` to 1; `d2l()`
  was wrong for negative numbers; `houses()` with `b'g'` returned only 13
  of the Gauquelin values; `vis_limit_mag()` changed the string passed to
  it; `rise_trans()` and `rise_trans_true_hor()` of a fixed star with a
  twilight bit (e.g. `SE_BIT_CIVIL_TWILIGHT`) gave the time for the Sun's
  twilight horizon instead of the star's rising or setting.
- Versions: `swe.__release__` is the version of pyswisseph3,
  `swe.version` the version of the Swiss Ephemeris library. Since 3.1.1 the
  version of pyswisseph3 is that of the Swiss Ephemeris it contains:
  pyswisseph3 3.2.0 (3.02.00) contains Swiss Ephemeris 3.02.00. A release of
  the binding alone takes its own patch number: pyswisseph3 3.2.1 contains
  Swiss Ephemeris 3.02.00 as well.

## Further reading

The Swiss Ephemeris 3 documentation explains the astronomical background,
e.g. ayanamshas, house systems and Delta T:
<https://www.astro.com/swisseph/doc/swisseph3.htm>

The programmer's manual describes every function of the C library, which
pyswisseph3 makes available in Python: <https://www.astro.com/swisseph/doc/swephprg3.htm>

## Questions and bug reports

On the Swiss Ephemeris mailing list: <https://groups.io/g/swisseph>

## Credits

Author: Alois Treindl, Astrodienst AG.

Based on pyswisseph version 2.10.03.2 by Stanislas Marquis,
<https://github.com/astrorigin/pyswisseph>
