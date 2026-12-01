# API reference

All functions of the module `swisseph`. The sections follow the chapters of
the Swiss Ephemeris programmer's manual (swephprg3) and keep its chapter
numbers; chapters without functions are left out. Constants have the names
of the Swiss Ephemeris C library (e.g. `SE_SUN`, `SEFLG_SPEED`); the shorter
names of pyswisseph (`SUN`, `FLG_SPEED`) remain available.

## Result types

```{eval-rst}
.. autoclass:: swisseph.Result
   :no-members:

.. autoclass:: swisseph.FloatResult
   :no-members:

.. autoexception:: swisseph.Error
   :no-members:
```

## 2 The ephemeris files and file-related functions

```{eval-rst}
.. autofunction:: swisseph.set_ephe_path
.. autofunction:: swisseph.close
.. autofunction:: swisseph.set_jpl_file
.. autofunction:: swisseph.get_library_path
.. autofunction:: swisseph.get_current_file_data
```

## 3 Planetary positions: calc_ut(), calc() and calc_pctr()

```{eval-rst}
.. autofunction:: swisseph.calc_ut
.. autofunction:: swisseph.calc
.. autofunction:: swisseph.calc_pctr
```

## 4 Functions to find crossings of planets over positions

```{eval-rst}
.. autofunction:: swisseph.solcross
.. autofunction:: swisseph.solcross_ut
.. autofunction:: swisseph.mooncross
.. autofunction:: swisseph.mooncross_ut
.. autofunction:: swisseph.mooncross_node
.. autofunction:: swisseph.mooncross_node_ut
.. autofunction:: swisseph.helio_cross
.. autofunction:: swisseph.helio_cross_ut
```

## 5 The function get_planet_name()

```{eval-rst}
.. autofunction:: swisseph.get_planet_name
```

## 6 Fixed stars functions

```{eval-rst}
.. autofunction:: swisseph.fixstar2_ut
.. autofunction:: swisseph.fixstar2
.. autofunction:: swisseph.fixstar_ut
.. autofunction:: swisseph.fixstar
.. autofunction:: swisseph.fixstar2_mag
.. autofunction:: swisseph.fixstar_mag
```

## 7 Apsides and nodes, Kepler elements and orbital periods

```{eval-rst}
.. autofunction:: swisseph.nod_aps_ut
.. autofunction:: swisseph.nod_aps
.. autofunction:: swisseph.get_orbital_elements
.. autofunction:: swisseph.orbit_max_min_true_distance
```

## 8 Eclipses, risings, settings, meridian transits, planetary phenomena

```{eval-rst}
.. autofunction:: swisseph.sol_eclipse_when_loc
.. autofunction:: swisseph.sol_eclipse_when_glob
.. autofunction:: swisseph.sol_eclipse_how
.. autofunction:: swisseph.sol_eclipse_where
.. autofunction:: swisseph.lun_occult_when_loc
.. autofunction:: swisseph.lun_occult_when_glob
.. autofunction:: swisseph.lun_occult_where
.. autofunction:: swisseph.lun_eclipse_when_loc
.. autofunction:: swisseph.lun_eclipse_when
.. autofunction:: swisseph.lun_eclipse_how
.. autofunction:: swisseph.rise_trans
.. autofunction:: swisseph.rise_trans_true_hor
.. autofunction:: swisseph.pheno_ut
.. autofunction:: swisseph.pheno
.. autofunction:: swisseph.azalt
.. autofunction:: swisseph.set_lapse_rate
.. autofunction:: swisseph.azalt_rev
.. autofunction:: swisseph.refrac
.. autofunction:: swisseph.refrac_extended
.. autofunction:: swisseph.heliacal_ut
.. autofunction:: swisseph.vis_limit_mag
.. autofunction:: swisseph.heliacal_pheno_ut
```

## 9 Date and time conversion functions

```{eval-rst}
.. autofunction:: swisseph.julday
.. autofunction:: swisseph.date_conversion
.. autofunction:: swisseph.revjul
.. autofunction:: swisseph.utc_time_zone
.. autofunction:: swisseph.utc_to_jd
.. autofunction:: swisseph.jdet_to_utc
.. autofunction:: swisseph.jdut1_to_utc
.. autofunction:: swisseph.time_equ
.. autofunction:: swisseph.lmt_to_lat
.. autofunction:: swisseph.lat_to_lmt
```

## 10 Delta T-related functions

```{eval-rst}
.. autofunction:: swisseph.deltat_ex
.. autofunction:: swisseph.deltat
.. autofunction:: swisseph.set_tid_acc
.. autofunction:: swisseph.get_tid_acc
.. autofunction:: swisseph.set_delta_t_userdef
```

## 11 The function set_topo() for topocentric planet positions

```{eval-rst}
.. autofunction:: swisseph.set_topo
```

## 12 Sidereal mode functions

```{eval-rst}
.. autofunction:: swisseph.set_sid_mode
.. autofunction:: swisseph.get_ayanamsa_ex_ut
.. autofunction:: swisseph.get_ayanamsa_ex
.. autofunction:: swisseph.get_ayanamsa_ut
.. autofunction:: swisseph.get_ayanamsa
.. autofunction:: swisseph.get_ayanamsa_name
```

## 15 House cusp calculation

```{eval-rst}
.. autofunction:: swisseph.house_name
.. autofunction:: swisseph.houses
.. autofunction:: swisseph.houses_armc
.. autofunction:: swisseph.houses_armc_ex2
.. autofunction:: swisseph.houses_ex
.. autofunction:: swisseph.houses_ex2
```

## 16 House position of a planet: house_pos()

```{eval-rst}
.. autofunction:: swisseph.house_pos
.. autofunction:: swisseph.gauquelin_sector
```

## 17 Sidereal time with sidtime() and sidtime0()

```{eval-rst}
.. autofunction:: swisseph.sidtime
.. autofunction:: swisseph.sidtime0
```

## 18.6 Auxiliary functions

```{eval-rst}
.. autofunction:: swisseph.cotrans
.. autofunction:: swisseph.cotrans_sp
.. autofunction:: swisseph.degnorm
.. autofunction:: swisseph.radnorm
.. autofunction:: swisseph.deg_midp
.. autofunction:: swisseph.rad_midp
.. autofunction:: swisseph.difrad2n
.. autofunction:: swisseph.split_deg
```

## 18.7 Other functions that may be useful

```{eval-rst}
.. autofunction:: swisseph.csnorm
.. autofunction:: swisseph.difcsn
.. autofunction:: swisseph.difdegn
.. autofunction:: swisseph.difcs2n
.. autofunction:: swisseph.difdeg2n
.. autofunction:: swisseph.csroundsec
.. autofunction:: swisseph.d2l
.. autofunction:: swisseph.day_of_week
.. autofunction:: swisseph.cs2timestr
.. autofunction:: swisseph.cs2lonlatstr
.. autofunction:: swisseph.cs2degstr
```
