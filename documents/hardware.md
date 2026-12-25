# CreatiVision hardware specification

This document describes the original VTech CreatiVision, also sold as the Dick Smith Wizzard and the FunVision, and also known as the Rameses and the VZ 2000. It records facts only. It does not describe the emulator: the emulator's CPU is a 65C02 and its VDP is a V9938 (see plan.md).

Sources, as cited in brackets below:

- [M]: MAME's driver, src/mame/vtech/crvision.cpp and crvision.h (master, read 2026-12-20).
- [MR]: MAME's cartridge code, src/devices/bus/crvision/rom.cpp and slot.cpp.
- [MH]: MAME's software list, /usr/lib/mame/hash/crvision.xml.
- [B]: a disassembly of the BIOS (roms/creativision bios.rom) made for this document.
- [C]: cc65's creativision.inc and its creativision documentation.
- [T]: a test run in MAME for this document.

MAME and cc65 are references only. No code was taken from them.

## 1. Main parts

| Part | Chip | Clock | Source |
|---|---|---|---|
| CPU | 6502. The Manager's board, a later machine, has a Rockwell R6502AP. | 2.000 MHz | [M] |
| Video | TMS9929 (PAL). The Japanese Cheryco machine has a TMS9918 (NTSC). | 10.738635 MHz | [M] |
| VRAM | 16K | | [M] |
| Sound | SN76489A | 2.000 MHz | [M] |
| I/O | 6821 PIA | | [M] |
| RAM | 1K | | [M] |
| BIOS | 2K ROM, at $F800-$FFFF | | [M] |

The two BIOS dumps are:

- crvision.u20 (CRC c3c590c6): the CreatiVision and Wizzard BIOS [MH/M]. Stored as roms/creativision bios.rom.
- funboot.rom (CRC 05602697): the FunVision BIOS [M]. Stored as roms/funvision bios.rom.

## 2. Memory map

The map is the same on all the CreatiVision models [M].

| Address | Mirrors | Contents |
|---|---|---|
| $0000-$03FF | to $0FFF (A10, A11 ignored) | RAM, 1K |
| $1000-$1003 | to $1FFF (A2-A11 ignored) | PIA: $1000 port A, $1001 control A, $1002 port B, $1003 control B [C] |
| $2000-$2001 | to $2FFF (A0 selects) | VDP read: $2000 data, $2001 status [C] |
| $3000-$3001 | to $3FFF (A0 selects) | VDP write: $3000 data, $3001 control (address and register) [C] |
| $4000-$7FFF | | Cartridge (section 7) |
| $8000-$BFFF | | Cartridge (section 7) |
| $C000-$E7FF | | Nothing (MAME has the memory expansion commented out) |
| $E800 | | Printer (Centronics) data, write |
| $E801 | | Printer status read (bit 7 busy); control write (bit 4 strobe) |
| $E802-$F7FF | | Nothing |
| $F800-$FFFF | | BIOS |

Notes on the map:

- What reads give where nothing is, in MAME [MR, T]:
  - an unmapped address ($C000-$E7FF, $E802-$F7FF): $00
  - the whole cartridge area with no cartridge: $00
  - a cartridge address that holds no ROM: $FF
  - the printer status at $E801, with MAME's default printer: $7F
  The real machine's open bus value is not known.
- The RAM mirrors were checked in MAME [T]: a write to $0D23 is read at $0123 and $0523.
- MAME lists a 16K RAM expansion, "lower 14K available only, upper 2K shared with BIOS ROM", but does not map it [M].
- Basic uses the printer port: Basic 1983-1 writes to $E800 and $E801 [B].

## 3. Interrupts

| Line | Source | Source |
|---|---|---|
| IRQ | The VDP's interrupt output (frame interrupt) | [M] |
| NMI | The reset key on the console | [M] |
| RESET | Power on | |
| PIA IRQA, IRQB | Not connected | [M] |

The BIOS vectors are as follows [B]:

| Vector | Address | Target |
|---|---|---|
| NMI | $FFFA | $FF66 |
| RESET | $FFFC | $FF66 |
| IRQ | $FFFE | $FE2C, which is `JMP ($BFFE)` |

## 4. Cartridge header and start up

The top of the cartridge area holds a table [B]:

| Address | Contents |
|---|---|
| $BFE8 | Start address of the cartridge's main program. Entered with `JMP ($BFE8)` at the end of the BIOS start up ($F808). |
| $BFEA | The cartridge's frame routine, used only when $BFFE points at the BIOS IRQ handler, which ends with `JMP ($BFEA)`. |
| $BFF0-$BFF7 | The values for VDP registers 0-7, which the BIOS loads at start up. |
| $BFF8-$BFFB | Two more pointers, read by the BIOS ($BFF8/9 and $BFFA/B). Their use is not yet described. |
| $BFFC | Reset continuation. It is usually $F808 (cc65 BIOS_NMI_RESET_ADDR) [C]. |
| $BFFE | IRQ handler, entered through the BIOS's `JMP ($BFFE)`. Its values in roms/ (stage 3) [B]: $FF3F, the BIOS handler (12 cartridges, including all the Basics) ; the cartridge's own code (Astro Pinball, Auto Chase, Hapmon, Police Jump, Sonic Invader) ; $0000, in RAM (Air-Sea Attack, Chopper Rescue, Locomotive, Stone Age) ; $FFFF (Mouse Puzzle, Soccer) ; and $1802 (Music Maker) and $FE6B (Police Jump early). Those with $FFFF and the like may never enable the VDP interrupt : not yet checked. cc65 also names $FF52 [C]. |

Reset and NMI, at $FF66 [B]:

1. SEI, CLD, then a delay loop.
2. Read $2001 to clear the VDP flag.
3. Silence the PSG ($FE54).
4. Set up the VDP from $BFF0-$BFF7 ($F84B).
5. Compare $BFFC-$BFFF with a copy in RAM at $0200-$0203:
   - The same: a warm reset. Go straight to `JMP ($BFFC)`.
   - Different: clear the screen, show the title, copy the four bytes to $0200, then `JMP ($BFFC)`.

$F808 draws the CreatiVision splash and waits, then `JMP ($BFE8)` [B].

The BIOS IRQ handler [B]:

- Saves A, X and Y.
- Reads the VDP status ($2001), which clears the interrupt, and keeps it in $0C.
- Steps a random number ($FF58: $02/$03).
- Scans the controllers ($FA00).
- Ends with `JMP ($BFEA)`.

## 5. The PIA

### Wiring

[M] except where marked:

- **PA0-PA3** (outputs): select one of four controller rows, active low:
  - PA0: player 1 joystick
  - PA1: player 1 keypad
  - PA2: player 2 joystick
  - PA3: player 2 keypad
- **PA4, PA5**: not known.
- **PA6** (output): cassette motor. Low runs the motor.
- **PA7**: cassette data, in and out.
- **PB0-PB7**:
  - As an input, the row selected by PA0-PA3, active low.
  - As an output, a byte for the PSG.
- **CB2** (output): the PSG's write strobe. The PSG takes the PB byte when CB2 goes low.
- **CB1** (input): the PSG's READY output.
- **CA1, CA2**: not connected on the CreatiVision.

### How the BIOS drives it [B]

Controller scan, each frame ($FA00):

1. Write CRA = CRB = $00 to reach the direction registers.
2. Write DDRB = $00 (port B in) and DDRA = $0F (PA0-PA3 out).
3. Write CRA = CRB = $04 to return to the data registers.
4. Write $F7, $FB, $FD and $FE to port A in turn, which selects PA3, PA2, PA1 and PA0.
5. After each one, read port B, invert it, and keep it in $1B, $1A, $19 and $18.

The BIOS then turns the rows into key codes and joystick directions. The results are in zero page:

- $10: the key
- $11 and $13: the joystick directions, 16 of them, with values $41-$4F (see cc65 for the table)
- $16 and $17: the buttons [C]

PSG write ($FE67 and $FE77):

1. Write CRB = $22, then DDRB = $FF (port B out).
2. Write CRB = $26. In this mode:
   - CB2 is a handshake output. It goes low when port B is written, and goes back high when CB1 sees its active edge.
   - CB1's active edge is rising.
   - The CB1 interrupt is off.
3. For each byte: write it to port B, wait until CRB bit 7 is set (READY has risen on CB1), then read port B to clear the flag.

At reset the BIOS writes $9F, $BF, $DF and $FF, which sets all four channels to full attenuation.

An emulator therefore needs the 6821's direction registers, the CRx bit 2 select, the CB2 handshake mode, and the CB1 flag (CRB bit 7, cleared by reading port B).

## 6. Controllers and keyboard

Each controller has an 8-way joystick, two buttons on its sides, and half of the keyboard (24 keys). Together the two controllers make the console's 48-key keyboard. An add-on moving-key keyboard (Y-1608) uses the same matrix [M/MH].

The rows follow [M]. Every bit is active low. Bit 7 of each row is a side button (or a key) on its own. MAME's TODO list says its keyboard emulation "is not proper", so this table is to be checked against the BIOS's decoding tables ($FBAA, $FBAE) at stage 8.

| Row | Bits 0-6 | Bit 7 |
|---|---|---|
| PA0 (P1 joystick) | Directions as combinations of bits 0-6; key 1 | P1 button 2 / CTRL |
| PA1 (P1 keys) | A S D F G, Z X C V B, Q W E R T, 2 3 4 5 6, ← (in combinations of two bits) | P1 button 1 / SHIFT |
| PA2 (P2 joystick) | Directions; SPACE | P2 button 2 / → |
| PA3 (P2 keys) | H J K L, Y U I O P, N M , . /, 7 8 9 0, : ;, RETURN | P2 button 1 / - = |

MAME's exact bit table per row:

- PA0:
  - $01 + $02: down-right
  - $02: down
  - $04: right
  - $04 + $08: key 1
  - $04 + $40: up-right
  - $08: up
  - $08 + $10: up-left
  - $20: left
  - $20 + $40: down-left
- PA1, bit pairs:
  - 0 + 1: F
  - 0 + 2: G
  - 0 + 3: ←
  - 0 + 4: A
  - 0 + 5: S
  - 0 + 6: D
  - 1 + 2: B
  - 1 + 3: Z
  - 1 + 4: X
  - 1 + 5: C
  - 1 + 6: V
  - 2 + 3: W
  - 2 + 4: E
  - 2 + 5: R
  - 2 + 6: T
  - 3 + 4: Q
  - 3 + 5: 4
  - 3 + 6: 5
  - 4 + 5: 2
  - 4 + 6: 6
  - 5 + 6: 3
- PA2: as PA0 for the player 2 joystick, with SPACE in place of 1.
- PA3, bit pairs:
  - 0 + 1: U
  - 0 + 2: Y
  - 0 + 3: RETURN
  - 0 + 4: P
  - 0 + 5: O
  - 0 + 6: I
  - 1 + 2: 7
  - 1 + 3: :
  - 1 + 4: 0
  - 1 + 5: 9
  - 1 + 6: 8
  - 2 + 3: L
  - 2 + 4: K
  - 2 + 5: J
  - 2 + 6: H
  - 3 + 4: ;
  - 3 + 5: ,
  - 3 + 6: M
  - 4 + 5: /
  - 4 + 6: N
  - 5 + 6: .

The pairs are this document's reading of MAME's port names. A MAME port "PAn.m" with bit b is taken as a key that closes lines m and log2(b) of row n; where m and log2(b) are the same, the key closes a single line.

Checked against the BIOS [B] (stage 8). The scan at $FA00 reads each row inverted into $18-$1B, shifts out bit 7, and looks the rest up in a table ($FBAA/$FBAC pointers, $FBAE counts):

- Key rows (PA1, PA3), table $FBC2, 20 codes. In order they are pairs {1,3} {0,4} {3,4} {4,5}, {1,4} {0,5} {2,3} {5,6}, {1,5} {0,6} {2,4} {3,5}, {1,6} {0,1} {2,5} {3,6}, {1,2} {0,2} {2,6} {4,6}. With the reading above these are Z A Q 2, X S W 3, C D E 4, V F R 5, B G T 6 (PA1) and : P ; /, 0 O L ., 9 I K ,, 8 U J M, 7 Y H N (PA3): the keyboard's columns. The reading is confirmed.
- Joystick rows (PA0, PA2), table $FBB2, 16 positions round a disc: {1,6} {1} {0,1} {0,1,2} {0,2} {2} {2,6} {2,3,6} {3,6} {3} {3,4} {3,4,5} {4,5} {5} {5,6} {1,5,6}. The cardinals are {1} down, {2} right, {3} up, {5} left. MAME's diagonals ({0,1}, {2,6}, {3,4}, {5,6}) are positions next to a cardinal ; the middle ones are {0,1,2}, {2,3,6}, {3,4,5}, {1,5,6}. Key 1 / SPACE ({2,3}) is not in the table, so the BIOS does not take it as a direction.

## 7. Cartridges

The slot type comes from the size of the file [MR]:

| Size | Type |
|---|---|
| $1000 | 4K |
| $1800 | 6K |
| $2000 | 8K |
| $2800 | 10K |
| $3000 | 12K |
| $4000 | 16K |
| $4800 | 18K |

Any other size is read as 4K. The largest allowed is 18K. Files in roms/ are in this layout (roms/names.txt).

What the CPU sees, for an address `a` [MR]:

| Type | $8000-$BFFF (o = a - $8000) | $4000-$7FFF (o = a - $4000) |
|---|---|---|
| 4K | o & $1FFF < $1000: $FF; else rom[o & $FFF]. So the ROM is at $9000 and $B000. | $FF |
| 6K | o & $1FFF < $1000: rom[$1000 + (o & $7FF)]; else rom[o & $FFF]. So the 2K part is at $8000, $8800, $A000 and $A800, and the 4K part at $9000 and $B000. | $FF |
| 8K | rom[o & $1FFF] (at $8000 and $A000) | $FF |
| 10K | rom[o & $1FFF] | rom[$2000 + (o & $7FF)] |
| 12K | rom[o & $1FFF] | rom[$2000 + (o & $FFF)] |
| 16K | rom[o ^ $2000]: the first 8K at $A000, the second 8K at $8000 | $FF (not checked) |
| 18K | rom[o ^ $2000] | rom[$4000 + (o & $7FF)] |

Notes on the cartridges:

- 6K games are found on 8K, 4K + 4K, or 2K + 4K chips. In the 8K case the console uses only the first 2K and the last 4K, so the dumps differ only in bytes it cannot see [MH].
- NTSC (Japanese) and PAL cartridges are the same [MH].

## 8. Video

- TMS9929 (PAL) with 16K VRAM [M]. Its interrupt goes to the CPU's IRQ (section 3).
- The cartridge sets VDP registers 0-7 through $BFF0-$BFF7 (section 4).
- The BIOS routines for the VDP are [B]:
  - $FD82: write the data port (`STA $3000`)
  - $FDD3: write the control port (`STA $3001`)
  - $FE0F: read the data port (`LDA $2000`)
  - $FE1F: write register X with A. It masks interrupts and writes A, then X EOR $80.
- Basic keeps its program in VRAM, not in the CPU's 1K RAM [T]. Three lines typed into Basic 1983-1 under MAME were found as text in VRAM from $1C0B ("10   PRINT QWZXQ" CR "20 ..." CR), and not in RAM.

## 9. Sound

- SN76489A at 2 MHz [M]: three tone channels and one noise channel.
- It is written through the PIA (section 5). Its READY line goes to CB1.

## 10. Cassette and printer

- Cassette [M]:
  - Data on PA7, in and out. In MAME the input reads as 1 above -0.1469.
  - Motor on PA6.
  - Basic has CLOAD, CSAVE and CRUN [B].
- Printer [M]: Centronics at $E800 and $E801 (section 2). Basic has LLIST and LPRINT [B].

## 11. Not covered

These are out of scope for now (plan.md, Open):

- The Laser 2001 and Salora Manager. They have a different map (RAM at $4000-$BFFF, a 16K ROM at $C000), a different keyboard on the PIA, and cassette on CA1/CA2 [M].
- The CreatiVision Mk II and its ColecoVision adapter.
