# API reference

All functions of the module `swisseph`, grouped by subject. Constants have the names
of the Swiss Ephemeris C library (e.g. `SE_SUN`, `SEFLG_SPEED`); the shorter names of
pyswisseph (`SUN`, `FLG_SPEED`) remain available.

## Result types

```{eval-rst}
.. autoclass:: swisseph.Result
   :no-members:

.. autoclass:: swisseph.FloatResult
   :no-members:

.. autoexception:: swisseph.Error
   :no-members:
```

## Setup and planetary positions

```{eval-rst}
.. autofunction:: swisseph.set_ephe_path
.. autofunction:: swisseph.close
.. autofunction:: swisseph.set_jpl_file
.. autofunction:: swisseph.get_library_path
.. autofunction:: swisseph.get_current_file_data
.. autofunction:: swisseph.calc_ut
.. autofunction:: swisseph.calc
.. autofunction:: swisseph.calc_pctr
```

## Date, time and Delta T

```{eval-rst}
.. autofunction:: swisseph.deltat
.. autofunction:: swisseph.deltat_ex
.. autofunction:: swisseph.set_tid_acc
.. autofunction:: swisseph.get_tid_acc
.. autofunction:: swisseph.set_delta_t_userdef
.. autofunction:: swisseph.julday
.. autofunction:: swisseph.revjul
.. autofunction:: swisseph.date_conversion
.. autofunction:: swisseph.day_of_week
.. autofunction:: swisseph.utc_to_jd
.. autofunction:: swisseph.jdet_to_utc
.. autofunction:: swisseph.jdut1_to_utc
.. autofunction:: swisseph.utc_time_zone
.. autofunction:: swisseph.time_equ
.. autofunction:: swisseph.lmt_to_lat
.. autofunction:: swisseph.lat_to_lmt
.. autofunction:: swisseph.sidtime
.. autofunction:: swisseph.sidtime0
```

## Fixed stars, ayanamsha, topocentric positions, houses

```{eval-rst}
.. autofunction:: swisseph.fixstar
.. autofunction:: swisseph.fixstar_ut
.. autofunction:: swisseph.fixstar2
.. autofunction:: swisseph.fixstar2_ut
.. autofunction:: swisseph.fixstar_mag
.. autofunction:: swisseph.fixstar2_mag
.. autofunction:: swisseph.get_planet_name
.. autofunction:: swisseph.set_sid_mode
.. autofunction:: swisseph.get_ayanamsa
.. autofunction:: swisseph.get_ayanamsa_ut
.. autofunction:: swisseph.get_ayanamsa_ex
.. autofunction:: swisseph.get_ayanamsa_ex_ut
.. autofunction:: swisseph.get_ayanamsa_name
.. autofunction:: swisseph.set_topo
.. autofunction:: swisseph.houses
.. autofunction:: swisseph.houses_ex
.. autofunction:: swisseph.houses_ex2
.. autofunction:: swisseph.houses_armc
.. autofunction:: swisseph.houses_armc_ex2
.. autofunction:: swisseph.house_pos
.. autofunction:: swisseph.house_name
.. autofunction:: swisseph.gauquelin_sector
```

## Eclipses, occultations, risings and settings, heliacal events

```{eval-rst}
.. autofunction:: swisseph.sol_eclipse_when_glob
.. autofunction:: swisseph.sol_eclipse_when_loc
.. autofunction:: swisseph.sol_eclipse_where
.. autofunction:: swisseph.sol_eclipse_how
.. autofunction:: swisseph.lun_eclipse_when
.. autofunction:: swisseph.lun_eclipse_when_loc
.. autofunction:: swisseph.lun_eclipse_how
.. autofunction:: swisseph.lun_occult_when_glob
.. autofunction:: swisseph.lun_occult_when_loc
.. autofunction:: swisseph.lun_occult_where
.. autofunction:: swisseph.rise_trans
.. autofunction:: swisseph.rise_trans_true_hor
.. autofunction:: swisseph.pheno
.. autofunction:: swisseph.pheno_ut
.. autofunction:: swisseph.azalt
.. autofunction:: swisseph.azalt_rev
.. autofunction:: swisseph.refrac
.. autofunction:: swisseph.refrac_extended
.. autofunction:: swisseph.set_lapse_rate
.. autofunction:: swisseph.heliacal_ut
.. autofunction:: swisseph.heliacal_pheno_ut
.. autofunction:: swisseph.vis_limit_mag
```

## Nodes, orbits, crossings and auxiliary functions

```{eval-rst}
.. autofunction:: swisseph.nod_aps
.. autofunction:: swisseph.nod_aps_ut
.. autofunction:: swisseph.get_orbital_elements
.. autofunction:: swisseph.orbit_max_min_true_distance
.. autofunction:: swisseph.solcross
.. autofunction:: swisseph.solcross_ut
.. autofunction:: swisseph.mooncross
.. autofunction:: swisseph.mooncross_ut
.. autofunction:: swisseph.mooncross_node
.. autofunction:: swisseph.mooncross_node_ut
.. autofunction:: swisseph.helio_cross
.. autofunction:: swisseph.helio_cross_ut
.. autofunction:: swisseph.cotrans
.. autofunction:: swisseph.cotrans_sp
.. autofunction:: swisseph.degnorm
.. autofunction:: swisseph.radnorm
.. autofunction:: swisseph.deg_midp
.. autofunction:: swisseph.rad_midp
.. autofunction:: swisseph.split_deg
.. autofunction:: swisseph.csnorm
.. autofunction:: swisseph.csroundsec
.. autofunction:: swisseph.d2l
.. autofunction:: swisseph.difcsn
.. autofunction:: swisseph.difcs2n
.. autofunction:: swisseph.difdegn
.. autofunction:: swisseph.difdeg2n
.. autofunction:: swisseph.difrad2n
.. autofunction:: swisseph.cs2degstr
.. autofunction:: swisseph.cs2lonlatstr
.. autofunction:: swisseph.cs2timestr
```
