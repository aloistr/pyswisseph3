# Calculating a chart

A chart needs three steps: the birth time as a Julian day, the positions
of the planets, and the houses. The program below computes the Swiss
Ephemeris birth chart (30 September 1997, 14:00 Universal Time, Zollikon,
Switzerland): the planets geocentric and tropical, which is the default, and
the Placidus houses. It needs no data files. The tests of pyswisseph3 run
it and check its output.

```{literalinclude} ../examples/chart_basic.py
:language: python
:lines: 10-
```

Output:

```
Sun         7 Lib 26'31"
Moon       25 Vir 18'38"
...
mean Node  18 Vir 37'12" R
house  1   20 Cap 26'09"
...
house 12   29 Sag 17'53"
Ascendant  20 Cap 26'09"
MC         20 Sco 22'39"
```

The steps:

- `julday()` turns a date and a time in Universal Time into a Julian day.
  A local time is converted to UT first (e.g. 16:00 in Zurich in summer =
  14:00 UT); see {doc}`dates`.
- `calc_ut()` returns the position `xx` (longitude, latitude, distance and
  their speeds) and the flags used. Without flags it computes geocentric,
  tropical, apparent positions with speed. A negative speed in longitude
  (`xx[3]`) means retrograde.
- `houses()` returns the house cusps and the angles. **`cusps[1]` is house 1**,
  up to `cusps[12]`; `cusps[0]` is not used (see {doc}`cusps`).
  `ascmc[SE_ASC]` is the Ascendant, `ascmc[SE_MC]` the Midheaven. The house
  system is a byte: `b'P'` Placidus, `b'K'` Koch, `b'E'` equal, `b'W'`
  whole sign; the list is in the docstring of `houses()`.
- `split_deg()` splits a longitude into sign, degrees, minutes and seconds.

Bodies are given by the constants `SE_SUN` to `SE_PLUTO`, `SE_MEAN_NODE`,
`SE_TRUE_NODE`, `SE_MEAN_APOG` (Lilith) and the asteroids of
{doc}`asteroids`. Constants have the names of the C library; the shorter
names of pyswisseph (`SUN`, `FLG_SPEED`) remain available.

## The functions of a chart

```{eval-rst}
.. autofunction:: swisseph3.julday

.. autofunction:: swisseph3.revjul

.. autofunction:: swisseph3.calc_ut

.. autofunction:: swisseph3.houses

.. autofunction:: swisseph3.houses_ex

.. autofunction:: swisseph3.get_planet_name

.. autofunction:: swisseph3.split_deg

.. autofunction:: swisseph3.set_ephe_path

.. autofunction:: swisseph3.close
```
