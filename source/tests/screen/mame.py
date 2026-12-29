#!/usr/bin/env python3
# *******************************************************************************************
# *******************************************************************************************
#
#       Name :      mame.py
#       Purpose :   Compares the picture with MAME's, for some cartridges.
#       Date :      25th December 2026
#       Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
#
# *******************************************************************************************
# *******************************************************************************************
#
#       usage : mame.py <frames> <cartridge.rom> ...
#
#       How many of the picture's 256 x 192 pixels aren't the same after that many frames. The two have their own
#       colours for the chip's fifteen, so each of ours is matched with MAME's that is most often in its place. MAME
#       (crvision) must be installed, and numpy and ImageMagick.
#
# *******************************************************************************************

import os,shutil,subprocess,sys,tempfile
import numpy as np
from concurrent.futures import ThreadPoolExecutor

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(os.path.dirname(HERE)))
BIOS = os.path.join(ROOT,"build/roms/creativision/bios.rom")

def Read(data):                                                                 # A PPM -> a colour number for each pixel
    _,size,_,pixels = data.split(b"\n",3)
    w,h = map(int,size.split())
    p = np.frombuffer(pixels,np.uint8).reshape(h,w,3).astype(int)
    return p[...,0] << 16 | p[...,1] << 8 | p[...,2]

def Compare(frames,cartridge):
    with tempfile.TemporaryDirectory(prefix = "crvmame") as d:
        os.makedirs(d + "/systems/roms/creativision");shutil.copy(BIOS,d + "/systems/roms/creativision/crvision.u20");shutil.copy(cartridge,d + "/cart.rom")
        subprocess.run(["mame","crvision","-rompath","roms","-cart","cart.rom","-sound","none","-nothrottle","-video","soft","-snapshot_directory","snap",
                        "-autoboot_script",os.path.join(HERE,"../traces/snap.lua"),"-skip_gameinfo","-noplugins"],cwd = d,timeout = 100,
                        capture_output = True,env = dict(os.environ,FRAMES = str(frames),SDL_VIDEODRIVER = "dummy"))
        subprocess.run([os.path.join(ROOT,"build/crvision"),"-storage",d,"-bios",BIOS,"-headless","-nostartreset","-speed","0","-frames",str(frames),
                        "-cart",cartridge,"-screenshot",d + "/ours.ppm"],capture_output = True,timeout = 100)
        ours = Read(open(d + "/ours.ppm","rb").read())[73:649:3,257:1025:3]     # (The middle of each pixel)
        theirs = Read(subprocess.run(["magick",d + "/snap/crvision/0000.png","ppm:-"],capture_output = True).stdout)
    best = None                                                                 # MAME's border may be another size
    top,left = theirs.shape[0] - 192,theirs.shape[1] - 256
    for y in range(top + 1):
        for x in range(left + 1):
            t,wrong = theirs[y:y + 192,x:x + 256],0
            for c in np.unique(ours):
                n = np.unique(t[ours == c],return_counts = True)[1]
                wrong += n.sum() - n.max()
                if best is not None and wrong >= best: break
            if best is None or wrong < best: best = wrong
        if best == 0: break
    return best

def Main(frames,cartridges):
    with ThreadPoolExecutor(6) as pool: results = list(pool.map(lambda c: Compare(frames,c),cartridges))
    for c,n in zip(cartridges,results): print("{0:<28} {1}".format(os.path.basename(c),"the same" if n == 0 else "{0} pixels".format(n)))
    return sum(n != 0 for n in results)

if __name__ == "__main__": sys.exit(Main(int(sys.argv[1]),sys.argv[2:]))
