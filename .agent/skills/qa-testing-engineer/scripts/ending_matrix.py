#!/usr/bin/env python3
"""Independent model of the ASHFALL Chapter 20 ending logic.

Written from the rules in the bible, NOT from the C code, so it works as a cross-check.
Rules: armed == 0 -> Branch A. armed == 1 and (accountability + trust + rani) >= 3 -> B1, else B2.
Port rescue is dispatched in Ch. 19 before the Estate, so children are rescued in every case.

Exit code 1 if any expectation fails.
"""
import itertools
import sys

def resolve(acc, trust, rani, armed):
    if armed == 0:
        return "A"
    return "B1" if acc + trust + rani >= 3 else "B2"

def main():
    counts = {"A": 0, "B1": 0, "B2": 0}
    rows = []
    for acc, trust, rani, armed in itertools.product((0, 1), (0, 1, 2), (0, 1), (0, 1)):
        e = resolve(acc, trust, rani, armed)
        counts[e] += 1
        rows.append((acc, trust, rani, armed, e))
    total = len(rows)
    ok = total == 24 and counts == {"A": 12, "B1": 4, "B2": 8}
    print("acc trust rani armed -> ending")
    for r in rows:
        print("%3d %5d %4d %5d -> %s" % r)
    print("\ntotal=%d A=%d B1=%d B2=%d rescue=100%% (by design: dispatched in Ch. 19)" %
          (total, counts["A"], counts["B1"], counts["B2"]))
    print("RESULT:", "PASS (matches A=12, B1=4, B2=8)" if ok else "FAIL")
    return 0 if ok else 1

if __name__ == "__main__":
    sys.exit(main())
