#!/usr/bin/env python3
# *******************************************************************************************
# *******************************************************************************************
#
#       Name :      machine.py
#       Purpose :   What belongs to the CreatiVision in control.py.
#       Date :      27th December 2026
#       Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
#
# *******************************************************************************************
# *******************************************************************************************
#
#       control.py is the same in every emulator. The settings, and what they do, are at its start.
#
# *******************************************************************************************
# *******************************************************************************************

import time
from control import *

NAME = "the CreatiVision"
GREETING = "CRVCONTROL"
ROMS = "creativision"
HAS = "try sound regs type joy menu"
PARTS = [("machine","the 6502, the video chip and the sound chip"),("video","drawing the lines that have changed"),
         ("control","control.py's commands"),
         ("menu","the menu and the special keys"),("update","COMUpdate : USB and keyboard polling")]
REGISTERS = ["A","X","Y","S","P","PC"]
FLAGS = ("P","NV-BDIZC")
PLAYERS = {}
START_DIRECTORY = "/software/creativision"
TYPING = None

STICK = { "up":(3,),"down":(1,),"left":(5,),"right":(2,),"upleft":(3,4),"upright":(2,6),"downleft":(5,6),"downright":(0,1) }
CONTROLS = { name:(0,lines) for name,lines in STICK.items() }
CONTROLS.update({ name + "2":(2,lines) for name,lines in STICK.items() })
CONTROLS.update({ "fire":(1,(7,)),"fireb":(0,(7,)),"fire2":(3,(7,)),"fireb2":(2,(7,)),"shift":(1,(7,)),"ctrl":(0,(7,)),"1":(0,(2,3)),"space":(2,(2,3)) })
FRAME_RATES = [1e6 / 19937,1e6 / 16688]                                         # PAL, NTSC

JOYSTICK = { name:sum(1 << (24 - row * 8 + line) for line in lines) for name,(row,lines) in CONTROLS.items() }

@Command("cart [name | -]","what cartridge is in, or change it","media",(0,1))
def Cart(link,storage,words,args):
    if words and words[0] != "?":                                               # (? once asked what is in.)
        link.Command("CART",*([] if words[0].lower() in ("-","none") else [ Name(words[0]) ]),timeout = 60)
    ShowIn("cartridge",Text(link.Command("GETCART")))

@Command("start <file>","put in a cartridge that is on the storage, and start it","media",(1,1))
def Start(link,storage,words,args):
    link.Command("CART",Name(words[0]),timeout = 60)

def Joystick(link,player,bits):                                                 # A byte for each row of the keyboard
    link.Command("HOLD","{0:08X}".format(bits),"0")

def WaitTyped(link,timeout = 60):                                               # (Nothing is typed while it is paused.)
    end = time.time() + timeout
    while int(link.Command("TYPE"),16) > 0 and link.Command("STATUS").split()[0] == "0":
        if time.time() > end: raise ControlError("Nothing is taking what is typed")
        time.sleep(0.1)

def TypeBytes(text):                                                            # (The emulator knows \\n and the others.)
    return text.encode("latin-1")

def RealRate(link):
    return FRAME_RATES[int(link.Command("NTSC"),16)]

Setting("ntsc","an NTSC one, or PAL ; changing it resets")
@Command("autostart [off | on]","whether a cartridge starts without a key","machine",(0,1))
def AutoStart(link,storage,words,args):
    print(("off","on")[int(link.Command("START",*[ OnOff(w) for w in words ]),16)])

@Command("resetkey","the console's Reset key","input")
def ResetkeyCommand(link,storage,words,args):
    link.Command("RESETKEY")
