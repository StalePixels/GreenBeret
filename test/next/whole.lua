-- One game from its start to its end and back. The man cannot die and goes to the end of each stage at once. There
-- everybody goes as soon as the end has begun, and the next stage comes. In the fifth stage he can die, with one life.
-- A line for each thing that happens, and a picture of the texts between the stages.
local O = function(n) return tonumber(opt["at_" .. n]) end
local wide = { [0] = 240, 390, 364, 499 }
local stage, warped, boss_at, shot_at, last_done, over_at = -1, false, nil, nil, 0, nil
local function put16(at, v) poke("g", at, v & 255); poke("g", at + 1, v >> 8) end
-- The palettes of the hardware against data/game.bin in RAM: sprites, and Layer 2.
local function palettes(when)
  local pens
  for _, d in pairs(machine.palettes) do if d.entries > 0x700 then pens = d end end
  for _, p in ipairs { { "sprites", 0x600, 0x200, 11 * 16 }, { "layer 2", 0x400, 0, 256 } } do
    local data, bad = pinesy.ram_read(0x40000 + 54 * 0x2000 + p[3], 2 * p[4]), {}
    for i = 0, p[4] - 1 do
      local v = data:byte(2 * i + 1) << 1 | data:byte(2 * i + 2) & 1
      local c = pens:pen_color(p[2] + i)
      local got = (c >> 21 & 7) << 6 | (c >> 13 & 7) << 3 | (c >> 5 & 7)
      if got ~= v then bad[#bad + 1] = string.format("%d:%03o/%03o", i, got, v) end
    end
    say("%s: %s, %d colours differ %s", when, p[1], #bad, table.concat(bad, " ", 1, math.min(#bad, 12)))
  end
end
whole_hook = emu.add_machine_frame_notifier(function()
  local now = machine.time:as_double()
  if now < 27 then return end
  local s = peek("g", O "stage")
  if shot_at and now >= shot_at then shot_at = nil; machine.video:snapshot() end
  if peek("pass_done") ~= 0 then last_done = now end
  if s ~= stage then
    say("%.1f stage %d lives %d", now, s, peek("g", O "lives"))
    stage, warped, boss_at = s, false, nil
    entered = peekw("pictures")
    checked = false
    if s == 4 then shot_at = now + 4 end
  end
  if peekw("pictures") - entered < 60 then key("8", false) return end
  if not checked then checked = true; palettes("stage " .. s) end
  if s < 4 then
    if peek("g", O "dying") > 1 then poke("g", O "dying", 0); poke("g", O "pose", 0) end
    if not warped then
      warped = true
      local c = wide[s & 3] - 4
      put16(O "right", 0x70 + 4 * (c - 29)); put16(O "column", c); poke("g", O "scrolled", 0)
    end
    key("8", true)
    if peek("g", O "boss") & 128 ~= 0 then
      boss_at = boss_at or now
      if now > boss_at + 2 then
        for n = 0, 5 do poke("g", O "act" + n * (O "act2" - O "act"), 0x80) end
        poke("g", O "rest", 1)
      end
    end
  else
    key("8", false)
    if not one then one = true; poke("g", O "lives", 1) end
    local lives = peek("g", O "lives")
    if lives == 0 and not over_at then over_at = now; say("%.1f game over", now); shot_at = now + 1 end
    if over_at and now > over_at + 3 and not again then again = now; key("0", true) end
    if again and now > again + 0.4 then
      key("0", false)
      if s == 4 and now > again + 8 then say("no new game"); machine:exit() end
    end
  end
  if again and s == 0 then say("%.1f a new game has started", now); machine:exit() end
end)
