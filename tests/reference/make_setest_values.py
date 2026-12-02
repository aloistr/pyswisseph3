#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Write tests/setest_values.py: reference values for the pyswisseph3 tests,
taken from the expectation file t.exp of setest, the test program of
Swiss Ephemeris 3 (setest/ in the SE3 sources; developed in cooperation with
Rüdiger Plantiko, by Dieter Koch; maintained by Alois Treindl since July
2021).

usage: make_setest_values.py <path of t.exp> [<output file>]

Selection: only the table suites 1 - 17 of setest (inputs and results of a
call); only dates 1200 - 2400 CE (the data compiled into the library), the
Swiss Ephemeris (no JPL file, no Moshier flag), no asteroid files, house
systems P, K, E and W; a few iterations per test case. Test cases that test
an order of calls are left out.
"""

import re
import sys

# range of the built-in data (sepl_12.se3, sepl_18.se3): 1200-01-01 (Julian
# calendar) to 2400-01-10
JD_MIN, JD_MAX = 2159357.5, 2597651.0
HOUSE_SYSTEMS = (ord('P'), ord('K'), ord('E'), ord('W'))
FICT_OFFSET = 40                        # SE_FICT_OFFSET in swephexp.h
JD_KEYS = ('jd', 'tjd_lmt', 'tjd_lat')

# (suite, case): (name in setest_values.py, number of iterations, key that
# the iterations should differ in, if possible)
CASES = {
    (1, 1): ('CALC', 4, 'ipl'),
    (1, 2): ('CALC_UT', 2, 'ipl'),
    (1, 3): ('CALC_TOPO', 3, 'ipl'),
    (1, 5): ('CALC_PCTR', 3, 'ipl'),
    (2, 1): ('FIXSTAR', 2, 'star'),
    (2, 3): ('FIXSTAR_MAG', 1, None),
    (2, 6): ('FIXSTAR2', 2, 'star'),
    (3, 1): ('PLANET_NAME', 4, 'ipl'),
    (3, 2): ('AYANAMSA_NAME', 3, 'sid_mode'),
    (4, 1): ('CALC_SIDEREAL', 3, 'sid_mode'),
    (4, 2): ('AYANAMSA_EX', 3, 'sid_mode'),
    (4, 3): ('AYANAMSA', 3, 'sid_mode'),
    (5, 1): ('JULDAY', 3, None),
    (5, 2): ('REVJUL', 2, None),
    (5, 3): ('DELTAT', 3, 'iephe'),
    (5, 4): ('TIME_EQU', 1, None),
    (5, 5): ('LMT_TO_LAT', 1, None),
    (5, 6): ('LAT_TO_LMT', 1, None),
    (6, 1): ('HOUSES', 4, 'ihsy'),
    (6, 2): ('HOUSES_EX', 4, 'ihsy'),
    (6, 3): ('HOUSES_EX_SIDEREAL', 4, 'ihsy'),
    (6, 4): ('HOUSES_ARMC', 4, 'ihsy'),
    (6, 5): ('HOUSE_NAME', 4, 'ihsy'),
    (6, 6): ('HOUSE_POS', 4, 'ihsy'),
    (6, 8): ('HOUSES_EX2', 4, 'ihsy'),
    (6, 9): ('HOUSES_ARMC_EX2', 4, 'ihsy'),
    (7, 1): ('NOD_APS', 3, 'method'),
    (7, 2): ('NOD_APS_UT', 2, 'method'),
    (7, 3): ('ORBITAL_ELEMENTS', 3, 'ipl'),
    (7, 4): ('ORBIT_DISTANCES', 3, 'ipl'),
    (8, 1): ('SOL_ECLIPSE_WHEN_GLOB', 3, 'ifltype'),
    (8, 2): ('SOL_ECLIPSE_WHERE', 1, None),
    (8, 3): ('SOL_ECLIPSE_WHEN_LOC', 2, 'backward'),
    (8, 4): ('SOL_ECLIPSE_HOW', 1, None),
    (8, 5): ('LUN_OCCULT_WHEN_GLOB', 3, 'ipl'),
    (8, 6): ('LUN_OCCULT_WHERE', 1, None),
    (8, 7): ('LUN_OCCULT_WHEN_LOC', 3, 'ipl'),
    (8, 8): ('LUN_ECLIPSE_WHEN', 3, 'ifltype'),
    (8, 9): ('LUN_ECLIPSE_WHEN_LOC', 2, 'backward'),
    (8, 10): ('LUN_ECLIPSE_HOW', 1, None),
    (9, 1): ('RISE_TRANS', 3, 'ifltype'),
    (9, 2): ('RISE_TRANS_TRUE_HOR', 3, 'ifltype'),
    (9, 3): ('HELIACAL_UT', 1, None),
    (9, 4): ('HELIACAL_PHENO_UT', 1, None),
    (9, 5): ('VIS_LIMIT_MAG', 1, None),
    (10, 1): ('SOLCROSS', 2, None),
    (10, 2): ('SOLCROSS_UT', 2, None),
    (10, 3): ('MOONCROSS', 2, None),
    (10, 4): ('MOONCROSS_UT', 2, None),
    (10, 5): ('MOONCROSS_NODE', 2, None),
    (10, 6): ('MOONCROSS_NODE_UT', 2, None),
    (10, 7): ('HELIO_CROSS', 3, 'ipl'),
    (10, 8): ('HELIO_CROSS_UT', 3, 'ipl'),
    (11, 1): ('PHENO', 3, 'ipl'),
    (11, 2): ('PHENO_UT', 3, 'ipl'),
    (11, 3): ('AZALT_ECL', 2, None),
    (11, 4): ('AZALT_EQU', 2, None),
    (11, 5): ('REFRAC', 2, 'calc_flag'),
    (11, 6): ('REFRAC_EXTENDED', 2, 'calc_flag'),
    (11, 7): ('COTRANS', 2, None),
    (11, 8): ('COTRANS_SP', 2, None),
    (12, 1): ('UTC_TO_JD', 3, 'rc'),
    (12, 2): ('UTC_TIME_ZONE', 2, None),
    (12, 3): ('DATE_CONVERSION', 3, 'rc'),
    (12, 4): ('DAY_OF_WEEK', 2, None),
    (13, 1): ('DELTAT_EX', 2, None),
    (13, 2): ('TID_ACC', 2, None),
    (13, 3): ('DELTA_T_USERDEF', 2, None),
    (13, 5): ('SIDTIME', 2, None),
    (14, 1): ('DEGNORM', 2, None),
    (14, 2): ('DIFDEG', 2, None),
    (14, 3): ('CENTISEC', 2, None),
    (14, 4): ('SPLIT_DEG', 4, 'roundflag'),
    (14, 5): ('CS2STR', 2, None),
    (16, 1): ('FIXSTAR2_MAG', 2, 'rc'),
    (16, 2): ('LAPSE_RATE', 2, None),
    (17, 1): ('HOUSES_POLAR', 4, 'ihsy'),
}


def parse(path):
    """Iterations of t.exp as dicts; values as str, comments removed."""
    its = []
    suite = case = cur = None
    descr = {}
    for line in open(path, encoding='utf-8', errors='replace'):
        s = line.strip()
        if not s or s.startswith('#'):
            continue
        ind = len(line) - len(line.lstrip(' '))
        if s in ('TESTSUITE', 'TESTCASE'):
            cur = None
            continue
        if s == 'ITERATION':
            cur = {'_id': (suite, case)}
            its.append(cur)
            continue
        m = re.match(r'([^:]+):\s?(.*)$', s)
        if not m:
            continue
        k, v = m.group(1).strip(), m.group(2)
        v = re.split(r'\s+#', v, 1)[0].strip() if ' #' in v else v.strip()
        if ind == 2 and k == 'section-id':
            suite = int(v)
        elif ind == 4 and k == 'section-id':
            case = int(v)
        elif ind == 4 and k == 'section-descr':
            descr[(suite, case)] = v
        elif cur is not None and ind >= 6 and k != 'section-id':
            cur[k] = v
    return its, descr


def value(s):
    """int, float or str of a t.exp value."""
    if re.fullmatch(r'-?\d+', s):
        return int(s)
    if re.fullmatch(r'-?(\d+\.\d*|\.\d+|\d+)([eE][-+]?\d+)?|-?nan|-?inf', s):
        return float(s)
    return s


def combine(it):
    """Join the array elements x[0], x[1] ... into one tuple 'x'."""
    out = {}
    arrays = {}
    for k, v in it.items():
        if k == '_id' or k == 'initialize':
            continue
        m = re.fullmatch(r'(\w+)\[(\d+)\]', k)
        if m:
            arrays.setdefault(m.group(1), {})[int(m.group(2))] = value(v)
        else:
            out[k] = value(v)
    for name, d in arrays.items():
        out[name] = tuple(d[i] for i in sorted(d))
    return out


# test cases of functions that use no ephemeris data: any date
ANY_DATE = {(3, 1), (3, 2), (5, 1), (5, 2), (12, 1), (12, 2), (12, 3), (12, 4),
            (14, 1), (14, 2), (14, 3), (14, 4), (14, 5),
            (11, 5), (11, 6), (11, 7), (11, 8)}


def usable(it, any_date=False):
    """True if the iteration runs with the compiled-in data alone."""
    for k in JD_KEYS if not any_date else ():
        if k in it and not JD_MIN <= it[k] <= JD_MAX:
            return False
    if it.get('iephe', 2) not in (0, 2):
        return False
    for k in ('ipl', 'iplctr'):
        ipl = it.get(k, 0)
        # fictitious bodies (seorbel.txt), planetary moons, asteroid files
        if isinstance(ipl, int) and ipl >= FICT_OFFSET:
            return False
    if 'ihsy' in it and it['ihsy'] not in HOUSE_SYSTEMS:
        return False
    return True


def choose(its, n, key):
    """n iterations spread over the list, different in key if possible."""
    picked = []
    if key is not None:
        seen = set()
        for it in its:
            if it.get(key) not in seen:
                seen.add(it.get(key))
                picked.append(it)
    if len(picked) < n:
        step = max(1, len(its) // n)
        for it in its[::step]:
            if it not in picked:
                picked.append(it)
    if len(picked) > n:
        idx = [round(i * (len(picked) - 1) / (n - 1)) for i in range(n)] if n > 1 else [0]
        picked = [picked[i] for i in sorted(set(idx))]
    return picked


def main():
    texp = sys.argv[1]
    out = sys.argv[2] if len(sys.argv) > 2 else 'setest_values.py'
    its, descr = parse(texp)
    header = {}
    for line in open(texp, encoding='utf-8'):
        if line.startswith('TESTSUITE'):
            break
        m = re.match(r'(swisseph-version|localtime): (.*)', line)
        if m:
            header[m.group(1)] = m.group(2).strip()
    lines = [
        '# -*- coding: utf-8 -*-',
        '# Reference values for the pyswisseph3 tests, generated by',
        '# tests/reference/make_setest_values.py from t.exp of setest, the test',
        '# program of Swiss Ephemeris 3 (developed in cooperation with Rüdiger',
        '# Plantiko, by Dieter Koch; maintained by Alois Treindl since July 2021).',
        '# t.exp: Swiss Ephemeris %s, made %s.' % (header.get('swisseph-version', '?'), header.get('localtime', '?')),
        '# Do not edit; run the script again after a new t.exp.',
        '',
    ]
    for (suite, case), (name, n, key) in CASES.items():
        sel = [combine(it) for it in its if it['_id'] == (suite, case)]
        sel = [it for it in sel if usable(it, (suite, case) in ANY_DATE)]
        sel = choose(sel, n, key)
        if not sel:
            sys.exit('no usable iteration for %d.%d' % (suite, case))
        lines.append('# setest %d.%d: %s' % (suite, case, descr[(suite, case)]))
        lines.append('%s = [' % name)
        for it in sel:
            lines.append('    %r,' % (it,))
        lines.append(']')
        lines.append('')
    with open(out, 'w', encoding='utf-8') as f:
        f.write('\n'.join(lines))
    print('%s: %d test cases' % (out, len(CASES)))


if __name__ == '__main__':
    main()

# vi: sw=4 ts=4 et
