#!/usr/bin/env python3
"""Decompiled functions into their places in src/, and into recomp/native.us.txt.

    tools/put.py FILE...

A file has sections: a line "//@ func_800126A8 2 v" (name, number of arguments, v: no result, hw: talks to the hardware;
"-" for the arguments: only into src/, it does not run yet), then what comes in place of its INCLUDE_ASM line: C, and the
types and declarations that are needed from there on. One that is there already is replaced.
"""
import glob
import os
import re
import sys

D = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..") + "/"
srcs={f:open(f).read() for f in glob.glob(D+'src/*.c')}
nat=open(D+'recomp/native.us.txt').read()
syms={m[1]:int(m[2],16) for f in ('symbols.psyq.us.txt','symbols.us.txt') for m in re.finditer(r'^(\w+)\s*=\s*0x([0-9A-Fa-f]+)',open(D+'config/'+f).read(),re.M)}
n=0
for fn in sys.argv[1:]:
    for sec in re.split(r'^//@ ',open(fn).read(),flags=re.M)[1:]:
        head,body=sec.split('\n',1); w=head.split(); name=w[0]
        if '//@end' in body: body=body.split('//@end')[0]
        body=body.strip('\n')+'\n'
        for f in srcs:
            L=srcs[f].split('\n'); k=next((i for i,l in enumerate(L) if re.match(r'INCLUDE_ASM\("[^"]*", %s\);'%name,l)),None)
            if k is None: continue
            seg=re.match(r'INCLUDE_ASM\("([^"]*)"',L[k])[1]; i,j=k,k+1
            if k and L[k-1]=='#ifndef NON_MATCHING':
                i=k-1; j=i; d=0
                while True:
                    if re.match(r'#\s*if',L[j]): d+=1
                    if re.match(r'#\s*endif',L[j]): d-=1
                    j+=1
                    if d==0: break
            L[i:j]=['#ifndef NON_MATCHING',L[k],'#else']+body.rstrip('\n').split('\n')+['#endif']
            srcs[f]='\n'.join(L); break
        else: sys.exit('no INCLUDE_ASM of '+name)
        if w[1]!='-':
            a=int(name[5:],16) if name.startswith('func_') else syms[name]
            nat='\n'.join(l for l in nat.split('\n') if not l.startswith('0x%08X '%a)).rstrip('\n')+'\n0x%08X %s\n'%(a,' '.join(w))
        n+=1
L=nat.rstrip('\n').split('\n'); h=[l for l in L if not l.startswith('0x')]; nat='\n'.join(h+sorted(l for l in L if l.startswith('0x')))+'\n'
open(D+'recomp/native.us.txt','w').write(nat)
for f,s in srcs.items(): open(f,'w').write(s)
print(n,'put;',nat.count('\n0x'),'native')
