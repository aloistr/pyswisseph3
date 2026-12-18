# Other functions

All functions that are not on the page {doc}`chart`, grouped by subject.
Each calls the C function of the same name, `swe_` + name; the chapters of
the programmer's manual describe them in detail:
<https://www.astro.com/swisseph/doc/swephprg3.htm>

The functions of the last part, "Astronomical functions", are rarely needed
in astrology programs.

## Numbered asteroids

Apart from the six built-in asteroids ({doc}`asteroids`), every numbered
asteroid can be computed from a file of its own: the body number is
`SE_AST_OFFSET` + the number of the asteroid, e.g. `SE_AST_OFFSET + 433`
for Eros, with `calc_ut()` as for a planet. The files (`se00433s.se1` etc.),
where they are found and which asteroids are available are described in the
Swiss Ephemeris 3 documentation, sections 2.3 and 2.3.1,
<https://www.astro.com/swisseph/doc/swisseph3.htm#asteroids>, and in the
programmer's manual, section 3.2.1,
<https://www.astro.com/swisseph/doc/swephprg3.htm#additional-asteroids-comets-interstellar-objects>.
See also {doc}`files` for the ephemeris path.

## Sidereal zodiac

```{eval-rst}
.. autofunction:: swisseph3.set_sid_mode

.. autofunction:: swisseph3.get_ayanamsa_ex_ut

.. autofunction:: swisseph3.get_ayanamsa_ex

.. autofunction:: swisseph3.get_ayanamsa_ut

.. autofunction:: swisseph3.get_ayanamsa

.. autofunction:: swisseph3.get_ayanamsa_name
```

## More house functions

```{eval-rst}
.. autofunction:: swisseph3.house_name

.. autofunction:: swisseph3.houses_armc

.. autofunction:: swisseph3.house_pos

.. autofunction:: swisseph3.gauquelin_sector
```

## Positions in Terrestrial Time

```{eval-rst}
.. autofunction:: swisseph3.calc
```

## Crossings of the Sun and the Moon

```{eval-rst}
.. autofunction:: swisseph3.solcross_ut

.. autofunction:: swisseph3.solcross

.. autofunction:: swisseph3.mooncross_ut

.. autofunction:: swisseph3.mooncross

.. autofunction:: swisseph3.mooncross_node_ut

.. autofunction:: swisseph3.mooncross_node
```

## Time and Delta T

```{eval-rst}
.. autofunction:: swisseph3.date_conversion

.. autofunction:: swisseph3.day_of_week

.. autofunction:: swisseph3.utc_time_zone

.. autofunction:: swisseph3.utc_to_jd

.. autofunction:: swisseph3.jdet_to_utc

.. autofunction:: swisseph3.jdut1_to_utc

.. autofunction:: swisseph3.time_equ

.. autofunction:: swisseph3.lmt_to_lat

.. autofunction:: swisseph3.lat_to_lmt

.. autofunction:: swisseph3.deltat_ex

.. autofunction:: swisseph3.deltat

.. autofunction:: swisseph3.set_tid_acc

.. autofunction:: swisseph3.get_tid_acc

.. autofunction:: swisseph3.set_delta_t_userdef

.. autofunction:: swisseph3.sidtime

.. autofunction:: swisseph3.sidtime0
```

## Ephemeris files and settings

```{eval-rst}
.. autofunction:: swisseph3.set_jpl_file

.. autofunction:: swisseph3.get_library_path

.. autofunction:: swisseph3.get_current_file_data
```

## Degrees, centiseconds and coordinates

```{eval-rst}
.. autofunction:: swisseph3.degnorm

.. autofunction:: swisseph3.radnorm

.. autofunction:: swisseph3.deg_midp

.. autofunction:: swisseph3.rad_midp

.. autofunction:: swisseph3.difdegn

.. autofunction:: swisseph3.difdeg2n

.. autofunction:: swisseph3.difrad2n

.. autofunction:: swisseph3.csnorm

.. autofunction:: swisseph3.difcsn

.. autofunction:: swisseph3.difcs2n

.. autofunction:: swisseph3.csroundsec

.. autofunction:: swisseph3.d2l

.. autofunction:: swisseph3.cs2timestr

.. autofunction:: swisseph3.cs2lonlatstr

.. autofunction:: swisseph3.cs2degstr

.. autofunction:: swisseph3.cotrans

.. autofunction:: swisseph3.cotrans_sp
```

## Astronomical functions - rarely needed in astrology programs

### Topocentric and planetocentric positions

```{eval-rst}
.. autofunction:: swisseph3.set_topo

.. autofunction:: swisseph3.calc_pctr
```

### Fixed stars

```{eval-rst}
.. autofunction:: swisseph3.fixstar2_ut

.. autofunction:: swisseph3.fixstar2

.. autofunction:: swisseph3.fixstar_ut

.. autofunction:: swisseph3.fixstar

.. autofunction:: swisseph3.fixstar2_mag

.. autofunction:: swisseph3.fixstar_mag
```

### Eclipses and occultations

```{eval-rst}
.. autofunction:: swisseph3.sol_eclipse_when_loc

.. autofunction:: swisseph3.sol_eclipse_when_glob

.. autofunction:: swisseph3.sol_eclipse_how

.. autofunction:: swisseph3.sol_eclipse_where

.. autofunction:: swisseph3.lun_occult_when_loc

.. autofunction:: swisseph3.lun_occult_when_glob

.. autofunction:: swisseph3.lun_occult_where

.. autofunction:: swisseph3.lun_eclipse_when_loc

.. autofunction:: swisseph3.lun_eclipse_when

.. autofunction:: swisseph3.lun_eclipse_how
```

### Rising, setting and the horizon

```{eval-rst}
.. autofunction:: swisseph3.rise_trans

.. autofunction:: swisseph3.rise_trans_true_hor

.. autofunction:: swisseph3.azalt

.. autofunction:: swisseph3.azalt_rev

.. autofunction:: swisseph3.set_lapse_rate

.. autofunction:: swisseph3.refrac

.. autofunction:: swisseph3.refrac_extended
```

### Phenomena, visibility and heliacal events

```{eval-rst}
.. autofunction:: swisseph3.pheno_ut

.. autofunction:: swisseph3.pheno

.. autofunction:: swisseph3.vis_limit_mag

.. autofunction:: swisseph3.heliacal_ut

.. autofunction:: swisseph3.heliacal_pheno_ut
```

### Heliocentric crossings

```{eval-rst}
.. autofunction:: swisseph3.helio_cross_ut

.. autofunction:: swisseph3.helio_cross
```

### Nodes, apsides and orbits

```{eval-rst}
.. autofunction:: swisseph3.nod_aps_ut

.. autofunction:: swisseph3.nod_aps

.. autofunction:: swisseph3.get_orbital_elements

.. autofunction:: swisseph3.orbit_max_min_true_distance
```

### House cusps with speeds

```{eval-rst}
.. autofunction:: swisseph3.houses_ex2

.. autofunction:: swisseph3.houses_armc_ex2
```
