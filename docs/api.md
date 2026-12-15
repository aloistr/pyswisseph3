# API reference

All functions of the module `swisseph3`. The sections follow the chapters of
the Swiss Ephemeris programmer's manual (swephprg3) and keep its chapter
numbers; chapters without functions are left out. Constants have the names
of the Swiss Ephemeris C library (e.g. `SE_SUN`, `SEFLG_SPEED`); the shorter
names of pyswisseph (`SUN`, `FLG_SPEED`) remain available.

## Result types

```{eval-rst}
.. autoclass:: swisseph3.Result
   :no-members:

.. autoclass:: swisseph3.FloatResult
   :no-members:

.. autoexception:: swisseph3.Error
   :no-members:
```

## Contexts

```{eval-rst}
.. autoclass:: swisseph3.Context
   :no-members:
```

## 2 The ephemeris files and file-related functions

```{eval-rst}
.. autofunction:: swisseph3.set_ephe_path
.. autofunction:: swisseph3.close
.. autofunction:: swisseph3.set_jpl_file
.. autofunction:: swisseph3.get_library_path
.. autofunction:: swisseph3.get_current_file_data
```

## 3 Planetary positions: calc_ut(), calc() and calc_pctr()

```{eval-rst}
.. autofunction:: swisseph3.calc_ut
.. autofunction:: swisseph3.calc
.. autofunction:: swisseph3.calc_pctr
```

## 4 Functions to find crossings of planets over positions

```{eval-rst}
.. autofunction:: swisseph3.solcross
.. autofunction:: swisseph3.solcross_ut
.. autofunction:: swisseph3.mooncross
.. autofunction:: swisseph3.mooncross_ut
.. autofunction:: swisseph3.mooncross_node
.. autofunction:: swisseph3.mooncross_node_ut
.. autofunction:: swisseph3.helio_cross
.. autofunction:: swisseph3.helio_cross_ut
```

## 5 The function get_planet_name()

```{eval-rst}
.. autofunction:: swisseph3.get_planet_name
```

## 6 Fixed stars functions

```{eval-rst}
.. autofunction:: swisseph3.fixstar2_ut
.. autofunction:: swisseph3.fixstar2
.. autofunction:: swisseph3.fixstar_ut
.. autofunction:: swisseph3.fixstar
.. autofunction:: swisseph3.fixstar2_mag
.. autofunction:: swisseph3.fixstar_mag
```

## 7 Apsides and nodes, Kepler elements and orbital periods

```{eval-rst}
.. autofunction:: swisseph3.nod_aps_ut
.. autofunction:: swisseph3.nod_aps
.. autofunction:: swisseph3.get_orbital_elements
.. autofunction:: swisseph3.orbit_max_min_true_distance
```

## 8 Eclipses, risings, settings, meridian transits, planetary phenomena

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
.. autofunction:: swisseph3.rise_trans
.. autofunction:: swisseph3.rise_trans_true_hor
.. autofunction:: swisseph3.pheno_ut
.. autofunction:: swisseph3.pheno
.. autofunction:: swisseph3.azalt
.. autofunction:: swisseph3.set_lapse_rate
.. autofunction:: swisseph3.azalt_rev
.. autofunction:: swisseph3.refrac
.. autofunction:: swisseph3.refrac_extended
.. autofunction:: swisseph3.heliacal_ut
.. autofunction:: swisseph3.vis_limit_mag
.. autofunction:: swisseph3.heliacal_pheno_ut
```

## 9 Date and time conversion functions

```{eval-rst}
.. autofunction:: swisseph3.julday
.. autofunction:: swisseph3.date_conversion
.. autofunction:: swisseph3.revjul
.. autofunction:: swisseph3.utc_time_zone
.. autofunction:: swisseph3.utc_to_jd
.. autofunction:: swisseph3.jdet_to_utc
.. autofunction:: swisseph3.jdut1_to_utc
.. autofunction:: swisseph3.time_equ
.. autofunction:: swisseph3.lmt_to_lat
.. autofunction:: swisseph3.lat_to_lmt
```

## 10 Delta T-related functions

```{eval-rst}
.. autofunction:: swisseph3.deltat_ex
.. autofunction:: swisseph3.deltat
.. autofunction:: swisseph3.set_tid_acc
.. autofunction:: swisseph3.get_tid_acc
.. autofunction:: swisseph3.set_delta_t_userdef
```

## 11 The function set_topo() for topocentric planet positions

```{eval-rst}
.. autofunction:: swisseph3.set_topo
```

## 12 Sidereal mode functions

```{eval-rst}
.. autofunction:: swisseph3.set_sid_mode
.. autofunction:: swisseph3.get_ayanamsa_ex_ut
.. autofunction:: swisseph3.get_ayanamsa_ex
.. autofunction:: swisseph3.get_ayanamsa_ut
.. autofunction:: swisseph3.get_ayanamsa
.. autofunction:: swisseph3.get_ayanamsa_name
```

## 15 House cusp calculation

```{eval-rst}
.. autofunction:: swisseph3.house_name
.. autofunction:: swisseph3.houses
.. autofunction:: swisseph3.houses_armc
.. autofunction:: swisseph3.houses_armc_ex2
.. autofunction:: swisseph3.houses_ex
.. autofunction:: swisseph3.houses_ex2
```

## 16 House position of a planet: house_pos()

```{eval-rst}
.. autofunction:: swisseph3.house_pos
.. autofunction:: swisseph3.gauquelin_sector
```

## 17 Sidereal time with sidtime() and sidtime0()

```{eval-rst}
.. autofunction:: swisseph3.sidtime
.. autofunction:: swisseph3.sidtime0
```

## 18.6 Auxiliary functions

```{eval-rst}
.. autofunction:: swisseph3.cotrans
.. autofunction:: swisseph3.cotrans_sp
.. autofunction:: swisseph3.degnorm
.. autofunction:: swisseph3.radnorm
.. autofunction:: swisseph3.deg_midp
.. autofunction:: swisseph3.rad_midp
.. autofunction:: swisseph3.difrad2n
.. autofunction:: swisseph3.split_deg
```

## 18.7 Other functions that may be useful

```{eval-rst}
.. autofunction:: swisseph3.csnorm
.. autofunction:: swisseph3.difcsn
.. autofunction:: swisseph3.difdegn
.. autofunction:: swisseph3.difcs2n
.. autofunction:: swisseph3.difdeg2n
.. autofunction:: swisseph3.csroundsec
.. autofunction:: swisseph3.d2l
.. autofunction:: swisseph3.day_of_week
.. autofunction:: swisseph3.cs2timestr
.. autofunction:: swisseph3.cs2lonlatstr
.. autofunction:: swisseph3.cs2degstr
```
