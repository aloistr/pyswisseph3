# SE3 reference values for the tests

The expected values in `tests/test_swe_*.py` come from direct calls of the SE3 C
library, not from the Python module. A wrapper bug (wrong C function, arguments
in the wrong order, missing or shifted result elements) therefore makes a test
fail instead of being written into it.

| File | Purpose |
|---|---|
| `mkref.c` | Calls the SE3 C library with the same inputs and call chains as the tests and prints every checked value, in assertion order. One test per run: `mkref <test>`. |
| `record.py` | Runs one test file and records every `assertEqual` / `assertAlmostEqual` (expected and actual value) without stopping at failures. |
| `compare.py` | Compares the recorded Python values with the C values (tolerance 1e-12 relative). A difference is a possible wrapper bug. |
| `update_tests.py` | Writes the C values into the test files where they differ from the old expected values. Without `--write` it only reports. |

Work files go to `build/se3ref` (or `$SE3REF_WORK`). Run everything from the
repository root, with `libswe` pointing to the SE3 sources and the module built
in place (`python3 setup.py build_ext --inplace`).

```
mkdir -p build/se3ref/rec
L=libswe; cc -O2 -I$L -o build/se3ref/mkref tests/reference/mkref.c \
  $L/swecl.c $L/swedate.c $L/swehel.c $L/swehouse.c $L/swejpl.c $L/swemmoon.c \
  $L/swemplan.c $L/sweph.c $L/swephlib.c $L/sepl_18.c $L/sepl_12.c -lm -ldl
T="calc calc_ut calc_pctr azalt_refrac"          # test names without test_swe_
for t in $T; do
  python3 -I tests/reference/record.py . test_swe_$t build/se3ref/rec/$t.json
done
python3 tests/reference/compare.py $T              # must report 0 disagreed
python3 tests/reference/update_tests.py tests $T   # report; add --write to change
```

Only write new values after `compare.py` reports no disagreement, and check a
few values against SE3 `swetest`.

Tests covered by `mkref.c`: azalt_refrac, calc, calc_pctr, calc_ut, fixstar,
fixstar2, fixstar2_mag, fixstar2_ut, fixstar_mag, fixstar_ut,
get_current_file_data, get_orbital_elements, get_tid_acc, heliacal_pheno_ut,
helio_cross, helio_cross_ut, houses, houses_armc, houses_armc_ex2, houses_ex,
houses_ex2, lun_eclipse, lun_occult, set_sid_mode, set_topo, sol_eclipse,
solcross, solcross_ut, split_deg, tid_acc, version, vis_limit_mag.
