local f = assert(io.open(assert(arg[1]), "rb"))
local src = f:read("a"):gsub("\r\n", "\n")
f:close()
local function fragment(first, last, env, tail)
	local i = assert(src:find(first, 1, true), first)
	local j = assert(src:find(last, i + #first, true), last)
	return assert(load(src:sub(i, j - 1) .. (tail or ""), "stats", "t", setmetatable(env, {__index = _G})))()
end
local failed = {}
local function check(name, fn)
	local ok, err = pcall(fn)
	if not ok then failed[#failed + 1] = name .. ": " .. tostring(err) end
end
local function noop() end
local function yes() return true end

local function fnv(s)
	local h = 2166136261
	for i = 1, #s do h = ((h ~ s:byte(i)) * 16777619) & 0xffffffff end
	return h
end
assert(src:find("function shared.hash32(", 1, true), "shared.hash32 missing")
local sh = {}
fragment("function shared.hash32(", "return shared\nend", {shared = sh})
local hash32 = sh.hash32
check("hash32 vector", function()
	assert(string.format("%08x", hash32("hello")) == "4f9f2cab")
	assert(string.format("%08x", hash32("")) == "811c9dc5")
	local s = ("carnival pilot "):rep(70001)
	assert(hash32(s) == fnv(s))
	local t0 = os.clock()
	hash32(("x"):rep(3300000))
	assert(os.clock() - t0 < 0.5, "hash32 too slow")
end)

local function copy(v)
	if type(v) ~= "table" then return v end
	local t = {}
	for k, x in pairs(v) do t[k] = copy(x) end
	return t
end
local function canon(_, v)
	if type(v) == "string" then return string.format("%q", v) end
	if type(v) ~= "table" then return tostring(v) end
	local keys, out = {}, {}
	for k in pairs(v) do keys[#keys + 1] = k end
	table.sort(keys, function(a, b) return tostring(a) < tostring(b) end)
	for _, k in ipairs(keys) do out[#out + 1] = tostring(k) .. ":" .. canon(nil, v[k]) end
	return "{" .. table.concat(out, ",") .. "}"
end
local gui_json = {
	decode = function(_, s)
		local lua = s:gsub("%[", "{"):gsub("%]", "}"):gsub('("[^"]*")%s*:', "[%1]=")
		return assert(load("return " .. lua, "json", "t", {}))()
	end,
	encode = canon,
}

local P = "Miscellaneous/Other/Dark Carnival/"
local gui, label, logged = "", "", {}
local cfg_env = {
	cfg_label = {Get = function() return label end},
	cfg_logged = {}, cfg_parts = {},
	Engine = {GetCheatDirectory = function() return "C:\\umbrella\\" end},
	io = {open = function(path) assert(path:find("gui.json", 1, true)) return {read = function() return gui end, close = yes} end},
	json = gui_json, shared = {hash32 = hash32}, menu = {main = "Main", service = "Run History", pick = "Telegram & Party"},
	Log = {Write = function(s) logged[#logged + 1] = s end},
}
fragment("local CYR = {", "function shared.hash32(", cfg_env)
local cfg_print = fragment("local CFG_PRIVATE = {", 'local status = group:Find("Run summary")', cfg_env, "\nreturn cfg_print")
local function pretty(list)
	local out = {}
	for i, kv in ipairs(list) do out[i] = '    "' .. kv[1] .. '": ' .. kv[2] end
	return "{\n" .. table.concat(out, ",\n") .. "\n}"
end
local function single(list)
	local out = {}
	for i, kv in ipairs(list) do out[i] = '"' .. kv[1] .. '":' .. kv[2]:gsub("%s+", "") end
	return "{" .. table.concat(out, ",") .. "}"
end
local A = {P .. "Main/A", "true"}
local B = {P .. "Main/B", "true"}
local C = {P .. "Main/Color", "[\n        1,\n        0.5\n    ]"}
local M = {P .. "Main/Multi", '{\n        "x": true,\n        "y": false\n    }'}
local M2 = {P .. "Main/Multi", '{"y": false, "x": true}'}
local O = {"Changer/Other/Thing", "1"}
local TG = {P .. "Telegram & Party/TG Key", '"123:SECRET"'}
local TGN = {P .. "Telegram & Party/Chat", "424242"}
local NAME = {P .. "Run History/Config Name", '"mine"'}
local TXT = {P .. "Main/Some Text", '"free text"'}
local function id_of(text, keep)
	gui = text
	if not keep then cfg_env.cfg_cache = nil end
	return cfg_print().id
end
check("config id ignores order and formatting", function()
	local base = id_of(pretty({A, B, C, M, O}))
	assert(base:match("^%x%x%x%x%x%x%x%x$"), "pretty " .. base)
	assert(id_of(pretty({O, M, C, B, A})) == base, "reordered")
	assert(id_of(single({B, M2, A, O, C})) == base, "single line")
	assert(id_of(pretty({A, B, C, M, O, TG, TGN, NAME, TXT})) == base, "private keys leak into id")
	assert(id_of(pretty({A, {B[1], "false"}, C, M, O})) ~= base, "value change must change id")
end)
check("config fingerprint is read at run start", function()
	local a = id_of(pretty({A, B}))
	local b = id_of(pretty({A, {B[1], "false"}}), true)
	assert(a ~= b, "cached fingerprint leaked into next run")
end)
check("config log keeps private values out", function()
	logged = {}
	id_of(pretty({A, {P .. "Main/Late", "7"}, TG, TGN, NAME, TXT}))
	local all = table.concat(logged, "\n")
	assert(all:find("Late", 1, true), "config not logged")
	assert(not all:find("SECRET", 1, true) and not all:find("424242", 1, true) and not all:find("free text", 1, true), all)
end)
check("config log carries every setting in short form", function()
	logged = {}
	local list, many = {A, {P .. "Main/Multi", '{"x": true, "y": false, "z": false}'}, {P .. "Main/Auto-Buy/Build exclusions axe", '{"Blink": false}'},
		{P .. "Main/Auto-Buy/Build targets axe", '{"Blink": true, "Eul": false, "Dagon": false}'}}, {}
	for i = 1, 400 do many[i] = '"Long item name ' .. i .. '": ' .. tostring(i % 3 > 0) end
	list[#list + 1] = {P .. "Main/Big", "{" .. table.concat(many, ", ") .. "}"}
	list[#list + 1] = {P .. "Main/Big2", list[#list][2]}
	list[#list + 1] = {P .. "Main/Zeta", "5"}
	local id = id_of(pretty(list))
	local all = table.concat(logged, "\n")
	assert(all:find('Multi=+["x"]', 1, true) and all:find('Build targets axe=+["Blink"]', 1, true), all:sub(1, 300))
	assert(not all:find("Build exclusions axe", 1, true) and all:find('Big=-["Long item name 102"', 1, true))
	assert(all:find("Zeta=5", 1, true), "last setting was cut off")
	for _, line in ipairs(logged) do assert(line:find("config " .. id, 1, true) and #line < 5200, #line) end
	id_of(pretty(list), true)
	assert(#logged >= 2 and #logged % 2 == 0, "the next run must log its config again")
end)
check("config label is cut on characters", function()
	label = "  a" .. ("Ж"):rep(45) .. "  "
	gui, cfg_env.cfg_cache = pretty({A}), nil
	local name = cfg_print().name
	assert(utf8.len(name) == 40, "broken or wrong length label " .. #name)
	label, cfg_env.cfg_cache = "ok\x98name", nil
	assert(cfg_print().name == "okname")
	label = ""
end)

local store, files = {}, {}
local json = {
	encode = function(_, t) store[#store + 1] = copy(t) return "J" .. #store end,
	decode = function(_, s) return copy(store[tonumber(s:sub(2))]) end,
}
local function open(path, mode)
	if mode:find("r") and files[path] == nil then return nil end
	if mode:find("w") or files[path] == nil then files[path] = "" end
	return {
		read = function() return files[path] end,
		write = function(_, ...) files[path] = files[path] .. table.concat({...}) return true end,
		close = yes,
	}
end
local clock, state, hero, engine, panel, late, done, reported = 0, 6, {}, nil, nil, nil, nil, nil
local E = {
	history = {}, ckpt = "ckpt", file = "runs", json = json, io = {open = open},
	enabled = {Get = yes}, rotate = noop, refresh = noop, Log = {Write = noop},
	clear_checkpoint = function() files.ckpt = "" end,
	shared = {report_note = noop, enqueue_report = function(rec) reported = rec end},
	os = {clock = function() return clock end, time = os.time},
	Engine = {IsInGame = yes, GetLevelNameShort = function() return "camp" end},
	GameRules = {GetGameState = function() return state end, GetGameEndTime = function() return 100 end},
	Enum = {GameState = {DOTA_GAMERULES_STATE_GAME_IN_PROGRESS = 5, DOTA_GAMERULES_STATE_POST_GAME = 6}},
	Heroes = {GetLocal = function() return hero end},
	Entities = {Contains = function(e) return e ~= nil end},
	Entity = {IsAlive = yes},
	engine_outcome = function() return engine end,
	post_result = function(is_late) if is_late then return late end return panel end,
}
E.finish = function(reason)
	local r = E.current
	E.current, E.deadline, E.loss_source, E.post_seen = nil, nil, nil, nil
	if r.result == "active" then r.result = reason end
	done = r
end
E.checkpoint = fragment("local function checkpoint()", "local function clear_checkpoint()", E, "\nreturn checkpoint")
local recover = fragment("local function recover()", "local function restore()", E, "\nreturn recover")
fragment("local function resolve(result, src)", "\nlocal function loadout(hero)", E)
fragment("function history.OnGameEnd()", "function history.OnPreReload()", E)
local function start(run)
	E.current, E.deadline, E.next_result, E.loss_source, E.post_seen = run, nil, nil, nil, nil
	files, done, reported, clock, state, hero = {}, nil, nil, 0, 6, {}
end
local function game_end()
	E.history.OnGameEnd()
	return files.ckpt
end
local function expire()
	clock = clock + 31
	E.history.OnFrame()
	return done
end
local function crash(saved)
	E.current, E.deadline, E.loss_source, E.post_seen, reported = nil, nil, nil, nil, nil
	files = {ckpt = saved}
	recover()
	return reported
end

check("missing hero after the match is not a death", function()
	start({result = "active", deaths = {}, team = 2})
	hero, engine, panel, late = nil, nil, nil, nil
	E.history.OnFrame()
	assert(E.current.post_dead == nil, "missing hero recorded as dead")
	game_end()
	local r = expire()
	assert(r and r.result == "unknown", "missing hero counted as " .. tostring(r and r.result))
end)
check("same events give the same outcome with and without a restart", function()
	start({result = "active", deaths = {}, team = 2, final_kill = true})
	engine, panel, late = nil, "loss", nil
	E.history.OnFrame()
	local saved = game_end()
	local live = expire()
	local back = crash(saved)
	assert(live.result == "loss", "live " .. tostring(live.result))
	assert(back and back.result == "loss", "restart " .. tostring(back and back.result))
	assert(live.reason == "panel" and back.reason == "panel", "reasons " .. tostring(live.reason) .. " " .. tostring(back.reason))
end)
check("late panel loss survives a restart", function()
	start({result = "active", deaths = {}, team = 2})
	engine, panel, late = nil, nil, "loss"
	E.history.OnFrame()
	game_end()
	clock = clock + 1
	E.history.OnFrame()
	local saved = files.ckpt
	local live = expire()
	local back = crash(saved)
	assert(live.result == "loss", "live " .. tostring(live.result))
	assert(back and back.result == "loss", "restart " .. tostring(back and back.result))
end)
check("final boss kill still wins after a restart", function()
	start({result = "active", deaths = {}, team = 2, final_kill = true})
	engine, panel, late = nil, nil, nil
	E.history.OnFrame()
	local saved = game_end()
	local live = expire()
	local back = crash(saved)
	assert(live.result == "win" and back and back.result == "win")
end)

local U = {MIN_SIZE = 500000, PART = 262144, PART_TRIES = 5, NAME = "carnival_pilot.lua", DC_VERSION = "1.5.2",
	shared = {hash32 = hash32}, Log = {Write = noop}, os = {clock = function() return 0 end}}
U.num = fragment("local function num(v)", "local function script_path()", U, "\nreturn num")
U.verdict = fragment("local function verdict(", "local install", U, "\nreturn verdict")
U.by_parts, U.pull = fragment("local function by_parts(", "install = function()", U, "\nreturn by_parts, pull")
local install = fragment("install = function()", "local g = PAGES.group(", U, "\nreturn install")
local function body_of(v, mid)
	return '\r\nlocal DC_VERSION = "' .. v .. '"\r\n' .. ("x = 1\r\n"):rep(40000) .. mid .. ("y = 2\r\n"):rep(40000) .. "return suite"
end
local good, served, outcome = body_of("1.5.3", "z = 3\r\n"), nil, nil
local sum = string.format("%08x", hash32(good))
U.get = function(_, file, cb)
	local body = served[file:match("^[^?]+")]
	local from, len = file:match("from=(%d+)&len=(%d+)")
	if from and type(body) == "function" then body = body(tonumber(from)) end
	if from and body then body = body:sub(from + 1, from + len) end
	cb(body)
end
U.fail = function(want, why) outcome = "fail " .. why end
U.write = function(want, path, body) outcome = body == good and "write good" or "write bad" end
U.script_path = function() return "C:\\s\\carnival_pilot.lua" end
local function update(manifest, full, part)
	U.st, outcome = {latest = "1.5.3", tries = {}}, nil
	served = {["manifest.txt"] = manifest, [U.NAME] = full}
	if part then U.get = (function(get) return function(o, file, cb)
		if file:find("from=", 1, true) then served[U.NAME] = part end
		return get(o, file, cb)
	end end)(U.get) end
	install()
	return outcome
end
local corrupt = good:sub(1, 400000) .. "q" .. good:sub(400002)
check("verdict needs size and content hash", function()
	assert(U.verdict(good, "1.5.3", #good, sum) == nil)
	assert(U.verdict(corrupt, "1.5.3", #good, sum) == "err_file", "middle corruption accepted")
	assert(U.verdict(good:sub(1, -2), "1.5.3", #good, sum) == "err_file")
	assert(U.verdict(body_of("1.5.1", "z = 3\r\n"), "1.5.3", #good, sum) == "stale")
end)
check("full download with valid manifest installs", function()
	assert(update("1.5.3 " .. #good .. " " .. sum .. "\n", good) == "write good", outcome)
end)
check("middle corruption is never installed", function()
	local r = update("1.5.3 " .. #good .. " " .. sum .. "\n", corrupt)
	assert(r and r:find("^fail err_file"), "corrupted full download: " .. tostring(r))
end)
check("version change between parts is detected", function()
	local newer = body_of("1.5.4", "w = 4\r\n")
	assert(#newer == #good)
	local parts = 0
	local function changing(from) parts = parts + 1 return from == 0 and good or newer end
	local r = update("1.5.3 " .. #good .. " " .. sum .. "\n", corrupt, changing)
	assert(parts >= 2 and r and r:find("^fail err_file"), "mixed parts: " .. tostring(r))
end)
check("manifest without hash is refused", function()
	local r = update("1.5.3 " .. #good .. "\n", good)
	assert(r and r:find("^fail"), "installed without hash: " .. tostring(r))
	r = update(nil, good)
	assert(r and r:find("^fail"), "installed without manifest: " .. tostring(r))
end)

check("versions with a fourth number are ordered and not rolled back", function()
	local order = {"1.4.15", "1.5.0", "1.5.2", "1.5.2.1", "1.5.2.10", "1.5.3", "1.10.0", "2.0.0"}
	for i = 2, #order do assert(U.num(order[i]) > U.num(order[i - 1]), order[i] .. " is not newer than " .. order[i - 1]) end
	assert(U.num("1.5.2.1-local3") == U.num("1.5.2.1") and U.num("junk") == 0)
	local first = 'local v = body and body:match("^%s*('
	local latest = fragment(first, "\n\t\tif not v then", {body = "1.5.2.1\n"}, "\nreturn v")
	assert(latest == "1.5.2.1", "latest.txt: " .. tostring(latest))
	assert(fragment(first, "\n\t\tif not v then", {body = "1.5.3\n"}, "\nreturn v") == "1.5.3")
	assert(fragment(first, "\n\t\tif not v then", {body = "<html>1.5.3</html>"}, "\nreturn v") == nil)
	local own = U.DC_VERSION
	U.DC_VERSION = "1.5.2.1"
	U.st, outcome = {latest = "1.5.2", tries = {}}, nil
	served = {["manifest.txt"] = "1.5.2 " .. #good .. " " .. sum .. "\n", [U.NAME] = good}
	install()
	assert(outcome == nil, "older server build replaced the newer one: " .. tostring(outcome))
	assert(update("1.5.3 " .. #good .. " " .. sum .. "\n", good) == "write good", "next release is not offered")
	U.DC_VERSION = own
end)

assert(#failed == 0, "\n" .. table.concat(failed, "\n"))
print("r153 stats, outcomes and update integrity OK")
