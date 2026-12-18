#!/usr/bin/env python3
"""A chart with pyswisseph3: the usual planets (geocentric,
tropical) and the Placidus houses. Example of the documentation,
"Calculating a chart"; tests/test_examples.py runs it.

The Swiss Ephemeris birth chart: 30 September 1997, 16:00 local
time = 14:00 UT, Zollikon, Switzerland (47n20, 8e35). No files
are needed: the data for 1200 to 2400 are built in.
"""
import swisseph3 as swe

SIGNS = ('Ari', 'Tau', 'Gem', 'Can', 'Leo', 'Vir',
         'Lib', 'Sco', 'Sag', 'Cap', 'Aqu', 'Pis')
PLANETS = (swe.SE_SUN, swe.SE_MOON, swe.SE_MERCURY,
           swe.SE_VENUS, swe.SE_MARS, swe.SE_JUPITER,
           swe.SE_SATURN, swe.SE_URANUS, swe.SE_NEPTUNE,
           swe.SE_PLUTO, swe.SE_MEAN_NODE)


def zodiac(lon):
    """Longitude as degrees, minutes, seconds in the sign."""
    flags = swe.SE_SPLIT_DEG_ZODIACAL | swe.SE_SPLIT_DEG_ROUND_SEC
    deg, mnt, sec, secfr, sign = swe.split_deg(lon, flags)
    return "%2d %s %02d'%02d\"" % (deg, SIGNS[sign], mnt, sec)


# birth time in Universal Time as a Julian day (Gregorian)
jd = swe.julday(1997, 9, 30, 14.0)
lat, lon = 47 + 20 / 60, 8 + 35 / 60    # north, east positive

# the planets: geocentric, tropical, with speed (default)
for body in PLANETS:
    xx, retflags = swe.calc_ut(jd, body)
    retro = ' R' if xx[3] < 0 else ''   # xx[3]: speed
    name = swe.get_planet_name(body)
    print('%-10s %s%s' % (name, zodiac(xx[0]), retro))

# houses (Placidus): cusps[1] is house 1 ... cusps[12]
cusps, ascmc = swe.houses(jd, lat, lon, b'P')
for house in range(1, 13):
    print('house %2d   %s' % (house, zodiac(cusps[house])))
print('Ascendant  %s' % zodiac(ascmc[swe.SE_ASC]))
print('MC         %s' % zodiac(ascmc[swe.SE_MC]))
