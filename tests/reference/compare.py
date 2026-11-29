# Compare the values the pyswisseph3 tests get from Python (<work>/rec/<test>.json,
# in assertion order) with the SE3 C reference values (<work>/mkref <test>).
# Prints compared, agreed, disagreed; writes <work>/cref/<test>.json with
# the C values for the update step. <work> = $SE3REF_WORK or build/se3ref.
# Usage (from the repository root): python3 tests/reference/compare.py <test> ...
import json, math, os, subprocess, sys
W = os.environ.get("SE3REF_WORK", "build/se3ref") + "/"
tests = sys.argv[1:]
os.makedirs(W + "cref", exist_ok=True)
tot = agree = 0
bad = []
for t in tests:
    out = subprocess.run([W + "mkref", t], capture_output=True, text=True, check=True).stdout
    cv = []
    for l in out.splitlines():
        if l.startswith("#"): continue
        k, v = l.split(" ", 1)
        if v.startswith("s:"): cv.append(v[2:])
        elif any(ch in v for ch in ".en") or v in ("inf", "-inf"): cv.append(float(v))
        else: cv.append(int(v))
    json.dump(cv, open(W + "cref/" + t + ".json", "w"))
    rec = json.load(open(W + "rec/" + t + ".json"))["asserts"]
    if t == "version":
        rec = rec[:4]
    if len(rec) != len(cv):
        bad.append((t, "count", len(rec), len(cv))); continue
    for i, (r, c) in enumerate(zip(rec, cv)):
        a = r["actual"]; tot += 1
        if isinstance(c, str) or isinstance(a, str):
            ok = a == c
        else:
            ok = a == c or (math.isfinite(a) and abs(a - c) <= 1e-12 * max(1.0, abs(c)))
        if ok: agree += 1
        else: bad.append((t, i, r["line"], c, a))
print("compared", tot, "agreed", agree, "disagreed", tot - agree)
for b in bad: print("DISAGREE", b)
