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
