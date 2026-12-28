-- The changes of the speaker in play: for each pass its sound bytes, and the first and last change and the most common
-- half wave of each frame.
local last, frame_n, hist = nil, 0, {}
local first, prev, count, level = nil, nil, 0, 0
sound_tap = iosp:install_write_tap(0, 0xFFFF, "speaker", function(a, v)
  if a & 0xFF ~= 0xFE then return end
  local now = machine.time:as_double()
  if v & 16 ~= level then
    level = v & 16
    if prev then local d = math.floor((now - prev) * 3.5e6 / 8 + 0.5) * 8; hist[d] = (hist[d] or 0) + 1 end
    first = first or now; prev = now; count = count + 1
  end
end)
sound_hook = emu.add_machine_frame_notifier(function()
  local now = machine.time:as_double()
  if now < tonumber(opt.from or "26") or now > tonumber(opt.to or "40") then first, prev, count, hist = nil, nil, 0, {} return end
  if count > 1 then
    local best, n = 0, 0
    for d, c in pairs(hist) do if c > n then best, n = d, c end end
    say("%.2f slots %02x %02x sound %d changes %d for %.2f ms, half wave %d (%d)", now, peek("slot", 0), peek("slot", 1), peek("g", tonumber(opt.at_sound or "0")), count, (prev - first) * 1000, best, n)
  end
  first, prev, count, hist = nil, nil, 0, {}
end)
