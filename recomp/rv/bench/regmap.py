"""regmap.py DIR FROM TO: a register assignment for the code there from a -DRV_COUNT run: what each guest register's place costs
(uses, and live over GTE commands), the best 21 in host registers, the ones over commands in those C keeps."""
import bisect, collections, os, sys
D = os.path.join(os.path.dirname(os.path.abspath(__file__)), '../../..'); sys.path.insert(0, D + '/tools')
d, lo, hi = sys.argv[1], int(sys.argv[2], 16), int(sys.argv[3], 16); sys.argv = ['x']
import recomp as R
p = R.Program(open(D + '/disks/us/SLUS_008.84', 'rb').read()); ins = R.scan(p); U = collections.Counter(); G = collections.Counter(); g = 0
N = 'zero at v0 v1 a0 a1 a2 a3 t0 t1 t2 t3 t4 t5 t6 t7 s0 s1 s2 s3 s4 s5 s6 s7 t8 t9 k0 k1 gp sp fp ra'.split(); S = []; M = {}
for l in open(d + '/counts.txt'):
    w = l.split()
    if w[0] == 'S': S.append((int(w[1], 16), int(w[4])))
    elif w[0] == 'G': M[int(w[1], 16)] = int(w[2], 16)
S.sort()
for k, (pc, c) in enumerate(S):
    if not lo <= pc < hi: continue
    a = pc; e = S[k + 1][0] if k + 1 < len(S) else hi
    while a < e and a in ins:
        for i in ([ins[a]] if ins[a].kind in ('op', 'trap') else [ins[a], ins[a + 4]]):
            for r in i.reads | i.writes:
                if r < 32: U[r] += c
            if i.pc in M:
                g += c
                for r in range(1, 32):
                    if M[i.pc] >> r & 1: G[r] += c
        if ins[a].kind not in ('op', 'trap'): break
        a += 4
print(f'{g / 1e6:.1f} M commands; ' + ' '.join(f'{N[r]}:{U[r] / 1e6:.0f}/{G[r] / 1e6:.0f}' for r in sorted(U, key=lambda r: -U[r])))
KEEP = [8, 18, 19, 20, 21, 22, 23, 24, 25]; CALL = [10, 11, 12, 13, 1, 7, 28, 29, 30, 31, 16, 17]
import itertools
inreg = sorted(range(1, 32), key=lambda r: -U[r])[:21]; best = None
def cost(inreg):
    k = sorted(inreg, key=lambda r: -G[r])[:9]; return sum(1.3 * U[r] for r in range(1, 32) if r not in inreg) + sum(2 * G[r] for r in inreg if r not in k), k
c, k = cost(inreg)
better = True
while better: # swaps while they help
    better = False
    for a in list(inreg):
        for b in range(1, 32):
            if b in inreg: continue
            t = [x for x in inreg if x != a] + [b]; c2, k2 = cost(t)
            if c2 < c - 1: inreg, c, k, better = t, c2, k2, True; break
        if better: break
now = [2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 16, 17, 18, 19, 20, 21, 22, 23, 31]
print(f'cost now {(sum(1.3 * U[r] for r in range(1, 32) if r not in now) + sum(2 * G[r] for r in now if r < 16 or r == 31)) / 1e6:.0f} M, best {c / 1e6:.0f} M')
m = [-1] * 32; m[0] = 0
for h, r in zip(KEEP, sorted(k, key=lambda r: -U[r])): m[r] = h
for h, r in zip(CALL, sorted((r for r in inreg if r not in k), key=lambda r: -U[r])): m[r] = h
print('{' + ', '.join(map(str, m)) + '}'); print(' '.join(f'{N[r]}=x{m[r]}' for r in range(1, 32) if m[r] > 0), '| in memory:', ' '.join(N[r] for r in range(1, 32) if m[r] < 0))
