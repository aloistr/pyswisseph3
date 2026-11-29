# Run ONE test file of pyswisseph3 in a fresh process and record every
# assertEqual / assertAlmostEqual in execution order (line, expected, actual),
# without stopping at failures.
# Usage (from the repository root): python3 -I tests/reference/record.py . <test module name> <out.json>
import json, os, sys, traceback, unittest
repo, mod, out = sys.argv[1], sys.argv[2], sys.argv[3]
sys.path.insert(0, repo)
os.environ.setdefault("SE_EPHE_PATH", os.path.join(repo, "libswe", "ephe"))
rec = []
def line():
    for fr in reversed(traceback.extract_stack()[:-2]):
        if "/tests/test_" in fr.filename:
            return fr.lineno
    return 0
def conv(v):
    if isinstance(v, bool) or v is None:
        return repr(v)
    if isinstance(v, (int, float, str)):
        return v
    return repr(v)
def aeq(self, first, second, places=None, msg=None, delta=None):
    rec.append({"line": line(), "kind": "almost", "places": places, "expected": conv(second), "actual": conv(first)})
def eq(self, first, second, msg=None):
    rec.append({"line": line(), "kind": "equal", "expected": conv(second), "actual": conv(first)})
unittest.TestCase.assertAlmostEqual = aeq
unittest.TestCase.assertEqual = eq
suite = unittest.defaultTestLoader.loadTestsFromName("tests." + mod)
res = unittest.TextTestRunner(stream=open(os.devnull, "w")).run(suite)
json.dump({"module": mod, "asserts": rec,
           "errors": [(str(t), e.splitlines()[-1]) for t, e in res.errors + res.failures]},
          open(out, "w"), indent=1)
