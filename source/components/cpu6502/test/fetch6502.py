#!/usr/bin/env python3
# *******************************************************************************************
# *******************************************************************************************
#
#       Name :      fetch6502.py
#       Purpose :   Gets SingleStepTests' tests of the 6502, as one small file for harness.c.
#       Date :      25th December 2026
#       Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
#
# *******************************************************************************************
# *******************************************************************************************
#
#       usage : fetch6502.py <version> <file>
#
#       There are 10,000 for each opcode. Only the start of each file is got, and the first 1,000 kept. One is :
#       the opcode, then before and after : PC (2 bytes, low first), S, A, X, Y, P, how many bytes of memory, and
#       each one's address (2) and value ; then the cycles.
#
# *******************************************************************************************

import json,struct,sys,time,urllib.request
from concurrent.futures import ThreadPoolExecutor

URL = "https://raw.githubusercontent.com/SingleStepTests/65x02/{0}/6502/v1/{1:02x}.json"
COUNT,PART = 1000,900000

def State(s):
    ram = b"".join(struct.pack("<HB",a,v) for a,v in s["ram"])
    return struct.pack("<HBBBBBB",s["pc"],s["s"],s["a"],s["x"],s["y"],s["p"],len(s["ram"])) + ram

def Fetch(opcode):
    request = urllib.request.Request(URL.format(sys.argv[1],opcode),headers = { "Range":"bytes=0-{0}".format(PART) })
    for attempt in range(5):
        try:
            text = urllib.request.urlopen(request,timeout = 60).read().decode()
            break
        except OSError:
            if attempt == 4:
                raise
            time.sleep(2 + attempt * 3)
    decoder,p,out = json.JSONDecoder(),1,[]
    while len(out) < COUNT:
        while text[p] in ", \r\n":
            p += 1
        test,p = decoder.raw_decode(text,p)
        out.append(bytes([opcode]) + State(test["initial"]) + State(test["final"]) + bytes([len(test["cycles"])]))
    return b"".join(out)

with ThreadPoolExecutor(16) as pool:
    data = b"".join(pool.map(Fetch,range(256)))
open(sys.argv[2],"wb").write(data)
print("{0} : {1} tests, {2} bytes".format(sys.argv[2],COUNT * 256,len(data)))
