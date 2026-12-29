-- For lockstep.py: the program on the Next gets the keys and random numbers of a log of
-- the original, and says its state before each pass. At some passes it also writes
-- Layer 2, the level and the sprites to files.
local k = N.keep
local G = N.at.g
local r8, r16 = N.r8, N.r16
local function hex(a, n) local t = {}; for i = 0, n - 1 do t[#t + 1] = string.format("%02x", r8(a + i)) end; return table.concat(t) end
-- places in rules_t and thing_t, without padding, as z88dk has them
local THING = 18
local FIGURES, GHOSTS = G + 44, G + 44 + 9 * THING

local function things(head, all, ghost)
    local t, n = {}, r8(head)
    while n ~= 255 and #t < 12 do
        local a = all + n * THING
        local s = string.format("%x,%x,%x", r8(a + 1), r16(a + 3), r16(a + 5))
        if ghost then s = s .. string.format(",%x,%x,%x,%x,%x", r8(a + 16), r16(a + 11), r8(a + 7), r8(a + 8), r8(a + 10)) end
        t[#t + 1] = s; n = r8(a)
    end
    return table.concat(t, ";")
end
local function state()
    return table.concat({ hex(G, 2) .. hex(G + 4, 5), string.format("%x", r16(G + 11)), string.format("%x", r16(G + 13)), hex(G + 15, 3), hex(G + 18, 2),
        hex(G + 2, 1), hex(G + 20, 1), hex(G + 21, 1), hex(G + 22, 20), "F" .. things(G + 42, FIGURES), "G" .. things(G + 43, GHOSTS, true) }, " ")
end
local function dump(name)
    local f = assert(io.open(os.getenv("SD_OUT") .. "/" .. name, "wb"))
    f:write(N.ram(18, 0, 10 * 8192), string.char(N.reg(0x16), N.reg(0x71), N.reg(0x17)), N.mem:read_range(N.at.sprites, N.at.sprites + 239, 8))
    f:close()
end

if not k.log then
    k.log, k.keys, k.rand, k.pass = {}, {}, {}, 0
    for l in io.lines(os.getenv("SD_LOG")) do
        local c, v = l:match("^(%a) (%d+)$")
        if c == "K" then k.keys[#k.keys + 1] = tonumber(v) elseif c == "V" then k.rand[#k.rand + 1] = tonumber(v) end
    end
    k.kn, k.vn = 0, 0
end
if not k.patched and N.time > 20 and r8(N.at.key_rows) == 0xFE then
    k.patched = true
    N.w8(G + 3, tonumber(os.getenv("SD_LEVEL")))        -- practice
    for n, at in ipairs { N.at.rules_random, N.at.controls_read } do
        for i, v in ipairs { 0x3A, 0xEF + n, 0x5A, 0x6F, 0xC9 } do N.w8(at + i - 1, v) end
    end
    N.w8(0x5AF1, 0)
    TAP1 = N.mem:install_read_tap(0x5AF0, 0x5AF0, "random", function()
        k.vn = k.vn + 1
        if not k.rand[k.vn] then N.say("END"); N.machine:exit(); return 0 end
        return k.rand[k.vn]
    end)
    TAP2 = N.mem:install_write_tap(G + 10, G + 10, "keys", function()
        if not k.going then k.going = true; k.kn = 1; return k.keys[1] end
        if r8(G) ~= 1 then k.kn = k.kn + 1 end              -- the original reads no keys when a life is lost
        if r8(G) ~= 0x28 then
            k.pass = k.pass + 1
            N.say("P " .. state())
            if k.pass % 40 == 1 and k.pass < 330 then dump("dump" .. k.pass) end
        end
        if not k.keys[k.kn] then N.say("END"); N.machine:exit(); return 0 end
        return k.keys[k.kn]
    end)
end
local t0 = 26
N.key("enter", N.time > t0 and N.time < t0 + 0.4)
if k.going and (r8(G) >= 0xFE) and not k.over then k.over = true; N.say("LATE " .. r8(N.at.late)); N.say("END"); N.machine:exit() end
if k.going and k.pass > 0 and k.pass == tonumber(os.getenv("SD_STOP") or "-1") then N.say("LATE " .. r8(N.at.late)); N.machine:exit() end
