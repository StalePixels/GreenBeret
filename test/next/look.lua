-- Snapshots at opt.at, with a line of the state for each.
local at, done = {}, 0
for t in (opt.at or "14"):gmatch("[%d.]+") do at[#at + 1] = tonumber(t) end
local passes = 0
pass_tap = mem:install_write_tap(sym["pass_done"] & 0xFFFF, sym["pass_done"] & 0xFFFF, "pass", function() passes = passes + 1 end)
look_hook = emu.add_machine_frame_notifier(function()
  local now = machine.time:as_double()
  if at[done + 1] and now >= at[done + 1] then
    done = done + 1
    machine.video:snapshot()
    say("%.1f pc %04x sp %04x frames %d pictures %d late %d passes %d", now, cpu.state["PC"].value, cpu.state["SP"].value, peek("frames"), peekw("pictures"), peekw("late"), passes)
  end
end)
