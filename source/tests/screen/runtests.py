#!/usr/bin/env python3
# *******************************************************************************************
# *******************************************************************************************
#
#       Name :      runtests.py
#       Purpose :   Run cartridges with the controls pressed, and check what they did.
#       Date :      25th December 2026
#       Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
#
# *******************************************************************************************
# *******************************************************************************************
#
#       python3 runtests.py [-e <emulator>] [-u]
#
#       expected.txt has a line for each run : the SHA-1 of what -dump saves (memory, registers, cycles and
#       VRAM) and of the display, after 1500 frames with keys pressed at random (-random 1), then the cartridge's file.
#       One is looked for in disks/carts, and is left out if it isn't there, as they aren't in the repository.
#       -u writes expected.txt again, when a change is meant to alter them.
#
#       The exit status is the number that failed.
#
# *******************************************************************************************
# *******************************************************************************************

import sys,os,glob,hashlib,subprocess,tempfile
from concurrent.futures import ThreadPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(HERE)))
EXPECTED = os.path.join(HERE,"expected.txt")

def Find():                                                                     # Name -> file
    files = [f for kind in ("rom",) for f in glob.glob(os.path.join(ROOT,"disks/carts/**/*." + kind),recursive = True)]
    return { os.path.basename(f):f for f in files }

def RunOne(emulator,cartridge):                                                 # -> the two SHA-1s
    with tempfile.TemporaryDirectory(prefix = "crvtests") as storage:
        picture,memory = os.path.join(storage,"picture"),os.path.join(storage,"memory")
        subprocess.run([emulator,"-headless","-storage",storage,"-bios",os.path.join(ROOT,"build/roms/creativision/bios.rom"),"-cart",cartridge,"-speed","0","-frames","1500","-random","1",
                        "-screenshot",picture,"-dump",memory],check = True,capture_output = True,timeout = 100)
        return [hashlib.sha1(open(f,"rb").read()).hexdigest() for f in (memory,picture)]

def Main(args):
    emulator = args[args.index("-e") + 1] if "-e" in args else os.path.join(ROOT,"build","crvision")
    files = Find()
    if "-u" in args: jobs = [(name,None) for name in sorted(files)]
    else: jobs = [(l.rstrip("\n").split(" ",2)[2],l.split()[:2]) for l in open(EXPECTED) if not l.startswith("#")]
    there = [j for j in jobs if j[0] in files]
    with ThreadPoolExecutor(8) as pool: results = list(pool.map(lambda j: RunOne(emulator,files[j[0]]),there))
    if "-u" in args:
        with open(EXPECTED,"w") as f:
            f.write("# The memory, registers and picture ; the display ; the cartridge (runtests.py)\n")
            for (name,_),r in zip(there,results): f.write("{0} {1} {2}\n".format(*r,name))
        return 0
    failed = 0
    for (name,expected),r in zip(there,results):
        wrong = [what for what,a,b in zip(("machine","display"),r,expected) if a != b]
        failed += 1 if wrong else 0
        if wrong: print("{0} : the {1} differs".format(name," and ".join(wrong)))
    print("{0} of {1} passed, {2} not there".format(len(there) - failed,len(there),len(jobs) - len(there)))
    return min(failed,100)

if __name__ == "__main__": sys.exit(Main(sys.argv[1:]))
