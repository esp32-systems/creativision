# AI status

**Version 1.1 is released**, and its own files were tried on Linux, Windows (Wine) and the board, where it keeps to full speed (26th December 2026).

Read this first. It is for whoever picks the project up.

## What it is

An emulator of VTech's CreatiVision, a stock one, for the Olimex ESP32-P4-PC and for the PC with SDL3. It follows the reference design, `/aux/systems/common/reference.md`, since 25th December 2026. What is left is in `documents/todo.md`.

## Where things are

| | |
| --- | --- |
| `source/crvision` | The application : options, menu, settings |
| `source/shared/parts/6502-simple`, `tms9918`, `sn76489`, `pia6821` | The chips |
| `source/components/creativision` | The machine : its map, cartridges, controls and display |
| The other components | The X16's |
| `source/tests` | `tests.md` |
| `hardware.md`, `opcodes.md`, `mirrors.md` | The real machine, and what its cartridges do |
| `documents/reference`, `disks` | The ROMs, old traces, and the cartridges. Not committed |

## Working rules

- **The board is shared.** Never flash or run on it unless the owner says so for that time. `make compile` is always all right.
- **Commit at the end of each stage, and push it.** It is https://github.com/esp32-systems/creativision. GitHub builds each push, and makes the releases : `github.md`, which says what to check first.
- Build for the PC and the board, and run `tests.md`, before each commit.
- **It is a stock machine**, by the owner's choice (25th December 2026). It had a V9938 and a 65C02 at top speed.
- `control.py` and the command line are kept in step.
- Do only what is asked : no extra sections, design or follow-on work.
- MAME is for comparisons only. No outside code is copied or adapted.
- The start's Reset is on by default, and the joystick's diagonals are MAME's.

## Known traps

- **The board's memory on the chip is nearly full.** The 6502 is in it, so a longer `BUS_READ` is multiplied by every instruction. The link fails with "discards section".
- Reading $2001 or a PIA port changes it, so look with `CRVPeek`.
- `-random` needs the start's Reset for games to be played, and not their demonstrations.
- An interrupt can be an instruction away from MAME's, so traces of over 40 frames part.

## History

What follows was written as it was done, up to 20th December 2026, for the machine with the V9938 and the 65C02. Names of files, options and keys in it are those of the time.

## Where things are (2026-12-20)

- The project is /aux/claude/creativision-plus. It is not a git repository yet.
- documents/plan.md: the stages, done in order. The user edits it, so re-read it before each stage. Put each stage in italics the moment it is completed. Stages 1-7 are done. Stage 8 (PIA and input) is in progress. The plan was updated by the user: a new stage 10 (random play of each ROM, PA4/PA5, writes only to RAM / PIA / VDP, the BIOS run only at its own address, documents/mirrors.md) ; the later stages moved down one, then renumbered (Police Jump 14 onwards).
- documents/:
  - spec.md: the original hardware, facts only, with sources (MAME driver and cartridge code, the BIOS disassembly, cc65, a MAME test run).
  - plan.md
  - aistatus.md
  - opcodes.md: the undocumented opcode survey.
- roms/ (renamed and de-duplicated 2026-12-20, user): 27 cartridges and 2 BIOSes, simple lower case names, roms/names.txt maps them to MAME software names and No-Intro files.
  - One file per different dump, the MAME software's parts joined in MAME's offset order, so the file size gives the slot type (4K/6K/8K/10K/12K/18K).
  - Duplicates merged: identical CPU views of $4000-$BFFF, and 6K dumps with 8K copies whose 2K and 4K parts are the same (MAME: the console cannot see the difference).
  - Different dumps kept apart: astro pinball / astro pinball 2 (MAME astropinb "bad?", which No-Intro uses), police jump / police jump early, tennis / tennis coca-cola / tennis dick smith 1 / 2, and four Basic versions.
  - creativision bios.rom is crvision.u20 (c3c590c6). funvision bios.rom (05602697) is the file No-Intro calls "[BIOS] VTech CreatiVision".
  - Every MAME CRC matched. MAME split clones leave out files the same as their parent's (locom12k_01, tens8k_02, tensds6k_02).
  - The originals (No-Intro set, MAME split files) are in /aux/claude/creativision-plus-removed-roms.
- Before the renaming, the unique wizzard dumps were:
  - astropin, astropina_01
  - basicram, basic82a and basic82b (Basic versions)
  - crazypuc
  - policeje (dk a/b)
  - stoneage
  - tenscs8k
  - tennisd1 tnb
  - crvision.u20 (a second BIOS)
- Code (stage 2, from /aux/claude/intv4): Makefile, .gitignore, LICENSE ; machine/environment and machine/runtime as intv4's (the window title is CreatiVision) ; machine/library: common display usb psram keyboard hid sound storage from intv4, include/crvision.h, and two new parts that are stubs for now:
  - v9938: video_module.h keeps intv4's display interface (VIDRenderLine, VIDGetPalette, VIDPaletteVersion, VIDSetOverlay) ; the frame timing (later corrected : 39873.2 cycles at 2 MHz, PAL 50.16 Hz), a black picture, the V9938 reset palette (from old/eloise6309).
  - sn76489: psg_module.h (PSGReset, PSGWrite, PSGSetSampleRate, PSGGetSample), silent.
  - machine/apps/crvision: main.c (main loop as intv4's: a cycle budget at 2 MHz, -fast flat out, -frames, the speed logged every 10 s), machine.h, help.txt (-bios, -cart, -fast, -frames), Makefile (make run uses roms/creativision bios.rom and CART, default "police jump.rom").
- Stage 3: machine/apps/crvision/loader.c (-bios, else bios.rom, else built in ; -cart, else cart.rom, else none ; the type from the size, other sizes as 4K, over 18K refused), builtin.c (tools/makebuiltin.py, the CreatiVision BIOS c3c590c6). main.c has memory[64K] (MEMClear $FF, MEMStore) and -memdump <file> (tests). documents/cartridges.md : the format. Checked : all 27 cartridges, a 16K and an odd sized test file, against a separate Python version of MAME's rules ; the built in BIOS.
- Stage 4: machine/library/cpu65c02 from c65-emulator (unchanged core ; its test/ is new : flat memory only, and Dormann's interrupt test, assembled by the Makefile with his as65 (the Linux binary in as65_142.zip) with D_clear = 1, its feedback port at $BFFC active high : bit 0 IRQ, bit 1 NMI on the rising edge). make in machine/library/cpu65c02/test : 6502 functional, 65C02 extended and interrupt tests all pass. machine/apps/crvision/bus.c : the memory map, and c02_execute.h compiled there ; main.c runs C02Execute up to the VDP's next event ; -trace <file>.
- Traces : tools/trace.lua (MAME, CPU tag u2, FRAMES env), tools/cmptrace.py (from the first common state ; P without bits 4-5). MAME : cd tools/work ; mame crvision -rompath ../mrom -cart cart.rom -video none -sound none -nothrottle -debug -debugger none -autoboot_script ../trace.lua -skip_gameinfo -noplugins. tools/mrom/crvision/crvision.u20 is roms/creativision bios.rom. Police Jump : the same for 32897 instructions (the BIOS's delay loop), up to the first VDP status read ($2001 : MAME $80, ours $FF until stage 6). MAME's power on X=$80, P=$36. Compare again after stages 6 and 8.
- Stage 5: bus.c as MAME for what is not there (unmapped $00, no cartridge $00, cartridge gaps $FF, $E801 $7F) ; RAM 1K repeated to $0FFF. machine/tests/bus/bustest.s (ca65, 4K cartridge started through $BFFC) and runbus.sh : MAME and ours read the same (RAM mirrors, cartridge mirrors and gaps, $C000-$F7FF, the printer, the BIOS and its vectors). -memdump now writes at the end (-frames).
- Stage 6: machine/library/v9938 : ports.c, display.c, commands.c, vdp_module.h, vdp_module_local.h from old/eloise6309's V9958, made a V9938 (R#25-R#27 ignored, S#1 ID 0) ; frame.c (new) : the beam in CPU cycles (PAL 313 lines / 40112 cycles, -ntsc 262 / 33377), each display line 0-239 drawn into a canvas when it starts, VIDRenderLine doubles it to 640 x 480 (G7's own colours are not shown : pixels are masked to 0-15). The VDP interrupt is the CPU's IRQ (bus.c after each VDP access, main.c after each line). Checked : Police Jump at frames 60 and 300 the same picture as MAME (but the V9938's palette, not the TMS9929's) ; 100 frames 2.009 s PAL, 1.673 s NTSC. MAME screenshots : tools/snap.lua (FRAMES, SDL_VIDEODRIVER=dummy, -video soft). Traces : the same for 32911 instructions, to the first PIA read ($1003 : MAME $26) : stage 8.
- Stage 7: tools/shots.sh <frames> <cart>... (ours left, MAME right, tools/work/shots). The splash (Police Jump frame 25) is the same ; no cartridge : black in both ; all 27 cartridges at frame 300 show the same picture as MAME (attract modes, the Basics' sign on). The only difference seen is the palette (the V9938's MSX2 reset palette against MAME's TMS9929 colours). The board firmware compiles (stage 6).
- Stage 8 (so far): machine/library/pia6821 (new, from the data sheet's description) : ports, DDRs, CRA/CRB, C1 flags and edges, C2 input / handshake / pulse / output. apps/crvision/io.c : the wiring (PA0-3 row select, PB the rows ANDed ; CB2 falling writes port B to the PSG, CB1 READY low for 32 cycles, the SN76489A's write time). The 65C02 core has an optional C02_INSTRUCTION_START(done) hook (Dormann tests still pass) so the bus knows the cycle of each access. apps/crvision/input.c : PC keys and gamepads 0/1 into the rows once a frame ; -key <name> holds a key (tests). Matrix confirmed against the BIOS tables (spec.md section 6). Every key held with -key under Basic 1983-2 : the 40 table keys decode in $12/$14 to $40 + their BIOS table index ; RETURN, <-, ->, SHIFT, CTRL, - =, 1 and SPACE are not table keys, and show as their lines in the rows ($18-$1B). Basic types A, H, 7, 2. documents/controls.md written. Traces : the same as MAME through the BIOS for every cartridge ; they part at a PSG write when MAME's READY comes back after 1 poll instead of 5 (MAME releases READY at a sound stream update, not after 32 clocks) : a MAME difference, not ours.
- Board speed (2026-12-20, uploaded at the user's request) : flat out, Police Jump, 65C02 at 3878-4045 kHz (about 2x the real 2 MHz), 96-100 frames a second. Measured with a temporary build (fast on, Police Jump built in), since removed ; the board still has that build on it. HDMI, the SD card and a gamepad (081f:e401) came up.
- Board core load (2026-12-20, user asked ; temporary build with FreeRTOS run time stats, since removed, sdkconfig.defaults restored) : core 0 is the emulator alone (main task ; it never yields, so it is 100% busy at 2 MHz too, and FreeRTOS cannot time it). Core 1 : display 90-93%, sound 6-7%, usb 0-1%, the same at 2 MHz and flat out (the display task polls the lines all the time). Flat out 3.80-3.96 MHz, 95-99 frames a second.
- Board optimisation (user : for the board, not the SDL3 port ; by lines, not frames) :
  - Display (library/display/src/render.c, board only) : no longer paces every VGA line with a busy wait (that was its 90%). The VDP marks the display lines that changed as it draws them (frame.c : drawn into an internal RAM buffer, copied to the PSRAM canvas only if different) ; the display task takes the changed lines every tick (1ms) and sleeps. A palette change, or the debugger closing, redraws all. The debugger's lines are drawn as before (hashes), 60 times a second.
  - VDP : no spin lock (all VDP work is on core 0 now) ; G1/G2 patterns drawn 4 pixels a word from a mask table.
  - Bus : the instruction's time kept as 32 bits (not a 64 bit add each instruction).
  - Checked : old and new pattern code give identical pictures (-canvas, 27 cartridges at frames 50 and 300) ; the Tennis trace as before ; the board compiles. Measured on the board (temporary build, since removed ; the board still has it) : flat out 5.09-5.43 MHz, 127-136 frames a second (was 3.80-3.96 MHz). Core 0 : 65C02 40-45%, VDP 53-57%, other 1% ; at 2 MHz the emulation takes 31-36% of core 0. Core 1 : display 6-14% at 2 MHz, 17-24% flat out (was 90-93%), sound 6-7%, usb 0-2%, idle 65-86%.
- VDP line drawing moved to core 1 on the board (user) : frame.c queues each line's number as the beam reaches it (VDPBeamLine stays on core 0, in time) ; the "vdp" task (core 1, priority 4) draws them, woken every 8 lines and at the end of the picture ; core 0 waits if the queue (256) is full. The VDP spin lock is back on the board (core 1 sets the sprite status bits). The runtime still draws each line in time on the CPU's thread (pictures unchanged, 27 cartridges). Measured (temporary build, since removed ; the board still has it) : flat out 6.16-6.49 MHz, 154-162 frames a second. Core 0 : 65C02 87%, beam and queue 10-11%, other 1% ; 26-29% busy at 2 MHz. Core 1 at 2 MHz : vdp 18-21%, display 6-13%, sound 6%, idle 57-67% ; flat out : vdp 60%, display 12-17%, sound 7%, idle 12-18%. Core 0 (the 65C02) is now the limit. The HDMI picture not yet looked at by the user.
- CPU optimisation (user : all 5) :
  1. Page 0 and the stack straight to RAM (C02_READ_ZP / C02_WRITE_ZP / C02_READ_STACK / C02_WRITE_STACK hooks in the core).
  2. Fetches and reads of $4000 up / RAM inline (bus.c's C02_READ / C02_WRITE / C02_FETCH) ; I/O by a call.
  3. The opcodes are in library/cpu65c02/include/c02_ops.h (C02_OP(n,code), written out once from the old group macros) ; C02_THREADED : a computed goto with its own dispatch per opcode (else the switch).
  4. C02_LOCAL_LINES : the interrupt lines in a local, reloaded after I/O (C02_RELOAD_LINES()).
  5. The cycle table in DRAM ; slices run to the next line that can set an interrupt flag (F, FH if enabled, the frame's last line), at most 2000 cycles (1ms, for the sound) ; the VDP is caught up (VDPUpdate) before every VDP access, and a register write ends the run, so the picture, flags and timing are unchanged. -O3 for bus.c was tried : the board's internal RAM overflows (C02Execute is 79K in IRAM without it), so not used.
  Also : the next line's time cached (no 64 bit divide per VDP access) ; VDPNextEvent picks the line directly ; S#0 / S#1 changed atomically, not under the spin lock (the CPU's status polls were 660 cycles each) ; the vdp task's priority 2, below the display (3), else flat out it starved the display.
  Checked : Dormann's three tests pass, switch and threaded (make EXTRA=-DTEST_HOOKS in library/cpu65c02/test), the same cycle counts ; the 64K memory and the picture identical to the earlier build for all 27 cartridges at frames 50 and 300 ; the MAME traces part at the same places ; the bus test the same as MAME.
  Board (temporary measurement builds, since removed ; the board still has the last) : at 2 MHz core 0's I/O is 4-7% of its time, core 1 32-42% busy (vdp 17-19%, display 7-14%, sound 6%). Flat out 7.05-7.77 MHz, 176-194 frames a second, limited by core 1 (vdp 63-66%, display 23-27%, sound 7% ; core 0 waits for it 33-38%). With the vdp task above the display, core 0 reached 12.3 MHz, 306 frames a second, but the display then got no time. Police Jump polls the VDP status ($2001 at $AFF7) about 290,000 times in 200 frames.
- -canvas <file> : the VDP's picture at the end as a PPM (headless runs : -screenshot is blank with -headless). Tests run headless (user).
- Speed : -fast 2000 frames in 0.43 s on the PC (about 185 MHz) ; real speed 50 frames in 0.99 s.
- Cartridge IRQ vectors ($BFFE) vary : the BIOS handler $FF3F (12), the cartridge's own code (5), $0000 in RAM (4), $FFFF (2), $1802, $FE6B (spec.md section 4).
- Build: make -C machine/apps/crvision emulator -> build/crvision ; make compile builds the board firmware (it compiles ; not flashed). control (library/control, scripts/control.py) is not copied yet : stage 11.
- Checked: --help ; -headless -frames 100 takes 1.99 s (then 49.86 Hz : wrong, see stage 8) ; -fast ; the window and -screenshot.

## Findings so far

- Cartridge header, as used by the BIOS:
  - BIOS reset ($FF66) jumps through $BFFC. That is normally $F808: the BIOS splash, ending in JMP ($BFE8), the cartridge's start.
  - The VDP interrupt is on IRQ (MAME), and NMI is the reset key. The BIOS IRQ ($FE2C) jumps through ($BFFE), usually to the BIOS handler ($FF3F or $FF52, cc65), which reads the VDP status and ends in JMP ($BFEA), the cartridge's frame routine. NMI and reset go to $FF66.
  - $BFF0-$BFF7 are the VDP register values.
- Cartridge mapping used for the survey:
  - 4K: $B000 (mirror $9000)
  - 8K: $A000-$BFFF
  - 12K: 8K at $A000, then 4K at $7000
  - 18K Chopper Rescue: 8K at $8000, 8K at $A000 and 2K at $7800. The two dumps store these in a different order. In the Alt 1 file the order is the $A000 part, the $7800 part, then the $8000 part.
  - These layouts are to be confirmed in spec.md.
- Undocumented opcodes (opcodes.md): only Police Jump executes one, LAS $D0BB,Y at $BAFC. It looks like a branch mis-assembled into a JSR operand. Every other site found was a false positive. The tracer covers Hapmon and Astro Pinball only partly, because they use computed jumps.
- The CPU is a 65C02 (user): c65-emulator's cpu65c02, not an NMOS core. On it, Police Jump's $BB at $BAFC is a one-byte NOP, not LAS. Stage 13 of plan.md checks it.
- The VDP is a V9938 (user), from old/eloise6309/library/vdp (a V9958). The cartridges use only the TMS9918 modes.
- Function keys: F7 the cartridge menu, F10 the debugger, F12 the main menu. This follows intv4, enterprise-plus and dai-computer.

## Basic

- Basic keeps its program as text in VRAM (from $1C0B in Basic 1983-1), not in the 1K RAM. Found by typing lines in MAME and searching RAM and VRAM dumps (Lua script, -autoboot_script).

## Tools

- The opcode tracer (recursive descent over the header vectors, BIOS mapped at $F800) was written in the scratchpad: /tmp/claude-1000/s/544376776965/scratchpad/trace.py. That folder is temporary, so move the tracer into tools/ if it is needed again.
- da65 (cc65) is installed. MAME: mame crvision -cart <file> (check its hash file crvision.xml for the layouts).

## Decisions made

- The joystick diagonals are MAME's (user).
- The palette stays the V9938's ; tests against MAME allow for it (user).
- plan.md renumbered : Menus 13, Police Jump 14, Basic 15, test suite 16, enhancements 17, testcpu 18 (user).

- Follow intv4's structure and ways of working. Source code comes only from /aux/claude (MIT, reusable). MAME is for comparisons only, and no outside code is copied or adapted (user).
- Never flash or run on the board unless the user says to. Ask if a board check seems important.
- control.py and the emulator's command line are kept in sync.
- Do only what is asked: no extra sections, design or follow-on work.
- The CPU is a 65C02 and the VDP a V9938 (user, 2026-12-20).

## Open



- What "plus" means (see plan.md).
- PAL or NTSC timing as the default; the dumps are (Asia, Europe).
- Whether the Laser 2001 / Salora Manager, the cassette and the printer are in scope.

## Stage 10 (done)

- -check <file> (check.c, PC only : the bus macros call it when on) and -random <seed> (input.c) added ; help.txt has them.
- All 27 cartridges, 3 seeds, 6000 frames each : no mirror access, no odd write, no code outside the cartridge and the BIOS at $F800 ; no cartridge makes PA4/PA5 outputs (the BIOS scan writes 1s to their output register only). machine/tests/check/checktest.rom shows the check finds each case. Write-up : documents/mirrors.md.
- PIA library : PIAGetDirection, PIAGetRegister.
- The V9938 mode test (machine/tests/vdp) now has 32 animated creatures bouncing about ; on the board as a temporary build (the board still has it).

## Stages 8 and 9 (done)

- Stage 8 : the PIA, the matrix, the pads, controls.md (above). The remaining trace difference with MAME (the IRQ taken one instruction earlier after cli / lda / bpl) is in the interrupt phase, not the PIA : left as a note for stage 16.
- Stage 9 : machine/tests/psg/runpsg.sh plays psgtest.rom (tones, attenuation 4, a low tone, white and periodic noise, noise at tone 3's rate, the 16 volume steps) in MAME and ours. Every step : the same frequency (248, 974, 59 Hz ; periodic noise 129 Hz ; at tone 3's rate 522 Hz ; 490 Hz), the same timing, the same relative levels (attenuation 2 dB a step), the white noise the same LFSR sequence (98% of 2139 bits ; the rest is sampling the edges). Our full scale is about twice MAME's, and MAME's output is filtered (rounder edges, a slow drift) : left as they are. The test cartridge's end marker was fixed ($00 $00).

## Stage 11 (done)

- library/control from intv4's, for the 65C02 (REGS A X Y S PC P ; PEEK / POKE bytes through the application's CTLRead / CTLWrite : I/O reads $FF, POKE writes RAM or the ROM's bytes) ; HELLO answers CRVCONTROL.
- main.c : StartMachine keeps the options (RESET), LOAD, crvision.load on the storage (the board starts with the last LOAD), paused or nothing loaded : the CPU stops. Machine options : -bios -cart -fast -ntsc (help.txt, control.py's MACHINE_OPTIONS).
- machine/scripts/control.py from intv4's. Tested on the runtime (-control) : status, regs (and setting them), peek, poke, pause, resume, shot, ls, -cart (upload and LOAD), reset. On the board : status, ls, regs, -cart (vdptest.rom uploaded and run), shot (the TEXT2 screen at frame 161), peek. The board shares the SD card with intv4's files.
- The board now has the normal build, running vdptest.rom from the SD card (crvision.load).

## Stage 13 (done)

- apps/crvision/menu.c : F7 (intv4's cartridge menu, .rom, starts in /crvision) and F12 (resume, reset, speed 1/2/4/8MHz, flat out, debugger). apps/crvision/debugger.c : F10, from eloise's (keys as c65-emulator / enterprise-plus), drawn through the VDP overlay (so the same on the board and PC) ; breakpoints are STP ($DB) patched in. library/cpu65c02/src/c02_disassemble.c : the WDC 65C02, checked against da65 (all 212 opcodes it knows) and the core (the 44 NOPs' lengths). -debug added (help.txt ; PC only, not a machine option).
- control.py key <key> [down|up] (KEY in library/control ; KBDInjectUSBKey in library/keyboard) : drives the menus, the debugger and the CreatiVision's keys remotely. SNDMute added to the PC runtime.
- machine/tests/menus/runmenus.sh : F10, step x3, breakpoint and run to it, step over a JSR, Esc, F12 speed 4MHz (222 frames in about 2.2s) and back (111), F7 loading Hapmon. F1 (reset) and Tab checked too. On the board : F7 (Planet Defender from /crvision), F10 stepping, F12, all through control.py.
- The 27 cartridges are on the board's SD card in /crvision (they were put in /carts first, which is intv4's, and moved out).
- PC : the 27 cartridges' memory and pictures the same as before.

## Stage 12

- Every cartridge loaded on the board from /crvision (by control.py LOAD), and its speed read from the log : all 27 at 1999-2000 kHz, 50 frames a second, apart from Auto Chase (1766-1998 kHz).
- Auto Chase : core 1 had 22-55% idle, but core 0 waited for it up to 43% : the display task (priority 3) redraws all 480 lines when the whole screen changes, and in that burst the vdp task (priority 2) did not run, so the 256 line queue filled. The vdp task now has the display's priority (3), so they share core 1 a tick at a time : Auto Chase 2000 kHz, 50 frames, no waiting ; flat out 6.5-7.3 MHz with the display still 23-29%. (The queue was not made longer : a queued line is drawn from VRAM as it is when it is drawn, so a longer queue would let the picture lag the CPU further.)
- The 10s speed report counted wrongly for the first report after a load (the frame count starts again) : fixed.
- HDMI : the picture, menus and debugger, seen by control.py's shot on the board. The SD card : the cartridges load from /crvision (F7, control.py). USB : the keyboard (0c45:7663) and a gamepad (081f:e401, player 0) are found ; key presses were tested through control.py's key (the same KBDIsUSBKeyDown), not yet on the real keyboard and pad.
- The board has the normal build, with Auto Chase (crvision.load).

## Input on the board

- Police Jump did not respond on the board : nothing pressed the console's Reset key (the NMI), which it and the other games start with. Now F1 (the gamepad keeps A / X button 1, B / Y button 2). In MAME and ours alike, Police Jump starts with Reset. The arrow keys are P1's joystick as well.
- machine/tests/keys/keytest.s : a key test cartridge (its own font) showing the PIA's rows, sticks, buttons and Reset count ; checked on the PC through -key and control.py's key, and put on the board (/crvision/keytest.rom).
- The debugger's background is black ; its disassembly is in lower case.
- carts/ and system/ (intv4's) removed from the SD card.
- Checked by hand on the board : the USB keyboard and the gamepad both work (key test and games). Stage 12 complete.

## Stage 10 again (the plan now says : so that the game starts)

- The first runs never pressed the Reset key, so most games stayed in attract mode. -random now presses Reset now and then ; every cartridge ran 9000 frames (3 minutes) with -check (tools/work/s10, sheet.png) : the games started and were played.
- Still no mirror, odd write, code outside the cartridge and the BIOS, or PA4/5 direction change. The PA4/5 output register writes : the BIOS scan ($FA1C) in 26, Music Maker's own copy of it ($AB80). mirrors.md corrected (it said Music Maker and Police Jump never touched them : they had not started).

## How the games start (correction)

- The games start with a fire button or a key (Shift, Ctrl, the pad's buttons), not the Reset key : checked on the PC with Crazy Pucker (any key but F1 starts it, then Left moves the player) and Police Jump (Shift starts it, then the policeman walks and climbs). The input wiring matches MAME's masks bit for bit. The earlier note that Police Jump starts with Reset was wrong : Reset only restarts the BIOS, and the policeman did not move because the game had not started.

## Crazy Pucker after Reset (2026-12-20)

- -press <name>@<frame>+<frames>,... (input.c, help.txt) : timed presses for headless tests ; names as -key, and reset, up, down, west, east.
- MAME and ours give the same pictures for the same timed presses (tools/work/pjm/sched.lua). From power on, any fire button or key (even 2 frames) starts Crazy Pucker. After Reset it is on a select screen : the buttons step the level number, a letter key (A) starts it. The earlier MAME result that Return starts it after Reset did not reproduce (MAME jobs had been run in parallel into one snapshot folder). No emulator bug found.
- enhancements.md : the changes to the stock machine as they are made (user) ; the V9938 is the first.
- Correction (later the same day) : the fire buttons do NOT start the games from power on ; the pictures with and without Shift were the same demo. From power on the games run a demo and ignore the controls (Crazy Pucker : $FF = X at the start, non-zero from power on, and while non-zero the demo plays). Reset (F1), then a keyboard key (a BIOS table key, read in $12/$14) starts a real game ; on the start screen the buttons change the level. Checked on Crazy Pucker (steered west/east) and Locomotive (east, scores 100). MAME the same.

## Start Reset (2026-12-20)

- Default (user) : input.c presses Reset once, 50 frames after the BIOS's copy of $BFFC-$BFFF appears at $0200-$0203, so the games go to their start screen. -nostartreset (a machine option : main.c flagOptions, help.txt, control.py) turns it off. tools/shots.sh, tools/batch.sh, tests/bus/runbus.sh and tests/psg/runpsg.sh use -nostartreset (MAME comparisons).
- Why 50 frames : Locomotive ($BFFC = $7000, its own start) stays black if Reset comes during its set up (frames 20-30). All 27 cartridges at frame 400 : a picture, the same as F1 at frame 100, apart from Soccer, black after any Reset (MAME too).
- The board has this build (uploaded at the user's request).
- BIOS patch tried and rejected (user asked) : $F846 NOP NOP -> LDX #$00 (24 cartridges start through $F808), and $FF91-$FFA0 rewritten to copy the vectors counting up to X = 0, then DEC $02 (Locomotive $7000, Chopper Rescue $7800, Stone Age $B863 start directly). $F800-$F807 is not free (the BIOS copies $F800-$F9FF to VRAM as patterns) ; $FCEC's zeros are in a table. Result : Basic garbled, Astro Pinball, Mouse Puzzle, Police Jump black, Auto Chase wrong. The games take X = 0 as a warm start and skip their own set up, which only works after a cold start has run. So the timed Reset stays.

## Board measurement (2026-12-20, user asked ; temporary build, since removed ; the board has the normal build again)

- Police Jump, the default start Reset build. At 2 MHz : 2000 kHz, 50 frames ; core 1 vdp 16%, sound 6%, display 3%, usb 0%, idle 72% ; core 0 never waits for core 1 (0%).
- Flat out : 10.2-11.2 MHz, 254-279 frames a second (was 7.05-7.77 MHz) ; core 1 vdp 81-87%, display 4-10%, sound 6%, idle 0% ; core 0 waits for core 1 12-18%. Flat out is limited by the vdp task on core 1.

## VDP test : multicolour sprites (2026-12-20, user)

- machine/tests/vdp/vdptest.s : in sprite mode 2 (G3-G7) each sprite's 16 lines have their own colour (the colour table, Rainbow[(sprite + line + TICK/2) & 15]), rewritten each frame so the stripes move. Mode 1 (G1, G2, MULTICOLOUR) as before. Fixed : SetAddr used $0F (TICK) as scratch, so the creatures' two frames never alternated in time ; now SCRATCH ($12).
- On the board : /crvision/vdptest.rom. (It was loaded with -nostartreset, which F7 then kept for every cartridge ; the board was reloaded with Police Jump and the default options, so crvision.load is "-cart police jump.rom".) Checked by control.py's shot (G6 : striped creatures).

## Stage 10 again (2026-12-20 : the plan now says to use the start Reset)

- All 27, 9000 frames, -random 1, -check, the default start Reset : tools/work/s10b (sheet.png). Every report the same as tools/work/s10. Soccer and Chopper Rescue are blank after any Reset (MAME too) : also run with -nostartreset, played, reports clean. mirrors.md updated (and its old remark that most games start with Reset removed).
