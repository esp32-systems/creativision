# creativision

### VTech CreatiVision emulation on the ESP32-P4-PC board

This is an emulator for the VTech CreatiVision, of 1981, which was also the Dick Smith Wizzard and the FunVision. It runs on the Olimex ESP32-P4-PC (HDMI, USB keyboard and gamepads, SD card) and, with the same code, on a PC. Its BIOS isn't here : `documents/roms.md` says what it is, and where it goes. `documents/limits.md` says how close it is to a real one.

| | |
| :-: | --- |
| **The machine** | A stock one : a 6502 at 2MHz, 1K of RAM, a TMS9929A with 16K, and an SN76489A. PAL, or NTSC. |
| **Cartridges** | `.rom`, of 4K to 18K, from the SD card. |
| **The menu (Print Screen)** | The cartridge, the Reset key, PAL or NTSC, and the speed. |
| **The debugger (Scroll Lock)** | The registers, code disassembled, and memory. Step, step over, run to a breakpoint, reset. |

```
make -C source/crvision run         on the PC
make -C source/crvision upload      on the board
```

## Documents

| In `documents/` | |
| --- | --- |
| `install.md` | Putting a ready made version on the board, or on Windows |
| `roms.md` | The ROMs it needs, and where they go |
| `usage.md` | How to build it and use it, the options, the controls, and `control.py` |
| `limits.md` | What isn't emulated, or isn't exactly |
| `enhancements.md` | What it has that a real one doesn't |
| `validation.md` | Cartridges that were tried |
| `todo.md` | What is left to do |
| `components/` | A page for each part |
| `development/` | For working on it. Start with `aistatus.md` |

It is under the MIT licence (`LICENSE`), with some parts by others (`NOTICE`).
