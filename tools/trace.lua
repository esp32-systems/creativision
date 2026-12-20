-- trace.lua : MAME's trace of the 6502 (its tag is u2), for tools/batch.sh : the registers before each
-- instruction, for FRAMES frames (environment variable, default 3).
local dbg = manager.machine.debugger
dbg:command('trace mtrace.txt,:u2,noloop,{tracelog "A=%02X X=%02X Y=%02X S=%02X P=%02X ",a,x,y,sp&0xff,p}')
dbg:command('go')
local frames = 0
local limit = tonumber(os.getenv("FRAMES") or "3")
emu.register_frame_done(function()
  frames = frames + 1
  if frames == limit then manager.machine:exit() end
end)
