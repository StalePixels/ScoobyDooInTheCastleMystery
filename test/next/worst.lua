-- The busiest scene that the rules allow: 7 ghosts around a player who runs and climbs.
-- It says how many frames showed no new picture, and how late the slowest one was.
local k = N.keep
local G = N.at.g
if not k.set and N.time > 18 then k.set = true; N.w8(G + 3, 2) end
N.key("enter", N.time > 19 and N.time < 19.3)
if N.time > 22 then
    N.key((N.time // 3) % 2 == 0 and "x" or "z", true); N.key((N.time // 3) % 2 == 0 and "z" or "x", false)
    N.w8(G + 1, 6)
    N.w8(G + 20, 1)                                     -- a ghost from the side in every pass
    if N.r8(G) == 0 then N.w8(G, 2) end                 -- and none of them hurts
    k.p = k.p or N.r16(N.at.passes); k.t = k.t or N.time; k.l = k.l or N.r8(N.at.late)
    local n, a = 0, N.r8(G + 43)
    while a ~= 255 and n < 9 do n = n + 1; a = N.r8(G + 44 + (9 + a) * 18) end
    k.most = math.max(k.most or 0, n); k.sum = (k.sum or 0) + n; k.n = (k.n or 0) + 1
end
if N.time > 34 and not k.done then
    k.done = true
    N.say(string.format("%d ghosts at most, %.1f on average, %.2f passes in a second, %d late frames of %d", k.most, k.sum / k.n,
        (N.r16(N.at.passes) - k.p) / (N.time - k.t), N.r8(N.at.late) - k.l, k.n))
end
