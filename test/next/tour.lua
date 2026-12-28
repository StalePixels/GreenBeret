-- A walk through a stage by a man who cannot die. opt.stage, opt.columns with opt.warp: start that many columns before
-- the end. opt.at has the times of the pictures, from the start of play. opt.hold has the keys: right, stab.
local at, done, t0, warped = {}, 0, nil, false
for t in (opt.at or "5"):gmatch("[%d.]+") do at[#at + 1] = tonumber(t) end
local O = function(n) return tonumber(opt["at_" .. n]) end
tour_hook = emu.add_machine_frame_notifier(function()
  local now = machine.time:as_double()
  if now < 27 then return end
  if not staged then staged = true; 
    poke("g", O "stage", tonumber(opt.stage))
    -- the number in the panel: the second digit at 0xA516 of the original, in page 51
    local was = nextreg(0x50)
    nextreg(0x50, 51); mem:write_u8(0x516, 0x31 + tonumber(opt.stage)); nextreg(0x50, was)
  end
  if not t0 then if peekw("pictures") > 3 and peek("pass_done") > 0 then t0 = now end return end
  local t = now - t0
  if opt.warp and not warped and t > 0.5 then
    warped = true
    local c = tonumber(opt.columns) - tonumber(opt.warp)
    local r = 0x70 + 4 * (c - 29)
    poke("g", O "right", r & 255); poke("g", O "right" + 1, r >> 8)
    poke("g", O "column", c & 255); poke("g", O "column" + 1, c >> 8); poke("g", O "scrolled", 0)
  end
  if peek("g", O "dying") > 1 then poke("g", O "dying", 0); poke("g", O "pose", 0) end
  key("8", (opt.go or "1") == "1")
  key("0", math.floor(t * 50) % 24 < 6)
  if opt.gun then poke("g", O "gun", tonumber(opt.gun)); poke("g", O "gun" + 1, 3); key("m", math.floor(t * 50) % 60 < 10) end
  if at[done + 1] and t >= at[done + 1] then
    done = done + 1
    machine.video:snapshot()
    say("%.1f right %x boss %02x pictures %d late %d", t, peekw("g", O "right"), peek("g", O "boss"), peekw("pictures"), peekw("late"))
    if done == #at then machine:exit() end
  end
end)
