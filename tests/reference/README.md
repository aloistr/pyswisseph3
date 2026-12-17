# Reference values of the tests

`tests/setest_values.py` holds inputs and expected results for the tests.
They are taken from `t.exp`, the expectation file of setest, the test
program of Swiss Ephemeris 3 (`setest/` in the SE3 sources; developed in
cooperation with Rüdiger Plantiko, by Dieter Koch; maintained by Alois
Treindl since July 2021).

`make_setest_values.py` selects a few iterations of each table test case of
setest (suites 1 - 17) that run with the data compiled into the library:
dates 1200 - 2400 CE, no JPL file, no asteroid files, house systems P, K, E
and W. Test cases that test an order of calls are left out.

After a new SE3 version, make `t.exp` in the SE3 sources (see
`setest/setest.md`), then:

    python3 tests/reference/make_setest_values.py <path>/setest/t.exp tests/setest_values.py
    make test

The tests use the fixed stars built into the library since Swiss Ephemeris
3.02 (the data of `ephe/optional/sefstars.txt` of the SE3 sources); the
folder `tests/` has no star file.
