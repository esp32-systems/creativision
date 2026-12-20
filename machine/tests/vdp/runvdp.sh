#!/bin/bash
# runvdp.sh : assemble vdptest.s, run it headless on the PC, and make a sheet of the ten
# V9938 modes (the last picture of each, every 20 frames up to 1500 ; the mode is RAM $00)
# as tools/work/vdp/pc/sheet.png.
T=$(cd "$(dirname "$0")" && pwd); R=$(cd "$T/../../.." && pwd); W=$R/tools/work/vdp
mkdir -p $W/pc
ca65 $T/vdptest.s -o $W/vdptest.o && ld65 -t none $W/vdptest.o -o $T/vdptest.rom || exit 1
for f in $(seq 20 20 1500); do
  $R/build/crvision -headless -fast -frames $f -cart $T/vdptest.rom -memdump $W/m.bin -canvas $W/c$f.ppm >/dev/null 2>&1
  echo "$f $(python3 -I -c "print(open('$W/m.bin','rb').read()[0])")"
done > $W/modes.txt
names=(TEXT1 TEXT2 MULTICOLOUR G1 G2 G3 G4 G5 G6 G7)
awk '{last[$2]=$1} END {for (m in last) print m, last[m]}' $W/modes.txt | sort -n | while read m f; do
  magick $W/c$f.ppm -resize 320x240! -gravity north -background gray30 -splice 0x16 -fill white -pointsize 14 -annotate +0+1 "$m ${names[$m]}" $W/pc/m$m.png
done
magick montage $W/pc/m{0..9}.png -tile 5x2 -geometry +2+2 -background black $W/pc/sheet.png
echo $W/pc/sheet.png
