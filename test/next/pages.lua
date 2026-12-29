-- For pages.py: a game that ends with a high score, the name of the player, new keys,
-- and a game with them, in which nothing hurts. SAY gives what pages.py checks.
local k = N.keep
local G = N.at.g
local step = {
    { 18, "enter" }, { 22, function() for i, v in ipairs { 0, 0, 3, 0x12, 0x50 } do N.w8(G + 3 + i, v) end end }, { 23, "y" },
    { 28, "s" }, { 29, "a" }, { 30, "m" }, { 31, "enter" },
    { 35, "k" }, { 38, "a" }, { 39, "s" }, { 40, "q" }, { 41, "z" }, { 42, "space" },
    { 46, function()
        local io, old = N.cpu.spaces["io"], N.reg(0x53)
        io:write_u8(0x243b, 0x53); io:write_u8(0x253b, 44)
        N.say("TABLE " .. N.mem:read_range(0x7bb2, 0x7bb2 + 17, 8):gsub(".", function(c) return string.format("%02x", c:byte()) end))
        io:write_u8(0x243b, 0x53); io:write_u8(0x253b, old)
        N.say("KEYS " .. N.mem:read_range(N.at.key_rows, N.at.key_rows + 4, 8):gsub(".", function(c) return string.format("%02x", c:byte()) end)
            .. N.mem:read_range(N.at.key_bits, N.at.key_bits + 4, 8):gsub(".", function(c) return string.format("%02x", c:byte()) end))
    end },
    { 47, "enter" }, { 48.2, function() k.safe = true end }, { 50, function() k.x = N.r16(G + 13); k.lives = N.r8(G + 1) end }, { 50.1, "s", 1 }, { 51.5, function() N.say("MOVED " .. (N.r16(G + 13) - k.x)); N.say(string.format("STATE mode %02x frame %d lives %d, %d before", N.r8(G), N.r8(G + 16), N.r8(G + 1), k.lives)) end },
}
k.n = k.n or 1
if k.safe and N.r8(G) == 0 then N.w8(G, 2) end
local s = step[k.n]
if k.up and N.time > k.up[2] then N.key(k.up[1], false); k.up = nil end
if s and N.time > s[1] then
    k.n = k.n + 1
    if type(s[2]) == "string" then N.key(s[2], true); k.up = { s[2], N.time + (s[3] or 0.2) } else s[2]() end
end
if not s and not k.up then N.say("END"); k.up = { "a", 1e9 } end
