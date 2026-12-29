-- The start without the original and without a network: the program says what is wrong.
if N.time > 24 and not N.keep.done then
    N.keep.done = true
    N.say(string.format("menu %s, Layer 2 %02x", N.r8(N.at.ticks) == 0 and "not reached" or "REACHED", N.reg(0x69)))
end
