"""xref.py ADDR [N]: the game's code that builds the address ADDR (within N bytes) with LUI and an offset."""
import os, sys
D = os.path.join(os.path.dirname(os.path.abspath(__file__)), '../../..'); sys.path.insert(0, D + '/tools')
T = int(sys.argv[1], 16); W = int(sys.argv[2]) if len(sys.argv) > 2 else 1; sys.argv = ['x']
import recomp as R
p = R.Program(open(D + '/disks/us/SLUS_008.84', 'rb').read()); ins = R.scan(p)
N = 'zero at v0 v1 a0 a1 a2 a3 t0 t1 t2 t3 t4 t5 t6 t7 s0 s1 s2 s3 s4 s5 s6 s7 t8 t9 k0 k1 gp sp fp ra'.split(); A = sorted(ins); seen = set()
for k, a in enumerate(A):
    i = ins[a]
    if i.op != 'lui': continue
    for b in A[k + 1:k + 16]:
        j = ins[b]
        if j.rs == i.rt and (j.op in R.MEM_OPS or j.op in ('addiu', 'addi', 'ori')) and b not in seen:
            v = (i.imm << 16) + (j.imm if j.op == 'ori' else R.s16(j.imm)) & 0xffffffff
            if abs(v - T) < W: seen.add(b); print(f'{b:08X} {j.op} {N[j.rt]},{R.s16(j.imm)}({N[j.rs]})  -> {v:08X}')
        if i.rt in j.writes: break
