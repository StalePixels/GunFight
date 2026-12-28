-- A probe of run.py: starts a game with S, then gives the program the keys of GF_KEYS,
-- one line for each turn, and writes the state at each turn to GF_OUT. GF_LEVEL is the
-- first level, and GF_SCORE the points that both start with. GF_TITLE is how many seconds
-- it stays at the title. After the last turn it types the letters of the NAME line, and
-- writes the hall of fame.
local out = assert(io.open(os.getenv("GF_OUT"), "w"))
local m = manager.machine
local cpu = m.devices[":maincpu"]
local mem = cpu.spaces["program"]
local at = {}
for l in io.lines(os.getenv("GF_MAP")) do
    local n, a = l:match("^_([%w_]+)%s+= %$(%x+) ;")
    if n then at[n] = tonumber(a, 16) end
end
local turns, names = {}, {}
for l in io.lines(os.getenv("GF_KEYS")) do
    if l:sub(1, 5) == "NAME " then for c in l:sub(6):gmatch(".") do names[#names + 1] = c end
    else turns[#turns + 1] = l end
end
local rows = { [0] = {"CAPS","Z","X","C","V"}, {"A","S","D","F","G"}, {"Q","W","E","R","T"},
    {"1","2","3","4","5"}, {"0","9","8","7","6"}, {"P","O","I","U","Y"}, {"ENTER","L","K","J","H"},
    {" ","SYM","M","N","B"} }
local bits = { [0] = 0, 0, 0, 0, 0, 0, 0, 0 }
local function up() for r = 0, 7 do bits[r] = 0 end end
local function down(k)
    for r = 0, 7 do for b = 0, 4 do if rows[r][b + 1] == k then bits[r] = bits[r] | 1 << b end end end
end
local function hex(s) return (s:gsub(".", function(c) return string.format("%02x", c:byte()) end)) end
local function word(a) return mem:read_u16(a) end
local on, turn = false, 0
local start = tonumber(os.getenv("GF_LEVEL") or "1")
local score = tonumber(os.getenv("GF_SCORE") or "0")
P = {}
local function begin()
    P.port = cpu.spaces["io"]:install_read_tap(0, 0xffff, "keys", function(a)
        if a & 0xff == 0xfe then
            local v = 255
            for r = 0, 7 do if a & (0x100 << r) == 0 then v = v & ~bits[r] end end
            return v
        end
    end)
    P.turn = mem:install_write_tap(at.turn_starts, at.turn_starts, "turn", function(_, v)
        if v == 1 then P.new = true end
    end)
end
-- The first time that the program wants a letter after the last turn, a name is asked.
local asked, typed, held = 0, 0, 0
P.let_go = emu.add_machine_frame_notifier(function()
    if held > 0 then
        held = held - 1
        if held == 0 then up() end
    end
end)
P.letter = mem:install_read_tap(at.key_char, at.key_char, "letter", function()
    if not on or turn < #turns or #names == 0 then return end
    asked = asked + 1
    if asked == 1 then up() end                 -- the key of the last shot
    local k = asked % 8
    if k == 1 then
        if typed == #names then
            if asked < typed * 8 + 40 then return end
            for n = 0, 4 do
                out:write("BEST ", hex(mem:read_range(at.best_name + 21 * n, at.best_name + 21 * n + 19, 8)), " ", word(at.best_score + 2 * n), "\n")
            end
            out:write("PASS\n")
            out:close()
            on = false
            m:exit()
        end
    elseif k == 4 and typed < #names then
        typed = typed + 1
        down(names[typed])
        held = 4
    end
end)
local t0
P.go = emu.add_machine_frame_notifier(function()
    local t = m.time:as_double()
    if not on then
        if t < 8 or mem:read_u8(at.ticks) == mem:read_u8(at.last_tick or at.ticks) and t < 14 then return end
        on = true
        t0 = t
        begin()
        mem:write_u8(at.start_level, start - 1)
        return
    end
    if t < t0 + tonumber(os.getenv("GF_TITLE") or "2") then return end
    if turn == 0 and not P.new then up(); down("S") return end
end)
-- keys_read is called once for each step, before the rules run.
P.keys = mem:install_read_tap(at.keys_read, at.keys_read, "ask", function()
    if not on or not P.new then return end
    P.new = false
    turn = turn + 1
    if turn == 1 and score > 0 then
        mem:write_u16(at.man + 2, score)
        mem:write_u16(at.man + 6, score)
    end
    local c, a, t = hex(mem:read_range(at.cell, at.cell + 767, 8)), hex(mem:read_range(at.attr, at.attr + 767, 8)), {}
    for i = 1, 1536, 2 do t[#t + 1] = c:sub(i, i + 1) .. a:sub(i, i + 1) end
    out:write(string.format("STATE %d %d %s %d %d %d %d %d T %.4f F %d %d\n", turn, word(at.seed), table.concat(t), mem:read_u8(at.level),
        mem:read_u8(at.man), mem:read_u8(at.man + 4), word(at.man + 2), word(at.man + 6), m.time:as_double(), word(at.frames_shown), word(at.frames_gone)))
    up()
    local k = turns[turn]
    if not k and #names == 0 then
        out:write("PASS\n")
        out:close()
        m:exit()
        on = false
        return
    end
    if k and k ~= "-" then for w in k:gmatch("%S+") do down(w) end end
end)
