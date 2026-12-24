"""culprit.py FRAME: which function's translation makes rv.elf differ from ref.elf at FRAME (its line of the comparison): the
functions are left to the interpreter by halves (FRAME interpreter: which one the interpreter gets wrong). Needs run/c-ref/log with that frame, args.txt in run/."""
import re, subprocess, sys, os
H = os.path.dirname(os.path.abspath(__file__)); W = os.environ.get('WORK') or os.path.join(H, '../../../build/rv-bench')
frame = sys.argv[1]
inside = [int(x, 16) for x in sys.argv[3:5]] # (FRAME what FROM TO: its labels instead)
s = open(H + '/../rv_config_us.h').read(); F = [int(x, 16) for x in re.findall('0x[0-9A-F]{8}', re.search(r'rv_funcs\[\] = \{(.*?)\};', s, re.S).group(1))] + [0x80174EB4]
if inside: F = sorted({int(l.split()[0], 16) for l in open(W + '/run/c-rv/rv.map').read().split('\n')[1:] if l} & set(range(*inside)) | set(inside))
def line(log): return next((l.split()[3:6] for l in open(log, errors='ignore') if l.startswith('F ') and l.split()[1] == frame), None)
want = line(W + '/run/c-ref/log'); assert want, 'no such frame in the reference'
def good(lo, hi): # these interpreted: right?
    d = f'{W}/run/bi-{lo}-{hi}'; os.makedirs(d, exist_ok=True)
    a = [x for x in open(W + '/run/c-ref/args.txt').read().split('\n') if x]
    for k in ('--io', '--ram', '--calls'):
        if k in a: i = a.index(k); del a[i:i + 4]
    a[a.index('--frames') + 1] = frame; a[a.index('--every') + 1] = frame; a[a.index('--vram') + 1] = 'v'
    a += ['--interp', f'{F[lo]:x}', f'{F[hi]:x}']
    open(d + '/args.txt', 'w').write('\n'.join(a) + '\n')
    with open(d + '/log', 'w') as f:
        try: subprocess.run([H + '/run.sh', W + '/rv.elf', d], stdout=f, stderr=f, timeout=int(os.environ.get('T', 240)))
        except subprocess.TimeoutExpired: pass
    r = line(d + '/log'); ok = bool(r) and r[0] == want[0] and r[2] == want[2]
    print(f'interpreted {F[lo]:08X}-{F[hi]:08X}: {"right" if ok else "wrong"}', flush=True); subprocess.run(['rm', '-rf', d]); return ok
from concurrent.futures import ThreadPoolExecutor
n = len(F) - 1
if sys.argv[2:3] == ['interpreter']: # which function is wrong when interpreted (and right translated)
    lo, hi = 0, n
    while hi - lo > 1:
        m = (lo + hi) // 2
        with ThreadPoolExecutor(2) as ex: a, b = ex.map(lambda r: good(*r), ((lo, m), (m, hi)))
        if not a: hi = m
        elif not b: lo = m
        else: print('right in halves'); break
    sys.exit(f'wrong interpreted: {F[lo]:08X}-{F[hi]:08X}')
if not good(0, n): sys.exit('wrong with everything interpreted: the interpreter, or the runtime')
lo, hi = 0, n
while hi - lo > 1: # (one culprit assumed; with several, the first half that alone is right, or both are needed)
    m = (lo + hi) // 2
    with ThreadPoolExecutor(2) as ex: a, b = ex.map(lambda r: good(*r), ((lo, m), (m, hi)))
    if a: hi = m
    elif b: lo = m
    else: print('both halves have one'); break
print(f'culprit: {F[lo]:08X}-{F[hi]:08X}')
