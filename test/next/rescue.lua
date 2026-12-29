-- The player frees Velma, reads the page, and the game goes on to level 2.
local k = N.keep
local G = N.at.g
k.tour = k.tour or assert(loadfile(os.getenv("SD_HERE") .. "/tour.lua"))
k.tour()
local go = tonumber(os.getenv("SD_GO") or "")
if go and N.time > 20 and not k.gone then k.gone = true; N.w8(G + 2, go - 1); N.w8(G, 0xfe); N.say("go") end
if N.time < 15 then return end
local now = string.format("mode %02x level %d lives %d practice %d y %d x %d", N.r8(G), N.r8(G + 2), N.r8(G + 1), N.r8(G + 3), N.r16(G + 11), N.r16(G + 13))
local key = now:sub(1, 34)
if key ~= k.last and (k.count or 0) < 40 then k.last = key; k.count = (k.count or 0) + 1; N.say(string.format("%.2f %s score %02x%02x", N.time, now, N.r8(G + 7), N.r8(G + 8))) end
