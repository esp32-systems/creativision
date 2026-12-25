# Mirrors and odd accesses (plan stage 10)

This was written on 20th December 2026. Names of files and options in it are those of the time.

Does any cartridge rely on how the CreatiVision decodes addresses? Each one was run and checked for:

- writes outside the physical RAM $0000-$03FF, the PIA $1000-$1003 and the VDP's write ports $3000-$3001
- reads outside RAM, the PIA, the VDP's read ports $2000-$2001, the cartridge $4000-$BFFF and the BIOS $F800-$FFFF
- code run anywhere other than RAM $0000-$03FF, the cartridge and the BIOS at its own address, $F800-$FFFF
- changes to PA4 and PA5 (spec.md section 5: their use is not known), either to their direction or to their output register

## Method

- `-check <file>` records everything in the list above: the PC, the address and the count.
  - It works on the PC only; the board build doesn't contain it.
  - Page 0 and the stack are not checked. They are always physical RAM ($0000-$01FF).
- `-random <seed>` presses random keys, directions and buttons, each for 1 to 30 frames, with gaps, and now and then the console's Reset key (the NMI).
- Every cartridge in roms/ was run with the CreatiVision / Wizzard BIOS. That is all 27, including the Wizzard ones. Each ran flat out for 6000 frames (2 minutes of emulated time), with seeds 1, 2 and 3:
  `build/crvision -headless -fast -frames 6000 -cart <rom> -random <seed> -check <file> -canvas <file>`
- The results are in tools/work/check.
- Those first runs never pressed Reset, so most games stayed in their attract mode : Police Jump, for one, never reached its controller scan. So every cartridge was run again with Reset in the random input, for 9000 frames (3 minutes), seed 1 : `-frames 9000 -random 1`. The results and last pictures are in tools/work/s10 (sheet.png) : the games were started and played (Police Jump's policeman in the building, Soccer, the Tennis games, Planet Defender, Tank Attack and so on). The four Basics got random typing.
- The plan then changed to use the start Reset (the default now : the emulator presses Reset once, a second after the BIOS has started the cartridge, so the games go to their start screen and not their demo ; controls.md). Every cartridge was run again that way, for 9000 frames, seed 1 : `build/crvision -headless -fast -frames 9000 -bios "roms/creativision bios.rom" -cart <rom> -random 1 -check <file> -canvas <file>`. The results and last pictures are in tools/work/s10b (sheet.png). The games were started and played (Crazy Pucker and Crazy Chicky reached level 18).
  - Soccer and Chopper Rescue show a blank screen after any Reset (MAME does the same), so with the start Reset they are not played. Both were also run with `-nostartreset` (tools/work/s10b, "... nostartreset") and were played.
  - Every report is the same as in the earlier run.
- Hapmon is a machine-code monitor. As in MAME, it shows its title screen and waits for commands.

### Checking the checker

machine/tests/check/checktest.s is a 4K cartridge that does each of these things once:

- writes to $0400 and reads $0C00 (RAM mirrors)
- writes to $1004 (a PIA mirror) and to $2000 (the VDP's read port)
- reads $3001 (the VDP's write port)
- writes to $8000 (the cartridge)
- makes PA4 and PA5 outputs
- runs code at $0600 (a RAM mirror)

-check reports all of them.

## Results

None of the 27 cartridges:

- writes to anything other than physical RAM, $1000-$1003 and $3000-$3001
- reads through a mirror, or from anywhere other than RAM, the PIA, $2000-$2001, the cartridge and the BIOS
- runs code outside the cartridge and the BIOS at $F800-$FFFF. No cartridge ran code in RAM either.
- makes PA4 or PA5 an output

**PA4 and PA5.** The BIOS's controller scan ($FA00) sets DDRA to $0F, so PA0-PA3 are outputs and PA4-PA7 are inputs. At $FA1C it then writes $F7, $FB, $FD and $FE to port A. These put 1s in PA4 and PA5's output register, but the pins stay inputs, so nothing changes outside the PIA. With the games started, this happens in 26 of the 27 (Police Jump included). Music Maker has its own copy of the scan (at $AB80, the same code) and does the same thing. No cartridge changes their direction, so PA4 and PA5 stay inputs in all of them.

**Not covered by random play:**

- Basic's printer ($E800-$E801, spec.md section 2) and cassette (PA6, PA7). These need commands typed, and are for stage 15.
- Parts of a game that random input doesn't reach.

So the emulator does not need the mirrors for these cartridges. It keeps them anyway (spec.md section 2), as MAME does.
