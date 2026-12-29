-- Runs in the Next, as a probe of pinesy-harness. It starts the game from the
-- title, gives it keys and changes by pass, and writes the state at the end of
-- each pass as test/rules/host.c does. next.py starts it.
--   BOY_MAP      the link map of the NEX
--   BOY_LOG      the file to write
--   BOY_KEYS     a file with one byte of KEY_* for each pass
--   BOY_POKES    "pass:name=value ..."
--   BOY_SNAPS    "pass pass+seconds title results scores ...": pictures to save
--   BOY_FRAMES   a file for the time of each picture
--   BOY_SPRITES  a file for the bytes of the sprites, with the state
--   BOY_SOUND    a file for the times of each change of the speaker
--   BOY_PROFILE  a file for the time of each call of the drawing
--   BOY_LAYER2   passes at which to save Layer 2
--   BOY_60       the video goes to 60 Hz before the program starts
local pinesy = ...
local m = manager.machine
local cpu = m.devices[":maincpu"]
local mem, ports = cpu.spaces["program"], cpu.spaces["io"]
local out = assert(io.open(os.getenv("BOY_LOG"), "wb"))
local f = assert(io.open(os.getenv("BOY_KEYS"), "rb"))
local keys = f:read("a")
f:close()
local at = {}
for l in io.lines(os.getenv("BOY_MAP")) do
    local n, a = l:match("^_(%w[%w_]*)%s+= %$(%x+)")
    if n then at[n] = tonumber(a, 16) end
end
local function get(n, o) return mem:read_u8((at[n] & 0xffff) + (o or 0)) end
local function put(n, v) mem:write_u8(at[n] & 0xffff, v) end
local function word(n, o) return get(n, o) | get(n, (o or 0) + 1) << 8 end

local pokes, snaps, layers, places = {}, {}, {}, {}
local names = { x = "rider_x", papers = "papers_left", house = "houses" }
for t, n, v in (os.getenv("BOY_POKES") or ""):gmatch("(%d+):(%w+)=(%d+)") do
    t = tonumber(t); pokes[t] = pokes[t] or {}
    table.insert(pokes[t], { names[n] or n, tonumber(v) })
end
for t in (os.getenv("BOY_SNAPS") or ""):gmatch("%S+") do
    local n, w = t:match("^(%w+)%+?([%d.]*)$")
    n = tonumber(n) or n; snaps[n] = snaps[n] or {}
    table.insert(snaps[n], tonumber(w) or 0)
end
for t in (os.getenv("BOY_LAYER2") or ""):gmatch("%d+") do layers[tonumber(t)] = true end

local waiting, stopped, started, pass = {}, false, false, 0
local function now() return m.time:as_double() end
local function snap_at(n)
    for _, w in ipairs(snaps[n] or {}) do table.insert(waiting, now() + w) end
    snaps[n] = nil
end
local function finish(why)
    if stopped then return end
    stopped = true
    out:close()
    print(string.format("harness: END %s passes %d shown %d missed %d%s", why, pass, word("shown"), word("missed"),
        get("sixty") == 1 and " at 60 Hz" or ""))
    m:exit()
end

local function state()
    local t = {}
    local function p8(n, o) t[#t + 1] = get(n, o) end
    local function p16(n, o) p8(n, o); p8(n, (o or 0) + 1) end
    p8 "rider_x" p8 "rider_y" p8 "rider_dx" p16 "rider_sprite" p16 "pedal"
    for _, n in ipairs { "jump", "speed", "speed_now", "fine", "crashed", "safe", "hit_tile", "paper_n", "papers_left",
        "throw_wait", "paper_turn", "papers_fly", "thing_n", "things_on" } do p8(n) end
    p16 "thing_plan"
    local pair = get "pair"
    p8 "pair" p8("pair", 5)
    for _, o in ipairs { 1, 2, 3, 4, 1 } do t[#t + 1] = pair ~= 0 and get("pair", o) or 0 end
    for _, n in ipairs { "lives", "day", "houses_gone", "training", "on_course", "course_wait", "course_edge", "day_over" } do p8(n) end
    p16 "map_at"
    for _, n in ipairs { "score", "bonus", "timer" } do for i = 0, 5 do p8(n, i) end end
    for i = 0, 19 do p8("houses", i) end
    for i = 0, 3 do for j = 0, 2 do t[#t + 1] = i < get "paper_n" and get("papers", 3 * i + j) or 0 end end
    for i = 0, 1 do
        local o = 9 * i
        local on = i < get "thing_n" and get("things", o + 2) ~= 0
        t[#t + 1] = i < get "thing_n" and get("things", o + 2) or 0
        for _, j in ipairs { 0, 1, 3, 4, 5, 6, 7, 8 } do t[#t + 1] = on and get("things", o + j) or 0 end
    end
    local s, a = 0, 0x40000 + 48 * 0x2000 + 0x8C80 - 0x4000
    local town = pinesy.ram_read(a, 0xBAE0 - 0x8C80)
    for i = 1, #town, 64 do
        local b = { town:byte(i, i + 63) }
        for j = 1, #b do s = (s * 31 + b[j]) & 0xffffffff end
    end
    for i = 0, 3 do t[#t + 1] = s >> 8 * i & 255 end
    return string.char(table.unpack(t))
end

-- The keys: 0 starts the game from the title. In the game the controls are the
-- joystick's, which the test sets.
local press0, space = false, false
port_tap = ports:install_read_tap(0x00fe, 0xfffe, "ports", function(a, v)
    if a & 0xff ~= 0xfe or stopped then return end
    v = v | 0x1f
    if press0 and a >> 8 == 0xef then v = v & 0xfe end
    if space and a >> 8 == 0x7f then v = v & 0xfe end
    return v
end)
stick_tap = ports:install_read_tap(0x001f, 0xff1f, "stick", function(a, v)
    if a & 0xff ~= 0x1f then return end
    -- the name of a new high score: fire for each letter
    if naming and now() > naming then return now() * 5 // 1 % 2 == 0 and 16 or 0 end
    return started and pass < #keys and keys:byte(pass + 1) or 0
end)

local pd = at.pass_done & 0xffff
done_tap = mem:install_read_tap(pd, pd, "pass_done", function()
    if stopped or not started or cpu.state["PC"].value ~= pd then return end
    out:write(state())
    out:write(string.pack("<d", now()))
    snap_at(pass)
    if layers[pass] then pinesy.layer2("pass" .. pass) end
    pass = pass + 1
    for _, p in ipairs(pokes[pass] or {}) do put(p[1], p[2]) end
    if pass == #keys then finish("keys") end
end)
local function on(name, fn)
    local a = at[name] & 0xffff
    _G["tap_" .. name] = mem:install_read_tap(a, a, name, function()
        if not stopped and now() > 7.5 and cpu.state["PC"].value == a then fn() end
    end)
end
on("title", function()
    if started then snap_at("again") return end
    print("harness: the title at " .. now())
    put("controls", 3)
    snap_at("title")
    title_at = now()
end)
on("screen_results", function() snap_at("results") end)
on("scores_new", function() snap_at("scores"); naming = started and now() + 2 or nil end)
on("crash_show", function() snap_at("crash") end)
on("ticker", function() snap_at("ticker") end)
on("scores_wait", function()
    if not started then return end
    if snaps.wait then snap_at("wait"); ends = now() + 1.5 else finish("scores") end
end)
on("tune", function() if title_at and not started then started = true end end)

frame_note = emu.add_machine_frame_notifier(function()
    if stopped then return end
    if title_at and not started and now() > title_at + tonumber(os.getenv("BOY_HOLD") or "0.3") then press0 = true end
    if started then press0 = false end
    if ends and now() > ends then finish("scores") return end
    for i, t in ipairs(waiting) do
        if now() >= t then
            m.video:snapshot()
            table.remove(waiting, i)
            break
        end
    end
end)

if os.getenv("BOY_FRAMES") then
    local fr = assert(io.open(os.getenv("BOY_FRAMES"), "w"))
    local a = at.shown & 0xffff
    shown_tap = mem:install_write_tap(a, a, "shown", function()
        fr:write(string.format("%d %.6f %d\n", pass, now(), word("missed")))
        fr:flush()
    end)
end
if os.getenv("BOY_PROFILE") then
    local pr = assert(io.open(os.getenv("BOY_PROFILE"), "w"))
    -- view_at has the number of the call (V_* of machine.h) as its first argument
    for _, n in ipairs { "view_at", "keys", "noise", "buzz" } do
        on(n, function()
            pr:write(string.format("%d %.6f %s %d\n", pass, now(), n, mem:read_u8(cpu.state["SP"].value + 2)))
            pr:flush()
        end)
    end
end
if os.getenv("BOY_SOUND") then
    local snd, level = assert(io.open(os.getenv("BOY_SOUND"), "w")), 0
    speaker_tap = ports:install_write_tap(0x00fe, 0xfffe, "speaker", function(a, v)
        if a & 1 == 0 and started and (v & 16) ~= level then
            level = v & 16
            snd:write(string.format("%d %.7f\n", pass, now()))
        end
    end)
end
if os.getenv("BOY_60") then
    local set = false
    hz_note = emu.add_machine_frame_notifier(function()
        if set or now() < 7.2 then return end
        set = true
        local was = ports:read_u8(0x243b)
        ports:write_u8(0x243b, 5)
        ports:write_u8(0x253b, ports:read_u8(0x253b) | 4)
        ports:write_u8(0x243b, was)
    end)
end
if os.getenv("BOY_SPRITES") then
    local s = assert(io.open(os.getenv("BOY_SPRITES"), "w"))
    local bytes, pats, slot = {}, {}, 0
    select_tap = ports:install_write_tap(0x303b, 0x303b, "select", function(a, v)
        if #bytes > 0 and started then s:write("S " .. pass .. " " .. table.concat(bytes, ",") .. "\n") end
        bytes = {}
        slot = v
    end)
    attribute_tap = ports:install_write_tap(0x0057, 0xff57, "attributes", function(a, v)
        if a & 0xff == 0x57 then bytes[#bytes + 1] = v end
    end)
    pattern_tap = ports:install_write_tap(0x005b, 0xff5b, "patterns", function(a, v)
        if a & 0xff ~= 0x5b then return end
        if not started then
            pats[slot] = pats[slot] or {}
            table.insert(pats[slot], v)
        end
    end)
    end_note = emu.add_machine_stop_notifier(function()
        for n, b in pairs(pats) do s:write("P " .. n .. " " .. table.concat(b, ",") .. "\n") end
        s:close()
    end)
end
