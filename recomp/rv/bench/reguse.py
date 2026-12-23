"""reguse.py DIR FROM TO: how often the game's code there uses each register (counts.txt's runs)."""
import collections, os, sys
D = os.path.join(os.path.dirname(os.path.abspath(__file__)), '../../..'); sys.path.insert(0, D + '/tools')
d, lo, hi = sys.argv[1], int(sys.argv[2], 16), int(sys.argv[3], 16); sys.argv = ['x']
import recomp as R
p = R.Program(open(D + '/disks/us/SLUS_008.84', 'rb').read()); ins = R.scan(p); u = collections.Counter(); mem = collections.Counter(); g = 0
N = 'zero at v0 v1 a0 a1 a2 a3 t0 t1 t2 t3 t4 t5 t6 t7 s0 s1 s2 s3 s4 s5 s6 s7 t8 t9 k0 k1 gp sp fp ra'.split()
S = sorted((int(w[1], 16), int(w[4])) for w in (l.split() for l in open(d + '/counts.txt') if l[0] == 'S'))
for k, (pc, c) in enumerate(S):
    if not lo <= pc < hi: continue
    a = pc; e = S[k + 1][0] if k + 1 < len(S) else hi
    while a < e and a in ins:
        i = ins[a]; g += c
        for r in i.reads | i.writes:
            if r < 32: u[r] += c
        a += 4
        if i.kind != 'op' and i.kind != 'trap':
            j = ins[a]; g += c
            for r in j.reads | j.writes:
                if r < 32: u[r] += c
            break
print(f'{g / 1e6:.0f} M guest instructions'); t = sum(u.values()); print(' '.join(f'{N[r]}:{100 * c / t:.1f}' for r, c in u.most_common()))
