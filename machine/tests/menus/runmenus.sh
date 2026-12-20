#!/bin/bash
# runmenus.sh : the menus (F7, F12) and the debugger (F10), worked by control.py's key
# command on the runtime (headless, -control), with screenshots in tools/work/menus.
T=$(cd "$(dirname "$0")" && pwd); R=$(cd "$T/../../.." && pwd); W=$R/tools/work/menus
C="python3 $R/machine/scripts/control.py -r"
rm -rf $W; mkdir -p $W/crvision && cd $W || exit 1
cp "$R/roms/police jump.rom" "$R/roms/hapmon.rom" crvision/
$R/build/crvision -headless -control -cart "crvision/police jump.rom" > run.log 2>&1 &
PID=$!
trap "kill $PID 2>/dev/null" EXIT
sleep 2
shot() { $C shot $W/$1.ppm >/dev/null && magick $W/$1.ppm $W/$1.png && echo "  $1.png"; }
pc() { $C regs | sed 's/.*PC=\([0-9A-F]*\).*/\1/'; }
echo "F10 : the debugger"
$C key f10; sleep 0.3; $C status; shot debugger; P0=$(pc)
echo "F7 x3 : step"
for i in 1 2 3; do $C key f7; sleep 0.2; echo "  PC $(pc)"; done
echo "F9 at the PC, F5 : run to it"
$C key f2; $C key f9; sleep 0.2; B=$(pc); $C key f5; sleep 1; echo "  breakpoint $B, stopped at $(pc)"; $C status
$C key f9; shot breakpoint
echo "F8 on a JSR : step over it"
A=$(pc); $C key f8; sleep 0.5; echo "  from $A ($($C peek $A 1 | cut -c7-8) is JSR if 20) to $(pc)"
echo "Esc : run"
$C key esc; sleep 0.5; $C status
echo "F12 : the main menu, speed 4MHz"
$C key f12; sleep 0.3; $C key down; $C key down; $C key right; sleep 0.3; shot mainmenu; $C key esc
F1=$($C status | awk '{print $3}'); sleep 2; F2=$($C status | awk '{print $3}'); echo "  frames in 2s : $((F2 - F1)) (about 200 at 4MHz)"
$C key f12; sleep 0.3; $C key down; $C key down; $C key left; $C key esc
F1=$($C status | awk '{print $3}'); sleep 2; F2=$($C status | awk '{print $3}'); echo "  frames in 2s : $((F2 - F1)) (about 100 at 2MHz)"
echo "F7 : the cartridge menu, hapmon"
$C key f7; sleep 0.3; shot cartmenu; $C key down; $C key enter; sleep 1; $C status; shot hapmon
cat $W/../menus/run.log | grep -v "^$" | tail -3
