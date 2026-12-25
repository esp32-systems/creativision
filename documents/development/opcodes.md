# Undocumented 6502 opcodes in the CreatiVision ROM set

This was written on 20th December 2026. Names of files and options in it are those of the time.

Quick survey (2026-12-20) of every ROM under `roms/`, made before the ROMs were renamed (see `roms/names.txt` for the new names) for undocumented ("illegal") NMOS 6502
opcodes, i.e. the 105 opcode bytes outside the 151 official ones.

## Summary

- **No ROM deliberately uses undocumented opcodes as a coding technique.**
- There is **one real reachable undocumented instruction**: **Police Jump** at `$BAFC`, which runs
  `$BB` (LAS abs,Y). It appears to be a bug: a branch lands two bytes into a `JSR` operand. It is in both
  dumps of the game.
- Every other site the tracer reported is a false positive: a conditional branch that is always taken, so
  the tracer fell through into data. Details are below.
- Both BIOS dumps (`[BIOS] VTech CreatiVision`, and `crvision.u20` from the wizzard set) contain only legal
  opcodes on every path that could be traced.

For an emulator, official opcodes are enough for everything here except Police Jump. To be safe, give
`$BB` (LAS) its NMOS behaviour, `A = X = SP = mem & SP`.

## Method

A linear disassembly (e.g. `da65`) is no use for this question, because every ROM contains thousands of
data bytes that happen to decode as illegal opcodes (see the "linear" column below). So a small
recursive-descent tracer was used instead:

1. Each ROM is loaded at its cartridge address, with the BIOS at `$F800-$FFFF` (so `JSR`s into the BIOS
   resolve):
   - 4K: `$B000-$BFFF` (mirrored at `$9000`)
   - 8K: `$A000-$BFFF`
   - 12K: first 8K at `$A000-$BFFF`, last 4K at `$7000-$7FFF`
   - 18K (Chopper Rescue): 8K at `$8000`, 8K at `$A000`, 2K at `$7800`. The two dumps store these
     chunks in a different order.
2. Entry points come from the cartridge header vectors, as used by the BIOS:
   - `$BFE8`: main entry. The BIOS reset at `$FF66` jumps to `($BFFC)`, which is normally `$F808`, and that
     ends in `JMP ($BFE8)`.
   - `$BFEA`: the frame (VDP interrupt) routine, entered from the BIOS IRQ handler via `JMP ($BFEA)`.
   - `$BFFE`: IRQ, entered from the BIOS IRQ vector via `JMP ($BFFE)`. It usually points back to the BIOS handler.
   - `$BFFC`: used only if it points into the cartridge.
3. The tracer follows fall-through, `JSR`, `JMP abs` and both sides of every branch. It stops at
   `RTS`/`RTI`/`BRK`/`JMP (ind)` or at an undocumented opcode, and records any undocumented opcode it
   reaches.
4. Second pass: when an immediate constant pair is stored into the vector of a traced `JMP (vector)`, that
   address is added as an entry point. This only helped Crazy Chicky/Crazy Pucker (+5 entries). It also
   produced one false positive in Music Maker.
5. Every reported site was then disassembled by hand and checked.

Duplicates were skipped: the wizzard zips were checked byte-for-byte against the
`roms/creativision/*.rom` set. Only wizzard files with unique content were traced, and split dumps were
joined first.

### Limitations

This is a quick pass. Code reached only through computed jumps (`JMP (zp)` through tables, `RTS`
dispatch) is not covered, so coverage is partial for some titles: Hapmon (~250 bytes traced) and
Astro Pinball (~780 bytes) are the worst. Undocumented opcodes hidden in untraced code cannot be ruled
out for those.

## Results

"Traced" = bytes reached as code. "Linear" = bytes in the image that would decode as an illegal opcode in a
naive linear disassembly (data noise, for scale only). Sizes are the image size as mapped. 4K ROMs show
4096.

### roms/creativision

| ROM | Size | Entry points | Traced | Linear | Reachable illegal opcodes |
|---|---|---|---|---|---|
| [BIOS] VTech CreatiVision | 2048 | $FF66, $FE2C, $F808 | 334 | 558 | none |
| Air Sea Attack | 4096 | $BCDA | 2737 | 1016 | none |
| Astro Pinball | 8192 | $ACC6 | 776 | 2207 | none (low coverage) |
| Auto Chase | 8192 | $A099, $B480 | 3804 | 2878 | 1 false positive (A) |
| Chopper Rescue | 18432 | $781F, $7800 | 6799 | 5469 | none |
| Chopper Rescue (Alt 1) | 18432 | $781F, $7800 | 6799 | 5469 | none |
| Crazy Chicky | 4096 | $B000, $BA80 | 2565 | 1048 | none |
| CreatiVision Basic | 12288 | $7200 | 7479 | 2532 | 1 false positive (B) |
| Deep Sea Adventure | 8192 | $B4E6 | 2417 | 4679 | none |
| Hapmon | 4096 | $B31A, $B379, $B33B | 251 | 900 | none (low coverage) |
| Locomotive | 12288 | $7018, $7000 | 4774 | 2969 | none |
| Mouse Puzzle | 8192 | $A000 | 3606 | 3594 | none |
| Music Maker | 12288 | $A000 | 2360 | 4173 | 1 false positive (F) |
| Planet Defender | 8192 | $B4E6 | 2410 | 4929 | none |
| Planet Defender (Alt 1) | 8192 | $B4E6 | 2410 | 4174 | none |
| **Police Jump** | 8192 | $BC3A, $B7B7 | 4319 | 2230 | **LAS abs,Y ($BB) at $BAFC (real, see below)** |
| Soccer | 12288 | $ABE0 | 5100 | 4650 | none |
| Sonic Invader | 4096 | $B029, $B9A5 | 2643 | 1170 | none |
| Tank Attack | 8192 | $B385, $B300 | 2405 | 4012 | 1 false positive (C) |
| Tennis (DSE) | 8192 | $B000, $B8E0 | 2637 | 2479 | 1 false positive (D) |
| Tennis (VTL) | 8192 | $B000, $B8E0 | 2637 | 3966 | 1 false positive (D) |

### roms/wizzard (unique content only)

These files duplicate the set above and were not traced again: airsea, astropinb, autochas, basico1,
chopper, crazych, deepsea, funboot (the BIOS), hapmon, locomot, mousepuz, musicmak, planetd, policej,
policeja, soccer, sonicinv, tankatk, tennis (tens6k/tens8k/tensds).

| ROM | Size | Traced | Reachable illegal opcodes |
|---|---|---|---|
| crvision.zip: `crvision.u20` (alt BIOS) | 2048 | 334 | none |
| astropin.zip: `astropin.bin` | 8192 | 776 | none (low coverage) |
| astropin.zip: `astropina_01+02` | 8192 | 776 | none (low coverage) |
| basic.zip: `basicram_01/02/03` | 12288 | 7489 | 1 false positive (B) |
| basico2.zip: `basic82a_01/02/03` | 12288 | 7473 | 1 false positive (B) |
| basico3.zip: `basic82b_01/02/03` | 12288 | 7479 | 1 false positive (B) |
| crazypuc.zip: `crazypuc.bin` | 4096 | 2565 | none |
| **policej.zip: `policeje/dk a+b`** | 8192 | 4319 | **LAS abs,Y at $BAFC (same as Police Jump)** |
| stoneage.zip: `stoneage.bin` | 8192 | 3896 | none |
| tennis.zip: `tenniscs/tenscs8k.bin` | 8192 | 2640 | 1 false positive (E) |
| tennis.zip: `tennisd1/tea+tnb` | 8192 | 2637 | 1 false positive (D) |

## The one real case: Police Jump `$BAFC`

```
BAF8  A9 17       lda #$17
BAFA  20 BB BB    jsr $BBBB
BAFD  D0 D1       bne $BAD0
BAFF  20 8B BB    jsr $BB8B        ; returns Z=1 iff ($99,X & $0F) is 4 or $0C
BB02  D0 F8       bne $BAFC        ; <-- lands on the 2nd byte of the JSR operand
...
BAFC  BB BB D0    las $D0BB,y      ; what actually executes when the branch is taken
BAFF  20 8B BB    jsr $BB8B        ; ...and then the loop continues from here
```

When `$BB8B` returns non-zero, the CPU executes `LAS $D0BB,Y`. That sets A, X and SP to
`mem[$D0BB+Y] & SP`, reading from outside the cartridge and BIOS (probably open bus). It then calls
`$BB8B` again, now with a corrupted X. This looks like a mis-assembled branch target (the intended
target was probably `$BAFA`, the `JSR $BBBB`), not a deliberate trick. Effects depend on the emulated
bus value and on how SP is masked. An accurate emulator should implement `$BB` with NMOS semantics so it
behaves the same as real hardware.

## False positives (checked by hand)

In each case a conditional branch is always taken, and the tracer followed its untaken fall-through
into data:

- **(A) Auto Chase `$A69D`** (`$03`): `lda $D8 / bne … / inc $D8 / bne $A692`. `$D8` was just 0, so
  after `inc` it is 1 and the branch is always taken. `$A69D` onward is a data table.
- **(B) CreatiVision Basic `$7905`** (`$EF`): `ldy #$0C / bne $78E5` is always taken. `$7903` onward is a
  text string (VDP character codes).
- **(C) Tank Attack `$B5C1`** (`$82`): `pla / lda #$C0 / pha / bne $B5A1` is always taken. `$B5BC`
  onward is a pointer table (`$B5C0`, `$B5CA`, …).
- **(D) Tennis (DSE/VTL, tennisd1) `$B483`** (`$1B`): `lda #$00 / sta $21 / sta $20 / beq $B474` is
  always taken. Data follows.
- **(E) Tennis `tenscs8k` `$B484`** (`$6F`): the same code as (D), one byte later, with `$6F` filler.
- **(F) Music Maker `$BA2E`** (`$02`): produced by the second pass. A constant written to a jump vector is
  also used as a data pointer, and `$BA2E` is a data table (`FF 02 FF 01 A1 01 …`).
