#!/usr/bin/env python3
"""Which of the game's compiled functions run in the bench's cases, and how much of each: what a comparison can check.

    WORK=... build.sh rv count.elf -DRV_NO_NATIVE -DRV_COUNT -DRV_CODE_BYTES=0x200000u      (then run.sh in each case)
    cover.py <folder of the cases> [out.json]

counts.txt (in each case's folder) has how often each stretch of code ran.
"""
import collections
import glob
import json
import os
import re
import struct
import sys

D = os.path.join(os.path.dirname(os.path.abspath(__file__)), '../../..') + '/'
exe=open(D+'disks/us/SLUS_008.84','rb').read()
w=lambda a: struct.unpack_from('<I',exe,a-0x80010000+0x800)[0]
names=[m for f in ('game','game_57738','game_5B67C','game_5D970') for m in re.findall(r'INCLUDE_ASM\("[^"]*", (\w+)\)',open(D+f'src/{f}.c').read())]
syms={m[1]:int(m[2],16) for f in ('symbols.psyq.us.txt','symbols.us.txt') for m in re.finditer(r'^(\w+)\s*=\s*0x([0-9A-Fa-f]+)',open(D+'config/'+f).read(),re.M)}
at={(int(n[5:],16) if n.startswith('func_') else syms[n]):n for n in names}
cfg=open(D+'recomp/rv/rv_config_us.h').read()
funcs=sorted(int(x,16) for x in re.findall(r'0x(\w+)',re.search(r'rv_funcs\[[^=]*=\s*\{(.*?)\};',cfg,re.S)[1]))
native={int(l.split()[0],16) for l in open(D+'recomp/native.us.txt') if l.startswith('0x')}
cnt=collections.Counter(); blocks=collections.defaultdict(set)
for x in glob.glob(sys.argv[1] + '/*/counts.txt'):
    for l in open(x):
        if l[0]=='S': _,p,s,e,n=l.split(); cnt[int(p,16)]+=int(n)
starts=sorted(at)
rows=[]; callers=collections.defaultdict(set); callees={}
for k,a in enumerate(starts):
    e=min([x for x in (starts[k+1] if k+1<len(starts) else 0x8006044c, 0x80057734 if a<0x80057734 else 1<<32) if x>a])
    L=[w(p) for p in range(a,e,4)]
    while L and L[-1]==0: L.pop()
    e=a+4*len(L)
    ls={a}; ind=0; gte=0; hand=0; cs=set()
    for i,x in enumerate(L):
        op=x>>26; pc=a+4*i
        if op in(1,4,5,6,7): ls|={pc+4+((x&0xffff)-(0x10000 if x&0x8000 else 0))*4,pc+8}
        elif op==2: ls|={0x80000000|(x&0x3ffffff)<<2,pc+8}
        elif op==3: cs.add(0x80000000|(x&0x3ffffff)<<2); ls.add(pc+8)
        elif op==0 and x&63==9: ind+=1; ls.add(pc+8)
        elif op==0 and x&63 in(32,34) or op==8: hand+=1
        elif op in(18,50,58): gte+=1
    ls={l for l in ls if a<=l<e}
    work=0; cur=0
    for i in range(len(L)):
        if a+4*i in ls or cnt[a+4*i]: cur=cnt[a+4*i]
        work+=cur
    callees[a]=cs
    for c in cs: callers[c].add(a)
    rows.append(dict(a=a,name=at[a],size=len(L),calls=cnt[a],cover=sum(1 for l in ls if cnt[l])/max(1,len(ls)),work=work,ind=ind,gte=gte,hand=hand))
for r in rows: r['callers']=len(callers[r['a']]); r['native']=r['a'] in native; r['callees']=sorted('%X'%c for c in callees[r['a']])
if len(sys.argv) > 2: json.dump(rows, open(sys.argv[2], 'w'))
if __name__=='__main__':
    T=sum(r['size'] for r in rows); run=[r for r in rows if r['calls']]
    print(len(rows),'functions',T,'instructions; ran:',len(run),sum(r['size'] for r in run),'; hand',sum(1 for r in rows if r['hand']),sum(r['size'] for r in rows if r['hand']))
    print('covered fully:',sum(1 for r in run if r['cover']==1),'; 80%+:',sum(1 for r in run if r['cover']>=.8))
    for lo,hi in ((0,8),(8,20),(20,50),(50,100),(100,200),(200,400),(400,9999)): q=[r for r in rows if lo<r['size']<=hi and not r['hand']]; print(f'{lo}-{hi}: {len(q)} functions, {sum(r["size"] for r in q)} instr, {sum(1 for r in q if r["calls"])} ran')
    for r in sorted(rows,key=lambda r:-r['work'])[:45]: print('%X %5d instr %8d calls %3d%% cover %6.1fM ind%d gte%d hand%d callers%d %s'%(r['a'],r['size'],r['calls'],100*r['cover'],r['work']/1e6,r['ind'],r['gte'],r['hand'],r['callers'],'NATIVE' if r['native'] else ''))
