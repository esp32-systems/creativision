#!/usr/bin/env python3
# *******************************************************************************************
# *******************************************************************************************
#
#       Name :      runcarts.py
#       Purpose :   Runs the test cartridges here, and checks what they do.
#       Date :      25th December 2026
#       Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
#
# *******************************************************************************************
# *******************************************************************************************
#
#       bustest     Reads the RAM's and the cartridge's repeats, and what isn't there. What it should read is what it
#                   read in MAME.
#       checktest   Does each of the odd things that -check looks for, once.
#       keytest     Shows the rows of keys (try it by hand too). Four keys are pressed, one on each row.
#       psgtest     Plays a step every 0.375s : the pitches should be MAME's, and the volume steps 2dB.
#
#       vdptest     Writes a video register between an address and its data, then shows two characters with Graphics II's masks.
#
#       Their .rom files are made by ca65 and ld65 (cc65) : ca65 <name>.s -o x.o ; ld65 -t none x.o -o <name>.rom
#       The exit status is the number that failed.
#
# *******************************************************************************************

import os,struct,subprocess,sys,tempfile
import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(HERE)))

def Run(folder,name,*options):
    subprocess.run([os.path.join(ROOT,"build/crvision"),"-storage",folder,"-bios",os.path.join(ROOT,"build/roms/creativision/bios.rom"),"-headless","-speed","0",
                    "-nostartreset","-cart",os.path.join(HERE,name + ".rom"),*options],check = True,capture_output = True,timeout = 60)

def Bus(d):
    Run(d,"bustest","-frames","60","-dump",d + "/m")
    wanted = bytes.fromhex("5a5aa57878ffffffffffff000000007f00000066ff2cfeee")
    return open(d + "/m","rb").read()[0x300:0x300 + len(wanted)] == wanted

ODD = """instructions run in RAM : 0
write pc B006 : 0400 (1)
read  pc B009 : 0C00 (1)
write pc B00C : 1004 (1)
write pc B00F : 2000 (1)
read  pc B012 : 3001 (1)
write pc B015 : 8000 (1)
PA4/5 pc B01A : direction 00 output 00 -> direction 01 output 00 (PA5 PA4) (1)
PA4/5 pc B01F : direction 01 output 00 -> direction 11 output 00 (PA5 PA4) (1)
run   pc 0600 : 0600 (1)
read  pc 0600 : 0600 (1)
"""

def Check(d):
    Run(d,"checktest","-frames","60","-check",d + "/c")
    return open(d + "/c").read() == ODD

def Video(d):                                                                   # The first character is ink, and the next paper
    Run(d,"vdptest","-frames","60","-dump",d + "/m","-screenshot",d + "/p")
    row = open(d + "/p","rb").read().split(b"\n",3)[3][(24 * 3 + 10) * 1280 * 3:][:1280 * 3]
    seen = [ row[x * 3:x * 3 + 3] for x in range(1280) ]
    red,blue = [ [ n for n,c in enumerate(seen) if c[a] > c[b] + 50 ] for a,b in ((0,2),(2,0)) ]
    return open(d + "/m","rb").read()[0x300:0x302] == b"\x99\0" and red != [] and blue != [] and red[0] < blue[0]

def Keys(d):                                                                    # The rows are in $10-$13
    Run(d,"keytest","-frames","200","-press","up@100+200,a@100+200,space@100+200,return@100+200","-dump",d + "/k")
    return open(d + "/k","rb").read()[0x10:0x14] == bytes([0x08,0x11,0x0C,0x09])

PITCHES = { 0.42:248,1.18:974,1.93:59,3.42:129,4.17:522,4.92:490 }              # Seconds : Hz
VOLUMES = [5.30,6.05,6.80,7.55,8.30,9.05,9.80,10.55]                            # Two steps between each

def Sound(d):
    Run(d,"psgtest","-frames","700","-sound",d + "/s")
    samples = np.frombuffer(open(d + "/s","rb").read()[44:],np.int16).astype(float)
    def At(t):
        part = samples[int(t * 44100):int(t * 44100) + 8192]
        part = part - part.mean()
        f = np.abs(np.fft.rfft(part * np.hanning(8192)))
        return (np.argmax(f[3:]) + 3) * 44100 / 8192,np.sqrt((part ** 2).mean())
    good = all(abs(At(t)[0] - hz) < 6 for t,hz in PITCHES.items())
    levels = [At(t)[1] for t in VOLUMES]
    return good and all(abs(20 * np.log10(a / b) - 4) < 0.3 for a,b in zip(levels,levels[1:]))

failed = 0
for name,test in (("bustest",Bus),("checktest",Check),("keytest",Keys),("psgtest",Sound),("vdptest",Video)):
    with tempfile.TemporaryDirectory(prefix = "crvcarts") as folder: good = test(folder)
    failed += not good
    print("{0:<10} {1}".format(name,"passed" if good else "FAILED"))
sys.exit(failed)
