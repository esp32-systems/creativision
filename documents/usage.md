# Usage

`install.md` is for putting a ready made version on. This is for building it, and using it.

## Building it

```
make -C source/crvision run             build it for the PC, and run it (disks/ is its SD card)
make -C source/crvision emulator        only build it : build/crvision
make -C source/crvision windows         the Windows version, built on Linux : build/windows
make -C source/crvision compile         build it for the board
make -C source/crvision upload          and put it on the board
```

The ROMs have to be found first : see `roms.md`.

## Starting

It starts with the cartridge that was in last time. If there is none, it shows the list of them. They are looked for in `/software/creativision` on the SD card (`carts` in the PC's storage), in any folders you like. A `.rom` file's size says how it is wired : `components/creativision.md`.

From power on, a CreatiVision's games play a demonstration, and take no notice of the controls. Pressing Reset takes them to their start screen. **The emulator presses it once by itself**, a second after a cartridge starts. Then :

- The fire buttons change the number that is shown, which is the level or the kind of game.
- A key on the keyboard, such as A, starts it.

Soccer and Chopper Rescue show nothing after a Reset, on a real one too, as far as is known (MAME's do the same). For those, set "Games start at" to "Demonstration" in the menu.

## Keys that aren't the CreatiVision's

| Key | Does |
| --- | --- |
| F1 | The console's Reset key |
| Ctrl-F11 | The menu |
| Scroll Lock | The debugger |
| Ctrl-Escape | Turn it off and on |
| Ctrl-F12 | As fast as it will go, on or off |

## The controllers

It has two, each with a joystick, two buttons and half of the keyboard. Some keys are the same switch as a button.

| CreatiVision | PC |
| --- | --- |
| `<file>` | Start this file, from anywhere on the PC. It can be before or after the options |
| `-start <file>` | Start one that is on the storage |
| A-Z, 0-9 `,` `.` `/` `;` Return, Space | The same |
| `:` | `'` |
| Left arrow, right arrow | Backspace, Tab |
| Shift, which is the left button 1 | Either Shift |
| Ctrl, which is the left button 2 | Either Ctrl |
| `-` and `=`, which is the right button 1 | `-` or `=` |
| The left joystick | The cursor keys, or gamepad 1 |
| The right joystick | Gamepad 2 |

On a gamepad, A and X are button 1, and B and Y are button 2.

## The menu

The game stops while it is open. Up and down move, Return chooses, and left and right change a setting. Escape or Ctrl-F11 closes it. Gamepad 1 works it too.

| Item | |
| --- | --- |
| Restart | As turning it off and on. The cartridge stays in |
| Press the Reset key | The console's own |
| Cartridge | The list of them. Page Up and Page Down move faster |
| Television | PAL, 50Hz, or NTSC, 60Hz. Changing it restarts |
| Games start at | The start screen, or the demonstration. Changing it restarts |
| Speed | Normal, 2, 4 or 8 times, or turbo |

The settings and the cartridge are kept in `crvision.cfg` (in `/software/creativision` on the board's SD card).

## The debugger

| Key | Does |
| --- | --- |
| F1 | Reset |
| F2 | The disassembly back to the PC |
| F5, Escape or Scroll Lock | Run |
| F7 | One instruction |
| F8 | One instruction, or all of a subroutine |
| F9 | A breakpoint at the top of the disassembly, or none |
| 0-9 A-F | The disassembly's address ; with Shift or Ctrl, the memory's |
| Up, Down | The memory, a screenful back or on |
| Tab | Held, shows the game |

## Options, on the PC

`build/crvision --help` lists them all. The usual ones :

| Option | |
| --- | --- |
| `-cart <file>` | The cartridge. `-load` is the same |
| `-storage <directory>` | What it has as its SD card |
| `-pal`, `-ntsc`, `-nostartreset` | The menu's settings, for this time |
| `-bios <file>` | Another BIOS |
| `-type <text>` | Type it once the cartridge has started. `\n` is Return |
| `-speed <n>` | 1 to 16 times ; 0 is as fast as it will go |
| `-frames <n>`, `-screenshot <file>`, `-dump <file>` | Run for so long, and save the display, or the memory and registers |
| `-headless`, `-control [port]`, `-debug` | No window ; let `control.py` in ; start in the debugger |

## Controlling it from the PC

`source/scripts/control.py` controls the emulator from a PC while it runs : the board, over its USB-C cable, or with `-r` the PC version, if that was started with `-control`. In the Windows and Linux downloads it is beside the emulator, as `control.py`, and needs Python 3. It copies files, starts programs, presses keys, takes pictures, reads and changes memory, and measures the speed. [control.md](control.md) has all its commands, as `-h` does.

```
control.py roms             put the BIOS on the SD card
control.py try game.rom     copy a cartridge to the SD card, and put it in
control.py joy up+fire:30   hold the joystick and a button for 30 frames
control.py shot             save the display, as shot.png
```

## The launcher

On a board with the launcher, which keeps several systems in its flash, **Shift-Pause goes to the launcher's menu**, and so does Ctrl-Alt-AltGr with Shift. The machine is stopped at once, as when the board is reset. Without the launcher it does nothing.
