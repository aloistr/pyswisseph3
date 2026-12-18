# Errors and warnings

A fatal error of the C library raises `swisseph3.Error`, with the message
of the library:

```python
try:
    xx, retflags = swe.calc_ut(swe.julday(1000, 1, 1), swe.SE_SUN)
except swe.Error as e:
    print(e)     # swisseph3.calc_ut: SwissEph file 'sepl_06.se3' not found ...
```

Wrong argument types raise `TypeError`, invalid values `ValueError`; a body
number outside the range of a C int raises `OverflowError`.

Warnings of the C library, e.g. about a fallback, are returned in the
attribute `serr` of the result, which otherwise behaves like a plain tuple
or float (it prints, compares, unpacks and pickles the same way):

```python
res = swe.houses(jd, 70.0, 20.0, b'P')   # Placidus is impossible at 70 north
cusps, ascmc = res                       # Porphyry houses instead
print(res.serr)                          # within polar circle, switched to Porphyry
```

`serr` is `""` if there is no warning.

```{eval-rst}
.. autoexception:: swisseph3.Error
   :no-members:

.. autoclass:: swisseph3.Result
   :no-members:

.. autoclass:: swisseph3.FloatResult
   :no-members:
```
