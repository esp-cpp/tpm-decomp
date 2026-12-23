"""plan.py ROOT MOST [function|@file|case...]: for check.sh: a line of cases, a line of functions' addresses (none: all).
config/cases.us.txt has how often each function is called in each case (cover.py's); the best MOST cases for them."""
import re
import sys

root, most, what = sys.argv[1] + "/", int(sys.argv[2]), sys.argv[3:]
native = {l.split()[1]: int(l.split()[0], 16) for l in open(root + "recomp/native.us.txt") if l.startswith("0x")}
calls, cases = {}, []
for l in open(root + "config/cases.us.txt"):
    if l.startswith("cases"): cases = l.split()[1:]
    elif l.startswith("0x"): calls[int(l.split()[0], 16)] = dict(zip(cases, map(int, l.split()[1:])))
named, funcs = [], []
for w in what:
    if w in cases: named.append(w)
    elif w[0] == "@":
        text = open(root + w[1:] if not w[1] == "/" else w[1:]).read()
        funcs += [native[n] for n in re.findall(r'INCLUDE_ASM\("[^"]*", (\w+)\)', text) if n in native]
    else:
        a = native.get(w)
        if a is None:
            m = re.fullmatch(r"(?:func_|0x)?(8[0-9A-Fa-f]{7})", w)
            a = int(m[1], 16) if m else None
        if a not in native.values(): sys.exit("%s: not in recomp/native.us.txt" % w)
        funcs.append(a)
if not named and not funcs: named = [c for c in cases if c not in "BDF"]
got = {f: 0 for f in funcs}
while len(named) < most and funcs:
    # (a call is worth less the more there are)
    best = max((c for c in cases if c not in named), key=lambda c: sum(min(calls.get(f, {}).get(c, 0), 50) / (1 + got[f]) for f in funcs))
    named.append(best)
    for f in funcs: got[f] += calls.get(f, {}).get(best, 0)
print(" ".join(named))
print(" ".join("%08X" % f for f in funcs))
