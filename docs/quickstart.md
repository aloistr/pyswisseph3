# Quickstart

## Installation

pyswisseph3 is installed from PyPI with:

```
pip install pyswisseph3
```

pyswisseph3 needs Python 3.9 or newer.

The module is called `swisseph3`. pyswisseph and pysweph install a
module called `swisseph`, so they can stay installed beside pyswisseph3.
A program written for them uses pyswisseph3 when its import line

```python
import swisseph as swe
```

is changed to

```python
import swisseph3 as swe
```

The other differences are listed below, in "Differences from pyswisseph
and pysweph".

The Swiss Ephemeris 3 library is compiled into the module; no separate
library has to be installed.

## A first calculation

```python
import swisseph3 as swe

jd = swe.julday(2026, 11, 29, 12.0)                # Julian day, Universal Time
xx, retflags = swe.calc_ut(jd, swe.SE_SUN)         # position of the Sun
longitude, latitude, distance = xx[0], xx[1], xx[2]

cusps, ascmc = swe.houses(jd, 47.37, 8.55, b'P')   # Placidus houses, Zurich
house1 = cusps[1]                                  # cusp of house 1
midheaven = ascmc[swe.SE_MC]
```

Every function is described in its docstring, e.g. `help(swe.calc_ut)`,
and in the [API reference](api.md).

## A complete example: a natal chart

The program `examples/chart_example.py` computes a natal chart: the
positions of the Sun, Moon, planets, mean lunar node and Chiron, the
Placidus houses and the aspects between the bodies. Date and time are
given in UTC (Universal Time), the place by its geographic coordinates in
degrees and minutes:

```
python3 chart_example.py 1997-09-30 14:00 47n20 8e35 "Zollikon, Switzerland"
```

All arguments are optional, but they must be given in this order; a
missing one takes the value of the built-in example. `-h` lists them:

```
python3 chart_example.py -h
```

Without arguments it computes the Swiss Ephemeris birth chart, the moment
the first CDROM of the Swiss Ephemeris was burnt for a licensed customer
(<https://www.astro.com/swisseph/swephchart_e.htm>). The output begins
with:

```
Swiss Ephemeris birth chart
Birth: 1997-09-30 14:00:00 UTC  JD(UT) = 2450722.083333
Place: Zollikon, Switzerland, 47n20 8e35

Planets:
  Sun           7°26'31" Lib
  Moon         25°18'38" Vir
  ...
```

The program:

```{literalinclude} ../examples/chart_example.py
:language: python
```

## Ephemeris files

The ephemeris data of the planets, the Moon and the asteroids Ceres,
Pallas, Juno, Vesta, Chiron and Pholus for the years 1200 to 2400 is
compiled into the library: for this period no files are needed. Other
years need ephemeris files of 600 years each, e.g. `sepl_06.se3` for 600 CE
to 1199 CE (table of all files in the Swiss Ephemeris 3 documentation:
<https://www.astro.com/swisseph/doc/swisseph3.htm#the-swiss-ephemeris-compression-of-jpl-de441>).
Files are also needed for other asteroids and for the JPL ephemeris.
The fixed stars of `sefstars.txt` and the fictitious bodies of `seorbel.txt`
are built into the library since Swiss Ephemeris 3.02; a file of that name
in the ephemeris path has priority over the built-in data. Without the
needed files, the functions raise `swisseph3.Error`, e.g.
"SwissEph file 'sepl_06.se3' not found".

Tell Swiss Ephemeris where the files are, before any other calculation:

```python
swe.set_ephe_path('/path/to/ephe')
```

Several directories can be given, separated by `:` or `;` (Linux, macOS)
or by `;` (Windows). Asteroid files are looked for first in the subdirectories
`ast0`, `ast1`, ... of these directories (asteroids 0 to 999 in `ast0`,
1000 to 1999 in `ast1`, etc.), then in the directories themselves. If the
environment variable `SE_EPHE_PATH` is set, it is used instead of the path
given.

Without `set_ephe_path()`, or with `set_ephe_path(None)`, the files are
looked for in the path built into the library: the current directory,
`/home/ephe` and the subdirectory `ephe` (Linux, macOS), or `\sweph\ephe`
on the current drive (Windows).

Where to get the files:

- The 51 files of Swiss Ephemeris 3 for the planets, the Moon and the main
  asteroids (`sepl_*.se3` and `seplm*.se3`, 13000 BCE to 17000 CE): in the
  folder `ephe` of the Swiss Ephemeris 3 repository,
  <https://github.com/aloistr/swisseph3/tree/main/ephe>, or on
  <https://ephe.scryr.io/ephe/>, a web space provided by Phillip McCabe.
  They go directly into a directory of the ephemeris path.
- Asteroid files (`*.se1`, the same as for Swiss Ephemeris 2): on
  <https://ephe.scryr.io/ephe/>.
- JPL files: `de441.eph` directly from JPL,
  <https://ssd.jpl.nasa.gov/ftp/eph/planets/Linux/de441/linux_m13000p17000.441>,
  renamed to `de441.eph` after the download; other JPL files on
  <https://ephe.scryr.io/jpl/>.
- All of these files are also in the public Dropbox area of Alois Treindl
  (folders `ephe`, `all_ast` and `jpl binary files`):
  <https://www.dropbox.com/scl/fo/y3naz62gy6f6qfrhquu7u/h?rlkey=ejltdhb262zglm7eo6yfj2940&dl=0>

Details, e.g. checksums and further JPL files, are in the README of Swiss
Ephemeris 3: <https://github.com/aloistr/swisseph3#download-location-of-files>

## Warnings and errors

A fatal error raises `swisseph3.Error`. Warnings of the C library, e.g.
about a fallback, are returned in the attribute `serr` of the result,
which otherwise behaves like a plain tuple or float:

```python
res = swe.houses(jd, 70.0, 20.0, b'P')   # Placidus is impossible at 70 north
cusps, ascmc = res                       # Porphyry houses instead
print(res.serr)                          # within polar circle, switched to Porphyry
```

`serr` is `""` if there is no warning.

## Several settings and threads: contexts

Settings such as `set_ephe_path()`, `set_topo()` and `set_sid_mode()` are
kept per thread (since Swiss Ephemeris 3.00.01): a setting made in one
thread does not apply in another thread, e.g. in a thread pool or in the
worker threads of a web server. There the functions use the default
settings, e.g. the sidereal mode Fagan/Bradley.

A `swisseph3.Context` has settings, open files and saved positions of its
own (Swiss Ephemeris 3.01.00 and later, programmer's manual chapter 20). Its
methods are the module functions that use these settings, with the same
arguments, results and errors; they use the settings of the context in
whatever thread they are called:

```python
lahiri = swe.Context()
lahiri.set_sid_mode(swe.SE_SIDM_LAHIRI)
raman = swe.Context()
raman.set_sid_mode(swe.SE_SIDM_RAMAN)
xx, retflags = lahiri.calc_ut(jd, swe.SE_MOON, swe.SEFLG_SIDEREAL)
cusps, ascmc = raman.houses_ex(jd, 47.37, 8.55, b'P', swe.SEFLG_SIDEREAL)
```

Contexts are independent of each other and of the module functions. The
functions that use no settings (`julday()`, `revjul()`, `degnorm()`,
`cotrans()` and the like) exist only as module functions. A context must not
be used by two threads at the same time. Its files are closed and its memory
is freed when the object is deleted.

## Differences from pyswisseph and pysweph

- **Module name**: `import swisseph3 as swe` instead of
  `import swisseph as swe`. The error class is `swisseph3.Error`.
- **House cusps** follow the C library: `cusps` has 13 values, `cusps[0]`
  is unused and house n is `cusps[n]` (37 values for Gauquelin sectors).
  pyswisseph returned 12 values with house 1 in `cusps[0]`.
- **Within the polar circle**, the house functions return Porphyry houses
  with a warning in `serr`; pyswisseph raised `swisseph.Error`.
- **Warnings** are in the attribute `serr` of the result. pysweph returned
  them as an additional tuple element of `calc`, `calc_ut`, `calc_pctr` and
  `deltat_ex`; in pyswisseph3 `xx, retflags = swe.calc_ut(...)` works as in
  pyswisseph. To get the warning, keep the result in a variable (see also
  "Warnings and errors" above):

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
  pyswisseph3 3.2.0 (3.02.00) contains Swiss Ephemeris 3.02.00.

## Further reading

The Swiss Ephemeris 3 documentation explains the astronomical background,
e.g. ayanamshas, house systems and Delta T:
<https://www.astro.com/swisseph/doc/swisseph3.htm>

The programmer's manual describes every function of the C library, which
pyswisseph3 makes available in Python; the chapters of the API reference
follow it: <https://www.astro.com/swisseph/doc/swephprg3.htm>

## Questions and bug reports

On the Swiss Ephemeris mailing list: <https://groups.io/g/swisseph>

## Credits

Author: Alois Treindl, Astrodienst AG.

Based on pyswisseph version 2.10.03.2 by Stanislas Marquis,
<https://github.com/astrorigin/pyswisseph>
