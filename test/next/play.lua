-- Lockstep: logs the keys, the random numbers and the state of the rules after each pass, for test/next/play.py.
-- opt.stage starts at another stage, with 200 lives. opt.passes is how many to log.
local n, log, last, want = 0, io.open(out .. "play.log", "w"), -1, tonumber(opt.passes or "1500")
local seed, held, k = tonumber(opt.seed or "1"), 0, 0
local function rnd(m) seed = (seed * 1103515245 + 12345) & 0x7fffffff; return (seed >> 12) % m end
local size = tonumber(opt.size)
local names = { [0] = "8", "5", "6", "7", "0", "m" }             -- right, left, down, up, stab, shoot
local function keys(v) for b = 0, 5 do key(names[b], v >> b & 1 == 1) end end
-- The rules write g.keys once in each pass, after the program has made its random numbers.
local at = (sym["g"] & 0xFFFF)
local function state()
  local t = {}
  for i = 0, size - 1 do t[#t + 1] = string.format("%02x", mem:read_u8(at + i)) end
  return table.concat(t)
end
play_hook = emu.add_machine_frame_notifier(function()
  local now = machine.time:as_double()
  if now < 27 then return end
  if opt.stage and not stage_set and now > 27 then stage_set = true
    poke("g", tonumber(opt.at_stage), tonumber(opt.stage)); poke("g", tonumber(opt.at_lives), 200) end
  if held == 0 then
    held = 10 + rnd(60)
    local r = rnd(100)
    k = r < 55 and 1 or r < 62 and 2 or r < 75 and 9 or r < 85 and 8 or r < 90 and 0x21 or 0
    if rnd(3) == 0 then k = k | 0x10 end
  end
  held = held - 1
  keys(k)
end)
pass_tap = mem:install_write_tap(sym["pass_done"] & 0xFFFF, sym["pass_done"] & 0xFFFF, "pass", function(_, v)
  if n >= want or machine.time:as_double() < 27 then return end
  n = n + 1
  log:write(string.format("%02x%02x%02x %02x %02x %s\n", peek("noise", 0), peek("noise", 1), peek("noise", 2), peek("pass_keys"), v, state()))
  if n == want then log:close(); say("logged %d passes, pictures %d late %d", n, peekw("pictures"), peekw("late")); machine:exit() end
end)
