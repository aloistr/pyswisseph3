/* Copyright (C) 2026 Astrodienst AG, Switzerland.  All rights reserved.

  This file is part of pyswisseph3, the Python extension to Swiss Ephemeris,
  maintained by Astrodienst AG.

  License: Swiss Ephemeris dual license, either the GNU Affero General Public
  License (AGPL) or the Swiss Ephemeris Professional License; see the file
  LICENSE for the conditions. Distributed with NO WARRANTY OF ANY KIND.
*/

/**
 *  \file pyswisseph3.c
 *
 *  pyswisseph3: Python extension to Swiss Ephemeris 3
 *  Repository: https://github.com/aloistr/pyswisseph3
 *
 *  Based on pyswisseph by Stanislas Marquis,
 *  https://github.com/astrorigin/pyswisseph
 *  Copyright (c) 2007-2023 Stanislas Marquis
 *  Stanislas Marquis keeps the copyright on his work.
 *
 *  Includes changes from pysweph by sailorfe,
 *  https://github.com/sailorfe/pysweph
 *  Copyright (c) 2025-2026 sailorfe
 */
/* Version of pyswisseph3, defined only here: setup.py reads PYSWE3_RELEASE
 * as the package version. In Python: swisseph.__release__ = PYSWE3_RELEASE,
 * swisseph.__version__ = PYSWE3_DATE (yyyymmdd, as in pyswisseph). The
 * version of the Swiss Ephemeris library is swisseph.version.
 * Numbering 0.x until the first release (Alois, 2026-11-29). */
#define PYSWE3_RELEASE          "0.1.0"
#define PYSWE3_DATE             20261129

/* Set the default argument for set_ephe_path function */
#ifndef PYSWE_DEFAULT_EPHE_PATH
#ifdef WIN32
#define PYSWE_DEFAULT_EPHE_PATH     "C:\\sweph\\ephe"
#else
#define PYSWE_DEFAULT_EPHE_PATH     "/usr/share/swisseph:/usr/local/share/swisseph"
#endif
#endif /* PYSWE_DEFAULT_EPHE_PATH */

/* Wether to automaticly set ephemeris path on module import */
#ifndef PYSWE_AUTO_SET_EPHE_PATH
#define PYSWE_AUTO_SET_EPHE_PATH    1
#endif

/* Dont modify below */

#define PY_SSIZE_T_CLEAN
#include <Python.h>
#include <swephexp.h>

/* Macros */
#define FUNCARGS_SELF       (PyObject *self)
#define FUNCARGS_KEYWDS     (PyObject *self, PyObject *args, PyObject *kwds)
#define PyModule_AddFloatConstant(m, nam, d) \
        PyModule_AddObject(m, nam, Py_BuildValue("d", d))
/* Add a constant under its pyswisseph name and under its C name, e.g.
 * PYSWE_INT(m, "SUN", SE_SUN) adds swisseph.SUN and swisseph.SE_SUN.
 * The pyswisseph names are kept for compatibility; documentation uses the
 * C names, as in the Swiss Ephemeris manual.
 */
#define PYSWE_INT(m, nam, cname) \
        (PyModule_AddIntConstant(m, nam, cname), \
         PyModule_AddIntConstant(m, #cname, cname))
#define PYSWE_FLOAT(m, nam, cname) \
        (PyModule_AddFloatConstant(m, nam, cname), \
         PyModule_AddFloatConstant(m, #cname, cname))
#define PYSWE_STR(m, nam, cname) \
        (PyModule_AddStringConstant(m, nam, cname), \
         PyModule_AddStringConstant(m, #cname, cname))

/* Helper functions */

/* Take a sequence and extract double
 * Return > 0 on error:
 *  1 (not a seq)
 *  2 (bad seq length)
 *  3 (bad item type)
 * => must raise TypeError
 * Return 4 if an exception is already raised (overflow)
 */
int py_seq2d(PyObject* seq, int len, double* res, char err[128])
{
    int i;
    PyObject* o;
    /* check it is a sequence */
    if (!PySequence_Check(seq)) {
        memset(err, 0, sizeof(char) * 128);
        strncpy(err, "is not a sequence object", 127);
        return 1;
    }
    /* check sequence length */
    if (PySequence_Length(seq) < len) {
        memset(err, 0, sizeof(char) * 128);
        snprintf(err, 127, "is not a sequence of length >= %d", len);
        return 2;
    }
    for (i = 0; i < len; ++i) {
        /* check there are numbers */
        o = PySequence_ITEM(seq, i);
        if (!PyNumber_Check(o)) {
            memset(err, 0, sizeof(char) * 128);
            snprintf(err, 127, "item %d is not a number", i);
            Py_DECREF(o);
            return 3;
        }
        /* extract number */
        if (PyFloat_Check(o)) {
            res[i] = PyFloat_AsDouble(o);
            if (res[i] == -1 && PyErr_Occurred()) {
                Py_DECREF(o);
                return 4;
            }
        }
        else if (PyLong_Check(o)) {
            res[i] = PyLong_AsDouble(o);
            if (res[i] == -1 && PyErr_Occurred()) {
                Py_DECREF(o);
                return 4;
            }
        }
        else { /* not an int or a float */
            memset(err, 0, sizeof(char) * 128);
            snprintf(err, 127, "item %d must be a float or int", i);
            Py_DECREF(o);
            return 3;
        }
        Py_DECREF(o);
    }
    return 0;
}

/* Take pyobject and extract planet id or star name
 * Return > 0 on error, raise TypeError invalid body type
 */
int py_obj2plstar(PyObject* body, int* pl, char** star)
{
    *pl = 0;
    *star = NULL;
    if (PyLong_CheckExact(body)) /* long -> planet */
        *pl = (int) PyLong_AsLong(body);
    else if (PyUnicode_CheckExact(body)) /* unicode -> fixed star */
        *star = (char*) PyUnicode_AsUTF8(body);
    else
        return 1;
    return 0;
}

/* swisseph.Error (module exception type) */
static PyObject * pyswe_Error;

/* Result types (pyswisseph3)
 * A function that has serr in the C API returns a tuple or a float as in
 * pyswisseph, so existing code unpacks it the same way, plus an attribute
 * serr with the warning text of the C function ("" if none).
 * swisseph.Result is a subclass of tuple, swisseph.FloatResult a subclass
 * of float; both print like their base type.
 */
static PyObject * pyswe_Result;      /* subclass of tuple */
static PyObject * pyswe_FloatResult; /* subclass of float */

/* Make a result type: a subclass of base with an instance dict (for serr) */
static PyObject * pyswe_make_result_type(const char *name, PyObject *base,
    const char *doc)
{
    PyObject *dict, *type;
    dict = Py_BuildValue("{s:s,s:s}", "__module__", "swisseph", "__doc__", doc);
    if (dict == NULL)
        return NULL;
    type = PyObject_CallFunction((PyObject *) &PyType_Type, "s(O)O",
        name, base, dict);
    Py_DECREF(dict);
    return type;
}

/* Wrap a value made by Py_BuildValue (reference stolen) as a result with
 * the attribute serr: a tuple becomes a swisseph.Result, a float a
 * swisseph.FloatResult.
 */
static PyObject * pyswe_result(PyObject *val, const char *serr)
{
    PyObject *res, *s;
    if (val == NULL)
        return NULL;
    if (PyTuple_Check(val))
        res = PyObject_CallFunctionObjArgs(pyswe_Result, val, NULL);
    else if (PyFloat_Check(val))
        res = PyObject_CallFunctionObjArgs(pyswe_FloatResult, val, NULL);
    else {
        PyErr_SetString(PyExc_SystemError, "swisseph: unexpected result type");
        res = NULL;
    }
    Py_DECREF(val);
    if (res == NULL)
        return NULL;
    /* serr may contain any byte; Latin-1 decoding never fails */
    s = PyUnicode_DecodeLatin1(serr, strlen(serr), NULL);
    if (s == NULL || PyObject_SetAttrString(res, "serr", s) < 0) {
        Py_XDECREF(s);
        Py_DECREF(res);
        return NULL;
    }
    Py_DECREF(s);
    return res;
}

/* House functions: within the polar circle (Placidus, Koch, Gauquelin
 * sectors) and if the Sun cannot be computed (Sunshine houses), the library
 * returns ERR but fills Porphyry cusps; the wrappers return them, with the
 * reason in serr. Only for an invalid Sun declination (Sunshine houses from
 * armc) the library sets all values to 0; then the wrappers raise
 * swisseph.Error. This tells the two cases apart.
 */
static int pyswe_cusps_are_zero(const double *cusps)
{
    int i;
    for (i = 1; i <= 12; i++)
        if (cusps[i] != 0)
            return 0;
    return 1;
}

/* swisseph.azalt */
PyDoc_STRVAR(pyswe_azalt__doc__,
"azalt($module, /, tjdut, flag, geopos, atpress, attemp, xin)\n"
"--\n"
"\n"
"Calculate the horizontal coordinates (azimuth and altitude) of a body from\n"
"its ecliptic or equatorial coordinates.\n"
"\n"
"The apparent altitude depends on the atmospheric pressure and temperature;\n"
"if only the true altitude is needed, any values may be given. If the body\n"
"is below the horizon, also taking into account the dip of the horizon for\n"
"an observer above sea level (see set_lapse_rate()), the apparent altitude\n"
"equals the true altitude.\n"
"\n"
"Args:\n"
"    tjdut (float): Julian day number, Universal Time.\n"
"    flag (int): SE_ECL2HOR (0) if xin holds ecliptic longitude and\n"
"        latitude, SE_EQU2HOR (1) if it holds right ascension and\n"
"        declination.\n"
"    geopos (sequence of 3 float): geographic longitude and latitude in\n"
"        degrees (east and north positive) and height above sea level in\n"
"        meters.\n"
"    atpress (float): atmospheric pressure in mbar (hPa); 0 means: estimate\n"
"        it from the height geopos[2] (1013.25 at sea level).\n"
"    attemp (float): atmospheric temperature in degrees Celsius.\n"
"    xin (sequence of 3 float): position of the body in degrees, ecliptic\n"
"        or equatorial according to flag; the third value (distance) is not\n"
"        used, but must be given.\n"
"\n"
"Returns:\n"
"    tuple of 3 float: azimuth, true altitude and apparent (refracted)\n"
"        altitude, in degrees. The azimuth is measured from the south point\n"
"        to the west (south 0, west 90, north 180, east 270).\n"
"\n"
"Raises:\n"
"    TypeError: if geopos or xin is not a sequence of at least 3 numbers.\n"
"\n"
"Example:\n"
"    >>> jd, zurich = 2460828.0, (8.55, 47.37, 400)\n"
"    >>> xx, retflags = swe.calc_ut(jd, swe.SE_SUN)\n"
"    >>> az, alt, appalt = swe.azalt(jd, swe.SE_ECL2HOR, zurich, 0, 10, xx)");

static PyObject * pyswe_azalt FUNCARGS_KEYWDS
{
    double jd, geo[3], xin[3], press, temp, xaz[3] = {0};
    int i, flag;
    PyObject *pygeo, *pyxin;
    char err[128] = {0};
    static char *kwlist[] = {"tjdut", "flag", "geopos", "atpress", "attemp",
                             "xin", NULL};
    if (!PyArg_ParseTupleAndKeywords(args, kwds, "diOddO", kwlist, &jd,
                                     &flag, &pygeo, &press, &temp, &pyxin))
        return NULL;
    /* extract geopos */
    i = py_seq2d(pygeo, 3, geo, err);
    if (i > 0)
        return i > 3 ? NULL : PyErr_Format(PyExc_TypeError,
                                           "swisseph.azalt: geopos: %s", err);
    /* extract xin */
    i = py_seq2d(pyxin, 3, xin, err);
    if (i > 0)
        return i > 3 ? NULL : PyErr_Format(PyExc_TypeError,
                                           "swisseph.azalt: xin: %s", err);
    swe_azalt(jd, flag, geo, press, temp, xin, xaz);
    return Py_BuildValue("ddd", xaz[0], xaz[1], xaz[2]);
}

/* swisseph.azalt_rev */
PyDoc_STRVAR(pyswe_azalt_rev__doc__,
"azalt_rev($module, /, tjdut, flag, geopos, azimuth, true_altitude)\n"
"--\n"
"\n"
"Calculate ecliptic or equatorial coordinates from azimuth and true\n"
"altitude.\n"
"\n"
"This is not precisely the reverse of azalt(): it expects the true\n"
"altitude. If only an apparent altitude is known, compute the true altitude\n"
"first with refrac().\n"
"\n"
"Args:\n"
"    tjdut (float): Julian day number, Universal Time.\n"
"    flag (int): SE_HOR2ECL (0) for ecliptic or SE_HOR2EQU (1) for\n"
"        equatorial coordinates.\n"
"    geopos (sequence of 3 float): geographic longitude and latitude in\n"
"        degrees (east and north positive) and height above sea level in\n"
"        meters (the height is not used).\n"
"    azimuth (float): azimuth in degrees, measured from the south point to\n"
"        the west.\n"
"    true_altitude (float): true altitude above the horizon in degrees.\n"
"\n"
"Returns:\n"
"    tuple of 2 float: ecliptic longitude and latitude (SE_HOR2ECL) or right\n"
"        ascension and declination (SE_HOR2EQU), in degrees.\n"
"\n"
"Raises:\n"
"    TypeError: if geopos is not a sequence of at least 3 numbers.\n"
"\n"
"Example:\n"
"    >>> lon, lat = swe.azalt_rev(2460828.0, swe.SE_HOR2ECL,\n"
"    ...                          (8.55, 47.37, 400), 90.0, 20.0)");

static PyObject * pyswe_azalt_rev FUNCARGS_KEYWDS
{
    double jd, geo[3], xin[2], xout[2] = {0};
    int i, flag;
    char err[128] = {0};
    PyObject *pygeo;
    static char *kwlist[] = {"tjdut", "flag", "geopos", "azimuth",
                             "true_altitude", NULL};
    if (!PyArg_ParseTupleAndKeywords(args, kwds, "diOdd", kwlist, &jd,
                                     &flag, &pygeo, &xin[0], &xin[1]))
        return NULL;
    /* extract geopos */
    i = py_seq2d(pygeo, 3, geo, err);
    if (i > 0)
        return i > 3 ? NULL : PyErr_Format(PyExc_TypeError,
                                        "swisseph.azalt_rev: geopos: %s", err);
    swe_azalt_rev(jd, flag, geo, xin, xout);
    return Py_BuildValue("dd", xout[0], xout[1]);
}

/* swisseph.calc */
PyDoc_STRVAR(pyswe_calc__doc__,
"calc($module, /, tjdet, planet, flags=258)\n"
"--\n"
"\n"
"Calculate the position of a planet, asteroid, lunar node or apogee, for a\n"
"time in Terrestrial Time (TT, formerly Ephemeris Time).\n"
"\n"
"calc() works like calc_ut(), but expects Terrestrial Time, where\n"
"tjdet = tjdut + deltat(tjdut).\n"
"\n"
"Args:\n"
"    tjdet (float): Julian day number, Terrestrial Time.\n"
"    planet (int): body number, e.g. SE_SUN, SE_MOON, SE_MEAN_NODE,\n"
"        SE_CHIRON, or SE_AST_OFFSET + the number of an asteroid.\n"
"    flags (int): bit flags for the kind of computation, e.g. SEFLG_SWIEPH,\n"
"        SEFLG_SPEED, SEFLG_EQUATORIAL, SEFLG_XYZ, SEFLG_HELCTR, SEFLG_TOPOCTR,\n"
"        SEFLG_SIDEREAL. Default: SEFLG_SWIEPH | SEFLG_SPEED (258).\n"
"\n"
"Returns:\n"
"    swisseph.Result: the tuple (xx, retflags), as for calc_ut().\n"
"    The attribute serr of the result holds a warning, or \"\" if there is\n"
"    none.\n"
"\n"
"Raises:\n"
"    swisseph.Error: on a fatal error, e.g. an illegal body number, a date\n"
"        beyond the limits of the ephemeris, or a missing or damaged\n"
"        ephemeris file.");

static PyObject * pyswe_calc FUNCARGS_KEYWDS
{
    double jd, xx[6] = {0};
    int ret, pl, flag = SEFLG_SWIEPH|SEFLG_SPEED;
    char err[256] = {0};
    static char *kwlist[] = {"tjdet", "planet", "flags", NULL};
    if (!PyArg_ParseTupleAndKeywords(args, kwds, "di|i", kwlist,
                                     &jd, &pl, &flag))
        return NULL;
    ret = swe_calc(jd, pl, flag, xx, err);
    if (ret < 0)
        return PyErr_Format(pyswe_Error, "swisseph.calc: %s", err);
    return pyswe_result(Py_BuildValue("(dddddd)i", xx[0],xx[1],xx[2],xx[3],xx[4],xx[5], ret), err);
}

/* swisseph.calc_pctr */
PyDoc_STRVAR(pyswe_calc_pctr__doc__,
"calc_pctr($module, /, tjdet, planet, center, flags=258)\n"
"--\n"
"\n"
"Calculate the position of a body as seen from another body (planetocentric\n"
"position), for a time in Terrestrial Time.\n"
"\n"
"Any body can be computed as seen from any other, e.g. Jupiter-centric\n"
"positions of planets, or an asteroid as seen from another asteroid or from\n"
"a planetary moon.\n"
"\n"
"Args:\n"
"    tjdet (float): Julian day number, Terrestrial Time.\n"
"    planet (int): body number of the target body.\n"
"    center (int): body number of the center body.\n"
"    flags (int): bit flags for the kind of computation, as for calc_ut().\n"
"        Default: SEFLG_SWIEPH | SEFLG_SPEED (258).\n"
"\n"
"Returns:\n"
"    swisseph.Result: the tuple (xx, retflags), as for calc_ut().\n"
"    The attribute serr of the result holds a warning, or \"\" if there is\n"
"    none.\n"
"\n"
"Raises:\n"
"    swisseph.Error: on a fatal error, e.g. an illegal body number, a date\n"
"        beyond the limits of the ephemeris, or a missing ephemeris file.\n"
"\n"
"Example:\n"
"    >>> xx, retflags = swe.calc_pctr(2461000.5, swe.SE_MOON, swe.SE_JUPITER)");

static PyObject * pyswe_calc_pctr FUNCARGS_KEYWDS
{
    double jd, xx[6] = {0};
    int ret, pl, plctr, flag = SEFLG_SWIEPH|SEFLG_SPEED;
    char err[256] = {0};
    static char* kwlist[] = {"tjdet", "planet", "center", "flags", NULL};
    if (!PyArg_ParseTupleAndKeywords(args, kwds, "dii|i", kwlist,
                                     &jd, &pl, &plctr, &flag))
        return NULL;
    ret = swe_calc_pctr(jd, pl, plctr, flag, xx, err);
    if (ret < 0)
        return PyErr_Format(pyswe_Error, "swisseph.calc_pctr: %s", err);
    return pyswe_result(Py_BuildValue("(dddddd)i",xx[0],xx[1],xx[2],xx[3],xx[4],xx[5],ret), err);
}

/* swisseph.calc_ut */
PyDoc_STRVAR(pyswe_calc_ut__doc__,
"calc_ut($module, /, tjdut, planet, flags=258)\n"
"--\n"
"\n"
"Calculate the position of a planet, asteroid, lunar node or apogee, for a\n"
"time in Universal Time (UT).\n"
"\n"
"calc_ut() and calc() work in the same way, except that calc() expects\n"
"Terrestrial Time (TT, formerly Ephemeris Time) and calc_ut() Universal Time.\n"
"For common astrological calculations, calc_ut() is all you need.\n"
"\n"
"Args:\n"
"    tjdut (float): Julian day number, Universal Time.\n"
"    planet (int): body number, e.g. SE_SUN, SE_MOON, SE_MEAN_NODE,\n"
"        SE_CHIRON, or SE_AST_OFFSET + the number of an asteroid.\n"
"    flags (int): bit flags for the kind of computation, e.g. SEFLG_SWIEPH,\n"
"        SEFLG_SPEED, SEFLG_EQUATORIAL, SEFLG_XYZ, SEFLG_HELCTR, SEFLG_TOPOCTR,\n"
"        SEFLG_SIDEREAL. Default: SEFLG_SWIEPH | SEFLG_SPEED (258).\n"
"\n"
"Returns:\n"
"    swisseph.Result: the tuple (xx, retflags)\n"
"        xx (tuple of 6 float): longitude, latitude, distance in AU, speed\n"
"            in longitude (deg/day), speed in latitude (deg/day), speed in\n"
"            distance (AU/day). With SEFLG_EQUATORIAL: right ascension,\n"
"            declination and their speeds instead of longitude, latitude\n"
"            and their speeds; with SEFLG_XYZ: x, y, z, dx, dy, dz in AU.\n"
"        retflags (int): bit flags for the kind of computation done. Usually\n"
"            equal to flags; a flag that cannot be fulfilled or makes no\n"
"            sense is removed, e.g. SEFLG_HELCTR when combined with\n"
"            SEFLG_TOPOCTR.\n"
"    The attribute serr of the result holds a warning, or \"\" if there is\n"
"    none.\n"
"\n"
"Raises:\n"
"    swisseph.Error: on a fatal error, e.g. an illegal body number, a date\n"
"        beyond the limits of the ephemeris, or a missing or damaged\n"
"        ephemeris file.\n"
"\n"
"Example:\n"
"    >>> xx, retflags = swe.calc_ut(2461000.5, swe.SE_SUN)\n"
"    >>> longitude = xx[0]");

static PyObject * pyswe_calc_ut FUNCARGS_KEYWDS
{
    double jd, xx[6] = {0};
    int ret, pl, flag = SEFLG_SWIEPH|SEFLG_SPEED;
    char err[256] = {0};
    static char *kwlist[] = {"tjdut", "planet", "flags", NULL};
    if (!PyArg_ParseTupleAndKeywords(args, kwds, "di|i", kwlist,
                                     &jd, &pl, &flag))
        return NULL;
    ret = swe_calc_ut(jd, pl, flag, xx, err);
    if (ret < 0)
        return PyErr_Format(pyswe_Error, "swisseph.calc_ut: %s", err);
    return pyswe_result(Py_BuildValue("(dddddd)i", xx[0],xx[1],xx[2],xx[3],xx[4],xx[5], ret), err);
}

/* swisseph.close */
PyDoc_STRVAR(pyswe_close__doc__,
"close($module, /)\n"
"--\n"
"\n"
"Release all resources (open files and allocated memory) used by Swiss\n"
"Ephemeris.\n"
"\n"
"After close(), no function of Swiss Ephemeris should be used unless\n"
"set_ephe_path() is called again and, if required, set_jpl_file().\n"
"\n"
"Returns:\n"
"    None");

static PyObject * pyswe_close FUNCARGS_SELF
{
    swe_close();
    Py_RETURN_NONE;
}

/* swisseph.cotrans */
PyDoc_STRVAR(pyswe_cotrans__doc__,
"cotrans($module, /, coord, eps)\n"
"--\n"
"\n"
"Transform coordinates from ecliptic to equatorial, or from equatorial to\n"
"ecliptic.\n"
"\n"
"The direction is given by the sign of eps: negative for ecliptic to\n"
"equatorial, positive for equatorial to ecliptic. For coordinates of date,\n"
"use the true obliquity of the ecliptic, i.e. the first value returned by\n"
"calc_ut() for SE_ECL_NUT.\n"
"\n"
"Args:\n"
"    coord (sequence of 3 float): longitude and latitude (or right\n"
"        ascension and declination) in degrees, and distance. The distance\n"
"        is returned unchanged and can be set to 1. Further items are\n"
"        ignored.\n"
"    eps (float): obliquity of the ecliptic in degrees; negative for\n"
"        ecliptic to equatorial, positive for equatorial to ecliptic.\n"
"\n"
"Returns:\n"
"    tuple of 3 float: the converted longitude and latitude (or right\n"
"    ascension and declination) in degrees, and the distance.\n"
"\n"
"Raises:\n"
"    TypeError: if coord is not a sequence of at least 3 numbers.\n"
"\n"
"Example:\n"
"    >>> ra, dec, dist = swe.cotrans((120.0, 5.0, 1.0), -23.44)");

static PyObject * pyswe_cotrans FUNCARGS_KEYWDS
{
    double xpo[3], xpn[3] = {0}, eps;
    PyObject *o;
    int i;
    char err[128] = {0};
    static char *kwlist[] = {"coord", "eps", NULL};
    if (!PyArg_ParseTupleAndKeywords(args, kwds, "Od", kwlist, &o, &eps))
        return NULL;
    /* extract coord */
    i = py_seq2d(o, 3, xpo, err);
    if (i > 0)
        return i > 3 ? NULL : PyErr_Format(PyExc_TypeError,
                                           "swisseph.cotrans: coord: %s", err);
    swe_cotrans(xpo, xpn, eps);
    return Py_BuildValue("ddd", xpn[0], xpn[1], xpn[2]);
}

/* swisseph.cotrans_sp */
PyDoc_STRVAR(pyswe_cotrans_sp__doc__,
"cotrans_sp($module, /, coord, eps)\n"
"--\n"
"\n"
"Transform coordinates and their speeds from ecliptic to equatorial, or\n"
"from equatorial to ecliptic.\n"
"\n"
"cotrans_sp() works like cotrans(), but also transforms the speeds.\n"
"\n"
"Args:\n"
"    coord (sequence of 6 float): longitude and latitude (or right\n"
"        ascension and declination) in degrees, distance, and their speeds,\n"
"        e.g. in degrees per day, as returned by calc_ut(). The distance\n"
"        and its speed are returned unchanged. Further items are ignored.\n"
"    eps (float): obliquity of the ecliptic in degrees; negative for\n"
"        ecliptic to equatorial, positive for equatorial to ecliptic.\n"
"\n"
"Returns:\n"
"    tuple of 6 float: the converted coordinates and speeds, in the order\n"
"    of coord.\n"
"\n"
"Raises:\n"
"    TypeError: if coord is not a sequence of at least 6 numbers.\n"
"\n"
"Example:\n"
"    >>> xx, retflags = swe.calc_ut(2461000.5, swe.SE_MARS)\n"
"    >>> eq = swe.cotrans_sp(xx, -23.44)");

static PyObject * pyswe_cotrans_sp FUNCARGS_KEYWDS
{
    double xpo[6], xpn[6] = {0}, eps;
    int i;
    PyObject *o;
    char err[128] = {0};
    static char *kwlist[] = {"coord", "eps", NULL};
    if (!PyArg_ParseTupleAndKeywords(args, kwds, "Od", kwlist, &o, &eps))
        return NULL;
    /* extract coord */
    i = py_seq2d(o, 6, xpo, err);
    if (i > 0)
        return i > 3 ? NULL : PyErr_Format(PyExc_TypeError,
                                        "swisseph.cotrans_sp: coord: %s", err);
    swe_cotrans_sp(xpo, xpn, eps);
    return Py_BuildValue("dddddd", xpn[0],xpn[1],xpn[2],xpn[3],xpn[4],xpn[5]);
}

/* swisseph.cs2degstr */
PyDoc_STRVAR(pyswe_cs2degstr__doc__,
"cs2degstr($module, /, cs)\n"
"--\n"
"\n"
"Format an angle in centiseconds as degrees, minutes and seconds within the\n"
"zodiac sign.\n"
"\n"
"A centisecond is 1/100 of an arcsecond; 1 degree is 360000 centiseconds.\n"
"The angle is taken modulo 30 degrees, i.e. as the position within its\n"
"sign (negative values wrap in the same way, e.g. -1 degree gives 29\n"
"degrees). It is rounded to whole arcseconds, but never up to the next\n"
"sign: 29 degrees 59 minutes 59.5 seconds gives 29 degrees 59 minutes 59\n"
"seconds.\n"
"\n"
"Args:\n"
"    cs (int): angle in centiseconds, a 32-bit signed integer.\n"
"\n"
"Returns:\n"
"    str: two characters of degrees (with a leading space below 10), the\n"
"    degree sign (Unicode U+00B0), two digits of minutes, an apostrophe and\n"
"    two digits of seconds, e.g. \" 4\\u00b047'17\" for 98923700 (274 degrees\n"
"    47 minutes 17 seconds).\n"
"\n"
"Example:\n"
"    >>> s = swe.cs2degstr(98923700)\n"
"    >>> s == \" 4\\u00b047'17\"\n"
"    True");

static PyObject * pyswe_cs2degstr FUNCARGS_KEYWDS
{
    int cs;
    char ret[16]; /* "dd", degree sign (2 bytes UTF-8), "mm'ss", NUL: 10 */
    static char *kwlist[] = {"cs", NULL};
    if (!PyArg_ParseTupleAndKeywords(args, kwds, "i", kwlist, &cs))
        return NULL;
    swe_cs2degstr(cs, ret);
    return Py_BuildValue("s", ret);
}

/* swisseph.cs2lonlatstr */
PyDoc_STRVAR(pyswe_cs2lonlatstr__doc__,
"cs2lonlatstr($module, /, cs, plus, minus)\n"
"--\n"
"\n"
"Format a longitude or latitude in centiseconds as a string like \"52S15'07\",\n"
"with a direction letter between degrees and minutes.\n"
"\n"
"A centisecond is 1/100 of an arcsecond; 1 degree is 360000 centiseconds.\n"
"The angle is rounded to whole arcseconds. The string has the degrees\n"
"(without leading zeros, at most 3 digits), the character plus (for\n"
"cs >= 0) or minus (for cs < 0), two digits of minutes and, only if the\n"
"seconds are not 0, an apostrophe and two digits of seconds.\n"
"\n"
"Args:\n"
"    cs (int): angle in centiseconds, a 32-bit signed integer.\n"
"    plus (bytes): character for positive values, a bytes object of length\n"
"        1, e.g. b'N' or b'E'.\n"
"    minus (bytes): character for negative values, a bytes object of length\n"
"        1, e.g. b'S' or b'W'.\n"
"\n"
"Returns:\n"
"    str: e.g. \"52S15'07\", or \"12N30\" if the seconds are 0.\n"
"\n"
"Raises:\n"
"    TypeError: if plus or minus is not a bytes object of length 1.\n"
"\n"
"Example:\n"
"    >>> swe.cs2lonlatstr(-(52 * 360000 + 15 * 6000 + 700), b'N', b'S')\n"
"    \"52S15'07\"");

static PyObject * pyswe_cs2lonlatstr FUNCARGS_KEYWDS
{
    int cs;
    char ret[10], plus, minus;
    static char *kwlist[] = {"cs", "plus", "minus", NULL};
    if (!PyArg_ParseTupleAndKeywords(args, kwds, "icc", kwlist,
                                     &cs, &plus, &minus))
        return NULL;
    swe_cs2lonlatstr(cs, plus, minus, ret);
    return Py_BuildValue("s", ret);
}

/* swisseph.cs2timestr */
PyDoc_STRVAR(pyswe_cs2timestr__doc__,
"cs2timestr($module, /, cs, sep, suppresszero=False)\n"
"--\n"
"\n"
"Format a time in centiseconds as a string \"hh:mm:ss\".\n"
"\n"
"For times, a centisecond is 1/100 of a second; 1 hour is 360000\n"
"centiseconds. The time is rounded to whole seconds and taken modulo 24\n"
"hours, e.g. 25 hours give \"01:00:00\" and -1 second gives \"23:59:59\".\n"
"\n"
"Args:\n"
"    cs (int): time in centiseconds, a 32-bit signed integer.\n"
"    sep (bytes): separator between hours, minutes and seconds, a bytes\n"
"        object of length 1, e.g. b':'.\n"
"    suppresszero (bool): if true, the seconds are left out when they are 0\n"
"        (\"hh:mm\"). Default: False.\n"
"\n"
"Returns:\n"
"    str: the time, e.g. \"23:36:00\", or \"23:36\" with suppresszero.\n"
"\n"
"Raises:\n"
"    TypeError: if sep is not a bytes object of length 1.\n"
"\n"
"Example:\n"
"    >>> swe.cs2timestr(8496000, b':')\n"
"    '23:36:00'");

static PyObject * pyswe_cs2timestr FUNCARGS_KEYWDS
{
    int cs, suppresszero = 0;
    char sep, ret[9]; /* format "c" fills a char */
    static char *kwlist[] = {"cs", "sep", "suppresszero", NULL};
    if (!PyArg_ParseTupleAndKeywords(args, kwds, "ic|i", kwlist,
                                     &cs, &sep, &suppresszero))
        return NULL;
    swe_cs2timestr(cs, sep, suppresszero, ret);
    return Py_BuildValue("s", ret);
}

/* swisseph.csnorm */
PyDoc_STRVAR(pyswe_csnorm__doc__,
"csnorm($module, /, cs)\n"
"--\n"
"\n"
"Normalize an angle in centiseconds to the range 0 <= cs < 360 degrees.\n"
"\n"
"A centisecond is 1/100 of an arcsecond; 1 degree is 360000 centiseconds,\n"
"360 degrees are 129600000. The centisecond functions are no longer used by\n"
"Swiss Ephemeris, but are still available.\n"
"\n"
"Args:\n"
"    cs (int): angle in centiseconds, a 32-bit signed integer (-2147483648\n"
"        to 2147483647, about -5965 to 5965 degrees).\n"
"\n"
"Returns:\n"
"    int: the angle in centiseconds, from 0 to 129599999.\n"
"\n"
"Example:\n"
"    >>> swe.csnorm(540 * 360000)\n"
"    64800000");

static PyObject * pyswe_csnorm FUNCARGS_KEYWDS
{
    int cs;
    static char *kwlist[] = {"cs", NULL};
    if (!PyArg_ParseTupleAndKeywords(args, kwds, "i", kwlist, &cs))
        return NULL;
    return Py_BuildValue("i", swe_csnorm(cs));
}

/* swisseph.csroundsec */
PyDoc_STRVAR(pyswe_csroundsec__doc__,
"csroundsec($module, /, cs)\n"
"--\n"
"\n"
"Round an angle in centiseconds to whole arcseconds, but never up to the\n"
"next zodiac sign.\n"
"\n"
"A centisecond is 1/100 of an arcsecond; 1 degree is 360000 centiseconds.\n"
"A value that would be rounded up to a multiple of 30 degrees (the start of\n"
"a sign) is rounded down instead: 29 degrees 59 minutes 59.5 seconds\n"
"becomes 29 degrees 59 minutes 59 seconds, not 30 degrees.\n"
"\n"
"Args:\n"
"    cs (int): angle in centiseconds, a 32-bit signed integer.\n"
"\n"
"Returns:\n"
"    int: the rounded angle in centiseconds, a multiple of 100.\n"
"\n"
"Example:\n"
"    >>> swe.csroundsec(150)\n"
"    200\n"
"    >>> swe.csroundsec(30 * 360000 - 50)\n"
"    10799900");

static PyObject * pyswe_csroundsec FUNCARGS_KEYWDS
{
    int cs;
    static char *kwlist[] = {"cs", NULL};
    if (!PyArg_ParseTupleAndKeywords(args, kwds, "i", kwlist, &cs))
        return NULL;
    return Py_BuildValue("i", swe_csroundsec(cs));
}

/* swisseph.d2l */
PyDoc_STRVAR(pyswe_d2l__doc__,
"d2l($module, /, d)\n"
"--\n"
"\n"
"Round a float to the nearest integer.\n"
"\n"
"Halves are rounded away from zero, e.g. 90.5 to 91 and -90.5 to -91.\n"
"There is no overflow check: the result is wrong if d is outside the range\n"
"of a 32-bit signed integer (-2147483648 to 2147483647).\n"
"\n"
"Args:\n"
"    d (float): the number to be rounded.\n"
"\n"
"Returns:\n"
"    int: the rounded number.\n"
"\n"
"Example:\n"
"    >>> swe.d2l(90.5)\n"
"    91\n"
"    >>> swe.d2l(-90.5)\n"
"    -91");

static PyObject * pyswe_d2l FUNCARGS_KEYWDS
{
    double d;
    static char *kwlist[] = {"d", NULL};
    if (!PyArg_ParseTupleAndKeywords(args, kwds, "d", kwlist, &d))
        return NULL;
    /* swe_d2l() returns int32; "l" needs a long */
    return Py_BuildValue("l", (long) swe_d2l(d));
}

/* swisseph.date_conversion */
PyDoc_STRVAR(pyswe_date_conversion__doc__,
"date_conversion($module, /, year, month, day, hour=12.0, cal=b'g')\n"
"--\n"
"\n"
"Convert a calendar date and time into a Julian day number, and check\n"
"whether the date is legal.\n"
"\n"
"date_conversion() works like julday(), but checks in addition whether the\n"
"date is legal. An illegal date is still converted: e.g. 32 January 1993\n"
"gives the Julian day number of 1 February 1993, which is returned as the\n"
"corrected date. An hour below 0, or of 24 or more, moves the date to\n"
"another day and so also makes it illegal. Years before 1 CE use\n"
"astronomical numbering: year 0 is 1 BCE, year -1 is 2 BCE, etc.\n"
"\n"
"Args:\n"
"    year (int): year.\n"
"    month (int): month, 1 to 12.\n"
"    day (int): day of the month.\n"
"    hour (float): time of day in hours, decimal with fraction. Default:\n"
"        12.0 (noon).\n"
"    cal (bytes): calendar of the date, b'g' for the Gregorian or b'j' for\n"
"        the Julian calendar. Default: b'g'.\n"
"\n"
"Returns:\n"
"    tuple: (isvalid, jd, date)\n"
"        isvalid (bool): True if the date is legal, else False;\n"
"        jd (float): Julian day number;\n"
"        date (tuple): (year, month, day, hour) as returned by revjul(): the\n"
"            input date if it is legal, else the corrected date.\n"
"\n"
"Raises:\n"
"    TypeError: if cal is not a bytes object of length 1, e.g. the str \"g\".\n"
"    ValueError: if cal is not b'g' or b'j'.\n"
"\n"
"Example:\n"
"    >>> swe.date_conversion(1993, 1, 32, 0.0)\n"
"    (False, 2449019.5, (1993, 2, 1, 0.0))");

static PyObject * pyswe_date_conversion FUNCARGS_KEYWDS
{
    int year, month, day, ret, y, m, d;
    double jd, hour = 12.0, h;
    char cal = 'g';
    static char *kwlist[] = {"year", "month", "day", "hour", "cal", NULL};
    if (!PyArg_ParseTupleAndKeywords(args, kwds, "iii|dc", kwlist,
                                     &year, &month, &day, &hour, &cal))
        return NULL;
    if (cal != 'g' && cal != 'j')
        return PyErr_Format(PyExc_ValueError, "swisseph.date_conversion:"
                            " invalid calendar b'%c', must be b'g' or b'j'",
                            cal);
    ret = swe_date_conversion(year, month, day, hour, cal, &jd);
    if (ret == 0) {
        y = year;
        m = month;
        d = day;
        h = hour;
    }
    else
        swe_revjul(jd, cal == 'g' ? SE_GREG_CAL : SE_JUL_CAL, &y, &m, &d, &h);
    return Py_BuildValue("Od(iiid)", ret == 0 ? Py_True : Py_False, jd,
                         y, m, d, h);
}

/* swisseph.day_of_week */
PyDoc_STRVAR(pyswe_day_of_week__doc__,
"day_of_week($module, /, jd)\n"
"--\n"
"\n"
"Return the day of the week of a Julian day number.\n"
"\n"
"Args:\n"
"    jd (float): Julian day number. A day begins at midnight, i.e. at a\n"
"        Julian day number with the fraction .5.\n"
"\n"
"Returns:\n"
"    int: day of the week, Monday = 0, Tuesday = 1, ..., Sunday = 6.\n"
"\n"
"Example:\n"
"    >>> swe.day_of_week(swe.julday(2000, 1, 1))\n"
"    5");

static PyObject * pyswe_day_of_week FUNCARGS_KEYWDS
{
    double jd;
    static char *kwlist[] = {"jd", NULL};
    if (!PyArg_ParseTupleAndKeywords(args, kwds, "d", kwlist, &jd))
        return NULL;
    return Py_BuildValue("i", swe_day_of_week(jd));
}

/* swisseph.deg_midp */
PyDoc_STRVAR(pyswe_deg_midp__doc__,
"deg_midp($module, /, x1, x2)\n"
"--\n"
"\n"
"Calculate the midpoint of two angles in degrees.\n"
"\n"
"The midpoint lies on the shorter arc between x1 and x2. If the two angles\n"
"are exactly 180 degrees apart, the result is x2 - 90 degrees (normalized),\n"
"e.g. deg_midp(0, 180) is 90 and deg_midp(180, 0) is 270.\n"
"\n"
"Args:\n"
"    x1 (float): first angle, in degrees.\n"
"    x2 (float): second angle, in degrees.\n"
"\n"
"Returns:\n"
"    float: the midpoint in degrees, in the range 0 <= midpoint < 360.\n"
"\n"
"Example:\n"
"    >>> swe.deg_midp(350.0, 10.0)\n"
"    0.0");

static PyObject * pyswe_deg_midp FUNCARGS_KEYWDS
{
    double x1, x2;
    static char *kwlist[] = {"x1", "x2", NULL};
    if (!PyArg_ParseTupleAndKeywords(args, kwds, "dd", kwlist, &x1, &x2))
        return NULL;
    return Py_BuildValue("d", swe_deg_midp(x1, x2));
}

/* swisseph.degnorm */
PyDoc_STRVAR(pyswe_degnorm__doc__,
"degnorm($module, /, x)\n"
"--\n"
"\n"
"Normalize an angle in degrees to the range 0 <= x < 360.\n"
"\n"
"Args:\n"
"    x (float): angle in degrees.\n"
"\n"
"Returns:\n"
"    float: the angle modulo 360, from 0 (included) to 360 (excluded).\n"
"\n"
"Example:\n"
"    >>> swe.degnorm(-30.5)\n"
"    329.5");

static PyObject * pyswe_degnorm FUNCARGS_KEYWDS
{
    double x;
    static char *kwlist[] = {"x", NULL};
    if (!PyArg_ParseTupleAndKeywords(args, kwds, "d", kwlist, &x))
        return NULL;
    return Py_BuildValue("d", swe_degnorm(x));
}

/* swisseph.deltat */
PyDoc_STRVAR(pyswe_deltat__doc__,
"deltat($module, /, tjdut)\n"
"--\n"
"\n"
"Return Delta T, the difference TT - UT, for a time in Universal Time.\n"
"\n"
"Delta T is the difference between Terrestrial Time (TT, formerly Ephemeris\n"
"Time), used for planets and fixed stars, and Universal Time (UT), used for\n"
"houses and sidereal time: tjdet = tjdut + deltat(tjdut). Functions with\n"
"\"_ut\" in their name, e.g. calc_ut(), apply Delta T themselves; Delta T is\n"
"needed only to call functions that expect TT, e.g. calc().\n"
"\n"
"This is the older Delta T function; it guesses which ephemeris is in use.\n"
"It is safe only if your program always uses the same ephemeris flag and\n"
"the same ephemeris files, and calls set_ephe_path() (with SEFLG_SWIEPH) or\n"
"set_jpl_file() (with SEFLG_JPLEPH) first. deltat_ex() is safer. If a fixed\n"
"Delta T was set with set_delta_t_userdef(), that value is returned.\n"
"\n"
"Args:\n"
"    tjdut (float): Julian day number, Universal Time.\n"
"\n"
"Returns:\n"
"    float: Delta T in days (multiply by 86400 for seconds).\n"
"\n"
"Example:\n"
"    >>> tjdut = swe.julday(2000, 1, 1, 12.0)\n"
"    >>> tjdet = tjdut + swe.deltat(tjdut)");

static PyObject * pyswe_deltat FUNCARGS_KEYWDS
{
    double jd;
    static char *kwlist[] = {"tjdut", NULL};
    if (!PyArg_ParseTupleAndKeywords(args, kwds, "d", kwlist, &jd))
        return NULL;
    return Py_BuildValue("d", swe_deltat(jd));
}

/* swisseph.deltat_ex */
PyDoc_STRVAR(pyswe_deltat_ex__doc__,
"deltat_ex($module, /, tjdut, flag)\n"
"--\n"
"\n"
"Return Delta T, the difference TT - UT, for a time in Universal Time and a\n"
"given ephemeris.\n"
"\n"
"Delta T depends on the tidal acceleration of the Moon, which depends on\n"
"the ephemeris. deltat_ex() returns the Delta T that fits the ephemeris\n"
"given by flag (unless set_tid_acc() was used), while the older deltat()\n"
"guesses the ephemeris; deltat_ex() is therefore safer. If a fixed Delta T\n"
"was set with set_delta_t_userdef(), that value is returned.\n"
"\n"
"Terrestrial Time (TT) and Universal Time (UT) are related by\n"
"tjdet = tjdut + deltat_ex(tjdut, flag); to compute UT from TT, iterate as\n"
"in the example. Functions with \"_ut\" in their name, e.g. calc_ut() or\n"
"fixstar2_ut(), apply Delta T themselves; Delta T is needed only to call\n"
"functions that expect TT, e.g. calc() or fixstar2().\n"
"\n"
"Args:\n"
"    tjdut (float): Julian day number, Universal Time.\n"
"    flag (int): ephemeris flag, SEFLG_SWIEPH or SEFLG_JPLEPH. Other bits\n"
"        are ignored, so the flags given to calc() can be passed.\n"
"\n"
"Returns:\n"
"    swisseph.FloatResult: Delta T in days (a float; multiply by 86400 for\n"
"        seconds).\n"
"    The attribute serr of the result holds a warning, or \"\" if there is\n"
"    none.\n"
"\n"
"Example:\n"
"    >>> tjdut = swe.julday(2000, 1, 1, 12.0)\n"
"    >>> tjdet = tjdut + swe.deltat_ex(tjdut, swe.SEFLG_SWIEPH)\n"
"    >>> tjdut = tjdet\n"
"    >>> for i in range(3):\n"
"    ...     tjdut = tjdet - swe.deltat_ex(tjdut, swe.SEFLG_SWIEPH)");

static PyObject * pyswe_deltat_ex FUNCARGS_KEYWDS
{
    double jd, ret;
    int flag;
    char err[256] = {0}; // Already correctly declared
    static char* kwlist[] = {"tjdut", "flag", NULL};
    if (!PyArg_ParseTupleAndKeywords(args, kwds, "di", kwlist, &jd, &flag))
        return NULL;

    ret = swe_deltat_ex(jd, flag, err);

    return pyswe_result(Py_BuildValue("d", ret), err);
}

/* swisseph.difcs2n */
PyDoc_STRVAR(pyswe_difcs2n__doc__,
"difcs2n($module, /, p1, p2)\n"
"--\n"
"\n"
"Calculate the difference p1 - p2 of two angles in centiseconds, normalized\n"
"to the range -180 <= difference < 180 degrees.\n"
"\n"
"A centisecond is 1/100 of an arcsecond; 1 degree is 360000 centiseconds,\n"
"180 degrees are 64800000.\n"
"\n"
"Args:\n"
"    p1 (int): first angle in centiseconds, a 32-bit signed integer.\n"
"    p2 (int): second angle in centiseconds, a 32-bit signed integer.\n"
"\n"
"Returns:\n"
"    int: p1 - p2 in centiseconds, from -64800000 to 64799999.\n"
"\n"
"Example:\n"
"    >>> swe.difcs2n(350 * 360000, 10 * 360000)\n"
"    -7200000");

static PyObject * pyswe_difcs2n FUNCARGS_KEYWDS
{
    int p1, p2;
    static char *kwlist[] = {"p1", "p2", NULL};
    if (!PyArg_ParseTupleAndKeywords(args, kwds, "ii", kwlist, &p1, &p2))
        return NULL;
    return Py_BuildValue("i", swe_difcs2n(p1, p2));
}

/* swisseph.difcsn */
PyDoc_STRVAR(pyswe_difcsn__doc__,
"difcsn($module, /, p1, p2)\n"
"--\n"
"\n"
"Calculate the difference p1 - p2 of two angles in centiseconds, normalized\n"
"to the range 0 <= difference < 360 degrees.\n"
"\n"
"A centisecond is 1/100 of an arcsecond; 1 degree is 360000 centiseconds,\n"
"360 degrees are 129600000.\n"
"\n"
"Args:\n"
"    p1 (int): first angle in centiseconds, a 32-bit signed integer.\n"
"    p2 (int): second angle in centiseconds, a 32-bit signed integer.\n"
"\n"
"Returns:\n"
"    int: p1 - p2 in centiseconds, from 0 to 129599999.\n"
"\n"
"Example:\n"
"    >>> swe.difcsn(10 * 360000, 350 * 360000)\n"
"    7200000");

static PyObject * pyswe_difcsn FUNCARGS_KEYWDS
{
    int p1, p2;
    static char *kwlist[] = {"p1", "p2", NULL};
    if (!PyArg_ParseTupleAndKeywords(args, kwds, "ii", kwlist, &p1, &p2))
        return NULL;
    return Py_BuildValue("i", swe_difcsn(p1, p2));
}

/* swisseph.difdeg2n */
PyDoc_STRVAR(pyswe_difdeg2n__doc__,
"difdeg2n($module, /, p1, p2)\n"
"--\n"
"\n"
"Calculate the difference p1 - p2 of two angles in degrees, normalized to\n"
"the range -180 <= difference < 180.\n"
"\n"
"Args:\n"
"    p1 (float): first angle, in degrees.\n"
"    p2 (float): second angle, in degrees.\n"
"\n"
"Returns:\n"
"    float: p1 - p2 in degrees, from -180 (included) to 180 (excluded).\n"
"\n"
"Example:\n"
"    >>> swe.difdeg2n(350.0, 10.0)\n"
"    -20.0");

static PyObject * pyswe_difdeg2n FUNCARGS_KEYWDS
{
    double p1, p2;
    static char *kwlist[] = {"p1", "p2", NULL};
    if (!PyArg_ParseTupleAndKeywords(args, kwds, "dd", kwlist, &p1, &p2))
        return NULL;
    return Py_BuildValue("d", swe_difdeg2n(p1, p2));
}

/* swisseph.difdegn */
PyDoc_STRVAR(pyswe_difdegn__doc__,
"difdegn($module, /, p1, p2)\n"
"--\n"
"\n"
"Calculate the difference p1 - p2 of two angles in degrees, normalized to\n"
"the range 0 <= difference < 360.\n"
"\n"
"Args:\n"
"    p1 (float): first angle, in degrees.\n"
"    p2 (float): second angle, in degrees.\n"
"\n"
"Returns:\n"
"    float: p1 - p2 in degrees, from 0 (included) to 360 (excluded).\n"
"\n"
"Example:\n"
"    >>> swe.difdegn(10.0, 350.0)\n"
"    20.0");

static PyObject * pyswe_difdegn FUNCARGS_KEYWDS
{
    double p1, p2;
    static char *kwlist[] = {"p1", "p2", NULL};
    if (!PyArg_ParseTupleAndKeywords(args, kwds, "dd", kwlist, &p1, &p2))
        return NULL;
    return Py_BuildValue("d", swe_difdegn(p1, p2));
}

/* swisseph.difrad2n */
PyDoc_STRVAR(pyswe_difrad2n__doc__,
"difrad2n($module, /, p1, p2)\n"
"--\n"
"\n"
"Calculate the difference p1 - p2 of two angles in radians, normalized to\n"
"the range -pi <= difference < pi.\n"
"\n"
"Args:\n"
"    p1 (float): first angle, in radians.\n"
"    p2 (float): second angle, in radians.\n"
"\n"
"Returns:\n"
"    float: p1 - p2 in radians, from -pi (included) to pi (excluded).");

static PyObject * pyswe_difrad2n FUNCARGS_KEYWDS
{
    double p1, p2;
    static char *kwlist[] = {"p1", "p2", NULL};
    if (!PyArg_ParseTupleAndKeywords(args, kwds, "dd", kwlist, &p1, &p2))
        return NULL;
    return Py_BuildValue("d", swe_difrad2n(p1, p2));
}

/* swisseph.fixstar */
PyDoc_STRVAR(pyswe_fixstar__doc__,
"fixstar($module, /, star, tjdet, flags=2)\n"
"--\n"
"\n"
"Calculate the position of a fixed star, for a time in Terrestrial Time\n"
"(TT); older version of fixstar2().\n"
"\n"
"fixstar() works like fixstar_ut(), but expects Terrestrial Time, where\n"
"tjdet = tjdut + deltat(tjdut). For new code, fixstar2() is recommended.\n"
"\n"
"Args:\n"
"    star (str): the star to search for, as for fixstar_ut(): the beginning\n"
"        of a traditional name, e.g. \"aldeb\", a comma and the nomenclature\n"
"        name, e.g. \",alTau\", or a sequential number, e.g. \"1\".\n"
"    tjdet (float): Julian day number, Terrestrial Time.\n"
"    flags (int): bit flags for the kind of computation, as for calc_ut().\n"
"        Default: SEFLG_SWIEPH (2), without speeds.\n"
"\n"
"Returns:\n"
"    swisseph.Result: the tuple (xx, stnam, retflags), as for fixstar2_ut().\n"
"    The attribute serr of the result holds a warning, or \"\" if there is\n"
"    none.\n"
"\n"
"Raises:\n"
"    swisseph.Error: if the star or the star file is not found, or on\n"
"        another fatal error.");

static PyObject * pyswe_fixstar FUNCARGS_KEYWDS
{
    char *star, st[(SE_MAX_STNAME*2)+1] = {0}, err[256] = {0};
    double jd, xx[6] = {0};
    int ret, flag = SEFLG_SWIEPH;
    static char *kwlist[] = {"star", "tjdet", "flags", NULL};
    if (!PyArg_ParseTupleAndKeywords(args, kwds, "sd|i", kwlist,
                                     &star, &jd, &flag))
        return NULL;
    memset(st, 0, (SE_MAX_STNAME*2)+1);
    strncpy(st, star, SE_MAX_STNAME*2);
    ret = swe_fixstar(st, jd, flag, xx, err);
    if (ret < 0)
        return PyErr_Format(pyswe_Error, "swisseph.fixstar: %s", err);
    return pyswe_result(Py_BuildValue("(dddddd)si",
                         xx[0],xx[1],xx[2],xx[3],xx[4],xx[5],st,ret), err);
}

/* swisseph.fixstar2 */
PyDoc_STRVAR(pyswe_fixstar2__doc__,
"fixstar2($module, /, star, tjdet, flags=2)\n"
"--\n"
"\n"
"Calculate the position of a fixed star, for a time in Terrestrial Time\n"
"(TT).\n"
"\n"
"fixstar2() works like fixstar2_ut(), but expects Terrestrial Time, where\n"
"tjdet = tjdut + deltat(tjdut).\n"
"\n"
"Args:\n"
"    star (str): the star to search for, as for fixstar2_ut(): a\n"
"        traditional name, e.g. \"Aldebaran\" (\"aldeb%\" for the beginning of\n"
"        a name), a comma and the nomenclature name, e.g. \",alTau\", or a\n"
"        sequential number, e.g. \"1\".\n"
"    tjdet (float): Julian day number, Terrestrial Time.\n"
"    flags (int): bit flags for the kind of computation, as for calc_ut().\n"
"        Default: SEFLG_SWIEPH (2), without speeds.\n"
"\n"
"Returns:\n"
"    swisseph.Result: the tuple (xx, stnam, retflags), as for fixstar2_ut().\n"
"    The attribute serr of the result holds a warning, or \"\" if there is\n"
"    none.\n"
"\n"
"Raises:\n"
"    swisseph.Error: if the star is not found (also if the star file is\n"
"        missing), or on another fatal error.");

static PyObject * pyswe_fixstar2 FUNCARGS_KEYWDS
{
    char *star, st[(SE_MAX_STNAME*2)+1] = {0}, err[256] = {0};
    double jd, xx[6] = {0};
    int ret, flag = SEFLG_SWIEPH;
    static char *kwlist[] = {"star", "tjdet", "flags", NULL};
    if (!PyArg_ParseTupleAndKeywords(args, kwds, "sd|i", kwlist,
                                     &star, &jd, &flag))
        return NULL;
    memset(st, 0, (SE_MAX_STNAME*2)+1);
    strncpy(st, star, SE_MAX_STNAME*2);
    ret = swe_fixstar2(st, jd, flag, xx, err);
    if (ret < 0)
        return PyErr_Format(pyswe_Error, "swisseph.fixstar2: %s", err);
    return pyswe_result(Py_BuildValue("(dddddd)si",
                         xx[0],xx[1],xx[2],xx[3],xx[4],xx[5],st,ret), err);
}

/* swisseph.fixstar2_mag */
PyDoc_STRVAR(pyswe_fixstar2_mag__doc__,
"fixstar2_mag($module, /, star)\n"
"--\n"
"\n"
"Return the magnitude of a fixed star.\n"
"\n"
"Strictly speaking, the magnitudes are valid for the year 2000 only:\n"
"changes in brightness due to the variability of a star or to the change of\n"
"its distance are not taken into account. For stars of constant absolute\n"
"magnitude, the change can be ignored for the historical period; e.g. the\n"
"magnitude of Sirius is -1.46 today and was -1.44 in 3000 BCE.\n"
"\n"
"fixstar2_mag() searches star names as fixstar2_ut() does, and it is faster\n"
"than fixstar_mag() if many stars are looked up.\n"
"\n"
"Args:\n"
"    star (str): the star to search for, as for fixstar2_ut(): a traditional\n"
"        name, e.g. \"Sirius\" (\"sir%\" for the beginning of a name), a comma\n"
"        and the nomenclature name, e.g. \",alCMa\", or a sequential number,\n"
"        e.g. \"1\".\n"
"\n"
"Returns:\n"
"    swisseph.Result: the tuple (mag, stnam)\n"
"        mag (float): the magnitude of the star.\n"
"        stnam (str): name of the star found, as \"traditional\n"
"            name,nomenclature name\", e.g. \"Sirius,alCMa\".\n"
"    The attribute serr of the result holds a warning, or \"\" if there is\n"
"    none.\n"
"\n"
"Raises:\n"
"    swisseph.Error: if the star is not found (also if the star file is\n"
"        missing).\n"
"\n"
"Example:\n"
"    >>> mag, stnam = swe.fixstar2_mag(\"Sirius\")\n"
"    >>> mag\n"
"    -1.46");

static PyObject * pyswe_fixstar2_mag FUNCARGS_KEYWDS
{
    char *star, st[(SE_MAX_STNAME*2)+1] = {0}, err[256] = {0};
    int ret;
    double mag;
    static char *kwlist[] = {"star", NULL};
    if (!PyArg_ParseTupleAndKeywords(args, kwds, "s", kwlist, &star))
        return NULL;
    memset(st, 0, (SE_MAX_STNAME*2)+1);
    strncpy(st, star, SE_MAX_STNAME*2);
    ret = swe_fixstar2_mag(st, &mag, err);
    if (ret < 0)
        return PyErr_Format(pyswe_Error, "swisseph.fixstar2_mag: %s", err);
    return pyswe_result(Py_BuildValue("ds", mag, st), err);
}

/* swisseph.fixstar2_ut */
PyDoc_STRVAR(pyswe_fixstar2_ut__doc__,
"fixstar2_ut($module, /, star, tjdut, flags=2)\n"
"--\n"
"\n"
"Calculate the position of a fixed star, for a time in Universal Time (UT).\n"
"\n"
"fixstar2_ut() and fixstar2() work in the same way, except that fixstar2()\n"
"expects Terrestrial Time (TT). They do the same as the older fixstar_ut()\n"
"and fixstar(), but are a lot faster if many star positions are calculated,\n"
"and they search star names in a slightly different way (see star below).\n"
"For new code, fixstar2_ut() and fixstar2() are recommended.\n"
"\n"
"The star data are read from the star file sefstars.txt, which must be in\n"
"the ephemeris path (see set_ephe_path()). Distances are in AU; multiply\n"
"them by SE_AUNIT_TO_LIGHTYEAR or SE_AUNIT_TO_PARSEC for light years or\n"
"parsec. The speeds contain the components of precession, nutation,\n"
"aberration, parallax and the proper motion of the star.\n"
"\n"
"Args:\n"
"    star (str): the star to search for, in one of three forms:\n"
"        traditional name, e.g. \"Aldebaran\": letter case and spaces are\n"
"            ignored. The whole name must match; to search for the\n"
"            beginning of a name, end it with the wildcard \"%\", e.g.\n"
"            \"aldeb%\". If several names match, the first in alphabetical\n"
"            order is taken.\n"
"        comma and nomenclature name (Bayer or Flamsteed designation),\n"
"            e.g. \",alTau\": letter case is observed.\n"
"        sequential number as a string, e.g. \"1\": the number of the star\n"
"            in the list of all stars sorted by nomenclature name.\n"
"    tjdut (float): Julian day number, Universal Time.\n"
"    flags (int): bit flags for the kind of computation, as for calc_ut(),\n"
"        e.g. SEFLG_SPEED, SEFLG_EQUATORIAL, SEFLG_SIDEREAL, SEFLG_TOPOCTR.\n"
"        Default: SEFLG_SWIEPH (2), without speeds.\n"
"\n"
"Returns:\n"
"    swisseph.Result: the tuple (xx, stnam, retflags)\n"
"        xx (tuple of 6 float): longitude, latitude, distance in AU, speed\n"
"            in longitude (deg/day), speed in latitude (deg/day), speed in\n"
"            distance (AU/day); other coordinates with flags as for\n"
"            calc_ut(). The speeds are 0 without SEFLG_SPEED.\n"
"        stnam (str): name of the star found, as \"traditional\n"
"            name,nomenclature name\", e.g. \"Aldebaran,alTau\". It can be used\n"
"            for a new search of the same star.\n"
"        retflags (int): bit flags for the kind of computation done.\n"
"    The attribute serr of the result holds a warning, or \"\" if there is\n"
"    none.\n"
"\n"
"Raises:\n"
"    swisseph.Error: if the star is not found (also if the star file is\n"
"        missing), or on another fatal error.\n"
"\n"
"Example:\n"
"    >>> xx, stnam, retflags = swe.fixstar2_ut(\"Aldebaran\", 2461000.5)\n"
"    >>> stnam\n"
"    'Aldebaran,alTau'");

static PyObject * pyswe_fixstar2_ut FUNCARGS_KEYWDS
{
    char *star, st[(SE_MAX_STNAME*2)+1] = {0}, err[256] = {0};
    double jd, xx[6] = {0};
    int ret, flag = SEFLG_SWIEPH;
    static char *kwlist[] = {"star", "tjdut", "flags", NULL};
    if (!PyArg_ParseTupleAndKeywords(args, kwds, "sd|i", kwlist,
                                     &star, &jd, &flag))
        return NULL;
    memset(st, 0, (SE_MAX_STNAME*2)+1);
    strncpy(st, star, SE_MAX_STNAME*2);
    ret = swe_fixstar2_ut(st, jd, flag, xx, err);
    if (ret < 0)
        return PyErr_Format(pyswe_Error, "swisseph.fixstar2_ut: %s", err);
    return pyswe_result(Py_BuildValue("(dddddd)si",
                         xx[0],xx[1],xx[2],xx[3],xx[4],xx[5],st,ret), err);
}

/* swisseph.fixstar_mag */
PyDoc_STRVAR(pyswe_fixstar_mag__doc__,
"fixstar_mag($module, /, star)\n"
"--\n"
"\n"
"Return the magnitude of a fixed star; older version of fixstar2_mag().\n"
"\n"
"fixstar_mag() searches star names as fixstar_ut() does, i.e. a traditional\n"
"name is compared with the beginning of the star names. fixstar2_mag() is\n"
"faster if many stars are looked up.\n"
"\n"
"Args:\n"
"    star (str): the star to search for, as for fixstar_ut(): the beginning\n"
"        of a traditional name, e.g. \"sir\", a comma and the nomenclature\n"
"        name, e.g. \",alCMa\", or a sequential number, e.g. \"1\".\n"
"\n"
"Returns:\n"
"    swisseph.Result: the tuple (mag, stnam), as for fixstar2_mag().\n"
"    The attribute serr of the result holds a warning, or \"\" if there is\n"
"    none.\n"
"\n"
"Raises:\n"
"    swisseph.Error: if the star or the star file is not found.\n"
"\n"
"Example:\n"
"    >>> mag, stnam = swe.fixstar_mag(\"sir\")\n"
"    >>> stnam\n"
"    'Sirius,alCMa'");

static PyObject * pyswe_fixstar_mag FUNCARGS_KEYWDS
{
    char *star, st[(SE_MAX_STNAME*2)+1] = {0}, err[256] = {0};
    int ret;
    double mag;
    static char *kwlist[] = {"star", NULL};
    if (!PyArg_ParseTupleAndKeywords(args, kwds, "s", kwlist, &star))
        return NULL;
    memset(st, 0, (SE_MAX_STNAME*2)+1);
    strncpy(st, star, SE_MAX_STNAME*2);
    ret = swe_fixstar_mag(st, &mag, err);
    if (ret < 0)
        return PyErr_Format(pyswe_Error, "swisseph.fixstar_mag: %s", err);
    return pyswe_result(Py_BuildValue("ds", mag, st), err);
}

/* swisseph.fixstar_ut */
PyDoc_STRVAR(pyswe_fixstar_ut__doc__,
"fixstar_ut($module, /, star, tjdut, flags=2)\n"
"--\n"
"\n"
"Calculate the position of a fixed star, for a time in Universal Time (UT);\n"
"older version of fixstar2_ut().\n"
"\n"
"fixstar_ut() and fixstar() do the same as fixstar2_ut() and fixstar2(), but\n"
"are slower if many star positions are calculated, and they search star\n"
"names in a different way: a traditional name is compared with the\n"
"beginning of the star names, as if it ended with the wildcard \"%\", and a\n"
"number means the n-th star in the star file. For new code, fixstar2_ut()\n"
"is recommended.\n"
"\n"
"Args:\n"
"    star (str): the star to search for, in one of three forms:\n"
"        traditional name, e.g. \"Aldebaran\" or \"aldeb\": letter case and\n"
"            spaces are ignored; the first star in the star file whose name\n"
"            begins with the string is taken.\n"
"        comma and nomenclature name (Bayer or Flamsteed designation),\n"
"            e.g. \",alTau\": letter case is observed.\n"
"        sequential number as a string, e.g. \"1\": the n-th star in the star\n"
"            file.\n"
"    tjdut (float): Julian day number, Universal Time.\n"
"    flags (int): bit flags for the kind of computation, as for calc_ut().\n"
"        Default: SEFLG_SWIEPH (2), without speeds.\n"
"\n"
"Returns:\n"
"    swisseph.Result: the tuple (xx, stnam, retflags), as for fixstar2_ut().\n"
"    The attribute serr of the result holds a warning, or \"\" if there is\n"
"    none.\n"
"\n"
"Raises:\n"
"    swisseph.Error: if the star or the star file is not found, or on\n"
"        another fatal error.\n"
"\n"
"Example:\n"
"    >>> xx, stnam, retflags = swe.fixstar_ut(\"aldeb\", 2461000.5)\n"
"    >>> stnam\n"
"    'Aldebaran,alTau'");

static PyObject * pyswe_fixstar_ut FUNCARGS_KEYWDS
{
    char *star, st[(SE_MAX_STNAME*2)+1] = {0}, err[256] = {0};
    double jd, xx[6] = {0};
    int ret, flag = SEFLG_SWIEPH;
    static char *kwlist[] = {"star", "tjdut", "flags", NULL};
    if (!PyArg_ParseTupleAndKeywords(args, kwds, "sd|i", kwlist,
                                     &star, &jd, &flag))
        return NULL;
    memset(st, 0, (SE_MAX_STNAME*2)+1);
    strncpy(st, star, SE_MAX_STNAME*2);
    ret = swe_fixstar_ut(st, jd, flag, xx, err);
    if (ret < 0)
        return PyErr_Format(pyswe_Error, "swisseph.fixstar_ut: %s", err);
    return pyswe_result(Py_BuildValue("(dddddd)si",
                         xx[0],xx[1],xx[2],xx[3],xx[4],xx[5],st,ret), err);
}

/* swisseph.gauquelin_sector */
PyDoc_STRVAR(pyswe_gauquelin_sector__doc__,
"gauquelin_sector($module, /, tjdut, body, method, geopos, atpress=0.0,\n"
"                 attemp=0.0, flags=32770)\n"
"--\n"
"\n"
"Calculate the Gauquelin sector position of a planet or a fixed star.\n"
"\n"
"The result is a value from 1.0 to 36.999999. The 36 Gauquelin sectors are\n"
"numbered clockwise: sectors 1 to 18 lie above the horizon, from the rising\n"
"point (Ascendant) to the setting point, sectors 19 to 36 below it.\n"
"\n"
"The method selects how the position is calculated:\n"
"    0: from the ecliptic longitude and latitude (as house_pos() with b'G');\n"
"    1: from the ecliptic longitude, with latitude 0;\n"
"    2: from the rising and setting times of the disc center;\n"
"    3: as 2, with atmospheric refraction;\n"
"    4: from the rising and setting times of the disc edge;\n"
"    5: as 4, with atmospheric refraction.\n"
"For methods 0 and 1, house_pos() with b'G' is faster if the position of\n"
"the body has already been calculated. With methods 2 to 5, only the\n"
"ephemeris flag of flags is used.\n"
"\n"
"With SEFLG_TOPOCTR in flags (the default), and always with methods 2 to 5,\n"
"geopos becomes the observer's position for later topocentric calculations,\n"
"as with set_topo().\n"
"\n"
"Args:\n"
"    tjdut (float): Julian day number, Universal Time.\n"
"    body (int or str): planet number, e.g. SE_MARS, or the name of a fixed\n"
"        star, e.g. \"Regulus\", searched for as with fixstar_ut().\n"
"    method (int): the method, from 0 to 5 (see above).\n"
"    geopos (sequence of 3 float): geographic longitude (east positive) and\n"
"        latitude (north positive) in degrees, and altitude above sea level\n"
"        in meters.\n"
"    atpress (float): atmospheric pressure in mbar (hPa), used with methods\n"
"        3 and 5. If 0, it is estimated from the altitude in geopos\n"
"        (1013.25 at sea level). Default: 0.0.\n"
"    attemp (float): atmospheric temperature in degrees Celsius, used with\n"
"        methods 3 and 5. Default: 0.0.\n"
"    flags (int): ephemeris flag (SEFLG_SWIEPH or SEFLG_JPLEPH), plus\n"
"        SEFLG_TOPOCTR for a topocentric position of the body. Default:\n"
"        SEFLG_SWIEPH | SEFLG_TOPOCTR (32770).\n"
"\n"
"Returns:\n"
"    swisseph.FloatResult: the sector position, from 1.0 to 36.999999.\n"
"    The attribute serr of the result holds a warning, or \"\" if there is\n"
"    none.\n"
"\n"
"Raises:\n"
"    swisseph.Error: e.g. for a method outside 0 to 5, a star that is not\n"
"        found, or, with methods 2 to 5, a body that does not rise or set\n"
"        (circumpolar body).\n"
"    TypeError: if body is not an int or a str, or if geopos is not a\n"
"        sequence of at least 3 numbers.\n"
"\n"
"Example:\n"
"    >>> sector = swe.gauquelin_sector(2461000.5, swe.SE_MARS, 0,\n"
"    ...                               (8.55, 47.37, 400))");

static PyObject * pyswe_gauquelin_sector FUNCARGS_KEYWDS
{
    double jd, geopos[3], ret, press = 0.0, temp = 0.0;
    int i, pl, flag = SEFLG_SWIEPH|SEFLG_TOPOCTR, method;
    char *star, st[(SE_MAX_STNAME*2)+1] = {0}, err[256] = {0};
    PyObject *body, *seq;
    static char *kwlist[] = {"tjdut", "body", "method", "geopos", "atpress",
                             "attemp", "flags", NULL};
    if (!PyArg_ParseTupleAndKeywords(args, kwds, "dOiO|ddi", kwlist, &jd,
                                   &body, &method, &seq, &press, &temp, &flag))
        return NULL;
    /* extract pl/star */
    i = py_obj2plstar(body, &pl, &star);
    if (i > 0) {
        PyErr_SetString(PyExc_TypeError,
                        "swisseph.gauquelin_sector: invalid body type");
        return NULL;
    }
    if (star) {
        memset(st, 0, (SE_MAX_STNAME*2)+1);
        strncpy(st, star, SE_MAX_STNAME*2);
    }
    /* extract geopos */
    i = py_seq2d(seq, 3, geopos, err);
    if (i > 0)
        return i > 3 ? NULL : PyErr_Format(PyExc_TypeError,
                                "swisseph.gauquelin_sector: geopos: %s", err);
    /* set topo params */
    if (flag & SEFLG_TOPOCTR)
        swe_set_topo(geopos[0], geopos[1], geopos[2]);
    i = swe_gauquelin_sector(jd, pl, st, flag, method,
                             geopos, press, temp, &ret, err);
    if (i < 0)
        return PyErr_Format(pyswe_Error, "swisseph.gauquelin_sector: %s", err);
    return pyswe_result(Py_BuildValue("d", ret), err);
}

/* swisseph.get_ayanamsa */
PyDoc_STRVAR(pyswe_get_ayanamsa__doc__,
"get_ayanamsa($module, /, tjdet)\n"
"--\n"
"\n"
"Calculate the ayanamsha without nutation, for a time in Terrestrial Time\n"
"(TT); older version of get_ayanamsa_ex().\n"
"\n"
"get_ayanamsa() works like get_ayanamsa_ut(), but expects Terrestrial Time.\n"
"get_ayanamsa_ex() is recommended instead.\n"
"\n"
"Args:\n"
"    tjdet (float): Julian day number, Terrestrial Time.\n"
"\n"
"Returns:\n"
"    float: the ayanamsha in degrees, without nutation.");

static PyObject * pyswe_get_ayanamsa FUNCARGS_KEYWDS
{
    double jd;
    static char *kwlist[] = {"tjdet", NULL};
    if (!PyArg_ParseTupleAndKeywords(args, kwds, "d", kwlist, &jd))
        return NULL;
    return Py_BuildValue("d", swe_get_ayanamsa(jd));
}

/* swisseph.get_ayanamsa_ex */
PyDoc_STRVAR(pyswe_get_ayanamsa_ex__doc__,
"get_ayanamsa_ex($module, /, tjdet, flags)\n"
"--\n"
"\n"
"Calculate the ayanamsha, for a time in Terrestrial Time (TT).\n"
"\n"
"get_ayanamsa_ex() works like get_ayanamsa_ex_ut(), but expects Terrestrial\n"
"Time. It does not depend on Delta T; however, with an ayanamsha based on a\n"
"star, such as SE_SIDM_TRUE_CITRA or SE_SIDM_TRUE_REVATI, the position of\n"
"the star also depends on the ephemeris of the Sun (annual aberration).\n"
"\n"
"Args:\n"
"    tjdet (float): Julian day number, Terrestrial Time.\n"
"    flags (int): ephemeris flag, optionally plus SEFLG_NONUT, as for\n"
"        get_ayanamsa_ex_ut().\n"
"\n"
"Returns:\n"
"    swisseph.Result: the tuple (retflags, aya), as for get_ayanamsa_ex_ut().\n"
"    The attribute serr of the result holds a warning, or \"\" if there is\n"
"    none.\n"
"\n"
"Raises:\n"
"    swisseph.Error: on a fatal error, as for get_ayanamsa_ex_ut().");

static PyObject * pyswe_get_ayanamsa_ex FUNCARGS_KEYWDS
{
    int i, flags;
    double jd, daya;
    char err[256] = {0};
    static char *kwlist[] = {"tjdet", "flags", NULL};
    if (!PyArg_ParseTupleAndKeywords(args, kwds, "di", kwlist, &jd, &flags))
        return NULL;
    i = swe_get_ayanamsa_ex(jd, flags, &daya, err);
    if (i < 0)
        return PyErr_Format(pyswe_Error, "swisseph.get_ayanamsa_ex: %s", err);
    return pyswe_result(Py_BuildValue("id", i, daya), err);
}

/* swisseph.get_ayanamsa_ex_ut */
PyDoc_STRVAR(pyswe_get_ayanamsa_ex_ut__doc__,
"get_ayanamsa_ex_ut($module, /, tjdut, flags)\n"
"--\n"
"\n"
"Calculate the ayanamsha, for a time in Universal Time (UT).\n"
"\n"
"The ayanamsha is the distance of the tropical vernal point from the\n"
"sidereal zero point of the zodiac: ayanamsha = tropical position -\n"
"sidereal position. It is calculated for the sidereal mode set with\n"
"set_sid_mode() (default: Fagan/Bradley).\n"
"\n"
"get_ayanamsa_ex_ut() and get_ayanamsa_ex() include nutation, unless flags\n"
"contains SEFLG_NONUT. To show the ayanamsha on a chart, the value with\n"
"nutation is recommended; the value without nutation may be useful in\n"
"historical research. These functions are better than the older\n"
"get_ayanamsa_ut() and get_ayanamsa(): get_ayanamsa_ex_ut() uses a Delta T\n"
"consistent with the ephemeris flag, and errors are reported.\n"
"\n"
"Do not calculate sidereal positions by subtracting the ayanamsha from\n"
"tropical positions; use calc_ut() with SEFLG_SIDEREAL instead.\n"
"\n"
"Args:\n"
"    tjdut (float): Julian day number, Universal Time.\n"
"    flags (int): ephemeris flag (SEFLG_SWIEPH or SEFLG_JPLEPH; 0 means\n"
"        SEFLG_SWIEPH), optionally plus SEFLG_NONUT for the ayanamsha\n"
"        without nutation. With \"true\" ayanamshas such as\n"
"        SE_SIDM_TRUE_CITRA, the flags SEFLG_TRUEPOS, SEFLG_NOABERR and\n"
"        SEFLG_NOGDEFL are also used for the reference star and give\n"
"        slightly different values; use them only if you understand what\n"
"        they do.\n"
"\n"
"Returns:\n"
"    swisseph.Result: the tuple (retflags, aya); note the order.\n"
"        retflags (int): bit flags used, e.g. SEFLG_SWIEPH (2).\n"
"        aya (float): the ayanamsha in degrees.\n"
"    The attribute serr of the result holds a warning, or \"\" if there is\n"
"    none.\n"
"\n"
"Raises:\n"
"    swisseph.Error: on a fatal error, e.g. if an ayanamsha based on a star,\n"
"        such as SE_SIDM_TRUE_CITRA, needs an ephemeris file that is not\n"
"        found.\n"
"\n"
"Example:\n"
"    >>> swe.set_sid_mode(swe.SE_SIDM_LAHIRI)\n"
"    >>> retflags, aya = swe.get_ayanamsa_ex_ut(2461000.5, swe.SEFLG_SWIEPH)");

static PyObject * pyswe_get_ayanamsa_ex_ut FUNCARGS_KEYWDS
{
    int i, flags;
    double jd, daya;
    char err[256] = {0};
    static char *kwlist[] = {"tjdut", "flags", NULL};
    if (!PyArg_ParseTupleAndKeywords(args, kwds, "di", kwlist, &jd, &flags))
        return NULL;
    i = swe_get_ayanamsa_ex_ut(jd, flags, &daya, err);
    if (i < 0)
        return PyErr_Format(pyswe_Error,
                            "swisseph.get_ayanamsa_ex_ut: %s", err);
    return pyswe_result(Py_BuildValue("id", i, daya), err);
}

/* swisseph.get_ayanamsa_name */
PyDoc_STRVAR(pyswe_get_ayanamsa_name__doc__,
"get_ayanamsa_name($module, /, sidmode)\n"
"--\n"
"\n"
"Return the name of a sidereal mode (ayanamsha).\n"
"\n"
"Args:\n"
"    sidmode (int): sidereal mode, e.g. SE_SIDM_LAHIRI. Bits added to it,\n"
"        such as SE_SIDBIT_ECL_T0, are ignored.\n"
"\n"
"Returns:\n"
"    str: the name, e.g. \"Lahiri\" for SE_SIDM_LAHIRI; \"\" if there is no\n"
"        predefined ayanamsha with this number, e.g. for SE_SIDM_USER or a\n"
"        negative number.\n"
"\n"
"Example:\n"
"    >>> swe.get_ayanamsa_name(swe.SE_SIDM_LAHIRI)\n"
"    'Lahiri'");

static PyObject * pyswe_get_ayanamsa_name FUNCARGS_KEYWDS
{
    int mode;
    char *name = NULL;
    static char *kwlist[] = {"sidmode", NULL};
    if (!PyArg_ParseTupleAndKeywords(args, kwds, "i", kwlist, &mode))
        return NULL;
    /* swe_get_ayanamsa_name() reads outside its table for mode < 0 */
    name = mode < 0 ? NULL : (char*) swe_get_ayanamsa_name(mode);
    return Py_BuildValue("s", name ? name : "");
}

/* swisseph.get_ayanamsa_ut */
PyDoc_STRVAR(pyswe_get_ayanamsa_ut__doc__,
"get_ayanamsa_ut($module, /, tjdut)\n"
"--\n"
"\n"
"Calculate the ayanamsha without nutation, for a time in Universal Time\n"
"(UT); older version of get_ayanamsa_ex_ut().\n"
"\n"
"The ayanamsha is calculated for the sidereal mode set with set_sid_mode()\n"
"(default: Fagan/Bradley). Errors are not reported: e.g. for an ayanamsha\n"
"based on a star whose position cannot be calculated because an ephemeris\n"
"file is missing, the result is 0.0. get_ayanamsa_ex_ut() is recommended\n"
"instead.\n"
"\n"
"Args:\n"
"    tjdut (float): Julian day number, Universal Time.\n"
"\n"
"Returns:\n"
"    float: the ayanamsha in degrees, without nutation.\n"
"\n"
"Example:\n"
"    >>> aya = swe.get_ayanamsa_ut(2461000.5)");

static PyObject * pyswe_get_ayanamsa_ut FUNCARGS_KEYWDS
{
    double jd;
    static char *kwlist[] = {"tjdut", NULL};
    if (!PyArg_ParseTupleAndKeywords(args, kwds, "d", kwlist, &jd))
        return NULL;
    return Py_BuildValue("d", swe_get_ayanamsa_ut(jd));
}

/* swisseph.get_current_file_data */
PyDoc_STRVAR(pyswe_get_current_file_data__doc__,
"get_current_file_data($module, /, fno)\n"
"--\n"
"\n"
"Return the name and the time range of an ephemeris file used in the last\n"
"calculation.\n"
"\n"
"The data come from the last call of calc(), calc_ut() or one of the\n"
"fixstar functions. They are only useful for planets or asteroids that are\n"
"computed from ephemeris files (*.se3, *.se1). For data compiled into the\n"
"library, path is the file name without a directory, e.g. \"sepl_18.se3\".\n"
"\n"
"Args:\n"
"    fno (int): the kind of file:\n"
"        0: planet file sepl_*.se3 or seplm*.se3 (planets and Moon), or the\n"
"           JPL file;\n"
"        1: unused in Swiss Ephemeris 3 (Moon file in version 2);\n"
"        2: unused in Swiss Ephemeris 3 (main asteroid file in version 2);\n"
"        3: file of another asteroid or of a planetary moon, if such an\n"
"           object was computed;\n"
"        4: fixed star file.\n"
"\n"
"Returns:\n"
"    tuple: (path, start, end, denum)\n"
"        path (str): path of the file, or \"\" if there is no data;\n"
"        start (float): first date of the file, Julian day;\n"
"        end (float): last date of the file, Julian day;\n"
"        denum (int): number of the JPL ephemeris from which the file was\n"
"            derived, e.g. 441.\n"
"    start, end and denum are 0 for a JPL file or the fixed star file.");

static PyObject * pyswe_get_current_file_data FUNCARGS_KEYWDS
{
    int fno, denum = 0;
    char* path = NULL;
    double start = 0, end = 0;
    static char* kwlist[] = {"fno", NULL};
    if (!PyArg_ParseTupleAndKeywords(args, kwds, "i", kwlist, &fno))
        return NULL;
    path = (char*) swe_get_current_file_data(fno, &start, &end, &denum);
    return Py_BuildValue("sddi", path ? path : "", start, end, denum);
}

/* swisseph.get_library_path */
PyDoc_STRVAR(pyswe_get_library_path__doc__,
"get_library_path($module, /)\n"
"--\n"
"\n"
"Return the path of the Swiss Ephemeris library in use.\n"
"\n"
"In pyswisseph3 the library is compiled into the module, so this is the path\n"
"of the module file (e.g. swisseph.cpython-312-x86_64-linux-gnu.so).\n"
"\n"
"Returns:\n"
"    str: the path of the library.");

static PyObject * pyswe_get_library_path FUNCARGS_SELF
{
    char buf[256];
    memset(buf, 0, sizeof(char) * 256);
    return Py_BuildValue("s", swe_get_library_path(buf));
}

/* swisseph.get_planet_name */
PyDoc_STRVAR(pyswe_get_planet_name__doc__,
"get_planet_name($module, /, planet)\n"
"--\n"
"\n"
"Return the name of a planet, asteroid or other body, given its number.\n"
"\n"
"The name of an asteroid is first looked for in its ephemeris file. Many\n"
"asteroids have no name yet, or only a preliminary designation like\n"
"\"1968 HB\", and the Minor Planet Center of the IAU adds new names quite\n"
"often, so the file may lack a name that the asteroid already has. If the\n"
"ephemeris file is not found or gives only a preliminary designation, the\n"
"name is looked for in the file seasnam.txt in the ephemeris path, which\n"
"contains a list of all named asteroids and is usually more up to date.\n"
"\n"
"The file seasnam.txt can be updated by the user: download the names list\n"
"from the Minor Planet Center,\n"
"https://www.minorplanetcenter.net/iau/lists/MPNames.html, rename it to\n"
"seasnam.txt and move it into the ephemeris directory. The file need not be\n"
"sorted. Each line holds one asteroid: first its catalogue number (with or\n"
"without brackets), then its name.\n"
"\n"
"Args:\n"
"    planet (int): body number, e.g. SE_SUN, SE_MEAN_NODE, SE_CHIRON, a\n"
"        fictitious body such as SE_CUPIDO, or SE_AST_OFFSET + the\n"
"        catalogue number of an asteroid.\n"
"\n"
"Returns:\n"
"    str: the name, e.g. \"Sun\", \"mean Node\", \"Cupido\" or, for\n"
"        SE_AST_OFFSET + 433, \"Eros\"; \"\" if the number is not a known body\n"
"        or no name is found.\n"
"\n"
"Example:\n"
"    >>> swe.get_planet_name(swe.SE_MEAN_NODE)\n"
"    'mean Node'");

static PyObject * pyswe_get_planet_name FUNCARGS_KEYWDS
{
    int pl;
    char name[256], spl[128]; /* the library writes up to AS_MAXCH (256) bytes */
    static char *kwlist[] = {"planet", NULL};
    if (!PyArg_ParseTupleAndKeywords(args, kwds, "i", kwlist, &pl))
        return NULL;
    snprintf(spl, 128, "%d", pl);
    swe_get_planet_name(pl, name);
    return Py_BuildValue("s",
            !strcmp(name, spl) || strstr(name, "not found") ? "" : name);
}

/* swisseph.get_orbital_elements */
PyDoc_STRVAR(pyswe_get_orbital_elements__doc__,
"get_orbital_elements($module, /, tjdet, planet, flags)\n"
"--\n"
"\n"
"Calculate the osculating orbital elements (Kepler elements) and the\n"
"orbital periods of a planet, the Earth-Moon barycenter or an asteroid.\n"
"\n"
"The elements define the orbital ellipse under the premise that it is a\n"
"two-body system without perturbations from other bodies. They refer to the\n"
"mean ecliptic and equinox J2000. They are particularly bad for the Moon,\n"
"which is strongly perturbed by the Sun. It is not recommended to calculate\n"
"ephemerides from Kepler elements.\n"
"\n"
"The perihelion position given here is measured on the orbit of the body,\n"
"not on the ecliptic, and the node is not precessed to the ecliptic of date.\n"
"For ecliptic positions of the nodes and apsides use nod_aps_ut().\n"
"\n"
"Args:\n"
"    tjdet (float): Julian day number, Terrestrial Time.\n"
"    planet (int): body number, e.g. SE_MARS, SE_MOON, SE_EARTH (gives the\n"
"        elements of the Earth-Moon barycenter), or SE_AST_OFFSET + the\n"
"        number of an asteroid. Not possible for the Sun, the lunar nodes\n"
"        and apogees.\n"
"    flags (int): bit flags:\n"
"        an ephemeris flag, SEFLG_SWIEPH or SEFLG_JPLEPH;\n"
"        SEFLG_HELCTR (elements relative to the Sun, the default) or\n"
"            SEFLG_BARYCTR (relative to the solar system barycenter; used\n"
"            only for planets beyond Jupiter); the elements of the Moon are\n"
"            always geocentric;\n"
"        SEFLG_ORBEL_AA: the masses of all planets inside the orbit are\n"
"            added to the mass of the Sun (method of the Astronomical\n"
"            Almanac).\n"
"        SEFLG_J2000 makes no difference: the mean ecliptic of date is not\n"
"        implemented.\n"
"\n"
"Returns:\n"
"    swisseph.Result: a tuple of 50 float; items 0 to 16 are used, the\n"
"    others are 0. Angles are in degrees, distances in AU:\n"
"        0: semimajor axis a;\n"
"        1: eccentricity e;\n"
"        2: inclination;\n"
"        3: longitude of the ascending node;\n"
"        4: argument of perihelion (angular distance of the perihelion from\n"
"           the node);\n"
"        5: longitude of perihelion;\n"
"        6: mean anomaly at tjdet;\n"
"        7: true anomaly at tjdet;\n"
"        8: eccentric anomaly at tjdet;\n"
"        9: mean longitude at tjdet;\n"
"        10: sidereal orbital period, in tropical years;\n"
"        11: mean daily motion, in degrees per day;\n"
"        12: tropical period, in years;\n"
"        13: synodic period, in days; negative for the inner planets\n"
"            (Mercury, Venus, Aten asteroids) and the Moon, 0 for SE_EARTH;\n"
"        14: time of the last perihelion passage before tjdet, Julian day\n"
"            number (TT);\n"
"        15: perihelion distance;\n"
"        16: aphelion distance.\n"
"    The attribute serr of the result holds a warning, or \"\" if there is\n"
"    none.\n"
"\n"
"Raises:\n"
"    swisseph.Error: for the Sun, a lunar node or apogee (SE_MEAN_NODE,\n"
"        SE_TRUE_NODE, SE_MEAN_APOG, SE_OSCU_APOG, SE_INTP_APOG,\n"
"        SE_INTP_PERG), a negative body number, or if a position cannot be\n"
"        computed, e.g. with a missing ephemeris file.\n"
"\n"
"Example:\n"
"    >>> el = swe.get_orbital_elements(2461000.5, swe.SE_MARS, swe.SEFLG_SWIEPH)\n"
"    >>> a, e, incl = el[0], el[1], el[2]");

static PyObject * pyswe_get_orbital_elements FUNCARGS_KEYWDS
{
    int i, pl, flg;
    double jd, dret[50];
    char err[256] = {0};
    static char *kwlist[] = {"tjdet", "planet", "flags", NULL};
    if(!PyArg_ParseTupleAndKeywords(args, kwds, "dii", kwlist,
                                    &jd, &pl, &flg))
        return NULL;
    memset(dret, 0, sizeof(double) * 50);
    i = swe_get_orbital_elements(jd, pl, flg, dret, err);
    if (i == 0)
        return pyswe_result(Py_BuildValue(
            "dddddddddddddddddddddddddddddddddddddddddddddddddd",
            dret[0],dret[1],dret[2],dret[3],dret[4],dret[5],dret[6],dret[7],
            dret[8],dret[9],dret[10],dret[11],dret[12],dret[13],dret[14],
            dret[15],dret[16],dret[17],dret[18],dret[19],dret[20],dret[21],
            dret[22],dret[23],dret[24],dret[25],dret[26],dret[27],dret[28],
            dret[29],dret[30],dret[31],dret[32],dret[33],dret[34],dret[35],
            dret[36],dret[37],dret[38],dret[39],dret[40],dret[41],dret[42],
            dret[43],dret[44],dret[45],dret[46],dret[47],dret[48],dret[49]), err);
    return PyErr_Format(pyswe_Error, "swisseph.get_orbital_elements: %s", err);
}

/* swisseph.get_tid_acc */
PyDoc_STRVAR(pyswe_get_tid_acc__doc__,
"get_tid_acc($module, /)\n"
"--\n"
"\n"
"Return the tidal acceleration of the Moon currently used for Delta T.\n"
"\n"
"The value is set automatically according to the ephemeris files selected\n"
"or available, unless set_tid_acc() was used. With the ephemeris of Swiss\n"
"Ephemeris 3, which is based on DE441, it is SE_TIDAL_DE441 (-25.936).\n"
"\n"
"Returns:\n"
"    float: tidal acceleration in arcsec per century squared.\n"
"\n"
"Example:\n"
"    >>> acc = swe.get_tid_acc()");

static PyObject * pyswe_get_tid_acc FUNCARGS_SELF
{
    return Py_BuildValue("d", swe_get_tid_acc());
}

/* swisseph.heliacal_pheno_ut */
PyDoc_STRVAR(pyswe_heliacal_pheno_ut__doc__,
"heliacal_pheno_ut($module, /, tjdut, geopos, atmo, observer, objname,\n"
"                  eventtype, flags)\n"
"--\n"
"\n"
"Calculate data related to the heliacal rising or setting of a planet or a\n"
"fixed star at a given time.\n"
"\n"
"This function does not find heliacal events; it provides additional data,\n"
"mostly used for tests. To find heliacal risings and settings, use\n"
"heliacal_ut(). Side effect: geopos becomes the observer position for\n"
"topocentric calculations, as with set_topo().\n"
"\n"
"Args:\n"
"    tjdut (float): time, Julian day UT, e.g. of an event found with\n"
"        heliacal_ut().\n"
"    geopos (sequence of 3 float): geographic position, as for\n"
"        heliacal_ut().\n"
"    atmo (sequence of 4 float): atmospheric conditions, as for\n"
"        heliacal_ut().\n"
"    observer (sequence of 6 float): the observer, as for heliacal_ut().\n"
"    objname (str): name of a planet or a fixed star, as for heliacal_ut().\n"
"    eventtype (int): event type, as for heliacal_ut().\n"
"    flags (int): bit flags, as for heliacal_ut().\n"
"\n"
"Returns:\n"
"    swisseph.Result: a tuple of 50 float; angles in degrees, times as\n"
"        Julian day UT, 99999999.0 (TJD_INVALID) for a time that is not\n"
"        available; the names in parentheses are those of the manual:\n"
"        0: topocentric altitude of the object, unrefracted (AltO);\n"
"        1: apparent altitude of the object, refracted (AppAltO);\n"
"        2: geocentric altitude of the object (GeoAltO);\n"
"        3: azimuth of the object (AziO);\n"
"        4: topocentric altitude of the Sun (AltS);\n"
"        5: azimuth of the Sun (AziS);\n"
"        6: actual topocentric arcus visionis (TAVact);\n"
"        7: actual geocentric arcus visionis (ARCVact);\n"
"        8: actual difference between the azimuths of object and Sun\n"
"           (DAZact);\n"
"        9: actual difference in longitude between object and Sun\n"
"           (ARCLact);\n"
"        10: extinction coefficient (kact);\n"
"        11: smallest topocentric arcus visionis (minTAV);\n"
"        12: first time the object is visible, according to VR (TfirstVR);\n"
"        13: optimum time the object is visible, according to VR (TbVR);\n"
"        14: last time the object is visible, according to VR (TlastVR);\n"
"        15: best time the object is visible, according to Yallop\n"
"            (TbYallop);\n"
"        16: crescent width of the Moon (WMoon);\n"
"        17: q-test value of Yallop (qYal);\n"
"        18: q-test criterion of Yallop (qCrit);\n"
"        19: parallax of the object (ParO);\n"
"        20: magnitude of the object (Magn);\n"
"        21: rising time (eventtype 1 or 4) or setting time (2 or 3) of the\n"
"            object (RiseO);\n"
"        22: rising or setting time of the Sun (RiseS);\n"
"        23: element 21 minus element 22, days (Lag);\n"
"        24: duration of visibility, days (TvisVR);\n"
"        25: crescent length of the Moon (LMoon);\n"
"        26: elongation of the object from the Sun;\n"
"        27: illuminated fraction of the disc in percent (100 for a star);\n"
"        28 to 49: unused (0).\n"
"        Elements 16 to 18 and 25 are 0 for objects other than the Moon.\n"
"    The attribute serr of the result holds a warning, or \"\" if there is\n"
"    none.\n"
"\n"
"Raises:\n"
"    swisseph.Error: on an error, e.g. an unknown star or a height outside\n"
"        -500 to 25000 m.\n"
"    TypeError: if geopos, atmo or observer is not a sequence of at least 3,\n"
"        4 or 6 numbers.\n"
"\n"
"Example:\n"
"    >>> zurich = (8.55, 47.37, 400)\n"
"    >>> atmo, observer = (1013.25, 15, 50, 0), (36, 1, 0, 0, 0, 0)\n"
"    >>> dret = swe.heliacal_pheno_ut(2460760.695, zurich, atmo, observer,\n"
"    ...     \"venus\", swe.SE_HELIACAL_RISING, swe.SEFLG_SWIEPH)");

static PyObject * pyswe_heliacal_pheno_ut FUNCARGS_KEYWDS
{
    double jd, geopos[3], atmo[4], observ[6], dret[50];
    char err[256] = {0}, *obj;
    char objname[256] = {0}; /* private copy of obj, see below */
    int i, evnt, flg;
    PyObject *o1, *o2, *o3;
    static char *kwlist[] = {"tjdut", "geopos", "atmo", "observer", "objname",
                             "eventtype", "flags", NULL};
    if (!PyArg_ParseTupleAndKeywords(args, kwds, "dOOOsii", kwlist, &jd,
                                     &o1, &o2, &o3, &obj, &evnt, &flg))
        return NULL;
    /* extract geopos */
    i = py_seq2d(o1, 3, geopos, err);
    if (i > 0)
        return i > 3 ? NULL : PyErr_Format(PyExc_TypeError,
                                "swisseph.heliacal_pheno_ut: geopos: %s", err);
    /* extract atmospheric */
    i = py_seq2d(o2, 4, atmo, err);
    if (i > 0)
        return i > 3 ? NULL : PyErr_Format(PyExc_TypeError,
                                "swisseph.heliacal_pheno_ut: atmo: %s", err);
    /* extract observer */
    i = py_seq2d(o3, 6, observ, err);
    if (i > 0)
        return i > 3 ? NULL : PyErr_Format(PyExc_TypeError,
                              "swisseph.heliacal_pheno_ut: observer: %s", err);
    /* the C function may change the object name (swe_vis_limit_mag()
     * lowercases it); never let it write into the Python string */
    strncpy(objname, obj, sizeof(objname) - 1);
    /* set topo params */
    if (flg & SEFLG_TOPOCTR)
        swe_set_topo(geopos[0], geopos[1], geopos[2]);
    memset(dret, 0, sizeof(double) * 50);
    i = swe_heliacal_pheno_ut(jd, geopos, atmo, observ, objname, evnt,
                              flg, dret, err);
    if (i == 0)
        return pyswe_result(Py_BuildValue(
        "dddddddddddddddddddddddddddddddddddddddddddddddddd",
        dret[0],dret[1],dret[2],dret[3],dret[4],dret[5],dret[6],dret[7],dret[8],
        dret[9],dret[10],dret[11],dret[12],dret[13],dret[14],dret[15],dret[16],
        dret[17],dret[18],dret[19],dret[20],dret[21],dret[22],dret[23],dret[24],
        dret[25],dret[26],dret[27],dret[28],dret[29],dret[30],dret[31],dret[32],
        dret[33],dret[34],dret[35],dret[36],dret[37],dret[38],dret[39],dret[40],
        dret[41],dret[42],dret[43],dret[44],dret[45],dret[46],dret[47],dret[48],
        dret[49]), err);
    return PyErr_Format(pyswe_Error, "swisseph.heliacal_pheno_ut: %s", err);
}

/* swisseph.heliacal_ut */
PyDoc_STRVAR(pyswe_heliacal_ut__doc__,
"heliacal_ut($module, /, tjdut, geopos, atmo, observer, objname, eventtype,\n"
"            flags)\n"
"--\n"
"\n"
"Find the next heliacal rising or setting, or a related visibility event,\n"
"of a planet or a fixed star.\n"
"\n"
"The search starts at tjdut. The function works between the geographic\n"
"latitudes 60 south and 60 north. Strange phenomena occur especially at high\n"
"latitudes and with circumpolar objects; such cases can best be studied\n"
"with vis_limit_mag(). Side effect: geopos becomes the observer position\n"
"for topocentric calculations, as with set_topo().\n"
"\n"
"Args:\n"
"    tjdut (float): start time of the search, Julian day UT.\n"
"    geopos (sequence of 3 float): geographic longitude and latitude in\n"
"        degrees (east and north positive) and height of the eye above sea\n"
"        level in meters, from -500 to 25000.\n"
"    atmo (sequence of 4 float): atmospheric conditions:\n"
"        0: pressure in mbar (hPa);\n"
"        1: temperature in degrees Celsius;\n"
"        2: relative humidity in percent;\n"
"        3: if 1 or more, the meteorological range in km; if between 0 and\n"
"           1, the total atmospheric coefficient (ktot); if 0, ktot is\n"
"           calculated from the other values.\n"
"        If all values are 0, defaults are used: pressure 1013.25,\n"
"        temperature 15, relative humidity 40, adjusted to the height of\n"
"        the observer.\n"
"    observer (sequence of 6 float): the observer:\n"
"        0: age in years (0 means 36);\n"
"        1: Snellen ratio of the eyes (0 means 1, normal);\n"
"        2: 0 = monocular, 1 = binocular;\n"
"        3: telescope magnification (0 means naked eye, binocular; 1 = naked\n"
"           eye);\n"
"        4: optical aperture (telescope diameter) in mm;\n"
"        5: optical transmission.\n"
"        Elements 2 to 5 are used only with SE_HELFLAG_OPTICAL_PARAMS.\n"
"    objname (str): name of the object: \"moon\", \"mercury\", \"venus\", \"mars\",\n"
"        \"jupiter\", \"saturn\", \"uranus\", \"neptune\" (in upper or lower case;\n"
"        Pluto is not recognized), the number of an asteroid as a string,\n"
"        or the name of a fixed star, e.g. \"Sirius\".\n"
"    eventtype (int): SE_HELIACAL_RISING (1, = SE_MORNING_FIRST): morning\n"
"        first, for all visible planets and stars; SE_HELIACAL_SETTING (2,\n"
"        = SE_EVENING_LAST): evening last, for all visible planets and\n"
"        stars; SE_EVENING_FIRST (3): evening first, and SE_MORNING_LAST\n"
"        (4): morning last, for Mercury, Venus and the Moon.\n"
"    flags (int): ephemeris flag (SEFLG_SWIEPH or SEFLG_JPLEPH), optionally\n"
"        with SE_HELFLAG_OPTICAL_PARAMS (for optical instruments, see\n"
"        observer), SE_HELFLAG_NO_DETAILS (only the date, a bit faster),\n"
"        SE_HELFLAG_VISLIM_DARK (as if the Sun were at the nadir),\n"
"        SE_HELFLAG_VISLIM_NOMOON (as if the Moon were at the nadir, i.e.\n"
"        without its disturbing light; useful for the heliacal date of an\n"
"        epoch rather than of a particular year).\n"
"\n"
"Returns:\n"
"    swisseph.Result: the tuple (start, optimum, end), Julian days UT:\n"
"        start (float): begin of visibility;\n"
"        optimum (float): optimum visibility, 0 with SE_HELFLAG_NO_DETAILS;\n"
"        end (float): end of visibility, 0 with SE_HELFLAG_NO_DETAILS.\n"
"    The attribute serr of the result holds a warning, or \"\" if there is\n"
"    none.\n"
"\n"
"Raises:\n"
"    swisseph.Error: on an error, e.g. objname \"sun\", an event type that\n"
"        does not exist for the object, an unknown star, a height outside\n"
"        -500 to 25000 m, or if no event is found within 5 synodic periods.\n"
"    TypeError: if geopos, atmo or observer is not a sequence of at least 3,\n"
"        4 or 6 numbers.\n"
"\n"
"Example:\n"
"    >>> zurich = (8.55, 47.37, 400)\n"
"    >>> atmo, observer = (1013.25, 15, 50, 0), (36, 1, 0, 0, 0, 0)\n"
"    >>> start, opt, end = swe.heliacal_ut(2460676.5, zurich, atmo, observer,\n"
"    ...     \"venus\", swe.SE_HELIACAL_RISING, swe.SEFLG_SWIEPH)");

static PyObject * pyswe_heliacal_ut FUNCARGS_KEYWDS
{
    double jd, geopos[3], atmo[4], observ[6], dret[50];
    char err[256] = {0}, *obj;
    char objname[256] = {0}; /* private copy of obj, see below */
    int i, evnt, flg;
    PyObject *o1, *o2, *o3;
    static char *kwlist[] = {"tjdut", "geopos", "atmo", "observer", "objname",
                             "eventtype", "flags", NULL};
    if (!PyArg_ParseTupleAndKeywords(args, kwds, "dOOOsii", kwlist,
                                     &jd, &o1, &o2, &o3, &obj, &evnt, &flg))
        return NULL;
    /* extract geopos */
    i = py_seq2d(o1, 3, geopos, err);
    if (i > 0)
        return i > 3 ? NULL : PyErr_Format(PyExc_TypeError,
                                    "swisseph.heliacal_ut: geopos: %s", err);
    /* extract atmospheric */
    i = py_seq2d(o2, 4, atmo, err);
    if (i > 0)
        return i > 3 ? NULL : PyErr_Format(PyExc_TypeError,
                                    "swisseph.heliacal_ut: atmo: %s", err);
    /* extract observer */
    i = py_seq2d(o3, 6, observ, err);
    if (i > 0)
        return i > 3 ? NULL : PyErr_Format(PyExc_TypeError,
                                    "swisseph.heliacal_ut: observer: %s", err);
    /* the C function may change the object name (swe_vis_limit_mag()
     * lowercases it); never let it write into the Python string */
    strncpy(objname, obj, sizeof(objname) - 1);
    /* set topo params */
    if (flg & SEFLG_TOPOCTR)
        swe_set_topo(geopos[0], geopos[1], geopos[2]);
    memset(dret, 0, sizeof(double) * 50); /* C may set only dret[0] */
    i = swe_heliacal_ut(jd, geopos, atmo, observ, objname,
                        evnt, flg, dret, err);
    if (i == 0)
        return pyswe_result(Py_BuildValue("ddd", dret[0], dret[1], dret[2]), err);
    return PyErr_Format(pyswe_Error, "swisseph.heliacal_ut: %s", err);
}

/* swisseph.helio_cross */
PyDoc_STRVAR(pyswe_helio_cross__doc__,
"helio_cross($module, /, planet, x2cross, tjdet, flags=2, backwards=False)\n"
"--\n"
"\n"
"Find the time when a planet or asteroid crosses a given heliocentric\n"
"ecliptic longitude, for a start time in Terrestrial Time (TT).\n"
"\n"
"helio_cross() works like helio_cross_ut(), but expects and returns\n"
"Terrestrial Time.\n"
"\n"
"Args:\n"
"    planet (int): body number, as for helio_cross_ut().\n"
"    x2cross (float): heliocentric ecliptic longitude to be crossed, in\n"
"        degrees.\n"
"    tjdet (float): Julian day number, Terrestrial Time, where the search\n"
"        starts.\n"
"    flags (int): bit flags, as for helio_cross_ut().\n"
"        Default: SEFLG_SWIEPH (2).\n"
"    backwards (bool): False to find the next crossing after tjdet, True to\n"
"        find the previous one, as for helio_cross_ut(). Default: False.\n"
"\n"
"Returns:\n"
"    swisseph.FloatResult: Julian day number (TT) of the crossing.\n"
"    The attribute serr of the result holds a warning, or \"\" if there is\n"
"    none.\n"
"\n"
"Raises:\n"
"    swisseph.Error: as for helio_cross_ut().");

static PyObject * pyswe_helio_cross FUNCARGS_KEYWDS
{
    int pl, flags = SEFLG_SWIEPH, backw = 0;
    double x2, jd, jdcross;
    char err[256] = {0};
    static char* kwlist[] = {"planet", "x2cross", "tjdet", "flags",
                             "backwards", NULL};
    if (!PyArg_ParseTupleAndKeywords(args, kwds, "idd|ii", kwlist,
                                     &pl, &x2, &jd, &flags, &backw))
        return NULL;
    backw = backw ? -1 : 1;
    if (swe_helio_cross(pl, x2, jd, flags, backw, &jdcross, err))
        return PyErr_Format(pyswe_Error, "swisseph.helio_cross: %s", err);
    return pyswe_result(Py_BuildValue("d", jdcross), err);
}

/* swisseph.helio_cross_ut */
PyDoc_STRVAR(pyswe_helio_cross_ut__doc__,
"helio_cross_ut($module, /, planet, x2cross, tjdut, flags=2, backwards=False)\n"
"--\n"
"\n"
"Find the time when a planet or asteroid crosses a given heliocentric\n"
"ecliptic longitude, for a start time in Universal Time (UT).\n"
"\n"
"The search goes forward or, with backwards=True, backward in time from\n"
"tjdut. At the returned time the body is closer than 0.001 arcsec to\n"
"x2cross.\n"
"\n"
"Only bodies with a heliocentric orbit are possible, not the Sun, the Moon,\n"
"the lunar nodes and apogees. There are no functions for geocentric\n"
"crossings of the planets, because they can become stationary and\n"
"retrograde and cross a position several times in a short period.\n"
"\n"
"Args:\n"
"    planet (int): body number, e.g. SE_MARS, SE_EARTH, SE_CHIRON, or\n"
"        SE_AST_OFFSET + the number of an asteroid.\n"
"    x2cross (float): heliocentric ecliptic longitude to be crossed, in\n"
"        degrees.\n"
"    tjdut (float): Julian day number, Universal Time, where the search\n"
"        starts.\n"
"    flags (int): bit flags for the computation of the body, as for\n"
"        calc_ut(); SEFLG_HELCTR and SEFLG_SPEED are always added.\n"
"        Default: SEFLG_SWIEPH (2).\n"
"    backwards (bool): False to find the next crossing after tjdut, True to\n"
"        find the previous one before tjdut. Unlike the C argument dir, any\n"
"        true value, e.g. 1 or -1, means backwards. Default: False.\n"
"\n"
"Returns:\n"
"    swisseph.FloatResult: Julian day number (UT) of the crossing.\n"
"    The attribute serr of the result holds a warning, or \"\" if there is\n"
"    none.\n"
"\n"
"Raises:\n"
"    swisseph.Error: for the Sun, the Moon, a lunar node or apogee\n"
"        (SE_MEAN_NODE to SE_OSCU_APOG, SE_INTP_APOG, SE_INTP_PERG), or if\n"
"        the position cannot be computed, e.g. for a date beyond the limits\n"
"        of the ephemeris or with a missing ephemeris file.\n"
"\n"
"Example:\n"
"    >>> jd = swe.helio_cross_ut(swe.SE_MARS, 0.0, 2461000.5)\n"
"    >>> jd_before = swe.helio_cross_ut(swe.SE_MARS, 0.0, 2461000.5,\n"
"    ...                                backwards=True)");

static PyObject * pyswe_helio_cross_ut FUNCARGS_KEYWDS
{
    int pl, flags = SEFLG_SWIEPH, backw = 0;
    double x2, jd, jdcross;
    char err[256] = {0};
    static char* kwlist[] = {"planet", "x2cross", "tjdut", "flags",
                             "backwards", NULL};
    if (!PyArg_ParseTupleAndKeywords(args, kwds, "idd|ii", kwlist,
                                     &pl, &x2, &jd, &flags, &backw))
        return NULL;
    backw = backw ? -1 : 1;
    if (swe_helio_cross_ut(pl, x2, jd, flags, backw, &jdcross, err))
        return PyErr_Format(pyswe_Error, "swisseph.helio_cross_ut: %s", err);
    return pyswe_result(Py_BuildValue("d", jdcross), err);
}

/* swisseph.house_name */
PyDoc_STRVAR(pyswe_house_name__doc__,
"house_name($module, /, hsys)\n"
"--\n"
"\n"
"Return the name of a house system.\n"
"\n"
"Args:\n"
"    hsys (bytes): house system, one letter, e.g. b'P'; see houses(). A\n"
"        lower case letter other than b'i' gives the name of the upper case\n"
"        letter.\n"
"\n"
"Returns:\n"
"    str: the name, e.g. \"Placidus\" for b'P', \"Koch\" for b'K'; \"\" if the\n"
"        letter is not a house system (such a letter gives Placidus houses\n"
"        in houses()).\n"
"\n"
"Raises:\n"
"    TypeError: if hsys is not bytes of length 1, e.g. 'P' instead of b'P'.\n"
"\n"
"Example:\n"
"    >>> swe.house_name(b'K')\n"
"    'Koch'");

static PyObject * pyswe_house_name FUNCARGS_KEYWDS
{
    char h, *nam;
    static char *kwlist[] = {"hsys", NULL};
    if (!PyArg_ParseTupleAndKeywords(args, kwds, "c", kwlist, &h))
        return NULL;
    if (h != 'i')
        h = toupper(h);
    nam = (char*) swe_house_name(h);
    return Py_BuildValue("s", h != 'P' && !strcmp(nam, "Placidus") ? "" : nam);
}

/* swisseph.house_pos */
PyDoc_STRVAR(pyswe_house_pos__doc__,
"house_pos($module, /, armc, geolat, eps, objcoord, hsys=b'P')\n"
"--\n"
"\n"
"Calculate the house position of a planet or another point.\n"
"\n"
"The result tells in which house the body is and how far from its cusp: a\n"
"value from 1.0 to 12.999999, or from 1.0 to 36.999999 with Gauquelin\n"
"sectors (b'G'). Gauquelin sectors are numbered clockwise, all other house\n"
"systems counterclockwise. For a house horoscope (mundane positions),\n"
"convert the result to degrees: (hpos - 1) * 30.\n"
"\n"
"Geometrically correct positions are calculated for the house systems P, K,\n"
"C, R, U, A, E, V, W, D, N, O, B, X, F, M, T, H and G; for Y, L, Q, I and S\n"
"the position is simplified (distance from the cusp divided by the size of\n"
"the house). For a better agreement with Huber's hand calculation method,\n"
"set the latitude in objcoord to 0.\n"
"\n"
"With Koch houses, the result is 0.0 if the calculation is not possible,\n"
"e.g. for a body in the circumpolar sky, also at latitudes below the polar\n"
"circle; serr then gives the reason.\n"
"\n"
"The position of the body must be tropical, also for sidereal charts. With\n"
"the traditional sidereal method (sidereal = tropical - ayanamsha),\n"
"sidereal and tropical house positions are the same.\n"
"\n"
"Args:\n"
"    armc (float): local sidereal time in degrees, e.g. ascmc[2] of\n"
"        houses().\n"
"    geolat (float): geographic latitude in degrees, north positive.\n"
"    eps (float): true obliquity of the ecliptic in degrees, e.g. xx[0] of\n"
"        calc_ut(tjdut, SE_ECL_NUT).\n"
"    objcoord (sequence of 2 float): tropical ecliptic longitude and\n"
"        latitude of the body in degrees; further items are ignored.\n"
"    hsys (bytes): house system, one letter as for houses(). Default: b'P'.\n"
"\n"
"Returns:\n"
"    swisseph.FloatResult: the house position, from 1.0 to 12.999999 (to\n"
"        36.999999 with b'G'), or 0.0 if it could not be calculated.\n"
"    The attribute serr of the result holds a warning, or \"\" if there is\n"
"    none.\n"
"\n"
"Raises:\n"
"    TypeError: if objcoord is not a sequence of at least 2 numbers, or if\n"
"        hsys is not bytes of length 1.\n"
"\n"
"Example:\n"
"    >>> jd = 2461000.5\n"
"    >>> cusps, ascmc = swe.houses(jd, 47.37, 8.55, b'P')\n"
"    >>> eps = swe.calc_ut(jd, swe.SE_ECL_NUT)[0][0]\n"
"    >>> xx, retflags = swe.calc_ut(jd, swe.SE_MARS)\n"
"    >>> hpos = swe.house_pos(ascmc[2], 47.37, eps, xx[:2], b'P')");

static PyObject * pyswe_house_pos FUNCARGS_KEYWDS
{
    double armc, lat, obl, res, obj[2] = {0.0, 0.0};
    int i;
    char hsys = 'P'; /* format "c" fills a char */
    char err[256] = {0};
    PyObject* coord;
    static char *kwlist[] = {"armc", "geolat", "eps", "objcoord", "hsys", NULL};
    if (!PyArg_ParseTupleAndKeywords(args, kwds, "dddO|c", kwlist,
                                     &armc, &lat, &obl, &coord, &hsys))
        return NULL;
    /* extract coord */
    i = py_seq2d(coord, 2, obj, err);
    if (i > 0)
        return i > 3 ? NULL : PyErr_Format(PyExc_TypeError,
                                    "swisseph.house_pos: objcoord: %s", err);
    res = swe_house_pos(armc, lat, obl, hsys, obj, err);
    if (res < 0)
        return PyErr_Format(pyswe_Error, "swisseph.house_pos: %s", err);
    return pyswe_result(Py_BuildValue("d", res), err);
}

/* swisseph.houses */

PyDoc_STRVAR(pyswe_houses__doc__,
"houses($module, /, tjdut, lat, lon, hsys=b'P')\n"
"--\n"
"\n"
"Calculate the house cusps, the Ascendant and the Midheaven, for a date and\n"
"a place.\n"
"\n"
"The house system hsys is one letter, as bytes:\n"
"    b'A' or b'E' equal (cusp 1 = Ascendant)\n"
"    b'B' Alcabitius\n"
"    b'C' Campanus\n"
"    b'D' equal from the Midheaven (cusp 10 = Midheaven)\n"
"    b'F' Carter \"Poli-Equatorial\"\n"
"    b'G' Gauquelin sectors (36 sectors)\n"
"    b'H' azimuthal or horizontal system\n"
"    b'I' Sunshine (Makransky, solution Treindl)\n"
"    b'i' Sunshine (Makransky, solution Makransky)\n"
"    b'K' Koch\n"
"    b'L' Pullen SD (sinusoidal delta), ex Neo-Porphyry\n"
"    b'M' Morinus\n"
"    b'N' equal, cusp 1 = 0 Aries\n"
"    b'O' Porphyry\n"
"    b'P' Placidus\n"
"    b'Q' Pullen SR (sinusoidal ratio)\n"
"    b'R' Regiomontanus\n"
"    b'S' Sripati\n"
"    b'T' Polich/Page (\"topocentric\" system)\n"
"    b'U' Krusinski-Pisa-Goelzer\n"
"    b'V' equal Vehlow (Ascendant in the middle of house 1)\n"
"    b'W' whole sign\n"
"    b'X' axial rotation system, Meridian system, Zariel\n"
"    b'Y' APC houses\n"
"The letters are case sensitive: use upper case letters, except for b'i'.\n"
"A letter that is not a house system gives Placidus houses, without error.\n"
"\n"
"Placidus and Koch houses and Gauquelin sectors cannot be calculated within\n"
"the polar circle, and Sunshine houses cannot if the position of the Sun\n"
"cannot be computed, e.g. for a date outside the time range of the\n"
"ephemeris. Porphyry houses are then returned instead, and the attribute\n"
"serr of the result gives the reason, e.g. \"within polar circle, switched\n"
"to Porphyry\". With Gauquelin sectors, cusps[1] to cusps[12] then hold the\n"
"12 Porphyry cusps and cusps[13] to cusps[36] are 0.\n"
"\n"
"Args:\n"
"    tjdut (float): Julian day number, Universal Time.\n"
"    lat (float): geographic latitude in degrees, north positive, south\n"
"        negative. Note that lat comes before lon.\n"
"    lon (float): geographic longitude in degrees, east positive, west\n"
"        negative.\n"
"    hsys (bytes): house system, one letter (see above). Default: b'P'.\n"
"\n"
"Returns:\n"
"    swisseph.Result: the tuple (cusps, ascmc)\n"
"        cusps (tuple of 13 float): house cusps in degrees, indexed as in\n"
"            the C library: cusps[0] is unused (0.0), cusps[1] is the cusp\n"
"            of house 1, ..., cusps[12] of house 12. With b'G': 37 floats,\n"
"            cusps[1] to cusps[36] for the 36 Gauquelin sectors, numbered\n"
"            clockwise (cusps[1] = Ascendant, cusps[10] = Midheaven).\n"
"        ascmc (tuple of 8 float): additional points in degrees, with the\n"
"            constants for their index:\n"
"            [0] SE_ASC: Ascendant\n"
"            [1] SE_MC: Midheaven\n"
"            [2] SE_ARMC: armc, the sidereal time in degrees\n"
"            [3] SE_VERTEX: Vertex, the point of the ecliptic in the exact\n"
"                west (its opposite point is the ecliptic east point)\n"
"            [4] SE_EQUASC: equatorial ascendant\n"
"            [5] SE_COASC1: co-ascendant (Walter Koch)\n"
"            [6] SE_COASC2: co-ascendant (Michael Munkasey)\n"
"            [7] SE_POLASC: polar ascendant (Michael Munkasey)\n"
"    pyswisseph returned 12 cusps, with house 1 in cusps[0]; pyswisseph3\n"
"    keeps the C indexing, so house n is cusps[n].\n"
"    The attribute serr of the result holds a warning, or \"\" if there is\n"
"    none; e.g. within the polar circle, Porphyry houses (see above).\n"
"\n"
"Raises:\n"
"    TypeError: if hsys is not bytes of length 1, e.g. 'P' instead of b'P'.\n"
"\n"
"Example:\n"
"    >>> cusps, ascmc = swe.houses(2461000.5, 47.37, 8.55, b'P')\n"
"    >>> house1 = cusps[1]\n"
"    >>> midheaven = ascmc[swe.SE_MC]");

static PyObject * pyswe_houses FUNCARGS_KEYWDS
{
    double jd, lat, lon, cusps[37] = {0}, ascmc[10] = {0};
    int ret;
    char hsys = 'P'; /* format "c" fills a char */
    char err[256] = {0};
    static char *kwlist[] = {"tjdut", "lat", "lon", "hsys", NULL};
    if (!PyArg_ParseTupleAndKeywords(args, kwds, "ddd|c", kwlist,
                                     &jd, &lat, &lon, &hsys))
        return NULL;
    ret = swe_houses(jd, lat, lon, hsys, cusps, ascmc);
    if (ret < 0) {
        /* Porphyry cusps or all 0, see pyswe_cusps_are_zero(); this C
         * function gives no reason, the _ex2 function gives it in serr */
        double c2[37], a2[10];
        swe_houses_ex2(jd, 0, lat, lon, hsys, c2, a2, NULL, NULL, err);
        if (pyswe_cusps_are_zero(cusps))
            return PyErr_Format(pyswe_Error, "swisseph.houses: %s", err);
    }
    if (hsys == 'G' || hsys == 'g') /* Gauquelin sectors; the library takes g as G */
        return pyswe_result(Py_BuildValue("(ddddddddddddddddddddddddddddddddddddd)(dddddddd)",
        cusps[0], cusps[1],cusps[2],cusps[3],cusps[4],cusps[5],cusps[6],cusps[7],cusps[8],
        cusps[9],cusps[10],cusps[11],cusps[12],cusps[13],cusps[14],cusps[15],
        cusps[16],cusps[17],cusps[18],cusps[19],cusps[20],cusps[21],cusps[22],
        cusps[23],cusps[24],cusps[25],cusps[26],cusps[27],cusps[28],cusps[29],
        cusps[30],cusps[31],cusps[32],cusps[33],cusps[34],cusps[35],cusps[36],
        ascmc[0],ascmc[1],ascmc[2],ascmc[3],ascmc[4],ascmc[5],ascmc[6],ascmc[7]), err);
    return pyswe_result(Py_BuildValue("(ddddddddddddd)(dddddddd)", cusps[0], cusps[1],cusps[2],
    cusps[3],cusps[4],cusps[5],cusps[6],cusps[7],cusps[8],cusps[9],cusps[10],
    cusps[11],cusps[12],ascmc[0],ascmc[1],ascmc[2],ascmc[3],ascmc[4],ascmc[5],
    ascmc[6],ascmc[7]), err);
}

/* swisseph.houses_armc */
PyDoc_STRVAR(pyswe_houses_armc__doc__,
"houses_armc($module, /, armc, lat, eps, hsys=b'P', ascmc9=0.0)\n"
"--\n"
"\n"
"Calculate the house cusps, the Ascendant and the Midheaven from the\n"
"sidereal time (armc) instead of a date.\n"
"\n"
"This is needed where there is no date, only an armc: e.g. for a composite\n"
"chart, whose armc is computed from the two natal armc values, or for\n"
"directions (natal armc + direction arc). A composite value of eps is also\n"
"needed: call calc_ut() with SE_ECL_NUT for both birth dates and take the\n"
"average of the true obliquities (xx[0]).\n"
"\n"
"The Sunshine houses (b'I', b'i') need the declination of the Sun as\n"
"ascmc9; for a composite chart, the average of the declinations of the two\n"
"natal Suns.\n"
"\n"
"houses_armc() gives tropical cusps only. For sidereal cusps, e.g. of a\n"
"sidereal composite chart, subtract the ayanamsha (get_ayanamsa_ex_ut())\n"
"from the cusps, the Ascendant and the Midheaven.\n"
"\n"
"Args:\n"
"    armc (float): local sidereal time in degrees, i.e. the right ascension\n"
"        of the Midheaven, e.g. ascmc[2] of houses(), or\n"
"        sidtime(tjdut) * 15 + geographic longitude.\n"
"    lat (float): geographic latitude in degrees, north positive.\n"
"    eps (float): obliquity of the ecliptic in degrees (true obliquity,\n"
"        xx[0] of calc_ut(tjdut, SE_ECL_NUT)).\n"
"    hsys (bytes): house system, one letter as for houses(). Default: b'P'.\n"
"    ascmc9 (float): declination of the Sun in degrees, from -24 to 24, for\n"
"        the Sunshine houses b'I' and b'i'; ignored with other house\n"
"        systems. Default: 0.0.\n"
"\n"
"Returns:\n"
"    swisseph.Result: the tuple (cusps, ascmc), as for houses(): cusps has\n"
"    13 floats (37 with b'G'), cusps[0] is unused and house n is cusps[n].\n"
"    The attribute serr of the result holds a warning, or \"\" if there is\n"
"    none; e.g. within the polar circle, Porphyry houses (see houses()).\n"
"\n"
"Raises:\n"
"    swisseph.Error: for the Sunshine houses with ascmc9 outside -24 to 24.\n"
"    TypeError: if hsys is not bytes of length 1.\n"
"\n"
"Example:\n"
"    >>> jd = 2461000.5\n"
"    >>> xx, retflags = swe.calc_ut(jd, swe.SE_ECL_NUT)\n"
"    >>> armc = swe.sidtime(jd) * 15 + 8.55\n"
"    >>> cusps, ascmc = swe.houses_armc(armc, 47.37, xx[0], b'P')");

static PyObject * pyswe_houses_armc FUNCARGS_KEYWDS
{
    double armc, lat, obl, cusps[37] = {0}, ascmc[10] = {0};
    int ret;
    char hsys = 'P'; /* format "c" fills a char */
    char err[256] = {0};
    ascmc[9] = 0; /* sunshine hsys */
    static char *kwlist[] = {"armc", "lat", "eps", "hsys", "ascmc9", NULL};
    if (!PyArg_ParseTupleAndKeywords(args, kwds, "ddd|cd", kwlist,
                                     &armc, &lat, &obl, &hsys, &ascmc[9]))
        return NULL;
    ret = swe_houses_armc(armc, lat, obl, hsys, cusps, ascmc);
    if (ret < 0) {
        /* Porphyry cusps or all 0, see pyswe_cusps_are_zero(); this C
         * function gives no reason, the _ex2 function gives it in serr */
        double c2[37], a2[10];
        a2[9] = ascmc[9];
        swe_houses_armc_ex2(armc, lat, obl, hsys, c2, a2, NULL, NULL, err);
        if (pyswe_cusps_are_zero(cusps))
            return PyErr_Format(pyswe_Error, "swisseph.houses_armc: %s", err);
    }
    if (hsys == 'G' || hsys == 'g') /* Gauquelin sectors; the library takes g as G */
        return pyswe_result(Py_BuildValue("(ddddddddddddddddddddddddddddddddddddd)(dddddddd)",
        cusps[0], cusps[1],cusps[2],cusps[3],cusps[4],cusps[5],cusps[6],cusps[7],cusps[8],
        cusps[9],cusps[10],cusps[11],cusps[12],cusps[13],cusps[14],cusps[15],
        cusps[16],cusps[17],cusps[18],cusps[19],cusps[20],cusps[21],cusps[22],
        cusps[23],cusps[24],cusps[25],cusps[26],cusps[27],cusps[28],cusps[29],
        cusps[30],cusps[31],cusps[32],cusps[33],cusps[34],cusps[35],cusps[36],
        ascmc[0],ascmc[1],ascmc[2],ascmc[3],ascmc[4],ascmc[5],ascmc[6],ascmc[7]), err);
    return pyswe_result(Py_BuildValue("(ddddddddddddd)(dddddddd)", cusps[0], cusps[1],cusps[2],
    cusps[3],cusps[4],cusps[5],cusps[6],cusps[7],cusps[8],cusps[9],
    cusps[10],cusps[11],cusps[12],ascmc[0],ascmc[1],ascmc[2],ascmc[3],
    ascmc[4],ascmc[5],ascmc[6],ascmc[7]), err);
}

/* swisseph.houses_armc_ex2 */
PyDoc_STRVAR(pyswe_houses_armc_ex2__doc__,
"houses_armc_ex2($module, /, armc, lat, eps, hsys=b'P', ascmc9=0.0)\n"
"--\n"
"\n"
"Calculate the house cusps, the Ascendant and the Midheaven, and their\n"
"speeds, from the sidereal time (armc) instead of a date.\n"
"\n"
"houses_armc_ex2() does the same as houses_armc(), and also returns the\n"
"speeds (daily motions) of the cusps and points, as houses_ex2() does, and a\n"
"warning text.\n"
"\n"
"Args:\n"
"    armc (float): local sidereal time in degrees, as for houses_armc().\n"
"    lat (float): geographic latitude in degrees, north positive.\n"
"    eps (float): true obliquity of the ecliptic in degrees.\n"
"    hsys (bytes): house system, one letter as for houses(). Default: b'P'.\n"
"    ascmc9 (float): declination of the Sun in degrees, for the Sunshine\n"
"        houses b'I' and b'i', as for houses_armc(). Default: 0.0.\n"
"\n"
"Returns:\n"
"    swisseph.Result: the tuple (cusps, ascmc, cusps_speed, ascmc_speed), as\n"
"    for houses_ex2().\n"
"    The attribute serr of the result holds a warning, or \"\" if there is\n"
"    none; e.g. within the polar circle, Porphyry houses (see houses()).\n"
"\n"
"Raises:\n"
"    swisseph.Error: for the Sunshine houses with ascmc9 outside -24 to 24;\n"
"        the message gives the reason.\n"
"    TypeError: if hsys is not bytes of length 1.");

static PyObject * pyswe_houses_armc_ex2 FUNCARGS_KEYWDS
{
    double armc, lat, obl, cusps[37] = {0}, ascmc[10] = {0}, cuspspeed[37] = {0}, ascmcspeed[10] = {0};
    int ret;
    char hsys = 'P'; /* format "c" fills a char */
    char err[256] = {0};
    ascmc[9] = 0; /* sunshine hsys */
    static char *kwlist[] = {"armc", "lat", "eps", "hsys", "ascmc9", NULL};
    if (!PyArg_ParseTupleAndKeywords(args, kwds, "ddd|cd", kwlist,
                                     &armc, &lat, &obl, &hsys, &ascmc[9]))
        return NULL;
    ret = swe_houses_armc_ex2(armc, lat, obl, hsys, cusps, ascmc,
                              cuspspeed, ascmcspeed, err);
    /* Porphyry cusps (reason in serr) or all 0, see pyswe_cusps_are_zero() */
    if (ret < 0 && pyswe_cusps_are_zero(cusps))
        return PyErr_Format(pyswe_Error, "swisseph.houses_armc_ex2: %s", err);
    if (hsys == 'G' || hsys == 'g') /* Gauquelin sectors; the library takes g as G */
        return pyswe_result(Py_BuildValue("(ddddddddddddddddddddddddddddddddddddd)(dddddddd)"
                             "(ddddddddddddddddddddddddddddddddddddd)(dddddddd)",
        cusps[0],cusps[1],cusps[2],cusps[3],cusps[4],cusps[5],cusps[6],cusps[7],cusps[8],
        cusps[9],cusps[10],cusps[11],cusps[12],cusps[13],cusps[14],cusps[15],
        cusps[16],cusps[17],cusps[18],cusps[19],cusps[20],cusps[21],cusps[22],
        cusps[23],cusps[24],cusps[25],cusps[26],cusps[27],cusps[28],cusps[29],
        cusps[30],cusps[31],cusps[32],cusps[33],cusps[34],cusps[35],cusps[36],
        ascmc[0],ascmc[1],ascmc[2],ascmc[3],ascmc[4],ascmc[5],ascmc[6],ascmc[7],
        cuspspeed[0],cuspspeed[1],cuspspeed[2],cuspspeed[3],cuspspeed[4],cuspspeed[5],
        cuspspeed[6],cuspspeed[7],cuspspeed[8],cuspspeed[9],cuspspeed[10],
        cuspspeed[11],cuspspeed[12],cuspspeed[13],cuspspeed[14],cuspspeed[15],
        cuspspeed[16],cuspspeed[17],cuspspeed[18],cuspspeed[19],cuspspeed[20],
        cuspspeed[21],cuspspeed[22],cuspspeed[23],cuspspeed[24],cuspspeed[25],
        cuspspeed[26],cuspspeed[27],cuspspeed[28],cuspspeed[29],cuspspeed[30],
        cuspspeed[31],cuspspeed[32],cuspspeed[33],cuspspeed[34],cuspspeed[35],
        cuspspeed[36],ascmcspeed[0],ascmcspeed[1],ascmcspeed[2],ascmcspeed[3],
        ascmcspeed[4],ascmcspeed[5],ascmcspeed[6],ascmcspeed[7]), err);
    return pyswe_result(Py_BuildValue("(ddddddddddddd)(dddddddd)(ddddddddddddd)(dddddddd)",
    cusps[0],cusps[1],cusps[2],cusps[3],cusps[4],cusps[5],cusps[6],cusps[7],cusps[8],
    cusps[9],cusps[10],cusps[11],cusps[12],ascmc[0],ascmc[1],ascmc[2],ascmc[3],
    ascmc[4],ascmc[5],ascmc[6],ascmc[7],cuspspeed[0],cuspspeed[1],cuspspeed[2],cuspspeed[3],
    cuspspeed[4],cuspspeed[5],cuspspeed[6],cuspspeed[7],cuspspeed[8],
    cuspspeed[9],cuspspeed[10],cuspspeed[11],cuspspeed[12],ascmcspeed[0],
    ascmcspeed[1],ascmcspeed[2],ascmcspeed[3],ascmcspeed[4],ascmcspeed[5],
    ascmcspeed[6],ascmcspeed[7]), err);}

/* swisseph.houses_ex */
PyDoc_STRVAR(pyswe_houses_ex__doc__,
"houses_ex($module, /, tjdut, lat, lon, hsys=b'P', flags=0)\n"
"--\n"
"\n"
"Calculate the house cusps, the Ascendant and the Midheaven, tropical or\n"
"sidereal.\n"
"\n"
"houses_ex() does the same as houses(), with the additional argument flags.\n"
"With SEFLG_SIDEREAL, sidereal house cusps are calculated for the sidereal\n"
"mode set with set_sid_mode() (default: Fagan/Bradley). The cusps are based\n"
"on the true equator and equinox of date; with SEFLG_NONUT, on the mean\n"
"equator and equinox of date (the true ones are recommended).\n"
"\n"
"Args:\n"
"    tjdut (float): Julian day number, Universal Time.\n"
"    lat (float): geographic latitude in degrees, north positive.\n"
"    lon (float): geographic longitude in degrees, east positive.\n"
"    hsys (bytes): house system, one letter as for houses(). Default: b'P'.\n"
"    flags (int): 0, or a combination of SEFLG_SIDEREAL (sidereal cusps),\n"
"        SEFLG_RADIANS (results in radians instead of degrees) and\n"
"        SEFLG_NONUT. Default: 0.\n"
"\n"
"Returns:\n"
"    swisseph.Result: the tuple (cusps, ascmc), as for houses(): cusps has\n"
"    13 floats (37 with b'G'), cusps[0] is unused and house n is cusps[n].\n"
"    The attribute serr of the result holds a warning, or \"\" if there is\n"
"    none; e.g. within the polar circle, Porphyry houses (see houses()).\n"
"\n"
"Raises:\n"
"    TypeError: if hsys is not bytes of length 1.\n"
"\n"
"Example:\n"
"    >>> swe.set_sid_mode(swe.SE_SIDM_LAHIRI)\n"
"    >>> cusps, ascmc = swe.houses_ex(2461000.5, 47.37, 8.55, b'W',\n"
"    ...                              swe.SEFLG_SIDEREAL)");

static PyObject * pyswe_houses_ex FUNCARGS_KEYWDS
{
    double jd, lat, lon, cusps[37] = {0}, ascmc[10] = {0};
    int ret, flag = 0;
    char hsys = 'P'; /* format "c" fills a char */
    char err[256] = {0};
    static char *kwlist[] = {"tjdut", "lat", "lon", "hsys", "flags", NULL};
    if (!PyArg_ParseTupleAndKeywords(args, kwds, "ddd|ci", kwlist,
                                     &jd, &lat, &lon, &hsys, &flag))
        return NULL;
    ret = swe_houses_ex(jd, flag, lat, lon, hsys, cusps, ascmc);
    if (ret < 0) {
        /* Porphyry cusps or all 0, see pyswe_cusps_are_zero(); this C
         * function gives no reason, the _ex2 function gives it in serr */
        double c2[37], a2[10];
        swe_houses_ex2(jd, flag, lat, lon, hsys, c2, a2, NULL, NULL, err);
        if (pyswe_cusps_are_zero(cusps))
            return PyErr_Format(pyswe_Error, "swisseph.houses_ex: %s", err);
    }
    if (hsys == 'G' || hsys == 'g') /* Gauquelin sectors; the library takes g as G */
        return pyswe_result(Py_BuildValue("(ddddddddddddddddddddddddddddddddddddd)(dddddddd)",
        cusps[0], cusps[1],cusps[2],cusps[3],cusps[4],cusps[5],cusps[6],cusps[7],cusps[8],
        cusps[9],cusps[10],cusps[11],cusps[12],cusps[13],cusps[14],cusps[15],
        cusps[16],cusps[17],cusps[18],cusps[19],cusps[20],cusps[21],cusps[22],
        cusps[23],cusps[24],cusps[25],cusps[26],cusps[27],cusps[28],cusps[29],
        cusps[30],cusps[31],cusps[32],cusps[33],cusps[34],cusps[35],cusps[36],
        ascmc[0],ascmc[1],ascmc[2],ascmc[3],ascmc[4],ascmc[5],ascmc[6],ascmc[7]), err);
    return pyswe_result(Py_BuildValue("(ddddddddddddd)(dddddddd)", cusps[0], cusps[1],cusps[2],
    cusps[3],cusps[4],cusps[5],cusps[6],cusps[7],cusps[8],cusps[9],
    cusps[10],cusps[11],cusps[12],ascmc[0],ascmc[1],ascmc[2],ascmc[3],
    ascmc[4],ascmc[5],ascmc[6],ascmc[7]), err);
}

/* swisseph.houses_ex2 */
PyDoc_STRVAR(pyswe_houses_ex2__doc__,
"houses_ex2($module, /, tjdut, lat, lon, hsys=b'P', flags=0)\n"
"--\n"
"\n"
"Calculate the house cusps, the Ascendant and the Midheaven, and their\n"
"speeds (daily motions).\n"
"\n"
"houses_ex2() does the same as houses_ex(), and also returns the speeds and\n"
"a warning text. The speeds are the motions caused by the rotation of the\n"
"Earth (of armc), with the obliquity and, for the Sunshine houses (b'I',\n"
"b'i'), the declination of the Sun held fixed; the true daily motion of the\n"
"Sunshine cusps differs from them by up to 0.7 degree per day at latitude\n"
"60 (0.2 at latitude 50).\n"
"\n"
"Args:\n"
"    tjdut (float): Julian day number, Universal Time.\n"
"    lat (float): geographic latitude in degrees, north positive.\n"
"    lon (float): geographic longitude in degrees, east positive.\n"
"    hsys (bytes): house system, one letter as for houses(). Default: b'P'.\n"
"    flags (int): 0, or a combination of SEFLG_SIDEREAL, SEFLG_RADIANS and\n"
"        SEFLG_NONUT, as for houses_ex(). Default: 0.\n"
"\n"
"Returns:\n"
"    swisseph.Result: the tuple (cusps, ascmc, cusps_speed, ascmc_speed)\n"
"        cusps (tuple of 13 float), ascmc (tuple of 8 float): as for\n"
"            houses(); cusps[0] is unused and house n is cusps[n] (37\n"
"            floats with b'G').\n"
"        cusps_speed (tuple of 13 float): speeds of the cusps in deg/day,\n"
"            indexed like cusps.\n"
"        ascmc_speed (tuple of 8 float): speeds of the points of ascmc in\n"
"            deg/day.\n"
"    With SEFLG_RADIANS, positions and speeds are in radians.\n"
"    The attribute serr of the result holds a warning, or \"\" if there is\n"
"    none; e.g. within the polar circle, Porphyry houses (see houses()).\n"
"\n"
"Raises:\n"
"    TypeError: if hsys is not bytes of length 1.\n"
"\n"
"Example:\n"
"    >>> cusps, ascmc, cusps_speed, ascmc_speed = swe.houses_ex2(\n"
"    ...     2461000.5, 47.37, 8.55, b'P')");

static PyObject * pyswe_houses_ex2 FUNCARGS_KEYWDS
{
    double jd, lat, lon, cusps[37] = {0}, ascmc[10] = {0}, cuspspeed[37] = {0}, ascmcspeed[10] = {0};
    int ret, flag = 0;
    char hsys = 'P'; /* format "c" fills a char */
    char err[256] = {0};
    static char *kwlist[] = {"tjdut", "lat", "lon", "hsys", "flags", NULL};
    if (!PyArg_ParseTupleAndKeywords(args, kwds, "ddd|ci", kwlist,
                                     &jd, &lat, &lon, &hsys, &flag))
        return NULL;
    ret = swe_houses_ex2(jd, flag, lat, lon, hsys, cusps, ascmc,
                         cuspspeed, ascmcspeed, err);
    /* Porphyry cusps (reason in serr) or all 0, see pyswe_cusps_are_zero() */
    if (ret < 0 && pyswe_cusps_are_zero(cusps))
        return PyErr_Format(pyswe_Error, "swisseph.houses_ex2: %s", err);
    if (hsys == 'G' || hsys == 'g') /* Gauquelin sectors; the library takes g as G */
        return pyswe_result(Py_BuildValue("(ddddddddddddddddddddddddddddddddddddd)(dddddddd)"
                             "(ddddddddddddddddddddddddddddddddddddd)(dddddddd)",
        cusps[0],cusps[1],cusps[2],cusps[3],cusps[4],cusps[5],cusps[6],cusps[7],cusps[8],
        cusps[9],cusps[10],cusps[11],cusps[12],cusps[13],cusps[14],cusps[15],
        cusps[16],cusps[17],cusps[18],cusps[19],cusps[20],cusps[21],cusps[22],
        cusps[23],cusps[24],cusps[25],cusps[26],cusps[27],cusps[28],cusps[29],
        cusps[30],cusps[31],cusps[32],cusps[33],cusps[34],cusps[35],cusps[36],
        ascmc[0],ascmc[1],ascmc[2],ascmc[3],ascmc[4],ascmc[5],ascmc[6],ascmc[7],
        cuspspeed[0],cuspspeed[1],cuspspeed[2],cuspspeed[3],cuspspeed[4],cuspspeed[5],
        cuspspeed[6],cuspspeed[7],cuspspeed[8],cuspspeed[9],cuspspeed[10],
        cuspspeed[11],cuspspeed[12],cuspspeed[13],cuspspeed[14],cuspspeed[15],
        cuspspeed[16],cuspspeed[17],cuspspeed[18],cuspspeed[19],cuspspeed[20],
        cuspspeed[21],cuspspeed[22],cuspspeed[23],cuspspeed[24],cuspspeed[25],
        cuspspeed[26],cuspspeed[27],cuspspeed[28],cuspspeed[29],cuspspeed[30],
        cuspspeed[31],cuspspeed[32],cuspspeed[33],cuspspeed[34],cuspspeed[35],
        cuspspeed[36],ascmcspeed[0],ascmcspeed[1],ascmcspeed[2],ascmcspeed[3],
        ascmcspeed[4],ascmcspeed[5],ascmcspeed[6],ascmcspeed[7]), err);
    return pyswe_result(Py_BuildValue("(ddddddddddddd)(dddddddd)(ddddddddddddd)(dddddddd)",
    cusps[0],cusps[1],cusps[2],cusps[3],cusps[4],cusps[5],cusps[6],cusps[7],cusps[8],
    cusps[9],cusps[10],cusps[11],cusps[12],ascmc[0],ascmc[1],ascmc[2],ascmc[3],
    ascmc[4],ascmc[5],ascmc[6],ascmc[7],cuspspeed[0],cuspspeed[1],cuspspeed[2],cuspspeed[3],
    cuspspeed[4],cuspspeed[5],cuspspeed[6],cuspspeed[7],cuspspeed[8],
    cuspspeed[9],cuspspeed[10],cuspspeed[11],cuspspeed[12],ascmcspeed[0],
    ascmcspeed[1],ascmcspeed[2],ascmcspeed[3],ascmcspeed[4],ascmcspeed[5],
    ascmcspeed[6],ascmcspeed[7]), err);
}

/* swisseph.jdet_to_utc */
PyDoc_STRVAR(pyswe_jdet_to_utc__doc__,
"jdet_to_utc($module, /, tjdet, cal=1)\n"
"--\n"
"\n"
"Convert a Julian day number in Terrestrial Time (TT) into a date and time\n"
"in UTC.\n"
"\n"
"Not recommended: use revjul() with the Julian day number in Universal\n"
"Time instead (see utc_to_jd() for the reasons).\n"
"\n"
"jdet_to_utc() is the reverse of utc_to_jd() for TT. Before 1972, the\n"
"result is UT1 instead of UTC. To get local civil time, apply\n"
"utc_time_zone() to the result, with the negative time zone offset.\n"
"\n"
"Args:\n"
"    tjdet (float): Julian day number, Terrestrial Time.\n"
"    cal (int): calendar of the result, SE_GREG_CAL (1) for the Gregorian\n"
"        or SE_JUL_CAL (0) for the Julian calendar. Default: SE_GREG_CAL\n"
"        (1).\n"
"\n"
"Returns:\n"
"    tuple: (year, month, day, hour, minutes, seconds), the date and time\n"
"        in UTC; all elements are int except seconds (float, 60 to below 61\n"
"        during a leap second).\n"
"\n"
"Raises:\n"
"    ValueError: if cal is not SE_GREG_CAL or SE_JUL_CAL.\n"
"\n"
"Example:\n"
"    >>> jdet, jdut = swe.utc_to_jd(2026, 11, 29, 9, 0, 0.0)\n"
"    >>> utc = swe.jdet_to_utc(jdet)\n"
"    >>> local = swe.utc_time_zone(*utc, -5.5)");

static PyObject * pyswe_jdet_to_utc FUNCARGS_KEYWDS
{
    int y, m, d, h, mi, flg = SE_GREG_CAL;
    double s, et;
    static char *kwlist[] = {"tjdet", "cal", NULL};
    if (!PyArg_ParseTupleAndKeywords(args, kwds, "d|i", kwlist, &et, &flg))
        return NULL;
    if (flg != SE_GREG_CAL && flg != SE_JUL_CAL)
        return PyErr_Format(PyExc_ValueError,
                            "swisseph.jdet_to_utc: invalid calendar (%d)", flg);
    swe_jdet_to_utc(et, flg, &y, &m, &d, &h, &mi, &s);
    return Py_BuildValue("iiiiid", y, m, d, h, mi, s);
}

/* swisseph.jdut1_to_utc */
PyDoc_STRVAR(pyswe_jdut1_to_utc__doc__,
"jdut1_to_utc($module, /, tjdut, cal=1)\n"
"--\n"
"\n"
"Convert a Julian day number in Universal Time (UT1) into a date and time\n"
"in UTC.\n"
"\n"
"Not recommended: use revjul() instead (see utc_to_jd() for the reasons).\n"
"\n"
"jdut1_to_utc() is the reverse of utc_to_jd() for UT1. Before 1972, the\n"
"result is UT1 instead of UTC. To get local civil time, apply\n"
"utc_time_zone() to the result, with the negative time zone offset.\n"
"\n"
"Args:\n"
"    tjdut (float): Julian day number, Universal Time (UT1).\n"
"    cal (int): calendar of the result, SE_GREG_CAL (1) for the Gregorian\n"
"        or SE_JUL_CAL (0) for the Julian calendar. Default: SE_GREG_CAL\n"
"        (1).\n"
"\n"
"Returns:\n"
"    tuple: (year, month, day, hour, minutes, seconds), the date and time\n"
"        in UTC; all elements are int except seconds (float, 60 to below 61\n"
"        during a leap second).\n"
"\n"
"Raises:\n"
"    ValueError: if cal is not SE_GREG_CAL or SE_JUL_CAL.\n"
"\n"
"Example:\n"
"    >>> tjdut = swe.julday(2026, 11, 29, 9.0)\n"
"    >>> year, month, day, hour, minutes, seconds = swe.jdut1_to_utc(tjdut)");

static PyObject * pyswe_jdut1_to_utc FUNCARGS_KEYWDS
{
    int y, m, d, h, mi, flg = SE_GREG_CAL;
    double s, ut;
    static char *kwlist[] = {"tjdut", "cal", NULL};
    if (!PyArg_ParseTupleAndKeywords(args, kwds, "d|i", kwlist, &ut, &flg))
        return NULL;
    if (flg != SE_GREG_CAL && flg != SE_JUL_CAL)
        return PyErr_Format(PyExc_ValueError,
                           "swisseph.jdut1_to_utc: invalid calendar (%d)", flg);
    swe_jdut1_to_utc(ut, flg, &y, &m, &d, &h, &mi, &s);
    return Py_BuildValue("iiiiid", y, m, d, h, mi, s);
}

/* swisseph.julday */
PyDoc_STRVAR(pyswe_julday__doc__,
"julday($module, /, year, month, day, hour=12.0, cal=1)\n"
"--\n"
"\n"
"Convert a calendar date and time into a Julian day number.\n"
"\n"
"The Julian day number counts days and fractions of days since 1 January\n"
"-4712 at noon (Julian calendar); midnight always has the fraction .5, e.g.\n"
"1 January 1900, 0:00 is Julian day 2415020.5. Astronomical functions such\n"
"as calc_ut() take their time as a Julian day number. If hour is Universal\n"
"Time (UT), the result is a Julian day number in UT, as needed by calc_ut()\n"
"and houses().\n"
"\n"
"julday() does not check the date; date_conversion() also checks whether\n"
"the date is legal. Years before 1 CE use astronomical numbering: year 0 is\n"
"1 BCE, year -1 is 2 BCE, etc.\n"
"\n"
"Args:\n"
"    year (int): year.\n"
"    month (int): month, 1 to 12.\n"
"    day (int): day of the month.\n"
"    hour (float): time of day in hours, decimal with fraction, e.g. 13.5\n"
"        for 13:30. Default: 12.0 (noon).\n"
"    cal (int): calendar of the date, SE_GREG_CAL (1) for the Gregorian or\n"
"        SE_JUL_CAL (0) for the Julian calendar. Default: SE_GREG_CAL (1).\n"
"\n"
"Returns:\n"
"    float: Julian day number.\n"
"\n"
"Raises:\n"
"    ValueError: if cal is not SE_GREG_CAL or SE_JUL_CAL.\n"
"\n"
"Example:\n"
"    >>> swe.julday(1900, 1, 1, 0.0)\n"
"    2415020.5\n"
"    >>> tjdut = swe.julday(2026, 11, 29, 13.5)");

static PyObject * pyswe_julday FUNCARGS_KEYWDS
{
    int year, month, day;
    double hour = 12.0;
    int cal = SE_GREG_CAL;
    static char *kwlist[] = {"year", "month", "day", "hour", "cal", NULL};
    if (!PyArg_ParseTupleAndKeywords(args, kwds, "iii|di", kwlist,
                                     &year, &month, &day, &hour, &cal))
        return NULL;
    if (cal != SE_GREG_CAL && cal != SE_JUL_CAL)
        return PyErr_Format(PyExc_ValueError,
                            "swisseph.julday: invalid calendar (%d)", cal);
    return Py_BuildValue("d", swe_julday(year, month, day, hour, cal));
}

/* swisseph.lat_to_lmt */
PyDoc_STRVAR(pyswe_lat_to_lmt__doc__,
"lat_to_lmt($module, /, tjdlat, geolon)\n"
"--\n"
"\n"
"Convert local apparent time (LAT) into local mean time (LMT).\n"
"\n"
"If a historical date was noted in local apparent time (true solar time,\n"
"e.g. read from a sun dial), it must first be converted to local mean time\n"
"with this function, before Universal Time (for the houses) and then\n"
"Terrestrial Time (for the planets) can be computed from it. Universal Time\n"
"is tjdlmt - geolon / 360. The two times differ by the equation of time,\n"
"see time_equ().\n"
"\n"
"Args:\n"
"    tjdlat (float): Julian day number in local apparent time, e.g. from\n"
"        julday() with a date and time in LAT.\n"
"    geolon (float): geographic longitude in degrees, east positive, west\n"
"        negative.\n"
"\n"
"Returns:\n"
"    swisseph.FloatResult: Julian day number in local mean time (a float).\n"
"    The attribute serr of the result holds a warning, or \"\" if there is\n"
"    none.\n"
"\n"
"Raises:\n"
"    swisseph.Error: if the position of the Sun cannot be computed, e.g.\n"
"        for a date outside 1200 to 2400 without ephemeris files.\n"
"\n"
"Example:\n"
"    >>> tjdlat = swe.julday(1750, 6, 21, 12.0)\n"
"    >>> tjdlmt = swe.lat_to_lmt(tjdlat, 8.55)\n"
"    >>> tjdut = tjdlmt - 8.55 / 360");

static PyObject * pyswe_lat_to_lmt FUNCARGS_KEYWDS
{
    int i;
    double jd, lon, ret;
    char err[256] = {0};
    static char *kwlist[] = {"tjdlat", "geolon" , NULL};
    if (!PyArg_ParseTupleAndKeywords(args, kwds, "dd", kwlist, &jd, &lon))
        return NULL;
    i = swe_lat_to_lmt(jd, lon, &ret, err);
    if (i < 0)
        return PyErr_Format(pyswe_Error, "swisseph.lat_to_lmt: %s", err);
    return pyswe_result(Py_BuildValue("d", ret), err);
}

/* swisseph.lmt_to_lat */
PyDoc_STRVAR(pyswe_lmt_to_lat__doc__,
"lmt_to_lat($module, /, tjdlmt, geolon)\n"
"--\n"
"\n"
"Convert local mean time (LMT) into local apparent time (LAT).\n"
"\n"
"Local apparent time (true solar time) differs from local mean time by the\n"
"equation of time, see time_equ(). Universal Time is tjdlmt - geolon / 360.\n"
"\n"
"Args:\n"
"    tjdlmt (float): Julian day number in local mean time, e.g. from\n"
"        julday() with a date and time in LMT.\n"
"    geolon (float): geographic longitude in degrees, east positive, west\n"
"        negative.\n"
"\n"
"Returns:\n"
"    swisseph.FloatResult: Julian day number in local apparent time (a\n"
"        float).\n"
"    The attribute serr of the result holds a warning, or \"\" if there is\n"
"    none.\n"
"\n"
"Raises:\n"
"    swisseph.Error: if the position of the Sun cannot be computed, e.g.\n"
"        for a date outside 1200 to 2400 without ephemeris files.\n"
"\n"
"Example:\n"
"    >>> tjdlmt = swe.julday(1750, 6, 21, 12.0)\n"
"    >>> tjdlat = swe.lmt_to_lat(tjdlmt, 8.55)");

static PyObject * pyswe_lmt_to_lat FUNCARGS_KEYWDS
{
    int i;
    double jd, lon, ret;
    char err[256] = {0};
    static char *kwlist[] = {"tjdlmt", "geolon" , NULL};
    if (!PyArg_ParseTupleAndKeywords(args, kwds, "dd", kwlist, &jd, &lon))
        return NULL;
    i = swe_lmt_to_lat(jd, lon, &ret, err);
    if (i < 0)
        return PyErr_Format(pyswe_Error, "swisseph.lmt_to_lat: %s", err);
    return pyswe_result(Py_BuildValue("d", ret), err);
}

/* swisseph.lun_eclipse_how */
PyDoc_STRVAR(pyswe_lun_eclipse_how__doc__,
"lun_eclipse_how($module, /, tjdut, geopos, flags=2)\n"
"--\n"
"\n"
"Calculate the attributes of a lunar eclipse at a given time.\n"
"\n"
"The magnitudes do not depend on the place; geopos is used for the\n"
"position of the Moon in the sky and for the visibility. Side effect:\n"
"geopos becomes the observer position for topocentric calculations, as with\n"
"set_topo().\n"
"\n"
"Args:\n"
"    tjdut (float): time, Julian day UT.\n"
"    geopos (sequence of 3 float): geographic longitude and latitude in\n"
"        degrees (east and north positive) and height above sea level in\n"
"        meters, from -500 to 25000.\n"
"    flags (int): ephemeris flag, SEFLG_SWIEPH or SEFLG_JPLEPH.\n"
"        Default: SEFLG_SWIEPH (2).\n"
"\n"
"Returns:\n"
"    swisseph.Result: the tuple (retflags, attr)\n"
"        retflags (int): SE_ECL_TOTAL, SE_ECL_PARTIAL or SE_ECL_PENUMBRAL;\n"
"            0 if there is no eclipse at tjdut, or if the Moon is below the\n"
"            horizon at geopos.\n"
"        attr (tuple of 20 float):\n"
"            0: umbral magnitude;\n"
"            1: penumbral magnitude;\n"
"            2, 3: unused (0);\n"
"            4: azimuth of the Moon in degrees, measured from the south\n"
"               point to the west;\n"
"            5: true altitude of the Moon above the horizon, degrees;\n"
"            6: apparent altitude of the Moon above the horizon, degrees;\n"
"            7: distance of the Moon from opposition, degrees (0 if there\n"
"               is no eclipse);\n"
"            8: umbral magnitude (= attr[0]);\n"
"            9: saros series number, or -99999999 if not available;\n"
"            10: saros series member number, or -99999999 if not\n"
"                available;\n"
"            11 to 19: unused (0).\n"
"    The attribute serr of the result holds a warning, or \"\" if there is\n"
"    none.\n"
"\n"
"Raises:\n"
"    swisseph.Error: on an error, e.g. a height outside -500 to 25000 m, or\n"
"        if the positions of Sun and Moon cannot be computed.\n"
"    TypeError: if geopos is not a sequence of at least 3 numbers.\n"
"\n"
"Example:\n"
"    >>> retflags, tret = swe.lun_eclipse_when(2460676.5)\n"
"    >>> retflags, attr = swe.lun_eclipse_how(tret[0], (-74.0, 40.7, 10))");

static PyObject * pyswe_lun_eclipse_how FUNCARGS_KEYWDS
{
    double jd, geopos[3];
    double attr[20] = {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0};
    int i, flag = SEFLG_SWIEPH;
    char err[256] = {0};
    PyObject *gp;
    static char *kwlist[] = {"tjdut", "geopos", "flags", NULL};
    if (!PyArg_ParseTupleAndKeywords(args, kwds, "dO|i", kwlist,
                                     &jd, &gp, &flag))
        return NULL;
    /* extract geopos */
    i = py_seq2d(gp, 3, geopos, err);
    if (i > 0)
        return i > 3 ? NULL : PyErr_Format(PyExc_TypeError,
                                "swisseph.lun_eclipse_how: geopos: %s", err);
    /* setting topo params */
    if (flag & SEFLG_TOPOCTR)
        swe_set_topo(geopos[0], geopos[1], geopos[2]);
    i = swe_lun_eclipse_how(jd, flag, geopos, attr, err);
    if (i < 0)
        return PyErr_Format(pyswe_Error, "swisseph.lun_eclipse_how: %s", err);
    return pyswe_result(Py_BuildValue("i(dddddddddddddddddddd)", i,attr[0],attr[1],attr[2],
        attr[3],attr[4],attr[5],attr[6],attr[7],attr[8],attr[9],attr[10],
        attr[11],attr[12],attr[13],attr[14],attr[15],attr[16],attr[17],
        attr[18],attr[19]), err);
}

/* swisseph.lun_eclipse_when */
PyDoc_STRVAR(pyswe_lun_eclipse_when__doc__,
"lun_eclipse_when($module, /, tjdut, flags=2, ecltype=0, backwards=0)\n"
"--\n"
"\n"
"Find the next lunar eclipse.\n"
"\n"
"All times are Universal Time (UT). For eclipses visible from a given\n"
"place, use lun_eclipse_when_loc().\n"
"\n"
"Args:\n"
"    tjdut (float): start time of the search, Julian day UT.\n"
"    flags (int): ephemeris flag, SEFLG_SWIEPH or SEFLG_JPLEPH; other bits\n"
"        are ignored. Default: SEFLG_SWIEPH (2).\n"
"    ecltype (int): eclipse type wanted: SE_ECL_TOTAL, SE_ECL_PARTIAL,\n"
"        SE_ECL_PENUMBRAL or a combination of them, or 0 for any type.\n"
"        Default: 0.\n"
"    backwards (int): 0 to search forward in time, 1 (or True) to search\n"
"        backward. Default: 0.\n"
"\n"
"Returns:\n"
"    swisseph.Result: the tuple (retflags, tret)\n"
"        retflags (int): type of the eclipse found: SE_ECL_TOTAL,\n"
"            SE_ECL_PARTIAL or SE_ECL_PENUMBRAL.\n"
"        tret (tuple of 10 float): times, Julian day UT, or 0 if the event\n"
"            does not occur:\n"
"            0: maximum eclipse;\n"
"            1: unused (0);\n"
"            2: begin of the partial phase;\n"
"            3: end of the partial phase;\n"
"            4: begin of totality;\n"
"            5: end of totality;\n"
"            6: begin of the penumbral phase;\n"
"            7: end of the penumbral phase;\n"
"            8, 9: unused (0).\n"
"    The attribute serr of the result holds a warning, or \"\" if there is\n"
"    none.\n"
"\n"
"Raises:\n"
"    swisseph.Error: on an error, e.g. if the positions of Sun and Moon\n"
"        cannot be computed, or if ecltype asks only for annular eclipses,\n"
"        which do not exist for the Moon.\n"
"\n"
"Example:\n"
"    >>> jd = swe.julday(2025, 1, 1, 0.0)\n"
"    >>> retflags, tret = swe.lun_eclipse_when(jd, ecltype=swe.SE_ECL_TOTAL)");

static PyObject * pyswe_lun_eclipse_when FUNCARGS_KEYWDS
{
    double jd, tret[10] = {0,0,0,0,0,0,0,0,0,0};
    int i, ecltype = 0, backw = 0, flag = SEFLG_SWIEPH;
    char err[256] = {0};
    static char *kwlist[] = {"tjdut", "flags", "ecltype", "backwards", NULL};
    if (!PyArg_ParseTupleAndKeywords(args, kwds, "d|iii", kwlist,
                                     &jd, &flag, &ecltype, &backw))
        return NULL;
    i = swe_lun_eclipse_when(jd, flag, ecltype, tret, backw, err);
    if (i < 0)
        return PyErr_Format(pyswe_Error, "swisseph.lun_eclipse_when: %s", err);
    return pyswe_result(Py_BuildValue("i(dddddddddd)", i,tret[0],tret[1],tret[2],tret[3],
                         tret[4],tret[5],tret[6],tret[7],tret[8],tret[9]), err);
}

/* swisseph.lun_eclipse_when_loc */
PyDoc_STRVAR(pyswe_lun_eclipse_when_loc__doc__,
"lun_eclipse_when_loc($module, /, tjdut, geopos, flags=2, backwards=0)\n"
"--\n"
"\n"
"Find the next lunar eclipse visible from a given place.\n"
"\n"
"Eclipses during which the Moon stays below the horizon at geopos are\n"
"skipped. All times are Universal Time (UT). Side effect: geopos becomes\n"
"the observer position for topocentric calculations, as with set_topo().\n"
"\n"
"Args:\n"
"    tjdut (float): start time of the search, Julian day UT.\n"
"    geopos (sequence of 3 float): geographic longitude and latitude in\n"
"        degrees (east and north positive) and height above sea level in\n"
"        meters, from -500 to 25000.\n"
"    flags (int): ephemeris flag, SEFLG_SWIEPH or SEFLG_JPLEPH.\n"
"        Default: SEFLG_SWIEPH (2).\n"
"    backwards (int): 0 to search forward in time, 1 (or True) to search\n"
"        backward. Default: 0.\n"
"\n"
"Returns:\n"
"    swisseph.Result: the tuple (retflags, tret, attr)\n"
"        retflags (int): type of the eclipse, SE_ECL_TOTAL, SE_ECL_PARTIAL\n"
"            or SE_ECL_PENUMBRAL, and the visible phases: SE_ECL_VISIBLE,\n"
"            SE_ECL_MAX_VISIBLE, SE_ECL_PARTBEG_VISIBLE,\n"
"            SE_ECL_PARTEND_VISIBLE, SE_ECL_TOTBEG_VISIBLE,\n"
"            SE_ECL_TOTEND_VISIBLE, SE_ECL_PENUMBBEG_VISIBLE,\n"
"            SE_ECL_PENUMBEND_VISIBLE.\n"
"        tret (tuple of 10 float): times, Julian day UT, or 0 if the event\n"
"            does not occur or happens while the Moon is below the horizon:\n"
"            0: maximum eclipse; if the Moon rises after or sets before the\n"
"               maximum, the time of moonrise or moonset;\n"
"            1: unused (0);\n"
"            2: begin of the partial phase;\n"
"            3: end of the partial phase;\n"
"            4: begin of totality;\n"
"            5: end of totality;\n"
"            6: begin of the penumbral phase;\n"
"            7: end of the penumbral phase;\n"
"            8: moonrise (of the lower limb), if it occurs during the\n"
"               eclipse;\n"
"            9: moonset (of the lower limb), if it occurs during the\n"
"               eclipse.\n"
"        attr (tuple of 20 float): attributes of the eclipse at time\n"
"            tret[0], as for lun_eclipse_how().\n"
"    The attribute serr of the result holds a warning, or \"\" if there is\n"
"    none.\n"
"\n"
"Raises:\n"
"    swisseph.Error: on an error, e.g. a height outside -500 to 25000 m, or\n"
"        if the positions of Sun and Moon cannot be computed.\n"
"    TypeError: if geopos is not a sequence of at least 3 numbers.\n"
"\n"
"Example:\n"
"    >>> zurich = (8.55, 47.37, 400)\n"
"    >>> retflags, tret, attr = swe.lun_eclipse_when_loc(2460676.5, zurich)");

static PyObject * pyswe_lun_eclipse_when_loc FUNCARGS_KEYWDS
{
    double jd, geopos[3], tret[10] = {0,0,0,0,0,0,0,0,0,0};
    double attr[20] = {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0};
    int i, backw = 0, flag = SEFLG_SWIEPH;
    char err[256] = {0};
    PyObject *gp;
    static char *kwlist[] = {"tjdut", "geopos", "flags", "backwards", NULL};
    if (!PyArg_ParseTupleAndKeywords(args, kwds, "dO|ii", kwlist,
                                     &jd, &gp, &flag, &backw))
        return NULL;
    /* extract geopos */
    i = py_seq2d(gp, 3, geopos, err);
    if (i > 0)
        return i > 3 ? NULL : PyErr_Format(PyExc_TypeError,
                            "swisseph.lun_eclipse_when_loc: geopos: %s", err);
    /* set topo params */
    if (flag & SEFLG_TOPOCTR)
        swe_set_topo(geopos[0], geopos[1], geopos[2]);
    i = swe_lun_eclipse_when_loc(jd, flag, geopos, tret, attr, backw, err);
    if (i < 0)
        return PyErr_Format(pyswe_Error,
                            "swisseph.lun_eclipse_when_loc: %s", err);
    return pyswe_result(Py_BuildValue("i(dddddddddd)(dddddddddddddddddddd)", i,tret[0],
        tret[1],tret[2],tret[3],tret[4],tret[5],tret[6],tret[7],tret[8],tret[9],
        attr[0],attr[1],attr[2],attr[3],attr[4],attr[5],attr[6],attr[7],
        attr[8],attr[9],attr[10],attr[11],attr[12],attr[13],attr[14],attr[15],
        attr[16],attr[17],attr[18],attr[19]), err);
}

/* swisseph.lun_occult_when_glob */
PyDoc_STRVAR(pyswe_lun_occult_when_glob__doc__,
"lun_occult_when_glob($module, /, tjdut, body, flags=2, ecltype=0, backwards=0)\n"
"--\n"
"\n"
"Find the next occultation of a planet or a fixed star by the Moon,\n"
"anywhere on Earth.\n"
"\n"
"With body SE_SUN the function finds solar eclipses, like\n"
"sol_eclipse_when_glob(), but less efficiently. All times are Universal\n"
"Time (UT).\n"
"\n"
"Occultations of some stars are very rare or do not occur at all. Usually\n"
"the function searches until it finds an occultation or reaches the end of\n"
"the ephemeris. To avoid long searches, add SE_ECL_ONE_TRY to backwards:\n"
"then only the next conjunction of the Moon with the body is checked. If\n"
"it is not an occultation, retflags is 0 and tret[0] holds a time near the\n"
"conjunction; continue from tret[0] + 2 (tret[0] - 2 when searching\n"
"backward).\n"
"\n"
"Args:\n"
"    tjdut (float): start time of the search, Julian day UT.\n"
"    body (int or str): planet number, e.g. SE_VENUS, or the name of a\n"
"        fixed star, e.g. \"Regulus\" (see fixstar2_ut()).\n"
"    flags (int): ephemeris flag, SEFLG_SWIEPH or SEFLG_JPLEPH; other bits\n"
"        are ignored. Default: SEFLG_SWIEPH (2).\n"
"    ecltype (int): occultation type wanted, 0 for any type, or a\n"
"        combination of SE_ECL_TOTAL, SE_ECL_PARTIAL, SE_ECL_CENTRAL and\n"
"        SE_ECL_NONCENTRAL (with SE_SUN also SE_ECL_ANNULAR and\n"
"        SE_ECL_ANNULAR_TOTAL), as for sol_eclipse_when_glob().\n"
"        Default: 0.\n"
"    backwards (int): 0 to search forward in time, 1 (or True) to search\n"
"        backward; SE_ECL_ONE_TRY (32768) may be added, e.g.\n"
"        backwards=SE_ECL_ONE_TRY. Default: 0.\n"
"\n"
"Returns:\n"
"    swisseph.Result: the tuple (retflags, tret)\n"
"        retflags (int): type of the occultation found: SE_ECL_TOTAL or\n"
"            SE_ECL_PARTIAL (with SE_SUN also SE_ECL_ANNULAR or\n"
"            SE_ECL_ANNULAR_TOTAL), combined with SE_ECL_CENTRAL or\n"
"            SE_ECL_NONCENTRAL; 0 if none was found with SE_ECL_ONE_TRY.\n"
"        tret (tuple of 10 float): times, Julian day UT, or 0 if the event\n"
"            does not occur:\n"
"            0: maximum occultation;\n"
"            1: when the occultation takes place at local apparent noon;\n"
"            2: begin of the occultation;\n"
"            3: end of the occultation;\n"
"            4: begin of the total phase;\n"
"            5: end of the total phase;\n"
"            6: begin of the center line;\n"
"            7: end of the center line;\n"
"            8, 9: unused (0).\n"
"    The attribute serr of the result holds a warning, or \"\" if there is\n"
"    none.\n"
"\n"
"Raises:\n"
"    swisseph.Error: on an error, e.g. an unknown star, a star that the\n"
"        Moon never occults (ecliptic latitude beyond 7 degrees), an\n"
"        annular type for a body other than the Sun, or if positions cannot\n"
"        be computed.\n"
"    TypeError: if body is neither an int nor a str.\n"
"\n"
"Example:\n"
"    >>> retflags, tret = swe.lun_occult_when_glob(2460676.5, swe.SE_VENUS)\n"
"    >>> retflags, tret = swe.lun_occult_when_glob(2460676.5, \"Regulus\")");

static PyObject * pyswe_lun_occult_when_glob FUNCARGS_KEYWDS
{
    double jd, tret[10] = {0,0,0,0,0,0,0,0,0,0};
    int i, pl, ecltype = 0, backw = 0, flag = SEFLG_SWIEPH;
    char *star, st[(SE_MAX_STNAME*2)+1] = {0}, err[256] = {0};
    PyObject *body;
    static char *kwlist[] = {"tjdut", "body", "flags", "ecltype",
                             "backwards", NULL};
    if (!PyArg_ParseTupleAndKeywords(args, kwds, "dO|iii", kwlist,
                                     &jd, &body, &flag, &ecltype, &backw))
        return NULL;
    /* extract pl/star */
    i = py_obj2plstar(body, &pl, &star);
    if (i > 0) {
        PyErr_SetString(PyExc_TypeError,
                        "swisseph.lun_occult_when_glob: invalid body type");
        return NULL;
    }
    if (star) {
        memset(st, 0, (SE_MAX_STNAME*2)+1);
        strncpy(st, star, SE_MAX_STNAME*2);
    }
    i = swe_lun_occult_when_glob(jd, pl, st, flag, ecltype, tret, backw, err);
    if (i < 0)
        return PyErr_Format(pyswe_Error,
                            "swisseph.lun_occult_when_glob: %s", err);
    return pyswe_result(Py_BuildValue("i(dddddddddd)", i,tret[0],tret[1],tret[2],tret[3],
                         tret[4],tret[5],tret[6],tret[7],tret[8],tret[9]), err);
}

/* swisseph.lun_occult_when_loc */
PyDoc_STRVAR(pyswe_lun_occult_when_loc__doc__,
"lun_occult_when_loc($module, /, tjdut, body, geopos, flags=2, backwards=0)\n"
"--\n"
"\n"
"Find the next occultation of a planet or a fixed star by the Moon that is\n"
"visible from a given place.\n"
"\n"
"An occultation counts as visible if the body is above the horizon during\n"
"a part of it, by day or by night; SE_ECL_OCC_BEG_DAYLIGHT and\n"
"SE_ECL_OCC_END_DAYLIGHT tell whether it begins or ends while the Sun is\n"
"above the horizon. With body SE_SUN the function finds solar eclipses,\n"
"like sol_eclipse_when_loc(), but less efficiently. For SE_ECL_ONE_TRY, see\n"
"lun_occult_when_glob(). All times are Universal Time (UT). Side effect:\n"
"geopos becomes the observer position for topocentric calculations, as with\n"
"set_topo().\n"
"\n"
"Args:\n"
"    tjdut (float): start time of the search, Julian day UT.\n"
"    body (int or str): planet number, e.g. SE_VENUS, or the name of a\n"
"        fixed star, e.g. \"Regulus\" (see fixstar2_ut()).\n"
"    geopos (sequence of 3 float): geographic longitude and latitude in\n"
"        degrees (east and north positive) and height above sea level in\n"
"        meters, from -500 to 25000.\n"
"    flags (int): ephemeris flag, SEFLG_SWIEPH or SEFLG_JPLEPH; other bits\n"
"        are ignored. Default: SEFLG_SWIEPH (2).\n"
"    backwards (int): 0 to search forward in time, 1 (or True) to search\n"
"        backward; SE_ECL_ONE_TRY (32768) may be added. Default: 0.\n"
"\n"
"Returns:\n"
"    swisseph.Result: the tuple (retflags, tret, attr)\n"
"        retflags (int): 0 if none was found with SE_ECL_ONE_TRY; otherwise\n"
"            the local type SE_ECL_TOTAL or SE_ECL_PARTIAL (with SE_SUN also\n"
"            SE_ECL_ANNULAR); SE_ECL_NONCENTRAL if the occultation is not\n"
"            central on Earth at time tret[0]; the visible phases:\n"
"            SE_ECL_VISIBLE, SE_ECL_MAX_VISIBLE, SE_ECL_1ST_VISIBLE,\n"
"            SE_ECL_2ND_VISIBLE, SE_ECL_3RD_VISIBLE, SE_ECL_4TH_VISIBLE;\n"
"            and SE_ECL_OCC_BEG_DAYLIGHT, SE_ECL_OCC_END_DAYLIGHT.\n"
"        tret (tuple of 10 float): times, Julian day UT, or 0 if the event\n"
"            does not occur:\n"
"            0: maximum occultation;\n"
"            1: first contact;\n"
"            2: second contact;\n"
"            3: third contact;\n"
"            4: fourth contact;\n"
"            5: rising of the body (of its lower limb) between first and\n"
"               fourth contact;\n"
"            6: setting of the body (of its lower limb) between first and\n"
"               fourth contact;\n"
"            7 to 9: unused (0).\n"
"            For a fixed star, the first contact equals the second and the\n"
"            fourth equals the third.\n"
"        attr (tuple of 20 float): attributes at time tret[0]:\n"
"            0: fraction of the diameter of the body covered by the Moon\n"
"               (magnitude), more than 1 for a total occultation; 1 for a\n"
"               star;\n"
"            1: ratio of the lunar diameter to that of the body; 0 for a\n"
"               star;\n"
"            2: fraction of the disc of the body covered by the Moon\n"
"               (obscuration); for a total occultation the ratio of the\n"
"               disc areas (more than 1); 1 for a star;\n"
"            3: diameter of the core shadow in km, negative for a total\n"
"               occultation;\n"
"            4: azimuth of the body in degrees, measured from the south\n"
"               point to the west;\n"
"            5: true altitude of the body above the horizon, degrees;\n"
"            6: apparent altitude of the body above the horizon, degrees;\n"
"            7: elongation of the Moon (distance between the centers of\n"
"               Moon and body), degrees;\n"
"            8 to 19: unused (0); with SE_SUN, 8 to 10 as for\n"
"               sol_eclipse_how().\n"
"    The attribute serr of the result holds a warning, or \"\" if there is\n"
"    none.\n"
"\n"
"Raises:\n"
"    swisseph.Error: on an error, e.g. an unknown star, a star that the\n"
"        Moon never occults (ecliptic latitude beyond 7 degrees), a height\n"
"        outside -500 to 25000 m, or if positions cannot be computed.\n"
"    TypeError: if body is neither an int nor a str, or geopos is not a\n"
"        sequence of at least 3 numbers.\n"
"\n"
"Example:\n"
"    >>> zurich = (8.55, 47.37, 400)\n"
"    >>> jd = 2460676.5\n"
"    >>> retflags, tret, attr = swe.lun_occult_when_loc(jd, \"Regulus\", zurich)");

static PyObject * pyswe_lun_occult_when_loc FUNCARGS_KEYWDS
{
    double jd, tret[10] = {0,0,0,0,0,0,0,0,0,0};
    double attr[20] = {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0};
    double geopos[3];
    int i, pl, backw = 0, flag = SEFLG_SWIEPH;
    char *star, st[(SE_MAX_STNAME*2)+1] = {0}, err[256] = {0};
    PyObject *body, *gp;
    static char *kwlist[] = {"tjdut", "body", "geopos", "flags",
                             "backwards", NULL};
    if (!PyArg_ParseTupleAndKeywords(args, kwds, "dOO|ii", kwlist,
                                     &jd, &body, &gp, &flag, &backw))
        return NULL;
    /* extract pl/star */
    i = py_obj2plstar(body, &pl, &star);
    if (i > 0) {
        PyErr_SetString(PyExc_TypeError,
            "swisseph.lun_occult_when_loc: invalid body type");
        return NULL;
    }
    if (star) {
        memset(st, 0, (SE_MAX_STNAME*2)+1);
        strncpy(st, star, SE_MAX_STNAME*2);
    }
    /* extract geopos */
    i = py_seq2d(gp, 3, geopos, err);
    if (i > 0)
        return i > 3 ? NULL : PyErr_Format(PyExc_TypeError,
                            "swisseph.lun_occult_when_loc: geopos: %s", err);
    /* set topo params */
    if (flag & SEFLG_TOPOCTR)
        swe_set_topo(geopos[0], geopos[1], geopos[2]);
    i = swe_lun_occult_when_loc(jd, pl, st, flag, geopos, tret,
                                attr, backw, err);
    if (i < 0)
        return PyErr_Format(pyswe_Error,
                            "swisseph.lun_occult_when_loc: %s", err);
    return pyswe_result(Py_BuildValue("i(dddddddddd)(dddddddddddddddddddd)", i,tret[0],
        tret[1],tret[2],tret[3],tret[4],tret[5],tret[6],tret[7],tret[8],tret[9],
        attr[0],attr[1],attr[2],attr[3],attr[4],attr[5],attr[6],attr[7],attr[8],
        attr[9],attr[10],attr[11],attr[12],attr[13],attr[14],attr[15],attr[16],
        attr[17],attr[18],attr[19]), err);
}

/* swisseph.lun_occult_where */
PyDoc_STRVAR(pyswe_lun_occult_where__doc__,
"lun_occult_where($module, /, tjdut, body, flags=2)\n"
"--\n"
"\n"
"Find the place where an occultation by the Moon is central, or maximal if\n"
"it is not central, at a given time.\n"
"\n"
"This is the place where the occulted body is in the middle of the lunar\n"
"disc or closest to it. Because occultations are visible from a very large\n"
"area, this is not very interesting information. With body SE_SUN the\n"
"function works like sol_eclipse_where(). Side effect: the observer\n"
"position for topocentric calculations (see set_topo()) is changed.\n"
"\n"
"Args:\n"
"    tjdut (float): time, Julian day UT.\n"
"    body (int or str): planet number, e.g. SE_VENUS, or the name of a\n"
"        fixed star, e.g. \"Regulus\" (see fixstar2_ut()).\n"
"    flags (int): ephemeris flag, SEFLG_SWIEPH or SEFLG_JPLEPH; other bits\n"
"        are ignored. Default: SEFLG_SWIEPH (2).\n"
"\n"
"Returns:\n"
"    swisseph.Result: the tuple (retflags, geopos, attr)\n"
"        retflags (int): type of the occultation: SE_ECL_TOTAL or\n"
"            SE_ECL_PARTIAL (with SE_SUN also SE_ECL_ANNULAR), combined\n"
"            with SE_ECL_CENTRAL or SE_ECL_NONCENTRAL; 0 if there is no\n"
"            occultation at tjdut, and then serr holds a message and the\n"
"            other values are not meaningful.\n"
"        geopos (tuple of 10 float): 0: geographic longitude and 1:\n"
"            geographic latitude of the place, in degrees (east and north\n"
"            positive); 2 to 9: unused (0), meant for the limits of umbra\n"
"            and penumbra.\n"
"        attr (tuple of 20 float): attributes at that place (at sea\n"
"            level), as for lun_occult_when_loc().\n"
"    The attribute serr of the result holds a warning, or \"\" if there is\n"
"    none.\n"
"\n"
"Raises:\n"
"    swisseph.Error: on an error, e.g. an unknown star, or if positions\n"
"        cannot be computed.\n"
"    TypeError: if body is neither an int nor a str.\n"
"\n"
"Example:\n"
"    >>> retflags, tret = swe.lun_occult_when_glob(2460676.5, swe.SE_VENUS)\n"
"    >>> retflags, geopos, attr = swe.lun_occult_where(tret[0], swe.SE_VENUS)");

static PyObject * pyswe_lun_occult_where FUNCARGS_KEYWDS
{
    double jd, geopos[10] = {0,0,0,0,0,0,0,0,0,0};
    double attr[20] = {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0};
    int i, pl = 0, flag = SEFLG_SWIEPH;
    char *star = NULL, st[(SE_MAX_STNAME*2)+1] = {0}, err[256] = {0};
    PyObject *body;
    static char *kwlist[] = {"tjdut", "body", "flags", NULL};
    if (!PyArg_ParseTupleAndKeywords(args, kwds, "dO|i", kwlist,
                                     &jd, &body, &flag))
        return NULL;
    /* extract pl/star */
    i = py_obj2plstar(body, &pl, &star);
    if (i > 0) {
        PyErr_SetString(PyExc_TypeError,
                        "swisseph.lun_occult_where: invalid body type");
        return NULL;
    }
    if (star) {
        memset(st, 0, (SE_MAX_STNAME*2)+1);
        strncpy(st, star, SE_MAX_STNAME*2);
    }
    i = swe_lun_occult_where(jd, pl, st, flag, geopos, attr, err);
    if (i < 0)
        return PyErr_Format(pyswe_Error, "swisseph.lun_occult_where: %s", err);
    return pyswe_result(Py_BuildValue("i(dddddddddd)(dddddddddddddddddddd)", i,geopos[0],
        geopos[1],geopos[2],geopos[3],geopos[4],geopos[5],geopos[6],geopos[7],
        geopos[8],geopos[9],attr[0],attr[1],attr[2],attr[3],attr[4],attr[5],
        attr[6],attr[7],attr[8],attr[9],attr[10],attr[11],attr[12],attr[13],
        attr[14],attr[15],attr[16],attr[17],attr[18],attr[19]), err);
}

/* swisseph.mooncross */
PyDoc_STRVAR(pyswe_mooncross__doc__,
"mooncross($module, /, x2cross, tjdet, flags=2)\n"
"--\n"
"\n"
"Find the next time the Moon crosses a given ecliptic longitude, for a\n"
"start time in Terrestrial Time (TT).\n"
"\n"
"mooncross() works like mooncross_ut(), but expects and returns Terrestrial\n"
"Time.\n"
"\n"
"Args:\n"
"    x2cross (float): ecliptic longitude to be crossed, in degrees.\n"
"    tjdet (float): Julian day number, Terrestrial Time, where the search\n"
"        starts.\n"
"    flags (int): bit flags, as for mooncross_ut().\n"
"        Default: SEFLG_SWIEPH (2).\n"
"\n"
"Returns:\n"
"    swisseph.FloatResult: Julian day number (TT) of the crossing.\n"
"    The attribute serr of the result holds a warning, or \"\" if there is\n"
"    none.\n"
"\n"
"Raises:\n"
"    swisseph.Error: if the position of the Moon cannot be computed, e.g.\n"
"        for a date beyond the limits of the ephemeris or with a missing\n"
"        ephemeris file.");

static PyObject * pyswe_mooncross FUNCARGS_KEYWDS
{
    int flags = SEFLG_SWIEPH;
    double x2, jd, res;
    char err[256] = {0};
    static char* kwlist[] = {"x2cross", "tjdet", "flags", NULL};
    if (!PyArg_ParseTupleAndKeywords(args, kwds, "dd|i", kwlist,
                                     &x2, &jd, &flags))
        return NULL;
    if ((res = swe_mooncross(x2, jd, flags, err)) < jd)
        return PyErr_Format(pyswe_Error, "swisseph.mooncross: %s", err);
    return pyswe_result(Py_BuildValue("d", res), err);
}

/* swisseph.mooncross_node */
PyDoc_STRVAR(pyswe_mooncross_node__doc__,
"mooncross_node($module, /, tjdet, flags=2)\n"
"--\n"
"\n"
"Find the next time the Moon crosses the ecliptic (passes its node), for a\n"
"start time in Terrestrial Time (TT).\n"
"\n"
"mooncross_node() works like mooncross_node_ut(), but expects and returns\n"
"Terrestrial Time.\n"
"\n"
"Args:\n"
"    tjdet (float): Julian day number, Terrestrial Time, where the search\n"
"        starts.\n"
"    flags (int): bit flags for the computation of the Moon, as for calc().\n"
"        Default: SEFLG_SWIEPH (2).\n"
"\n"
"Returns:\n"
"    swisseph.Result: the tuple (jd_cross, xlon, xlat), as for\n"
"    mooncross_node_ut(), but jd_cross in Terrestrial Time.\n"
"    The attribute serr of the result holds a warning, or \"\" if there is\n"
"    none.\n"
"\n"
"Raises:\n"
"    swisseph.Error: if the position of the Moon cannot be computed, e.g.\n"
"        for a date beyond the limits of the ephemeris or with a missing\n"
"        ephemeris file.");

static PyObject * pyswe_mooncross_node FUNCARGS_KEYWDS
{
    int flags = SEFLG_SWIEPH;
    double jd, xlon, xlat, res;
    char err[256] = {0};
    static char* kwlist[] = {"tjdet", "flags", NULL};
    if (!PyArg_ParseTupleAndKeywords(args, kwds, "d|i", kwlist, &jd, &flags))
        return NULL;
    if ((res = swe_mooncross_node(jd, flags, &xlon, &xlat, err)) < jd)
        return PyErr_Format(pyswe_Error, "swisseph.mooncross_node: %s", err);
    return pyswe_result(Py_BuildValue("ddd", res, xlon, xlat), err);
}

/* swisseph.mooncross_node_ut */
PyDoc_STRVAR(pyswe_mooncross_node_ut__doc__,
"mooncross_node_ut($module, /, tjdut, flags=2)\n"
"--\n"
"\n"
"Find the next time the Moon crosses the ecliptic (passes its node), for a\n"
"start time in Universal Time (UT).\n"
"\n"
"The crossing found is the next one after tjdut, at the ascending or at the\n"
"descending node of the Moon. At the returned time the latitude of the Moon\n"
"is closer than 0.001 arcsec to 0.\n"
"\n"
"If tjdut is the time of a crossing (e.g. the result of an earlier search),\n"
"that crossing can be returned again; to find the next one, start the next\n"
"search a day later.\n"
"\n"
"Args:\n"
"    tjdut (float): Julian day number, Universal Time, where the search\n"
"        starts.\n"
"    flags (int): bit flags for the computation of the Moon, as for\n"
"        calc_ut(). Default: SEFLG_SWIEPH (2).\n"
"\n"
"Returns:\n"
"    swisseph.Result: the tuple (jd_cross, xlon, xlat)\n"
"        jd_cross (float): Julian day number (UT) of the crossing;\n"
"        xlon (float): ecliptic longitude of the Moon at the crossing, in\n"
"            degrees;\n"
"        xlat (float): ecliptic latitude of the Moon at the crossing, in\n"
"            degrees, very close to 0.\n"
"    The attribute serr of the result holds a warning, or \"\" if there is\n"
"    none.\n"
"\n"
"Raises:\n"
"    swisseph.Error: if the position of the Moon cannot be computed, e.g.\n"
"        for a date beyond the limits of the ephemeris or with a missing\n"
"        ephemeris file.\n"
"\n"
"Example:\n"
"    >>> jd_cross, xlon, xlat = swe.mooncross_node_ut(2461000.5)");

static PyObject * pyswe_mooncross_node_ut FUNCARGS_KEYWDS
{
    int flags = SEFLG_SWIEPH;
    double jd, xlon, xlat, res;
    char err[256] = {0};
    static char* kwlist[] = {"tjdut", "flags", NULL};
    if (!PyArg_ParseTupleAndKeywords(args, kwds, "d|i", kwlist, &jd, &flags))
        return NULL;
    if ((res = swe_mooncross_node_ut(jd, flags, &xlon, &xlat, err)) < jd)
        return PyErr_Format(pyswe_Error, "swisseph.mooncross_node_ut: %s", err);
    return pyswe_result(Py_BuildValue("ddd", res, xlon, xlat), err);
}

/* swisseph.mooncross_ut */
PyDoc_STRVAR(pyswe_mooncross_ut__doc__,
"mooncross_ut($module, /, x2cross, tjdut, flags=2)\n"
"--\n"
"\n"
"Find the next time the Moon crosses a given ecliptic longitude, for a\n"
"start time in Universal Time (UT).\n"
"\n"
"The search goes forward in time from tjdut. At the returned time the Moon\n"
"is closer than 0.001 arcsec to x2cross.\n"
"\n"
"If tjdut is the time of a crossing (e.g. the result of an earlier search),\n"
"that crossing can be returned again; to find the next one, start the next\n"
"search a day later.\n"
"\n"
"Args:\n"
"    x2cross (float): ecliptic longitude to be crossed, in degrees.\n"
"    tjdut (float): Julian day number, Universal Time, where the search\n"
"        starts.\n"
"    flags (int): bit flags for the computation of the Moon, as for\n"
"        calc_ut(). Useful are SEFLG_TRUEPOS, SEFLG_NONUT, SEFLG_SIDEREAL\n"
"        (sidereal longitude, with the ayanamsa set by set_sid_mode()) and\n"
"        SEFLG_EQUATORIAL (x2cross is then a right ascension, a point on\n"
"        the equator). Default: SEFLG_SWIEPH (2).\n"
"\n"
"Returns:\n"
"    swisseph.FloatResult: Julian day number (UT) of the crossing.\n"
"    The attribute serr of the result holds a warning, or \"\" if there is\n"
"    none.\n"
"\n"
"Raises:\n"
"    swisseph.Error: if the position of the Moon cannot be computed, e.g.\n"
"        for a date beyond the limits of the ephemeris or with a missing\n"
"        ephemeris file.\n"
"\n"
"Example:\n"
"    >>> jd = swe.mooncross_ut(0.0, 2461000.5)");

static PyObject * pyswe_mooncross_ut FUNCARGS_KEYWDS
{
    int flags = SEFLG_SWIEPH;
    double x2, jd, res;
    char err[256] = {0};
    static char* kwlist[] = {"x2cross", "tjdut", "flags", NULL};
    if (!PyArg_ParseTupleAndKeywords(args, kwds, "dd|i", kwlist,
                                     &x2, &jd, &flags))
        return NULL;
    if ((res = swe_mooncross_ut(x2, jd, flags, err)) < jd)
        return PyErr_Format(pyswe_Error, "swisseph.mooncross_ut: %s", err);
    return pyswe_result(Py_BuildValue("d", res), err);
}

/* swisseph.nod_aps */
PyDoc_STRVAR(pyswe_nod_aps__doc__,
"nod_aps($module, /, tjdet, planet, method=1, flags=258)\n"
"--\n"
"\n"
"Calculate the nodes and apsides (perihelion, aphelion) of a planet or\n"
"asteroid, for a time in Terrestrial Time (TT).\n"
"\n"
"nod_aps() works like nod_aps_ut(), but expects Terrestrial Time.\n"
"\n"
"Args:\n"
"    tjdet (float): Julian day number, Terrestrial Time.\n"
"    planet (int): body number, as for nod_aps_ut().\n"
"    method (int): kind of nodes and apsides, as for nod_aps_ut(), e.g.\n"
"        SE_NODBIT_OSCU. Default: SE_NODBIT_MEAN (1).\n"
"    flags (int): bit flags for the kind of computation, as for calc().\n"
"        Default: SEFLG_SWIEPH | SEFLG_SPEED (258).\n"
"\n"
"Returns:\n"
"    swisseph.Result: the tuple (xnasc, xndsc, xperi, xaphe), as for\n"
"    nod_aps_ut().\n"
"    The attribute serr of the result holds a warning, or \"\" if there is\n"
"    none.\n"
"\n"
"Raises:\n"
"    swisseph.Error: as for nod_aps_ut().");

static PyObject * pyswe_nod_aps FUNCARGS_KEYWDS
{
    char err[256] = {0};
    double jd, xasc[6] = {0}, xdsc[6] = {0}, xper[6] = {0}, xaph[6] = {0};
    int ret, planet, method = SE_NODBIT_MEAN, flags = SEFLG_SWIEPH|SEFLG_SPEED;
    static char *kwlist[] = {"tjdet", "planet", "method", "flags", NULL};
    if (!PyArg_ParseTupleAndKeywords(args, kwds, "di|ii", kwlist,
                                     &jd, &planet, &method, &flags))
        return NULL;
    ret = swe_nod_aps(jd, planet, flags, method, xasc, xdsc, xper, xaph, err);
    if (ret < 0)
        return PyErr_Format(pyswe_Error, "swisseph.nod_aps: %s", err);
    return pyswe_result(Py_BuildValue("(dddddd)(dddddd)(dddddd)(dddddd)", xasc[0],xasc[1],
        xasc[2],xasc[3],xasc[4],xasc[5],xdsc[0],xdsc[1],xdsc[2],xdsc[3],xdsc[4],
        xdsc[5],xper[0],xper[1],xper[2],xper[3],xper[4],xper[5],xaph[0],xaph[1],
        xaph[2],xaph[3],xaph[4],xaph[5]), err);
}

/* swisseph.nod_aps_ut */
PyDoc_STRVAR(pyswe_nod_aps_ut__doc__,
"nod_aps_ut($module, /, tjdut, planet, method=1, flags=258)\n"
"--\n"
"\n"
"Calculate the nodes and apsides (perihelion, aphelion) of a planet or\n"
"asteroid, for a time in Universal Time (UT).\n"
"\n"
"The positions are computed like the positions of calc_ut(), i.e.\n"
"geocentric unless flags contains SEFLG_HELCTR. With SEFLG_J2000 the nodes\n"
"are those on the ecliptic of date, given in J2000 coordinates (their\n"
"latitude is not 0); for the nodes on the J2000 ecliptic use\n"
"get_orbital_elements().\n"
"\n"
"Note that method comes before flags, unlike in the C function.\n"
"\n"
"Args:\n"
"    tjdut (float): Julian day number, Universal Time.\n"
"    planet (int): body number, e.g. SE_MOON, SE_MARS, SE_PLUTO, or\n"
"        SE_AST_OFFSET + the number of an asteroid. Not possible for the\n"
"        lunar nodes and apogees (SE_MEAN_NODE to SE_OSCU_APOG, SE_INTP_APOG,\n"
"        SE_INTP_PERG) and for fictitious bodies.\n"
"    method (int): the kind of nodes and apsides:\n"
"        SE_NODBIT_MEAN (1): mean nodes and apsides for the Moon and the\n"
"            planets Mercury to Neptune, osculating ones for Pluto and the\n"
"            asteroids (0 has the same effect);\n"
"        SE_NODBIT_OSCU (2): osculating nodes and apsides for all bodies;\n"
"        SE_NODBIT_OSCU_BAR (4): osculating nodes and apsides for all\n"
"            bodies; for the planets beyond Jupiter they are computed from\n"
"            barycentric positions and speeds. Combined with\n"
"            SE_NODBIT_MEAN, mean values are given for Mercury to Neptune;\n"
"        SE_NODBIT_FOPOINT (256): can be added to any of these; the second\n"
"            focal point of the orbital ellipse is returned instead of the\n"
"            aphelion.\n"
"        Default: SE_NODBIT_MEAN (1).\n"
"    flags (int): bit flags for the kind of computation, as for calc_ut(),\n"
"        e.g. SEFLG_SWIEPH, SEFLG_SPEED, SEFLG_HELCTR, SEFLG_TOPOCTR,\n"
"        SEFLG_EQUATORIAL, SEFLG_J2000, SEFLG_RADIANS.\n"
"        Default: SEFLG_SWIEPH | SEFLG_SPEED (258).\n"
"\n"
"Returns:\n"
"    swisseph.Result: the tuple (xnasc, xndsc, xperi, xaphe), each a tuple\n"
"    of 6 float as in calc_ut(): longitude, latitude, distance in AU, and\n"
"    their speeds (0 without SEFLG_SPEED).\n"
"        xnasc: ascending node;\n"
"        xndsc: descending node;\n"
"        xperi: perihelion (perigee for the Moon);\n"
"        xaphe: aphelion (apogee for the Moon), or the second focal point\n"
"            with SE_NODBIT_FOPOINT.\n"
"    The attribute serr of the result holds a warning, or \"\" if there is\n"
"    none.\n"
"\n"
"Raises:\n"
"    swisseph.Error: on a fatal error, e.g. for a lunar node or apogee\n"
"        SE_MEAN_NODE to SE_OSCU_APOG, a negative body number or a\n"
"        fictitious body, for a date beyond the limits of the ephemeris, or\n"
"        with a missing ephemeris file.\n"
"\n"
"Example:\n"
"    >>> xnasc, xndsc, xperi, xaphe = swe.nod_aps_ut(2461000.5, swe.SE_MARS)\n"
"    >>> node_longitude = xnasc[0]");

static PyObject * pyswe_nod_aps_ut FUNCARGS_KEYWDS
{
    char err[256] = {0};
    double jd, xasc[6] = {0}, xdsc[6] = {0}, xper[6] = {0}, xaph[6] = {0};
    int ret, planet, method = SE_NODBIT_MEAN, flags = SEFLG_SWIEPH|SEFLG_SPEED;
    static char *kwlist[] = {"tjdut", "planet", "method", "flags", NULL};
    if (!PyArg_ParseTupleAndKeywords(args, kwds, "di|ii", kwlist,
                                     &jd, &planet, &method, &flags))
        return NULL;
    ret = swe_nod_aps_ut(jd, planet, flags, method, xasc, xdsc, xper, xaph, err);
    if (ret < 0)
        return PyErr_Format(pyswe_Error, "swisseph.nod_aps_ut: %s", err);
    return pyswe_result(Py_BuildValue("(dddddd)(dddddd)(dddddd)(dddddd)", xasc[0],xasc[1],
        xasc[2],xasc[3],xasc[4],xasc[5],xdsc[0],xdsc[1],xdsc[2],xdsc[3],xdsc[4],
        xdsc[5],xper[0],xper[1],xper[2],xper[3],xper[4],xper[5],xaph[0],xaph[1],
        xaph[2],xaph[3],xaph[4],xaph[5]), err);
}

/* swisseph.orbit_max_min_true_distance */
PyDoc_STRVAR(pyswe_orbit_max_min_true_distance__doc__,
"orbit_max_min_true_distance($module, /, tjdet, planet, flags)\n"
"--\n"
"\n"
"Calculate the maximum possible distance, the minimum possible distance and\n"
"the current distance of a planet, the Earth-Moon barycenter or an\n"
"asteroid.\n"
"\n"
"The calculation is geocentric by default, heliocentric with SEFLG_HELCTR.\n"
"Heliocentric values are based on the momentary Kepler ellipse (osculating\n"
"orbit) of the body. Geocentric values are based on the Kepler ellipses of\n"
"the body and of the Earth-Moon barycenter; this calculation is rather\n"
"expensive. For SE_SUN the values are those of the distance between the Sun\n"
"and the Earth-Moon barycenter, for SE_MOON those of the geocentric orbit\n"
"of the Moon.\n"
"\n"
"Args:\n"
"    tjdet (float): Julian day number, Terrestrial Time.\n"
"    planet (int): body number, e.g. SE_MARS, SE_SUN, SE_MOON, or\n"
"        SE_AST_OFFSET + the number of an asteroid.\n"
"    flags (int): an ephemeris flag (SEFLG_SWIEPH or SEFLG_JPLEPH), plus\n"
"        SEFLG_HELCTR for heliocentric distances.\n"
"\n"
"Returns:\n"
"    swisseph.Result: the tuple (dmax, dmin, dtrue), in AU\n"
"        dmax (float): maximum distance;\n"
"        dmin (float): minimum distance;\n"
"        dtrue (float): current distance, computed from the same Kepler\n"
"            ellipses (it can differ slightly from the distance given by\n"
"            calc()).\n"
"    The attribute serr of the result holds a warning, or \"\" if there is\n"
"    none.\n"
"\n"
"Raises:\n"
"    swisseph.Error: for a body without orbital elements (see\n"
"        get_orbital_elements()), or if a position cannot be computed.\n"
"\n"
"Example:\n"
"    >>> dmax, dmin, dtrue = swe.orbit_max_min_true_distance(\n"
"    ...     2461000.5, swe.SE_MARS, swe.SEFLG_SWIEPH)");

static PyObject * pyswe_orbit_max_min_true_distance FUNCARGS_KEYWDS
{
    int pl, flg, i;
    double jd, dmax, dmin, dtrue;
    char err[256] = {0};
    static char *kwlist[] = {"tjdet", "planet", "flags", NULL};
    if (!PyArg_ParseTupleAndKeywords(args, kwds, "dii", kwlist,
                                     &jd, &pl, &flg))
        return NULL;
    i = swe_orbit_max_min_true_distance(jd, pl, flg, &dmax, &dmin, &dtrue, err);
    if (i == 0)
        return pyswe_result(Py_BuildValue("ddd", dmax, dmin, dtrue), err);
    return PyErr_Format(pyswe_Error,
                        "swisseph.orbit_max_min_true_distance: %s", err);
}

/* swisseph.pheno */
PyDoc_STRVAR(pyswe_pheno__doc__,
"pheno($module, /, tjdet, planet, flags=2)\n"
"--\n"
"\n"
"Calculate phase angle, phase, elongation, apparent diameter and apparent\n"
"magnitude of a planet, for a time in Terrestrial Time (TT).\n"
"\n"
"pheno() works like pheno_ut(), but expects Terrestrial Time, where\n"
"tjdet = tjdut + deltat(tjdut).\n"
"\n"
"Args:\n"
"    tjdet (float): Julian day number, Terrestrial Time.\n"
"    planet (int): body number, e.g. SE_VENUS, SE_MOON, or SE_AST_OFFSET +\n"
"        the number of an asteroid.\n"
"    flags (int): bit flags, as for pheno_ut(). Default: SEFLG_SWIEPH (2).\n"
"\n"
"Returns:\n"
"    swisseph.Result: the tuple attr of 20 float, as for pheno_ut().\n"
"    The attribute serr of the result holds a warning, or \"\" if there is\n"
"    none.\n"
"\n"
"Raises:\n"
"    swisseph.Error: on an error, e.g. an illegal body number or a missing\n"
"        ephemeris file.\n"
"\n"
"Example:\n"
"    >>> attr = swe.pheno(2460676.5, swe.SE_MARS)");

static PyObject * pyswe_pheno FUNCARGS_KEYWDS
{
    double jd, attr[20] = {0};
    int i, pl, flag = SEFLG_SWIEPH;
    char err[256] = {0};
    static char *kwlist[] = {"tjdet", "planet", "flags", NULL};
    if (!PyArg_ParseTupleAndKeywords(args, kwds, "di|i", kwlist,
                                     &jd, &pl, &flag))
        return NULL;
    i = swe_pheno(jd, pl, flag, attr, err);
    if (i < 0)
        return PyErr_Format(pyswe_Error, "swisseph.pheno: %s", err);
    return pyswe_result(Py_BuildValue("dddddddddddddddddddd", attr[0],attr[1],attr[2],
        attr[3],attr[4],attr[5],attr[6],attr[7],attr[8],attr[9],attr[10],
        attr[11],attr[12],attr[13],attr[14],attr[15],attr[16],attr[17],
        attr[18],attr[19]), err);
}

/* swisseph.pheno_ut */
PyDoc_STRVAR(pyswe_pheno_ut__doc__,
"pheno_ut($module, /, tjdut, planet, flags=2)\n"
"--\n"
"\n"
"Calculate phase angle, phase, elongation, apparent diameter and apparent\n"
"magnitude of a planet, for a time in Universal Time (UT).\n"
"\n"
"This works for the Sun, the Moon, the planets and asteroids. The lunar\n"
"magnitude is quite a complicated thing, whereas the algorithm is very\n"
"simple: the phase of the Moon and its distances from Earth and Sun are\n"
"considered, but no other factors.\n"
"\n"
"Args:\n"
"    tjdut (float): Julian day number, Universal Time.\n"
"    planet (int): body number, e.g. SE_VENUS, SE_MOON, or SE_AST_OFFSET +\n"
"        the number of an asteroid.\n"
"    flags (int): ephemeris flag (SEFLG_SWIEPH or SEFLG_JPLEPH), optionally\n"
"        combined with SEFLG_TRUEPOS, SEFLG_J2000, SEFLG_NONUT,\n"
"        SEFLG_NOGDEFL, SEFLG_NOABERR or SEFLG_TOPOCTR (observer position\n"
"        from set_topo()); other bits, also SEFLG_HELCTR, are ignored.\n"
"        Default: SEFLG_SWIEPH (2).\n"
"\n"
"Returns:\n"
"    swisseph.Result: the tuple attr of 20 float:\n"
"        0: phase angle (angle Earth-planet-Sun), degrees;\n"
"        1: phase (illuminated fraction of the disc);\n"
"        2: elongation of the planet, degrees;\n"
"        3: apparent diameter of the disc, degrees;\n"
"        4: apparent magnitude;\n"
"        5: horizontal parallax of the Moon, degrees (topocentric with\n"
"           SEFLG_TOPOCTR); 0 for other bodies;\n"
"        6 to 19: unused (0).\n"
"        For the Sun, elements 0 to 2 are 0.\n"
"    The attribute serr of the result holds a warning, or \"\" if there is\n"
"    none.\n"
"\n"
"Raises:\n"
"    swisseph.Error: on an error, e.g. an illegal body number or a missing\n"
"        ephemeris file.\n"
"\n"
"Example:\n"
"    >>> attr = swe.pheno_ut(2460676.5, swe.SE_VENUS)\n"
"    >>> phase, magnitude = attr[1], attr[4]");

static PyObject * pyswe_pheno_ut FUNCARGS_KEYWDS
{
    double jd, attr[20] = {0};
    int i, pl, flag = SEFLG_SWIEPH;
    char err[256] = {0};
    static char *kwlist[] = {"tjdut", "planet", "flags", NULL};
    if (!PyArg_ParseTupleAndKeywords(args, kwds, "di|i", kwlist,
                                     &jd, &pl, &flag))
        return NULL;
    i = swe_pheno_ut(jd, pl, flag, attr, err);
    if (i < 0)
        return PyErr_Format(pyswe_Error, "swisseph.pheno_ut: %s", err);
    return pyswe_result(Py_BuildValue("dddddddddddddddddddd", attr[0],attr[1],attr[2],
        attr[3],attr[4],attr[5],attr[6],attr[7],attr[8],attr[9],attr[10],
        attr[11],attr[12],attr[13],attr[14],attr[15],attr[16],attr[17],
        attr[18],attr[19]), err);
}

/* swisseph.rad_midp */
PyDoc_STRVAR(pyswe_rad_midp__doc__,
"rad_midp($module, /, x, y)\n"
"--\n"
"\n"
"Calculate the midpoint of two angles in radians.\n"
"\n"
"The midpoint lies on the shorter arc between x and y. If the two angles\n"
"are exactly pi apart, the result is y - pi/2 (normalized), as with\n"
"deg_midp().\n"
"\n"
"Args:\n"
"    x (float): first angle, in radians.\n"
"    y (float): second angle, in radians.\n"
"\n"
"Returns:\n"
"    float: the midpoint in radians, in the range 0 <= midpoint < 2*pi.");

static PyObject * pyswe_rad_midp FUNCARGS_KEYWDS
{
    double x, y;
    static char *kwlist[] = {"x", "y", NULL};
    if (!PyArg_ParseTupleAndKeywords(args, kwds, "dd", kwlist, &x, &y))
        return NULL;
    return Py_BuildValue("d", swe_rad_midp(x, y));
}

/* swisseph.radnorm */
PyDoc_STRVAR(pyswe_radnorm__doc__,
"radnorm($module, /, x)\n"
"--\n"
"\n"
"Normalize an angle in radians to the range 0 <= x < 2*pi.\n"
"\n"
"Args:\n"
"    x (float): angle in radians.\n"
"\n"
"Returns:\n"
"    float: the angle modulo 2*pi, from 0 (included) to 2*pi (excluded).");

static PyObject * pyswe_radnorm FUNCARGS_KEYWDS
{
    double x;
    static char *kwlist[] = {"x", NULL};
    if (!PyArg_ParseTupleAndKeywords(args, kwds, "d", kwlist, &x))
        return NULL;
    return Py_BuildValue("d", swe_radnorm(x));
}

/* swisseph.refrac */
PyDoc_STRVAR(pyswe_refrac__doc__,
"refrac($module, /, alt, atpress, attemp, flag)\n"
"--\n"
"\n"
"Convert a true altitude into an apparent altitude, or vice versa.\n"
"\n"
"The refraction depends on the atmospheric pressure and temperature at the\n"
"place of the observer. This function does not handle negative apparent\n"
"altitudes: if the converted altitude would be 0 or negative, the input\n"
"value is returned. For observers above sea level, where bodies can be\n"
"visible below the geometric horizon, use refrac_extended().\n"
"\n"
"Args:\n"
"    alt (float): altitude above the horizon in degrees, true or apparent\n"
"        according to flag.\n"
"    atpress (float): atmospheric pressure in mbar (hPa); 0 means no\n"
"        refraction.\n"
"    attemp (float): atmospheric temperature in degrees Celsius.\n"
"    flag (int): SE_TRUE_TO_APP (0) to convert a true altitude into an\n"
"        apparent one, SE_APP_TO_TRUE (1) for the reverse.\n"
"\n"
"Returns:\n"
"    float: the converted altitude in degrees.\n"
"\n"
"Example:\n"
"    >>> app_alt = swe.refrac(0.5, 1013.25, 15, swe.SE_TRUE_TO_APP)");

static PyObject * pyswe_refrac FUNCARGS_KEYWDS
{
    double alt, press, temp;
    int flag;
    static char *kwlist[] = {"alt", "atpress", "attemp", "flag", NULL};
    if (!PyArg_ParseTupleAndKeywords(args, kwds, "dddi", kwlist, &alt,
                                     &press, &temp, &flag))
        return NULL;
    return Py_BuildValue("d", swe_refrac(alt, press, temp, flag));
}

/* swisseph.refrac_extended */
PyDoc_STRVAR(pyswe_refrac_extended__doc__,
"refrac_extended($module, /, alt, geoalt, atpress, attemp, lapserate, flag)\n"
"--\n"
"\n"
"Convert a true altitude into an apparent altitude, or vice versa, also for\n"
"observers above sea level.\n"
"\n"
"Unlike refrac(), this function handles negative apparent altitudes. For an\n"
"observer above sea level, the ideal horizon (as seen e.g. from an airplane\n"
"over the ocean with a clear sky) is lower than the geometric horizon by\n"
"the dip of the horizon, and bodies are visible down to it.\n"
"\n"
"Args:\n"
"    alt (float): altitude of the body above the geometric horizon (the\n"
"        plane perpendicular to gravity) in degrees, true or apparent\n"
"        according to flag.\n"
"    geoalt (float): height of the observer above sea level in meters.\n"
"    atpress (float): atmospheric pressure in mbar (hPa).\n"
"    attemp (float): atmospheric temperature in degrees Celsius.\n"
"    lapserate (float): lapse rate of the atmosphere, dT/dh in K/m, e.g.\n"
"        0.0065 (see set_lapse_rate()).\n"
"    flag (int): SE_TRUE_TO_APP (0) to convert a true altitude into an\n"
"        apparent one, SE_APP_TO_TRUE (1) for the reverse.\n"
"\n"
"Returns:\n"
"    tuple: (alt2, dret)\n"
"        alt2 (float): the converted altitude in degrees; the input value\n"
"            if the body is below the ideal horizon.\n"
"        dret (tuple of 4 float), in degrees:\n"
"            0: true altitude, or the input value if not possible;\n"
"            1: apparent altitude, or the input value if not possible;\n"
"            2: refraction;\n"
"            3: dip of the horizon (0 or negative).\n"
"            The body is above the horizon if dret[0] and dret[1] differ.\n"
"\n"
"Example:\n"
"    >>> alt2, dret = swe.refrac_extended(-0.5, 1000, 1013.25, 10, 0.0065,\n"
"    ...                                  swe.SE_TRUE_TO_APP)");

static PyObject * pyswe_refrac_extended FUNCARGS_KEYWDS
{
    double alt, geoalt, lapserate, ret, dret[4] = {0}, press, temp;
    int flag;
    static char *kwlist[] = {"alt", "geoalt", "atpress", "attemp", "lapserate",
                             "flag", NULL};
    if (!PyArg_ParseTupleAndKeywords(args, kwds, "dddddi", kwlist,
                    &alt, &geoalt, &press, &temp, &lapserate, &flag))
        return NULL;
    ret = swe_refrac_extended(alt, geoalt, press, temp, lapserate, flag, dret);
    return Py_BuildValue("d(dddd)", ret, dret[0], dret[1], dret[2], dret[3]);
}

/* swisseph.revjul */
PyDoc_STRVAR(pyswe_revjul__doc__,
"revjul($module, /, jd, cal=1)\n"
"--\n"
"\n"
"Convert a Julian day number into a calendar date and time.\n"
"\n"
"revjul() is the reverse of julday(). Years before 1 CE use astronomical\n"
"numbering: year 0 is 1 BCE, year -1 is 2 BCE, etc.\n"
"\n"
"Args:\n"
"    jd (float): Julian day number.\n"
"    cal (int): calendar of the result, SE_GREG_CAL (1) for the Gregorian\n"
"        or SE_JUL_CAL (0) for the Julian calendar. Default: SE_GREG_CAL\n"
"        (1).\n"
"\n"
"Returns:\n"
"    tuple: (year, month, day, hour)\n"
"        year (int): year;\n"
"        month (int): month, 1 to 12;\n"
"        day (int): day of the month;\n"
"        hour (float): time of day in hours, decimal with fraction, 0 to\n"
"            below 24.\n"
"\n"
"Raises:\n"
"    ValueError: if cal is not SE_GREG_CAL or SE_JUL_CAL.\n"
"\n"
"Example:\n"
"    >>> swe.revjul(2415020.5)\n"
"    (1900, 1, 1, 0.0)\n"
"    >>> year, month, day, hour = swe.revjul(2451545.0, swe.SE_JUL_CAL)");

static PyObject * pyswe_revjul FUNCARGS_KEYWDS
{
    int year, month, day, cal = SE_GREG_CAL;
    double hour, jd;
    static char *kwlist[] = {"jd", "cal", NULL};
    if (!PyArg_ParseTupleAndKeywords(args, kwds, "d|i", kwlist, &jd, &cal))
        return NULL;
    if (cal != SE_GREG_CAL && cal != SE_JUL_CAL)
        return PyErr_Format(PyExc_ValueError,
                            "swisseph.revjul: invalid calendar (%d)", cal);
    swe_revjul(jd, cal, &year, &month, &day, &hour);
    return Py_BuildValue("iiid", year, month, day, hour);
}

/* swisseph.rise_trans */
PyDoc_STRVAR(pyswe_rise_trans__doc__,
"rise_trans($module, /, tjdut, body, rsmi, geopos, atpress=0.0, attemp=0.0,\n"
"           flags=2)\n"
"--\n"
"\n"
"Calculate the time of the next rising, setting or meridian transit of a\n"
"planet or a fixed star.\n"
"\n"
"A rising is returned if at tjdut the body is below the horizon and rises\n"
"before its next culmination, or if it is above the horizon and rises\n"
"between its next lower and upper culminations; likewise for settings.\n"
"For a body with changing declination, the culmination is not exactly the\n"
"meridian transit.\n"
"\n"
"By default, the rising or setting of the upper limb of the disc is\n"
"computed, with refraction, as in astronomical almanacs. Hindu astrology\n"
"uses the center of the disc, without refraction, and the geocentric\n"
"position without ecliptic latitude: add SE_BIT_HINDU_RISING to rsmi.\n"
"Side effect: unless SE_BIT_GEOCTR_NO_ECL_LAT is set in rsmi, geopos\n"
"becomes the observer position for topocentric calculations, as with\n"
"set_topo().\n"
"\n"
"Args:\n"
"    tjdut (float): start time of the search, Julian day UT.\n"
"    body (int or str): planet number, e.g. SE_SUN, or the name of a fixed\n"
"        star, e.g. \"Sirius\" (see fixstar2_ut()).\n"
"    rsmi (int): the event wanted: SE_CALC_RISE, SE_CALC_SET,\n"
"        SE_CALC_MTRANSIT (upper meridian transit, southern for northern\n"
"        geographic latitudes) or SE_CALC_ITRANSIT (lower meridian transit,\n"
"        below the horizon); 0 means SE_CALC_RISE. These bits may be added\n"
"        for risings and settings:\n"
"        SE_BIT_DISC_CENTER: rising or setting of the center of the disc;\n"
"        SE_BIT_DISC_BOTTOM: rising or setting of the lower limb;\n"
"        SE_BIT_NO_REFRACTION: ignore refraction;\n"
"        SE_BIT_FIXED_DISC_SIZE: ignore the effect of the distance on the\n"
"            size of the disc (Sun and Moon);\n"
"        SE_BIT_GEOCTR_NO_ECL_LAT (128): use the geocentric (not\n"
"            topocentric) position of the body and ignore its ecliptic\n"
"            latitude;\n"
"        SE_BIT_ASTROLOGICAL_RISING (768): SE_BIT_DISC_CENTER |\n"
"            SE_BIT_NO_REFRACTION;\n"
"        SE_BIT_HINDU_RISING (896): SE_BIT_DISC_CENTER |\n"
"            SE_BIT_NO_REFRACTION | SE_BIT_GEOCTR_NO_ECL_LAT, risings as in\n"
"            Hindu astrology;\n"
"        SE_BIT_CIVIL_TWILIGHT, SE_BIT_NAUTIC_TWILIGHT,\n"
"            SE_BIT_ASTRO_TWILIGHT: with body SE_SUN, begin (SE_CALC_RISE)\n"
"            or end (SE_CALC_SET) of civil, nautical or astronomical\n"
"            twilight, when the center of the Sun is 6, 12 or 18 degrees\n"
"            below the horizon.\n"
"    geopos (sequence of 3 float): geographic longitude and latitude in\n"
"        degrees (east and north positive) and height above sea level in\n"
"        meters.\n"
"    atpress (float): atmospheric pressure in mbar (hPa); 0 means: estimate\n"
"        it from the height geopos[2] (1013.25 at sea level). Default: 0.0.\n"
"    attemp (float): atmospheric temperature in degrees Celsius.\n"
"        Default: 0.0.\n"
"    flags (int): ephemeris flag, SEFLG_SWIEPH or SEFLG_JPLEPH.\n"
"        Default: SEFLG_SWIEPH (2).\n"
"\n"
"Returns:\n"
"    swisseph.Result: the tuple (res, tret)\n"
"        res (int): 0 if the event was found; -2 if a rising or setting was\n"
"            not found because the body is circumpolar (then serr holds a\n"
"            message).\n"
"        tret (tuple of 10 float): 0: time of the event, Julian day UT, or\n"
"            0 if not found; 1 to 9: unused (0).\n"
"    The attribute serr of the result holds a warning, or \"\" if there is\n"
"    none.\n"
"\n"
"Raises:\n"
"    swisseph.Error: on an error, e.g. an unknown star or a missing\n"
"        ephemeris file.\n"
"    TypeError: if body is neither an int nor a str, or geopos is not a\n"
"        sequence of at least 3 numbers.\n"
"\n"
"Example:\n"
"    >>> zurich = (8.55, 47.37, 400)\n"
"    >>> jd = swe.julday(2025, 6, 1, 0.0)\n"
"    >>> res, tret = swe.rise_trans(jd, swe.SE_SUN, swe.SE_CALC_RISE, zurich)\n"
"    >>> sunrise = tret[0]");

static PyObject * pyswe_rise_trans FUNCARGS_KEYWDS
{
    double jd, press = 0.0, temp = 0.0;
    double geopos[3], tret[10] = {0,0,0,0,0,0,0,0,0,0};
    int i, res, pl, rsmi, flag = SEFLG_SWIEPH;
    char *star, st[(SE_MAX_STNAME*2)+1] = {0}, err[256] = {0};
    PyObject *body, *gp;
    static char *kwlist[] = {"tjdut", "body", "rsmi", "geopos", "atpress",
                             "attemp", "flags", NULL};
    if (!PyArg_ParseTupleAndKeywords(args, kwds, "dOiO|ddi", kwlist, &jd,
                                     &body, &rsmi, &gp, &press, &temp, &flag))
        return NULL;
    /* extract pl/star */
    i = py_obj2plstar(body, &pl, &star);
    if (i > 0) {
        PyErr_SetString(PyExc_TypeError,
                        "swisseph.rise_trans: invalid body type");
        return NULL;
    }
    if (star) {
        memset(st, 0, (SE_MAX_STNAME*2)+1);
        strncpy(st, star, SE_MAX_STNAME*2);
    }
    /* extract geopos */
    i = py_seq2d(gp, 3, geopos, err);
    if (i > 0)
        return i > 3 ? NULL : PyErr_Format(PyExc_TypeError,
                                    "swisseph.rise_trans: geopos: %s", err);
    /* set topo params */
    if (flag & SEFLG_TOPOCTR)
        swe_set_topo(geopos[0], geopos[1], geopos[2]);
    res = swe_rise_trans(jd, pl, st, flag, rsmi, geopos, press, temp, tret, err);
    if (res == -1)
        return PyErr_Format(pyswe_Error, "swisseph.rise_trans: %s", err);
    return pyswe_result(Py_BuildValue("i(dddddddddd)", res,tret[0],tret[1],tret[2],
        tret[3],tret[4],tret[5],tret[6],tret[7],tret[8],tret[9]), err);
}

/* swisseph.rise_trans_true_hor */
PyDoc_STRVAR(pyswe_rise_trans_true_hor__doc__,
"rise_trans_true_hor($module, /, tjdut, body, rsmi, geopos, atpress=0.0,\n"
"                    attemp=0.0, horhgt=0.0, flags=2)\n"
"--\n"
"\n"
"Calculate the time of the next rising, setting or meridian transit of a\n"
"planet or a fixed star, for a local horizon of a given altitude.\n"
"\n"
"Works like rise_trans(), with the additional argument horhgt, the altitude\n"
"of the local horizon at the point where the body rises or sets. Side\n"
"effect: unless SE_BIT_GEOCTR_NO_ECL_LAT is set in rsmi, geopos becomes the\n"
"observer position for topocentric calculations, as with set_topo().\n"
"\n"
"Args:\n"
"    tjdut (float): start time of the search, Julian day UT.\n"
"    body (int or str): planet number, e.g. SE_SUN, or the name of a fixed\n"
"        star, e.g. \"Sirius\" (see fixstar2_ut()).\n"
"    rsmi (int): the event wanted and options, as for rise_trans(). For\n"
"        twilight (SE_BIT_CIVIL_TWILIGHT etc.), horhgt is ignored.\n"
"    geopos (sequence of 3 float): geographic longitude and latitude in\n"
"        degrees (east and north positive) and height above sea level in\n"
"        meters, from -500 to 25000.\n"
"    atpress (float): atmospheric pressure in mbar (hPa); 0 means: estimate\n"
"        it from the height geopos[2] (1013.25 at sea level). Default: 0.0.\n"
"    attemp (float): atmospheric temperature in degrees Celsius.\n"
"        Default: 0.0.\n"
"    horhgt (float): altitude of the local horizon in degrees at the point\n"
"        where the body rises or sets; -100 means the dip of the horizon\n"
"        for the height geopos[2], i.e. the horizon of the sea.\n"
"        Default: 0.0.\n"
"    flags (int): ephemeris flag, SEFLG_SWIEPH or SEFLG_JPLEPH.\n"
"        Default: SEFLG_SWIEPH (2).\n"
"\n"
"Returns:\n"
"    swisseph.Result: the tuple (res, tret), as for rise_trans().\n"
"    The attribute serr of the result holds a warning, or \"\" if there is\n"
"    none.\n"
"\n"
"Raises:\n"
"    swisseph.Error: on an error, e.g. an unknown star, a height outside\n"
"        -500 to 25000 m, or a missing ephemeris file.\n"
"    TypeError: if body is neither an int nor a str, or geopos is not a\n"
"        sequence of at least 3 numbers.\n"
"\n"
"Example:\n"
"    >>> zurich = (8.55, 47.37, 400)\n"
"    >>> jd = swe.julday(2025, 6, 1, 0.0)\n"
"    >>> res, tret = swe.rise_trans_true_hor(jd, swe.SE_SUN, swe.SE_CALC_RISE,\n"
"    ...                                     zurich, horhgt=2.0)");

static PyObject * pyswe_rise_trans_true_hor FUNCARGS_KEYWDS
{
    double jd, press = 0.0, temp = 0.0, horhgt = 0.0;
    double geopos[3], tret[10] = {0,0,0,0,0,0,0,0,0,0};
    int i, pl, rsmi, flag = SEFLG_SWIEPH;
    char *star, st[(SE_MAX_STNAME*2)+1] = {0}, err[256] = {0};
    PyObject *body, *gp;
    static char *kwlist[] = {"tjdut", "body", "rsmi", "geopos", "atpress",
                             "attemp", "horhgt", "flags", NULL};
    if (!PyArg_ParseTupleAndKeywords(args, kwds, "dOiO|dddi", kwlist, &jd,
                            &body, &rsmi, &gp, &press, &temp, &horhgt, &flag))
        return NULL;
    /* extract pl/star */
    i = py_obj2plstar(body, &pl, &star);
    if (i > 0) {
        PyErr_SetString(PyExc_TypeError,
                        "swisseph.rise_trans_true_hor: invalid body type");
        return NULL;
    }
    if (star) {
        memset(st, 0, (SE_MAX_STNAME*2)+1);
        strncpy(st, star, SE_MAX_STNAME*2);
    }
    /* extract geopos */
    i = py_seq2d(gp, 3, geopos, err);
    if (i > 0)
        return i > 3 ? NULL : PyErr_Format(PyExc_TypeError,
                                    "swisseph.rise_trans_true_hor: geopos: %s", err);
    /* set topo params */
    if (flag & SEFLG_TOPOCTR)
        swe_set_topo(geopos[0], geopos[1], geopos[2]);
    i = swe_rise_trans_true_hor(jd, pl, st, flag, rsmi, geopos, press, temp,
                                horhgt, tret, err);
    if (i == -1)
        return PyErr_Format(pyswe_Error,
                            "swisseph.rise_trans_true_hor: %s", err);
    return pyswe_result(Py_BuildValue("i(dddddddddd)", i,tret[0],tret[1],tret[2],tret[3],
                         tret[4],tret[5],tret[6],tret[7],tret[8],tret[9]), err);
}

/* swisseph.set_delta_t_userdef */
PyDoc_STRVAR(pyswe_set_delta_t_userdef__doc__,
"set_delta_t_userdef($module, /, acc)\n"
"--\n"
"\n"
"Set a fixed Delta T, to be used instead of the computed values.\n"
"\n"
"After this call, deltat() and deltat_ex() return this value for all\n"
"dates, and it is used by calc_ut(), the eclipse functions, the heliacal\n"
"functions and all other functions that take Universal Time as input. To\n"
"return to automatic Delta T, call set_delta_t_userdef(SE_DELTAT_AUTOMATIC);\n"
"close() and set_ephe_path() do not reset the value.\n"
"\n"
"Args:\n"
"    acc (float): Delta T in days (seconds / 86400), or SE_DELTAT_AUTOMATIC\n"
"        (-1e-10) to return to automatic Delta T.\n"
"\n"
"Returns:\n"
"    None\n"
"\n"
"Example:\n"
"    >>> swe.set_delta_t_userdef(69.0 / 86400)\n"
"    >>> swe.set_delta_t_userdef(swe.SE_DELTAT_AUTOMATIC)");

static PyObject * pyswe_set_delta_t_userdef FUNCARGS_KEYWDS
{
    double acc;
    static char *kwlist[] = {"acc", NULL};
    if (!PyArg_ParseTupleAndKeywords(args, kwds, "d", kwlist, &acc))
        return NULL;
    swe_set_delta_t_userdef(acc);
    Py_RETURN_NONE;
}

/* swisseph.set_ephe_path */
PyDoc_STRVAR(pyswe_set_ephe_path__doc__,
"set_ephe_path($module, /, path=\"" PYSWE_DEFAULT_EPHE_PATH "\")\n"
"--\n"
"\n"
"Set the directory or directories where Swiss Ephemeris looks for ephemeris\n"
"files.\n"
"\n"
"Call this function before any other function of Swiss Ephemeris, because it\n"
"makes important initializations. Importing the module calls it once with\n"
"the default path.\n"
"\n"
"The ephemeris data for the years 1200 to 2400 is compiled into the library,\n"
"so no files are needed for that period. Files are needed for other years,\n"
"for asteroids, for fixed stars (sefstars.txt) and for the JPL ephemeris.\n"
"Asteroid files are looked for in the subdirectories ast0, ast1, ... of the\n"
"ephemeris directory (asteroids 0 to 999 in ast0, 1000 to 1999 in ast1, etc.)\n"
"and, if not found there, in the ephemeris directory itself.\n"
"\n"
"If the environment variable SE_EPHE_PATH is set and not empty, its content\n"
"is used and the argument path is ignored. This lets users make all their\n"
"programs use the same ephemeris directory.\n"
"\n"
"Args:\n"
"    path (str or None): a directory, or a list of directories separated by\n"
"        \":\" (Linux, macOS) or \";\" (Windows), which are searched in this\n"
"        order. None or \"\" selects the path built into the library\n"
"        (\".:/home/ephe/:ephe/\" on Linux and macOS, \"\\sweph\\ephe\\\" on\n"
"        Windows).\n"
"\n"
"Returns:\n"
"    None\n"
"\n"
"Example:\n"
"    >>> swe.set_ephe_path(\"/usr/share/swisseph\")");

static PyObject * pyswe_set_ephe_path FUNCARGS_KEYWDS
{
    char *path = PYSWE_DEFAULT_EPHE_PATH;
    static char *kwlist[] = {"path", NULL};
    if (!PyArg_ParseTupleAndKeywords(args, kwds, "|z", kwlist, &path))
        return NULL;
    swe_set_ephe_path(path);
    Py_RETURN_NONE;
}

/* swisseph.set_jpl_file */
PyDoc_STRVAR(pyswe_set_jpl_file__doc__,
"set_jpl_file($module, /, name)\n"
"--\n"
"\n"
"Set the file name of the JPL ephemeris.\n"
"\n"
"With the flag SEFLG_JPLEPH, Swiss Ephemeris reads the JPL ephemeris file named\n"
"in SE_FNAME_DFT, which is \"de441.eph\" in Swiss Ephemeris 3. Call this function\n"
"if a different file is required. The file must be in the ephemeris path\n"
"(see set_ephe_path()).\n"
"\n"
"A name longer than 256 bytes is cut to 256 bytes; the error shows at the\n"
"next calc() or calc_ut(), which then raises swisseph.Error.\n"
"\n"
"Args:\n"
"    name (str): file name of the JPL ephemeris, e.g. \"de431.eph\".\n"
"\n"
"Returns:\n"
"    None\n"
"\n"
"Example:\n"
"    >>> swe.set_jpl_file(\"de431.eph\")");

static PyObject * pyswe_set_jpl_file FUNCARGS_KEYWDS
{
    char *name;
    static char *kwlist[] = {"name", NULL};
    if (!PyArg_ParseTupleAndKeywords(args, kwds, "s", kwlist, &name))
        return NULL;
    swe_set_jpl_file(name);
    Py_RETURN_NONE;
}

/* swisseph.set_lapse_rate */
PyDoc_STRVAR(pyswe_set_lapse_rate__doc__,
"set_lapse_rate($module, /, lrate)\n"
"--\n"
"\n"
"Set the lapse rate of the atmosphere, used for the dip of the horizon.\n"
"\n"
"The lapse rate dT/dh (in K/m) determines, together with pressure and\n"
"temperature, the dip of the horizon for an observer above sea level. The\n"
"value set here is used by azalt(), to decide whether a body is above the\n"
"visible horizon and refracted, and by rise_trans_true_hor() with\n"
"horhgt=-100. The default is 0.0065. refrac_extended() takes the lapse rate\n"
"as an argument instead.\n"
"\n"
"Args:\n"
"    lrate (float): lapse rate in K/m.\n"
"\n"
"Returns:\n"
"    None\n"
"\n"
"Example:\n"
"    >>> swe.set_lapse_rate(0.0065)");

static PyObject * pyswe_set_lapse_rate FUNCARGS_KEYWDS
{
    double lapserate;
    static char *kwlist[] = {"lrate", NULL};
    if (!PyArg_ParseTupleAndKeywords(args, kwds, "d", kwlist, &lapserate))
        return NULL;
    swe_set_lapse_rate(lapserate);
    Py_RETURN_NONE;
}

/* swisseph.set_sid_mode */
PyDoc_STRVAR(pyswe_set_sid_mode__doc__,
"set_sid_mode($module, /, mode, t0=0.0, ayan_t0=0.0)\n"
"--\n"
"\n"
"Set the sidereal mode, i.e. the ayanamsha, for sidereal calculations.\n"
"\n"
"After this call, calc_ut(), calc(), fixstar2_ut() etc. called with the\n"
"flag SEFLG_SIDEREAL return sidereal positions, houses_ex() and houses_ex2()\n"
"with SEFLG_SIDEREAL return sidereal house cusps, and the get_ayanamsa\n"
"functions return the ayanamsha of this mode. If set_sid_mode() is not\n"
"called, the Fagan/Bradley ayanamsha is used. The setting remains in force\n"
"after close().\n"
"\n"
"For a predefined ayanamsha, set mode to one of the constants from\n"
"SE_SIDM_FAGAN_BRADLEY (0) to SE_SIDM_LAHIRI_ICRC (46), e.g. SE_SIDM_LAHIRI;\n"
"t0 and ayan_t0 are then ignored. get_ayanamsa_name() returns the name of a\n"
"mode. A number from 47 to 254, or a negative number, selects Fagan/Bradley.\n"
"\n"
"To define your own ayanamsha, set mode to SE_SIDM_USER (255), t0 to the\n"
"reference date and ayan_t0 to the ayanamsha at that date (tropical minus\n"
"sidereal position). t0 is in Terrestrial Time, or in Universal Time if mode\n"
"is SE_SIDM_USER + SE_SIDBIT_USER_UT.\n"
"\n"
"By default, the ayanamsha measured on the ecliptic of t0 is subtracted from\n"
"tropical positions referred to the ecliptic of date (the traditional\n"
"method). These bits can be added to mode for other projections:\n"
"    SE_SIDBIT_ECL_T0 (256): positions referred to the ecliptic of t0. This\n"
"        is required for SE_SIDM_J2000, SE_SIDM_J1900 and SE_SIDM_B1950;\n"
"        the library adds it for them and for SE_SIDM_GALALIGN_MARDYKS.\n"
"    SE_SIDBIT_ECL_DATE (2048): positions referred to the ecliptic of date.\n"
"    SE_SIDBIT_SSY_PLANE (512): positions referred to the solar system\n"
"        rotation plane.\n"
"For details see the chapter on sidereal calculations in\n"
"https://www.astro.com/swisseph/swisseph.htm.\n"
"\n"
"Args:\n"
"    mode (int): the sidereal mode, e.g. SE_SIDM_LAHIRI or SE_SIDM_USER,\n"
"        optionally plus SE_SIDBIT_ECL_T0, SE_SIDBIT_ECL_DATE,\n"
"        SE_SIDBIT_SSY_PLANE or (with SE_SIDM_USER) SE_SIDBIT_USER_UT.\n"
"    t0 (float): with SE_SIDM_USER, the reference date as Julian day\n"
"        number; ignored otherwise. Default: 0.0.\n"
"    ayan_t0 (float): with SE_SIDM_USER, the ayanamsha at t0 in degrees;\n"
"        ignored otherwise. Default: 0.0.\n"
"\n"
"Returns:\n"
"    None\n"
"\n"
"Example:\n"
"    >>> swe.set_sid_mode(swe.SE_SIDM_LAHIRI)\n"
"    >>> xx, retflags = swe.calc_ut(2461000.5, swe.SE_SUN,\n"
"    ...                            swe.SEFLG_SWIEPH | swe.SEFLG_SIDEREAL)\n"
"    >>> swe.set_sid_mode(swe.SE_SIDM_USER, 2415020.5, 22.46)  # 1 Jan 1900");

static PyObject * pyswe_set_sid_mode FUNCARGS_KEYWDS
{
    int mode;
    double t0 = 0.0, ayan_t0 = 0.0;
    static char *kwlist[] = {"mode", "t0", "ayan_t0", NULL};
    if (!PyArg_ParseTupleAndKeywords(args, kwds, "i|dd", kwlist,
                                     &mode, &t0, &ayan_t0))
        return NULL;
    swe_set_sid_mode(mode, t0, ayan_t0);
    Py_RETURN_NONE;
}

/* swisseph.set_tid_acc */
PyDoc_STRVAR(pyswe_set_tid_acc__doc__,
"set_tid_acc($module, /, acc)\n"
"--\n"
"\n"
"Set the tidal acceleration of the Moon to be used for Delta T.\n"
"\n"
"Delta T depends on the tidal acceleration of the Moon, which depends on\n"
"the ephemeris. The value is set automatically according to the ephemeris\n"
"files selected or available, so this function is usually not needed; use\n"
"it only if you want to control the tidal acceleration yourself. It changes\n"
"Delta T only for dates before 1962.\n"
"\n"
"Once set_tid_acc() has been used, the automatic setting is blocked. To\n"
"unblock it, call set_tid_acc(SE_TIDAL_AUTOMATIC); set_ephe_path(),\n"
"set_jpl_file() and close() unblock it too.\n"
"\n"
"Args:\n"
"    acc (float): tidal acceleration in arcsec per century squared, usually\n"
"        one of the constants SE_TIDAL_DE200 (-23.8946), SE_TIDAL_DE403,\n"
"        SE_TIDAL_DE404, SE_TIDAL_DE405, SE_TIDAL_DE406, SE_TIDAL_DE421,\n"
"        SE_TIDAL_DE422, SE_TIDAL_DE430, SE_TIDAL_DE431 (-25.8),\n"
"        SE_TIDAL_DE441 (-25.936), SE_TIDAL_26 (-26.0),\n"
"        SE_TIDAL_STEPHENSON_2016, SE_TIDAL_DEFAULT, SE_TIDAL_SWIEPH and\n"
"        SE_TIDAL_JPLEPH (the last three equal SE_TIDAL_DE441); or\n"
"        SE_TIDAL_AUTOMATIC (999999) to return to the automatic setting.\n"
"\n"
"Returns:\n"
"    None\n"
"\n"
"Example:\n"
"    >>> swe.set_tid_acc(swe.SE_TIDAL_DE431)\n"
"    >>> swe.set_tid_acc(swe.SE_TIDAL_AUTOMATIC)");

static PyObject * pyswe_set_tid_acc FUNCARGS_KEYWDS
{
    double acc;
    static char *kwlist[] = {"acc", NULL};
    if (!PyArg_ParseTupleAndKeywords(args, kwds, "d", kwlist, &acc))
        return NULL;
    swe_set_tid_acc(acc);
    Py_RETURN_NONE;
}

/* swisseph.set_topo */
PyDoc_STRVAR(pyswe_set_topo__doc__,
"set_topo($module, /, lon, lat, alt=0.0)\n"
"--\n"
"\n"
"Set the geographic position of the observer for topocentric positions.\n"
"\n"
"Call this function before calculating topocentric positions with the flag\n"
"SEFLG_TOPOCTR, e.g. with calc_ut(); otherwise calc_ut() raises\n"
"swisseph.Error. Longitude and latitude refer to the WGS84 ellipsoid, as\n"
"GPS coordinates do. Neglecting the altitude can give an error of about\n"
"2 arcsec for the Moon at an altitude of 3000 m.\n"
"\n"
"The position remains set after close(). These functions set it themselves\n"
"to the place given to them and do not restore the previous one:\n"
"sol_eclipse_when_loc(), sol_eclipse_how(), lun_occult_when_loc(),\n"
"lun_eclipse_when_loc(), lun_eclipse_how(), rise_trans(),\n"
"rise_trans_true_hor(), gauquelin_sector(), heliacal_ut(),\n"
"heliacal_pheno_ut() and vis_limit_mag(). sol_eclipse_where(),\n"
"lun_occult_where() and sol_eclipse_when_glob() set the place where the\n"
"eclipse or occultation is greatest. After such a call, call set_topo()\n"
"again if needed.\n"
"\n"
"Args:\n"
"    lon (float): geographic longitude in degrees, east positive, west\n"
"        negative.\n"
"    lat (float): geographic latitude in degrees, north positive, south\n"
"        negative.\n"
"    alt (float): altitude above sea level in meters. Default: 0.0.\n"
"\n"
"Returns:\n"
"    None\n"
"\n"
"Example:\n"
"    >>> swe.set_topo(8.55, 47.37, 400)\n"
"    >>> xx, retflags = swe.calc_ut(2461000.5, swe.SE_MOON,\n"
"    ...                            swe.SEFLG_SWIEPH | swe.SEFLG_TOPOCTR)");

static PyObject * pyswe_set_topo FUNCARGS_KEYWDS
{
    double lon, lat, alt = 0.0;
    static char *kwlist[] = {"lon", "lat", "alt", NULL};
    if (!PyArg_ParseTupleAndKeywords(args, kwds, "dd|d", kwlist,
                                     &lon, &lat, &alt))
        return NULL;
    swe_set_topo(lon, lat, alt);
    Py_RETURN_NONE;
}

/* swisseph.sidtime */
PyDoc_STRVAR(pyswe_sidtime__doc__,
"sidtime($module, /, tjdut)\n"
"--\n"
"\n"
"Return the sidereal time at Greenwich for a time in Universal Time.\n"
"\n"
"The result is the apparent sidereal time (it includes nutation) at the\n"
"Greenwich meridian, in hours. For the local sidereal time, add the\n"
"geographic longitude divided by 15 (east positive) and normalize to 0 to\n"
"24 hours. houses() returns the local sidereal time in degrees, as armc\n"
"(ascmc[2]).\n"
"\n"
"sidtime() computes the obliquity of the ecliptic and the nutation itself;\n"
"sidtime0() takes them as arguments.\n"
"\n"
"Args:\n"
"    tjdut (float): Julian day number, Universal Time.\n"
"\n"
"Returns:\n"
"    float: sidereal time at Greenwich in hours, 0 to below 24.\n"
"\n"
"Example:\n"
"    >>> st = swe.sidtime(swe.julday(2000, 1, 1, 12.0))\n"
"    >>> armc_greenwich = st * 15");

static PyObject * pyswe_sidtime FUNCARGS_KEYWDS
{
    double jd;
    static char *kwlist[] = {"tjdut", NULL};
    if (!PyArg_ParseTupleAndKeywords(args, kwds, "d", kwlist, &jd))
        return NULL;
    return Py_BuildValue("d", swe_sidtime(jd));
}

/* swisseph.sidtime0 */
PyDoc_STRVAR(pyswe_sidtime0__doc__,
"sidtime0($module, /, tjdut, eps, nutation)\n"
"--\n"
"\n"
"Return the sidereal time at Greenwich for a time in Universal Time, with\n"
"the obliquity of the ecliptic and the nutation given.\n"
"\n"
"sidtime0() works like sidtime(), but the obliquity of the ecliptic and the\n"
"nutation in longitude are given instead of computed. calc_ut() with the\n"
"body SE_ECL_NUT returns both. With nutation 0, the result is the mean\n"
"sidereal time.\n"
"\n"
"Args:\n"
"    tjdut (float): Julian day number, Universal Time.\n"
"    eps (float): obliquity of the ecliptic, in degrees. sidtime() uses the\n"
"        true obliquity (it includes nutation).\n"
"    nutation (float): nutation in longitude, in degrees.\n"
"\n"
"Returns:\n"
"    float: sidereal time at Greenwich in hours, 0 to below 24.\n"
"\n"
"Example:\n"
"    >>> tjdut = swe.julday(2000, 1, 1, 12.0)\n"
"    >>> xx, retflags = swe.calc_ut(tjdut, swe.SE_ECL_NUT)\n"
"    >>> st = swe.sidtime0(tjdut, xx[0], xx[2])");

static PyObject * pyswe_sidtime0 FUNCARGS_KEYWDS
{
    double jd, obliquity, nutation;
    static char *kwlist[] = {"tjdut", "eps", "nutation", NULL};
    if (!PyArg_ParseTupleAndKeywords(args, kwds, "ddd", kwlist,
                                     &jd, &obliquity, &nutation))
        return NULL;
    return Py_BuildValue("d", swe_sidtime0(jd, obliquity, nutation));
}

/* swisseph.sol_eclipse_how */
PyDoc_STRVAR(pyswe_sol_eclipse_how__doc__,
"sol_eclipse_how($module, /, tjdut, geopos, flags=2)\n"
"--\n"
"\n"
"Calculate the attributes of a solar eclipse for a given place and time.\n"
"\n"
"As in NASA's eclipse catalogs, the umbral quantities (the type of the\n"
"eclipse, attr[1], attr[3], the times of totality, the 2nd and 3rd\n"
"contacts) use 0.99916 times the lunar radius; the penumbral ones (attr[0],\n"
"attr[2], the 1st and 4th contacts) use the full radius. Side effect:\n"
"geopos becomes the observer position for topocentric calculations, as with\n"
"set_topo().\n"
"\n"
"Args:\n"
"    tjdut (float): time, Julian day UT.\n"
"    geopos (sequence of 3 float): geographic longitude and latitude in\n"
"        degrees (east and north positive) and height above sea level in\n"
"        meters, from -500 to 25000.\n"
"    flags (int): ephemeris flag, SEFLG_SWIEPH or SEFLG_JPLEPH; other bits\n"
"        are ignored. Default: SEFLG_SWIEPH (2).\n"
"\n"
"Returns:\n"
"    swisseph.Result: the tuple (retflags, attr)\n"
"        retflags (int): 0 if no eclipse is visible at geopos (no eclipse,\n"
"            or the Sun below the horizon); otherwise the local type\n"
"            SE_ECL_TOTAL, SE_ECL_ANNULAR or SE_ECL_PARTIAL, with\n"
"            SE_ECL_VISIBLE, and SE_ECL_CENTRAL or SE_ECL_NONCENTRAL for\n"
"            the eclipse on Earth as a whole at tjdut.\n"
"        attr (tuple of 20 float):\n"
"            0: fraction of the solar diameter covered by the Moon; for a\n"
"               total or annular eclipse the magnitude as defined by IMCCE;\n"
"            1: ratio of the lunar diameter to the solar one;\n"
"            2: fraction of the solar disc covered by the Moon\n"
"               (obscuration); for a total eclipse the ratio of the disc\n"
"               areas (more than 1);\n"
"            3: diameter of the core shadow in km, negative for a total and\n"
"               positive for an annular eclipse;\n"
"            4: azimuth of the Sun in degrees, measured from the south point\n"
"               to the west;\n"
"            5: true altitude of the Sun above the horizon, degrees;\n"
"            6: apparent altitude of the Sun above the horizon, degrees;\n"
"            7: elongation of the Moon (distance between the centers of\n"
"               Moon and Sun), degrees;\n"
"            8: magnitude as in NASA's catalogs: attr[1] for a central total\n"
"               or annular eclipse, otherwise the fraction of the solar\n"
"               diameter covered (about attr[0]);\n"
"            9: saros series number, or -99999999 if not available;\n"
"            10: saros series member number, or -99999999 if not\n"
"                available;\n"
"            11 to 19: unused (0).\n"
"            If retflags is 0, elements 0 to 3 and 8 to 10 are 0.\n"
"    The attribute serr of the result holds a warning, or \"\" if there is\n"
"    none.\n"
"\n"
"Raises:\n"
"    swisseph.Error: on an error, e.g. a height outside -500 to 25000 m, or\n"
"        if the positions of Sun and Moon cannot be computed.\n"
"    TypeError: if geopos is not a sequence of at least 3 numbers.\n"
"\n"
"Example:\n"
"    >>> dallas = (-96.8, 32.78, 0)\n"
"    >>> retflags, attr = swe.sol_eclipse_how(2460409.2622, dallas)\n"
"    >>> obscuration = attr[2]");

static PyObject * pyswe_sol_eclipse_how FUNCARGS_KEYWDS
{
    double jd, geopos[3];
    double attr[20] = {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0};
    int i, flag = SEFLG_SWIEPH;
    char err[256] = {0};
    PyObject *gp;
    static char *kwlist[] = {"tjdut", "geopos", "flags", NULL};
    if (!PyArg_ParseTupleAndKeywords(args, kwds, "dO|i", kwlist,
                                     &jd, &gp, &flag))
        return NULL;
    /* extract geopos */
    i = py_seq2d(gp, 3, geopos, err);
    if (i > 0)
        return i > 3 ? NULL : PyErr_Format(PyExc_TypeError,
                                "swisseph.sol_eclipse_how: geopos: %s", err);
    /* set topo params */
    if (flag & SEFLG_TOPOCTR)
        swe_set_topo(geopos[0], geopos[1], geopos[2]);
    i = swe_sol_eclipse_how(jd, flag, geopos, attr, err);
    if (i < 0)
        return PyErr_Format(pyswe_Error, "swisseph.sol_eclipse_how: %s", err);
    return pyswe_result(Py_BuildValue("i(dddddddddddddddddddd)", i,attr[0],attr[1],attr[2],
        attr[3],attr[4],attr[5],attr[6],attr[7],attr[8],attr[9],attr[10],
        attr[11],attr[12],attr[13],attr[14],attr[15],attr[16],attr[17],attr[18],
        attr[19]), err);
}

/* swisseph.sol_eclipse_when_glob */
PyDoc_STRVAR(pyswe_sol_eclipse_when_glob__doc__,
"sol_eclipse_when_glob($module, /, tjdut, flags=2, ecltype=0, backwards=0)\n"
"--\n"
"\n"
"Find the next solar eclipse anywhere on Earth.\n"
"\n"
"All times are Universal Time (UT). Call sol_eclipse_where() with tret[0]\n"
"to find the place where the eclipse is maximal, and sol_eclipse_when_loc()\n"
"for the circumstances at a given place. Side effect: the observer position\n"
"for topocentric calculations (see set_topo()) is changed.\n"
"\n"
"Args:\n"
"    tjdut (float): start time of the search, Julian day UT.\n"
"    flags (int): ephemeris flag, SEFLG_SWIEPH or SEFLG_JPLEPH; other bits\n"
"        are ignored. Default: SEFLG_SWIEPH (2).\n"
"    ecltype (int): eclipse type wanted, 0 for any type. Recommended:\n"
"        SE_ECL_TOTAL | SE_ECL_CENTRAL | SE_ECL_NONCENTRAL for a total\n"
"        eclipse, SE_ECL_ANNULAR | SE_ECL_CENTRAL | SE_ECL_NONCENTRAL for an\n"
"        annular one, SE_ECL_ANNULAR_TOTAL | SE_ECL_CENTRAL |\n"
"        SE_ECL_NONCENTRAL for an annular-total (hybrid) one, and\n"
"        SE_ECL_PARTIAL for a partial one. If neither SE_ECL_CENTRAL nor\n"
"        SE_ECL_NONCENTRAL is given, both are implied. Default: 0.\n"
"    backwards (int): 0 to search forward in time, 1 (or True) to search\n"
"        backward. Default: 0.\n"
"\n"
"Returns:\n"
"    swisseph.Result: the tuple (retflags, tret)\n"
"        retflags (int): type of the eclipse found: SE_ECL_TOTAL,\n"
"            SE_ECL_ANNULAR, SE_ECL_PARTIAL or SE_ECL_ANNULAR_TOTAL,\n"
"            combined with SE_ECL_CENTRAL or SE_ECL_NONCENTRAL.\n"
"        tret (tuple of 10 float): times, Julian day UT, or 0 if the event\n"
"            does not occur:\n"
"            0: maximum eclipse;\n"
"            1: when the eclipse takes place at local apparent noon;\n"
"            2: begin of the eclipse;\n"
"            3: end of the eclipse;\n"
"            4: begin of totality (of the annular phase for an annular\n"
"               eclipse);\n"
"            5: end of totality (of the annular phase);\n"
"            6: begin of the center line;\n"
"            7: end of the center line;\n"
"            8, 9: unused (0); meant for the times when an annular-total\n"
"               eclipse becomes total and annular again.\n"
"    The attribute serr of the result holds a warning, or \"\" if there is\n"
"    none.\n"
"\n"
"Raises:\n"
"    swisseph.Error: on an error, e.g. if the positions of Sun and Moon\n"
"        cannot be computed, or for an eclipse type that does not exist:\n"
"        SE_ECL_PARTIAL | SE_ECL_CENTRAL or\n"
"        SE_ECL_ANNULAR_TOTAL | SE_ECL_NONCENTRAL.\n"
"\n"
"Example:\n"
"    >>> retflags, tret = swe.sol_eclipse_when_glob(2460310.5)\n"
"    >>> is_total = bool(retflags & swe.SE_ECL_TOTAL)");

static PyObject * pyswe_sol_eclipse_when_glob FUNCARGS_KEYWDS
{
    double jd, tret[10] = {0,0,0,0,0,0,0,0,0,0};
    int res, ecltype = 0, backw = 0, flag = SEFLG_SWIEPH;
    char err[256] = {0};
    static char *kwlist[] = {"tjdut", "flags", "ecltype", "backwards", NULL};
    if (!PyArg_ParseTupleAndKeywords(args, kwds, "d|iii", kwlist,
            &jd, &flag, &ecltype, &backw))
        return NULL;
    res = swe_sol_eclipse_when_glob(jd, flag, ecltype, tret, backw, err);
    if (res < 0)
        return PyErr_Format(pyswe_Error,
                            "swisseph.sol_eclipse_when_glob: %s", err);
    return pyswe_result(Py_BuildValue("i(dddddddddd)", res,tret[0],tret[1],tret[2],tret[3],
        tret[4],tret[5],tret[6],tret[7],tret[8],tret[9]), err);
}

/* swisseph.sol_eclipse_when_loc */
PyDoc_STRVAR(pyswe_sol_eclipse_when_loc__doc__,
"sol_eclipse_when_loc($module, /, tjdut, geopos, flags=2, backwards=0)\n"
"--\n"
"\n"
"Find the next solar eclipse visible from a given place.\n"
"\n"
"Eclipses during which the Sun stays below the horizon at geopos are\n"
"skipped. All times are Universal Time (UT). Side effect: geopos becomes\n"
"the observer position for topocentric calculations, as with set_topo().\n"
"\n"
"Args:\n"
"    tjdut (float): start time of the search, Julian day UT.\n"
"    geopos (sequence of 3 float): geographic longitude and latitude in\n"
"        degrees (east and north positive) and height above sea level in\n"
"        meters, from -500 to 25000.\n"
"    flags (int): ephemeris flag, SEFLG_SWIEPH or SEFLG_JPLEPH; other bits\n"
"        are ignored. Default: SEFLG_SWIEPH (2).\n"
"    backwards (int): 0 to search forward in time, 1 (or True) to search\n"
"        backward. Default: 0.\n"
"\n"
"Returns:\n"
"    swisseph.Result: the tuple (retflags, tret, attr)\n"
"        retflags (int): the local type of the eclipse, SE_ECL_TOTAL,\n"
"            SE_ECL_ANNULAR or SE_ECL_PARTIAL; SE_ECL_NONCENTRAL if the\n"
"            eclipse is not central on Earth at time tret[0]; and the\n"
"            visible phases: SE_ECL_VISIBLE, SE_ECL_MAX_VISIBLE,\n"
"            SE_ECL_1ST_VISIBLE, SE_ECL_2ND_VISIBLE, SE_ECL_3RD_VISIBLE,\n"
"            SE_ECL_4TH_VISIBLE.\n"
"        tret (tuple of 10 float): times, Julian day UT, or 0 if the event\n"
"            does not occur:\n"
"            0: maximum eclipse; if the Sun is below the horizon then, the\n"
"               time of sunrise or sunset during the eclipse;\n"
"            1: first contact;\n"
"            2: second contact;\n"
"            3: third contact;\n"
"            4: fourth contact;\n"
"            5: sunrise (of the lower limb) between first and fourth\n"
"               contact;\n"
"            6: sunset (of the lower limb) between first and fourth\n"
"               contact;\n"
"            7 to 9: unused (0).\n"
"        attr (tuple of 20 float): attributes of the eclipse at time\n"
"            tret[0], as for sol_eclipse_how().\n"
"    The attribute serr of the result holds a warning, or \"\" if there is\n"
"    none.\n"
"\n"
"Raises:\n"
"    swisseph.Error: on an error, e.g. a height outside -500 to 25000 m, or\n"
"        if the positions of Sun and Moon cannot be computed.\n"
"    TypeError: if geopos is not a sequence of at least 3 numbers.\n"
"\n"
"Example:\n"
"    >>> zurich = (8.55, 47.37, 400)\n"
"    >>> retflags, tret, attr = swe.sol_eclipse_when_loc(2460676.5, zurich)\n"
"    >>> first_contact, magnitude = tret[1], attr[8]");

static PyObject * pyswe_sol_eclipse_when_loc FUNCARGS_KEYWDS
{
    double jd, geopos[3], tret[10] = {0,0,0,0,0,0,0,0,0,0};
    double attr[20] = {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0};
    int i, backw = 0, flag = SEFLG_SWIEPH;
    char err[256] = {0};
    PyObject *gp;
    static char *kwlist[] = {"tjdut", "geopos", "flags", "backwards", NULL};
    if (!PyArg_ParseTupleAndKeywords(args, kwds, "dO|ii", kwlist,
                                     &jd, &gp, &flag, &backw))
        return NULL;
    /* extract geopos */
    i = py_seq2d(gp, 3, geopos, err);
    if (i > 0)
        return i > 3 ? NULL : PyErr_Format(PyExc_TypeError,
                            "swisseph.sol_eclipse_when_loc: geopos: %s", err);
    /* set topo params */
    if (flag & SEFLG_TOPOCTR)
        swe_set_topo(geopos[0], geopos[1], geopos[2]);
    i = swe_sol_eclipse_when_loc(jd, flag, geopos, tret, attr, backw, err);
    if (i < 0)
        return PyErr_Format(pyswe_Error,
                            "swisseph.sol_eclipse_when_loc: %s", err);
    return pyswe_result(Py_BuildValue("i(dddddddddd)(dddddddddddddddddddd)", i,
        tret[0],tret[1],tret[2],tret[3],tret[4],tret[5],tret[6],tret[7],
        tret[8],tret[9],attr[0],attr[1],attr[2],attr[3],attr[4],attr[5],
        attr[6],attr[7],attr[8],attr[9],attr[10],attr[11],attr[12],attr[13],
        attr[14],attr[15],attr[16],attr[17],attr[18],attr[19]), err);
}

/* swisseph.sol_eclipse_where */
PyDoc_STRVAR(pyswe_sol_eclipse_where__doc__,
"sol_eclipse_where($module, /, tjdut, flags=2)\n"
"--\n"
"\n"
"Find the place where a solar eclipse is central, or maximal if it is not\n"
"central, at a given time.\n"
"\n"
"To draw the central path of a total or annular eclipse on a map, find the\n"
"begin and end of the central phase with sol_eclipse_when_glob(), then call\n"
"this function for several times in between. The northern and southern\n"
"limits of umbra and penumbra are not implemented yet. Side effect: the\n"
"observer position for topocentric calculations (see set_topo()) is\n"
"changed.\n"
"\n"
"Args:\n"
"    tjdut (float): time, Julian day UT.\n"
"    flags (int): ephemeris flag, SEFLG_SWIEPH or SEFLG_JPLEPH; other bits\n"
"        are ignored. Default: SEFLG_SWIEPH (2).\n"
"\n"
"Returns:\n"
"    swisseph.Result: the tuple (retflags, geopos, attr)\n"
"        retflags (int): type of the eclipse: SE_ECL_TOTAL, SE_ECL_ANNULAR\n"
"            or SE_ECL_PARTIAL, combined with SE_ECL_CENTRAL or\n"
"            SE_ECL_NONCENTRAL; 0 if there is no solar eclipse at tjdut,\n"
"            and then serr holds a message and the other values are not\n"
"            meaningful.\n"
"        geopos (tuple of 10 float): 0: geographic longitude and 1:\n"
"            geographic latitude of the place, in degrees (east and north\n"
"            positive); 2 to 9: unused (0), meant for the limits of umbra\n"
"            and penumbra.\n"
"        attr (tuple of 20 float): attributes of the eclipse at that place\n"
"            (at sea level), as for sol_eclipse_how().\n"
"    The attribute serr of the result holds a warning, or \"\" if there is\n"
"    none.\n"
"\n"
"Raises:\n"
"    swisseph.Error: if the positions of Sun and Moon cannot be computed.\n"
"\n"
"Example:\n"
"    >>> retflags, tret = swe.sol_eclipse_when_glob(2460310.5)\n"
"    >>> retflags, geopos, attr = swe.sol_eclipse_where(tret[0])\n"
"    >>> lon, lat = geopos[0], geopos[1]");

static PyObject * pyswe_sol_eclipse_where FUNCARGS_KEYWDS
{
    double jd, geopos[10] = {0,0,0,0,0,0,0,0,0,0};
    double attr[20] = {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0};
    int i, flag = SEFLG_SWIEPH;
    char err[256] = {0};
    static char *kwlist[] = {"tjdut", "flags", NULL};
    if (!PyArg_ParseTupleAndKeywords(args, kwds, "d|i", kwlist, &jd, &flag))
        return NULL;
    i = swe_sol_eclipse_where(jd, flag, geopos, attr, err);
    if (i < 0)
        return PyErr_Format(pyswe_Error, "swisseph.sol_eclipse_where: %s", err);
    return pyswe_result(Py_BuildValue("i(dddddddddd)(dddddddddddddddddddd)",i,geopos[0],
        geopos[1],geopos[2],geopos[3],geopos[4],geopos[5],geopos[6],geopos[7],
        geopos[8],geopos[9],attr[0],attr[1],attr[2],attr[3],attr[4],attr[5],
        attr[6],attr[7],attr[8],attr[9],attr[10],attr[11],attr[12],attr[13],
        attr[14],attr[15],attr[16],attr[17],attr[18],attr[19]), err);
}

/* swisseph.solcross */
PyDoc_STRVAR(pyswe_solcross__doc__,
"solcross($module, /, x2cross, tjdet, flags=2)\n"
"--\n"
"\n"
"Find the next time the Sun crosses a given ecliptic longitude, for a start\n"
"time in Terrestrial Time (TT).\n"
"\n"
"solcross() works like solcross_ut(), but expects and returns Terrestrial\n"
"Time.\n"
"\n"
"Args:\n"
"    x2cross (float): ecliptic longitude to be crossed, in degrees.\n"
"    tjdet (float): Julian day number, Terrestrial Time, where the search\n"
"        starts.\n"
"    flags (int): bit flags, as for solcross_ut(). Default: SEFLG_SWIEPH (2).\n"
"\n"
"Returns:\n"
"    swisseph.FloatResult: Julian day number (TT) of the crossing.\n"
"    The attribute serr of the result holds a warning, or \"\" if there is\n"
"    none.\n"
"\n"
"Raises:\n"
"    swisseph.Error: if the position of the Sun cannot be computed, e.g.\n"
"        for a date beyond the limits of the ephemeris or with a missing\n"
"        ephemeris file.");

static PyObject * pyswe_solcross FUNCARGS_KEYWDS
{
    int flags = SEFLG_SWIEPH;
    double x2, jd, res;
    char err[256] = {0};
    static char* kwlist[] = {"x2cross", "tjdet", "flags", NULL};
    if (!PyArg_ParseTupleAndKeywords(args, kwds, "dd|i", kwlist,
                                     &x2, &jd, &flags))
        return NULL;
    if ((res = swe_solcross(x2, jd, flags, err)) < jd)
        return PyErr_Format(pyswe_Error, "swisseph.solcross: %s", err);
    return pyswe_result(Py_BuildValue("d", res), err);
}

/* swisseph.solcross_ut */
PyDoc_STRVAR(pyswe_solcross_ut__doc__,
"solcross_ut($module, /, x2cross, tjdut, flags=2)\n"
"--\n"
"\n"
"Find the next time the Sun crosses a given ecliptic longitude, for a start\n"
"time in Universal Time (UT).\n"
"\n"
"The search goes forward in time from tjdut. At the returned time the Sun\n"
"is closer than 0.001 arcsec to x2cross. For example, x2cross = 0 gives the\n"
"next March equinox.\n"
"\n"
"If tjdut is the time of a crossing (e.g. the result of an earlier search),\n"
"that crossing can be returned again; to find the next one, start the next\n"
"search a day later.\n"
"\n"
"Args:\n"
"    x2cross (float): ecliptic longitude to be crossed, in degrees.\n"
"    tjdut (float): Julian day number, Universal Time, where the search\n"
"        starts.\n"
"    flags (int): bit flags for the computation of the Sun, as for\n"
"        calc_ut(). Useful are SEFLG_TRUEPOS, SEFLG_NONUT, SEFLG_SIDEREAL\n"
"        (sidereal longitude, with the ayanamsa set by set_sid_mode()) and\n"
"        SEFLG_EQUATORIAL (x2cross is then a right ascension, a point on\n"
"        the equator). Default: SEFLG_SWIEPH (2).\n"
"\n"
"Returns:\n"
"    swisseph.FloatResult: Julian day number (UT) of the crossing.\n"
"    The attribute serr of the result holds a warning, or \"\" if there is\n"
"    none.\n"
"\n"
"Raises:\n"
"    swisseph.Error: if the position of the Sun cannot be computed, e.g.\n"
"        for a date beyond the limits of the ephemeris or with a missing\n"
"        ephemeris file.\n"
"\n"
"Example:\n"
"    >>> jd = swe.solcross_ut(0.0, 2461000.5)\n"
"    >>> year, month, day, hour = swe.revjul(jd)");

static PyObject * pyswe_solcross_ut FUNCARGS_KEYWDS
{
    int flags = SEFLG_SWIEPH;
    double x2, jd, res;
    char err[256] = {0};
    static char* kwlist[] = {"x2cross", "tjdut", "flags", NULL};
    if (!PyArg_ParseTupleAndKeywords(args, kwds, "dd|i", kwlist,
                                     &x2, &jd, &flags))
        return NULL;
    if ((res = swe_solcross_ut(x2, jd, flags, err)) < jd)
        return PyErr_Format(pyswe_Error, "swisseph.solcross_ut: %s", err);
    return pyswe_result(Py_BuildValue("d", res), err);
}

/* swisseph.split_deg */
PyDoc_STRVAR(pyswe_split_deg__doc__,
"split_deg($module, /, degree, roundflag)\n"
"--\n"
"\n"
"Split decimal degrees into degrees, minutes, seconds and fraction of a\n"
"second, optionally within the zodiac sign or nakshatra, and with rounding.\n"
"\n"
"With SE_SPLIT_DEG_ZODIACAL the degrees are counted within the zodiac sign\n"
"(30 degrees), with SE_SPLIT_DEG_NAKSHATRA within the nakshatra (13 degrees\n"
"20 minutes), and the number of the sign or nakshatra is returned. degree\n"
"is not normalized; with these two flags it must be in the range 0 to 360\n"
"(see degnorm()). If the sidereal mode SE_SIDM_TRUE_SHEORAN is set with\n"
"set_sid_mode(), nakshatras are counted with 0 Aries = 3 degrees 20 minutes\n"
"of Ashvini, as Sheoran defines it.\n"
"\n"
"Args:\n"
"    degree (float): angle in decimal degrees, e.g. an ecliptic longitude.\n"
"    roundflag (int): 0 for no rounding, or a combination of bit flags:\n"
"        SE_SPLIT_DEG_ROUND_SEC (1): round to seconds;\n"
"        SE_SPLIT_DEG_ROUND_MIN (2): round to minutes;\n"
"        SE_SPLIT_DEG_ROUND_DEG (4): round to degrees;\n"
"        SE_SPLIT_DEG_ZODIACAL (8): split into zodiac signs;\n"
"        SE_SPLIT_DEG_NAKSHATRA (1024): split into nakshatras;\n"
"        SE_SPLIT_DEG_KEEP_SIGN (16): do not round up to the next sign or\n"
"            nakshatra, e.g. 29.9999999 is rounded to 29 degrees 59 minutes\n"
"            59 seconds (or 29 degrees 59 minutes, or 29 degrees);\n"
"        SE_SPLIT_DEG_KEEP_DEG (32): do not round up to the next degree,\n"
"            e.g. 10.9999999 is rounded to 10 degrees 59 minutes 59 seconds.\n"
"        If several rounding flags are given, the coarsest one is used.\n"
"\n"
"Returns:\n"
"    tuple: (deg, min, sec, secfr, sign)\n"
"        deg (int): degrees, within the sign or nakshatra with\n"
"            SE_SPLIT_DEG_ZODIACAL or SE_SPLIT_DEG_NAKSHATRA;\n"
"        min (int): minutes (0 when rounding to degrees);\n"
"        sec (int): seconds (0 when rounding to minutes or degrees);\n"
"        secfr (float): fraction of a second (0 when rounding);\n"
"        sign (int): with SE_SPLIT_DEG_ZODIACAL the number of the zodiac\n"
"            sign, 0 (Aries) to 11 (Pisces); with SE_SPLIT_DEG_NAKSHATRA the\n"
"            number of the nakshatra, 0 (Ashvini) to 26; otherwise 1 for\n"
"            degree >= 0, or -1 for degree < 0 (deg, min, sec and secfr are\n"
"            then those of -degree).\n"
"\n"
"Example:\n"
"    >>> swe.split_deg(123.123, 0)\n"
"    (123, 7, 22, 0.8000000000167731, 1)\n"
"    >>> swe.split_deg(123.123, swe.SE_SPLIT_DEG_ZODIACAL)\n"
"    (3, 7, 22, 0.8000000000167731, 4)\n"
"    >>> swe.split_deg(123.123, swe.SE_SPLIT_DEG_ROUND_SEC)\n"
"    (123, 7, 23, 0.0, 1)");

static PyObject * pyswe_split_deg FUNCARGS_KEYWDS
{
    double ddeg, secfr;
    int deg, min, sec, sign, flag;
    static char *kwlist[] = {"degree", "roundflag", NULL};
    if (!PyArg_ParseTupleAndKeywords(args, kwds, "di", kwlist, &ddeg, &flag))
        return NULL;
    swe_split_deg(ddeg, flag, &deg, &min, &sec, &secfr, &sign);
    return Py_BuildValue("iiidi", deg, min, sec, secfr, sign);
}

/* swisseph.time_equ */
PyDoc_STRVAR(pyswe_time_equ__doc__,
"time_equ($module, /, tjdut)\n"
"--\n"
"\n"
"Return the equation of time, the difference between local apparent time\n"
"and local mean time.\n"
"\n"
"Universal Time is based on mean solar time, or local mean time (LMT), a\n"
"uniform measure of time. Before mechanical clocks were used, time was\n"
"mostly reckoned with sun dials, i.e. in true solar time, or local apparent\n"
"time (LAT). The difference E = LAT - LMT is the equation of time; it can\n"
"become as large as 20 minutes. To convert between the two, use\n"
"lmt_to_lat() and lat_to_lmt().\n"
"\n"
"Args:\n"
"    tjdut (float): Julian day number, Universal Time.\n"
"\n"
"Returns:\n"
"    swisseph.FloatResult: the equation of time E = LAT - LMT, in days (a\n"
"        float; multiply by 1440 for minutes).\n"
"    The attribute serr of the result holds a warning, or \"\" if there is\n"
"    none.\n"
"\n"
"Raises:\n"
"    swisseph.Error: if the position of the Sun cannot be computed, e.g.\n"
"        for a date outside 1200 to 2400 without ephemeris files.\n"
"\n"
"Example:\n"
"    >>> e = swe.time_equ(swe.julday(2026, 11, 3, 12.0))\n"
"    >>> minutes = e * 1440");

static PyObject * pyswe_time_equ FUNCARGS_KEYWDS
{
    int i;
    double jd, ret;
    char err[256] = {0};
    static char *kwlist[] = {"tjdut", NULL};
    if (!PyArg_ParseTupleAndKeywords(args, kwds, "d", kwlist, &jd))
        return NULL;
    i = swe_time_equ(jd, &ret, err);
    if (i < 0)
        return PyErr_Format(pyswe_Error, "swisseph.time_equ: %s", err);
    return pyswe_result(Py_BuildValue("d", ret), err);
}

/* swisseph.utc_time_zone */
PyDoc_STRVAR(pyswe_utc_time_zone__doc__,
"utc_time_zone($module, /, year, month, day, hour, minutes, seconds, offset)\n"
"--\n"
"\n"
"Convert local civil time to UTC, or UTC to local civil time.\n"
"\n"
"Not recommended, like the other UTC functions (see utc_to_jd()): compute\n"
"the Julian day number with julday() from the time in Universal Time, i.e.\n"
"the civil time minus the time zone offset in hours.\n"
"\n"
"Swiss Ephemeris has no information about time zones; the time zone offset\n"
"must be found from other sources, e.g. the tz database. The date is taken\n"
"in the Gregorian calendar. A leap second (seconds 60 to below 61) is kept\n"
"in the result.\n"
"\n"
"Args:\n"
"    year (int): year.\n"
"    month (int): month, 1 to 12.\n"
"    day (int): day of the month.\n"
"    hour (int): hour, 0 to 23.\n"
"    minutes (int): minutes, 0 to 59.\n"
"    seconds (float): seconds, decimal with fraction.\n"
"    offset (float): time zone offset in hours, positive east of Greenwich,\n"
"        negative west of it. Pass +offset to convert local time to UTC,\n"
"        -offset to convert UTC to local time.\n"
"\n"
"Returns:\n"
"    tuple: (year, month, day, hour, minutes, seconds), the converted date\n"
"        and time; all elements are int except seconds (float).\n"
"\n"
"Example:\n"
"    >>> swe.utc_time_zone(2026, 11, 29, 14, 30, 0.0, 5.5)\n"
"    (2026, 11, 29, 9, 0, 0.0)\n"
"    >>> swe.utc_time_zone(2026, 11, 29, 9, 0, 0.0, -5.5)\n"
"    (2026, 11, 29, 14, 30, 0.0)");

static PyObject * pyswe_utc_time_zone FUNCARGS_KEYWDS
{
    int y, m, d, h, mi, y2, m2, d2, h2, mi2;
    double s, tz, s2;
    static char *kwlist[] = {"year", "month", "day", "hour", "minutes",
                             "seconds", "offset", NULL};
    if (!PyArg_ParseTupleAndKeywords(args, kwds, "iiiiidd", kwlist,
                                     &y, &m, &d, &h, &mi, &s, &tz))
        return NULL;
    swe_utc_time_zone(y, m, d, h, mi, s, tz, &y2, &m2, &d2, &h2, &mi2, &s2);
    return Py_BuildValue("iiiiid", y2, m2, d2, h2, mi2, s2);
}

/* swisseph.utc_to_jd */
PyDoc_STRVAR(pyswe_utc_to_jd__doc__,
"utc_to_jd($module, /, year, month, day, hour, minutes, seconds, cal=1)\n"
"--\n"
"\n"
"Convert a date and time in UTC into Julian day numbers in TT and UT1.\n"
"\n"
"Not recommended: use julday() instead, with the time in Universal Time\n"
"(the civil time minus the time zone offset), and revjul() for the reverse.\n"
"For past dates, julday() differs from utc_to_jd() by less than 1 second.\n"
"For future dates the difference grows (about 6 seconds in 2050 and 24\n"
"seconds in 2100 with the Delta T of Swiss Ephemeris), because UTC no\n"
"longer follows the rotation of the Earth: no leap second has been inserted\n"
"since 31 December 2016, and from 2027 UTC may differ from UT1 by up to one\n"
"hour.\n"
"\n"
"utc_to_jd() does about the same as julday(), but its input is Coordinated\n"
"Universal Time (UTC), the time of clocks, and it returns both Julian day\n"
"numbers needed: Terrestrial Time (TT) for calc() and the other functions\n"
"that expect TT, and Universal Time (UT1) for calc_ut(), houses() and the\n"
"other functions that expect UT.\n"
"\n"
"All leap seconds are built in; the last one was inserted on 31 December\n"
"2016. Before 1972, the input time is taken as UT1. Swiss Ephemeris has no\n"
"information about time zones: convert local time to UTC first with\n"
"utc_time_zone().\n"
"\n"
"Args:\n"
"    year (int): year.\n"
"    month (int): month, 1 to 12.\n"
"    day (int): day of the month.\n"
"    hour (int): hour, 0 to 23.\n"
"    minutes (int): minutes, 0 to 59.\n"
"    seconds (float): seconds, decimal with fraction; 60 to below 61 only\n"
"        during a leap second.\n"
"    cal (int): calendar of the date, SE_GREG_CAL (1) for the Gregorian or\n"
"        SE_JUL_CAL (0) for the Julian calendar. Default: SE_GREG_CAL (1).\n"
"\n"
"Returns:\n"
"    swisseph.Result: the tuple (jdet, jdut)\n"
"        jdet (float): Julian day number, Terrestrial Time (TT);\n"
"        jdut (float): Julian day number, Universal Time (UT1).\n"
"    The attribute serr of the result holds a warning, or \"\" if there is\n"
"    none.\n"
"\n"
"Raises:\n"
"    ValueError: if cal is not SE_GREG_CAL or SE_JUL_CAL.\n"
"    swisseph.Error: if the date or time is illegal, e.g. 30 February, hour\n"
"        24, or second 60 where no leap second was inserted.\n"
"\n"
"Example:\n"
"    >>> utc = swe.utc_time_zone(2026, 11, 29, 14, 30, 0.0, 5.5)\n"
"    >>> jdet, jdut = swe.utc_to_jd(*utc)\n"
"    >>> xx, retflags = swe.calc(jdet, swe.SE_SUN)\n"
"    >>> cusps, ascmc = swe.houses(jdut, 28.6, 77.2)");

static PyObject * pyswe_utc_to_jd FUNCARGS_KEYWDS
{
    int i, y, m, d, h, mi, flg = SE_GREG_CAL;
    double s, dret[2] = {0};
    char err[256] = {0};
    static char *kwlist[] = {"year", "month", "day", "hour", "minutes",
                             "seconds", "cal", NULL};
    if (!PyArg_ParseTupleAndKeywords(args, kwds, "iiiiid|i", kwlist,
                                     &y, &m, &d, &h, &mi, &s, &flg))
        return NULL;
    if (flg != SE_GREG_CAL && flg != SE_JUL_CAL)
        return PyErr_Format(PyExc_ValueError,
                            "swisseph.utc_to_jd: invalid calendar (%d)", flg);
    i = swe_utc_to_jd(y, m, d, h, mi, s, flg, dret, err);
    if (i != 0)
        return PyErr_Format(pyswe_Error, "swisseph.utc_to_jd: %s", err);
    return pyswe_result(Py_BuildValue("dd", dret[0], dret[1]), err);
}

/* swisseph.vis_limit_mag */
PyDoc_STRVAR(pyswe_vis_limit_mag__doc__,
"vis_limit_mag($module, /, tjdut, geopos, atmo, observer, objname, flags)\n"
"--\n"
"\n"
"Calculate the limiting visual magnitude in dark skies, to find out whether\n"
"an object is visible.\n"
"\n"
"If the magnitude of the object (e.g. from pheno_ut()) is smaller than the\n"
"limiting magnitude dret[0], the object is visible. Side effect: geopos\n"
"becomes the observer position for topocentric calculations, as with\n"
"set_topo().\n"
"\n"
"Args:\n"
"    tjdut (float): time, Julian day UT.\n"
"    geopos (sequence of 3 float): geographic position, as for\n"
"        heliacal_ut().\n"
"    atmo (sequence of 4 float): atmospheric conditions, as for\n"
"        heliacal_ut().\n"
"    observer (sequence of 6 float): the observer, as for heliacal_ut().\n"
"    objname (str): name of a planet (not the Sun) or a fixed star, as for\n"
"        heliacal_ut().\n"
"    flags (int): bit flags, as for heliacal_ut().\n"
"\n"
"Returns:\n"
"    swisseph.Result: the tuple (res, dret)\n"
"        res (int): -2 if the object is below the horizon (then dret[0] is\n"
"            -100 and serr holds a message); otherwise 0 for photopic\n"
"            vision, or a combination of 1 (SE_SCOTOPIC_FLAG, scotopic\n"
"            vision) and 2 (SE_MIXEDOPIC_FLAG, near the limit between\n"
"            photopic and scotopic vision).\n"
"        dret (tuple of 10 float):\n"
"            0: limiting visual magnitude; the object is visible if this is\n"
"               greater than its magnitude;\n"
"            1: altitude of the object, degrees;\n"
"            2: azimuth of the object, degrees;\n"
"            3: altitude of the Sun, degrees (-90 with\n"
"               SE_HELFLAG_VISLIM_DARK);\n"
"            4: azimuth of the Sun, degrees;\n"
"            5: altitude of the Moon, degrees (-90 with\n"
"               SE_HELFLAG_VISLIM_DARK or SE_HELFLAG_VISLIM_NOMOON, or if\n"
"               the object is the Moon);\n"
"            6: azimuth of the Moon, degrees;\n"
"            7: magnitude of the object;\n"
"            8, 9: unused (0).\n"
"    The attribute serr of the result holds a warning, or \"\" if there is\n"
"    none.\n"
"\n"
"Raises:\n"
"    swisseph.Error: on an error, e.g. objname \"sun\" or an unknown star.\n"
"    TypeError: if geopos, atmo or observer is not a sequence of at least 3,\n"
"        4 or 6 numbers.\n"
"\n"
"Example:\n"
"    >>> zurich = (8.55, 47.37, 400)\n"
"    >>> atmo, observer = (1013.25, 15, 50, 0), (36, 1, 0, 0, 0, 0)\n"
"    >>> res, dret = swe.vis_limit_mag(2460760.7, zurich, atmo, observer,\n"
"    ...     \"venus\", swe.SEFLG_SWIEPH)\n"
"    >>> visible = dret[0] > dret[7]");

static PyObject * pyswe_vis_limit_mag FUNCARGS_KEYWDS
{
    double jd, geopos[3], atmo[4], observ[6], dres;
    double dret[10] = {0,0,0,0,0,0,0,0,0,0};
    char err[256] = {0}, *obj;
    char objname[256] = {0}; /* private copy of obj, see below */
    int i, flg;
    PyObject *o1, *o2, *o3;
    static char *kwlist[] = {"tjdut", "geopos", "atmo", "observer", "objname",
                             "flags", NULL};
    if (!PyArg_ParseTupleAndKeywords(args, kwds, "dOOOsi", kwlist, &jd, &o1,
                                     &o2, &o3, &obj, &flg))
        return NULL;
    /* extract geopos */
    i = py_seq2d(o1, 3, geopos, err);
    if (i > 0)
        return i > 3 ? NULL : PyErr_Format(PyExc_TypeError,
                                    "swisseph.vis_limit_mag: geopos: %s", err);
    /* extract atmo */
    i = py_seq2d(o2, 4, atmo, err);
    if (i > 0)
        return i > 3 ? NULL : PyErr_Format(PyExc_TypeError,
                                    "swisseph.vis_limit_mag: atmo: %s", err);
    /* extract observer */
    i = py_seq2d(o3, 6, observ, err);
    if (i > 0)
        return i > 3 ? NULL : PyErr_Format(PyExc_TypeError,
                                "swisseph.vis_limit_mag: observer: %s", err);
    /* the C function may change the object name (swe_vis_limit_mag()
     * lowercases it); never let it write into the Python string */
    strncpy(objname, obj, sizeof(objname) - 1);
    /* set topo params */
    if (flg & SEFLG_TOPOCTR)
        swe_set_topo(geopos[0], geopos[1], geopos[2]);
    dres = swe_vis_limit_mag(jd, geopos, atmo, observ, objname, flg, dret, err);
    if (dres != -1)
        return pyswe_result(Py_BuildValue("i(dddddddddd)", (int) dres,dret[0],dret[1],dret[2],
                             dret[3],dret[4],dret[5],dret[6],
                             dret[7],dret[8],dret[9]), err);
    return PyErr_Format(pyswe_Error, "swisseph.vis_limit_mag: %s", err);
}


/* Methods */
static struct PyMethodDef pyswe_methods[] = {
    {"azalt", (PyCFunction) pyswe_azalt,
        METH_VARARGS|METH_KEYWORDS, pyswe_azalt__doc__},
    {"azalt_rev", (PyCFunction) pyswe_azalt_rev,
        METH_VARARGS|METH_KEYWORDS, pyswe_azalt_rev__doc__},
    {"calc", (PyCFunction) pyswe_calc,
        METH_VARARGS|METH_KEYWORDS, pyswe_calc__doc__},
    {"calc_pctr", (PyCFunction) pyswe_calc_pctr,
        METH_VARARGS|METH_KEYWORDS, pyswe_calc_pctr__doc__},
    {"calc_ut", (PyCFunction) pyswe_calc_ut,
        METH_VARARGS|METH_KEYWORDS, pyswe_calc_ut__doc__},
    {"close", (PyCFunction) pyswe_close,
        METH_NOARGS, pyswe_close__doc__},
    {"cotrans", (PyCFunction) pyswe_cotrans,
        METH_VARARGS|METH_KEYWORDS, pyswe_cotrans__doc__},
    {"cotrans_sp", (PyCFunction) pyswe_cotrans_sp,
        METH_VARARGS|METH_KEYWORDS, pyswe_cotrans_sp__doc__},
    {"cs2degstr", (PyCFunction) pyswe_cs2degstr,
        METH_VARARGS|METH_KEYWORDS, pyswe_cs2degstr__doc__},
    {"cs2lonlatstr", (PyCFunction) pyswe_cs2lonlatstr,
        METH_VARARGS|METH_KEYWORDS, pyswe_cs2lonlatstr__doc__},
    {"cs2timestr", (PyCFunction) pyswe_cs2timestr,
        METH_VARARGS|METH_KEYWORDS, pyswe_cs2timestr__doc__},
    {"csnorm", (PyCFunction) pyswe_csnorm,
        METH_VARARGS|METH_KEYWORDS, pyswe_csnorm__doc__},
    {"csroundsec", (PyCFunction) pyswe_csroundsec,
        METH_VARARGS|METH_KEYWORDS, pyswe_csroundsec__doc__},
    {"d2l", (PyCFunction) pyswe_d2l,
        METH_VARARGS|METH_KEYWORDS, pyswe_d2l__doc__},
    {"date_conversion", (PyCFunction) pyswe_date_conversion,
        METH_VARARGS|METH_KEYWORDS, pyswe_date_conversion__doc__},
    {"day_of_week", (PyCFunction) pyswe_day_of_week,
        METH_VARARGS|METH_KEYWORDS, pyswe_day_of_week__doc__},
    {"deg_midp", (PyCFunction) pyswe_deg_midp,
        METH_VARARGS|METH_KEYWORDS, pyswe_deg_midp__doc__},
    {"degnorm", (PyCFunction) pyswe_degnorm,
        METH_VARARGS|METH_KEYWORDS, pyswe_degnorm__doc__},
    {"deltat", (PyCFunction) pyswe_deltat,
        METH_VARARGS|METH_KEYWORDS, pyswe_deltat__doc__},
    {"deltat_ex", (PyCFunction) pyswe_deltat_ex,
        METH_VARARGS|METH_KEYWORDS, pyswe_deltat_ex__doc__},
    {"difcs2n", (PyCFunction) pyswe_difcs2n,
        METH_VARARGS|METH_KEYWORDS, pyswe_difcs2n__doc__},
    {"difcsn", (PyCFunction) pyswe_difcsn,
        METH_VARARGS|METH_KEYWORDS, pyswe_difcsn__doc__},
    {"difdeg2n", (PyCFunction) pyswe_difdeg2n,
        METH_VARARGS|METH_KEYWORDS, pyswe_difdeg2n__doc__},
    {"difdegn", (PyCFunction) pyswe_difdegn,
        METH_VARARGS|METH_KEYWORDS, pyswe_difdegn__doc__},
    {"difrad2n", (PyCFunction) pyswe_difrad2n,
        METH_VARARGS|METH_KEYWORDS, pyswe_difrad2n__doc__},
    {"fixstar", (PyCFunction) pyswe_fixstar,
        METH_VARARGS|METH_KEYWORDS, pyswe_fixstar__doc__},
    {"fixstar2", (PyCFunction) pyswe_fixstar2,
        METH_VARARGS|METH_KEYWORDS, pyswe_fixstar2__doc__},
    {"fixstar2_mag", (PyCFunction) pyswe_fixstar2_mag,
        METH_VARARGS|METH_KEYWORDS, pyswe_fixstar2_mag__doc__},
    {"fixstar2_ut", (PyCFunction) pyswe_fixstar2_ut,
        METH_VARARGS|METH_KEYWORDS, pyswe_fixstar2_ut__doc__},
    {"fixstar_mag", (PyCFunction) pyswe_fixstar_mag,
        METH_VARARGS|METH_KEYWORDS, pyswe_fixstar_mag__doc__},
    {"fixstar_ut", (PyCFunction) pyswe_fixstar_ut,
        METH_VARARGS|METH_KEYWORDS, pyswe_fixstar_ut__doc__},
    {"gauquelin_sector", (PyCFunction) pyswe_gauquelin_sector,
        METH_VARARGS|METH_KEYWORDS, pyswe_gauquelin_sector__doc__},
    {"get_ayanamsa", (PyCFunction) pyswe_get_ayanamsa,
        METH_VARARGS|METH_KEYWORDS, pyswe_get_ayanamsa__doc__},
    {"get_ayanamsa_ex", (PyCFunction) pyswe_get_ayanamsa_ex,
        METH_VARARGS|METH_KEYWORDS, pyswe_get_ayanamsa_ex__doc__},
    {"get_ayanamsa_ex_ut", (PyCFunction) pyswe_get_ayanamsa_ex_ut,
        METH_VARARGS|METH_KEYWORDS, pyswe_get_ayanamsa_ex_ut__doc__},
    {"get_ayanamsa_name", (PyCFunction) pyswe_get_ayanamsa_name,
        METH_VARARGS|METH_KEYWORDS, pyswe_get_ayanamsa_name__doc__},
    {"get_ayanamsa_ut", (PyCFunction) pyswe_get_ayanamsa_ut,
        METH_VARARGS|METH_KEYWORDS, pyswe_get_ayanamsa_ut__doc__},
    {"get_current_file_data", (PyCFunction) pyswe_get_current_file_data,
        METH_VARARGS|METH_KEYWORDS, pyswe_get_current_file_data__doc__},
    {"get_library_path", (PyCFunction) pyswe_get_library_path,
        METH_NOARGS, pyswe_get_library_path__doc__},
    {"get_orbital_elements", (PyCFunction) pyswe_get_orbital_elements,
        METH_VARARGS|METH_KEYWORDS, pyswe_get_orbital_elements__doc__},
    {"get_planet_name", (PyCFunction) pyswe_get_planet_name,
        METH_VARARGS|METH_KEYWORDS, pyswe_get_planet_name__doc__},
    {"get_tid_acc", (PyCFunction) pyswe_get_tid_acc,
        METH_NOARGS, pyswe_get_tid_acc__doc__},
    {"heliacal_pheno_ut", (PyCFunction) pyswe_heliacal_pheno_ut,
        METH_VARARGS|METH_KEYWORDS, pyswe_heliacal_pheno_ut__doc__},
    {"heliacal_ut", (PyCFunction) pyswe_heliacal_ut,
        METH_VARARGS|METH_KEYWORDS, pyswe_heliacal_ut__doc__},
    {"helio_cross", (PyCFunction) pyswe_helio_cross,
        METH_VARARGS|METH_KEYWORDS, pyswe_helio_cross__doc__},
    {"helio_cross_ut", (PyCFunction) pyswe_helio_cross_ut,
        METH_VARARGS|METH_KEYWORDS, pyswe_helio_cross_ut__doc__},
    {"house_name", (PyCFunction) pyswe_house_name,
        METH_VARARGS|METH_KEYWORDS, pyswe_house_name__doc__},
    {"house_pos", (PyCFunction) pyswe_house_pos,
        METH_VARARGS|METH_KEYWORDS, pyswe_house_pos__doc__},
    {"houses", (PyCFunction) pyswe_houses,
        METH_VARARGS|METH_KEYWORDS, pyswe_houses__doc__},
    {"houses_armc", (PyCFunction) pyswe_houses_armc,
        METH_VARARGS|METH_KEYWORDS, pyswe_houses_armc__doc__},
    {"houses_armc_ex2", (PyCFunction) pyswe_houses_armc_ex2,
        METH_VARARGS|METH_KEYWORDS, pyswe_houses_armc_ex2__doc__},
    {"houses_ex", (PyCFunction) pyswe_houses_ex,
        METH_VARARGS|METH_KEYWORDS, pyswe_houses_ex__doc__},
    {"houses_ex2", (PyCFunction) pyswe_houses_ex2,
        METH_VARARGS|METH_KEYWORDS, pyswe_houses_ex2__doc__},
    {"jdet_to_utc", (PyCFunction) pyswe_jdet_to_utc,
        METH_VARARGS|METH_KEYWORDS, pyswe_jdet_to_utc__doc__},
    {"jdut1_to_utc", (PyCFunction) pyswe_jdut1_to_utc,
        METH_VARARGS|METH_KEYWORDS, pyswe_jdut1_to_utc__doc__},
    {"julday", (PyCFunction) pyswe_julday,
        METH_VARARGS|METH_KEYWORDS, pyswe_julday__doc__},
    {"lat_to_lmt", (PyCFunction) pyswe_lat_to_lmt,
        METH_VARARGS|METH_KEYWORDS, pyswe_lat_to_lmt__doc__},
    {"lmt_to_lat", (PyCFunction) pyswe_lmt_to_lat,
        METH_VARARGS|METH_KEYWORDS, pyswe_lmt_to_lat__doc__},
    {"lun_eclipse_how", (PyCFunction) pyswe_lun_eclipse_how,
        METH_VARARGS|METH_KEYWORDS, pyswe_lun_eclipse_how__doc__},
    {"lun_eclipse_when", (PyCFunction) pyswe_lun_eclipse_when,
        METH_VARARGS|METH_KEYWORDS, pyswe_lun_eclipse_when__doc__},
    {"lun_eclipse_when_loc", (PyCFunction) pyswe_lun_eclipse_when_loc,
        METH_VARARGS|METH_KEYWORDS, pyswe_lun_eclipse_when_loc__doc__},
    {"lun_occult_when_glob", (PyCFunction) pyswe_lun_occult_when_glob,
        METH_VARARGS|METH_KEYWORDS, pyswe_lun_occult_when_glob__doc__},
    {"lun_occult_when_loc", (PyCFunction) pyswe_lun_occult_when_loc,
        METH_VARARGS|METH_KEYWORDS, pyswe_lun_occult_when_loc__doc__},
    {"lun_occult_where", (PyCFunction) pyswe_lun_occult_where,
        METH_VARARGS|METH_KEYWORDS, pyswe_lun_occult_where__doc__},
    {"mooncross", (PyCFunction) pyswe_mooncross,
        METH_VARARGS|METH_KEYWORDS, pyswe_mooncross__doc__},
    {"mooncross_node", (PyCFunction) pyswe_mooncross_node,
        METH_VARARGS|METH_KEYWORDS, pyswe_mooncross_node__doc__},
    {"mooncross_node_ut", (PyCFunction) pyswe_mooncross_node_ut,
        METH_VARARGS|METH_KEYWORDS, pyswe_mooncross_node_ut__doc__},
    {"mooncross_ut", (PyCFunction) pyswe_mooncross_ut,
        METH_VARARGS|METH_KEYWORDS, pyswe_mooncross_ut__doc__},
    {"nod_aps", (PyCFunction) pyswe_nod_aps,
        METH_VARARGS|METH_KEYWORDS, pyswe_nod_aps__doc__},
    {"nod_aps_ut", (PyCFunction) pyswe_nod_aps_ut,
        METH_VARARGS|METH_KEYWORDS, pyswe_nod_aps_ut__doc__},
    {"orbit_max_min_true_distance", (PyCFunction) pyswe_orbit_max_min_true_distance,
        METH_VARARGS|METH_KEYWORDS, pyswe_orbit_max_min_true_distance__doc__},
    {"pheno", (PyCFunction) pyswe_pheno,
        METH_VARARGS|METH_KEYWORDS, pyswe_pheno__doc__},
    {"pheno_ut", (PyCFunction) pyswe_pheno_ut,
        METH_VARARGS|METH_KEYWORDS, pyswe_pheno_ut__doc__},
    {"rad_midp", (PyCFunction) pyswe_rad_midp,
        METH_VARARGS|METH_KEYWORDS, pyswe_rad_midp__doc__},
    {"radnorm", (PyCFunction) pyswe_radnorm,
        METH_VARARGS|METH_KEYWORDS, pyswe_radnorm__doc__},
    {"refrac", (PyCFunction) pyswe_refrac,
        METH_VARARGS|METH_KEYWORDS, pyswe_refrac__doc__},
    {"refrac_extended", (PyCFunction) pyswe_refrac_extended,
        METH_VARARGS|METH_KEYWORDS, pyswe_refrac_extended__doc__},
    {"revjul", (PyCFunction) pyswe_revjul,
        METH_VARARGS|METH_KEYWORDS, pyswe_revjul__doc__},
    {"rise_trans", (PyCFunction) pyswe_rise_trans,
        METH_VARARGS|METH_KEYWORDS, pyswe_rise_trans__doc__},
    {"rise_trans_true_hor", (PyCFunction) pyswe_rise_trans_true_hor,
        METH_VARARGS|METH_KEYWORDS, pyswe_rise_trans_true_hor__doc__},
    {"set_delta_t_userdef", (PyCFunction) pyswe_set_delta_t_userdef,
        METH_VARARGS|METH_KEYWORDS, pyswe_set_delta_t_userdef__doc__},
    {"set_ephe_path", (PyCFunction) pyswe_set_ephe_path,
        METH_VARARGS|METH_KEYWORDS, pyswe_set_ephe_path__doc__},
    {"set_jpl_file", (PyCFunction) pyswe_set_jpl_file,
        METH_VARARGS|METH_KEYWORDS, pyswe_set_jpl_file__doc__},
    {"set_lapse_rate", (PyCFunction) pyswe_set_lapse_rate,
        METH_VARARGS|METH_KEYWORDS, pyswe_set_lapse_rate__doc__},
    {"set_sid_mode", (PyCFunction) pyswe_set_sid_mode,
        METH_VARARGS|METH_KEYWORDS, pyswe_set_sid_mode__doc__},
    {"set_tid_acc", (PyCFunction) pyswe_set_tid_acc,
        METH_VARARGS|METH_KEYWORDS, pyswe_set_tid_acc__doc__},
    {"set_topo", (PyCFunction) pyswe_set_topo,
        METH_VARARGS|METH_KEYWORDS, pyswe_set_topo__doc__},
    {"sidtime", (PyCFunction) pyswe_sidtime,
        METH_VARARGS|METH_KEYWORDS, pyswe_sidtime__doc__},
    {"sidtime0", (PyCFunction) pyswe_sidtime0,
        METH_VARARGS|METH_KEYWORDS, pyswe_sidtime0__doc__},
    {"sol_eclipse_how", (PyCFunction) pyswe_sol_eclipse_how,
        METH_VARARGS|METH_KEYWORDS, pyswe_sol_eclipse_how__doc__},
    {"sol_eclipse_when_glob", (PyCFunction) pyswe_sol_eclipse_when_glob,
        METH_VARARGS|METH_KEYWORDS, pyswe_sol_eclipse_when_glob__doc__},
    {"sol_eclipse_when_loc", (PyCFunction) pyswe_sol_eclipse_when_loc,
        METH_VARARGS|METH_KEYWORDS, pyswe_sol_eclipse_when_loc__doc__},
    {"sol_eclipse_where", (PyCFunction) pyswe_sol_eclipse_where,
        METH_VARARGS|METH_KEYWORDS, pyswe_sol_eclipse_where__doc__},
    {"solcross", (PyCFunction) pyswe_solcross,
        METH_VARARGS|METH_KEYWORDS, pyswe_solcross__doc__},
    {"solcross_ut", (PyCFunction) pyswe_solcross_ut,
        METH_VARARGS|METH_KEYWORDS, pyswe_solcross_ut__doc__},
    {"split_deg", (PyCFunction) pyswe_split_deg,
        METH_VARARGS|METH_KEYWORDS, pyswe_split_deg__doc__},
    {"time_equ", (PyCFunction) pyswe_time_equ,
        METH_VARARGS|METH_KEYWORDS, pyswe_time_equ__doc__},
    {"utc_time_zone", (PyCFunction) pyswe_utc_time_zone,
        METH_VARARGS|METH_KEYWORDS, pyswe_utc_time_zone__doc__},
    {"utc_to_jd", (PyCFunction) pyswe_utc_to_jd,
        METH_VARARGS|METH_KEYWORDS, pyswe_utc_to_jd__doc__},
    {"vis_limit_mag", (PyCFunction) pyswe_vis_limit_mag,
        METH_VARARGS|METH_KEYWORDS, pyswe_vis_limit_mag__doc__},
    {NULL, (PyCFunction) NULL, 0, NULL}
};


#if PYSWE_AUTO_SET_EPHE_PATH
PyDoc_STRVAR(pyswe_module_documentation,
"pyswisseph3: Python extension to Swiss Ephemeris 3 by Astrodienst.\n\n"
"Constants have the names of the Swiss Ephemeris C library, e.g. SE_SUN,\n"
"SEFLG_SPEED, SE_GREG_CAL. The shorter names of pyswisseph (SUN, FLG_SPEED,\n"
"GREG_CAL) remain available for compatibility.\n\n"
"Import of this extension module does automagicaly set the ephemeris path"
" to \"" PYSWE_DEFAULT_EPHE_PATH "\".\n\n"
"    Repository: https://github.com/aloistr/pyswisseph3\n"
"    Swiss Ephemeris: https://www.astro.com/swisseph/\n"
"    PyPI: https://pypi.org/project/pyswisseph3/");
#else /* no auto set ephe path */
PyDoc_STRVAR(pyswe_module_documentation,
"pyswisseph3: Python extension to Swiss Ephemeris 3 by Astrodienst.\n\n"
"Constants have the names of the Swiss Ephemeris C library, e.g. SE_SUN,\n"
"SEFLG_SPEED, SE_GREG_CAL. The shorter names of pyswisseph (SUN, FLG_SPEED,\n"
"GREG_CAL) remain available for compatibility.\n\n"
"    Repository: https://github.com/aloistr/pyswisseph3\n"
"    Swiss Ephemeris: https://www.astro.com/swisseph/\n"
"    PyPI: https://pypi.org/project/pyswisseph3/");
#endif

struct PyModuleDef pyswe_module =
{
    PyModuleDef_HEAD_INIT,
    "swisseph", /* module name */
    pyswe_module_documentation, /* module docstring */
    -1, /* size of per-interpreter state of the module,
        or -1 if the module keeps state in global variables. */
    pyswe_methods
};

PyMODINIT_FUNC PyInit_swisseph(void)
{
    PyObject *m;
    char buf[256]; /* for swe_version */

    memset(buf, 0, sizeof(char) * 256);

    m = PyModule_Create(&pyswe_module);
    if (m == NULL)
        Py_FatalError("Can't create module swisseph!");

    /* Initialize exception */
    pyswe_Error = PyErr_NewException("swisseph.Error", NULL, NULL);
    Py_INCREF(pyswe_Error);
    PyModule_AddObject(m, "Error", pyswe_Error);

    /* Result types with the attribute serr */
    pyswe_Result = pyswe_make_result_type("Result",
        (PyObject *) &PyTuple_Type,
        "Tuple result of a function, with the attribute serr: the warning"
        " text of the C function, or an empty string.");
    pyswe_FloatResult = pyswe_make_result_type("FloatResult",
        (PyObject *) &PyFloat_Type,
        "Float result of a function, with the attribute serr: the warning"
        " text of the C function, or an empty string.");
    if (pyswe_Result == NULL || pyswe_FloatResult == NULL)
        Py_FatalError("Can't create result types of module swisseph!");
    Py_INCREF(pyswe_Result);
    PyModule_AddObject(m, "Result", pyswe_Result);
    Py_INCREF(pyswe_FloatResult);
    PyModule_AddObject(m, "FloatResult", pyswe_FloatResult);

    /* Constants */

    PYSWE_FLOAT(m, "AUNIT_TO_KM", SE_AUNIT_TO_KM);
    PYSWE_FLOAT(m, "AUNIT_TO_LIGHTYEAR", SE_AUNIT_TO_LIGHTYEAR);
    PYSWE_FLOAT(m, "AUNIT_TO_PARSEC", SE_AUNIT_TO_PARSEC);

    PYSWE_INT(m, "JUL_CAL", SE_JUL_CAL);
    PYSWE_INT(m, "GREG_CAL", SE_GREG_CAL);

    PYSWE_INT(m, "ECL_NUT", SE_ECL_NUT);
    PYSWE_INT(m, "SUN", SE_SUN);
    PYSWE_INT(m, "MOON", SE_MOON);
    PYSWE_INT(m, "MERCURY", SE_MERCURY);
    PYSWE_INT(m, "VENUS", SE_VENUS);
    PYSWE_INT(m, "MARS", SE_MARS);
    PYSWE_INT(m, "JUPITER", SE_JUPITER);
    PYSWE_INT(m, "SATURN", SE_SATURN);
    PYSWE_INT(m, "URANUS", SE_URANUS);
    PYSWE_INT(m, "NEPTUNE", SE_NEPTUNE);
    PYSWE_INT(m, "PLUTO", SE_PLUTO);
    PYSWE_INT(m, "MEAN_NODE", SE_MEAN_NODE);
    PYSWE_INT(m, "TRUE_NODE", SE_TRUE_NODE);
    PYSWE_INT(m, "MEAN_APOG", SE_MEAN_APOG);
    PYSWE_INT(m, "OSCU_APOG", SE_OSCU_APOG);
    PYSWE_INT(m, "EARTH", SE_EARTH);
    PYSWE_INT(m, "CHIRON", SE_CHIRON);
    PYSWE_INT(m, "PHOLUS", SE_PHOLUS);
    PYSWE_INT(m, "CERES", SE_CERES);
    PYSWE_INT(m, "PALLAS", SE_PALLAS);
    PYSWE_INT(m, "JUNO", SE_JUNO);
    PYSWE_INT(m, "VESTA", SE_VESTA);
    PYSWE_INT(m, "INTP_APOG", SE_INTP_APOG);
    PYSWE_INT(m, "INTP_PERG", SE_INTP_PERG);

    PYSWE_INT(m, "NPLANETS", SE_NPLANETS);

    PYSWE_INT(m, "PLMOON_OFFSET", SE_PLMOON_OFFSET);
    PYSWE_INT(m, "AST_OFFSET", SE_AST_OFFSET);
    PYSWE_INT(m, "VARUNA", SE_VARUNA);
    PYSWE_INT(m, "FICT_OFFSET", SE_FICT_OFFSET);
    PYSWE_INT(m, "FICT_OFFSET_1", SE_FICT_OFFSET_1);
    PYSWE_INT(m, "FICT_MAX", SE_FICT_MAX);
    PYSWE_INT(m, "NFICT_ELEM", SE_NFICT_ELEM);
    PYSWE_INT(m, "COMET_OFFSET", SE_COMET_OFFSET);
    PYSWE_INT(m, "NALL_NAT_POINTS", SE_NALL_NAT_POINTS);

    PYSWE_INT(m, "CUPIDO", SE_CUPIDO);
    PYSWE_INT(m, "HADES", SE_HADES);
    PYSWE_INT(m, "ZEUS", SE_ZEUS);
    PYSWE_INT(m, "KRONOS", SE_KRONOS);
    PYSWE_INT(m, "APOLLON", SE_APOLLON);
    PYSWE_INT(m, "ADMETOS", SE_ADMETOS);
    PYSWE_INT(m, "VULKANUS", SE_VULKANUS);
    PYSWE_INT(m, "POSEIDON", SE_POSEIDON);

    PYSWE_INT(m, "ISIS", SE_ISIS);
    PYSWE_INT(m, "NIBIRU", SE_NIBIRU);
    PYSWE_INT(m, "HARRINGTON", SE_HARRINGTON);
    PYSWE_INT(m, "NEPTUNE_LEVERRIER", SE_NEPTUNE_LEVERRIER);
    PYSWE_INT(m, "NEPTUNE_ADAMS", SE_NEPTUNE_ADAMS);
    PYSWE_INT(m, "PLUTO_LOWELL", SE_PLUTO_LOWELL);
    PYSWE_INT(m, "PLUTO_PICKERING", SE_PLUTO_PICKERING);
    PYSWE_INT(m, "VULCAN", SE_VULCAN);
    PYSWE_INT(m, "WHITE_MOON", SE_WHITE_MOON);
    PYSWE_INT(m, "PROSERPINA", SE_PROSERPINA);
    PYSWE_INT(m, "WALDEMATH", SE_WALDEMATH);

    PYSWE_INT(m, "FIXSTAR", SE_FIXSTAR);

    PYSWE_INT(m, "ASC", SE_ASC);
    PYSWE_INT(m, "MC", SE_MC);
    PYSWE_INT(m, "ARMC", SE_ARMC);
    PYSWE_INT(m, "VERTEX", SE_VERTEX);
    PYSWE_INT(m, "EQUASC", SE_EQUASC);
    PYSWE_INT(m, "COASC1", SE_COASC1);
    PYSWE_INT(m, "COASC2", SE_COASC2);
    PYSWE_INT(m, "POLASC", SE_POLASC);
    PYSWE_INT(m, "NASCMC", SE_NASCMC);

    PYSWE_INT(m, "FLG_JPLEPH", SEFLG_JPLEPH);
    PYSWE_INT(m, "FLG_SWIEPH", SEFLG_SWIEPH);
    PYSWE_INT(m, "FLG_MOSEPH", SEFLG_MOSEPH);

    PYSWE_INT(m, "FLG_HELCTR", SEFLG_HELCTR);
    PYSWE_INT(m, "FLG_TRUEPOS", SEFLG_TRUEPOS);
    PYSWE_INT(m, "FLG_J2000", SEFLG_J2000);
    PYSWE_INT(m, "FLG_NONUT", SEFLG_NONUT);
    PYSWE_INT(m, "FLG_SPEED3", SEFLG_SPEED3);
    PYSWE_INT(m, "FLG_SPEED", SEFLG_SPEED);
    PYSWE_INT(m, "FLG_NOGDEFL", SEFLG_NOGDEFL);
    PYSWE_INT(m, "FLG_NOABERR", SEFLG_NOABERR);
    PYSWE_INT(m, "FLG_ASTROMETRIC", SEFLG_ASTROMETRIC);
    PYSWE_INT(m, "FLG_EQUATORIAL", SEFLG_EQUATORIAL);
    PYSWE_INT(m, "FLG_XYZ", SEFLG_XYZ);
    PYSWE_INT(m, "FLG_RADIANS", SEFLG_RADIANS);
    PYSWE_INT(m, "FLG_BARYCTR", SEFLG_BARYCTR);
    PYSWE_INT(m, "FLG_TOPOCTR", SEFLG_TOPOCTR);
    PYSWE_INT(m, "FLG_ORBEL_AA", SEFLG_ORBEL_AA);
    PYSWE_INT(m, "FLG_TROPICAL", SEFLG_TROPICAL);
    PYSWE_INT(m, "FLG_SIDEREAL", SEFLG_SIDEREAL);
    PYSWE_INT(m, "FLG_ICRS", SEFLG_ICRS);
    PYSWE_INT(m, "FLG_DPSIDEPS_1980", SEFLG_DPSIDEPS_1980);
    PYSWE_INT(m, "FLG_JPLHOR", SEFLG_JPLHOR);
    PYSWE_INT(m, "FLG_JPLHOR_APPROX", SEFLG_JPLHOR_APPROX);
    PYSWE_INT(m, "FLG_CENTER_BODY", SEFLG_CENTER_BODY);
    PYSWE_INT(m, "FLG_TEST_PLMOON", SEFLG_TEST_PLMOON);

    PYSWE_INT(m, "SIDBITS", SE_SIDBITS);
    PYSWE_INT(m, "SIDBIT_ECL_T0", SE_SIDBIT_ECL_T0);
    PYSWE_INT(m, "SIDBIT_SSY_PLANE", SE_SIDBIT_SSY_PLANE);
    PYSWE_INT(m, "SIDBIT_USER_UT", SE_SIDBIT_USER_UT);
    PYSWE_INT(m, "SIDBIT_ECL_DATE", SE_SIDBIT_ECL_DATE);
    PYSWE_INT(m, "SIDBIT_NO_PREC_OFFSET", SE_SIDBIT_NO_PREC_OFFSET);
    PYSWE_INT(m, "SIDBIT_PREC_ORIG", SE_SIDBIT_PREC_ORIG);

    PYSWE_INT(m, "SIDM_FAGAN_BRADLEY", SE_SIDM_FAGAN_BRADLEY);
    PYSWE_INT(m, "SIDM_LAHIRI", SE_SIDM_LAHIRI);
    PYSWE_INT(m, "SIDM_DELUCE", SE_SIDM_DELUCE);
    PYSWE_INT(m, "SIDM_RAMAN", SE_SIDM_RAMAN);
    PYSWE_INT(m, "SIDM_USHASHASHI", SE_SIDM_USHASHASHI);
    PYSWE_INT(m, "SIDM_KRISHNAMURTI", SE_SIDM_KRISHNAMURTI);
    PYSWE_INT(m, "SIDM_DJWHAL_KHUL", SE_SIDM_DJWHAL_KHUL);
    PYSWE_INT(m, "SIDM_YUKTESHWAR", SE_SIDM_YUKTESHWAR);
    PYSWE_INT(m, "SIDM_JN_BHASIN", SE_SIDM_JN_BHASIN);
    PYSWE_INT(m, "SIDM_BABYL_KUGLER1", SE_SIDM_BABYL_KUGLER1);
    PYSWE_INT(m, "SIDM_BABYL_KUGLER2", SE_SIDM_BABYL_KUGLER2);
    PYSWE_INT(m, "SIDM_BABYL_KUGLER3", SE_SIDM_BABYL_KUGLER3);
    PYSWE_INT(m, "SIDM_BABYL_HUBER", SE_SIDM_BABYL_HUBER);
    PYSWE_INT(m, "SIDM_BABYL_ETPSC", SE_SIDM_BABYL_ETPSC);
    PYSWE_INT(m, "SIDM_ALDEBARAN_15TAU", SE_SIDM_ALDEBARAN_15TAU);
    PYSWE_INT(m, "SIDM_HIPPARCHOS", SE_SIDM_HIPPARCHOS);
    PYSWE_INT(m, "SIDM_SASSANIAN", SE_SIDM_SASSANIAN);
    PYSWE_INT(m, "SIDM_GALCENT_0SAG", SE_SIDM_GALCENT_0SAG);
    PYSWE_INT(m, "SIDM_J2000", SE_SIDM_J2000);
    PYSWE_INT(m, "SIDM_J1900", SE_SIDM_J1900);
    PYSWE_INT(m, "SIDM_B1950", SE_SIDM_B1950);
    PYSWE_INT(m, "SIDM_SURYASIDDHANTA", SE_SIDM_SURYASIDDHANTA);
    PYSWE_INT(m, "SIDM_SURYASIDDHANTA_MSUN", SE_SIDM_SURYASIDDHANTA_MSUN);
    PYSWE_INT(m, "SIDM_ARYABHATA", SE_SIDM_ARYABHATA);
    PYSWE_INT(m, "SIDM_ARYABHATA_MSUN", SE_SIDM_ARYABHATA_MSUN);
    PYSWE_INT(m, "SIDM_SS_REVATI", SE_SIDM_SS_REVATI);
    PYSWE_INT(m, "SIDM_SS_CITRA", SE_SIDM_SS_CITRA);
    PYSWE_INT(m, "SIDM_TRUE_CITRA", SE_SIDM_TRUE_CITRA);
    PYSWE_INT(m, "SIDM_TRUE_REVATI", SE_SIDM_TRUE_REVATI);
    PYSWE_INT(m, "SIDM_TRUE_PUSHYA", SE_SIDM_TRUE_PUSHYA);
    PYSWE_INT(m, "SIDM_GALCENT_RGILBRAND", SE_SIDM_GALCENT_RGILBRAND);
    PYSWE_INT(m, "SIDM_GALEQU_IAU1958", SE_SIDM_GALEQU_IAU1958);
    PYSWE_INT(m, "SIDM_GALEQU_TRUE", SE_SIDM_GALEQU_TRUE);
    PYSWE_INT(m, "SIDM_GALEQU_MULA", SE_SIDM_GALEQU_MULA);
    PYSWE_INT(m, "SIDM_GALALIGN_MARDYKS", SE_SIDM_GALALIGN_MARDYKS);
    PYSWE_INT(m, "SIDM_TRUE_MULA", SE_SIDM_TRUE_MULA);
    PYSWE_INT(m, "SIDM_GALCENT_MULA_WILHELM", SE_SIDM_GALCENT_MULA_WILHELM);
    PYSWE_INT(m, "SIDM_ARYABHATA_522", SE_SIDM_ARYABHATA_522);
    PYSWE_INT(m, "SIDM_BABYL_BRITTON", SE_SIDM_BABYL_BRITTON);
    PYSWE_INT(m, "SIDM_TRUE_SHEORAN", SE_SIDM_TRUE_SHEORAN);
    PYSWE_INT(m, "SIDM_GALCENT_COCHRANE", SE_SIDM_GALCENT_COCHRANE);
    PYSWE_INT(m, "SIDM_GALEQU_FIORENZA", SE_SIDM_GALEQU_FIORENZA);
    PYSWE_INT(m, "SIDM_VALENS_MOON", SE_SIDM_VALENS_MOON);
    PYSWE_INT(m, "SIDM_LAHIRI_1940", SE_SIDM_LAHIRI_1940);
    PYSWE_INT(m, "SIDM_LAHIRI_VP285", SE_SIDM_LAHIRI_VP285);
    PYSWE_INT(m, "SIDM_KRISHNAMURTI_VP291", SE_SIDM_KRISHNAMURTI_VP291);
    PYSWE_INT(m, "SIDM_LAHIRI_ICRC", SE_SIDM_LAHIRI_ICRC);
    PYSWE_INT(m, "SIDM_USER", SE_SIDM_USER);

    PYSWE_INT(m, "NSIDM_PREDEF", SE_NSIDM_PREDEF);

    PYSWE_INT(m, "NODBIT_MEAN", SE_NODBIT_MEAN);
    PYSWE_INT(m, "NODBIT_OSCU", SE_NODBIT_OSCU);
    PYSWE_INT(m, "NODBIT_OSCU_BAR", SE_NODBIT_OSCU_BAR);
    PYSWE_INT(m, "NODBIT_FOPOINT", SE_NODBIT_FOPOINT);

    PYSWE_INT(m, "FLG_DEFAULTEPH", SEFLG_DEFAULTEPH);

    PYSWE_INT(m, "MAX_STNAME", SE_MAX_STNAME);

    PYSWE_INT(m, "ECL_CENTRAL", SE_ECL_CENTRAL);
    PYSWE_INT(m, "ECL_NONCENTRAL", SE_ECL_NONCENTRAL);
    PYSWE_INT(m, "ECL_TOTAL", SE_ECL_TOTAL);
    PYSWE_INT(m, "ECL_ANNULAR", SE_ECL_ANNULAR);
    PYSWE_INT(m, "ECL_PARTIAL", SE_ECL_PARTIAL);
    PYSWE_INT(m, "ECL_ANNULAR_TOTAL", SE_ECL_ANNULAR_TOTAL);
    PYSWE_INT(m, "ECL_HYBRID", SE_ECL_HYBRID);
    PYSWE_INT(m, "ECL_PENUMBRAL", SE_ECL_PENUMBRAL);
    PYSWE_INT(m, "ECL_ALLTYPES_SOLAR", SE_ECL_ALLTYPES_SOLAR);
    PYSWE_INT(m, "ECL_ALLTYPES_LUNAR", SE_ECL_ALLTYPES_LUNAR);
    PYSWE_INT(m, "ECL_VISIBLE", SE_ECL_VISIBLE);
    PYSWE_INT(m, "ECL_MAX_VISIBLE", SE_ECL_MAX_VISIBLE);
    PYSWE_INT(m, "ECL_1ST_VISIBLE", SE_ECL_1ST_VISIBLE);
    PYSWE_INT(m, "ECL_PARTBEG_VISIBLE", SE_ECL_PARTBEG_VISIBLE);
    PYSWE_INT(m, "ECL_2ND_VISIBLE", SE_ECL_2ND_VISIBLE);
    PYSWE_INT(m, "ECL_TOTBEG_VISIBLE", SE_ECL_TOTBEG_VISIBLE);
    PYSWE_INT(m, "ECL_3RD_VISIBLE", SE_ECL_3RD_VISIBLE);
    PYSWE_INT(m, "ECL_TOTEND_VISIBLE", SE_ECL_TOTEND_VISIBLE);
    PYSWE_INT(m, "ECL_4TH_VISIBLE", SE_ECL_4TH_VISIBLE);
    PYSWE_INT(m, "ECL_PARTEND_VISIBLE", SE_ECL_PARTEND_VISIBLE);
    PYSWE_INT(m, "ECL_PENUMBBEG_VISIBLE", SE_ECL_PENUMBBEG_VISIBLE);
    PYSWE_INT(m, "ECL_PENUMBEND_VISIBLE", SE_ECL_PENUMBEND_VISIBLE);
    PYSWE_INT(m, "ECL_OCC_BEG_DAYLIGHT", SE_ECL_OCC_BEG_DAYLIGHT);
    PYSWE_INT(m, "ECL_OCC_END_DAYLIGHT", SE_ECL_OCC_END_DAYLIGHT);
    PYSWE_INT(m, "ECL_ONE_TRY", SE_ECL_ONE_TRY);

    PYSWE_INT(m, "CALC_RISE", SE_CALC_RISE);
    PYSWE_INT(m, "CALC_SET", SE_CALC_SET);
    PYSWE_INT(m, "CALC_MTRANSIT", SE_CALC_MTRANSIT);
    PYSWE_INT(m, "CALC_ITRANSIT", SE_CALC_ITRANSIT);
    PYSWE_INT(m, "BIT_DISC_CENTER", SE_BIT_DISC_CENTER);
    PYSWE_INT(m, "BIT_DISC_BOTTOM", SE_BIT_DISC_BOTTOM);
    PYSWE_INT(m, "BIT_NO_REFRACTION", SE_BIT_NO_REFRACTION);
    PYSWE_INT(m, "BIT_CIVIL_TWILIGHT", SE_BIT_CIVIL_TWILIGHT);
    PYSWE_INT(m, "BIT_NAUTIC_TWILIGHT", SE_BIT_NAUTIC_TWILIGHT);
    PYSWE_INT(m, "BIT_ASTRO_TWILIGHT", SE_BIT_ASTRO_TWILIGHT);
    PYSWE_INT(m, "BIT_FIXED_DISC_SIZE", SE_BIT_FIXED_DISC_SIZE);
    PYSWE_INT(m, "BIT_FORCE_SLOW_METHOD", SE_BIT_FORCE_SLOW_METHOD);
    PYSWE_INT(m, "BIT_HINDU_RISING", SE_BIT_HINDU_RISING);
    PYSWE_INT(m, "BIT_GEOCTR_NO_ECL_LAT", SE_BIT_GEOCTR_NO_ECL_LAT);
    PYSWE_INT(m, "BIT_ASTROLOGICAL_RISING", SE_BIT_ASTROLOGICAL_RISING);

    PYSWE_INT(m, "ECL2HOR", SE_ECL2HOR);
    PYSWE_INT(m, "EQU2HOR", SE_EQU2HOR);
    PYSWE_INT(m, "HOR2ECL", SE_HOR2ECL);
    PYSWE_INT(m, "HOR2EQU", SE_HOR2EQU);

    PYSWE_INT(m, "TRUE_TO_APP", SE_TRUE_TO_APP);
    PYSWE_INT(m, "APP_TO_TRUE", SE_APP_TO_TRUE);

    PYSWE_INT(m, "DE_NUMBER", SE_DE_NUMBER);
    PYSWE_STR(m, "FNAME_DE200", SE_FNAME_DE200);
    PYSWE_STR(m, "FNAME_DE403", SE_FNAME_DE403);
    PYSWE_STR(m, "FNAME_DE404", SE_FNAME_DE404);
    PYSWE_STR(m, "FNAME_DE405", SE_FNAME_DE405);
    PYSWE_STR(m, "FNAME_DE406", SE_FNAME_DE406);
    PyModule_AddStringConstant(m, "SE_FNAME_DE431", SE_FNAME_DE431);
    PYSWE_STR(m, "FNAME_DE441", SE_FNAME_DE441);
    PYSWE_STR(m, "FNAME_DFT", SE_FNAME_DFT);
    PYSWE_STR(m, "STARFILE_OLD", SE_STARFILE_OLD);
    PYSWE_STR(m, "STARFILE", SE_STARFILE);
    PYSWE_STR(m, "ASTNAMFILE", SE_ASTNAMFILE);
    PYSWE_STR(m, "FICTFILE", SE_FICTFILE);

    PYSWE_STR(m, "EPHE_PATH", SE_EPHE_PATH);

    PYSWE_INT(m, "SPLIT_DEG_ROUND_SEC", SE_SPLIT_DEG_ROUND_SEC);
    PYSWE_INT(m, "SPLIT_DEG_ROUND_MIN", SE_SPLIT_DEG_ROUND_MIN);
    PYSWE_INT(m, "SPLIT_DEG_ROUND_DEG", SE_SPLIT_DEG_ROUND_DEG);
    PYSWE_INT(m, "SPLIT_DEG_ZODIACAL", SE_SPLIT_DEG_ZODIACAL);
    PYSWE_INT(m, "SPLIT_DEG_NAKSHATRA", SE_SPLIT_DEG_NAKSHATRA);
    PYSWE_INT(m, "SPLIT_DEG_KEEP_SIGN", SE_SPLIT_DEG_KEEP_SIGN);
    PYSWE_INT(m, "SPLIT_DEG_KEEP_DEG", SE_SPLIT_DEG_KEEP_DEG);

    PYSWE_INT(m, "HELIACAL_RISING", SE_HELIACAL_RISING);
    PYSWE_INT(m, "HELIACAL_SETTING", SE_HELIACAL_SETTING);
    PYSWE_INT(m, "EVENING_FIRST", SE_EVENING_FIRST);
    PYSWE_INT(m, "EVENING_LAST", SE_EVENING_LAST);
    PYSWE_INT(m, "MORNING_LAST", SE_MORNING_LAST);
    PYSWE_INT(m, "MORNING_FIRST", SE_MORNING_FIRST);
    PYSWE_INT(m, "ACRONYCHAL_RISING", SE_ACRONYCHAL_RISING);
    PYSWE_INT(m, "COSMICAL_SETTING", SE_COSMICAL_SETTING);
    PYSWE_INT(m, "ACRONYCHAL_SETTING", SE_ACRONYCHAL_SETTING);

    PYSWE_INT(m, "HELFLAG_LONG_SEARCH", SE_HELFLAG_LONG_SEARCH);
    PYSWE_INT(m, "HELFLAG_HIGH_PRECISION", SE_HELFLAG_HIGH_PRECISION);
    PYSWE_INT(m, "HELFLAG_OPTICAL_PARAMS", SE_HELFLAG_OPTICAL_PARAMS);
    PYSWE_INT(m, "HELFLAG_NO_DETAILS", SE_HELFLAG_NO_DETAILS);
    PYSWE_INT(m, "HELFLAG_SEARCH_1_PERIOD", SE_HELFLAG_SEARCH_1_PERIOD);
    PYSWE_INT(m, "HELFLAG_VISLIM_DARK", SE_HELFLAG_VISLIM_DARK);
    PYSWE_INT(m, "HELFLAG_VISLIM_NOMOON", SE_HELFLAG_VISLIM_NOMOON);
    PYSWE_INT(m, "HELFLAG_VISLIM_PHOTOPIC", SE_HELFLAG_VISLIM_PHOTOPIC);
    PYSWE_INT(m, "HELFLAG_VISLIM_SCOTOPIC", SE_HELFLAG_VISLIM_SCOTOPIC);
    PYSWE_INT(m, "HELFLAG_AV", SE_HELFLAG_AV);
    PYSWE_INT(m, "HELFLAG_AVKIND_VR", SE_HELFLAG_AVKIND_VR);
    PYSWE_INT(m, "HELFLAG_AVKIND_PTO", SE_HELFLAG_AVKIND_PTO);
    PYSWE_INT(m, "HELFLAG_AVKIND_MIN7", SE_HELFLAG_AVKIND_MIN7);
    PYSWE_INT(m, "HELFLAG_AVKIND_MIN9", SE_HELFLAG_AVKIND_MIN9);
    PYSWE_INT(m, "HELFLAG_AVKIND", SE_HELFLAG_AVKIND);
    PyModule_AddFloatConstant(m, "TJD_INVALID", TJD_INVALID);
    PYSWE_INT(m, "PHOTOPIC_FLAG", SE_PHOTOPIC_FLAG);
    PYSWE_INT(m, "SCOTOPIC_FLAG", SE_SCOTOPIC_FLAG);
    PYSWE_INT(m, "MIXEDOPIC_FLAG", SE_MIXEDOPIC_FLAG);

    PYSWE_FLOAT(m, "TIDAL_DE200", SE_TIDAL_DE200);
    PYSWE_FLOAT(m, "TIDAL_DE403", SE_TIDAL_DE403);
    PYSWE_FLOAT(m, "TIDAL_DE404", SE_TIDAL_DE404);
    PYSWE_FLOAT(m, "TIDAL_DE405", SE_TIDAL_DE405);
    PYSWE_FLOAT(m, "TIDAL_DE406", SE_TIDAL_DE406);
    PYSWE_FLOAT(m, "TIDAL_DE421", SE_TIDAL_DE421);
    PYSWE_FLOAT(m, "TIDAL_DE422", SE_TIDAL_DE422);
    PYSWE_FLOAT(m, "TIDAL_DE430", SE_TIDAL_DE430);
    PYSWE_FLOAT(m, "TIDAL_DE431", SE_TIDAL_DE431);
    PYSWE_FLOAT(m, "TIDAL_DE441", SE_TIDAL_DE441);
    PYSWE_FLOAT(m, "TIDAL_26", SE_TIDAL_26);
    PYSWE_FLOAT(m, "TIDAL_STEPHENSON_2016", SE_TIDAL_STEPHENSON_2016);
    PYSWE_FLOAT(m, "TIDAL_STEPHENSON_2020", SE_TIDAL_STEPHENSON_2020);
    PYSWE_FLOAT(m, "TIDAL_DEFAULT", SE_TIDAL_DEFAULT);
    PYSWE_INT(m, "TIDAL_AUTOMATIC", SE_TIDAL_AUTOMATIC);
    PYSWE_FLOAT(m, "TIDAL_SWIEPH", SE_TIDAL_SWIEPH);
    PYSWE_FLOAT(m, "TIDAL_JPLEPH", SE_TIDAL_JPLEPH);

    PYSWE_FLOAT(m, "DELTAT_AUTOMATIC", SE_DELTAT_AUTOMATIC);
    PYSWE_INT(m, "MODEL_DELTAT", SE_MODEL_DELTAT);
    PYSWE_INT(m, "MODEL_PREC_LONGTERM", SE_MODEL_PREC_LONGTERM);
    PYSWE_INT(m, "MODEL_PREC_SHORTTERM", SE_MODEL_PREC_SHORTTERM);
    PYSWE_INT(m, "MODEL_NUT", SE_MODEL_NUT);
    PYSWE_INT(m, "MODEL_BIAS", SE_MODEL_BIAS);
    PYSWE_INT(m, "MODEL_JPLHOR_MODE", SE_MODEL_JPLHOR_MODE);
    PYSWE_INT(m, "MODEL_JPLHORA_MODE", SE_MODEL_JPLHORA_MODE);
    PYSWE_INT(m, "MODEL_SIDT", SE_MODEL_SIDT);
    PyModule_AddIntConstant(m, "NSE_MODELS", NSE_MODELS);

    PYSWE_INT(m, "MOD_NPREC", SEMOD_NPREC);
    PYSWE_INT(m, "MOD_PREC_IAU_1976", SEMOD_PREC_IAU_1976);
    PYSWE_INT(m, "MOD_PREC_LASKAR_1986", SEMOD_PREC_LASKAR_1986);
    PYSWE_INT(m, "MOD_PREC_WILL_EPS_LASK", SEMOD_PREC_WILL_EPS_LASK);
    PYSWE_INT(m, "MOD_PREC_WILLIAMS_1994", SEMOD_PREC_WILLIAMS_1994);
    PYSWE_INT(m, "MOD_PREC_SIMON_1994", SEMOD_PREC_SIMON_1994);
    PYSWE_INT(m, "MOD_PREC_IAU_2000", SEMOD_PREC_IAU_2000);
    PYSWE_INT(m, "MOD_PREC_BRETAGNON_2003", SEMOD_PREC_BRETAGNON_2003);
    PYSWE_INT(m, "MOD_PREC_IAU_2006", SEMOD_PREC_IAU_2006);
    PYSWE_INT(m, "MOD_PREC_VONDRAK_2011", SEMOD_PREC_VONDRAK_2011);
    PYSWE_INT(m, "MOD_PREC_OWEN_1990", SEMOD_PREC_OWEN_1990);
    PYSWE_INT(m, "MOD_PREC_NEWCOMB", SEMOD_PREC_NEWCOMB);
    PYSWE_INT(m, "MOD_PREC_VONDRAK_OWEN", SEMOD_PREC_VONDRAK_OWEN);
    PYSWE_INT(m, "MOD_PREC_DEFAULT", SEMOD_PREC_DEFAULT);
    PYSWE_INT(m, "MOD_PREC_DEFAULT_SHORT", SEMOD_PREC_DEFAULT_SHORT);

    PYSWE_INT(m, "MOD_NNUT", SEMOD_NNUT);
    PYSWE_INT(m, "MOD_NUT_IAU_1980", SEMOD_NUT_IAU_1980);
    PYSWE_INT(m, "MOD_NUT_IAU_CORR_1987", SEMOD_NUT_IAU_CORR_1987);
    PYSWE_INT(m, "MOD_NUT_IAU_2000A", SEMOD_NUT_IAU_2000A);
    PYSWE_INT(m, "MOD_NUT_IAU_2000B", SEMOD_NUT_IAU_2000B);
    PYSWE_INT(m, "MOD_NUT_WOOLARD", SEMOD_NUT_WOOLARD);
    PYSWE_INT(m, "MOD_NUT_DEFAULT", SEMOD_NUT_DEFAULT);

    PYSWE_INT(m, "MOD_NBIAS", SEMOD_NBIAS);
    PYSWE_INT(m, "MOD_BIAS_NONE", SEMOD_BIAS_NONE);
    PYSWE_INT(m, "MOD_BIAS_IAU2000", SEMOD_BIAS_IAU2000);
    PYSWE_INT(m, "MOD_BIAS_IAU2006", SEMOD_BIAS_IAU2006);
    PYSWE_INT(m, "MOD_BIAS_DEFAULT", SEMOD_BIAS_DEFAULT);

    PYSWE_INT(m, "MOD_NJPLHOR", SEMOD_NJPLHOR);
    PYSWE_INT(m, "MOD_JPLHOR_LONG_AGREEMENT", SEMOD_JPLHOR_LONG_AGREEMENT);
    PYSWE_INT(m, "MOD_JPLHOR_DEFAULT", SEMOD_JPLHOR_DEFAULT);
    PYSWE_INT(m, "MOD_NJPLHORA", SEMOD_NJPLHORA);
    PYSWE_INT(m, "MOD_JPLHORA_1", SEMOD_JPLHORA_1);
    PYSWE_INT(m, "MOD_JPLHORA_2", SEMOD_JPLHORA_2);
    PYSWE_INT(m, "MOD_JPLHORA_3", SEMOD_JPLHORA_3);
    PYSWE_INT(m, "MOD_JPLHORA_DEFAULT", SEMOD_JPLHORA_DEFAULT);

    PYSWE_INT(m, "MOD_NDELTAT", SEMOD_NDELTAT);
    PYSWE_INT(m, "MOD_DELTAT_STEPHENSON_MORRISON_1984", SEMOD_DELTAT_STEPHENSON_MORRISON_1984);
    PYSWE_INT(m, "MOD_DELTAT_STEPHENSON_1997", SEMOD_DELTAT_STEPHENSON_1997);
    PYSWE_INT(m, "MOD_DELTAT_STEPHENSON_MORRISON_2004", SEMOD_DELTAT_STEPHENSON_MORRISON_2004);
    PYSWE_INT(m, "MOD_DELTAT_ESPENAK_MEEUS_2006", SEMOD_DELTAT_ESPENAK_MEEUS_2006);
    PYSWE_INT(m, "MOD_DELTAT_STEPHENSON_ETC_2016", SEMOD_DELTAT_STEPHENSON_ETC_2016);
    PYSWE_INT(m, "MOD_DELTAT_STEPHENSON_ETC_2020", SEMOD_DELTAT_STEPHENSON_ETC_2020);
    PYSWE_INT(m, "MOD_DELTAT_DEFAULT", SEMOD_DELTAT_DEFAULT);
    /* sidereal time models (SE3) */
    PYSWE_INT(m, "MOD_NSIDT", SEMOD_NSIDT);
    PYSWE_INT(m, "MOD_SIDT_IAU_1976", SEMOD_SIDT_IAU_1976);
    PYSWE_INT(m, "MOD_SIDT_IAU_2006", SEMOD_SIDT_IAU_2006);
    PYSWE_INT(m, "MOD_SIDT_IERS_CONV_2010", SEMOD_SIDT_IERS_CONV_2010);
    PYSWE_INT(m, "MOD_SIDT_LONGTERM", SEMOD_SIDT_LONGTERM);
    PYSWE_INT(m, "MOD_SIDT_DEFAULT", SEMOD_SIDT_DEFAULT);


    PyModule_AddIntConstant(m, "__version__", PYSWE3_DATE);
    PyModule_AddStringConstant(m, "__release__", PYSWE3_RELEASE);
    PyModule_AddStringConstant(m, "version", swe_version(buf));

    if (PyErr_Occurred())
        Py_FatalError("Can't initialize module swisseph!");

#if PYSWE_AUTO_SET_EPHE_PATH
    /* Automatically set ephemeris path on module import */
    swe_set_ephe_path(PYSWE_DEFAULT_EPHE_PATH);
#endif /* PYSWE_AUTO_SET_EPHE_PATH */

    return m;
}

/* vi: set fenc=utf-8 ff=unix et sw=4 ts=4 sts=4 : */
