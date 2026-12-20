#!/bin/sh
# shots.sh <frames> <cart.rom>... : ours and MAME's screen at that frame, side by side (ours
# left), as work/shots/<name>-<frames>.png. "none" as a cart : the BIOS with no cartridge.
T=$(cd "$(dirname "$0")" && pwd); R=$(cd "$T/.." && pwd); W=$T/work; F=$1; shift
mkdir -p $W/shots
for c in "$@"; do
  n=$(basename "$c" .rom)
  if [ "$c" = none ]; then A=""; O=""; else cp "$c" $W/cart.rom; A="-cart cart.rom"; O="-cart $W/cart.rom"; fi
  rm -rf $W/snap
  (cd $W && FRAMES=$F SDL_VIDEODRIVER=dummy timeout 120 mame crvision -rompath ../mrom $A -sound none -nothrottle -snapshot_directory snap -autoboot_script ../snap.lua -skip_gameinfo -noplugins -video soft >/dev/null 2>&1)
  timeout 120 $R/build/crvision -headless -fast -nostartreset -frames $F -bios "$R/roms/creativision bios.rom" $O -screenshot $W/ours.bmp >/dev/null 2>&1
  magick $W/ours.bmp -resize 280x210! $W/ours.png
  magick $W/ours.png $W/snap/crvision/0000.png -background black +append "$W/shots/$n-$F.png"
  echo "$W/shots/$n-$F.png"
done
