# Enhancements

The changes made to the stock CreatiVision, as they are made. The stock machine is described in develop/spec.md.

## 1. The VDP is a V9938

| | Stock | Here |
| --- | --- | --- |
| VDP | TMS9929 (PAL) ; TMS9918 (NTSC) in the Japanese Cheryco machine | V9938 |
| VRAM | 16K | 128K |
| Modes | Graphics 1 and 2, Multicolour, Text | Those, and the V9938's : Text 2, Graphics 3-7 (Graphics 7's 256 colours are shown as 16 : the pixels are masked to 0-15) |
| Colours | The TMS9929's fixed 16 | The V9938's palette, at its reset values |

- The VDP is at the same addresses : $2000 reads data, $2001 status ; $3000 writes data, $3001 control. Only A0 is decoded, so the V9938's ports 2 (palette) and 3 (indirect register write) cannot be reached : the palette stays at its reset values.
- The V9938's extra registers (R#8 up), the VRAM above 16K (R#14), the extra status registers (R#15) and the commands are all reached through the control port.
- R#25-R#27 (the V9958's) are ignored ; S#1 reads ID 0 (a V9938).
- Timing : PAL (313 lines, 50.16 frames a second), NTSC (262 lines) as an option. The frame interrupt goes to the CPU's IRQ, as before.

Backwards compatibility : the cartridges use only the TMS9918 modes, which the V9938 runs unchanged. All 27 cartridges give the same pictures as MAME at frame 300, apart from the colours : the V9938's reset palette is close to the TMS9929's, but not the same.

## 2. The CPU is a 65C02 

This replaces the NMOS6502. It is running at top speed. This is about 8-10Mhz, it varies. Note that the ROMs have been checked to verify they do not use any undocument opcode.
