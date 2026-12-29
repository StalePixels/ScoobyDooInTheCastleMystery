-- Pictures for the release: at a place in a level, when at least SD_MIN ghosts are in the
-- window and the player shows one of the frames of SD_FRAMES. SD_LEVEL, SD_AT and SD_KEYS
-- are those of tour.lua. At most 6 pictures, half a second apart.
local k = N.keep
local G = N.at.g
k.tour = k.tour or assert(loadfile(os.getenv("SD_HERE") .. "/tour.lua"))
k.tour()
-- SD_GO: a real game goes on to this level, as after a rescue
local go = tonumber(os.getenv("SD_GO") or "")
if go and N.time > 20 and not k.gone then k.gone = true; N.w8(G + 2, go - 1); N.w8(G, 0xfe) end
if k.due then
    k.due = k.due - 1
    if k.due == 0 then N.machine.screens[":screen"]:snapshot(string.format("shot%d.png", k.count)); k.due = nil end
end
if N.time < 28 then return end
if N.r8(G + 1) < 5 then N.w8(G + 1, 5) end
if N.r8(G + 20) > 9 then N.w8(G + 20, 9) end            -- ghosts come more often,
if N.r8(G) == 0 then N.w8(G, 2) end                      -- and none of them hurts
local px, py, seen, a = N.r16(G + 13), N.r16(G + 11), 0, N.r8(G + 43)
for _ = 1, 8 do
    if a == 255 then break end
    local t = G + 44 + (9 + a) * 18
    if N.r8(t + 1) ~= 0 and N.r8(t + 17) ~= 0 and math.abs(N.r16(t + 5) - px) < 108 and N.r16(t + 3) - py < 90 and N.r16(t + 3) - py > -20 then seen = seen + 1 end
    a = N.r8(t)
end
local good = seen >= tonumber(os.getenv("SD_MIN") or "1") and (" " .. (os.getenv("SD_FRAMES") or "") .. " "):find(" " .. N.r8(G + 16) .. " ")
if good and N.r8(G) < 3 and (k.count or 0) < 6 and N.time > (k.next or 0) then
    k.count = (k.count or 0) + 1; k.next = N.time + 0.5
    k.due = 3                                            -- the picture of this pass shows a little later
    N.say(string.format("shot %d: %d ghosts, frame %d, time %.1f", k.count, seen, N.r8(G + 16), N.time))
end
