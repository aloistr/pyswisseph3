# Dates and times

Swiss Ephemeris counts time in Julian days. `julday()` turns a calendar
date and a time in hours into a Julian day, `revjul()` the other way
round; both are described in {doc}`chart`.

```python
jd = swe.julday(1997, 9, 30, 14.0)      # 2450722.083333..., 14:00 UT
year, month, day, hour = swe.revjul(jd)
```

**Universal Time.** The functions ending in `_ut` (`calc_ut()`, `houses()`
and most others) take the time in Universal Time (UT). A local time must be
converted first, e.g. with the standard module `datetime`:

```python
from datetime import datetime, timezone, timedelta

local = datetime(1997, 9, 30, 16, 0, tzinfo=timezone(timedelta(hours=2)))
ut = local.astimezone(timezone.utc)                 # 14:00 UT
jd = swe.julday(ut.year, ut.month, ut.day,
                ut.hour + ut.minute / 60 + ut.second / 3600)
```

**Ephemeris Time.** `calc()` and the other functions without `_ut` take
Terrestrial Time (TT, also called Ephemeris Time), which differs from UT by
Delta T (about 63 seconds in 1997): `calc(jd + deltat(jd), ...)` gives the
same position as `calc_ut(jd, ...)`. Astrological programs need only the UT
functions.

**Calendar.** `julday()` and `revjul()` use the Gregorian calendar by
default (`SE_GREG_CAL`); dates before 15 October 1582 are often given in the
Julian calendar, `SE_JUL_CAL`. 4 October 1582 (Julian) was followed by
15 October 1582 (Gregorian):

```python
swe.julday(1582, 10, 4, 12.0, swe.SE_JUL_CAL)   # 2299160.0
swe.julday(1582, 10, 15, 12.0)                  # 2299161.0
```

Further date and time functions (UTC with leap seconds, Delta T, local
apparent time, sidereal time) are under {doc}`other`, section "Time and
Delta T"; the background is in the programmer's manual chapters 9 and 10,
<https://www.astro.com/swisseph/doc/swephprg3.htm>.
