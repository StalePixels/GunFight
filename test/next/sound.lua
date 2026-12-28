-- A probe of run.py: starts a game, player one shoots once, and every sample that the
-- program makes goes to GF_OUT, one line for each sound with the time of its first.
local out = assert(io.open(os.getenv("GF_OUT"), "w"))
local m = manager.machine
local cpu = m.devices[":maincpu"]
local mem = cpu.spaces["program"]
local at = {}
for l in io.lines(os.getenv("GF_MAP")) do
    local n, a = l:match("^([%w_]+)%s+= %$(%x+) ;")
    if n then at[n] = tonumber(a, 16) & 0xffff end
end
local rows = { S = { 1, 2 }, Z = { 0, 2 } }
local key
P = {}
local list, last, sounds = {}, 0, 0
local function flush()
    if #list > 0 then
        out:write("SOUND ", table.concat(list, " "), "\n")
        sounds = sounds + 1
        list = {}
    end
end
P.play = mem:install_read_tap(at._sound_play, at._sound_play, "play", function() flush() end)
P.wave = mem:install_write_tap(at.sound_c__wave, at.sound_c__wave + 1023, "wave", function(_, v) if m.time:as_double() > 12.5 then list[#list + 1] = v end end)
P.port = cpu.spaces["io"]:install_read_tap(0, 0xffff, "keys", function(a)
    if a & 0xff == 0xfe and key and a & (0x100 << rows[key][1]) == 0 then return 0xff & ~rows[key][2] end
end)
P.go = emu.add_machine_frame_notifier(function()
    local t = m.time:as_double()
    key = sounds == 0 and #list == 0 and t > 13 and "S" or sounds >= 2 and "Z" or (sounds == 1 and "Z") or nil
    if sounds >= 4 or t > 28 then
        flush()
        out:write("PASS\n")
        out:close()
        m:exit()
        P.go = nil
        sounds = -100
    end
end)
