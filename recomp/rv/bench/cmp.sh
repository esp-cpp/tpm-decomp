#!/bin/bash
# cmp.sh FRAMES EVERY [ref args]: ref.elf against rv.elf (build.sh), the first line that differs
#   CASE=L1 DISC=<disc.bin> cmp.sh 5000 50     in a case of cases.py's (without it: what is in run/args.txt)
D=$(cd "$(dirname "$0")/../../.." && pwd); W=${WORK:-$D/build/rv-bench}; H=$(cd "$(dirname "$0")" && pwd); from=$W/run/args.txt
[ -z "$CASE" ] || { from=$W/run/cases/$CASE/args.txt; python3 -I "$H/cases.py" "${EXE:-$D/disks/us/SLUS_008.84}" "${DISC:?the disc image}" "$W/run/cases" "$CASE" || exit 1; }
O=$X; X=$X${CASE:+-$CASE} # (a folder for each)
for e in ref$O rv$O; do
  mkdir -p $W/run/c-$e${CASE:+-$CASE}
  python3 -I - "$from" "$W/run/c-$e${CASE:+-$CASE}/args.txt" $1 $2 $e <<'PY'
import sys
a=open(sys.argv[1]).read().split('\n')
for k,v in (('--frames',sys.argv[3]),('--every',sys.argv[4]),('--vram','out.vram')): a[a.index(k)+1]=v
import os
if os.environ.get('IO'): a=[x for x in a if x]+['--io','io.txt',*os.environ['IO'].split()]
for x in os.environ.get('WORDS','').split(): a=[y for y in a if y]+['--word',x]
if os.environ.get('INTERP') and sys.argv[5]=='rv': a=[x for x in a if x]+['--interp',*os.environ['INTERP'].split()]
if os.environ.get('CALLS'): a=[x for x in a if x]+['--calls','calls.txt',*os.environ['CALLS'].split()]
if os.environ.get('RAM'): a=[x for x in a if x]+['--ram','ram.bin',*os.environ['RAM'].split()]
if os.environ.get('ARGS'): a=[x for x in a if x]+os.environ['ARGS'].split()
if os.environ.get('PLAY'):
    import random
    random.seed(int(os.environ['PLAY'])); f=1700
    for _ in range(56): a=[x for x in a if x]+['--press','%d:%#x'%(f,random.choice([0x10,0x20,0x40,0x80,0x90,0x30])|random.choice([0,0,0x4000,0x8000,0x2000,0x1000,0x800,0x400]))]; f+=random.choice([12,12,25,60])
open(sys.argv[2],'w').write('\n'.join(x for x in a if x)+'\n')
PY
  timeout ${T:-300} $H/run.sh $W/$e.elf $W/run/c-$e${CASE:+-$CASE} > $W/run/c-$e${CASE:+-$CASE}/log 2>&1 &
done; wait
python3 -I - $W/run/c-ref$X/log $W/run/c-rv$X/log <<'PY'
import sys
R,V=[[l.split() for l in open(f,errors='ignore') if l.startswith('F ')] for f in sys.argv[1:3]]
n=0
for a,b in zip(R,V):
    if a[1]!=b[1] or a[3]!=b[3] or a[5]!=b[5] or a[9]!=b[9]:
        print('FIRST DIFFERENCE at frame',a[1],'\n  ref',*a[2:10],'\n  rv ',*b[2:10]); break
    n+=1
print(n,'of',len(R),'lines the same; rv has',len(V)); s=lambda X:sum(float(x[10]) for x in X[:min(len(R),len(V))])
g=lambda X:sum(float(x[13]) for x in X[:min(len(R),len(V))] if len(x)>13)
print('instructions: ref %.0f M, rv %.0f M; without drawing, sound, disc: ref %.0f M, rv %.0f M'%(s(R),s(V),g(R),g(V)))
PY
grep -vE '^F ' $W/run/c-rv$X/log | tail -${L:-4} | cut -c1-170
if [ -n "$IO" ]; then python3 -I - $W/run/c-ref$X/io.txt $W/run/c-rv$X/io.txt <<'PY'
import sys
a,b=[open(f,errors='ignore').read().split('\n') for f in sys.argv[1:3]]
for i,(x,y) in enumerate(zip(a,b)):
    if x!=y:
        print('hardware access',i,'differs:'); [print('  ref',a[k] if k<len(a) else '-','   rv',b[k] if k<len(b) else '-') for k in range(max(0,i-6),i+5)]; break
else: print('hardware accesses: the same', min(len(a),len(b)), len(a), len(b))
PY
fi
if [ -n "$RAM" ]; then python3 -I - $W/run/c-ref$X/ram.bin $W/run/c-rv$X/ram.bin <<'PY'
import sys,struct
A,B=[open(f,'rb').read() for f in sys.argv[1:3]]; Z=514*4; seen=set()
a0,b0=[open(f+'.0','rb').read() for f in sys.argv[1:3]]
d0=[i for i in range(0,len(a0),4) if a0[i:i+4]!=b0[i:i+4]]; print('RAM at the start: differs in',len(d0),'words:',[hex(0x80000000+i) for i in d0[:12]])
n=0
for k in range(min(len(A),len(B))//Z):
    x=struct.unpack_from('<514I',A,k*Z); y=struct.unpack_from('<514I',B,k*Z)
    if x[:2]!=y[:2]: print('the times part at poll',k); break
    for p in range(512):
        if x[2+p]!=y[2+p] and p not in seen:
            seen.add(p); n+=1
            if n<30: print(f'poll {k} now {x[0]|x[1]<<32}: page {0x80000000+4096*p:08X} differs')
PY
fi
if [ -n "$CALLS" ]; then python3 -I - $W/run/c-ref$X/calls.txt $W/run/c-rv$X/calls.txt <<'PY'
import sys
# (functions with several entries are named by their first one in the C build)
skip={'80040b70','80041dac','80041dec','80042fa0','80052618','80055148','80058e78','80059ac8','8005fbc0','800610a4','800838e4','80161d08','801667d4','800610a4','8006110c'}
a,b=[[l for l in open(f,errors='ignore').read().split('\n') if l[:8] not in skip] for f in sys.argv[1:3]]
for i,(x,y) in enumerate(zip(a,b)):
    if x!=y:
        print('call',i,'differs:'); [print('  ref',(a[k] if k<len(a) else '-').ljust(46),'rv',b[k] if k<len(b) else '-') for k in range(max(0,i-10),i+6)]; break
else: print('calls: the same', len(a), len(b))
PY
fi
if [ -n "$WORDS" ]; then python3 -I - $W/run/c-ref$X/log $W/run/c-rv$X/log <<'PY'
import sys
def rd(f):
    o=[];last=None
    for l in open(f,errors='ignore'):
        if l.startswith('F '): last=l.split()
        elif l.startswith('   words') and last: o.append((last[1],last[9],l.split()[1:]))
    return o
seen=set()
for a,b in zip(rd(sys.argv[1]),rd(sys.argv[2])):
    for i,(x,y) in enumerate(zip(a[2],b[2])):
        if x!=y and i not in seen: seen.add(i); print('word',i,'differs first at frame',a[0],'now',a[1],x,y)
PY
fi
