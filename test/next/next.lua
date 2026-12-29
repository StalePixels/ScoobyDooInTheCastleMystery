-- The probe of pinesy-harness for next.py. It runs the code of SD_CODE in every frame
-- of the video, with these:
--   N.at[name]           the address of a variable of the program, from the link map
--   N.r8 N.r16 N.w8 N.w16   memory as the CPU sees it
--   N.ram(page, offset, n)  bytes of a page of RAM, as a string
--   N.reg(n)             a NextReg
--   N.say(text)          a line for the test
--   N.key(name, on)      a key goes down or up: "a", "enter", "space", "caps", "symbol"
--   N.time               emulated seconds
--   N.keep               a table that stays from frame to frame
local pinesy = ...
local m = manager.machine
local cpu = m.devices[":maincpu"]
local mem = cpu.spaces["program"]
N = { at = {}, keep = {}, time = 0, machine = m, cpu = cpu, mem = mem }
for l in io.lines(os.getenv("SD_MAP")) do
    local n, a = l:match("^_([%w_]+)%s+= %$(%x+) ;")
    if n then N.at[n] = tonumber(a, 16) & 0xffff end
end
N.r8 = function(a) return mem:read_u8(a) end
N.w8 = function(a, v) mem:write_u8(a, v) end
N.r16 = function(a) return mem:read_u16(a) end
N.w16 = function(a, v) mem:write_u16(a, v) end
N.ram = function(p, o, n) return pinesy.ram_read(0x40000 + p * 0x2000 + o, n) end
N.reg = function(n)
    local io = cpu.spaces["io"]
    local old = io:read_u8(0x243b)
    io:write_u8(0x243b, n)
    local v = io:read_u8(0x253b)
    io:write_u8(0x243b, old)
    return v
end
N.say = function(...) print("sd: " .. table.concat({ ... }, " ")) end
local rows = { caps = { 0xfe, 1 }, z = { 0xfe, 2 }, x = { 0xfe, 4 }, c = { 0xfe, 8 }, v = { 0xfe, 16 }, a = { 0xfd, 1 }, s = { 0xfd, 2 }, d = { 0xfd, 4 },
    k = { 0xbf, 4 }, j = { 0xbf, 8 }, y = { 0xdf, 16 }, u = { 0xdf, 8 }, r = { 0xfb, 8 }, ["1"] = { 0xf7, 1 }, ["2"] = { 0xf7, 2 }, ["3"] = { 0xf7, 4 }, ["4"] = { 0xf7, 8 }, ["5"] = { 0xf7, 16 },
    q = { 0xfb, 1 }, o = { 0xdf, 2 }, p = { 0xdf, 1 }, enter = { 0xbf, 1 }, space = { 0x7f, 1 }, symbol = { 0x7f, 2 }, m = { 0x7f, 4 }, n = { 0x7f, 8 }, b = { 0x7f, 16 },
    ["0"] = { 0xef, 1 }, ["9"] = { 0xef, 2 }, ["8"] = { 0xef, 4 }, ["7"] = { 0xef, 8 }, ["6"] = { 0xef, 16 } }
local down = {}
N.key = function(k, on) down[k] = on and rows[k] or nil end
KEYTAP = cpu.spaces["io"]:install_read_tap(0x0000, 0xffff, "keys", function(a, v)
    if a & 0xff ~= 0xfe then return end
    -- a half row is read when its bit of the high byte is 0
    for _, k in pairs(down) do if (a >> 8) & (~k[1] & 0xff) == 0 then v = v & ~k[2] end end
    return v
end)
local code = assert(loadfile(os.getenv("SD_CODE")))
FRAMES = emu.add_machine_frame_notifier(function()
    N.time = m.time:as_double()
    if N.time < 8 then return end
    local ok, err = pcall(code)
    if not ok and not N.failed then N.failed = true; N.say("ERROR " .. tostring(err)) end
end)
