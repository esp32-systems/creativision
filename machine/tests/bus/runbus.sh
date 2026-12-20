#!/bin/sh
# runbus.sh : assemble bustest.s, run it in MAME and in build/crvision for 60 frames, and
# compare what it read ($0300 on).
T=$(cd "$(dirname "$0")" && pwd); R=$(cd "$T/../../.." && pwd); W=$R/tools/work
mkdir -p $W
ca65 $T/bustest.s -o $W/bustest.o && ld65 -t none $W/bustest.o -o $T/bustest.rom || exit 1
cp $T/bustest.rom $W/cart.rom
cat > $W/ramdump.lua <<'LUA'
local f=0
emu.register_frame_done(function()
  f=f+1
  if f==60 then
    local m=manager.machine.devices[":u2"].spaces["program"]
    local s={} for a=0x300,0x33F do s[#s+1]=string.char(m:read_u8(a)) end
    local fh=io.open("mame_ram.bin","wb") fh:write(table.concat(s)) fh:close()
    manager.machine:exit()
  end
end)
LUA
(cd $W && timeout 60 mame crvision -rompath ../mrom -cart cart.rom -video none -sound none -nothrottle -seconds_to_run 10 -autoboot_script ramdump.lua -skip_gameinfo -noplugins >/dev/null 2>&1)
$R/build/crvision -headless -nostartreset -frames 60 -bios "$R/roms/creativision bios.rom" -cart $T/bustest.rom -memdump $W/ours.mem >/dev/null 2>&1
python3 -I - $W/mame_ram.bin $W/ours.mem <<'PY'
import sys
m=open(sys.argv[1],'rb').read(); o=open(sys.argv[2],'rb').read()[0x300:0x340]
end=m.find(b'\xee')
print('MAME :',m[:end+1].hex(' ')); print('ours :',o[:end+1].hex(' '))
print('the same' if m[:end+1]==o[:end+1] and end>0 else 'DIFFERENT')
PY
