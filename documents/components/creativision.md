# The CreatiVision

`source/components/creativision`

The machine : what is at each address, cartridges, the controllers, the display and the speed.

| File | |
| --- | --- |
| `crv_cpu.c` | The memory map, and the 6502 compiled with it |
| `crv_ports.c` | What is on the PIA : the controllers and the sound chip |
| `crv_machine.c` | Resetting, and running a frame |
| `crv_cartridge.c` | Cartridges |
| `crv_controls.c` | The controllers, typing, and the start's Reset |
| `crv_display.c` | The picture : 960 x 720, only the lines that have changed |
| `crv_run.c`, `crv_profile.c` | The right speed, and where the time goes |
| `crv_testing.c` | Traces, recordings and `-check`. On the PC only |

## Cartridges

A `.rom` file is only the cartridge's bytes. **Its size says how it is wired**, as in MAME :

| Size | Bytes | What the CPU sees | Examples |
|---|---|---|---|
| 4K | 4096 | The 4K at $9000 and $B000. $8000-$8FFF, $A000-$AFFF and $4000-$7FFF read $FF. | air-sea attack, crazy chicky, hapmon |
| 6K | 6144 | File $0000-$0FFF at $9000 and $B000. File $1000-$17FF at $8000, $8800, $A000 and $A800. $4000-$7FFF reads $FF. | deep sea adventure, tank attack, tennis |
| 8K | 8192 | At $8000 and $A000. $4000-$7FFF reads $FF. | auto chase, police jump, stone age |
| 10K | 10240 | File $0000-$1FFF at $8000 and $A000. File $2000-$27FF four times in $4000-$7FFF. | locomotive |
| 12K | 12288 | File $0000-$1FFF at $8000 and $A000. File $2000-$2FFF twice in $4000-$7FFF. | music maker, soccer, the Basics |
| 16K | 16384 | File $0000-$1FFF at $A000. File $2000-$3FFF at $8000. $4000-$7FFF reads $FF. | none |
| 18K | 18432 | As 16K. File $4000-$47FF four times in $4000-$7FFF. | chopper rescue |


Any other size up to 18K is taken as 4K. What a cartridge doesn't fill reads as $FF. $BFE8-$BFFF, as the CPU sees them, are its header : `development/hardware.md`.

MAME's split sets are the same bytes in parts : put them together at the offsets in its software list. No-Intro's Chopper Rescue is in another order, and its Locomotive is 12K.

## Ideas

- **The CPU runs to the start of each line**, then the video chip does the line. An access to the chip in between sees it as it is then.
- **The cartridge and the BIOS are read inline, and all else by a call.** All inline, the 6502 is 119K, and the board's memory on the chip hasn't the room.
- **The memory map** is 64K on the chip, with a cartridge's repeats copied out in it.
