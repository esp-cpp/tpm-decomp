"""ramdiff.py: guest RAM of the two builds (cmp.sh with RAM=...: ram.bin.0), without the return addresses that are the same place."""
import struct, os
W = os.environ.get('WORK') or os.path.join(os.path.dirname(os.path.abspath(__file__)), '../../../build/rv-bench'); W += '/run/'
R, V = [struct.unpack('<524288I', open(W + f'c-{e}/ram.bin.0', 'rb').read()) for e in ('ref', 'rv')]
L = open(W + 'c-rv/rv.map').read().split('\n'); base = int(L[0], 16); M = {}
for l in L[1:]:
    if l: g, h = l.split(); M.setdefault(base + int(h, 16), set()).add(int(g, 16))
n = 0
for i, (a, b) in enumerate(zip(R, V)):
    if a != b and a not in M.get(b, ()):
        n += 1
        if n < 60: print(f'{0x80000000 + 4 * i:08X}: ref {a:08x} rv {b:08x}')
print(n, 'words')
