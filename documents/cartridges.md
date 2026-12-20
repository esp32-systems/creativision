# Cartridge format

A CreatiVision cartridge file (`.rom`) holds the cartridge's ROM bytes and nothing else: there is no header. Its **size gives its type**, as in MAME. The files in roms/ are in this form (roms/names.txt lists where each came from).

## Types

| Size | Bytes | What the CPU sees | Examples in roms/ |
|---|---|---|---|
| 4K | 4096 | The 4K at $9000 and $B000. $8000-$8FFF, $A000-$AFFF and $4000-$7FFF read $FF. | air-sea attack, crazy chicky, hapmon |
| 6K | 6144 | File $0000-$0FFF at $9000 and $B000. File $1000-$17FF at $8000, $8800, $A000 and $A800. $4000-$7FFF reads $FF. | deep sea adventure, tank attack, tennis |
| 8K | 8192 | At $8000 and $A000. $4000-$7FFF reads $FF. | auto chase, police jump, stone age |
| 10K | 10240 | File $0000-$1FFF at $8000 and $A000. File $2000-$27FF four times in $4000-$7FFF. | locomotive |
| 12K | 12288 | File $0000-$1FFF at $8000 and $A000. File $2000-$2FFF twice in $4000-$7FFF. | music maker, soccer, the Basics |
| 16K | 16384 | File $0000-$1FFF at $A000. File $2000-$3FFF at $8000. $4000-$7FFF reads $FF. | none |
| 18K | 18432 | As 16K. File $4000-$47FF four times in $4000-$7FFF. | chopper rescue |

Rules for other sizes:

- A file of any other size up to 18K is read as 4K, as MAME does. Only its first 4096 bytes are used, and a shorter file is padded with $FF.
- A file larger than 18K is not loaded.

Reading an address the cartridge does not fill gives $FF.

## The header

The last bytes of the area the CPU sees, $BFE8-$BFFF, are the cartridge's header (documents/spec.md section 4):

- $BFE8: the start address
- $BFEA: the frame routine
- $BFF0-$BFF7: the VDP registers
- $BFFC: the reset continuation, usually $F808
- $BFFE: the IRQ handler

Which file offset holds $BFE8 depends on the type:

- 4K: $0FE8
- 6K: $0FE8
- 8K: $1FE8
- 10K: $1FE8
- 12K: $1FE8
- 16K: $1FE8
- 18K: $1FE8

## Other dumps of the same games

MAME's split sets and the No-Intro files hold the same bytes in other orders. roms/ holds each game once, already joined in this layout.

- **MAME split sets:**
  - The parts (`_01`, `_02`, `_03`) go at the offsets in MAME's software list (crvision.xml).
  - For example, Chopper Rescue is chopper_01 at $0000, chopper_02 at $2000 and chopper_03 at $4000.
- **No-Intro:**
  - The 6K games are 8K files: the 2K part at $0000 and the 4K part at $1000. That is the 8K layout, and the CPU sees the same 6K.
  - Chopper Rescue is in the order $8000, $A000, $4000 parts. The "Alt 1" file is in yet another order.
  - Locomotive is 12K, not MAME's 10K.

## Loading

The emulator takes a cartridge with `-cart <file>`. Without `-cart` it loads `cart.rom` from the storage, or runs with no cartridge if there is none. The BIOS comes from `-bios <file>`, or `bios.rom`, or else the copy built into the emulator (machine/apps/crvision/builtin.c, made from roms/creativision bios.rom by tools/makebuiltin.py). The code is machine/apps/crvision/loader.c.
