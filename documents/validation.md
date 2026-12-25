# Validation

Programs from outside that were tried, and what was seen.

On 25th December 2026, on the PC, with the 27 cartridges that the owner has :

- **The picture, after 300 frames**, was the same as MAME's for all 27, every pixel, but for each emulator's shades of the colours.
- **Every instruction of the first 40 frames** was the same as MAME's for all 27, about 390,000 each. Over 200 frames, some part where an interrupt comes an instruction sooner or later.
- **Three minutes each, with keys pressed at random** : none stopped, or read, wrote or ran anything where it shouldn't (`development/mirrors.md`).
- **Basic** (1983) : `PRINT 6*7` gives 42, and a program is listed and run.
- **Klaus Dormann's 6502 tests**, functional and interrupt, pass. So do all 256,000 of the SingleStepTests' for the 6502, undocumented instructions too.
- **The sound** of a test cartridge had the same pitches as MAME's, and the same steps of volume, about twice as loud.

Soccer and Chopper Rescue show nothing after a Reset. MAME's do the same.

It hasn't been tried on the board since the CPU and the video chip were made stock ones.
