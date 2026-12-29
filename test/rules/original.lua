-- Runs the original in a 48K Spectrum in MAME, from its memory after the load, and
-- writes its state at each pass. test/rules/run.py starts it.
--   SD_IMAGE  the memory from 0x5C00    SD_LOG   the file to write
--   SD_LEVEL  the practice level        SD_SEED, SD_PASSES
--   SD_CHEAT  every so many passes: all lives, and the player to another place ("W")
--   SD_REAL   the game keeps its own pace, and each line has the time
-- The lines: "K" the keys of a pass, "V" a random number, "P" the state after a pass.
-- The game has no menu here, and gets its keys and random numbers from this script.
local out = assert(io.open(os.getenv("SD_LOG"), "w"))
local m = manager.machine
local cpu = m.devices[":maincpu"]
local mem = cpu.spaces["program"]
local f = assert(io.open(os.getenv("SD_IMAGE"), "rb")); local image = f:read("a"); f:close()
local LEVEL, PASSES = tonumber(os.getenv("SD_LEVEL")), tonumber(os.getenv("SD_PASSES"))
local seed, real = tonumber(os.getenv("SD_SEED")), os.getenv("SD_REAL")
local CHEAT = tonumber(os.getenv("SD_CHEAT") or "")
local function rnd(n) seed = (seed * 1103515245 + 12345) & 0x7fffffff; return (seed >> 12) % n end
local function put(a, ...) for i, v in ipairs { ... } do mem:write_u8(a + i - 1, v) end end
local r8, r16 = function(a) return mem:read_u8(a) end, function(a) return mem:read_u16(a) end
local function hex(a, n) local t = {}; for i = 0, n - 1 do t[#t + 1] = string.format("%02x", r8(a + i)) end; return table.concat(t) end

local pass, stopped = 0, false
local function finish(why)
    if stopped then return end
    stopped = true; out:write(why, "\n"); out:close(); m:exit()
end

-- A player that walks, leaps, climbs and fights at random, and goes on in one way for a while.
local plans = { { 1, 60 }, { 2, 60 }, { 9, 40 }, { 10, 40 }, { 9, 40 }, { 10, 40 }, { 8, 14 }, { 4, 14 }, { 16, 8 }, { 17, 6 }, { 18, 6 }, { 0, 4 }, { 24, 3 }, { 12, 3 }, { 31, 4 } }
local plan, left = 0, 0
local function wish()
    if left == 0 then local p = plans[1 + rnd(#plans)]; plan = p[1]; left = 1 + rnd(p[2]) end
    left = left - 1
    -- at stairs or a gap, go up or down most of the time
    if rnd(6) == 0 then return plan | (rnd(2) == 0 and 8 or 4) end
    if rnd(8) == 0 then return 16 | plan & 3 end
    return plan
end

local function things(head, ghost)
    local t, n = {}, r16(head)
    while n ~= 0 and #t < 12 do
        local s = string.format("%x,%x,%x", r8(n + 2), r16(n + 5), r16(n + 7))
        if ghost then s = s .. string.format(",%x,%x,%x,%x,%x", r8(n + 16), r16(n + 12), r8(n + 9), r8(n + 10), r8(n + 11)) end
        t[#t + 1] = s; n = r16(n)
    end
    return table.concat(t, ";")
end

local function state()
    pass = pass + 1
    out:write("P ", real and string.format("%.6f ", m.time:as_double()) or "", table.concat({ hex(0x61b8, 7), hex(0x61bf, 1), string.format("%x", r16(0x61f8)), string.format("%x", r16(0x61fa)), hex(0x61fc, 3),
        hex(0x61ff, 2), hex(0x61e8, 1), hex(0x6cc0, 1), hex(0x75b0, 1), hex(0x6cab, 20), "F" .. things(0x61db), "G" .. things(0x61df, true) }, " "), "\n")
    if not real then mem:write_u8(0x61bf, 0) end
    if CHEAT and pass % CHEAT == 0 and r8(0x61b8) == 0 and (r16(0x61f8) & 63) == 8 then
        local rows, floors = r16(0x61ea), r8(0x61f6)
        local n, x = rnd(floors), (0x28 + rnd(0x78)) * 8
        if rnd(5) == 0 then                                 -- beside the scientist
            for k = 0, floors - 1 do
                local a = r16(rows + 8 * k)
                for i = 0, 60 do
                    if r8(a + 2 * i) == 0xff then break end
                    if r8(a + 2 * i + 1) == 0x7c then n, x = k, (r8(a + 2 * i) + 1 + (rnd(2) == 0 and 6 or 3)) * 8 end
                end
            end
        end
        put(0x61b9, 6 - rnd(3)); put(0x61f8, (n * 64 + 8) & 255, (n * 64 + 8) >> 8); put(0x61fa, x & 255, x >> 8)
        out:write(string.format("W %d %d %d\n", r8(0x61b9), n * 64 + 8, x))
    end
    if pass >= PASSES then finish("DONE") end
end

local function start()
    for i = 1, #image do mem:write_u8(0x5c00 + i - 1, image:byte(i)) end
    -- in place of the menu: the next level after a rescue
    put(0x6f3b, 0xcd, 0x10, 0x5b)
    put(0x5b10, 0x3a, 0xb8, 0x61, 0xfe, 0xfe, 0x20, 0x05, 0x21, 0xe8, 0x61, 0x34, 0xc9, 0x3e, 0xff, 0x32, 0xb8, 0x61, 0xc9)
    put(0x860d, 0x3a, 0x00, 0x5b, 0); put(0x75b6, 0x3a, 0x01, 0x5b, 0); put(0x7605, 0x3a, 0x02, 0x5b, 0, 0, 0)
    if not real then put(0x6f55, 0) end
    put(0x61e9, LEVEL)
    local function random(a, n) return mem:install_read_tap(a, a, "random" .. a, function() local v = rnd(n); if not stopped then out:write("V ", v, "\n") end; return v end) end
    t1, t2, t3 = random(0x5b00, 8), random(0x5b01, 16), random(0x5b02, 8)
    t4 = mem:install_write_tap(0x61d3, 0x61d3, "keys", function() local v = wish(); if not stopped then out:write("K ", v, "\n") end; return v end)
    t5 = mem:install_write_tap(0x61c2, 0x61c2, "pass", function()
        if not stopped and cpu.state["CURPC"].value > 0x6f50 then state() end
    end)
    t6 = mem:install_write_tap(0x61b8, 0x61b8, "mode", function(_, v) if v == 0xff and pass > 0 and not stopped then finish("OVER") end end)
    cpu.state["SP"].value = 0xfde8; cpu.state["IY"].value = 0x5c3a; cpu.state["PC"].value = 0x61a8
end

local frames, seen, since = 0, 0, 0
notify = emu.add_machine_frame_notifier(function()
    frames = frames + 1
    if frames == 100 then start() end
    if pass ~= seen then seen, since = pass, frames end
    if frames > 100 and frames - math.max(since, 100) > 300 then finish("STOPPED " .. string.format("%04x", cpu.state["PC"].value)) end
end)
