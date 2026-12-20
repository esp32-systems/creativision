# Controls

The CreatiVision has two controllers. Each has a joystick, two side buttons, and half of the keyboard. Together the two halves make the 48-key keyboard. Some keys are wired to the same lines as the side buttons, so pressing one is the same as pressing the other (spec.md section 6). The code is in machine/apps/crvision/input.c.

## Keyboard

| CreatiVision | PC |
|---|---|
| A-Z, 0-9 | the same keys |
| , . / | the same keys |
| ; | ; |
| : | ' (apostrophe) |
| RETURN | Enter |
| SPACE | Space |
| ← | Backspace |
| → | Tab |
| SHIFT (P1 button 1) | either Shift |
| CTRL (P1 button 2) | either Ctrl |
| - = (P2 button 1) | - or = |

Some keys share lines with the joysticks:
- Key 1 is on the player 1 joystick row.
- SPACE is on the player 2 joystick row.

## Gamepads

Gamepad 1 is player 1 and gamepad 2 is player 2.

| Gamepad | Controller |
|---|---|
| D-pad | the joystick, 8 directions |
| A or X (right, top) | button 1 (player 1: SHIFT, player 2: - =) |
| B or Y (bottom, left) | button 2 (player 1: CTRL, player 2: →) |

Without a gamepad, player 1's buttons are Shift and Ctrl, and player 2's are - and Tab. The joysticks need a gamepad, because the library's keyboard stand-in (WASD with IJKM) uses CreatiVision keys.

The diagonals are the ones MAME uses. The BIOS reads a 16-position disc (spec.md section 6), and MAME's diagonals are the positions next to a cardinal, not the middle ones.

## Emulator keys

| Key | Does |
|---|---|
| F7 | cartridge menu (stage 13) |
| F10 | debugger (stage 13) |
| F12 | main menu (stage 13) |

The CreatiVision never sees the function keys.

## Tests

`-key <name>` holds one key down all the time. The names are:
- a-z, 0-9
- , . / ; :
- space, return, left (←), right (→), shift, ctrl, minus

## control.py (from the PC)

`machine/scripts/control.py` drives the emulator over the board's USB-C port (needs pyserial), or the PC runtime's TCP port with `-r` (start it as `build/crvision -control ...`).

- Machine options, the same as the command line's (kept in sync): `-bios <file>`, `-cart <file>`, `-fast` and `-ntsc`. The files are uploaded to the storage (SD card), then loaded, and the machine is reset. For example: `control.py -cart "roms/police jump.rom"`.
- The options last loaded are kept in crvision.load on the storage. The board starts with them after a reboot.
- Commands:
  - storage: `ls`, `get`, `put`, `rm`, `mv`, `mkdir`
  - running: `status`, `pause`, `resume`, `reset`
  - `shot` saves the display as a PPM
  - `regs [A=.. X=.. Y=.. S=.. PC=.. P=..]`
  - `peek <address> [count]`: I/O ($1000-$3FFF) reads as $FF, so a peek doesn't change it
  - `poke <address> <byte> ...`: RAM, or the ROM's bytes
  - `key <key> [down|up]`: a key pressed as if on the USB keyboard (f1-f12, esc, enter, tab, the arrows, a-z, 0-9 ..., or a USB code). It works the menus and the debugger, and the CreatiVision's own keys. machine/tests/menus/runmenus.sh uses it.
- Numbers are hex: `$1000`, `0x1000` and `1000` are the same; `#4096` is decimal.

## Menus and the debugger

The machine stops while any of these is open.

- **F7: load a cartridge.**
  - It lists the .rom files on the storage, starting in /crvision. The 27 cartridges are there on the board's SD card. (The card is shared with intv4, which uses /carts.)
  - Up and Down choose; Page Up, Page Down, Home and End move further.
  - Enter or Right opens a folder or loads the cartridge. Backspace or Left goes up a folder.
  - Esc or F7 closes it.
  - A cartridge loaded from the menu is kept (crvision.load), as with control.py.
- **F12: the main menu.**
  - Resume, Reset, Speed (1, 2, 4 or 8 MHz, changed with Left and Right), Flat out (on or off), and Debugger.
  - Speed changes the whole machine, picture and sound included. 2 MHz is the real speed.
  - Esc or F12 closes it.
- **F10: the debugger.**
  - It shows the code disassembled (the PC highlighted, the breakpoint in red), the registers and flags, the cycle and frame counts, and memory.
  - Keys:
    - F5, F10 or Esc: run
    - F7: step
    - F8: step over a JSR
    - F9: set the breakpoint at the code address (again to clear it)
    - F2: move the code address to the PC
    - 0-9 and A-F: type the code address; with Shift or Ctrl held, the data address
    - F1: reset
    - Tab (held): show the CreatiVision's screen
  - Breakpoints are STP ($DB) written into memory while running; no CreatiVision program uses STP.
  - `-debug` starts the emulator stopped in the debugger.

## The console's Reset key, and the arrow keys

The CreatiVision's Reset key (an NMI : the BIOS starts again) is **F1** on the keyboard (a gamepad's A and X are button 1, B and Y button 2).

**Starting a game.** From power on the games play a demo by themselves, and ignore the controls. Press **Reset (F1)** : the game goes to its start screen. There the fire buttons (Shift, Ctrl, the pad's buttons) change the number shown (the level or game type), and a key on the keyboard (a letter or a digit, such as A) starts the game. Checked on Crazy Pucker and Locomotive, and the same in MAME. (Crazy Pucker keeps the X register it is started with in $FF ; while it is not zero, the demo plays. The BIOS starts it with X not zero from power on, and zero after Reset.)

The emulator presses Reset once by itself, a second after the cartridge starts, so the games begin at their start screen (`-nostartreset` turns this off). Soccer and Chopper Rescue show a blank screen after any Reset (MAME too) : load them with `-nostartreset`, and do not press F1.

The **arrow keys** are player 1's joystick too. The first gamepad is player 1 (the left joystick, rows 0-1), the second player 2. The debugger's own F1 (reset) is only while it is open.

machine/tests/keys/keytest.rom (keytest.s) shows what the PIA reads : the four rows' lines, each stick's direction and buttons, the Reset presses and a frame count. It is in /crvision on the board.
