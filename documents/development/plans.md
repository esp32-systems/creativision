# Plans

## Following the reference design, and stock again (25th December 2026)

The owner asked for each system to be brought up to `common/reference.md`, and for this one's enhancements to be taken out.

- [x] The layout, the build, and the shared parts
- [x] An NMOS 6502 at 2MHz for the 65C02, and a TMS9918A for the V9938
- [x] The BIOS as a file, and `getroms.py`
- [x] Print Screen, Scroll Lock, Ctrl-F12 and Ctrl-Escape
- [x] The menu, settings and options
- [x] `control.py`, and tests
- [x] The documents, `LICENSE`, `NOTICE`, and GitHub's build
- [x] 27 cartridges compared with MAME, on the PC
- [x] Built for the board
- [ ] Tried on the board, and its speed measured

---

What follows is the first plan, from December 2026. Names of files and keys in it are those of the time, and its enhancements have gone.

## Plan

A VTech CreatiVision emulator, built the same way as /aux/claude/intv4. Completed stages will be in italics.

"Plus" is taken to mean the original CreatiVision first, with enhancements specified later (stage 17), as for intv4. Please correct this if you meant something else.

### Basis

- Follow the structure of /aux/claude/intv4 (and eloise, c65-emulator): environment, runtime, library and apps. It runs on the ESP32-P4-PC board and on the PC (SDL3), with the same Makefile targets: emulator, run, test, upload.
- Reuse the common library parts, which are MIT code under /aux/claude: common, display, usb, hid, keyboard, sound, storage, psram, control.
- Starting points under /aux/claude:
  - cpu65c02: c65-emulator's 65C02 core, which is tested with Dormann's suites. The CPU is a 65C02, not the original NMOS 6502.
  - v9938: the V9938, taken from the V9958 module in old/eloise6309/library/vdp. It runs the TMS9918 modes the cartridges use, unchanged.
  - The debugger, from c65-emulator and enterprise-plus.
- New parts, written from documents/spec.md:
  - sn76489: the PSG.
  - pia6821: the PIA, with the keyboard and joystick matrix.
  - crvision: the application.
- Source code comes only from /aux/claude. MAME is used for comparisons only (traces, screenshots, sound, behaviour), and no MAME or other outside code is copied or adapted.
- Test material: roms/ has 27 cartridges (one file per different dump, in MAME's layout, so the size gives the type) and the CreatiVision and FunVision BIOSes. roms/names.txt maps each name to its MAME and No-Intro sources. The original files are in /aux/claude/creativision-plus-removed-roms.
- documents/opcodes.md: only Police Jump reaches an undocumented opcode, LAS ($BB) at $BAFC. On the 65C02 that byte is a one-byte NOP, so this path runs differently from the original. No other cartridge needs NMOS-only opcodes.
- Function keys, as in the other emulators: F7 the cartridge menu, F10 the debugger, F12 the main menu. The CreatiVision never sees them.

### Stages

1. *Specification (spec.md): the CPU and its clock, the memory map, and the I/O map. The I/O map covers the PIA ports, the keyboard and joystick matrix, VDP addressing and interrupts (the VDP on IRQ, the reset key on NMI), and the PSG on the PIA. It also covers the cartridge layouts (4K, 6K, 8K, 10K, 12K, 16K, 18K) and the header vectors ($BFE8, $BFEA, $BFF0-$BFF7, $BFFC, $BFFE). Facts only, with sources.*
2. *Framework: copy the build environment and runtime from intv4, and add a crvision app with a window, a main loop and a command line.*
3. *ROM loading: the BIOS (built in, or from the storage), the .rom files mapped by size (4K, 6K, 8K, 10K, 12K, 16K, 18K). The mirrors are as in spec.md. Document the cart format.*
4. *CPU: the 65C02 from c65-emulator, with cycle counts. It must pass Dormann's 6502 functional, 65C02 extended and interrupt tests. Traces are compared against MAME for the same ROMs. A flat out option (-fast) runs the CPU as fast as it can.*
5. *Memory and bus: 1K RAM with mirrors, the BIOS, the cartridge area and its mirrors, and open bus reads.*
6. *VDP: the V9938 with its VRAM, PAL timing (NTSC as an option). The TMS9938 modes and the frame interrupt on IRQ are as the cartridges expect. The picture is drawn into the 640x480 video mode.*
7. *BIOS boot to the CreatiVision title screen, then into each cartridge. Checked against MAME screenshots.*
8. *PIA and input: the 6821 ports and control registers, the keyboard matrix, and the two joysticks with their fire buttons and keypads. These are mapped to the PC/USB keyboard and gamepads. Write controls.md.*
9. *PSG: the SN76489 (three tones, noise, volumes), written through the PIA.*
10. *For each ROM both creativision and wizzard, run it in fast mode for about 3 minutes randomly hitting keys etc. so that the game starts. Use the reset avoiding start. For each ROM, check that (i) it doesn't change the default state of PA4/PA5 in the PIA (ii) it does not write to anything other than the Physical RAM 0000-03FF, The PIA $1000-$1003, the VDP Read at $2000 and the VDP Write at $3000. Check that BIOS code is only run in its physical location e.g. $F000-$FFFF ; document any variations from this in documents/mirrors.md*
11. *control.py: a script (as in intv4) that talks to the board over USB or to the runtime over TCP. Its options mimic the emulator's command line, and it uploads and downloads files to and from the storage (SD card). control.py and the command line are kept in sync: a change to one is made to the other.*
12. *Board: performance on the ESP32-P4, HDMI output, USB keyboard and pads, and loading ROMs from the SD card.*
13. *Menus:*
   - *F7: cartridge loading with a menu (as in intv4). Upload the carts to the SD card; there are few enough that one directory is enough.*
   - *F10: the debugger (as in c65-emulator and enterprise-plus), in every build. It shows the 65C02's registers and flags, the code disassembled, and memory. It can step, step over, run to a breakpoint and reset, and Tab shows the CreatiVision's screen. -debug starts in it, stopped.*
   - *F12: the main menu (as in enterprise-plus), with reset, the CPU speed and fast mode. The machine stops while any menu is open.*
14. Police Jump: check the one undocumented opcode found (documents/opcodes.md). The branch at $BB02 lands on $BAFC, where the 65C02 runs $BB as a one-byte NOP and the NMOS 6502 ran LAS $D0BB,Y.
   - Find when the path is taken (the routine at $BADB, when $BB8B returns non-zero) and get there in play, with a breakpoint in the debugger.
   - Compare with MAME (NMOS, LAS) from the same point: registers, stack pointer, and what the game does next.
   - Play the game through on the 65C02 and note any difference from MAME.
   - Write up the result in opcodes.md, and ask the user before patching anything.
   - 
15. Specify the enhancements (enhancements.md) and discuss backwards compatibility.
16. CreatiVision Basic: the keyboard in full, and cassette save/load to files if the specification supports it.
17. Test suite: frame hashes and audio hashes for a fixed list of ROMs after N frames. Reference values are taken from MAME runs and checked by eye. The emulator keeps the V9938's own colours, so comparisons with MAME's pictures allow for the palette (compare colour indices, or map MAME's colours to them).
18. A second SN76489 sound chip
