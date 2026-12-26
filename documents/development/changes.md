# Changes

Newest first.

## 26th December 2026 : since version 1.0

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
