#!/usr/bin/env python3
# *******************************************************************************************
# *******************************************************************************************
#
#       Name :      getroms.py
#       Purpose :   Finds the CreatiVision's BIOS in your files.
#       Date :      25th December 2026
#       Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
#
# *******************************************************************************************
# *******************************************************************************************
#
#       python3 getroms.py <directory or .zip> [...]
#
#       The BIOS is looked for in what you have, and in zip files, by its SHA-1, whatever it is called. It is put in
#       build/roms/creativision with its right name, where the PC's emulator looks as well as in /systems/roms/creativision on its
#       storage. "control.py roms" sends it from there to the SD card. Nothing is downloaded : it is VTech's. See
#       documents/roms.md. The CreatiVision's is used if the FunVision's is there too.
#
import hashlib,os,sys,zipfile

TARGET = os.path.join(os.path.dirname(os.path.abspath(__file__)),"../../build/roms/creativision")
ROMS = [ (2048,"5ac620c529e4965efb5560fe824854a44c983757","CreatiVision"),(2048,"c280b20c8074ba9abb4be4338b538361dfae517f","FunVision") ]

def Files(source):                                                              # (where, size, a function to read it) of each
    if os.path.isfile(source): paths = [source]
    else: paths = [os.path.join(base,name) for base,_,names in os.walk(source) for name in sorted(names)]
    for path in paths:
        if path.lower().endswith(".zip") and zipfile.is_zipfile(path):
            with zipfile.ZipFile(path) as z:
                for info in z.infolist(): yield path + " : " + info.filename,info.file_size,lambda: z.read(info)
        else: yield path,os.path.getsize(path),lambda: open(path,"rb").read()

def Main(sources):
    found = {}
    for source in sources:
        for where,size,read in Files(source):
            if size != ROMS[0][0]: continue
            data = read();sha = hashlib.sha1(data).hexdigest()
            for _,wanted,machine in ROMS:
                if sha == wanted and machine not in found: found[machine] = (data,where)
    for _,_,machine in ROMS:
        if machine not in found: continue
        os.makedirs(TARGET,exist_ok = True)
        with open(os.path.join(TARGET,"bios.rom"),"wb") as f: f.write(found[machine][0])
        print("bios.rom, the {0}'s : {1}\nIt is in {2}".format(machine,found[machine][1],os.path.normpath(TARGET)))
        return
    sys.exit("The BIOS isn't there")

if __name__ == "__main__": Main(sys.argv[1:])
