#!/usr/bin/env python3
#
#       cmptrace.py ours mame : compare a -trace from build/crvision with a MAME trace
#       (trace.lua). Each line is the PC and A X Y S P before an instruction. P is compared
#       without bits 4 and 5 (B and the unused bit : not real flags). The traces are
#       compared from the first line where both have the same state (the registers are not
#       the same at power on) ; the first difference after that is reported, with context.
#
import sys,re
def ours(f):
    out=[]
    for l in open(f):
        m=re.match(r'([0-9A-F]{4}) A=(..) X=(..) Y=(..) S=(..) P=(..)',l)
        if m: out.append((int(m.group(1),16),)+tuple(int(m.group(k),16) for k in range(2,7))+(l.rstrip(),))
    return out
def mame(f):
    out=[]
    for l in open(f):
        m=re.match(r'A=(..) X=(..) Y=(..) S=(..) P=(..)\s+([0-9A-F]{4}):(.*)',l)
        if m: out.append((int(m.group(6),16),)+tuple(int(m.group(k),16) for k in range(1,6))+(l.rstrip(),))
    return out
def state(t): return t[:5]+(t[5] & 0xCF,)
a=ours(sys.argv[1]); b=mame(sys.argv[2])
start=next((i for i in range(min(len(a),len(b))) if state(a[i])==state(b[i])),None)
if start is None: print('no common state'); sys.exit(1)
i=start
while i<len(a) and i<len(b) and state(a[i])==state(b[i]): i+=1
if i<len(a) and i<len(b):
    print('difference at line',i,'(the same from line',start,')')
    for k in range(max(0,i-6),i+2):
        print(' ours:',a[k][6]); print(' mame:',b[k][6])
print('the same for',i-start,'instructions ; ours',len(a),'mame',len(b))
