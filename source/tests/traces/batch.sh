#!/bin/bash
# *******************************************************************************************
# *******************************************************************************************
#
#       Name :      batch.sh
#       Purpose :   Compares the 6502's instructions with MAME's, for some cartridges at once.
#       Date :      25th December 2026
#       Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
#
# *******************************************************************************************
# *******************************************************************************************
#
#       usage : batch.sh <frames> <cartridge.rom> ...
#
#       A line for each : how many instructions were the same, and where they part. MAME (crvision) must be
#       installed. The traces are in build/traces/<cartridge>, and are large, so they are deleted after.
#
# *******************************************************************************************

T=$(cd "$(dirname "$0")" && pwd);R=$(cd "$T/../../.." && pwd);W=$R/build/traces
export T R W FRAMES=$1;shift
mkdir -p "$W/roms/creativision" && cp "$R/build/roms/creativision/bios.rom" "$W/roms/creativision/crvision.u20" || exit 1
one() {
    n=$(basename "$1" .rom);D="$W/$n";mkdir -p "$D";cp "$1" "$D/cart.rom";cd "$D" || return
    timeout 100 mame crvision -rompath "$W/roms" -cart cart.rom -video none -sound none -nothrottle -debug -debugger none \
        -autoboot_script "$T/trace.lua" -skip_gameinfo -noplugins >mame.log 2>&1
    timeout 100 "$R/build/crvision" -storage "$D" -headless -nostartreset -speed 0 -frames $FRAMES -bios "$R/build/roms/creativision/bios.rom" \
        -cart cart.rom -trace ours.txt >ours.log 2>&1
    python3 -I "$T/cmptrace.py" ours.txt mtrace.txt >result.txt
    echo "$n : $(tail -1 result.txt)$(grep -q difference result.txt && echo ", then$(tail -3 result.txt | head -1 | sed 's/.*P=..//')")"
    rm -f ours.txt mtrace.txt
}
export -f one
printf '%s\0' "$@" | xargs -0 -P 8 -I{} bash -c 'one "$1"' _ {}
