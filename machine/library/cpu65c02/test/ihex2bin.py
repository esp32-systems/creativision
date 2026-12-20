#!/usr/bin/env python3
#
#       ihex2bin.py <in.hex> <out.bin> : an Intel hex file (as65 -h0) as a 64K binary image.
#
import sys
img = bytearray(0x10000)
for line in open(sys.argv[1]):
    line = line.strip()
    if not line.startswith(':'): continue
    b = bytes.fromhex(line[1:])
    count,address,kind = b[0],(b[1] << 8) | b[2],b[3]
    if kind == 0: img[address:address+count] = b[4:4+count]
open(sys.argv[2],'wb').write(img)
