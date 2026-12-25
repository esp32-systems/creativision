# Limits

What isn't emulated, or isn't exactly.

- **Basic's cassette and printer** : nothing is there. The printer is never busy, and what is sent to it is lost.
- **The RAM expansion**, and the Manager's and other later machines, aren't emulated.
- **When an interrupt comes** can be an instruction away from MAME's. Every instruction was the same as MAME's for the first 40 frames of the 27 cartridges ; after that some part there. Which is nearer to a real one isn't known.
- **A line of the picture is drawn at once**, when it starts.
- **What nothing gives when it is read** is what MAME gives. The real machine's isn't known.
- **The joystick's diagonals** are MAME's. A real one has 16 directions, and the emulator has 8.
- **The colours** are a published set for the TMS9929A, not measured.
- **Two of the 6502's undocumented instructions**, ANE and LXA, give results that aren't the same in every real one. No cartridge uses them.
- **When it is late**, it doesn't draw every frame.

## Police Jump

It uses an instruction that isn't documented (`development/opcodes.md`). It is a known error (the owner, 25th December 2026).
