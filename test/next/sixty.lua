-- The game at 60 Hz: ten passes in a second, as at 50 Hz, and no late frame.
local k = N.keep
local io = N.cpu.spaces["io"]
if not k.set then
    k.set = true
    local v = N.reg(0x05)
    io:write_u8(0x243b, 0x05); io:write_u8(0x253b, v | 4)
end
N.key("enter", N.time > 18 and N.time < 18.3)
if N.time > 23 and not k.p then k.p = N.r16(N.at.passes); k.t = N.time end
if N.time > 31 and not k.done then
    k.done = true
    N.say(string.format("steps %d, %.2f passes in a second, %d late, %.1f Hz", N.r8(N.at.steps), (N.r16(N.at.passes) - k.p) / (N.time - k.t), N.r8(N.at.late), 1 / N.machine.screens[":screen"].frame_period))
end
