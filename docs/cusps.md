# House cusp numbering

The house functions return the cusps as in the C library:

- `cusps[1]` is the cusp of house 1 (the Ascendant), `cusps[2]` of house 2,
  ..., `cusps[12]` of house 12;
- `cusps[0]` is not used (0);
- with the Gauquelin sectors (`b'G'`), `cusps` has 37 values,
  `cusps[1]` to `cusps[36]`.

```python
cusps, ascmc = swe.houses(jd, 47.37, 8.55, b'P')
for house in range(1, 13):
    print(house, cusps[house])
```

`ascmc` holds the angles; use the constants as indices:
`ascmc[SE_ASC]` Ascendant, `ascmc[SE_MC]` Midheaven, `ascmc[SE_ARMC]`,
`ascmc[SE_VERTEX]`, `ascmc[SE_EQUASC]` (equatorial ascendant),
`ascmc[SE_COASC1]`, `ascmc[SE_COASC2]`, `ascmc[SE_POLASC]`.

**Note for programs written for pyswisseph:** pyswisseph returned 12
cusps with house 1 in `cusps[0]`. A program that uses `cusps[0]` as the
first house gets wrong values without an error; change it to `cusps[1]`
(or `cusps[i + 1]` in a loop from 0).

**Polar circle:** within the polar circle, Placidus, Koch and Gauquelin
houses cannot be computed. The house functions then return Porphyry houses
and give the reason in the attribute `serr` of the result:

```python
res = swe.houses(jd, 70.0, 20.0, b'P')
cusps, ascmc = res
print(res.serr)        # within polar circle, switched to Porphyry
```

The house systems and their definitions: programmer's manual chapter 15,
<https://www.astro.com/swisseph/doc/swephprg3.htm>, and the Swiss Ephemeris 3
documentation, <https://www.astro.com/swisseph/doc/swisseph3.htm>.
