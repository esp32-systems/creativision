-- snap.lua : MAME's screen at frame FRAMES (environment variable), into snap/crvision/,
-- then exit.
local frames = 0
local limit = tonumber(os.getenv("FRAMES") or "60")
emu.register_frame_done(function()
  frames = frames + 1
  if frames == limit then manager.machine.video:snapshot() manager.machine:exit() end
end)
