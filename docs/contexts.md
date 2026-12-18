# Threads and contexts

Settings such as `set_ephe_path()`, `set_topo()` and `set_sid_mode()` are
kept per thread (since Swiss Ephemeris 3.00.01): a setting made in one
thread does not apply in another thread, e.g. in a thread pool or in the
worker threads of a web server. There the functions use the default
settings, e.g. the sidereal mode Fagan/Bradley.

A `swisseph3.Context` has settings, open files and saved positions of its
own (Swiss Ephemeris 3.01.00 and later, programmer's manual chapter 20). Its
methods are the module functions that use these settings, with the same
arguments, results and errors; they use the settings of the context in
whatever thread they are called. Each method calls the C function
`swe_ctx_` + name (e.g. `ctx.calc_ut()` calls `swe_ctx_calc_ut()`).

```python
lahiri = swe.Context()
lahiri.set_sid_mode(swe.SE_SIDM_LAHIRI)
raman = swe.Context()
raman.set_sid_mode(swe.SE_SIDM_RAMAN)
xx, retflags = lahiri.calc_ut(jd, swe.SE_MOON, swe.SEFLG_SIDEREAL)
cusps, ascmc = raman.houses_ex(jd, 47.37, 8.55, b'P', swe.SEFLG_SIDEREAL)
```

Contexts are independent of each other and of the module functions. The
functions that use no settings (`julday()`, `revjul()`, `degnorm()`,
`cotrans()` and the like) exist only as module functions. A context must not
be used by two threads at the same time. Its files are closed and its memory
is freed when the object is deleted.

```{eval-rst}
.. autoclass:: swisseph3.Context
   :no-members:
```
