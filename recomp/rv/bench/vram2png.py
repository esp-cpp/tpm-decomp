"""vram2png.py VRAM PNG: bench_main.c's --vram (1024 x 512, 15-bit) as a picture."""
import struct, sys, zlib
d = open(sys.argv[1], 'rb').read(); px = struct.unpack('<%dH' % (1024 * 512), d); rows = b''
for y in range(512):
    rows += b'\0' + bytes(c for p in px[y * 1024:y * 1024 + 1024] for c in ((p & 31) << 3, (p >> 5 & 31) << 3, (p >> 10 & 31) << 3))
def ch(t, b): return struct.pack('>I', len(b)) + t + b + struct.pack('>I', zlib.crc32(t + b))
open(sys.argv[2], 'wb').write(b'\x89PNG\r\n\x1a\n' + ch(b'IHDR', struct.pack('>IIBBBBB', 1024, 512, 8, 2, 0, 0, 0)) + ch(b'IDAT', zlib.compress(rows)) + ch(b'IEND', b''))
