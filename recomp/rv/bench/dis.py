"""dis.py DIR ADDR [N]: the translated code (DIR's rv.code, rv.map) at a guest or host address, with the guest's, N labels on."""
import sys, subprocess, bisect, struct
sys.path.insert(0, __file__.rsplit('/', 4)[0] + '/tools')
a0 = sys.argv; d, x, n = a0[1], int(a0[2], 16), int(a0[3]) if len(a0) > 3 else 1
sys.argv = ['x']
L = open(d + '/rv.map').read().split('\n'); base = int(L[0], 16)
M = sorted((int(b, 16), int(a, 16)) for a, b in (l.split() for l in L[1:] if l)); H = [m[0] for m in M]
code = open(d + '/rv.code', 'rb').read()
if x < base or x >= base + len(code): k = next(i for i, m in enumerate(M) if m[1] == x) if any(m[1] == x for m in M) else max((m[1], i) for i, m in enumerate(M) if m[1] <= x)[1]
else: k = bisect.bisect_right(H, x - base) - 1
exe = open(__file__.rsplit('/', 4)[0] + '/disks/us/SLUS_008.84', 'rb').read()
N = 'zero at v0 v1 a0 a1 a2 a3 t0 t1 t2 t3 t4 t5 t6 t7 s0 s1 s2 s3 s4 s5 s6 s7 t8 t9 k0 k1 gp sp fp ra'.split()
def mips(a):
    import recomp as R
    if a - 0x80010000 + 0x804 > len(exe): return '(overlay)'
    w = struct.unpack_from('<I', exe, a - 0x80010000 + 0x800)[0]; i = R.Insn(a, w)
    if not w: return 'nop'
    s = R.s16(i.imm)
    if i.op in R.MEM_OPS: return f'{i.op} {N[i.rt]},{s}({N[i.rs]})'
    if i.target is not None: return f'{i.op} {N[i.rs]},{N[i.rt]},{i.target:08X}'
    if w >> 26: return f'{i.op} {N[i.rt]},{N[i.rs]},{s if i.op != "lui" else hex(i.imm)}'
    return f'{i.op} {N[i.rd]},{N[i.rs]},{N[i.rt]}' + (f' sa {i.sa}' if i.op in ('sll', 'srl', 'sra') else '')
for j in range(k, min(k + n, len(M))):
    lo, g = M[j]; hi = M[j + 1][0] if j + 1 < len(M) else len(code); g2 = min((m[1] for m in M if m[1] > g), default=g + 40)
    print(f'--- {g:08X} (host {base + lo:08x})'); print('   ' + '\n   '.join(f'{a:08X} {mips(a)}' for a in range(g, min(g2, g + 160), 4)))
    open(d + '/x.bin', 'wb').write(code[lo:min(hi, lo + 600)])
    o = subprocess.run(['riscv32-esp-elf-objdump', '-b', 'binary', '-m', 'riscv:rv32', '-D', f'--adjust-vma={base + lo}', d + '/x.bin'], capture_output=True, text=True).stdout
    print('\n'.join('        ' + ' '.join(l.split('\t')[0:1] + l.split('\t')[2:]) for l in o.split('\n')[7:]))
