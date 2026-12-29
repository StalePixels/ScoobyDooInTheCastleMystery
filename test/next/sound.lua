-- For sound.py: asks for each of the nine sounds in the menu, and says how long the
-- speaker was on in each fiftieth of a second, in T-states, and how often it changed.
local k = N.keep
if N.time < 20 then return end
k.n, k.wait = k.n or 0, (k.wait or 1) - 1
if k.wait > 0 then return end
if not k.tap then
    k.level, k.lines, k.sum, k.turns, k.last = {}, 0, 0, 0, 0
    k.tap = N.mem:install_write_tap(N.at.wave, N.at.wave + 1023, "wave", function(_, v)
        if k.n == 0 then return end
        local on = (v - 64) * 2
        k.sum = k.sum + on
        k.lines = k.lines + 1
        if k.lines == 312 then
            k.level[#k.level + 1] = k.sum
            k.lines, k.sum = 0, 0
        end
    end)
end
if k.n > 0 then N.say("S " .. k.n .. " " .. table.concat(k.level, " ")) end
k.n = k.n + 1
if k.n > 9 then N.say("END"); N.machine:exit(); return end
k.level, k.lines, k.sum = {}, 0, 0
N.w8(N.at.asked, k.n)
k.wait = 60
