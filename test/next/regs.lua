-- At opt.at: the video registers, the start of the tilemap and its tiles, and the palettes.
regs_hook = emu.add_machine_frame_notifier(function()
  if regs_done or machine.time:as_double() < tonumber(opt.at) then return end
  regs_done = true
  local t = {}
  for _, r in ipairs { 0x12, 0x14, 0x15, 0x16, 0x2F, 0x30, 0x43, 0x4A, 0x4B, 0x4C, 0x61, 0x62, 0x68, 0x69, 0x6B, 0x6C, 0x6E, 0x6F, 0x70, 0x71, 0x52, 0x53 } do
    t[#t + 1] = string.format("%02x=%02x", r, nextreg(r))
  end
  say("%s", table.concat(t, " "))
  local function row(a, n) local s = {} for i = 0, n - 1 do s[#s + 1] = string.format("%02x", mem:read_u8(a + i)) end return table.concat(s) end
  say("map row 0  %s", row(0x4000, 40))
  say("map row 12 %s", row(0x4000 + 12 * 80, 40))
  say("map row 20 %s", row(0x4000 + 20 * 80, 40))
  say("tile 0   %s", row(0x4A00, 32))
  say("tile 160 %s", row(0x4A00 + 160 * 32, 32))
  say("tile 200 %s", row(0x4A00 + 200 * 32, 32))
  for _, d in pairs(machine.palettes) do
    for first = 0x000, 0x7FF, 0x100 do
      local s = {}
      for i = 0, 15 do s[#s + 1] = string.format("%06x", d:pen_color(first + i) & 0xffffff) end
      say("pens %03x %s", first, table.concat(s, " "))
    end
  end
end)
