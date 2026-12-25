# Sources

No code was copied from another emulator.

## The framework

| Source | Used for |
| --- | --- |
| commander-x16, `2750120` (the owner's) | common, display, usb, hid, keyboard, sound, storage, roms, network, the build and the runtime |
| aquarius-plus, `9bd64d0` (the owner's) | The components' CMake lists, `linker.lf`, `install.md` and GitHub's build |
| sinclair-ql (the owner's) | The debugger's screen and keys, `ROMLoadOptional`, `getroms.py` |
| intellivision, and cassettevision (the owner's) | The menu, settings, `control`, `control.py` and `crv_run.c` |
| nabu (the owner's) | `tms9918` |
| c65-emulator (the owner's) | The 65C02 that `cpu6502` was made from. It is the X16's too |

## Others' work

| Source | Used for |
| --- | --- |
| MAME, and cc65 | Read, for `hardware.md`. MAME's instructions, pictures and sound are compared with ours. Not copied |
| Klaus Dormann's 6502 tests, and the SingleStepTests | `cpu6502/test` fetches them. They aren't in the repository |

## The licence, and what may be published

- **MIT** (`LICENSE`), with the parts by others in `NOTICE`.
- **These aren't in the repository**, and aren't ours to publish. The owner's copy has them :

| In | What |
| --- | --- |
| `documents/reference/roms` | The CreatiVision's and the FunVision's BIOSes |
| `disks/carts` | 27 cartridges. `documents/reference/names.txt` says which each is |
