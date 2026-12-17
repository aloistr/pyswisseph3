# pyswisseph3

Python extension to Swiss Ephemeris 3, maintained by Astrodienst AG.

Version 3.02.00 (on PyPI: 3.2.0), with Swiss Ephemeris 3.02.00.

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
and in the [API reference](#api-reference).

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

```python
#!/usr/bin/env python3
"""
Minimal natal chart calculation with pyswisseph3 (Python binding of Swiss
Ephemeris 3). It uses the constant names of the C library (SE_SUN,
SEFLG_SPEED, ...), which only pyswisseph3 has, and the house cusps in C
indexing (cusps[1] is house 1), so it needs pyswisseph3, not pyswisseph or
pysweph.

  pip install pyswisseph3
  python3 chart_example.py [date [time [lat [lon [place]]]]]

  date  YYYY-MM-DD (Gregorian calendar)
  time  HH:MM or HH:MM:SS in UTC (no time zones)
  lat   geographic latitude, degrees and minutes: 47n20 (s for south)
  lon   geographic longitude, degrees and minutes: 8e35 (w for west)
        (decimal degrees also work, north and east positive: 47.3333)
  place name of the place, only for the output; in quotes if it has spaces
        (default: Zollikon, Switzerland with the default coordinates,
        else none)

Missing arguments are taken from the built-in example, the Swiss Ephemeris
birth chart: 30 Sept 1997, 16:00 local time = 14:00 UTC, Zollikon,
Switzerland (47n20, 8e35), https://www.astro.com/swisseph/swephchart_e.htm
  python3 chart_example.py 1997-09-30 14:00 47n20 8e35 "Zollikon, Switzerland"

When an astronomical telescope is built, the moment of 'first light' is
celebrated. For the Swiss Ephemeris, we use the 'first laser light', the
burning of the first CDROM for a licensed customer, as the appropriate
moment of birth.

Swiss Ephemeris 3 has the planets of 1200-2400 compiled into the library;
for this period no ephemeris files are needed. The script reports whether
the compiled-in data or a file in EPHE_PATH was used.
"""
import argparse
import os
import swisseph3 as swe

EPHE_PATH = "/usr/share/sweph/ephe"   # adjust; directory with sepl_*.se3 etc.

SIGNS = ["Ari", "Tau", "Gem", "Cnc", "Leo", "Vir",
         "Lib", "Sco", "Sgr", "Cap", "Aqr", "Psc"]

PLANETS = [swe.SE_SUN, swe.SE_MOON, swe.SE_MERCURY, swe.SE_VENUS, swe.SE_MARS,
           swe.SE_JUPITER, swe.SE_SATURN, swe.SE_URANUS, swe.SE_NEPTUNE,
           swe.SE_PLUTO, swe.SE_MEAN_NODE, swe.SE_CHIRON]

# aspect name, angle, orb
ASPECTS = [("Conjunction", 0, 8), ("Opposition", 180, 8), ("Trine", 120, 7),
           ("Square", 90, 7), ("Sextile", 60, 5)]


def fmt_lon(lon):
    """Ecliptic longitude -> '15°23'07" Ari'."""
    sign = int(lon // 30)
    d = lon % 30
    deg = int(d)
    m = (d - deg) * 60
    mi = int(m)
    sec = int(round((m - mi) * 60))
    if sec == 60:
        sec, mi = 0, mi + 1
    if mi == 60:
        mi, deg = 0, deg + 1
    return f"{deg:2d}°{mi:02d}'{sec:02d}\" {SIGNS[sign]}"


def parse_coord(s, pos, neg):
    """'47n20' or '8e35' (degrees, letter, minutes) or decimal -> degrees.
    pos/neg are the letters of the positive and negative direction."""
    s = s.lower()
    for letter, sign in ((pos, 1), (neg, -1)):
        if letter in s:
            deg, minute = s.split(letter)
            return sign * (int(deg) + int(minute or 0) / 60)
    return float(s)


def fmt_coord(x, pos, neg):
    """Degrees -> '47n20' / '8e35' (rounded to the minute)."""
    m = round(abs(x) * 60)
    return f"{m // 60}{pos if x >= 0 else neg}{m % 60:02d}"


def julian_day_ut(year, month, day, hour, minute, second=0):
    """Date and time in UTC -> Julian Day (UT)."""
    h = hour + minute / 60 + second / 3600
    return swe.julday(year, month, day, h, swe.SE_GREG_CAL)


def planet_positions(jd_ut):
    flags = swe.SEFLG_SWIEPH | swe.SEFLG_SPEED
    result = {}
    for p in PLANETS:
        try:
            xx, retflag = swe.calc_ut(jd_ut, p, flags)
        except swe.Error as e:      # e.g. outside 1200-2400 without sepl_*.se3
            print(f"  skipped {swe.get_planet_name(p)}: {e}")
            continue
        result[swe.get_planet_name(p)] = {"lon": xx[0], "lat": xx[1],
                                          "speed": xx[3], "retflag": retflag}
    return result


def house_cusps(jd_ut, lat, lon, hsys=b"P"):
    """House cusps (C indexing: cusps[1] to cusps[12]), Ascendant and MC."""
    cusps, ascmc = swe.houses(jd_ut, lat, lon, hsys)
    return cusps, ascmc[swe.SE_ASC], ascmc[swe.SE_MC]


def find_aspects(pos):
    names = list(pos)
    found = []
    for i in range(len(names)):
        for j in range(i + 1, len(names)):
            a, b = names[i], names[j]
            diff = abs(pos[a]["lon"] - pos[b]["lon"]) % 360
            if diff > 180:
                diff = 360 - diff
            for asp, angle, orb in ASPECTS:
                if abs(diff - angle) <= orb:
                    found.append((a, asp, b, diff - angle))
    return found


def parse_args():
    """Command line: date, time (UTC), latitude, longitude; missing ones
    default to the Swiss Ephemeris birth chart (Zollikon, 47n20 8e35).
    Also returns the place name and the chart name (the latter only for the
    Swiss Ephemeris birth chart).
    """
    p = argparse.ArgumentParser(description="Natal chart, input in UTC")
    p.add_argument("date", nargs="?", default="1997-09-30",
                   help="YYYY-MM-DD (default 1997-09-30)")
    p.add_argument("time", nargs="?", default="14:00",
                   help="HH:MM or HH:MM:SS in UTC (default 14:00)")
    p.add_argument("lat", nargs="?", default="47n20",
                   help="latitude, e.g. 47n20 or 33s52 (default 47n20)")
    p.add_argument("lon", nargs="?", default="8e35",
                   help="longitude, e.g. 8e35 or 73w58 (default 8e35)")
    p.add_argument("place", nargs="?", default=None,
                   help="name of the place (default with the default"
                   " coordinates: Zollikon, Switzerland)")
    a = p.parse_args()
    try:
        year, month, day = (int(x) for x in a.date.split("-"))
        hms = [int(x) for x in a.time.split(":")]
        hour, minute = hms[0], hms[1]
        second = hms[2] if len(hms) > 2 else 0
    except (ValueError, IndexError):
        p.error("date must be YYYY-MM-DD and time HH:MM or HH:MM:SS")
    try:
        lat = parse_coord(a.lat, "n", "s")
        lon = parse_coord(a.lon, "e", "w")
    except ValueError:
        p.error("latitude like 47n20, longitude like 8e35")
    default = (a.date, a.time, a.lat, a.lon) == ("1997-09-30", "14:00",
                                                  "47n20", "8e35")
    name = "Swiss Ephemeris birth chart" if default else ""
    place = a.place
    if place is None:
        place = ("Zollikon, Switzerland" if (a.lat, a.lon) == ("47n20", "8e35")
                 else "")
    return year, month, day, hour, minute, second, lat, lon, place, name


def main():
    (year, month, day, hour, minute, second,
     geo_lat, geo_lon, place, name) = parse_args()
    if name:
        print(name)
    swe.set_ephe_path(EPHE_PATH)
    jd = julian_day_ut(year, month, day, hour, minute, second)
    print(f"Birth: {year:04d}-{month:02d}-{day:02d}"
          f" {hour:02d}:{minute:02d}:{second:02d} UTC"
          f"  JD(UT) = {jd:.6f}")
    coord = f"{fmt_coord(geo_lat, 'n', 's')} {fmt_coord(geo_lon, 'e', 'w')}"
    print(f"Place: {place}, {coord}\n" if place else f"Place: {coord}\n")
    pos = planet_positions(jd)
    print("Planets:")
    for name, d in pos.items():
        retro = " R" if d["speed"] < 0 else ""
        print(f"  {name:<12} {fmt_lon(d['lon'])}{retro}")
    # SE3 has the planets of 1200-2400 compiled into the library. The file
    # name of the last calculation has no directory if the compiled-in data
    # were used, and the full path if a file was read.
    swe.calc_ut(jd, swe.SE_SUN, swe.SEFLG_SWIEPH)
    path = swe.get_current_file_data(0)[0]
    if os.path.dirname(path):
        eph = f"file {path}"
    else:
        eph = f"compiled into the library ({path})"
    print(f"\n  ephemeris used: {eph}")
    cusps, asc, mc = house_cusps(jd, geo_lat, geo_lon)
    print("\nHouses (Placidus):")
    print(f"  ASC  {fmt_lon(asc)}")
    print(f"  MC   {fmt_lon(mc)}")
    for i in range(1, 13):
        print(f"  {i:2d}   {fmt_lon(cusps[i])}")
    print("\nAspects:")
    for a, asp, b, orb in find_aspects(pos):
        print(f"  {a:<12} {asp:<12} {b:<12} orb {orb:+.2f}°")
    swe.close()


if __name__ == "__main__":
    main()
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

# API reference

All functions of the module `swisseph3`. The sections follow the chapters of
the Swiss Ephemeris programmer's manual (swephprg3) and keep its chapter
numbers; chapters without functions are left out. Constants have the names
of the Swiss Ephemeris C library (e.g. `SE_SUN`, `SEFLG_SPEED`); the shorter
names of pyswisseph (`SUN`, `FLG_SPEED`) remain available.

## Result types

### Result

```
class swisseph3.Result
```

Tuple result of a function, with the attribute serr: the warning text of the C function, or an empty string.


### FloatResult

```
class swisseph3.FloatResult
```

Float result of a function, with the attribute serr: the warning text of the C function, or an empty string.


### Error

```
exception swisseph3.Error
```

Common base class for all non-exit exceptions.


## Contexts

### Context

```
class swisseph3.Context
```

A state of the Swiss Ephemeris of its own: ephemeris path, observer
position, sidereal mode, open files and saved positions.

The functions of the module use the state of the calling thread; their
settings (set\_ephe\_path(), set\_topo(), set\_sid\_mode()) apply only in that
thread. The methods of a Context use the settings of the context, in
whatever thread they are called, and do not change the settings of the
module functions or of other contexts. A context must not be used by two
threads at the same time.

Every module function that uses this state is also a method of Context,
with the same arguments, results and errors (73 methods, e.g. calc\_ut(),
houses\_ex(), sol\_eclipse\_when\_loc(), set\_topo(), close()). The functions
that use no state (julday(), revjul(), degnorm(), cotrans() etc.) are
only module functions.

A new context looks for the ephemeris files as the module does after its
import (set\_ephe\_path() without a path). Its files are closed and its
memory is freed when the object is deleted.

**Example:**

```python
>>> jd = swe.julday(2026, 12, 15, 12.0)
>>> ctx = swe.Context()
>>> ctx.set_sid_mode(swe.SE_SIDM_LAHIRI)
>>> xx, retflags = ctx.calc_ut(jd, swe.SE_MOON, swe.SEFLG_SIDEREAL)
```


## 2 The ephemeris files and file-related functions

### set\_ephe\_path()

```
swisseph3.set_ephe_path(path=None)
```

Set the directory or directories where Swiss Ephemeris looks for ephemeris
files.

Call this function before any other function of Swiss Ephemeris, because it
makes important initializations. Importing the module calls it once without
a path, which selects the path built into the library.

The ephemeris data for the years 1200 to 2400 is compiled into the library,
so no files are needed for that period. Files are needed for other years,
for asteroids and for the JPL ephemeris. The fixed stars of sefstars.txt and
the fictitious bodies of seorbel.txt are built into the library (since Swiss
Ephemeris 3.02); a file of that name in the ephemeris path has priority.
Asteroid files are looked for in the subdirectories ast0, ast1, ... of the
ephemeris directory (asteroids 0 to 999 in ast0, 1000 to 1999 in ast1, etc.)
and, if not found there, in the ephemeris directory itself.

If the environment variable SE\_EPHE\_PATH is set and not empty, its content
is used and the argument path is ignored. This lets users make all their
programs use the same ephemeris directory.

**Args:**

- **path** (str or None): a directory, or a list of directories separated by
  \":\" or \";\" (Linux, macOS) or by \";\" (Windows), which are searched
  in this order. None or \"\" selects the path built into the library
  (\".:/home/ephe/:ephe/\" on Linux and macOS, \"\\sweph\\ephe\\\" on
  Windows). Default: None.

**Returns:**

None

**Example:**

```python
>>> swe.set_ephe_path("/usr/share/swisseph")
```


### close()

```
swisseph3.close()
```

Release all resources (open files and allocated memory) used by Swiss
Ephemeris.

After close(), no function of Swiss Ephemeris should be used unless
set\_ephe\_path() is called again and, if required, set\_jpl\_file().

**Returns:**

None


### set\_jpl\_file()

```
swisseph3.set_jpl_file(name)
```

Set the file name of the JPL ephemeris.

With the flag SEFLG\_JPLEPH, Swiss Ephemeris reads the JPL ephemeris file named
in SE\_FNAME\_DFT, which is \"de441.eph\" in Swiss Ephemeris 3. Call this function
if a different file is required. The file must be in the ephemeris path
(see set\_ephe\_path()).

A name longer than 256 bytes is cut to 256 bytes; the error shows at the
next calc() or calc\_ut(), which then raises swisseph3.Error.

**Args:**

- **name** (str): file name of the JPL ephemeris, e.g. \"de431.eph\".

**Returns:**

None

**Example:**

```python
>>> swe.set_jpl_file("de431.eph")
```


### get\_library\_path()

```
swisseph3.get_library_path()
```

Return the path of the Swiss Ephemeris library in use.

In pyswisseph3 the library is compiled into the module, so this is the path
of the module file (e.g. swisseph3.cpython-312-x86\_64-linux-gnu.so).

**Returns:**

*str*: the path of the library.


### get\_current\_file\_data()

```
swisseph3.get_current_file_data(fno)
```

Return the name and the time range of an ephemeris file used in the last
calculation.

The data come from the last call of calc(), calc\_ut() or one of the
fixstar functions. They are only useful for planets or asteroids that are
computed from ephemeris files (with the extension .se3 or .se1). For data
compiled into the library, path is the file name without a directory, e.g.
\"sepl\_18.se3\"; a file read from the current directory is returned as
\"./sepl\_18.se3\" (since Swiss Ephemeris 3.00.01).

**Args:**

- **fno** (int): the kind of file:

  - 0: planet file sepl\_\*.se3 or seplm\*.se3 (planets and Moon), or the
    JPL file;
  - 1: unused in Swiss Ephemeris 3 (Moon file in version 2);
  - 2: unused in Swiss Ephemeris 3 (main asteroid file in version 2);
  - 3: file of another asteroid or of a planetary moon, if such an object
    was computed;
  - 4: fixed star file (\"sefstars.txt\" for the star data built into
    the library).

**Returns:**

*tuple*: (path, start, end, denum)

- path (str): path of the file, or \"\" if there is no data;
- start (float): first date of the file, Julian day;
- end (float): last date of the file, Julian day;
- denum (int): number of the JPL ephemeris from which the file was derived,
  e.g. 441.

start, end and denum are 0 for a JPL file or the fixed star file.


## 3 Planetary positions: calc_ut(), calc() and calc_pctr()

### calc\_ut()

```
swisseph3.calc_ut(tjdut, planet, flags=SEFLG_SWIEPH|SEFLG_SPEED)
```

Calculate the position of a planet, asteroid, lunar node or apogee, for a
time in Universal Time (UT).

calc\_ut() and calc() work in the same way, except that calc() expects
Terrestrial Time (TT, formerly Ephemeris Time) and calc\_ut() Universal Time.
For common astrological calculations, calc\_ut() is all you need.

**Args:**

- **tjdut** (float): Julian day number, Universal Time.
- **planet** (int): body number, e.g. SE\_SUN, SE\_MOON, SE\_MEAN\_NODE,
  SE\_CHIRON, or SE\_AST\_OFFSET + the number of an asteroid.
- **flags** (int): bit flags for the kind of computation, e.g. SEFLG\_SWIEPH,
  SEFLG\_SPEED, SEFLG\_EQUATORIAL, SEFLG\_XYZ, SEFLG\_HELCTR, SEFLG\_TOPOCTR,
  SEFLG\_SIDEREAL. Default: SEFLG\_SWIEPH \| SEFLG\_SPEED (258).

**Returns:**

*swisseph3.Result*: the tuple (xx, retflags)

- xx (tuple of 6 float): longitude, latitude, distance in AU, speed in
  longitude (deg/day), speed in latitude (deg/day), speed in distance
  (AU/day). With SEFLG\_EQUATORIAL: right ascension, declination and their
  speeds instead of longitude, latitude and their speeds; with SEFLG\_XYZ:
  x, y, z, dx, dy, dz in AU.
- retflags (int): bit flags for the kind of computation done. Usually equal
  to flags; a flag that cannot be fulfilled or makes no sense is removed,
  e.g. SEFLG\_HELCTR when combined with SEFLG\_TOPOCTR.

The attribute serr of the result holds a warning, or \"\" if there is
none.

**Raises:**

- **swisseph3.Error**: on a fatal error, e.g. an illegal body number, a date
  beyond the limits of the ephemeris, or a missing or damaged
  ephemeris file.

**Example:**

```python
>>> xx, retflags = swe.calc_ut(2461000.5, swe.SE_SUN)
>>> longitude = xx[0]
```


### calc()

```
swisseph3.calc(tjdet, planet, flags=SEFLG_SWIEPH|SEFLG_SPEED)
```

Calculate the position of a planet, asteroid, lunar node or apogee, for a
time in Terrestrial Time (TT, formerly Ephemeris Time).

calc() works like calc\_ut(), but expects Terrestrial Time, where
tjdet = tjdut + deltat(tjdut).

**Args:**

- **tjdet** (float): Julian day number, Terrestrial Time.
- **planet** (int): body number, e.g. SE\_SUN, SE\_MOON, SE\_MEAN\_NODE,
  SE\_CHIRON, or SE\_AST\_OFFSET + the number of an asteroid.
- **flags** (int): bit flags for the kind of computation, e.g. SEFLG\_SWIEPH,
  SEFLG\_SPEED, SEFLG\_EQUATORIAL, SEFLG\_XYZ, SEFLG\_HELCTR, SEFLG\_TOPOCTR,
  SEFLG\_SIDEREAL. Default: SEFLG\_SWIEPH \| SEFLG\_SPEED (258).

**Returns:**

*swisseph3.Result*: the tuple (xx, retflags), as for calc\_ut().
The attribute serr of the result holds a warning, or \"\" if there is
none.

**Raises:**

- **swisseph3.Error**: on a fatal error, e.g. an illegal body number, a date
  beyond the limits of the ephemeris, or a missing or damaged
  ephemeris file.


### calc\_pctr()

```
swisseph3.calc_pctr(tjdet, planet, center, flags=SEFLG_SWIEPH|SEFLG_SPEED)
```

Calculate the position of a body as seen from another body (planetocentric
position), for a time in Terrestrial Time.

Any body can be computed as seen from any other, e.g. Jupiter-centric
positions of planets, or an asteroid as seen from another asteroid or from
a planetary moon.

**Args:**

- **tjdet** (float): Julian day number, Terrestrial Time.
- **planet** (int): body number of the target body.
- **center** (int): body number of the center body.
- **flags** (int): bit flags for the kind of computation, as for calc\_ut().
  Default: SEFLG\_SWIEPH \| SEFLG\_SPEED (258).

**Returns:**

*swisseph3.Result*: the tuple (xx, retflags), as for calc\_ut().
The attribute serr of the result holds a warning, or \"\" if there is
none.

**Raises:**

- **swisseph3.Error**: on a fatal error, e.g. an illegal body number, a date
  beyond the limits of the ephemeris, or a missing ephemeris file.

**Example:**

```python
>>> xx, retflags = swe.calc_pctr(2461000.5, swe.SE_MOON, swe.SE_JUPITER)
```


## 4 Functions to find crossings of planets over positions

### solcross()

```
swisseph3.solcross(x2cross, tjdet, flags=SEFLG_SWIEPH)
```

Find the next time the Sun crosses a given ecliptic longitude, for a start
time in Terrestrial Time (TT).

solcross() works like solcross\_ut(), but expects and returns Terrestrial
Time.

**Args:**

- **x2cross** (float): ecliptic longitude to be crossed, in degrees.
- **tjdet** (float): Julian day number, Terrestrial Time, where the search
  starts.
- **flags** (int): bit flags, as for solcross\_ut(). Default: SEFLG\_SWIEPH (2).

**Returns:**

*swisseph3.FloatResult*: Julian day number (TT) of the crossing.
The attribute serr of the result holds a warning, or \"\" if there is
none.

**Raises:**

- **swisseph3.Error**: if the position of the Sun cannot be computed, e.g.
  for a date beyond the limits of the ephemeris or with a missing
  ephemeris file.


### solcross\_ut()

```
swisseph3.solcross_ut(x2cross, tjdut, flags=SEFLG_SWIEPH)
```

Find the next time the Sun crosses a given ecliptic longitude, for a start
time in Universal Time (UT).

The search goes forward in time from tjdut. At the returned time the Sun
is closer than 0.001 arcsec to x2cross. For example, x2cross = 0 gives the
next March equinox.

If tjdut is the time of a crossing (e.g. the result of an earlier search),
that crossing can be returned again; to find the next one, start the next
search a day later.

**Args:**

- **x2cross** (float): ecliptic longitude to be crossed, in degrees.
- **tjdut** (float): Julian day number, Universal Time, where the search
  starts.
- **flags** (int): bit flags for the computation of the Sun, as for
  calc\_ut(). Useful are SEFLG\_TRUEPOS, SEFLG\_NONUT, SEFLG\_SIDEREAL
  (sidereal longitude, with the ayanamsa set by set\_sid\_mode()) and
  SEFLG\_EQUATORIAL (x2cross is then a right ascension, a point on
  the equator). Default: SEFLG\_SWIEPH (2).

**Returns:**

*swisseph3.FloatResult*: Julian day number (UT) of the crossing.
The attribute serr of the result holds a warning, or \"\" if there is
none.

**Raises:**

- **swisseph3.Error**: if the position of the Sun cannot be computed, e.g.
  for a date beyond the limits of the ephemeris or with a missing
  ephemeris file.

**Example:**

```python
>>> jd = swe.solcross_ut(0.0, 2461000.5)
>>> year, month, day, hour = swe.revjul(jd)
```


### mooncross()

```
swisseph3.mooncross(x2cross, tjdet, flags=SEFLG_SWIEPH)
```

Find the next time the Moon crosses a given ecliptic longitude, for a
start time in Terrestrial Time (TT).

mooncross() works like mooncross\_ut(), but expects and returns Terrestrial
Time.

**Args:**

- **x2cross** (float): ecliptic longitude to be crossed, in degrees.
- **tjdet** (float): Julian day number, Terrestrial Time, where the search
  starts.
- **flags** (int): bit flags, as for mooncross\_ut().
  Default: SEFLG\_SWIEPH (2).

**Returns:**

*swisseph3.FloatResult*: Julian day number (TT) of the crossing.
The attribute serr of the result holds a warning, or \"\" if there is
none.

**Raises:**

- **swisseph3.Error**: if the position of the Moon cannot be computed, e.g.
  for a date beyond the limits of the ephemeris or with a missing
  ephemeris file.


### mooncross\_ut()

```
swisseph3.mooncross_ut(x2cross, tjdut, flags=SEFLG_SWIEPH)
```

Find the next time the Moon crosses a given ecliptic longitude, for a
start time in Universal Time (UT).

The search goes forward in time from tjdut. At the returned time the Moon
is closer than 0.001 arcsec to x2cross.

If tjdut is the time of a crossing (e.g. the result of an earlier search),
that crossing can be returned again; to find the next one, start the next
search a day later.

**Args:**

- **x2cross** (float): ecliptic longitude to be crossed, in degrees.
- **tjdut** (float): Julian day number, Universal Time, where the search
  starts.
- **flags** (int): bit flags for the computation of the Moon, as for
  calc\_ut(). Useful are SEFLG\_TRUEPOS, SEFLG\_NONUT, SEFLG\_SIDEREAL
  (sidereal longitude, with the ayanamsa set by set\_sid\_mode()) and
  SEFLG\_EQUATORIAL (x2cross is then a right ascension, a point on
  the equator). Default: SEFLG\_SWIEPH (2).

**Returns:**

*swisseph3.FloatResult*: Julian day number (UT) of the crossing.
The attribute serr of the result holds a warning, or \"\" if there is
none.

**Raises:**

- **swisseph3.Error**: if the position of the Moon cannot be computed, e.g.
  for a date beyond the limits of the ephemeris or with a missing
  ephemeris file.

**Example:**

```python
>>> jd = swe.mooncross_ut(0.0, 2461000.5)
```


### mooncross\_node()

```
swisseph3.mooncross_node(tjdet, flags=SEFLG_SWIEPH)
```

Find the next time the Moon crosses the ecliptic (passes its node), for a
start time in Terrestrial Time (TT).

mooncross\_node() works like mooncross\_node\_ut(), but expects and returns
Terrestrial Time.

**Args:**

- **tjdet** (float): Julian day number, Terrestrial Time, where the search
  starts.
- **flags** (int): bit flags for the computation of the Moon, as for calc().
  Default: SEFLG\_SWIEPH (2).

**Returns:**

*swisseph3.Result*: the tuple (jd\_cross, xlon, xlat), as for
mooncross\_node\_ut(), but jd\_cross in Terrestrial Time.
The attribute serr of the result holds a warning, or \"\" if there is
none.

**Raises:**

- **swisseph3.Error**: if the position of the Moon cannot be computed, e.g.
  for a date beyond the limits of the ephemeris or with a missing
  ephemeris file.


### mooncross\_node\_ut()

```
swisseph3.mooncross_node_ut(tjdut, flags=SEFLG_SWIEPH)
```

Find the next time the Moon crosses the ecliptic (passes its node), for a
start time in Universal Time (UT).

The crossing found is the next one after tjdut, at the ascending or at the
descending node of the Moon. At the returned time the latitude of the Moon
is closer than 0.001 arcsec to 0.

If tjdut is the time of a crossing (e.g. the result of an earlier search),
that crossing can be returned again; to find the next one, start the next
search a day later.

**Args:**

- **tjdut** (float): Julian day number, Universal Time, where the search
  starts.
- **flags** (int): bit flags for the computation of the Moon, as for
  calc\_ut(). Default: SEFLG\_SWIEPH (2).

**Returns:**

*swisseph3.Result*: the tuple (jd\_cross, xlon, xlat)

- jd\_cross (float): Julian day number (UT) of the crossing;
- xlon (float): ecliptic longitude of the Moon at the crossing, in degrees;
- xlat (float): ecliptic latitude of the Moon at the crossing, in degrees,
  very close to 0.

The attribute serr of the result holds a warning, or \"\" if there is
none.

**Raises:**

- **swisseph3.Error**: if the position of the Moon cannot be computed, e.g.
  for a date beyond the limits of the ephemeris or with a missing
  ephemeris file.

**Example:**

```python
>>> jd_cross, xlon, xlat = swe.mooncross_node_ut(2461000.5)
```


### helio\_cross()

```
swisseph3.helio_cross(planet, x2cross, tjdet, flags=SEFLG_SWIEPH, backwards=False)
```

Find the time when a planet or asteroid crosses a given heliocentric
ecliptic longitude, for a start time in Terrestrial Time (TT).

helio\_cross() works like helio\_cross\_ut(), but expects and returns
Terrestrial Time.

**Args:**

- **planet** (int): body number, as for helio\_cross\_ut().
- **x2cross** (float): heliocentric ecliptic longitude to be crossed, in
  degrees.
- **tjdet** (float): Julian day number, Terrestrial Time, where the search
  starts.
- **flags** (int): bit flags, as for helio\_cross\_ut().
  Default: SEFLG\_SWIEPH (2).
- **backwards** (bool): False to find the next crossing after tjdet, True to
  find the previous one, as for helio\_cross\_ut(). Default: False.

**Returns:**

*swisseph3.FloatResult*: Julian day number (TT) of the crossing.
The attribute serr of the result holds a warning, or \"\" if there is
none.

**Raises:**

- **swisseph3.Error**: as for helio\_cross\_ut().


### helio\_cross\_ut()

```
swisseph3.helio_cross_ut(planet, x2cross, tjdut, flags=SEFLG_SWIEPH, backwards=False)
```

Find the time when a planet or asteroid crosses a given heliocentric
ecliptic longitude, for a start time in Universal Time (UT).

The search goes forward or, with backwards=True, backward in time from
tjdut. At the returned time the body is closer than 0.001 arcsec to
x2cross.

Only bodies with a heliocentric orbit are possible, not the Sun, the Moon,
the lunar nodes and apogees. There are no functions for geocentric
crossings of the planets, because they can become stationary and
retrograde and cross a position several times in a short period.

**Args:**

- **planet** (int): body number, e.g. SE\_MARS, SE\_EARTH, SE\_CHIRON, or
  SE\_AST\_OFFSET + the number of an asteroid.
- **x2cross** (float): heliocentric ecliptic longitude to be crossed, in
  degrees.
- **tjdut** (float): Julian day number, Universal Time, where the search
  starts.
- **flags** (int): bit flags for the computation of the body, as for
  calc\_ut(); SEFLG\_HELCTR and SEFLG\_SPEED are always added.
  Default: SEFLG\_SWIEPH (2).
- **backwards** (bool): False to find the next crossing after tjdut, True to
  find the previous one before tjdut. Unlike the C argument dir, any
  true value, e.g. 1 or -1, means backwards. Default: False.

**Returns:**

*swisseph3.FloatResult*: Julian day number (UT) of the crossing.
The attribute serr of the result holds a warning, or \"\" if there is
none.

**Raises:**

- **swisseph3.Error**: for the Sun, the Moon, a lunar node or apogee
  (SE\_MEAN\_NODE to SE\_OSCU\_APOG, SE\_INTP\_APOG, SE\_INTP\_PERG), or if
  the position cannot be computed, e.g. for a date beyond the limits
  of the ephemeris or with a missing ephemeris file.

**Example:**

```python
>>> jd = swe.helio_cross_ut(swe.SE_MARS, 0.0, 2461000.5)
>>> jd_before = swe.helio_cross_ut(swe.SE_MARS, 0.0, 2461000.5,
...                                backwards=True)
```


## 5 The function get_planet_name()

### get\_planet\_name()

```
swisseph3.get_planet_name(planet)
```

Return the name of a planet, asteroid or other body, given its number.

The name of an asteroid is first looked for in its ephemeris file. Many
asteroids have no name yet, or only a preliminary designation like
\"1968 HB\", and the Minor Planet Center of the IAU adds new names quite
often, so the file may lack a name that the asteroid already has. If the
ephemeris file is not found or gives only a preliminary designation, the
name is looked for in the file seasnam.txt in the ephemeris path, which
contains a list of all named asteroids and is usually more up to date.

The file seasnam.txt can be updated by the user: download the names list
from the Minor Planet Center,
https://www.minorplanetcenter.net/iau/lists/MPNames.html, rename it to
seasnam.txt and move it into the ephemeris directory. The file need not be
sorted. Each line holds one asteroid: first its catalogue number (with or
without brackets), then its name.

**Args:**

- **planet** (int): body number, e.g. SE\_SUN, SE\_MEAN\_NODE, SE\_CHIRON, a
  fictitious body such as SE\_CUPIDO, or SE\_AST\_OFFSET + the
  catalogue number of an asteroid.

**Returns:**

*str*: the name, e.g. \"Sun\", \"mean Node\", \"Cupido\" or, for SE\_AST\_OFFSET +
433, \"Eros\"; \"\" if the number is not a known body or no name is found.

**Example:**

```python
>>> swe.get_planet_name(swe.SE_MEAN_NODE)
'mean Node'
```


## 6 Fixed stars functions

### fixstar2\_ut()

```
swisseph3.fixstar2_ut(star, tjdut, flags=SEFLG_SWIEPH)
```

Calculate the position of a fixed star, for a time in Universal Time (UT).

fixstar2\_ut() and fixstar2() work in the same way, except that fixstar2()
expects Terrestrial Time (TT). They do the same as the older fixstar\_ut()
and fixstar(), but are a lot faster if many star positions are calculated,
and they search star names in a slightly different way (see star below).
For new code, fixstar2\_ut() and fixstar2() are recommended.

The star data of sefstars.txt are built into the library (since Swiss
Ephemeris 3.02); a file sefstars.txt in the ephemeris path (see
set\_ephe\_path()) has priority over them. Distances are in AU; multiply
them by SE\_AUNIT\_TO\_LIGHTYEAR or SE\_AUNIT\_TO\_PARSEC for light years or
parsec. The speeds contain the components of precession, nutation,
aberration, parallax and the proper motion of the star.

**Args:**

- **star** (str): the star to search for, in one of three forms:

  - traditional name, e.g. \"Aldebaran\": letter case and spaces are
    ignored. The whole name must match; to search for the beginning of a
    name, end it with the wildcard \"%\", e.g. \"aldeb%\". If several names
    match, the first in alphabetical order is taken.
  - comma and nomenclature name (Bayer or Flamsteed designation), e.g.
    \",alTau\": letter case is observed.
  - sequential number as a string, e.g. \"1\": the number of the star in
    the list of all stars sorted by nomenclature name.
- **tjdut** (float): Julian day number, Universal Time.
- **flags** (int): bit flags for the kind of computation, as for calc\_ut(),
  e.g. SEFLG\_SPEED, SEFLG\_EQUATORIAL, SEFLG\_SIDEREAL, SEFLG\_TOPOCTR.
  Default: SEFLG\_SWIEPH (2), without speeds.

**Returns:**

*swisseph3.Result*: the tuple (xx, stnam, retflags)

- xx (tuple of 6 float): longitude, latitude, distance in AU, speed in
  longitude (deg/day), speed in latitude (deg/day), speed in distance
  (AU/day); other coordinates with flags as for calc\_ut(). The speeds are 0
  without SEFLG\_SPEED.
- stnam (str): name of the star found, as \"traditional name,nomenclature
  name\", e.g. \"Aldebaran,alTau\". It can be used for a new search of the
  same star.
- retflags (int): bit flags for the kind of computation done.

The attribute serr of the result holds a warning, or \"\" if there is
none.

**Raises:**

- **swisseph3.Error**: if the star is not found, or on another fatal error.

**Example:**

```python
>>> xx, stnam, retflags = swe.fixstar2_ut("Aldebaran", 2461000.5)
>>> stnam
'Aldebaran,alTau'
```


### fixstar2()

```
swisseph3.fixstar2(star, tjdet, flags=SEFLG_SWIEPH)
```

Calculate the position of a fixed star, for a time in Terrestrial Time
(TT).

fixstar2() works like fixstar2\_ut(), but expects Terrestrial Time, where
tjdet = tjdut + deltat(tjdut).

**Args:**

- **star** (str): the star to search for, as for fixstar2\_ut(): a
  traditional name, e.g. \"Aldebaran\" (\"aldeb%\" for the beginning of
  a name), a comma and the nomenclature name, e.g. \",alTau\", or a
  sequential number, e.g. \"1\".
- **tjdet** (float): Julian day number, Terrestrial Time.
- **flags** (int): bit flags for the kind of computation, as for calc\_ut().
  Default: SEFLG\_SWIEPH (2), without speeds.

**Returns:**

*swisseph3.Result*: the tuple (xx, stnam, retflags), as for fixstar2\_ut().
The attribute serr of the result holds a warning, or \"\" if there is
none.

**Raises:**

- **swisseph3.Error**: if the star is not found, or on another fatal error.


### fixstar\_ut()

```
swisseph3.fixstar_ut(star, tjdut, flags=SEFLG_SWIEPH)
```

Calculate the position of a fixed star, for a time in Universal Time (UT);
older version of fixstar2\_ut().

fixstar\_ut() and fixstar() do the same as fixstar2\_ut() and fixstar2(), but
are slower if many star positions are calculated, and they search star
names in a different way: a traditional name is compared with the
beginning of the star names, as if it ended with the wildcard \"%\", and a
number means the n-th star in the star file. For new code, fixstar2\_ut()
is recommended.

**Args:**

- **star** (str): the star to search for, in one of three forms:

  - traditional name, e.g. \"Aldebaran\" or \"aldeb\": letter case and spaces
    are ignored; the first star in the star file whose name begins with
    the string is taken.
  - comma and nomenclature name (Bayer or Flamsteed designation), e.g.
    \",alTau\": letter case is observed.
  - sequential number as a string, e.g. \"1\": the n-th star in the star
    file.
- **tjdut** (float): Julian day number, Universal Time.
- **flags** (int): bit flags for the kind of computation, as for calc\_ut().
  Default: SEFLG\_SWIEPH (2), without speeds.

**Returns:**

*swisseph3.Result*: the tuple (xx, stnam, retflags), as for fixstar2\_ut().
The attribute serr of the result holds a warning, or \"\" if there is
none.

**Raises:**

- **swisseph3.Error**: if the star is not found, or on another fatal error.

**Example:**

```python
>>> xx, stnam, retflags = swe.fixstar_ut("aldeb", 2461000.5)
>>> stnam
'Aldebaran,alTau'
```


### fixstar()

```
swisseph3.fixstar(star, tjdet, flags=SEFLG_SWIEPH)
```

Calculate the position of a fixed star, for a time in Terrestrial Time
(TT); older version of fixstar2().

fixstar() works like fixstar\_ut(), but expects Terrestrial Time, where
tjdet = tjdut + deltat(tjdut). For new code, fixstar2() is recommended.

**Args:**

- **star** (str): the star to search for, as for fixstar\_ut(): the beginning
  of a traditional name, e.g. \"aldeb\", a comma and the nomenclature
  name, e.g. \",alTau\", or a sequential number, e.g. \"1\".
- **tjdet** (float): Julian day number, Terrestrial Time.
- **flags** (int): bit flags for the kind of computation, as for calc\_ut().
  Default: SEFLG\_SWIEPH (2), without speeds.

**Returns:**

*swisseph3.Result*: the tuple (xx, stnam, retflags), as for fixstar2\_ut().
The attribute serr of the result holds a warning, or \"\" if there is
none.

**Raises:**

- **swisseph3.Error**: if the star is not found, or on another fatal error.


### fixstar2\_mag()

```
swisseph3.fixstar2_mag(star)
```

Return the magnitude of a fixed star.

Strictly speaking, the magnitudes are valid for the year 2000 only:
changes in brightness due to the variability of a star or to the change of
its distance are not taken into account. For stars of constant absolute
magnitude, the change can be ignored for the historical period; e.g. the
magnitude of Sirius is -1.46 today and was -1.44 in 3000 BCE.

fixstar2\_mag() searches star names as fixstar2\_ut() does, and it is faster
than fixstar\_mag() if many stars are looked up.

**Args:**

- **star** (str): the star to search for, as for fixstar2\_ut(): a traditional
  name, e.g. \"Sirius\" (\"sir%\" for the beginning of a name), a comma
  and the nomenclature name, e.g. \",alCMa\", or a sequential number,
  e.g. \"1\".

**Returns:**

*swisseph3.Result*: the tuple (mag, stnam)

- mag (float): the magnitude of the star.
- stnam (str): name of the star found, as \"traditional name,nomenclature
  name\", e.g. \"Sirius,alCMa\".

The attribute serr of the result holds a warning, or \"\" if there is
none.

**Raises:**

- **swisseph3.Error**: if the star is not found.

**Example:**

```python
>>> mag, stnam = swe.fixstar2_mag("Sirius")
>>> mag
-1.46
```


### fixstar\_mag()

```
swisseph3.fixstar_mag(star)
```

Return the magnitude of a fixed star; older version of fixstar2\_mag().

fixstar\_mag() searches star names as fixstar\_ut() does, i.e. a traditional
name is compared with the beginning of the star names. fixstar2\_mag() is
faster if many stars are looked up.

**Args:**

- **star** (str): the star to search for, as for fixstar\_ut(): the beginning
  of a traditional name, e.g. \"sir\", a comma and the nomenclature
  name, e.g. \",alCMa\", or a sequential number, e.g. \"1\".

**Returns:**

*swisseph3.Result*: the tuple (mag, stnam), as for fixstar2\_mag().
The attribute serr of the result holds a warning, or \"\" if there is
none.

**Raises:**

- **swisseph3.Error**: if the star is not found.

**Example:**

```python
>>> mag, stnam = swe.fixstar_mag("sir")
>>> stnam
'Sirius,alCMa'
```


## 7 Apsides and nodes, Kepler elements and orbital periods

### nod\_aps\_ut()

```
swisseph3.nod_aps_ut(tjdut, planet, method=1, flags=SEFLG_SWIEPH|SEFLG_SPEED)
```

Calculate the nodes and apsides (perihelion, aphelion) of a planet or
asteroid, for a time in Universal Time (UT).

The positions are computed like the positions of calc\_ut(), i.e.
geocentric unless flags contains SEFLG\_HELCTR. With SEFLG\_J2000 the nodes
are those on the ecliptic of date, given in J2000 coordinates (their
latitude is not 0); for the nodes on the J2000 ecliptic use
get\_orbital\_elements().

Note that method comes before flags, unlike in the C function.

**Args:**

- **tjdut** (float): Julian day number, Universal Time.
- **planet** (int): body number, e.g. SE\_MOON, SE\_MARS, SE\_PLUTO, or
  SE\_AST\_OFFSET + the number of an asteroid. Not possible for the
  lunar nodes and apogees (SE\_MEAN\_NODE to SE\_OSCU\_APOG, SE\_INTP\_APOG,
  SE\_INTP\_PERG) and for fictitious bodies.
- **method** (int): the kind of nodes and apsides:

  - SE\_NODBIT\_MEAN (1): mean nodes and apsides for the Moon and the
    planets Mercury to Neptune, osculating ones for Pluto and the
    asteroids (0 has the same effect);
  - SE\_NODBIT\_OSCU (2): osculating nodes and apsides for all bodies;
  - SE\_NODBIT\_OSCU\_BAR (4): osculating nodes and apsides for all bodies;
    for the planets beyond Jupiter they are computed from barycentric
    positions and speeds. Combined with SE\_NODBIT\_MEAN, mean values are
    given for Mercury to Neptune;
  - SE\_NODBIT\_FOPOINT (256): can be added to any of these; the second
    focal point of the orbital ellipse is returned instead of the
    aphelion.

  Default: SE\_NODBIT\_MEAN (1).
- **flags** (int): bit flags for the kind of computation, as for calc\_ut(),
  e.g. SEFLG\_SWIEPH, SEFLG\_SPEED, SEFLG\_HELCTR, SEFLG\_TOPOCTR,
  SEFLG\_EQUATORIAL, SEFLG\_J2000, SEFLG\_RADIANS.
  Default: SEFLG\_SWIEPH \| SEFLG\_SPEED (258).

**Returns:**

*swisseph3.Result*: the tuple (xnasc, xndsc, xperi, xaphe), each a tuple
of 6 float as in calc\_ut(): longitude, latitude, distance in AU, and
their speeds (0 without SEFLG\_SPEED).

- xnasc: ascending node;
- xndsc: descending node;
- xperi: perihelion (perigee for the Moon);
- xaphe: aphelion (apogee for the Moon), or the second focal point with
  SE\_NODBIT\_FOPOINT.

The attribute serr of the result holds a warning, or \"\" if there is
none.

**Raises:**

- **swisseph3.Error**: on a fatal error, e.g. for a lunar node or apogee
  SE\_MEAN\_NODE to SE\_OSCU\_APOG, a negative body number or a
  fictitious body, for a date beyond the limits of the ephemeris, or
  with a missing ephemeris file.

**Example:**

```python
>>> xnasc, xndsc, xperi, xaphe = swe.nod_aps_ut(2461000.5, swe.SE_MARS)
>>> node_longitude = xnasc[0]
```


### nod\_aps()

```
swisseph3.nod_aps(tjdet, planet, method=SE_NODBIT_MEAN, flags=SEFLG_SWIEPH|SEFLG_SPEED)
```

Calculate the nodes and apsides (perihelion, aphelion) of a planet or
asteroid, for a time in Terrestrial Time (TT).

nod\_aps() works like nod\_aps\_ut(), but expects Terrestrial Time.

**Args:**

- **tjdet** (float): Julian day number, Terrestrial Time.
- **planet** (int): body number, as for nod\_aps\_ut().
- **method** (int): kind of nodes and apsides, as for nod\_aps\_ut(), e.g.
  SE\_NODBIT\_OSCU. Default: SE\_NODBIT\_MEAN (1).
- **flags** (int): bit flags for the kind of computation, as for calc().
  Default: SEFLG\_SWIEPH \| SEFLG\_SPEED (258).

**Returns:**

*swisseph3.Result*: the tuple (xnasc, xndsc, xperi, xaphe), as for
nod\_aps\_ut().
The attribute serr of the result holds a warning, or \"\" if there is
none.

**Raises:**

- **swisseph3.Error**: as for nod\_aps\_ut().


### get\_orbital\_elements()

```
swisseph3.get_orbital_elements(tjdet, planet, flags)
```

Calculate the osculating orbital elements (Kepler elements) and the
orbital periods of a planet, the Earth-Moon barycenter or an asteroid.

The elements define the orbital ellipse under the premise that it is a
two-body system without perturbations from other bodies. They refer to the
mean ecliptic and equinox J2000. They are particularly bad for the Moon,
which is strongly perturbed by the Sun. It is not recommended to calculate
ephemerides from Kepler elements.

The perihelion position given here is measured on the orbit of the body,
not on the ecliptic, and the node is not precessed to the ecliptic of date.
For ecliptic positions of the nodes and apsides use nod\_aps\_ut().

**Args:**

- **tjdet** (float): Julian day number, Terrestrial Time.
- **planet** (int): body number, e.g. SE\_MARS, SE\_MOON, SE\_EARTH (gives the
  elements of the Earth-Moon barycenter), or SE\_AST\_OFFSET + the
  number of an asteroid. Not possible for the Sun, the lunar nodes
  and apogees.
- **flags** (int): bit flags:

  - an ephemeris flag, SEFLG\_SWIEPH or SEFLG\_JPLEPH;
  - SEFLG\_HELCTR (elements relative to the Sun, the default) or
    SEFLG\_BARYCTR (relative to the solar system barycenter; used only for
    planets beyond Jupiter); the elements of the Moon are always
    geocentric;
  - SEFLG\_ORBEL\_AA: the masses of all planets inside the orbit are added
    to the mass of the Sun (method of the Astronomical Almanac).

  SEFLG\_J2000 makes no difference: the mean ecliptic of date is not
  implemented.

**Returns:**

*swisseph3.Result*: a tuple of 50 float; items 0 to 16 are used, the
others are 0. Angles are in degrees, distances in AU:

- 0: semimajor axis a;
- 1: eccentricity e;
- 2: inclination;
- 3: longitude of the ascending node;
- 4: argument of perihelion (angular distance of the perihelion from the
  node);
- 5: longitude of perihelion;
- 6: mean anomaly at tjdet;
- 7: true anomaly at tjdet;
- 8: eccentric anomaly at tjdet;
- 9: mean longitude at tjdet;
- 10: sidereal orbital period, in tropical years;
- 11: mean daily motion, in degrees per day;
- 12: tropical period, in years;
- 13: synodic period, in days; negative for the inner planets (Mercury,
  Venus, Aten asteroids) and the Moon, 0 for SE\_EARTH;
- 14: time of the last perihelion passage before tjdet, Julian day number
  (TT);
- 15: perihelion distance;
- 16: aphelion distance.

The attribute serr of the result holds a warning, or \"\" if there is
none.

**Raises:**

- **swisseph3.Error**: for the Sun, a lunar node or apogee (SE\_MEAN\_NODE,
  SE\_TRUE\_NODE, SE\_MEAN\_APOG, SE\_OSCU\_APOG, SE\_INTP\_APOG,
  SE\_INTP\_PERG), a negative body number, or if a position cannot be
  computed, e.g. with a missing ephemeris file.

**Example:**

```python
>>> el = swe.get_orbital_elements(2461000.5, swe.SE_MARS, swe.SEFLG_SWIEPH)
>>> a, e, incl = el[0], el[1], el[2]
```


### orbit\_max\_min\_true\_distance()

```
swisseph3.orbit_max_min_true_distance(tjdet, planet, flags)
```

Calculate the maximum possible distance, the minimum possible distance and
the current distance of a planet, the Earth-Moon barycenter or an
asteroid.

The calculation is geocentric by default, heliocentric with SEFLG\_HELCTR.
Heliocentric values are based on the momentary Kepler ellipse (osculating
orbit) of the body. Geocentric values are based on the Kepler ellipses of
the body and of the Earth-Moon barycenter; this calculation is rather
expensive. For SE\_SUN the values are those of the distance between the Sun
and the Earth-Moon barycenter, for SE\_MOON those of the geocentric orbit
of the Moon.

**Args:**

- **tjdet** (float): Julian day number, Terrestrial Time.
- **planet** (int): body number, e.g. SE\_MARS, SE\_SUN, SE\_MOON, or
  SE\_AST\_OFFSET + the number of an asteroid.
- **flags** (int): an ephemeris flag (SEFLG\_SWIEPH or SEFLG\_JPLEPH), plus
  SEFLG\_HELCTR for heliocentric distances.

**Returns:**

*swisseph3.Result*: the tuple (dmax, dmin, dtrue), in AU

- dmax (float): maximum distance;
- dmin (float): minimum distance;
- dtrue (float): current distance, computed from the same Kepler ellipses
  (it can differ slightly from the distance given by calc()).

The attribute serr of the result holds a warning, or \"\" if there is
none.

**Raises:**

- **swisseph3.Error**: for a body without orbital elements (see
  get\_orbital\_elements()), or if a position cannot be computed.

**Example:**

```python
>>> dmax, dmin, dtrue = swe.orbit_max_min_true_distance(
...     2461000.5, swe.SE_MARS, swe.SEFLG_SWIEPH)
```


## 8 Eclipses, risings, settings, meridian transits, planetary phenomena

### sol\_eclipse\_when\_loc()

```
swisseph3.sol_eclipse_when_loc(tjdut, geopos, flags=SEFLG_SWIEPH, backwards=0)
```

Find the next solar eclipse visible from a given place.

Eclipses during which the Sun stays below the horizon at geopos are
skipped. All times are Universal Time (UT).

**Args:**

- **tjdut** (float): start time of the search, Julian day UT.
- **geopos** (sequence of 3 float): geographic longitude and latitude in
  degrees (east and north positive) and height above sea level in
  meters, from -500 to 25000.
- **flags** (int): ephemeris flag, SEFLG\_SWIEPH or SEFLG\_JPLEPH; other bits
  are ignored. Default: SEFLG\_SWIEPH (2).
- **backwards** (int): 0 to search forward in time, 1 (or True) to search
  backward. Default: 0.

**Returns:**

*swisseph3.Result*: the tuple (retflags, tret, attr)

- retflags (int): the local type of the eclipse, SE\_ECL\_TOTAL,
  SE\_ECL\_ANNULAR or SE\_ECL\_PARTIAL; SE\_ECL\_NONCENTRAL if the eclipse is not
  central on Earth at time tret\[0\]; and the visible phases: SE\_ECL\_VISIBLE,
  SE\_ECL\_MAX\_VISIBLE, SE\_ECL\_1ST\_VISIBLE, SE\_ECL\_2ND\_VISIBLE,
  SE\_ECL\_3RD\_VISIBLE, SE\_ECL\_4TH\_VISIBLE.
- tret (tuple of 10 float): times, Julian day UT, or 0 if the event does
  not occur:

  - 0: maximum eclipse; if the Sun is below the horizon then, the time of
    sunrise or sunset during the eclipse;
  - 1: first contact;
  - 2: second contact;
  - 3: third contact;
  - 4: fourth contact;
  - 5: sunrise (of the lower limb) between first and fourth contact;
  - 6: sunset (of the lower limb) between first and fourth contact;
  - 7 to 9: unused (0).

- attr (tuple of 20 float): attributes of the eclipse at time tret\[0\], as
  for sol\_eclipse\_how().

The attribute serr of the result holds a warning, or \"\" if there is
none.

**Raises:**

- **swisseph3.Error**: on an error, e.g. a height outside -500 to 25000 m, or
  if the positions of Sun and Moon cannot be computed.
- **TypeError**: if geopos is not a sequence of at least 3 numbers.

**Example:**

```python
>>> zurich = (8.55, 47.37, 400)
>>> retflags, tret, attr = swe.sol_eclipse_when_loc(2460676.5, zurich)
>>> first_contact, magnitude = tret[1], attr[8]
```


### sol\_eclipse\_when\_glob()

```
swisseph3.sol_eclipse_when_glob(tjdut, flags=SEFLG_SWIEPH, ecltype=0, backwards=0)
```

Find the next solar eclipse anywhere on Earth.

All times are Universal Time (UT). Call sol\_eclipse\_where() with tret\[0\]
to find the place where the eclipse is maximal, and sol\_eclipse\_when\_loc()
for the circumstances at a given place.

**Args:**

- **tjdut** (float): start time of the search, Julian day UT.
- **flags** (int): ephemeris flag, SEFLG\_SWIEPH or SEFLG\_JPLEPH; other bits
  are ignored. Default: SEFLG\_SWIEPH (2).
- **ecltype** (int): eclipse type wanted, 0 for any type. Recommended:
  SE\_ECL\_TOTAL \| SE\_ECL\_CENTRAL \| SE\_ECL\_NONCENTRAL for a total
  eclipse, SE\_ECL\_ANNULAR \| SE\_ECL\_CENTRAL \| SE\_ECL\_NONCENTRAL for an
  annular one, SE\_ECL\_ANNULAR\_TOTAL \| SE\_ECL\_CENTRAL \|
  SE\_ECL\_NONCENTRAL for an annular-total (hybrid) one, and
  SE\_ECL\_PARTIAL for a partial one. If neither SE\_ECL\_CENTRAL nor
  SE\_ECL\_NONCENTRAL is given, both are implied. Default: 0.
- **backwards** (int): 0 to search forward in time, 1 (or True) to search
  backward. Default: 0.

**Returns:**

*swisseph3.Result*: the tuple (retflags, tret)

- retflags (int): type of the eclipse found: SE\_ECL\_TOTAL, SE\_ECL\_ANNULAR,
  SE\_ECL\_PARTIAL or SE\_ECL\_ANNULAR\_TOTAL, combined with SE\_ECL\_CENTRAL or
  SE\_ECL\_NONCENTRAL.
- tret (tuple of 10 float): times, Julian day UT, or 0 if the event does
  not occur:

  - 0: maximum eclipse;
  - 1: when the eclipse takes place at local apparent noon;
  - 2: begin of the eclipse;
  - 3: end of the eclipse;
  - 4: begin of totality (of the annular phase for an annular eclipse);
  - 5: end of totality (of the annular phase);
  - 6: begin of the center line;
  - 7: end of the center line;
  - 8, 9: unused (0); meant for the times when an annular-total eclipse
    becomes total and annular again.

The attribute serr of the result holds a warning, or \"\" if there is
none.

**Raises:**

- **swisseph3.Error**: on an error, e.g. if the positions of Sun and Moon
  cannot be computed, or for an eclipse type that does not exist:
  SE\_ECL\_PARTIAL \| SE\_ECL\_CENTRAL or
  SE\_ECL\_ANNULAR\_TOTAL \| SE\_ECL\_NONCENTRAL.

**Example:**

```python
>>> retflags, tret = swe.sol_eclipse_when_glob(2460310.5)
>>> is_total = bool(retflags & swe.SE_ECL_TOTAL)
```


### sol\_eclipse\_how()

```
swisseph3.sol_eclipse_how(tjdut, geopos, flags=SEFLG_SWIEPH)
```

Calculate the attributes of a solar eclipse for a given place and time.

As in NASA\'s eclipse catalogs, the umbral quantities (the type of the
eclipse, attr\[1\], attr\[3\], the times of totality, the 2nd and 3rd
contacts) use 0.99916 times the lunar radius; the penumbral ones (attr\[0\],
attr\[2\], the 1st and 4th contacts) use the full radius.

**Args:**

- **tjdut** (float): time, Julian day UT.
- **geopos** (sequence of 3 float): geographic longitude and latitude in
  degrees (east and north positive) and height above sea level in
  meters, from -500 to 25000.
- **flags** (int): ephemeris flag, SEFLG\_SWIEPH or SEFLG\_JPLEPH; other bits
  are ignored. Default: SEFLG\_SWIEPH (2).

**Returns:**

*swisseph3.Result*: the tuple (retflags, attr)

- retflags (int): 0 if no eclipse is visible at geopos (no eclipse, or the
  Sun below the horizon); otherwise the local type SE\_ECL\_TOTAL,
  SE\_ECL\_ANNULAR or SE\_ECL\_PARTIAL, with SE\_ECL\_VISIBLE, and SE\_ECL\_CENTRAL
  or SE\_ECL\_NONCENTRAL for the eclipse on Earth as a whole at tjdut.
- attr (tuple of 20 float):

  - 0: fraction of the solar diameter covered by the Moon; for a total or
    annular eclipse the magnitude as defined by IMCCE;
  - 1: ratio of the lunar diameter to the solar one;
  - 2: fraction of the solar disc covered by the Moon (obscuration); for a
    total eclipse the ratio of the disc areas (more than 1);
  - 3: diameter of the core shadow in km, negative for a total and positive
    for an annular eclipse;
  - 4: azimuth of the Sun in degrees, measured from the south point to the
    west;
  - 5: true altitude of the Sun above the horizon, degrees;
  - 6: apparent altitude of the Sun above the horizon, degrees;
  - 7: elongation of the Moon (distance between the centers of Moon and
    Sun), degrees;
  - 8: magnitude as in NASA\'s catalogs: attr\[1\] for a central total or
    annular eclipse, otherwise the fraction of the solar diameter covered
    (about attr\[0\]);
  - 9: saros series number, or -99999999 if not available;
  - 10: saros series member number, or -99999999 if not available;
  - 11 to 19: unused (0).

  If retflags is 0, elements 0 to 3 and 8 to 10 are 0.

The attribute serr of the result holds a warning, or \"\" if there is
none.

**Raises:**

- **swisseph3.Error**: on an error, e.g. a height outside -500 to 25000 m, or
  if the positions of Sun and Moon cannot be computed.
- **TypeError**: if geopos is not a sequence of at least 3 numbers.

**Example:**

```python
>>> dallas = (-96.8, 32.78, 0)
>>> retflags, attr = swe.sol_eclipse_how(2460409.2622, dallas)
>>> obscuration = attr[2]
```


### sol\_eclipse\_where()

```
swisseph3.sol_eclipse_where(tjdut, flags=SEFLG_SWIEPH)
```

Find the place where a solar eclipse is central, or maximal if it is not
central, at a given time.

To draw the central path of a total or annular eclipse on a map, find the
begin and end of the central phase with sol\_eclipse\_when\_glob(), then call
this function for several times in between. The northern and southern
limits of umbra and penumbra are not implemented yet.

**Args:**

- **tjdut** (float): time, Julian day UT.
- **flags** (int): ephemeris flag, SEFLG\_SWIEPH or SEFLG\_JPLEPH; other bits
  are ignored. Default: SEFLG\_SWIEPH (2).

**Returns:**

*swisseph3.Result*: the tuple (retflags, geopos, attr)

- retflags (int): type of the eclipse: SE\_ECL\_TOTAL, SE\_ECL\_ANNULAR or
  SE\_ECL\_PARTIAL, combined with SE\_ECL\_CENTRAL or SE\_ECL\_NONCENTRAL; 0 if
  there is no solar eclipse at tjdut, and then serr holds a message and the
  other values are not meaningful.
- geopos (tuple of 10 float): 0: geographic longitude and 1: geographic
  latitude of the place, in degrees (east and north positive); 2 to 9:
  unused (0), meant for the limits of umbra and penumbra.
- attr (tuple of 20 float): attributes of the eclipse at that place (at sea
  level), as for sol\_eclipse\_how().

The attribute serr of the result holds a warning, or \"\" if there is
none.

**Raises:**

- **swisseph3.Error**: if the positions of Sun and Moon cannot be computed.

**Example:**

```python
>>> retflags, tret = swe.sol_eclipse_when_glob(2460310.5)
>>> retflags, geopos, attr = swe.sol_eclipse_where(tret[0])
>>> lon, lat = geopos[0], geopos[1]
```


### lun\_occult\_when\_loc()

```
swisseph3.lun_occult_when_loc(tjdut, body, geopos, flags=SEFLG_SWIEPH, backwards=0)
```

Find the next occultation of a planet or a fixed star by the Moon that is
visible from a given place.

An occultation counts as visible if the body is above the horizon during
a part of it, by day or by night; SE\_ECL\_OCC\_BEG\_DAYLIGHT and
SE\_ECL\_OCC\_END\_DAYLIGHT tell whether it begins or ends while the Sun is
above the horizon. With body SE\_SUN the function finds solar eclipses,
like sol\_eclipse\_when\_loc(), but less efficiently. For SE\_ECL\_ONE\_TRY, see
lun\_occult\_when\_glob(). All times are Universal Time (UT).

**Args:**

- **tjdut** (float): start time of the search, Julian day UT.
- **body** (int or str): planet number, e.g. SE\_VENUS, or the name of a
  fixed star, e.g. \"Regulus\" (see fixstar2\_ut()).
- **geopos** (sequence of 3 float): geographic longitude and latitude in
  degrees (east and north positive) and height above sea level in
  meters, from -500 to 25000.
- **flags** (int): ephemeris flag, SEFLG\_SWIEPH or SEFLG\_JPLEPH; other bits
  are ignored. Default: SEFLG\_SWIEPH (2).
- **backwards** (int): 0 to search forward in time, 1 (or True) to search
  backward; SE\_ECL\_ONE\_TRY (32768) may be added. Default: 0.

**Returns:**

*swisseph3.Result*: the tuple (retflags, tret, attr)

- retflags (int): 0 if none was found with SE\_ECL\_ONE\_TRY; otherwise the
  local type SE\_ECL\_TOTAL or SE\_ECL\_PARTIAL (with SE\_SUN also
  SE\_ECL\_ANNULAR); SE\_ECL\_NONCENTRAL if the occultation is not central on
  Earth at time tret\[0\]; the visible phases: SE\_ECL\_VISIBLE,
  SE\_ECL\_MAX\_VISIBLE, SE\_ECL\_1ST\_VISIBLE, SE\_ECL\_2ND\_VISIBLE,
  SE\_ECL\_3RD\_VISIBLE, SE\_ECL\_4TH\_VISIBLE; and SE\_ECL\_OCC\_BEG\_DAYLIGHT,
  SE\_ECL\_OCC\_END\_DAYLIGHT.
- tret (tuple of 10 float): times, Julian day UT, or 0 if the event does
  not occur:

  - 0: maximum occultation;
  - 1: first contact;
  - 2: second contact;
  - 3: third contact;
  - 4: fourth contact;
  - 5: rising of the body (of its lower limb) between first and fourth
    contact;
  - 6: setting of the body (of its lower limb) between first and fourth
    contact;
  - 7 to 9: unused (0).

  For a fixed star, the first contact equals the second and the fourth
  equals the third.

- attr (tuple of 20 float): attributes at time tret\[0\]:

  - 0: fraction of the diameter of the body covered by the Moon
    (magnitude), more than 1 for a total occultation; 1 for a star;
  - 1: ratio of the lunar diameter to that of the body; 0 for a star;
  - 2: fraction of the disc of the body covered by the Moon (obscuration);
    for a total occultation the ratio of the disc areas (more than 1); 1
    for a star;
  - 3: diameter of the core shadow in km, negative for a total occultation;
  - 4: azimuth of the body in degrees, measured from the south point to the
    west;
  - 5: true altitude of the body above the horizon, degrees;
  - 6: apparent altitude of the body above the horizon, degrees;
  - 7: elongation of the Moon (distance between the centers of Moon and
    body), degrees;
  - 8 to 19: unused (0); with SE\_SUN, 8 to 10 as for sol\_eclipse\_how().

The attribute serr of the result holds a warning, or \"\" if there is
none.

**Raises:**

- **swisseph3.Error**: on an error, e.g. an unknown star, a star that the
  Moon never occults (ecliptic latitude beyond 7 degrees), a height
  outside -500 to 25000 m, or if positions cannot be computed.
- **TypeError**: if body is neither an int nor a str, or geopos is not a
  sequence of at least 3 numbers.

**Example:**

```python
>>> zurich = (8.55, 47.37, 400)
>>> jd = 2460676.5
>>> retflags, tret, attr = swe.lun_occult_when_loc(jd, "Regulus", zurich)
```


### lun\_occult\_when\_glob()

```
swisseph3.lun_occult_when_glob(tjdut, body, flags=SEFLG_SWIEPH, ecltype=0, backwards=0)
```

Find the next occultation of a planet or a fixed star by the Moon,
anywhere on Earth.

With body SE\_SUN the function finds solar eclipses, like
sol\_eclipse\_when\_glob(), but less efficiently. All times are Universal
Time (UT).

Occultations of some stars are very rare or do not occur at all. Usually
the function searches until it finds an occultation or reaches the end of
the ephemeris. To avoid long searches, add SE\_ECL\_ONE\_TRY to backwards:
then only the next conjunction of the Moon with the body is checked. If
it is not an occultation, retflags is 0 and tret\[0\] holds a time near the
conjunction; continue from tret\[0\] + 2 (tret\[0\] - 2 when searching
backward).

**Args:**

- **tjdut** (float): start time of the search, Julian day UT.
- **body** (int or str): planet number, e.g. SE\_VENUS, or the name of a
  fixed star, e.g. \"Regulus\" (see fixstar2\_ut()).
- **flags** (int): ephemeris flag, SEFLG\_SWIEPH or SEFLG\_JPLEPH; other bits
  are ignored. Default: SEFLG\_SWIEPH (2).
- **ecltype** (int): occultation type wanted, 0 for any type, or a
  combination of SE\_ECL\_TOTAL, SE\_ECL\_PARTIAL, SE\_ECL\_CENTRAL and
  SE\_ECL\_NONCENTRAL (with SE\_SUN also SE\_ECL\_ANNULAR and
  SE\_ECL\_ANNULAR\_TOTAL), as for sol\_eclipse\_when\_glob().
  Default: 0.
- **backwards** (int): 0 to search forward in time, 1 (or True) to search
  backward; SE\_ECL\_ONE\_TRY (32768) may be added, e.g.
  backwards=SE\_ECL\_ONE\_TRY. Default: 0.

**Returns:**

*swisseph3.Result*: the tuple (retflags, tret)

- retflags (int): type of the occultation found: SE\_ECL\_TOTAL or
  SE\_ECL\_PARTIAL (with SE\_SUN also SE\_ECL\_ANNULAR or SE\_ECL\_ANNULAR\_TOTAL),
  combined with SE\_ECL\_CENTRAL or SE\_ECL\_NONCENTRAL; 0 if none was found
  with SE\_ECL\_ONE\_TRY.
- tret (tuple of 10 float): times, Julian day UT, or 0 if the event does
  not occur:

  - 0: maximum occultation;
  - 1: when the occultation takes place at local apparent noon;
  - 2: begin of the occultation;
  - 3: end of the occultation;
  - 4: begin of the total phase;
  - 5: end of the total phase;
  - 6: begin of the center line;
  - 7: end of the center line;
  - 8, 9: unused (0).

The attribute serr of the result holds a warning, or \"\" if there is
none.

**Raises:**

- **swisseph3.Error**: on an error, e.g. an unknown star, a star that the
  Moon never occults (ecliptic latitude beyond 7 degrees), an
  annular type for a body other than the Sun, or if positions cannot
  be computed.
- **TypeError**: if body is neither an int nor a str.

**Example:**

```python
>>> retflags, tret = swe.lun_occult_when_glob(2460676.5, swe.SE_VENUS)
>>> retflags, tret = swe.lun_occult_when_glob(2460676.5, "Regulus")
```


### lun\_occult\_where()

```
swisseph3.lun_occult_where(tjdut, body, flags=SEFLG_SWIEPH)
```

Find the place where an occultation by the Moon is central, or maximal if
it is not central, at a given time.

This is the place where the occulted body is in the middle of the lunar
disc or closest to it. Because occultations are visible from a very large
area, this is not very interesting information. With body SE\_SUN the
function works like sol\_eclipse\_where().

**Args:**

- **tjdut** (float): time, Julian day UT.
- **body** (int or str): planet number, e.g. SE\_VENUS, or the name of a
  fixed star, e.g. \"Regulus\" (see fixstar2\_ut()).
- **flags** (int): ephemeris flag, SEFLG\_SWIEPH or SEFLG\_JPLEPH; other bits
  are ignored. Default: SEFLG\_SWIEPH (2).

**Returns:**

*swisseph3.Result*: the tuple (retflags, geopos, attr)

- retflags (int): type of the occultation: SE\_ECL\_TOTAL or SE\_ECL\_PARTIAL
  (with SE\_SUN also SE\_ECL\_ANNULAR), combined with SE\_ECL\_CENTRAL or
  SE\_ECL\_NONCENTRAL; 0 if there is no occultation at tjdut, and then serr
  holds a message and the other values are not meaningful.
- geopos (tuple of 10 float): 0: geographic longitude and 1: geographic
  latitude of the place, in degrees (east and north positive); 2 to 9:
  unused (0), meant for the limits of umbra and penumbra.
- attr (tuple of 20 float): attributes at that place (at sea level), as for
  lun\_occult\_when\_loc().

The attribute serr of the result holds a warning, or \"\" if there is
none.

**Raises:**

- **swisseph3.Error**: on an error, e.g. an unknown star, or if positions
  cannot be computed.
- **TypeError**: if body is neither an int nor a str.

**Example:**

```python
>>> retflags, tret = swe.lun_occult_when_glob(2460676.5, swe.SE_VENUS)
>>> retflags, geopos, attr = swe.lun_occult_where(tret[0], swe.SE_VENUS)
```


### lun\_eclipse\_when\_loc()

```
swisseph3.lun_eclipse_when_loc(tjdut, geopos, flags=SEFLG_SWIEPH, backwards=0)
```

Find the next lunar eclipse visible from a given place.

Eclipses during which the Moon stays below the horizon at geopos are
skipped. All times are Universal Time (UT).

**Args:**

- **tjdut** (float): start time of the search, Julian day UT.
- **geopos** (sequence of 3 float): geographic longitude and latitude in
  degrees (east and north positive) and height above sea level in
  meters, from -500 to 25000.
- **flags** (int): ephemeris flag, SEFLG\_SWIEPH or SEFLG\_JPLEPH.
  Default: SEFLG\_SWIEPH (2).
- **backwards** (int): 0 to search forward in time, 1 (or True) to search
  backward. Default: 0.

**Returns:**

*swisseph3.Result*: the tuple (retflags, tret, attr)

- retflags (int): type of the eclipse, SE\_ECL\_TOTAL, SE\_ECL\_PARTIAL or
  SE\_ECL\_PENUMBRAL, and the visible phases: SE\_ECL\_VISIBLE,
  SE\_ECL\_MAX\_VISIBLE, SE\_ECL\_PARTBEG\_VISIBLE, SE\_ECL\_PARTEND\_VISIBLE,
  SE\_ECL\_TOTBEG\_VISIBLE, SE\_ECL\_TOTEND\_VISIBLE, SE\_ECL\_PENUMBBEG\_VISIBLE,
  SE\_ECL\_PENUMBEND\_VISIBLE.
- tret (tuple of 10 float): times, Julian day UT, or 0 if the event does
  not occur or happens while the Moon is below the horizon:

  - 0: maximum eclipse; if the Moon rises after or sets before the maximum,
    the time of moonrise or moonset;
  - 1: unused (0);
  - 2: begin of the partial phase;
  - 3: end of the partial phase;
  - 4: begin of totality;
  - 5: end of totality;
  - 6: begin of the penumbral phase;
  - 7: end of the penumbral phase;
  - 8: moonrise (of the lower limb), if it occurs during the eclipse;
  - 9: moonset (of the lower limb), if it occurs during the eclipse.

- attr (tuple of 20 float): attributes of the eclipse at time tret\[0\], as
  for lun\_eclipse\_how().

The attribute serr of the result holds a warning, or \"\" if there is
none.

**Raises:**

- **swisseph3.Error**: on an error, e.g. a height outside -500 to 25000 m, or
  if the positions of Sun and Moon cannot be computed.
- **TypeError**: if geopos is not a sequence of at least 3 numbers.

**Example:**

```python
>>> zurich = (8.55, 47.37, 400)
>>> retflags, tret, attr = swe.lun_eclipse_when_loc(2460676.5, zurich)
```


### lun\_eclipse\_when()

```
swisseph3.lun_eclipse_when(tjdut, flags=SEFLG_SWIEPH, ecltype=0, backwards=0)
```

Find the next lunar eclipse.

All times are Universal Time (UT). For eclipses visible from a given
place, use lun\_eclipse\_when\_loc().

**Args:**

- **tjdut** (float): start time of the search, Julian day UT.
- **flags** (int): ephemeris flag, SEFLG\_SWIEPH or SEFLG\_JPLEPH; other bits
  are ignored. Default: SEFLG\_SWIEPH (2).
- **ecltype** (int): eclipse type wanted: SE\_ECL\_TOTAL, SE\_ECL\_PARTIAL,
  SE\_ECL\_PENUMBRAL or a combination of them, or 0 for any type.
  Default: 0.
- **backwards** (int): 0 to search forward in time, 1 (or True) to search
  backward. Default: 0.

**Returns:**

*swisseph3.Result*: the tuple (retflags, tret)

- retflags (int): type of the eclipse found: SE\_ECL\_TOTAL, SE\_ECL\_PARTIAL
  or SE\_ECL\_PENUMBRAL.
- tret (tuple of 10 float): times, Julian day UT, or 0 if the event does
  not occur:

  - 0: maximum eclipse;
  - 1: unused (0);
  - 2: begin of the partial phase;
  - 3: end of the partial phase;
  - 4: begin of totality;
  - 5: end of totality;
  - 6: begin of the penumbral phase;
  - 7: end of the penumbral phase;
  - 8, 9: unused (0).

The attribute serr of the result holds a warning, or \"\" if there is
none.

**Raises:**

- **swisseph3.Error**: on an error, e.g. if the positions of Sun and Moon
  cannot be computed, or if ecltype asks only for annular eclipses,
  which do not exist for the Moon.

**Example:**

```python
>>> jd = swe.julday(2025, 1, 1, 0.0)
>>> retflags, tret = swe.lun_eclipse_when(jd, ecltype=swe.SE_ECL_TOTAL)
```


### lun\_eclipse\_how()

```
swisseph3.lun_eclipse_how(tjdut, geopos, flags=SEFLG_SWIEPH)
```

Calculate the attributes of a lunar eclipse at a given time.

The magnitudes do not depend on the place; geopos is used for the
position of the Moon in the sky and for the visibility.

**Args:**

- **tjdut** (float): time, Julian day UT.
- **geopos** (sequence of 3 float): geographic longitude and latitude in
  degrees (east and north positive) and height above sea level in
  meters, from -500 to 25000.
- **flags** (int): ephemeris flag, SEFLG\_SWIEPH or SEFLG\_JPLEPH.
  Default: SEFLG\_SWIEPH (2).

**Returns:**

*swisseph3.Result*: the tuple (retflags, attr)

- retflags (int): SE\_ECL\_TOTAL, SE\_ECL\_PARTIAL or SE\_ECL\_PENUMBRAL; 0 if
  there is no eclipse at tjdut, or if the Moon is below the horizon at
  geopos.
- attr (tuple of 20 float):

  - 0: umbral magnitude;
  - 1: penumbral magnitude;
  - 2, 3: unused (0);
  - 4: azimuth of the Moon in degrees, measured from the south point to the
    west;
  - 5: true altitude of the Moon above the horizon, degrees;
  - 6: apparent altitude of the Moon above the horizon, degrees;
  - 7: distance of the Moon from opposition, degrees (0 if there is no
    eclipse);
  - 8: umbral magnitude (= attr\[0\]);
  - 9: saros series number, or -99999999 if not available;
  - 10: saros series member number, or -99999999 if not available;
  - 11 to 19: unused (0).

The attribute serr of the result holds a warning, or \"\" if there is
none.

**Raises:**

- **swisseph3.Error**: on an error, e.g. a height outside -500 to 25000 m, or
  if the positions of Sun and Moon cannot be computed.
- **TypeError**: if geopos is not a sequence of at least 3 numbers.

**Example:**

```python
>>> retflags, tret = swe.lun_eclipse_when(2460676.5)
>>> retflags, attr = swe.lun_eclipse_how(tret[0], (-74.0, 40.7, 10))
```


### rise\_trans()

```
swisseph3.rise_trans(tjdut, body, rsmi, geopos, atpress=0.0, attemp=0.0, flags=SEFLG_SWIEPH)
```

Calculate the time of the next rising, setting or meridian transit of a
planet or a fixed star.

A rising is returned if at tjdut the body is below the horizon and rises
before its next culmination, or if it is above the horizon and rises
between its next lower and upper culminations; likewise for settings.
For a body with changing declination, the culmination is not exactly the
meridian transit.

By default, the rising or setting of the upper limb of the disc is
computed, with refraction, as in astronomical almanacs. Hindu astrology
uses the center of the disc, without refraction, and the geocentric
position without ecliptic latitude: add SE\_BIT\_HINDU\_RISING to rsmi.

**Args:**

- **tjdut** (float): start time of the search, Julian day UT.
- **body** (int or str): planet number, e.g. SE\_SUN, or the name of a fixed
  star, e.g. \"Sirius\" (see fixstar2\_ut()).
- **rsmi** (int): the event wanted: SE\_CALC\_RISE, SE\_CALC\_SET,
  SE\_CALC\_MTRANSIT (upper meridian transit, southern for northern
  geographic latitudes) or SE\_CALC\_ITRANSIT (lower meridian transit,
  below the horizon); 0 means SE\_CALC\_RISE. These bits may be added
  for risings and settings:

  - SE\_BIT\_DISC\_CENTER: rising or setting of the center of the disc;
  - SE\_BIT\_DISC\_BOTTOM: rising or setting of the lower limb;
  - SE\_BIT\_NO\_REFRACTION: ignore refraction;
  - SE\_BIT\_FIXED\_DISC\_SIZE: ignore the effect of the distance on the size
    of the disc (Sun and Moon);
  - SE\_BIT\_GEOCTR\_NO\_ECL\_LAT (128): use the geocentric (not topocentric)
    position of the body and ignore its ecliptic latitude;
  - SE\_BIT\_ASTROLOGICAL\_RISING (768): SE\_BIT\_DISC\_CENTER \|
    SE\_BIT\_NO\_REFRACTION;
  - SE\_BIT\_HINDU\_RISING (896): SE\_BIT\_DISC\_CENTER \|
    SE\_BIT\_NO\_REFRACTION \| SE\_BIT\_GEOCTR\_NO\_ECL\_LAT, risings as in Hindu
    astrology;
  - SE\_BIT\_CIVIL\_TWILIGHT, SE\_BIT\_NAUTIC\_TWILIGHT, SE\_BIT\_ASTRO\_TWILIGHT:
    with body SE\_SUN, begin (SE\_CALC\_RISE) or end (SE\_CALC\_SET) of civil,
    nautical or astronomical twilight, when the center of the Sun is 6,
    12 or 18 degrees below the horizon.
- **geopos** (sequence of 3 float): geographic longitude and latitude in
  degrees (east and north positive) and height above sea level in
  meters.
- **atpress** (float): atmospheric pressure in mbar (hPa); 0 means: estimate
  it from the height geopos\[2\] (1013.25 at sea level). Default: 0.0.
- **attemp** (float): atmospheric temperature in degrees Celsius.
  Default: 0.0.
- **flags** (int): ephemeris flag, SEFLG\_SWIEPH or SEFLG\_JPLEPH.
  Default: SEFLG\_SWIEPH (2).

**Returns:**

*swisseph3.Result*: the tuple (res, tret)

- res (int): 0 if the event was found; -2 if a rising or setting was not
  found because the body is circumpolar (then serr holds a message).
- tret (tuple of 10 float): 0: time of the event, Julian day UT, or 0 if
  not found; 1 to 9: unused (0).

The attribute serr of the result holds a warning, or \"\" if there is
none.

**Raises:**

- **swisseph3.Error**: on an error, e.g. an unknown star or a missing
  ephemeris file.
- **TypeError**: if body is neither an int nor a str, or geopos is not a
  sequence of at least 3 numbers.

**Example:**

```python
>>> zurich = (8.55, 47.37, 400)
>>> jd = swe.julday(2025, 6, 1, 0.0)
>>> res, tret = swe.rise_trans(jd, swe.SE_SUN, swe.SE_CALC_RISE, zurich)
>>> sunrise = tret[0]
```


### rise\_trans\_true\_hor()

```
swisseph3.rise_trans_true_hor(tjdut, body, rsmi, geopos, atpress=0.0, attemp=0.0, horhgt=0.0, flags=SEFLG_SWIEPH)
```

Calculate the time of the next rising, setting or meridian transit of a
planet or a fixed star, for a local horizon of a given altitude.

Works like rise\_trans(), with the additional argument horhgt, the altitude
of the local horizon at the point where the body rises or sets. Side
effect: unless SE\_BIT\_GEOCTR\_NO\_ECL\_LAT is set in rsmi, geopos becomes the
observer position for topocentric calculations, as with set\_topo().

**Args:**

- **tjdut** (float): start time of the search, Julian day UT.
- **body** (int or str): planet number, e.g. SE\_SUN, or the name of a fixed
  star, e.g. \"Sirius\" (see fixstar2\_ut()).
- **rsmi** (int): the event wanted and options, as for rise\_trans(). For
  twilight (SE\_BIT\_CIVIL\_TWILIGHT etc.), horhgt is ignored.
- **geopos** (sequence of 3 float): geographic longitude and latitude in
  degrees (east and north positive) and height above sea level in
  meters, from -500 to 25000.
- **atpress** (float): atmospheric pressure in mbar (hPa); 0 means: estimate
  it from the height geopos\[2\] (1013.25 at sea level). Default: 0.0.
- **attemp** (float): atmospheric temperature in degrees Celsius.
  Default: 0.0.
- **horhgt** (float): altitude of the local horizon in degrees at the point
  where the body rises or sets; -100 means the dip of the horizon
  for the height geopos\[2\], i.e. the horizon of the sea.
  Default: 0.0.
- **flags** (int): ephemeris flag, SEFLG\_SWIEPH or SEFLG\_JPLEPH.
  Default: SEFLG\_SWIEPH (2).

**Returns:**

*swisseph3.Result*: the tuple (res, tret), as for rise\_trans().
The attribute serr of the result holds a warning, or \"\" if there is
none.

**Raises:**

- **swisseph3.Error**: on an error, e.g. an unknown star, a height outside
  -500 to 25000 m, or a missing ephemeris file.
- **TypeError**: if body is neither an int nor a str, or geopos is not a
  sequence of at least 3 numbers.

**Example:**

```python
>>> zurich = (8.55, 47.37, 400)
>>> jd = swe.julday(2025, 6, 1, 0.0)
>>> res, tret = swe.rise_trans_true_hor(jd, swe.SE_SUN, swe.SE_CALC_RISE,
...                                     zurich, horhgt=2.0)
```


### pheno\_ut()

```
swisseph3.pheno_ut(tjdut, planet, flags=SEFLG_SWIEPH)
```

Calculate phase angle, phase, elongation, apparent diameter and apparent
magnitude of a planet, for a time in Universal Time (UT).

This works for the Sun, the Moon, the planets and asteroids. The lunar
magnitude is quite a complicated thing, whereas the algorithm is very
simple: the phase of the Moon and its distances from Earth and Sun are
considered, but no other factors.

**Args:**

- **tjdut** (float): Julian day number, Universal Time.
- **planet** (int): body number, e.g. SE\_VENUS, SE\_MOON, or SE\_AST\_OFFSET +
  the number of an asteroid.
- **flags** (int): ephemeris flag (SEFLG\_SWIEPH or SEFLG\_JPLEPH), optionally
  combined with SEFLG\_TRUEPOS, SEFLG\_J2000, SEFLG\_NONUT,
  SEFLG\_NOGDEFL, SEFLG\_NOABERR or SEFLG\_TOPOCTR (observer position
  from set\_topo()); other bits, also SEFLG\_HELCTR, are ignored.
  Default: SEFLG\_SWIEPH (2).

**Returns:**

*swisseph3.Result*: the tuple attr of 20 float:

- 0: phase angle (angle Earth-planet-Sun), degrees;
- 1: phase (illuminated fraction of the disc);
- 2: elongation of the planet, degrees;
- 3: apparent diameter of the disc, degrees;
- 4: apparent magnitude;
- 5: horizontal parallax of the Moon, degrees (topocentric with
  SEFLG\_TOPOCTR); 0 for other bodies;
- 6 to 19: unused (0).

For the Sun, elements 0 to 2 are 0.

The attribute serr of the result holds a warning, or \"\" if there is
none.

**Raises:**

- **swisseph3.Error**: on an error, e.g. an illegal body number or a missing
  ephemeris file.

**Example:**

```python
>>> attr = swe.pheno_ut(2460676.5, swe.SE_VENUS)
>>> phase, magnitude = attr[1], attr[4]
```


### pheno()

```
swisseph3.pheno(tjdet, planet, flags=SEFLG_SWIEPH)
```

Calculate phase angle, phase, elongation, apparent diameter and apparent
magnitude of a planet, for a time in Terrestrial Time (TT).

pheno() works like pheno\_ut(), but expects Terrestrial Time, where
tjdet = tjdut + deltat(tjdut).

**Args:**

- **tjdet** (float): Julian day number, Terrestrial Time.
- **planet** (int): body number, e.g. SE\_VENUS, SE\_MOON, or SE\_AST\_OFFSET +
  the number of an asteroid.
- **flags** (int): bit flags, as for pheno\_ut(). Default: SEFLG\_SWIEPH (2).

**Returns:**

*swisseph3.Result*: the tuple attr of 20 float, as for pheno\_ut().
The attribute serr of the result holds a warning, or \"\" if there is
none.

**Raises:**

- **swisseph3.Error**: on an error, e.g. an illegal body number or a missing
  ephemeris file.

**Example:**

```python
>>> attr = swe.pheno(2460676.5, swe.SE_MARS)
```


### azalt()

```
swisseph3.azalt(tjdut, flag, geopos, atpress, attemp, xin)
```

Calculate the horizontal coordinates (azimuth and altitude) of a body from
its ecliptic or equatorial coordinates.

The apparent altitude depends on the atmospheric pressure and temperature;
if only the true altitude is needed, any values may be given. If the body
is below the horizon, also taking into account the dip of the horizon for
an observer above sea level (see set\_lapse\_rate()), the apparent altitude
equals the true altitude.

**Args:**

- **tjdut** (float): Julian day number, Universal Time.
- **flag** (int): SE\_ECL2HOR (0) if xin holds ecliptic longitude and
  latitude, SE\_EQU2HOR (1) if it holds right ascension and
  declination.
- **geopos** (sequence of 3 float): geographic longitude and latitude in
  degrees (east and north positive) and height above sea level in
  meters.
- **atpress** (float): atmospheric pressure in mbar (hPa); 0 means: estimate
  it from the height geopos\[2\] (1013.25 at sea level).
- **attemp** (float): atmospheric temperature in degrees Celsius.
- **xin** (sequence of 3 float): position of the body in degrees, ecliptic
  or equatorial according to flag; the third value (distance) is not
  used, but must be given.

**Returns:**

*tuple of 3 float*: azimuth, true altitude and apparent (refracted) altitude,
in degrees. The azimuth is measured from the south point to the west (south
0, west 90, north 180, east 270).

**Raises:**

- **TypeError**: if geopos or xin is not a sequence of at least 3 numbers.

**Example:**

```python
>>> jd, zurich = 2460828.0, (8.55, 47.37, 400)
>>> xx, retflags = swe.calc_ut(jd, swe.SE_SUN)
>>> az, alt, appalt = swe.azalt(jd, swe.SE_ECL2HOR, zurich, 0, 10, xx)
```


### set\_lapse\_rate()

```
swisseph3.set_lapse_rate(lrate)
```

Set the lapse rate of the atmosphere, used for the dip of the horizon.

The lapse rate dT/dh (in K/m) determines, together with pressure and
temperature, the dip of the horizon for an observer above sea level. The
value set here is used by azalt(), to decide whether a body is above the
visible horizon and refracted, and by rise\_trans\_true\_hor() with
horhgt=-100. The default is 0.0065. refrac\_extended() takes the lapse rate
as an argument instead.

**Args:**

- **lrate** (float): lapse rate in K/m.

**Returns:**

None

**Example:**

```python
>>> swe.set_lapse_rate(0.0065)
```


### azalt\_rev()

```
swisseph3.azalt_rev(tjdut, flag, geopos, azimuth, true_altitude)
```

Calculate ecliptic or equatorial coordinates from azimuth and true
altitude.

This is not precisely the reverse of azalt(): it expects the true
altitude. If only an apparent altitude is known, compute the true altitude
first with refrac().

**Args:**

- **tjdut** (float): Julian day number, Universal Time.
- **flag** (int): SE\_HOR2ECL (0) for ecliptic or SE\_HOR2EQU (1) for
  equatorial coordinates.
- **geopos** (sequence of 3 float): geographic longitude and latitude in
  degrees (east and north positive) and height above sea level in
  meters (the height is not used).
- **azimuth** (float): azimuth in degrees, measured from the south point to
  the west.
- **true\_altitude** (float): true altitude above the horizon in degrees.

**Returns:**

*tuple of 2 float*: ecliptic longitude and latitude (SE\_HOR2ECL) or right
ascension and declination (SE\_HOR2EQU), in degrees.

**Raises:**

- **TypeError**: if geopos is not a sequence of at least 3 numbers.

**Example:**

```python
>>> lon, lat = swe.azalt_rev(2460828.0, swe.SE_HOR2ECL,
...                          (8.55, 47.37, 400), 90.0, 20.0)
```


### refrac()

```
swisseph3.refrac(alt, atpress, attemp, flag)
```

Convert a true altitude into an apparent altitude, or vice versa.

The refraction depends on the atmospheric pressure and temperature at the
place of the observer. This function does not handle negative apparent
altitudes: if the converted altitude would be 0 or negative, the input
value is returned. For observers above sea level, where bodies can be
visible below the geometric horizon, use refrac\_extended().

**Args:**

- **alt** (float): altitude above the horizon in degrees, true or apparent
  according to flag.
- **atpress** (float): atmospheric pressure in mbar (hPa); 0 means no
  refraction.
- **attemp** (float): atmospheric temperature in degrees Celsius.
- **flag** (int): SE\_TRUE\_TO\_APP (0) to convert a true altitude into an
  apparent one, SE\_APP\_TO\_TRUE (1) for the reverse.

**Returns:**

*float*: the converted altitude in degrees.

**Example:**

```python
>>> app_alt = swe.refrac(0.5, 1013.25, 15, swe.SE_TRUE_TO_APP)
```


### refrac\_extended()

```
swisseph3.refrac_extended(alt, geoalt, atpress, attemp, lapserate, flag)
```

Convert a true altitude into an apparent altitude, or vice versa, also for
observers above sea level.

Unlike refrac(), this function handles negative apparent altitudes. For an
observer above sea level, the ideal horizon (as seen e.g. from an airplane
over the ocean with a clear sky) is lower than the geometric horizon by
the dip of the horizon, and bodies are visible down to it.

**Args:**

- **alt** (float): altitude of the body above the geometric horizon (the
  plane perpendicular to gravity) in degrees, true or apparent
  according to flag.
- **geoalt** (float): height of the observer above sea level in meters.
- **atpress** (float): atmospheric pressure in mbar (hPa).
- **attemp** (float): atmospheric temperature in degrees Celsius.
- **lapserate** (float): lapse rate of the atmosphere, dT/dh in K/m, e.g.
  0.0065 (see set\_lapse\_rate()).
- **flag** (int): SE\_TRUE\_TO\_APP (0) to convert a true altitude into an
  apparent one, SE\_APP\_TO\_TRUE (1) for the reverse.

**Returns:**

*tuple*: (alt2, dret)

- alt2 (float): the converted altitude in degrees; the input value if the
  body is below the ideal horizon.
- dret (tuple of 4 float), in degrees:

  - 0: true altitude, or the input value if not possible;
  - 1: apparent altitude, or the input value if not possible;
  - 2: refraction;
  - 3: dip of the horizon (0 or negative).

  The body is above the horizon if dret\[0\] and dret\[1\] differ.

**Example:**

```python
>>> alt2, dret = swe.refrac_extended(-0.5, 1000, 1013.25, 10, 0.0065,
...                                  swe.SE_TRUE_TO_APP)
```


### heliacal\_ut()

```
swisseph3.heliacal_ut(tjdut, geopos, atmo, observer, objname, eventtype, flags)
```

Find the next heliacal rising or setting, or a related visibility event,
of a planet or a fixed star.

The search starts at tjdut. The function works between the geographic
latitudes 60 south and 60 north. Strange phenomena occur especially at high
latitudes and with circumpolar objects; such cases can best be studied
with vis\_limit\_mag().

**Args:**

- **tjdut** (float): start time of the search, Julian day UT.
- **geopos** (sequence of 3 float): geographic longitude and latitude in
  degrees (east and north positive) and height of the eye above sea
  level in meters, from -500 to 25000.
- **atmo** (sequence of 4 float): atmospheric conditions:

  - 0: pressure in mbar (hPa);
  - 1: temperature in degrees Celsius;
  - 2: relative humidity in percent;
  - 3: if 1 or more, the meteorological range in km; if between 0 and 1,
    the total atmospheric coefficient (ktot); if 0, ktot is calculated
    from the other values.

  If all values are 0, defaults are used: pressure 1013.25, temperature
  15, relative humidity 40, adjusted to the height of the observer.
- **observer** (sequence of 6 float): the observer:

  - 0: age in years (0 means 36);
  - 1: Snellen ratio of the eyes (0 means 1, normal);
  - 2: 0 = monocular, 1 = binocular;
  - 3: telescope magnification (0 means naked eye, binocular; 1 = naked
    eye);
  - 4: optical aperture (telescope diameter) in mm;
  - 5: optical transmission.

  Elements 2 to 5 are used only with SE\_HELFLAG\_OPTICAL\_PARAMS.
- **objname** (str): name of the object: \"moon\", \"mercury\", \"venus\", \"mars\",
  \"jupiter\", \"saturn\", \"uranus\", \"neptune\" (in upper or lower case;
  Pluto is not recognized), the number of an asteroid as a string,
  or the name of a fixed star, e.g. \"Sirius\".
- **eventtype** (int): SE\_HELIACAL\_RISING (1, = SE\_MORNING\_FIRST): morning
  first, for all visible planets and stars; SE\_HELIACAL\_SETTING (2,
  = SE\_EVENING\_LAST): evening last, for all visible planets and
  stars; SE\_EVENING\_FIRST (3): evening first, and SE\_MORNING\_LAST
  (4): morning last, for Mercury, Venus and the Moon.
- **flags** (int): ephemeris flag (SEFLG\_SWIEPH or SEFLG\_JPLEPH), optionally
  with SE\_HELFLAG\_OPTICAL\_PARAMS (for optical instruments, see
  observer), SE\_HELFLAG\_NO\_DETAILS (only the date, a bit faster),
  SE\_HELFLAG\_VISLIM\_DARK (as if the Sun were at the nadir),
  SE\_HELFLAG\_VISLIM\_NOMOON (as if the Moon were at the nadir, i.e.
  without its disturbing light; useful for the heliacal date of an
  epoch rather than of a particular year).

**Returns:**

*swisseph3.Result*: the tuple (start, optimum, end), Julian days UT:

- start (float): begin of visibility;
- optimum (float): optimum visibility, 0 with SE\_HELFLAG\_NO\_DETAILS;
- end (float): end of visibility, 0 with SE\_HELFLAG\_NO\_DETAILS.

The attribute serr of the result holds a warning, or \"\" if there is
none.

**Raises:**

- **swisseph3.Error**: on an error, e.g. objname \"sun\", an event type that
  does not exist for the object, an unknown star, a height outside
  -500 to 25000 m, if no event is found within 5 synodic periods, or
  beyond the latitude 90 - obliquity - 0.6 degrees (about 66 degrees
  north or south), where the Sun does not rise or set on some days
  (since Swiss Ephemeris 3.00.01).
- **TypeError**: if geopos, atmo or observer is not a sequence of at least 3,
  4 or 6 numbers.

**Example:**

```python
>>> zurich = (8.55, 47.37, 400)
>>> atmo, observer = (1013.25, 15, 50, 0), (36, 1, 0, 0, 0, 0)
>>> start, opt, end = swe.heliacal_ut(2460676.5, zurich, atmo, observer,
...     "venus", swe.SE_HELIACAL_RISING, swe.SEFLG_SWIEPH)
```


### vis\_limit\_mag()

```
swisseph3.vis_limit_mag(tjdut, geopos, atmo, observer, objname, flags)
```

Calculate the limiting visual magnitude in dark skies, to find out whether
an object is visible.

If the magnitude of the object (e.g. from pheno\_ut()) is smaller than the
limiting magnitude dret\[0\], the object is visible.

**Args:**

- **tjdut** (float): time, Julian day UT.
- **geopos** (sequence of 3 float): geographic position, as for
  heliacal\_ut().
- **atmo** (sequence of 4 float): atmospheric conditions, as for
  heliacal\_ut().
- **observer** (sequence of 6 float): the observer, as for heliacal\_ut().
- **objname** (str): name of a planet (not the Sun) or a fixed star, as for
  heliacal\_ut().
- **flags** (int): bit flags, as for heliacal\_ut().

**Returns:**

*swisseph3.Result*: the tuple (res, dret)

- res (int): -2 if the object is below the horizon (then dret\[0\] is -100
  and serr holds a message); otherwise 0 for photopic vision, or a
  combination of 1 (SE\_SCOTOPIC\_FLAG, scotopic vision) and 2
  (SE\_MIXEDOPIC\_FLAG, near the limit between photopic and scotopic vision).
- dret (tuple of 10 float):

  - 0: limiting visual magnitude; the object is visible if this is greater
    than its magnitude;
  - 1: altitude of the object, degrees;
  - 2: azimuth of the object, degrees;
  - 3: altitude of the Sun, degrees (-90 with SE\_HELFLAG\_VISLIM\_DARK);
  - 4: azimuth of the Sun, degrees;
  - 5: altitude of the Moon, degrees (-90 with SE\_HELFLAG\_VISLIM\_DARK or
    SE\_HELFLAG\_VISLIM\_NOMOON, or if the object is the Moon);
  - 6: azimuth of the Moon, degrees;
  - 7: magnitude of the object;
  - 8, 9: unused (0).

The attribute serr of the result holds a warning, or \"\" if there is
none.

**Raises:**

- **swisseph3.Error**: on an error, e.g. objname \"sun\" or an unknown star.
- **TypeError**: if geopos, atmo or observer is not a sequence of at least 3,
  4 or 6 numbers.

**Example:**

```python
>>> zurich = (8.55, 47.37, 400)
>>> atmo, observer = (1013.25, 15, 50, 0), (36, 1, 0, 0, 0, 0)
>>> res, dret = swe.vis_limit_mag(2460760.7, zurich, atmo, observer,
...     "venus", swe.SEFLG_SWIEPH)
>>> visible = dret[0] > dret[7]
```


### heliacal\_pheno\_ut()

```
swisseph3.heliacal_pheno_ut(tjdut, geopos, atmo, observer, objname, eventtype, flags)
```

Calculate data related to the heliacal rising or setting of a planet or a
fixed star at a given time.

This function does not find heliacal events; it provides additional data,
mostly used for tests. To find heliacal risings and settings, use
heliacal\_ut().

**Args:**

- **tjdut** (float): time, Julian day UT, e.g. of an event found with
  heliacal\_ut().
- **geopos** (sequence of 3 float): geographic position, as for
  heliacal\_ut().
- **atmo** (sequence of 4 float): atmospheric conditions, as for
  heliacal\_ut().
- **observer** (sequence of 6 float): the observer, as for heliacal\_ut().
- **objname** (str): name of a planet or a fixed star, as for heliacal\_ut().
- **eventtype** (int): event type, as for heliacal\_ut().
- **flags** (int): bit flags, as for heliacal\_ut().

**Returns:**

*swisseph3.Result*: a tuple of 50 float; angles in degrees, times as Julian
day UT, 99999999.0 (TJD\_INVALID) for a time that is not available; the
names in parentheses are those of the manual:

- 0: topocentric altitude of the object, unrefracted (AltO);
- 1: apparent altitude of the object, refracted (AppAltO);
- 2: geocentric altitude of the object (GeoAltO);
- 3: azimuth of the object (AziO);
- 4: topocentric altitude of the Sun (AltS);
- 5: azimuth of the Sun (AziS);
- 6: actual topocentric arcus visionis (TAVact);
- 7: actual geocentric arcus visionis (ARCVact);
- 8: actual difference between the azimuths of object and Sun (DAZact);
- 9: actual difference in longitude between object and Sun (ARCLact);
- 10: extinction coefficient (kact);
- 11: smallest topocentric arcus visionis (minTAV);
- 12: first time the object is visible, according to VR (TfirstVR);
- 13: optimum time the object is visible, according to VR (TbVR);
- 14: last time the object is visible, according to VR (TlastVR);
- 15: best time the object is visible, according to Yallop (TbYallop);
- 16: crescent width of the Moon (WMoon);
- 17: q-test value of Yallop (qYal);
- 18: q-test criterion of Yallop (qCrit);
- 19: parallax of the object (ParO);
- 20: magnitude of the object (Magn);
- 21: rising time (eventtype 1 or 4) or setting time (2 or 3) of the object
  (RiseO);
- 22: rising or setting time of the Sun (RiseS);
- 23: element 21 minus element 22, days (Lag);
- 24: duration of visibility, days (TvisVR);
- 25: crescent length of the Moon (LMoon);
- 26: elongation of the object from the Sun;
- 27: illuminated fraction of the disc in percent (100 for a star);
- 28 to 49: unused (0).

Elements 16 to 18 and 25 are 0 for objects other than the Moon.

The attribute serr of the result holds a warning, or \"\" if there is
none.

**Raises:**

- **swisseph3.Error**: on an error, e.g. an unknown star or a height outside
  -500 to 25000 m.
- **TypeError**: if geopos, atmo or observer is not a sequence of at least 3,
  4 or 6 numbers.

**Example:**

```python
>>> zurich = (8.55, 47.37, 400)
>>> atmo, observer = (1013.25, 15, 50, 0), (36, 1, 0, 0, 0, 0)
>>> dret = swe.heliacal_pheno_ut(2460760.695, zurich, atmo, observer,
...     "venus", swe.SE_HELIACAL_RISING, swe.SEFLG_SWIEPH)
```


## 9 Date and time conversion functions

### julday()

```
swisseph3.julday(year, month, day, hour=12.0, cal=SE_GREG_CAL)
```

Convert a calendar date and time into a Julian day number.

The Julian day number counts days and fractions of days since 1 January
-4712 at noon (Julian calendar); midnight always has the fraction .5, e.g.
1 January 1900, 0:00 is Julian day 2415020.5. Astronomical functions such
as calc\_ut() take their time as a Julian day number. If hour is Universal
Time (UT), the result is a Julian day number in UT, as needed by calc\_ut()
and houses().

julday() does not check the date; date\_conversion() also checks whether
the date is legal. Years before 1 CE use astronomical numbering: year 0 is
1 BCE, year -1 is 2 BCE, etc.

**Args:**

- **year** (int): year.
- **month** (int): month, 1 to 12.
- **day** (int): day of the month.
- **hour** (float): time of day in hours, decimal with fraction, e.g. 13.5
  for 13:30. Default: 12.0 (noon).
- **cal** (int): calendar of the date, SE\_GREG\_CAL (1) for the Gregorian or
  SE\_JUL\_CAL (0) for the Julian calendar. Default: SE\_GREG\_CAL (1).

**Returns:**

*float*: Julian day number.

**Raises:**

- **ValueError**: if cal is not SE\_GREG\_CAL or SE\_JUL\_CAL.

**Example:**

```python
>>> swe.julday(1900, 1, 1, 0.0)
2415020.5
>>> tjdut = swe.julday(2026, 11, 29, 13.5)
```


### date\_conversion()

```
swisseph3.date_conversion(year, month, day, hour=12.0, cal=b'g')
```

Convert a calendar date and time into a Julian day number, and check
whether the date is legal.

date\_conversion() works like julday(), but checks in addition whether the
date is legal. An illegal date is still converted: e.g. 32 January 1993
gives the Julian day number of 1 February 1993, which is returned as the
corrected date. An hour below 0, or of 24 or more, moves the date to
another day and so also makes it illegal. Years before 1 CE use
astronomical numbering: year 0 is 1 BCE, year -1 is 2 BCE, etc.

**Args:**

- **year** (int): year.
- **month** (int): month, 1 to 12.
- **day** (int): day of the month.
- **hour** (float): time of day in hours, decimal with fraction. Default:
  12.0 (noon).
- **cal** (bytes): calendar of the date, b\'g\' for the Gregorian or b\'j\' for
  the Julian calendar. Default: b\'g\'.

**Returns:**

*tuple*: (isvalid, jd, date)

- isvalid (bool): True if the date is legal, else False;
- jd (float): Julian day number;
- date (tuple): (year, month, day, hour) as returned by revjul(): the input
  date if it is legal, else the corrected date.

**Raises:**

- **TypeError**: if cal is not a bytes object of length 1, e.g. the str \"g\".
- **ValueError**: if cal is not b\'g\' or b\'j\'.

**Example:**

```python
>>> swe.date_conversion(1993, 1, 32, 0.0)
(False, 2449019.5, (1993, 2, 1, 0.0))
```


### revjul()

```
swisseph3.revjul(jd, cal=SE_GREG_CAL)
```

Convert a Julian day number into a calendar date and time.

revjul() is the reverse of julday(). Years before 1 CE use astronomical
numbering: year 0 is 1 BCE, year -1 is 2 BCE, etc.

**Args:**

- **jd** (float): Julian day number.
- **cal** (int): calendar of the result, SE\_GREG\_CAL (1) for the Gregorian
  or SE\_JUL\_CAL (0) for the Julian calendar. Default: SE\_GREG\_CAL
  (1).

**Returns:**

*tuple*: (year, month, day, hour)

- year (int): year;
- month (int): month, 1 to 12;
- day (int): day of the month;
- hour (float): time of day in hours, decimal with fraction, 0 to below 24.

**Raises:**

- **ValueError**: if cal is not SE\_GREG\_CAL or SE\_JUL\_CAL.

**Example:**

```python
>>> swe.revjul(2415020.5)
(1900, 1, 1, 0.0)
>>> year, month, day, hour = swe.revjul(2451545.0, swe.SE_JUL_CAL)
```


### utc\_time\_zone()

```
swisseph3.utc_time_zone(year, month, day, hour, minutes, seconds, offset)
```

Convert local civil time to UTC, or UTC to local civil time.

Not recommended, like the other UTC functions (see utc\_to\_jd()): compute
the Julian day number with julday() from the time in Universal Time, i.e.
the civil time minus the time zone offset in hours.

Swiss Ephemeris has no information about time zones; the time zone offset
must be found from other sources, e.g. the tz database. The date is taken
in the Gregorian calendar. A leap second (seconds 60 to below 61) is kept
in the result.

**Args:**

- **year** (int): year.
- **month** (int): month, 1 to 12.
- **day** (int): day of the month.
- **hour** (int): hour, 0 to 23.
- **minutes** (int): minutes, 0 to 59.
- **seconds** (float): seconds, decimal with fraction.
- **offset** (float): time zone offset in hours, positive east of Greenwich,
  negative west of it. Pass +offset to convert local time to UTC,
  -offset to convert UTC to local time.

**Returns:**

*tuple*: (year, month, day, hour, minutes, seconds), the converted date and
time; all elements are int except seconds (float).

**Example:**

```python
>>> swe.utc_time_zone(2026, 11, 29, 14, 30, 0.0, 5.5)
(2026, 11, 29, 9, 0, 0.0)
>>> swe.utc_time_zone(2026, 11, 29, 9, 0, 0.0, -5.5)
(2026, 11, 29, 14, 30, 0.0)
```


### utc\_to\_jd()

```
swisseph3.utc_to_jd(year, month, day, hour, minutes, seconds, cal=SE_GREG_CAL)
```

Convert a date and time in UTC into Julian day numbers in TT and UT1.

Not recommended: use julday() instead, with the time in Universal Time
(the civil time minus the time zone offset), and revjul() for the reverse.
For past dates, julday() differs from utc\_to\_jd() by less than 1 second.
For future dates the difference grows (about 6 seconds in 2050 and 24
seconds in 2100 with the Delta T of Swiss Ephemeris), because UTC no
longer follows the rotation of the Earth: no leap second has been inserted
since 31 December 2016, and from 2027 UTC may differ from UT1 by up to one
hour.

utc\_to\_jd() does about the same as julday(), but its input is Coordinated
Universal Time (UTC), the time of clocks, and it returns both Julian day
numbers needed: Terrestrial Time (TT) for calc() and the other functions
that expect TT, and Universal Time (UT1) for calc\_ut(), houses() and the
other functions that expect UT.

All leap seconds are built in; the last one was inserted on 31 December
2016. Before 1972, the input time is taken as UT1. Swiss Ephemeris has no
information about time zones: convert local time to UTC first with
utc\_time\_zone().

**Args:**

- **year** (int): year.
- **month** (int): month, 1 to 12.
- **day** (int): day of the month.
- **hour** (int): hour, 0 to 23.
- **minutes** (int): minutes, 0 to 59.
- **seconds** (float): seconds, decimal with fraction; 60 to below 61 only
  during a leap second.
- **cal** (int): calendar of the date, SE\_GREG\_CAL (1) for the Gregorian or
  SE\_JUL\_CAL (0) for the Julian calendar. Default: SE\_GREG\_CAL (1).

**Returns:**

*swisseph3.Result*: the tuple (jdet, jdut)

- jdet (float): Julian day number, Terrestrial Time (TT);
- jdut (float): Julian day number, Universal Time (UT1).

The attribute serr of the result holds a warning, or \"\" if there is
none.

**Raises:**

- **ValueError**: if cal is not SE\_GREG\_CAL or SE\_JUL\_CAL.
- **swisseph3.Error**: if the date or time is illegal, e.g. 30 February, hour
  24, or second 60 where no leap second was inserted.

**Example:**

```python
>>> utc = swe.utc_time_zone(2026, 11, 29, 14, 30, 0.0, 5.5)
>>> jdet, jdut = swe.utc_to_jd(*utc)
>>> xx, retflags = swe.calc(jdet, swe.SE_SUN)
>>> cusps, ascmc = swe.houses(jdut, 28.6, 77.2)
```


### jdet\_to\_utc()

```
swisseph3.jdet_to_utc(tjdet, cal=SE_GREG_CAL)
```

Convert a Julian day number in Terrestrial Time (TT) into a date and time
in UTC.

Not recommended: use revjul() with the Julian day number in Universal
Time instead (see utc\_to\_jd() for the reasons).

jdet\_to\_utc() is the reverse of utc\_to\_jd() for TT. Before 1972, the
result is UT1 instead of UTC. To get local civil time, apply
utc\_time\_zone() to the result, with the negative time zone offset.

**Args:**

- **tjdet** (float): Julian day number, Terrestrial Time.
- **cal** (int): calendar of the result, SE\_GREG\_CAL (1) for the Gregorian
  or SE\_JUL\_CAL (0) for the Julian calendar. Default: SE\_GREG\_CAL
  (1).

**Returns:**

*tuple*: (year, month, day, hour, minutes, seconds), the date and time in
UTC; all elements are int except seconds (float, 60 to below 61 during a
leap second).

**Raises:**

- **ValueError**: if cal is not SE\_GREG\_CAL or SE\_JUL\_CAL.

**Example:**

```python
>>> jdet, jdut = swe.utc_to_jd(2026, 11, 29, 9, 0, 0.0)
>>> utc = swe.jdet_to_utc(jdet)
>>> local = swe.utc_time_zone(*utc, -5.5)
```


### jdut1\_to\_utc()

```
swisseph3.jdut1_to_utc(tjdut, cal=SE_GREG_CAL)
```

Convert a Julian day number in Universal Time (UT1) into a date and time
in UTC.

Not recommended: use revjul() instead (see utc\_to\_jd() for the reasons).

jdut1\_to\_utc() is the reverse of utc\_to\_jd() for UT1. Before 1972, the
result is UT1 instead of UTC. To get local civil time, apply
utc\_time\_zone() to the result, with the negative time zone offset.

**Args:**

- **tjdut** (float): Julian day number, Universal Time (UT1).
- **cal** (int): calendar of the result, SE\_GREG\_CAL (1) for the Gregorian
  or SE\_JUL\_CAL (0) for the Julian calendar. Default: SE\_GREG\_CAL
  (1).

**Returns:**

*tuple*: (year, month, day, hour, minutes, seconds), the date and time in
UTC; all elements are int except seconds (float, 60 to below 61 during a
leap second).

**Raises:**

- **ValueError**: if cal is not SE\_GREG\_CAL or SE\_JUL\_CAL.

**Example:**

```python
>>> tjdut = swe.julday(2026, 11, 29, 9.0)
>>> year, month, day, hour, minutes, seconds = swe.jdut1_to_utc(tjdut)
```


### time\_equ()

```
swisseph3.time_equ(tjdut)
```

Return the equation of time, the difference between local apparent time
and local mean time.

Universal Time is based on mean solar time, or local mean time (LMT), a
uniform measure of time. Before mechanical clocks were used, time was
mostly reckoned with sun dials, i.e. in true solar time, or local apparent
time (LAT). The difference E = LAT - LMT is the equation of time; it can
become as large as 20 minutes. To convert between the two, use
lmt\_to\_lat() and lat\_to\_lmt().

**Args:**

- **tjdut** (float): Julian day number, Universal Time.

**Returns:**

*swisseph3.FloatResult*: the equation of time E = LAT - LMT, in days (a
float; multiply by 1440 for minutes).
The attribute serr of the result holds a warning, or \"\" if there is
none.

**Raises:**

- **swisseph3.Error**: if the position of the Sun cannot be computed, e.g.
  for a date outside 1200 to 2400 without ephemeris files.

**Example:**

```python
>>> e = swe.time_equ(swe.julday(2026, 11, 3, 12.0))
>>> minutes = e * 1440
```


### lmt\_to\_lat()

```
swisseph3.lmt_to_lat(tjdlmt, geolon)
```

Convert local mean time (LMT) into local apparent time (LAT).

Local apparent time (true solar time) differs from local mean time by the
equation of time, see time\_equ(). Universal Time is tjdlmt - geolon / 360.

**Args:**

- **tjdlmt** (float): Julian day number in local mean time, e.g. from
  julday() with a date and time in LMT.
- **geolon** (float): geographic longitude in degrees, east positive, west
  negative.

**Returns:**

*swisseph3.FloatResult*: Julian day number in local apparent time (a float).
The attribute serr of the result holds a warning, or \"\" if there is
none.

**Raises:**

- **swisseph3.Error**: if the position of the Sun cannot be computed, e.g.
  for a date outside 1200 to 2400 without ephemeris files.

**Example:**

```python
>>> tjdlmt = swe.julday(1750, 6, 21, 12.0)
>>> tjdlat = swe.lmt_to_lat(tjdlmt, 8.55)
```


### lat\_to\_lmt()

```
swisseph3.lat_to_lmt(tjdlat, geolon)
```

Convert local apparent time (LAT) into local mean time (LMT).

If a historical date was noted in local apparent time (true solar time,
e.g. read from a sun dial), it must first be converted to local mean time
with this function, before Universal Time (for the houses) and then
Terrestrial Time (for the planets) can be computed from it. Universal Time
is tjdlmt - geolon / 360. The two times differ by the equation of time,
see time\_equ().

**Args:**

- **tjdlat** (float): Julian day number in local apparent time, e.g. from
  julday() with a date and time in LAT.
- **geolon** (float): geographic longitude in degrees, east positive, west
  negative.

**Returns:**

*swisseph3.FloatResult*: Julian day number in local mean time (a float).
The attribute serr of the result holds a warning, or \"\" if there is
none.

**Raises:**

- **swisseph3.Error**: if the position of the Sun cannot be computed, e.g.
  for a date outside 1200 to 2400 without ephemeris files.

**Example:**

```python
>>> tjdlat = swe.julday(1750, 6, 21, 12.0)
>>> tjdlmt = swe.lat_to_lmt(tjdlat, 8.55)
>>> tjdut = tjdlmt - 8.55 / 360
```


## 10 Delta T-related functions

### deltat\_ex()

```
swisseph3.deltat_ex(tjdut, flag)
```

Return Delta T, the difference TT - UT, for a time in Universal Time and a
given ephemeris.

Delta T depends on the tidal acceleration of the Moon, which depends on
the ephemeris. deltat\_ex() returns the Delta T that fits the ephemeris
given by flag (unless set\_tid\_acc() was used), while the older deltat()
guesses the ephemeris; deltat\_ex() is therefore safer. If a fixed Delta T
was set with set\_delta\_t\_userdef(), that value is returned.

Terrestrial Time (TT) and Universal Time (UT) are related by
tjdet = tjdut + deltat\_ex(tjdut, flag); to compute UT from TT, iterate as
in the example. Functions with \"\_ut\" in their name, e.g. calc\_ut() or
fixstar2\_ut(), apply Delta T themselves; Delta T is needed only to call
functions that expect TT, e.g. calc() or fixstar2().

**Args:**

- **tjdut** (float): Julian day number, Universal Time.
- **flag** (int): ephemeris flag, SEFLG\_SWIEPH or SEFLG\_JPLEPH. Other bits
  are ignored, so the flags given to calc() can be passed.

**Returns:**

*swisseph3.FloatResult*: Delta T in days (a float; multiply by 86400 for
seconds).
The attribute serr of the result holds a warning, or \"\" if there is
none.

**Example:**

```python
>>> tjdut = swe.julday(2000, 1, 1, 12.0)
>>> tjdet = tjdut + swe.deltat_ex(tjdut, swe.SEFLG_SWIEPH)
>>> tjdut = tjdet
>>> for i in range(3):
...     tjdut = tjdet - swe.deltat_ex(tjdut, swe.SEFLG_SWIEPH)
```


### deltat()

```
swisseph3.deltat(tjdut)
```

Return Delta T, the difference TT - UT, for a time in Universal Time.

Delta T is the difference between Terrestrial Time (TT, formerly Ephemeris
Time), used for planets and fixed stars, and Universal Time (UT), used for
houses and sidereal time: tjdet = tjdut + deltat(tjdut). Functions with
\"\_ut\" in their name, e.g. calc\_ut(), apply Delta T themselves; Delta T is
needed only to call functions that expect TT, e.g. calc().

This is the older Delta T function; it guesses which ephemeris is in use.
It is safe only if your program always uses the same ephemeris flag and
the same ephemeris files, and calls set\_ephe\_path() (with SEFLG\_SWIEPH) or
set\_jpl\_file() (with SEFLG\_JPLEPH) first. deltat\_ex() is safer. If a fixed
Delta T was set with set\_delta\_t\_userdef(), that value is returned.

**Args:**

- **tjdut** (float): Julian day number, Universal Time.

**Returns:**

*float*: Delta T in days (multiply by 86400 for seconds).

**Example:**

```python
>>> tjdut = swe.julday(2000, 1, 1, 12.0)
>>> tjdet = tjdut + swe.deltat(tjdut)
```


### set\_tid\_acc()

```
swisseph3.set_tid_acc(acc)
```

Set the tidal acceleration of the Moon to be used for Delta T.

Delta T depends on the tidal acceleration of the Moon, which depends on
the ephemeris. The value is set automatically according to the ephemeris
files selected or available, so this function is usually not needed; use
it only if you want to control the tidal acceleration yourself. It changes
Delta T only for dates before 1962.

Once set\_tid\_acc() has been used, the automatic setting is blocked. To
unblock it, call set\_tid\_acc(SE\_TIDAL\_AUTOMATIC); set\_ephe\_path(),
set\_jpl\_file() and close() unblock it too.

**Args:**

- **acc** (float): tidal acceleration in arcsec per century squared, usually
  one of the constants SE\_TIDAL\_DE200 (-23.8946), SE\_TIDAL\_DE403,
  SE\_TIDAL\_DE404, SE\_TIDAL\_DE405, SE\_TIDAL\_DE406, SE\_TIDAL\_DE421,
  SE\_TIDAL\_DE422, SE\_TIDAL\_DE430, SE\_TIDAL\_DE431 (-25.8),
  SE\_TIDAL\_DE441 (-25.936), SE\_TIDAL\_26 (-26.0),
  SE\_TIDAL\_STEPHENSON\_2016, SE\_TIDAL\_DEFAULT, SE\_TIDAL\_SWIEPH and
  SE\_TIDAL\_JPLEPH (the last three equal SE\_TIDAL\_DE441); or
  SE\_TIDAL\_AUTOMATIC (999999) to return to the automatic setting.

**Returns:**

None

**Example:**

```python
>>> swe.set_tid_acc(swe.SE_TIDAL_DE431)
>>> swe.set_tid_acc(swe.SE_TIDAL_AUTOMATIC)
```


### get\_tid\_acc()

```
swisseph3.get_tid_acc()
```

Return the tidal acceleration of the Moon currently used for Delta T.

The value is set automatically according to the ephemeris files selected
or available, unless set\_tid\_acc() was used. With the ephemeris of Swiss
Ephemeris 3, which is based on DE441, it is SE\_TIDAL\_DE441 (-25.936).

**Returns:**

*float*: tidal acceleration in arcsec per century squared.

**Example:**

```python
>>> acc = swe.get_tid_acc()
```


### set\_delta\_t\_userdef()

```
swisseph3.set_delta_t_userdef(acc)
```

Set a fixed Delta T, to be used instead of the computed values.

After this call, deltat() and deltat\_ex() return this value for all
dates, and it is used by calc\_ut(), the eclipse functions, the heliacal
functions and all other functions that take Universal Time as input. To
return to automatic Delta T, call set\_delta\_t\_userdef(SE\_DELTAT\_AUTOMATIC);
close() and set\_ephe\_path() do not reset the value.

**Args:**

- **acc** (float): Delta T in days (seconds / 86400), or SE\_DELTAT\_AUTOMATIC
  (-1e-10) to return to automatic Delta T.

**Returns:**

None

**Example:**

```python
>>> swe.set_delta_t_userdef(69.0 / 86400)
>>> swe.set_delta_t_userdef(swe.SE_DELTAT_AUTOMATIC)
```


## 11 The function set_topo() for topocentric planet positions

### set\_topo()

```
swisseph3.set_topo(lon, lat, alt=0.0)
```

Set the geographic position of the observer for topocentric positions.

Call this function before calculating topocentric positions with the flag
SEFLG\_TOPOCTR, e.g. with calc\_ut(); otherwise calc\_ut() raises
swisseph3.Error. Longitude and latitude refer to the WGS84 ellipsoid, as
GPS coordinates do. Neglecting the altitude can give an error of about
2 arcsec for the Moon at an altitude of 3000 m.

The position remains set after close(). These functions set it themselves
to the place given to them and do not restore the previous one:
sol\_eclipse\_when\_loc(), sol\_eclipse\_how(), lun\_occult\_when\_loc(),
lun\_eclipse\_when\_loc(), lun\_eclipse\_how(), rise\_trans(),
rise\_trans\_true\_hor(), gauquelin\_sector(), heliacal\_ut(),
heliacal\_pheno\_ut() and vis\_limit\_mag(). sol\_eclipse\_where(),
lun\_occult\_where() and sol\_eclipse\_when\_glob() set the place where the
eclipse or occultation is greatest. After such a call, call set\_topo()
again if needed.

**Args:**

- **lon** (float): geographic longitude in degrees, east positive, west
  negative.
- **lat** (float): geographic latitude in degrees, north positive, south
  negative.
- **alt** (float): altitude above sea level in meters. Default: 0.0.

**Returns:**

None

**Example:**

```python
>>> swe.set_topo(8.55, 47.37, 400)
>>> xx, retflags = swe.calc_ut(2461000.5, swe.SE_MOON,
...                            swe.SEFLG_SWIEPH | swe.SEFLG_TOPOCTR)
```


## 12 Sidereal mode functions

### set\_sid\_mode()

```
swisseph3.set_sid_mode(mode, t0=0.0, ayan_t0=0.0)
```

Set the sidereal mode, i.e. the ayanamsha, for sidereal calculations.

After this call, calc\_ut(), calc(), fixstar2\_ut() etc. called with the
flag SEFLG\_SIDEREAL return sidereal positions, houses\_ex() and houses\_ex2()
with SEFLG\_SIDEREAL return sidereal house cusps, and the get\_ayanamsa
functions return the ayanamsha of this mode. If set\_sid\_mode() is not
called, the Fagan/Bradley ayanamsha is used. The setting remains in force
after close().

For a predefined ayanamsha, set mode to one of the constants from
SE\_SIDM\_FAGAN\_BRADLEY (0) to SE\_SIDM\_LAHIRI\_ICRC (46), e.g. SE\_SIDM\_LAHIRI;
t0 and ayan\_t0 are then ignored. get\_ayanamsa\_name() returns the name of a
mode. A number from 47 to 254, or a negative number, selects Fagan/Bradley.

To define your own ayanamsha, set mode to SE\_SIDM\_USER (255), t0 to the
reference date and ayan\_t0 to the ayanamsha at that date (tropical minus
sidereal position). t0 is in Terrestrial Time, or in Universal Time if mode
is SE\_SIDM\_USER + SE\_SIDBIT\_USER\_UT.

By default, the ayanamsha measured on the ecliptic of t0 is subtracted from
tropical positions referred to the ecliptic of date (the traditional
method). These bits can be added to mode for other projections:

- SE\_SIDBIT\_ECL\_T0 (256): positions referred to the ecliptic of t0. This is
  required for SE\_SIDM\_J2000, SE\_SIDM\_J1900 and SE\_SIDM\_B1950; the library adds
  it for them and for SE\_SIDM\_GALALIGN\_MARDYKS.
- SE\_SIDBIT\_ECL\_DATE (2048): positions referred to the ecliptic of date.
- SE\_SIDBIT\_SSY\_PLANE (512): positions referred to the solar system rotation
  plane.

For details see chapter 2.8, \"Sidereal Ephemerides for Astrology\", in
https://www.astro.com/swisseph/doc/swisseph3.htm.

**Args:**

- **mode** (int): the sidereal mode, e.g. SE\_SIDM\_LAHIRI or SE\_SIDM\_USER,
  optionally plus SE\_SIDBIT\_ECL\_T0, SE\_SIDBIT\_ECL\_DATE,
  SE\_SIDBIT\_SSY\_PLANE or (with SE\_SIDM\_USER) SE\_SIDBIT\_USER\_UT.
- **t0** (float): with SE\_SIDM\_USER, the reference date as Julian day
  number; ignored otherwise. Default: 0.0.
- **ayan\_t0** (float): with SE\_SIDM\_USER, the ayanamsha at t0 in degrees;
  ignored otherwise. Default: 0.0.

**Returns:**

None

**Example:**

```python
>>> swe.set_sid_mode(swe.SE_SIDM_LAHIRI)
>>> xx, retflags = swe.calc_ut(2461000.5, swe.SE_SUN,
...                            swe.SEFLG_SWIEPH | swe.SEFLG_SIDEREAL)
>>> swe.set_sid_mode(swe.SE_SIDM_USER, 2415020.5, 22.46)  # 1 Jan 1900
```


### get\_ayanamsa\_ex\_ut()

```
swisseph3.get_ayanamsa_ex_ut(tjdut, flags)
```

Calculate the ayanamsha, for a time in Universal Time (UT).

The ayanamsha is the distance of the tropical vernal point from the
sidereal zero point of the zodiac: ayanamsha = tropical position -
sidereal position. It is calculated for the sidereal mode set with
set\_sid\_mode() (default: Fagan/Bradley).

get\_ayanamsa\_ex\_ut() and get\_ayanamsa\_ex() include nutation, unless flags
contains SEFLG\_NONUT. To show the ayanamsha on a chart, the value with
nutation is recommended; the value without nutation may be useful in
historical research. These functions are better than the older
get\_ayanamsa\_ut() and get\_ayanamsa(): get\_ayanamsa\_ex\_ut() uses a Delta T
consistent with the ephemeris flag, and errors are reported.

Do not calculate sidereal positions by subtracting the ayanamsha from
tropical positions; use calc\_ut() with SEFLG\_SIDEREAL instead.

**Args:**

- **tjdut** (float): Julian day number, Universal Time.
- **flags** (int): ephemeris flag (SEFLG\_SWIEPH or SEFLG\_JPLEPH; 0 means
  SEFLG\_SWIEPH), optionally plus SEFLG\_NONUT for the ayanamsha
  without nutation. With \"true\" ayanamshas such as
  SE\_SIDM\_TRUE\_CITRA, the flags SEFLG\_TRUEPOS, SEFLG\_NOABERR and
  SEFLG\_NOGDEFL are also used for the reference star and give
  slightly different values; use them only if you understand what
  they do.

**Returns:**

*swisseph3.Result*: the tuple (retflags, aya); note the order.

- retflags (int): bit flags used, e.g. SEFLG\_SWIEPH (2).
- aya (float): the ayanamsha in degrees.

The attribute serr of the result holds a warning, or \"\" if there is
none.

**Raises:**

- **swisseph3.Error**: on a fatal error, e.g. if an ayanamsha based on a star,
  such as SE\_SIDM\_TRUE\_CITRA, needs an ephemeris file that is not
  found.

**Example:**

```python
>>> swe.set_sid_mode(swe.SE_SIDM_LAHIRI)
>>> retflags, aya = swe.get_ayanamsa_ex_ut(2461000.5, swe.SEFLG_SWIEPH)
```


### get\_ayanamsa\_ex()

```
swisseph3.get_ayanamsa_ex(tjdet, flags)
```

Calculate the ayanamsha, for a time in Terrestrial Time (TT).

get\_ayanamsa\_ex() works like get\_ayanamsa\_ex\_ut(), but expects Terrestrial
Time. It does not depend on Delta T; however, with an ayanamsha based on a
star, such as SE\_SIDM\_TRUE\_CITRA or SE\_SIDM\_TRUE\_REVATI, the position of
the star also depends on the ephemeris of the Sun (annual aberration).

**Args:**

- **tjdet** (float): Julian day number, Terrestrial Time.
- **flags** (int): ephemeris flag, optionally plus SEFLG\_NONUT, as for
  get\_ayanamsa\_ex\_ut().

**Returns:**

*swisseph3.Result*: the tuple (retflags, aya), as for get\_ayanamsa\_ex\_ut().
The attribute serr of the result holds a warning, or \"\" if there is
none.

**Raises:**

- **swisseph3.Error**: on a fatal error, as for get\_ayanamsa\_ex\_ut().


### get\_ayanamsa\_ut()

```
swisseph3.get_ayanamsa_ut(tjdut)
```

Calculate the ayanamsha without nutation, for a time in Universal Time
(UT); older version of get\_ayanamsa\_ex\_ut().

The ayanamsha is calculated for the sidereal mode set with set\_sid\_mode()
(default: Fagan/Bradley). Errors are not reported: e.g. for an ayanamsha
based on a star whose position cannot be calculated because an ephemeris
file is missing, the result is 0.0. get\_ayanamsa\_ex\_ut() is recommended
instead.

**Args:**

- **tjdut** (float): Julian day number, Universal Time.

**Returns:**

*float*: the ayanamsha in degrees, without nutation.

**Example:**

```python
>>> aya = swe.get_ayanamsa_ut(2461000.5)
```


### get\_ayanamsa()

```
swisseph3.get_ayanamsa(tjdet)
```

Calculate the ayanamsha without nutation, for a time in Terrestrial Time
(TT); older version of get\_ayanamsa\_ex().

get\_ayanamsa() works like get\_ayanamsa\_ut(), but expects Terrestrial Time.
get\_ayanamsa\_ex() is recommended instead.

**Args:**

- **tjdet** (float): Julian day number, Terrestrial Time.

**Returns:**

*float*: the ayanamsha in degrees, without nutation.


### get\_ayanamsa\_name()

```
swisseph3.get_ayanamsa_name(sidmode)
```

Return the name of a sidereal mode (ayanamsha).

**Args:**

- **sidmode** (int): sidereal mode, e.g. SE\_SIDM\_LAHIRI. Bits added to it,
  such as SE\_SIDBIT\_ECL\_T0, are ignored.

**Returns:**

*str*: the name, e.g. \"Lahiri\" for SE\_SIDM\_LAHIRI; \"\" if there is no
predefined ayanamsha with this number, e.g. for SE\_SIDM\_USER or a negative
number.

**Example:**

```python
>>> swe.get_ayanamsa_name(swe.SE_SIDM_LAHIRI)
'Lahiri'
```


## 15 House cusp calculation

### house\_name()

```
swisseph3.house_name(hsys)
```

Return the name of a house system.

**Args:**

- **hsys** (bytes): house system, one letter, e.g. b\'P\'; see houses(). A
  lower case letter other than b\'i\' gives the name of the upper case
  letter.

**Returns:**

*str*: the name, e.g. \"Placidus\" for b\'P\', \"Koch\" for b\'K\'; \"\" if the letter
is not a house system (such a letter gives Placidus houses in houses()).

**Raises:**

- **TypeError**: if hsys is not bytes of length 1, e.g. \'P\' instead of b\'P\'.

**Example:**

```python
>>> swe.house_name(b'K')
'Koch'
```


### houses()

```
swisseph3.houses(tjdut, lat, lon, hsys=b'P')
```

Calculate the house cusps, the Ascendant and the Midheaven, for a date and
a place.

The house system hsys is one letter, as bytes:

- b\'A\' or b\'E\' equal (cusp 1 = Ascendant)
- b\'B\' Alcabitius
- b\'C\' Campanus
- b\'D\' equal from the Midheaven (cusp 10 = Midheaven)
- b\'F\' Carter \"Poli-Equatorial\"
- b\'G\' Gauquelin sectors (36 sectors)
- b\'H\' azimuthal or horizontal system
- b\'I\' Sunshine (Makransky, solution Treindl)
- b\'i\' Sunshine (Makransky, solution Makransky)
- b\'K\' Koch
- b\'L\' Pullen SD (sinusoidal delta), ex Neo-Porphyry
- b\'M\' Morinus
- b\'N\' equal, cusp 1 = 0 Aries
- b\'O\' Porphyry
- b\'P\' Placidus
- b\'Q\' Pullen SR (sinusoidal ratio)
- b\'R\' Regiomontanus
- b\'S\' Sripati
- b\'T\' Polich/Page (\"topocentric\" system)
- b\'U\' Krusinski-Pisa-Goelzer
- b\'V\' equal Vehlow (Ascendant in the middle of house 1)
- b\'W\' whole sign
- b\'X\' axial rotation system, Meridian system, Zariel
- b\'Y\' APC houses

The letters are case sensitive: use upper case letters, except for b\'i\'.
A letter that is not a house system gives Placidus houses, without error.

Placidus and Koch houses and Gauquelin sectors cannot be calculated within
the polar circle, and Sunshine houses cannot if the position of the Sun
cannot be computed, e.g. for a date outside the time range of the
ephemeris. Porphyry houses are then returned instead, and the attribute
serr of the result gives the reason, e.g. \"within polar circle, switched
to Porphyry\". With Gauquelin sectors, cusps\[1\] to cusps\[12\] then hold the
12 Porphyry cusps and cusps\[13\] to cusps\[36\] are 0.

**Args:**

- **tjdut** (float): Julian day number, Universal Time.
- **lat** (float): geographic latitude in degrees, north positive, south
  negative. Note that lat comes before lon.
- **lon** (float): geographic longitude in degrees, east positive, west
  negative.
- **hsys** (bytes): house system, one letter (see above). Default: b\'P\'.

**Returns:**

*swisseph3.Result*: the tuple (cusps, ascmc)

- cusps (tuple of 13 float): house cusps in degrees, indexed as in the C
  library: cusps\[0\] is unused (0.0), cusps\[1\] is the cusp of house 1, ...,
  cusps\[12\] of house 12. With b\'G\': 37 floats, cusps\[1\] to cusps\[36\] for
  the 36 Gauquelin sectors, numbered clockwise (cusps\[1\] = Ascendant,
  cusps\[10\] = Midheaven).
- ascmc (tuple of 8 float): additional points in degrees, with the
  constants for their index:

  - \[0\] SE\_ASC: Ascendant
  - \[1\] SE\_MC: Midheaven
  - \[2\] SE\_ARMC: armc, the sidereal time in degrees
  - \[3\] SE\_VERTEX: Vertex, the point of the ecliptic in the exact west (its
    opposite point is the ecliptic east point)
  - \[4\] SE\_EQUASC: equatorial ascendant
  - \[5\] SE\_COASC1: co-ascendant (Walter Koch)
  - \[6\] SE\_COASC2: co-ascendant (Michael Munkasey)
  - \[7\] SE\_POLASC: polar ascendant (Michael Munkasey)

pyswisseph returned 12 cusps, with house 1 in cusps\[0\]; pyswisseph3
keeps the C indexing, so house n is cusps\[n\].
The attribute serr of the result holds a warning, or \"\" if there is
none; e.g. within the polar circle, Porphyry houses (see above).

**Raises:**

- **TypeError**: if hsys is not bytes of length 1, e.g. \'P\' instead of b\'P\'.

**Example:**

```python
>>> cusps, ascmc = swe.houses(2461000.5, 47.37, 8.55, b'P')
>>> house1 = cusps[1]
>>> midheaven = ascmc[swe.SE_MC]
```


### houses\_armc()

```
swisseph3.houses_armc(armc, lat, eps, hsys=b'P', ascmc9=0.0)
```

Calculate the house cusps, the Ascendant and the Midheaven from the
sidereal time (armc) instead of a date.

This is needed where there is no date, only an armc: e.g. for a composite
chart, whose armc is computed from the two natal armc values, or for
directions (natal armc + direction arc). A composite value of eps is also
needed: call calc\_ut() with SE\_ECL\_NUT for both birth dates and take the
average of the true obliquities (xx\[0\]).

The Sunshine houses (b\'I\', b\'i\') need the declination of the Sun as
ascmc9; for a composite chart, the average of the declinations of the two
natal Suns.

houses\_armc() gives tropical cusps only. For sidereal cusps, e.g. of a
sidereal composite chart, subtract the ayanamsha (get\_ayanamsa\_ex\_ut())
from the cusps, the Ascendant and the Midheaven.

**Args:**

- **armc** (float): local sidereal time in degrees, i.e. the right ascension
  of the Midheaven, e.g. ascmc\[2\] of houses(), or
  sidtime(tjdut) \* 15 + geographic longitude.
- **lat** (float): geographic latitude in degrees, north positive.
- **eps** (float): obliquity of the ecliptic in degrees (true obliquity,
  xx\[0\] of calc\_ut(tjdut, SE\_ECL\_NUT)).
- **hsys** (bytes): house system, one letter as for houses(). Default: b\'P\'.
- **ascmc9** (float): declination of the Sun in degrees, from -24 to 24, for
  the Sunshine houses b\'I\' and b\'i\'; ignored with other house
  systems. Default: 0.0.

**Returns:**

*swisseph3.Result*: the tuple (cusps, ascmc), as for houses(): cusps has
13 floats (37 with b\'G\'), cusps\[0\] is unused and house n is cusps\[n\].
The attribute serr of the result holds a warning, or \"\" if there is
none; e.g. within the polar circle, Porphyry houses (see houses()).

**Raises:**

- **swisseph3.Error**: for the Sunshine houses with ascmc9 outside -24 to 24.
- **TypeError**: if hsys is not bytes of length 1.

**Example:**

```python
>>> jd = 2461000.5
>>> xx, retflags = swe.calc_ut(jd, swe.SE_ECL_NUT)
>>> armc = swe.sidtime(jd) * 15 + 8.55
>>> cusps, ascmc = swe.houses_armc(armc, 47.37, xx[0], b'P')
```


### houses\_armc\_ex2()

```
swisseph3.houses_armc_ex2(armc, lat, eps, hsys=b'P', ascmc9=0.0)
```

Calculate the house cusps, the Ascendant and the Midheaven, and their
speeds, from the sidereal time (armc) instead of a date.

houses\_armc\_ex2() does the same as houses\_armc(), and also returns the
speeds (daily motions) of the cusps and points, as houses\_ex2() does, and a
warning text.

**Args:**

- **armc** (float): local sidereal time in degrees, as for houses\_armc().
- **lat** (float): geographic latitude in degrees, north positive.
- **eps** (float): true obliquity of the ecliptic in degrees.
- **hsys** (bytes): house system, one letter as for houses(). Default: b\'P\'.
- **ascmc9** (float): declination of the Sun in degrees, for the Sunshine
  houses b\'I\' and b\'i\', as for houses\_armc(). Default: 0.0.

**Returns:**

*swisseph3.Result*: the tuple (cusps, ascmc, cusps\_speed, ascmc\_speed), as
for houses\_ex2().
The attribute serr of the result holds a warning, or \"\" if there is
none; e.g. within the polar circle, Porphyry houses (see houses()).

**Raises:**

- **swisseph3.Error**: for the Sunshine houses with ascmc9 outside -24 to 24;
  the message gives the reason.
- **TypeError**: if hsys is not bytes of length 1.


### houses\_ex()

```
swisseph3.houses_ex(tjdut, lat, lon, hsys=b'P', flags=0)
```

Calculate the house cusps, the Ascendant and the Midheaven, tropical or
sidereal.

houses\_ex() does the same as houses(), with the additional argument flags.
With SEFLG\_SIDEREAL, sidereal house cusps are calculated for the sidereal
mode set with set\_sid\_mode() (default: Fagan/Bradley). The cusps are based
on the true equator and equinox of date; with SEFLG\_NONUT, on the mean
equator and equinox of date (the true ones are recommended).

**Args:**

- **tjdut** (float): Julian day number, Universal Time.
- **lat** (float): geographic latitude in degrees, north positive.
- **lon** (float): geographic longitude in degrees, east positive.
- **hsys** (bytes): house system, one letter as for houses(). Default: b\'P\'.
- **flags** (int): 0, or a combination of SEFLG\_SIDEREAL (sidereal cusps),
  SEFLG\_RADIANS (results in radians instead of degrees) and
  SEFLG\_NONUT. Default: 0.

**Returns:**

*swisseph3.Result*: the tuple (cusps, ascmc), as for houses(): cusps has
13 floats (37 with b\'G\'), cusps\[0\] is unused and house n is cusps\[n\].
The attribute serr of the result holds a warning, or \"\" if there is
none; e.g. within the polar circle, Porphyry houses (see houses()).

**Raises:**

- **TypeError**: if hsys is not bytes of length 1.

**Example:**

```python
>>> swe.set_sid_mode(swe.SE_SIDM_LAHIRI)
>>> cusps, ascmc = swe.houses_ex(2461000.5, 47.37, 8.55, b'W',
...                              swe.SEFLG_SIDEREAL)
```


### houses\_ex2()

```
swisseph3.houses_ex2(tjdut, lat, lon, hsys=b'P', flags=0)
```

Calculate the house cusps, the Ascendant and the Midheaven, and their
speeds (daily motions).

houses\_ex2() does the same as houses\_ex(), and also returns the speeds and
a warning text. The speeds are the motions caused by the rotation of the
Earth (of armc), with the obliquity and, for the Sunshine houses (b\'I\',
b\'i\'), the declination of the Sun held fixed; the true daily motion of the
Sunshine cusps differs from them by up to 0.7 degree per day at latitude
60 (0.2 at latitude 50).

**Args:**

- **tjdut** (float): Julian day number, Universal Time.
- **lat** (float): geographic latitude in degrees, north positive.
- **lon** (float): geographic longitude in degrees, east positive.
- **hsys** (bytes): house system, one letter as for houses(). Default: b\'P\'.
- **flags** (int): 0, or a combination of SEFLG\_SIDEREAL, SEFLG\_RADIANS and
  SEFLG\_NONUT, as for houses\_ex(). Default: 0.

**Returns:**

*swisseph3.Result*: the tuple (cusps, ascmc, cusps\_speed, ascmc\_speed)

- cusps (tuple of 13 float), ascmc (tuple of 8 float): as for houses();
  cusps\[0\] is unused and house n is cusps\[n\] (37 floats with b\'G\').
- cusps\_speed (tuple of 13 float): speeds of the cusps in deg/day, indexed
  like cusps.
- ascmc\_speed (tuple of 8 float): speeds of the points of ascmc in deg/day.

With SEFLG\_RADIANS, positions and speeds are in radians.
The attribute serr of the result holds a warning, or \"\" if there is
none; e.g. within the polar circle, Porphyry houses (see houses()).

**Raises:**

- **TypeError**: if hsys is not bytes of length 1.

**Example:**

```python
>>> cusps, ascmc, cusps_speed, ascmc_speed = swe.houses_ex2(
...     2461000.5, 47.37, 8.55, b'P')
```


## 16 House position of a planet: house_pos()

### house\_pos()

```
swisseph3.house_pos(armc, geolat, eps, objcoord, hsys=b'P')
```

Calculate the house position of a planet or another point.

The result tells in which house the body is and how far from its cusp: a
value from 1.0 to 12.999999, or from 1.0 to 36.999999 with Gauquelin
sectors (b\'G\'). Gauquelin sectors are numbered clockwise, all other house
systems counterclockwise. For a house horoscope (mundane positions),
convert the result to degrees: (hpos - 1) \* 30.

Geometrically correct positions are calculated for the house systems P, K,
C, R, U, A, E, V, W, D, N, O, B, X, F, M, T, H and G; for Y, L, Q, I and S
the position is simplified (distance from the cusp divided by the size of
the house). For a better agreement with Huber\'s hand calculation method,
set the latitude in objcoord to 0.

With Koch houses, the result is 0.0 if the calculation is not possible,
e.g. for a body in the circumpolar sky, also at latitudes below the polar
circle; serr then gives the reason.

The position of the body must be tropical, also for sidereal charts. With
the traditional sidereal method (sidereal = tropical - ayanamsha),
sidereal and tropical house positions are the same.

**Args:**

- **armc** (float): local sidereal time in degrees, e.g. ascmc\[2\] of
  houses().
- **geolat** (float): geographic latitude in degrees, north positive.
- **eps** (float): true obliquity of the ecliptic in degrees, e.g. xx\[0\] of
  calc\_ut(tjdut, SE\_ECL\_NUT).
- **objcoord** (sequence of 2 float): tropical ecliptic longitude and
  latitude of the body in degrees; further items are ignored.
- **hsys** (bytes): house system, one letter as for houses(). Default: b\'P\'.

**Returns:**

*swisseph3.FloatResult*: the house position, from 1.0 to 12.999999 (to
36.999999 with b\'G\'), or 0.0 if it could not be calculated.
The attribute serr of the result holds a warning, or \"\" if there is
none.

**Raises:**

- **TypeError**: if objcoord is not a sequence of at least 2 numbers, or if
  hsys is not bytes of length 1.

**Example:**

```python
>>> jd = 2461000.5
>>> cusps, ascmc = swe.houses(jd, 47.37, 8.55, b'P')
>>> eps = swe.calc_ut(jd, swe.SE_ECL_NUT)[0][0]
>>> xx, retflags = swe.calc_ut(jd, swe.SE_MARS)
>>> hpos = swe.house_pos(ascmc[2], 47.37, eps, xx[:2], b'P')
```


### gauquelin\_sector()

```
swisseph3.gauquelin_sector(tjdut, body, method, geopos, atpress=0.0, attemp=0.0, flags=SEFLG_SWIEPH|SEFLG_TOPOCTR)
```

Calculate the Gauquelin sector position of a planet or a fixed star.

The result is a value from 1.0 to 36.999999. The 36 Gauquelin sectors are
numbered clockwise: sectors 1 to 18 lie above the horizon, from the rising
point (Ascendant) to the setting point, sectors 19 to 36 below it.

The method selects how the position is calculated:

- 0: from the ecliptic longitude and latitude (as house\_pos() with b\'G\');
- 1: from the ecliptic longitude, with latitude 0;
- 2: from the rising and setting times of the disc center;
- 3: as 2, with atmospheric refraction;
- 4: from the rising and setting times of the disc edge;
- 5: as 4, with atmospheric refraction.

For methods 0 and 1, house\_pos() with b\'G\' is faster if the position of
the body has already been calculated. With methods 2 to 5, only the
ephemeris flag of flags is used.

With SEFLG\_TOPOCTR in flags (the default), and always with methods 2 to 5,
geopos becomes the observer\'s position for later topocentric calculations,
as with set\_topo().

**Args:**

- **tjdut** (float): Julian day number, Universal Time.
- **body** (int or str): planet number, e.g. SE\_MARS, or the name of a fixed
  star, e.g. \"Regulus\", searched for as with fixstar\_ut().
- **method** (int): the method, from 0 to 5 (see above).
- **geopos** (sequence of 3 float): geographic longitude (east positive) and
  latitude (north positive) in degrees, and altitude above sea level
  in meters.
- **atpress** (float): atmospheric pressure in mbar (hPa), used with methods
  3 and 5. If 0, it is estimated from the altitude in geopos
  (1013.25 at sea level). Default: 0.0.
- **attemp** (float): atmospheric temperature in degrees Celsius, used with
  methods 3 and 5. Default: 0.0.
- **flags** (int): ephemeris flag (SEFLG\_SWIEPH or SEFLG\_JPLEPH), plus
  SEFLG\_TOPOCTR for a topocentric position of the body. Default:
  SEFLG\_SWIEPH \| SEFLG\_TOPOCTR (32770).

**Returns:**

*swisseph3.FloatResult*: the sector position, from 1.0 to 36.999999.
The attribute serr of the result holds a warning, or \"\" if there is
none.

**Raises:**

- **swisseph3.Error**: e.g. for a method outside 0 to 5, a star that is not
  found, or, with methods 2 to 5, a body that does not rise or set
  (circumpolar body).
- **TypeError**: if body is not an int or a str, or if geopos is not a
  sequence of at least 3 numbers.

**Example:**

```python
>>> sector = swe.gauquelin_sector(2461000.5, swe.SE_MARS, 0,
...                               (8.55, 47.37, 400))
```


## 17 Sidereal time with sidtime() and sidtime0()

### sidtime()

```
swisseph3.sidtime(tjdut)
```

Return the sidereal time at Greenwich for a time in Universal Time.

The result is the apparent sidereal time (it includes nutation) at the
Greenwich meridian, in hours. For the local sidereal time, add the
geographic longitude divided by 15 (east positive) and normalize to 0 to
24 hours. houses() returns the local sidereal time in degrees, as armc
(ascmc\[2\]).

sidtime() computes the obliquity of the ecliptic and the nutation itself;
sidtime0() takes them as arguments.

**Args:**

- **tjdut** (float): Julian day number, Universal Time.

**Returns:**

*float*: sidereal time at Greenwich in hours, 0 to below 24.

**Example:**

```python
>>> st = swe.sidtime(swe.julday(2000, 1, 1, 12.0))
>>> armc_greenwich = st * 15
```


### sidtime0()

```
swisseph3.sidtime0(tjdut, eps, nutation)
```

Return the sidereal time at Greenwich for a time in Universal Time, with
the obliquity of the ecliptic and the nutation given.

sidtime0() works like sidtime(), but the obliquity of the ecliptic and the
nutation in longitude are given instead of computed. calc\_ut() with the
body SE\_ECL\_NUT returns both. With nutation 0, the result is the mean
sidereal time.

**Args:**

- **tjdut** (float): Julian day number, Universal Time.
- **eps** (float): obliquity of the ecliptic, in degrees. sidtime() uses the
  true obliquity (it includes nutation).
- **nutation** (float): nutation in longitude, in degrees.

**Returns:**

*float*: sidereal time at Greenwich in hours, 0 to below 24.

**Example:**

```python
>>> tjdut = swe.julday(2000, 1, 1, 12.0)
>>> xx, retflags = swe.calc_ut(tjdut, swe.SE_ECL_NUT)
>>> st = swe.sidtime0(tjdut, xx[0], xx[2])
```


## 18.6 Auxiliary functions

### cotrans()

```
swisseph3.cotrans(coord, eps)
```

Transform coordinates from ecliptic to equatorial, or from equatorial to
ecliptic.

The direction is given by the sign of eps: negative for ecliptic to
equatorial, positive for equatorial to ecliptic. For coordinates of date,
use the true obliquity of the ecliptic, i.e. the first value returned by
calc\_ut() for SE\_ECL\_NUT.

**Args:**

- **coord** (sequence of 3 float): longitude and latitude (or right
  ascension and declination) in degrees, and distance. The distance
  is returned unchanged and can be set to 1. Further items are
  ignored.
- **eps** (float): obliquity of the ecliptic in degrees; negative for
  ecliptic to equatorial, positive for equatorial to ecliptic.

**Returns:**

*tuple of 3 float*: the converted longitude and latitude (or right
ascension and declination) in degrees, and the distance.

**Raises:**

- **TypeError**: if coord is not a sequence of at least 3 numbers.

**Example:**

```python
>>> ra, dec, dist = swe.cotrans((120.0, 5.0, 1.0), -23.44)
```


### cotrans\_sp()

```
swisseph3.cotrans_sp(coord, eps)
```

Transform coordinates and their speeds from ecliptic to equatorial, or
from equatorial to ecliptic.

cotrans\_sp() works like cotrans(), but also transforms the speeds.

**Args:**

- **coord** (sequence of 6 float): longitude and latitude (or right
  ascension and declination) in degrees, distance, and their speeds,
  e.g. in degrees per day, as returned by calc\_ut(). The distance
  and its speed are returned unchanged. Further items are ignored.
- **eps** (float): obliquity of the ecliptic in degrees; negative for
  ecliptic to equatorial, positive for equatorial to ecliptic.

**Returns:**

*tuple of 6 float*: the converted coordinates and speeds, in the order
of coord.

**Raises:**

- **TypeError**: if coord is not a sequence of at least 6 numbers.

**Example:**

```python
>>> xx, retflags = swe.calc_ut(2461000.5, swe.SE_MARS)
>>> eq = swe.cotrans_sp(xx, -23.44)
```


### degnorm()

```
swisseph3.degnorm(x)
```

Normalize an angle in degrees to the range 0 \<= x \< 360.

**Args:**

- **x** (float): angle in degrees.

**Returns:**

*float*: the angle modulo 360, from 0 (included) to 360 (excluded).

**Example:**

```python
>>> swe.degnorm(-30.5)
329.5
```


### radnorm()

```
swisseph3.radnorm(x)
```

Normalize an angle in radians to the range 0 \<= x \< 2\*pi.

**Args:**

- **x** (float): angle in radians.

**Returns:**

*float*: the angle modulo 2\*pi, from 0 (included) to 2\*pi (excluded).


### deg\_midp()

```
swisseph3.deg_midp(x1, x2)
```

Calculate the midpoint of two angles in degrees.

The midpoint lies on the shorter arc between x1 and x2. If the two angles
are exactly 180 degrees apart, the result is x2 - 90 degrees (normalized),
e.g. deg\_midp(0, 180) is 90 and deg\_midp(180, 0) is 270.

**Args:**

- **x1** (float): first angle, in degrees.
- **x2** (float): second angle, in degrees.

**Returns:**

*float*: the midpoint in degrees, in the range 0 \<= midpoint \< 360.

**Example:**

```python
>>> swe.deg_midp(350.0, 10.0)
0.0
```


### rad\_midp()

```
swisseph3.rad_midp(x, y)
```

Calculate the midpoint of two angles in radians.

The midpoint lies on the shorter arc between x and y. If the two angles
are exactly pi apart, the result is y - pi/2 (normalized), as with
deg\_midp().

**Args:**

- **x** (float): first angle, in radians.
- **y** (float): second angle, in radians.

**Returns:**

*float*: the midpoint in radians, in the range 0 \<= midpoint \< 2\*pi.


### difrad2n()

```
swisseph3.difrad2n(p1, p2)
```

Calculate the difference p1 - p2 of two angles in radians, normalized to
the range -pi \<= difference \< pi.

**Args:**

- **p1** (float): first angle, in radians.
- **p2** (float): second angle, in radians.

**Returns:**

*float*: p1 - p2 in radians, from -pi (included) to pi (excluded).


### split\_deg()

```
swisseph3.split_deg(degree, roundflag)
```

Split decimal degrees into degrees, minutes, seconds and fraction of a
second, optionally within the zodiac sign or nakshatra, and with rounding.

With SE\_SPLIT\_DEG\_ZODIACAL the degrees are counted within the zodiac sign
(30 degrees), with SE\_SPLIT\_DEG\_NAKSHATRA within the nakshatra (13 degrees
20 minutes), and the number of the sign or nakshatra is returned. degree
is not normalized; with these two flags it must be in the range 0 to 360
(see degnorm()). If the sidereal mode SE\_SIDM\_TRUE\_SHEORAN is set with
set\_sid\_mode(), nakshatras are counted with 0 Aries = 3 degrees 20 minutes
of Ashvini, as Sheoran defines it.

**Args:**

- **degree** (float): angle in decimal degrees, e.g. an ecliptic longitude.
- **roundflag** (int): 0 for no rounding, or a combination of bit flags:

  - SE\_SPLIT\_DEG\_ROUND\_SEC (1): round to seconds;
  - SE\_SPLIT\_DEG\_ROUND\_MIN (2): round to minutes;
  - SE\_SPLIT\_DEG\_ROUND\_DEG (4): round to degrees;
  - SE\_SPLIT\_DEG\_ZODIACAL (8): split into zodiac signs;
  - SE\_SPLIT\_DEG\_NAKSHATRA (1024): split into nakshatras;
  - SE\_SPLIT\_DEG\_KEEP\_SIGN (16): do not round up to the next sign or
    nakshatra, e.g. 29.9999999 is rounded to 29 degrees 59 minutes 59
    seconds (or 29 degrees 59 minutes, or 29 degrees);
  - SE\_SPLIT\_DEG\_KEEP\_DEG (32): do not round up to the next degree, e.g.
    10.9999999 is rounded to 10 degrees 59 minutes 59 seconds.

  If several rounding flags are given, the coarsest one is used.

**Returns:**

*tuple*: (deg, min, sec, secfr, sign)

- deg (int): degrees, within the sign or nakshatra with
  SE\_SPLIT\_DEG\_ZODIACAL or SE\_SPLIT\_DEG\_NAKSHATRA;
- min (int): minutes (0 when rounding to degrees);
- sec (int): seconds (0 when rounding to minutes or degrees);
- secfr (float): fraction of a second (0 when rounding);
- sign (int): with SE\_SPLIT\_DEG\_ZODIACAL the number of the zodiac sign, 0
  (Aries) to 11 (Pisces); with SE\_SPLIT\_DEG\_NAKSHATRA the number of the
  nakshatra, 0 (Ashvini) to 26; otherwise 1 for degree \>= 0, or -1 for
  degree \< 0 (deg, min, sec and secfr are then those of -degree).

**Example:**

```python
>>> swe.split_deg(123.123, 0)
(123, 7, 22, 0.8000000000167731, 1)
>>> swe.split_deg(123.123, swe.SE_SPLIT_DEG_ZODIACAL)
(3, 7, 22, 0.8000000000167731, 4)
>>> swe.split_deg(123.123, swe.SE_SPLIT_DEG_ROUND_SEC)
(123, 7, 23, 0.0, 1)
```


## 18.7 Other functions that may be useful

### csnorm()

```
swisseph3.csnorm(cs)
```

Normalize an angle in centiseconds to the range 0 \<= cs \< 360 degrees.

A centisecond is 1/100 of an arcsecond; 1 degree is 360000 centiseconds,
360 degrees are 129600000. The centisecond functions are no longer used by
Swiss Ephemeris, but are still available.

**Args:**

- **cs** (int): angle in centiseconds, a 32-bit signed integer (-2147483648
  to 2147483647, about -5965 to 5965 degrees).

**Returns:**

*int*: the angle in centiseconds, from 0 to 129599999.

**Example:**

```python
>>> swe.csnorm(540 * 360000)
64800000
```


### difcsn()

```
swisseph3.difcsn(p1, p2)
```

Calculate the difference p1 - p2 of two angles in centiseconds, normalized
to the range 0 \<= difference \< 360 degrees.

A centisecond is 1/100 of an arcsecond; 1 degree is 360000 centiseconds,
360 degrees are 129600000.

**Args:**

- **p1** (int): first angle in centiseconds, a 32-bit signed integer.
- **p2** (int): second angle in centiseconds, a 32-bit signed integer.

**Returns:**

*int*: p1 - p2 in centiseconds, from 0 to 129599999.

**Example:**

```python
>>> swe.difcsn(10 * 360000, 350 * 360000)
7200000
```


### difdegn()

```
swisseph3.difdegn(p1, p2)
```

Calculate the difference p1 - p2 of two angles in degrees, normalized to
the range 0 \<= difference \< 360.

**Args:**

- **p1** (float): first angle, in degrees.
- **p2** (float): second angle, in degrees.

**Returns:**

*float*: p1 - p2 in degrees, from 0 (included) to 360 (excluded).

**Example:**

```python
>>> swe.difdegn(10.0, 350.0)
20.0
```


### difcs2n()

```
swisseph3.difcs2n(p1, p2)
```

Calculate the difference p1 - p2 of two angles in centiseconds, normalized
to the range -180 \<= difference \< 180 degrees.

A centisecond is 1/100 of an arcsecond; 1 degree is 360000 centiseconds,
180 degrees are 64800000.

**Args:**

- **p1** (int): first angle in centiseconds, a 32-bit signed integer.
- **p2** (int): second angle in centiseconds, a 32-bit signed integer.

**Returns:**

*int*: p1 - p2 in centiseconds, from -64800000 to 64799999.

**Example:**

```python
>>> swe.difcs2n(350 * 360000, 10 * 360000)
-7200000
```


### difdeg2n()

```
swisseph3.difdeg2n(p1, p2)
```

Calculate the difference p1 - p2 of two angles in degrees, normalized to
the range -180 \<= difference \< 180.

**Args:**

- **p1** (float): first angle, in degrees.
- **p2** (float): second angle, in degrees.

**Returns:**

*float*: p1 - p2 in degrees, from -180 (included) to 180 (excluded).

**Example:**

```python
>>> swe.difdeg2n(350.0, 10.0)
-20.0
```


### csroundsec()

```
swisseph3.csroundsec(cs)
```

Round an angle in centiseconds to whole arcseconds, but never up to the
next zodiac sign.

A centisecond is 1/100 of an arcsecond; 1 degree is 360000 centiseconds.
A value that would be rounded up to a multiple of 30 degrees (the start of
a sign) is rounded down instead: 29 degrees 59 minutes 59.5 seconds
becomes 29 degrees 59 minutes 59 seconds, not 30 degrees.

**Args:**

- **cs** (int): angle in centiseconds, a 32-bit signed integer.

**Returns:**

*int*: the rounded angle in centiseconds, a multiple of 100.

**Example:**

```python
>>> swe.csroundsec(150)
200
>>> swe.csroundsec(30 * 360000 - 50)
10799900
```


### d2l()

```
swisseph3.d2l(d)
```

Round a float to the nearest integer.

Halves are rounded away from zero, e.g. 90.5 to 91 and -90.5 to -91.
There is no overflow check: the result is wrong if d is outside the range
of a 32-bit signed integer (-2147483648 to 2147483647).

**Args:**

- **d** (float): the number to be rounded.

**Returns:**

*int*: the rounded number.

**Example:**

```python
>>> swe.d2l(90.5)
91
>>> swe.d2l(-90.5)
-91
```


### day\_of\_week()

```
swisseph3.day_of_week(jd)
```

Return the day of the week of a Julian day number.

**Args:**

- **jd** (float): Julian day number. A day begins at midnight, i.e. at a
  Julian day number with the fraction .5.

**Returns:**

*int*: day of the week, Monday = 0, Tuesday = 1, ..., Sunday = 6.

**Example:**

```python
>>> swe.day_of_week(swe.julday(2000, 1, 1))
5
```


### cs2timestr()

```
swisseph3.cs2timestr(cs, sep, suppresszero=False)
```

Format a time in centiseconds as a string \"hh:mm:ss\".

For times, a centisecond is 1/100 of a second; 1 hour is 360000
centiseconds. The time is rounded to whole seconds and taken modulo 24
hours, e.g. 25 hours give \"01:00:00\" and -1 second gives \"23:59:59\".

**Args:**

- **cs** (int): time in centiseconds, a 32-bit signed integer.
- **sep** (bytes): separator between hours, minutes and seconds, a bytes
  object of length 1, e.g. b\':\'.
- **suppresszero** (bool): if true, the seconds are left out when they are 0
  (\"hh:mm\"). Default: False.

**Returns:**

*str*: the time, e.g. \"23:36:00\", or \"23:36\" with suppresszero.

**Raises:**

- **TypeError**: if sep is not a bytes object of length 1.

**Example:**

```python
>>> swe.cs2timestr(8496000, b':')
'23:36:00'
```


### cs2lonlatstr()

```
swisseph3.cs2lonlatstr(cs, plus, minus)
```

Format a longitude or latitude in centiseconds as a string like \"52S15\'07\",
with a direction letter between degrees and minutes.

A centisecond is 1/100 of an arcsecond; 1 degree is 360000 centiseconds.
The angle is rounded to whole arcseconds. The string has the degrees
(without leading zeros, at most 3 digits), the character plus (for
cs \>= 0) or minus (for cs \< 0), two digits of minutes and, only if the
seconds are not 0, an apostrophe and two digits of seconds.

**Args:**

- **cs** (int): angle in centiseconds, a 32-bit signed integer.
- **plus** (bytes): character for positive values, a bytes object of length
  1, e.g. b\'N\' or b\'E\'.
- **minus** (bytes): character for negative values, a bytes object of length
  1, e.g. b\'S\' or b\'W\'.

**Returns:**

*str*: e.g. \"52S15\'07\", or \"12N30\" if the seconds are 0.

**Raises:**

- **TypeError**: if plus or minus is not a bytes object of length 1.

**Example:**

```python
>>> swe.cs2lonlatstr(-(52 * 360000 + 15 * 6000 + 700), b'N', b'S')
"52S15'07"
```


### cs2degstr()

```
swisseph3.cs2degstr(cs)
```

Format an angle in centiseconds as degrees, minutes and seconds within the
zodiac sign.

A centisecond is 1/100 of an arcsecond; 1 degree is 360000 centiseconds.
The angle is taken modulo 30 degrees, i.e. as the position within its
sign (negative values wrap in the same way, e.g. -1 degree gives 29
degrees). It is rounded to whole arcseconds, but never up to the next
sign: 29 degrees 59 minutes 59.5 seconds gives 29 degrees 59 minutes 59
seconds.

**Args:**

- **cs** (int): angle in centiseconds, a 32-bit signed integer.

**Returns:**

*str*: two characters of degrees (with a leading space below 10), the
degree sign (Unicode U+00B0), two digits of minutes, an apostrophe and
two digits of seconds, e.g. \" 4\\u00b047\'17\" for 98923700 (274 degrees
47 minutes 17 seconds).

**Example:**

```python
>>> s = swe.cs2degstr(98923700)
>>> s == " 4\u00b047'17"
True
```
