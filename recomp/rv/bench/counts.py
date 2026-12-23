"""counts.py DIR [N]: a -DRV_COUNT run's instructions (DIR/counts.txt, rv.code), exactly: by function, and what they are."""
import bisect, collections, os, re, subprocess, sys
H = os.path.dirname(os.path.abspath(__file__)); d = sys.argv[1]; n = int(sys.argv[2]) if len(sys.argv) > 2 else 16
F = [int(x, 16) for x in re.findall('0x[0-9A-F]{8}', re.search(r'rv_funcs\[\] = \{(.*?)\};', open(H + '/../rv_config_us.h').read(), re.S).group(1))]
o = subprocess.run(['riscv32-esp-elf-objdump', '-b', 'binary', '-m', 'riscv:rv32', '-D', '-M', 'no-aliases', d + '/rv.code'], capture_output=True, text=True).stdout
A, T = [], []
for l in o.split('\n')[7:]:
    p = l.split('\t')
    if len(p) > 2: A.append(int(p[0].strip()[:-1], 16)); T.append((p[2], p[3] if len(p) > 3 else ''))
host = collections.Counter(); guest = collections.Counter(); K = collections.Counter(); X = collections.Counter(); I = collections.Counter(); S = []
for l in open(d + '/counts.txt'):
    w = l.split()
    if w[0] == 'S': S.append((int(w[1], 16), int(w[2], 16), int(w[3], 16), int(w[4])))
    elif w[0] == 'G': continue
    else: (X if w[0] == 'X' else I)[int(w[1], 16)] = int(w[2])
S.sort(); fn = lambda a: F[bisect.bisect_right(F, a) - 1]
def kind(m, a):
    m = m.replace('c.', '')
    if m.startswith(('lw', 'sw', 'lh', 'lb', 'sh', 'sb')):
        b = 's1' in a.split('(')[-1]; return ('register in memory, or GTE' if b else 'stack' if '(s0)' in a else 'game data')
    if m.startswith('b'): return 'branch or check'
    if m.startswith('j'): return 'jump, call'
    if 's11' in a: return 'address (+ RAM base)'
    if m == 'lui': return 'constant (lui)'
    return 'the rest'
for pc, a, b, c in S:
    i, j = bisect.bisect_left(A, a), bisect.bisect_left(A, b); f = fn(pc); host[f] += (j - i) * c
    for q in range(i, j): K[kind(*T[q])] += c
tot = sum(host.values()); print(f'{tot / 1e6:.0f} M instructions translated; one by the interpreter {sum(X.values())}, on with it {sum(I.values())}')
for k, c in K.most_common(): print(f'  {k:30}{100 * c / tot:5.1f}%')
print('functions:'); [print(f'  {f:08X} {100 * c / tot:5.1f}% {c / 1e6:8.0f} M') for f, c in host.most_common(n)]
print('one by the interpreter:', ' '.join(f'{a:08X}:{c}' for a, c in X.most_common(12))); print('on with the interpreter:', ' '.join(f'{a:08X}:{c}' for a, c in I.most_common(12)))
if os.environ.get('IN'): # IN=FROM:TO: the forms of instruction there
    lo, hi = (int(x, 16) for x in os.environ['IN'].split(':')); P = collections.Counter(); z = 0
    for pc, a, b, c in S:
        if not lo <= pc < hi: continue
        for q in range(bisect.bisect_left(A, a), bisect.bisect_left(A, b)):
            m, x = T[q]; x = x.split(' #')[0].split(' <')[0]; m = m.replace('c.', ''); r = x.split(',')
            if m in ('lw', 'sw', 'lh', 'sh', 'lhu', 'lbu', 'lb', 'sb'): key = m + (' reg' if '(s1)' in x and int(r[1].split('(')[0], 0) < 148 else ' zone' if '(s1)' in x else ' stack' if '(s0)' in x else ' (pointer)')
            elif m in ('addi', 'srli', 'slli', 'andi', 'lui'): key = m + (' ' + r[-1] if (m, r[-1]) in (('srli', '0x15'), ('addi', '-1024'), ('srli', '0xa')) else ' t0' if r[0] == 't0' else '')
            elif m == 'xor' and r[-1] == 'zero': key = 'xor (hold)'
            elif m[0] == 'b': key = 'branch'
            else: key = m + (' s11' if 's11' in x else '')
            P[key] += c; z += c
    print(f'in {lo:08X}-{hi:08X}: {z / 1e6:.0f} M'); [print(f'  {k:22}{100 * c / z:5.1f}%') for k, c in P.most_common(34)]
