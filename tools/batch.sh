#!/bin/sh
# batch.sh <frames> <cart>... : our trace and MAME's for that many frames, compared ; each
# cartridge in its own folder, work/batch/<name>. Prints where they part, and the instruction
# before (MAME's line).
T=$(cd "$(dirname "$0")" && pwd); F=$1; shift
for c in "$@"; do
  n=$(basename "$c" .rom); W="$T/work/batch/$n"; mkdir -p "$W"
  cp "$c" "$W/cart.rom"; rm -f "$W/mtrace.txt"
  (cd "$W" && FRAMES=$F timeout 1200 mame crvision -rompath $T/mrom -cart cart.rom -video none -sound none -nothrottle -debug -debugger none -autoboot_script $T/trace.lua -skip_gameinfo -noplugins >/dev/null 2>&1)
  timeout 1200 $T/../build/crvision -fast -headless -nostartreset -frames $F -bios "$T/../roms/creativision bios.rom" -cart "$W/cart.rom" -trace "$W/otrace.txt" >/dev/null 2>&1
  python3 -I $T/cmptrace.py "$W/otrace.txt" "$W/mtrace.txt" > "$W/cmp.txt"
  echo "== $n : $(tail -1 "$W/cmp.txt") : at $(sed -n 3p "$W/cmp.txt" | sed 's/.*P=.. //')"
done
