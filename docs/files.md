# Ephemeris files

An ordinary chart needs no files. Built into the library are:

- the ephemeris of the Sun, the Moon, the planets and the asteroids Chiron,
  Pholus, Ceres, Pallas, Juno and Vesta for the years 1200 to 2400;
- since Swiss Ephemeris 3.02, the fixed stars of `sefstars.txt` and the
  fictitious bodies of `seorbel.txt`.

Files are needed for other years (ephemeris files of 600 years each, e.g.
`sepl_06.se3` for 600 CE to 1199 CE; table of all files in the Swiss
Ephemeris 3 documentation:
<https://www.astro.com/swisseph/doc/swisseph3.htm#the-swiss-ephemeris-compression-of-jpl-de441>),
for numbered asteroids and for the JPL ephemeris. A file `sefstars.txt` or
`seorbel.txt` in the ephemeris path has priority over the built-in data.
Without a needed file, the functions raise `swisseph3.Error`, e.g.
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

`get_current_file_data()` tells which file the last calculation used
(see {doc}`other`, section "Ephemeris files and settings").
