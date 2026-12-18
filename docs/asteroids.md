# Asteroids

Six asteroids are part of the planetary ephemeris and built into the
library for the years 1200 to 2400, like the planets. They need no files
and are computed with `calc_ut()` like a planet:

| Constant | Value | Body |
|---|---|---|
| `SE_CHIRON` | 15 | Chiron |
| `SE_PHOLUS` | 16 | Pholus |
| `SE_CERES` | 17 | Ceres |
| `SE_PALLAS` | 18 | Pallas |
| `SE_JUNO` | 19 | Juno |
| `SE_VESTA` | 20 | Vesta |

```python
import swisseph3 as swe

jd = swe.julday(1997, 9, 30, 14.0)
for body in (swe.SE_CHIRON, swe.SE_PHOLUS, swe.SE_CERES,
             swe.SE_PALLAS, swe.SE_JUNO, swe.SE_VESTA):
    xx, retflags = swe.calc_ut(jd, body)
    print(swe.get_planet_name(body), xx[0])    # e.g. Chiron 213.375...
```

Outside 1200 to 2400 they need the same files as the planets
(`sepl_*.se3`, see {doc}`files`).

All other asteroids are numbered asteroids with files of their own; they are
described under {doc}`other`, section "Numbered asteroids". The background
of the six asteroids (orbits, accuracy, time limits) is in the Swiss
Ephemeris 3 documentation, section 2.3 "Asteroids":
<https://www.astro.com/swisseph/doc/swisseph3.htm#asteroids>
