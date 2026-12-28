-- Plays the original on a 48K Spectrum (Issue 2) in MAME, with the keys of GF_KEYS,
-- and writes the time of each BASIC line and the screen at each turn to GF_LOG.
-- original.py starts it.
local out = assert(io.open(os.getenv("GF_LOG"), "w"))
local turns, names = {}, {}
for l in io.lines(os.getenv("GF_KEYS")) do
    if l:sub(1, 5) == "NAME " then
        for c in l:sub(6):gmatch(".") do names[#names + 1] = c end
    else turns[#turns + 1] = l end
end
local every = os.getenv("GF_LINES")
local score = tonumber(os.getenv("GF_SCORE") or "0")
local start = tonumber(os.getenv("GF_LEVEL") or "1")
local m = manager.machine
local cpu = m.devices[":maincpu"]
local mem = cpu.spaces["program"]
local rows = { [0] = {"CAPS","Z","X","C","V"}, {"A","S","D","F","G"}, {"Q","W","E","R","T"},
    {"1","2","3","4","5"}, {"0","9","8","7","6"}, {"P","O","I","U","Y"}, {"ENTER","L","K","J","H"},
    {" ","SYM","M","N","B"} }
local keys = {}
for r = 0, 7 do
    for b = 0, 4 do keys[rows[r][b + 1]] = m.ioport.ports[":LINE" .. r]:field(1 << b) end
end
local held = {}
-- A key that the game sees at once: the fields of MAME change once a frame only. With
-- no key down, a port reads 255, as on an Issue 2 machine, which the game expects.
local running, bits = false, { [0] = 0, 0, 0, 0, 0, 0, 0, 0 }
local function down(k)
    if not running then keys[k]:set_value(1) end
    for r = 0, 7 do for b = 0, 4 do if rows[r][b + 1] == k then bits[r] = bits[r] | 1 << b end end end
    held[#held + 1] = k
end
local function up()
    for r = 0, 7 do bits[r] = 0 end
    for _, k in ipairs(held) do keys[k]:clear_value() end
    held = {}
end
local function wait(n) for _ = 1, n do coroutine.yield() end end
local function hex(a, n)
    local s = mem:read_range(a, a + n - 1, 8)
    return (s:gsub(".", function(c) return string.format("%02x", c:byte()) end))
end
local function now() return math.floor(m.time.seconds * 3500000 + m.time.attoseconds / 1e18 * 3500000 + 0.5) end
local function dump(tag)
    out:write("SCR ", tag, " ", now(), " ", mem:read_u16(23670), " ", hex(0x4000, 0x1b00), "\n")
end
local turn, name_at, title = 0, 1, 0
local finished
local shown = {}
local last = 0
-- The high byte of PPC is written after the low one, at the start of each line.
tap = mem:install_write_tap(0x5c46, 0x5c46, "ppc", function(a, v)
    local line = v << 8 | mem:read_u8(0x5c45)
    if not running then
        if line ~= 1000 then return end
        running = true
        for _, c in pairs(m.cassettes) do c:stop() end
    end
    if every then out:write("L ", now(), " ", line, "\n") end
    if line == 2003 or line == 4003 then
        up()
        turn = turn + 1
        dump(line .. " " .. turn)
        local k = turns[turn]
        if not k then finished = true
        elseif k ~= "-" then for w in k:gmatch("%S+") do down(w) end end
    elseif line == 7000 then
        up()
        if start > 1 then                       -- the variable l, and the random numbers after a hit
            for i = mem:read_u16(23627), mem:read_u16(23641) do
                if mem:read_u8(i) == 0x6c and mem:read_u8(i + 1) == 0 and mem:read_u8(i + 2) == 0 and mem:read_u8(i + 3) == 0
                    and mem:read_u8(i + 4) == 0 and mem:read_u8(i + 5) == 0 then
                    mem:write_u8(i + 3, start - 1)
                    mem:write_u16(23670, 250)
                    start = 0
                    break
                end
            end
            if start > 1 then out:write("ERR no variable l\n") end
            for i = mem:read_u16(23627), mem:read_u16(23641) do      -- the array h
                if score > 0 and mem:read_u32(i) == 0x01000d88 and mem:read_u16(i + 4) == 2 then
                    for k = 0, 5, 5 do
                        mem:write_u8(i + 6 + k, 0)
                        mem:write_u8(i + 7 + k, 0)
                        mem:write_u16(i + 8 + k, score)
                    end
                    break
                end
            end
        end
    elseif line == 1505 or line == 8005 or line == 8535 or line == 8530 then dump(line .. " " .. turn)
    elseif line == 1050 then up()
    elseif line == 1005 then
        title = title + 1
        if turn > 0 then finished = true end
    elseif line == 8540 and last ~= 8540 then
        up()
        if name_at <= #names then down(names[name_at]); name_at = name_at + 1 end
    elseif line == 8545 then up() end
    if line == 1020 then
        if not shown[title] then shown[title] = true; dump(line .. " " .. turn) end
        if title == 2 and turn == 0 then down("S") end
    end
    last = line
end)
port = cpu.spaces["io"]:install_read_tap(0, 0xffff, "keys", function(a)
    if running and a & 1 == 0 then
        local v = 255
        for r = 0, 7 do if a & (0x100 << r) == 0 then v = v & ~bits[r] end end
        return v
    end
end)
local co = coroutine.create(function()
    wait(150)
    down("J"); wait(8); up(); wait(8)
    for _ = 1, 2 do down("SYM"); down("P"); wait(8); up(); wait(8) end
    down("ENTER"); wait(8); up()
    for _, c in pairs(m.cassettes) do c:play() end
    while not finished do
        wait(1)
        if now() > 3500000 * 7000 then out:write("LONG\n") break end
        if running and mem:read_u8(0x5c3a) ~= 0xff then
            out:write("REPORT ", mem:read_u8(0x5c3a), " ", last, "\n")
            dump("report")
            break
        end
    end
    out:write("DONE\n")
    out:close()
    m:exit()
end)
sub = emu.add_machine_frame_notifier(function()
    if coroutine.status(co) == "dead" then return end
    local ok, e = coroutine.resume(co)
    if not ok then out:write("ERR ", tostring(e), "\n"); out:close(); m:exit() end
end)
