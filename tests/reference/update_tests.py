# Replace changed expected values in the pyswisseph3 test files by the SE3 C
# reference values (<work>/cref/<test>.json), matching assertions (<work>/rec/<test>.json,
# execution order) with the numeric literals of equal value in text order.
# <work> = $SE3REF_WORK or build/se3ref. Without --write only a report is printed.
# Usage (from the repository root): python3 tests/reference/update_tests.py tests [--write] <test> ...
import json, os, re, sys, collections
W = os.environ.get("SE3REF_WORK", "build/se3ref") + "/"
tdir, write, tests = sys.argv[1], "--write" in sys.argv, [a for a in sys.argv[2:] if a != "--write"]
NUM = re.compile(r"(?<![\w.])-?\d+(?:\.\d*)?(?:[eE][-+]?\d+)?(?![\w.])")
def lit(new, old):
    if isinstance(old, int) and isinstance(new, int):
        return str(new)
    if isinstance(old, int) and float(new) == int(new) and abs(new) < 1e15:
        return str(int(new))
    return repr(float(new))
for t in tests:
    p = f"{tdir}/test_swe_{t}.py"
    src = open(p).read()
    rec = json.load(open(W + "rec/" + t + ".json"))["asserts"]
    cv = json.load(open(W + "cref/" + t + ".json"))
    if t == "version":
        rec = rec[:4]
    assert len(rec) == len(cv), t
    want = collections.defaultdict(list)       # old value -> new values in order
    for r, c in zip(rec, cv):
        e = r["expected"]
        if isinstance(e, str) or isinstance(c, str):
            if e != c: print(f"{t}: string {e!r} -> {c!r} (manual)")
            continue
        want[float(e)].append((c, e))
    toks = collections.defaultdict(list)
    for m in NUM.finditer(src):
        toks[float(m.group())].append(m)
    edits, problems = [], 0
    for e, lst in want.items():
        if all(c == old or abs(c - old) <= 1e-15 * max(1, abs(old)) for c, old in lst):
            continue
        ms = toks.get(e, [])
        if len(ms) != len(lst):
            print(f"{t}: value {e!r}: {len(lst)} assertions, {len(ms)} literals (manual)")
            problems += 1
            continue
        for m, (c, old) in zip(ms, lst):
            edits.append((m.start(), m.end(), lit(c, old)))
    edits.sort()
    out, pos = [], 0
    for a, b, s in edits:
        out.append(src[pos:a]); out.append(s); pos = b
    out.append(src[pos:])
    print(f"{t}: {len(edits)} literals changed, {problems} problems")
    if write and problems == 0:
        open(p, "w").write("".join(out))
