local machine = manager.machine
local cpu = machine.devices[":maincpu"]
local mem, iosp = cpu.spaces["program"], cpu.spaces["io"]
local function say(...) print("probe: " .. string.format(...)) end
-- A variable in main memory, by its name in C.
local function peek(name, at) return mem:read_u8((sym[name] & 0xFFFF) + (at or 0)) end
local function peekw(name, at) return peek(name, at) | peek(name, (at or 0) + 1) << 8 end
local function poke(name, at, v) mem:write_u8((sym[name] & 0xFFFF) + at, v) end
local function nextreg(n, to)
  local was = iosp:read_u8(0x243B)
  iosp:write_u8(0x243B, n)
  local v = iosp:read_u8(0x253B)
  if to then iosp:write_u8(0x253B, to) end
  iosp:write_u8(0x243B, was)
  return v
end
local fields = {}
for _, port in pairs(machine.ioport.ports) do
  for n, field in pairs(port.fields) do
    local first = n:match("^(%S+)")
    if first and not fields[first:lower()] then fields[first:lower()] = field end
  end
end
local function key(c, on)
  local f = fields[c]
  if not f then say("no key %s", c) return end
  if on then f:set_value(1) else f:clear_value() end
end
-- opt.keys: time:key:how long, with commas between them
local presses = {}
for t, k, n in (opt.keys or ""):gmatch("([%d.]+):(%w+):([%d.]+)") do presses[#presses + 1] = { tonumber(t), k, tonumber(n) } end
keys_hook = emu.add_machine_frame_notifier(function()
  local now = machine.time:as_double()
  for _, p in ipairs(presses) do
    if not p.on and not p.off and now >= p[1] then p.on = true; key(p[2], true)
    elseif p.on and now >= p[1] + p[3] then p.on = false; p.off = true; key(p[2], false) end
  end
  if opt.hz == "60" and not sixty and now > 11 then sixty = true; nextreg(5, nextreg(5) | 4) end
end)
