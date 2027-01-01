# Tests

| Test | What it is against | Takes |
| --- | --- | --- |
| `python3 source/tests/carts/runcarts.py` | Five cartridges made here : the bus, `-check`, the keys, the sound, and the video chip's address and masks. What the first four should give is what they gave in MAME | 2 seconds |
| `python3 source/tests/screen/runtests.py` | 27 cartridges, 1,500 frames each with keys at random : their memory, registers, cycles, VRAM and display, as they were on 25th December 2026 | 3 seconds |
| `python3 source/tests/screen/mame.py 300 disks/carts/*.rom` | MAME's picture | 20 seconds |
| `source/tests/traces/batch.sh 40 disks/carts/*.rom` | MAME, instruction by instruction | A minute |
| `make` in `source/shared/parts/6502-simple/test` | Klaus Dormann's tests, and the SingleStepTests | A minute |
| `source/tests/testdisplay` | The eye : the display on its own | |

The cartridges aren't in the repository, and `runtests.py` leaves out any that aren't in `disks/carts`. `-u` writes what it expects again, when a change is meant to alter it. MAME must be installed for the two that compare with it.
