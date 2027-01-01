# Changes

Newest first.

## 1st January 2027 : version 1.5

- **Ctrl-F11 opens the menu**, and closes it. It was Print Screen, which Windows and Linux use for a picture of the screen. Print Screen is now an ordinary key.
- **The Windows and Linux downloads have `control.py`**, which works the emulator from a script or the command line. It needs Python 3. `control.md` has its commands.
- `install.md` explains the launcher, which keeps several emulators on the board.

## 1st January 2027 : version 1.4

- **On the SD card, everything but the ROMs is in `/software/creativision`**, which was `/creativision`. Move yours, or it won't find them. That is the games, the disks, and the settings. The ROMs stay in `/systems/roms/creativision`.
- **The function keys are the computer's own again** : of those that controlled the emulator only Ctrl-F12 (turbo) is left, and the rest is in the menu (Print Screen).
- **On the PC, a file is started by its name by itself**, as the last thing on the line. `-start` is for one on the storage. `usage.md` has them.
- The parts that the emulators have in common are in one place, https://github.com/esp32-systems/components, as `source/shared`. Nothing is different to use. A `git clone` needs `--recurse-submodules`, or the first `make` fetches it.

## 29th December 2026 : version 1.3

- **On the SD card, the ROMs go in `/systems/roms/creativision`**, which were in `/roms`. **Everything else is in `/creativision`**, which was `/crvision`. Move yours, or it won't find them.
- **A quick tap of Scroll Lock always stops it for the debugger**, and quick taps of the debugger's own keys work too. One that was let go before the debugger looked was missed.
- **The menu's lists start in `/creativision`**, if it is there and nothing has been chosen yet, and not at the top of the card. Cartridges are looked for there, not in `/carts`.
- **Writing one of the video chip's registers moves its memory address too**, as the real one has one place for both.
- **In the bitmap mode, the video chip's register 3 masks the patterns as well as the colours**, as in the real one.
- **The lists of files show everything.** What can't be used here is grey, after the rest.

## 28th December 2026 : version 1.2

- **Shift-Pause goes to the launcher's menu**, and so does Ctrl-Alt-AltGr with Shift, on a board that has the launcher.
- **The debugger shows memory as separate bytes**, not run together.
- **`control.py` is the same in every one of these emulators.** What is only for this one is in `machine.py`, beside it. All the commands are in `documents/control.md`. Some have changed : `hold` is `joy`, as `joy up:10`, `run` takes its frames in decimal. It can `try` a file from the PC, and `shot` takes PNG or PPM.
- **The debugger's keys are the same in every one of these emulators.** Up and Down move its memory, and Escape runs it. They are all in `documents/usage.md`.
- **The debugger's cycles are those since the frame began**, in decimal.

## 26th December 2026 : version 1.1

- **The board's green LED flashes while something loads.**
- **The menu doesn't flash** as the selection moves : only the rows that changed are drawn.
- **In a list of files, a letter goes to the first name that starts with it**, and again to the next.

## 25th December 2026 : version 1.0

- **Version 1.0 is released.**

## 25th December 2026

- **It is a stock CreatiVision.** The V9938 is a TMS9929A, with 16K, and the 65C02 at top speed is an NMOS 6502 at 2MHz.
- It follows the reference design : the layout, the shared parts, the menu, settings and documents.
- **The BIOS isn't built in.** It is a file in `/roms/crvision` on the SD card (`roms.md`).
- **Print Screen, or F12, is the menu**, and it has the cartridges, which were on F7. Scroll Lock is the debugger, which was F10.
- The display is 1280 x 720, and the picture 960 x 720. It was 640 x 480.
- Options : `-speed 0` for `-fast`, `-dump` for `-memdump`, `-screenshot` for `-canvas`. `-type` and `-press` are new.
- The settings are in `crvision.cfg`, not `crvision.load`.
- `control.py` has `play`, `cart`, `hold`, `type`, `run`, `menu`, `bench`, `cores` and `roms`. `shot` saves a PNG.

## 20th December 2026

- The first version.
