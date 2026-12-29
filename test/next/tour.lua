-- A look at a place: SD_LEVEL is the practice level, SD_AT "x,y" where the player starts.
-- SD_GO is the level of that place, when it is not SD_LEVEL. SD_KEYS "key:from:to ..." in seconds.
local k = N.keep
if not k.set and N.time > 18 then
    k.set = true
    local level = tonumber(os.getenv("SD_LEVEL"))
    N.w8(N.at.g + 3, level)
    local x, y = (os.getenv("SD_AT") or ""):match("(%d+),(%d+)")
    if x then
        x, y = tonumber(x), tonumber(y)
        -- through MMU3, as the program does it
        local io, old = N.cpu.spaces["io"], N.reg(0x53)
        local function map(page) io:write_u8(0x243b, 0x53); io:write_u8(0x253b, page) end
        map(44)
        local at = 0x6290 + 14 * (math.max(tonumber(os.getenv("SD_GO") or "") or level, 1) - 1) + 2
        N.say("was " .. N.r16(at) .. " " .. N.r16(at + 2))
        N.w16(at, y); N.w16(at + 2, x)
        map(old)
    end
end
for key, a, b in (os.getenv("SD_KEYS") or "enter:22:22.4"):gmatch("(%w+):([%d.]+):([%d.]+)") do
    if N.time > tonumber(a) and N.time < tonumber(b) then N.key(key, true) elseif N.time < tonumber(b) + 0.1 and N.time > tonumber(b) then N.key(key, false) end
end
