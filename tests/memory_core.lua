local f = assert(io.open(assert(arg[1]), "rb"))
local src = f:read("a"):gsub("\r\n", "\n")
f:close()
local failed = {}
local function check(name, fn)
	local ok, err = pcall(fn)
	if not ok then failed[#failed + 1] = name .. ": " .. tostring(err) end
end
local function noop() end
local function yes() return true end

local function module_src(name)
	local head = '__modules[#__modules + 1] = {"' .. name .. '", '
	local i = assert(src:find(head, 1, true), name)
	local j = assert(src:find("\nend)()}", i, true), name)
	return "return " .. src:sub(i + #head, j + 6)
end

local function encode(v)
	if type(v) == "table" then
		if next(v) == nil or v[1] ~= nil then
			local out = {}
			for i, x in ipairs(v) do out[i] = encode(x) end
			return "[" .. table.concat(out, ",") .. "]"
		end
		local keys, out = {}, {}
		for k in pairs(v) do keys[#keys + 1] = k end
		table.sort(keys)
		for _, k in ipairs(keys) do out[#out + 1] = encode(tostring(k)) .. ":" .. encode(v[k]) end
		return "{" .. table.concat(out, ",") .. "}"
	elseif type(v) == "string" then
		return '"' .. v:gsub('[%c"\\]', function(c) return string.format("\\u%04x", c:byte()) end) .. '"'
	elseif v == nil then
		return "null"
	end
	return tostring(v)
end
local function decode(s)
	local pos = 1
	local value
	local function ws() pos = s:find("[^ \t\r\n]", pos) or #s + 1 end
	function value()
		ws()
		local c = s:sub(pos, pos)
		if c == "{" then
			local t = {}
			pos = pos + 1
			ws()
			if s:sub(pos, pos) == "}" then pos = pos + 1 return t end
			repeat
				local k = value()
				ws()
				assert(s:sub(pos, pos) == ":", "json colon at " .. pos)
				pos = pos + 1
				t[k] = value()
				ws()
				c = s:sub(pos, pos)
				pos = pos + 1
			until c ~= ","
			assert(c == "}", "json object at " .. pos)
			return t
		elseif c == "[" then
			local t = {}
			pos = pos + 1
			ws()
			if s:sub(pos, pos) == "]" then pos = pos + 1 return t end
			repeat
				t[#t + 1] = value()
				ws()
				c = s:sub(pos, pos)
				pos = pos + 1
			until c ~= ","
			assert(c == "]", "json array at " .. pos)
			return t
		elseif c == '"' then
			local out = {}
			pos = pos + 1
			while true do
				local ch = s:sub(pos, pos)
				assert(ch ~= "", "json string")
				if ch == '"' then pos = pos + 1 break end
				if ch == "\\" then
					local e = s:sub(pos + 1, pos + 1)
					if e == "u" then
						out[#out + 1] = utf8.char(tonumber(s:sub(pos + 2, pos + 5), 16))
						pos = pos + 6
					else
						out[#out + 1] = ({n = "\n", r = "\r", t = "\t", b = "\b", f = "\f"})[e] or e
						pos = pos + 2
					end
				else
					out[#out + 1] = ch
					pos = pos + 1
				end
			end
			return table.concat(out)
		end
		local word = s:match("^[%w%.%+%-]+", pos)
		assert(word, "json value at " .. pos)
		pos = pos + #word
		if word == "true" then return true elseif word == "false" then return false elseif word == "null" then return nil end
		return assert(math.tointeger(tonumber(word)) or tonumber(word), word)
	end
	return value()
end
local function eq(got, want, what)
	if got ~= want then error((what or "value") .. ": got " .. tostring(got) .. ", want " .. tostring(want), 2) end
end
local function widget(v)
	local w = {v = v}
	function w:Get() return self.v end
	function w:Set(x) self.v = x end
	w.ForceLocalization, w.ToolTip, w.SetCallback = noop, noop, noop
	return w
end
local DIR = "C:\\cheat"
local RUNS, CKPT = DIR .. "\\dc_pilot_runs.jsonl", DIR .. "\\dc_pilot_runs_current.json"
local AXE = "npc_dota_hero_axe"
local GS = {DOTA_GAMERULES_STATE_GAME_IN_PROGRESS = 5, DOTA_GAMERULES_STATE_POST_GAME = 6}

local function boot(w)
	w = w or {}
	w.cfg, w.files = w.cfg or {imported = "1"}, w.files or {}
	w.clk, w.gt, w.unix, w.mid, w.ingame, w.alive, w.foes = w.clk or 0, w.gt or 0, w.unix or 1000, w.mid or 51, w.ingame == true, true, 0
	w.hero_name, w.state, w.decoded, w.opened, w.requests, w.outcome = w.hero_name or AXE, GS.DOTA_GAMERULES_STATE_GAME_IN_PROGRESS, 0, 0, {}, ""
	local hero = {}
	local shared = {run = {on = true, encounter = "combat_9_sven_automaton", task = "fight", objectives = {}, jr_gold = function() return 0 end}}
	local stats = {difficulty = "5", _diff_from_hud = true, _diff_mid = tostring(w.mid)}
	w.shared, w.stats = shared, stats
	local widgets = {}
	local function named(_, name, d) widgets[name] = widgets[name] or widget(d) return widgets[name] end
	w.widgets = widgets
	local group = {Find = noop, ForceLocalization = noop, Switch = named, Input = named, Label = named, Button = named}
	local codec = {encode = function(_, v) return encode(v) end, decode = function(_, s)
		w.decoded = w.decoded + 1
		return decode(s)
	end}
	local modules = {["assets.dc_menu"] = {main = "Main", service = "Service", group = function() return group end, brief = function() end},
		["assets.dc_shared"] = shared, ["assets.dc_stats"] = stats, ["assets.JSON"] = codec}
	local function open(path, mode)
		w.opened = w.opened + 1
		if w.io_error then error("disk") end
		if mode:find("r") and w.files[path] == nil then return nil, path .. ": No such file or directory", 2 end
		if mode:find("w") or w.files[path] == nil then w.files[path] = "" end
		local pos = 0
		return {
			seek = function(_, whence, off) pos = whence == "end" and #w.files[path] or off or 0 return pos end,
			read = function(_, how)
				local s = w.files[path]:sub(pos + 1)
				if how == "L" then s = s:match("^[^\n]*\n") or s if s == "" then return nil end end
				pos = pos + #s
				return s
			end,
			write = function(self, ...) w.files[path] = w.files[path] .. table.concat({...}) return self end,
			close = yes,
		}
	end
	local env = setmetatable({
		DC_VERSION = "1.0.0", __modules = {},
		__require = function(name) return assert(modules[name], name) end, __tipwrap = function(s) return s end,
		Config = {ReadString = function(section, name, d) assert(section == "dc_pilot_memory") return w.cfg[name] or d end,
			WriteString = function(section, name, v) assert(section == "dc_pilot_memory" and type(v) == "string") w.cfg[name] = v end},
		io = {open = open}, os = {clock = function() return w.clk end, time = function() return w.unix end, date = os.date},
		Log = {Write = noop}, Menu = {Find = noop},
		HTTP = {Request = function(_, _, opts, cb) w.requests[#w.requests + 1] = {body = opts.data, cb = cb} return true end},
		Engine = {GetCheatDirectory = function() return DIR .. "\\" end, IsInGame = function() return w.ingame end, GetLevelNameShort = function() return "camp" end},
		GameRules = {GetGameTime = function() return w.gt end, GetMatchID = function() return w.mid end, GetGameState = function() return w.state end,
			GetGameEndTime = function() return 0 end, GetLobbyObjectJson = function() return w.outcome end},
		Enum = {GameState = GS, TeamType = {TEAM_ENEMY = 3}},
		Heroes = {GetLocal = function() return hero end, GetAll = function() return {hero} end},
		Entities = {Contains = function(e) return e ~= nil end, GetAll = function() return {} end},
		Entity = {IsAlive = function(e) return e ~= hero or w.alive end, GetTeamNum = function() return 2 end, GetAbsOrigin = function() return {} end,
			GetHealth = function() return 1000 end, GetClassName = function() return "" end, IsNPC = yes, IsAbility = yes},
		NPC = {GetUnitName = function() return w.hero_name end, GetItemByIndex = noop, IsIllusion = function() return false end},
		NPCs = {InRadius = function() local t = {} for i = 1, w.foes do t[i] = {} end return t end},
		Ability = {GetName = function() return "item_x" end}, Panorama = {GetPanelByName = noop},
	}, {__index = _G, __newindex = function(_, k) error("new global " .. tostring(k)) end})
	local function module(name) return assert(load(module_src(name), name, "t", env))() end
	w.memory = module("run_memory")
	eq(shared.run_memory, w.memory, "published module")
	eq(shared.memory_level, w.memory.level, "published level")
	if w.on then w.memory.enabled = function() return w.on end end
	if w.with_history then
		w.report = module("bugreport")
		w.history = module("run_history")
	end
	return w.memory, w
end
local function reboot(w, on) return boot({cfg = w.cfg, files = w.files, on = on, with_history = w.with_history, clk = w.clk, gt = w.gt, unix = w.unix, mid = w.mid, ingame = w.ingame}) end
local function import(m, w, limit)
	local n = 0
	while not m.ready() do
		n = n + 1
		assert(n <= (limit or 500), "import never ends")
		w.clk = w.clk + 0.2
		m.OnFrame()
	end
	return n
end
local function row(id, crowd, exit, boss, extra)
	local deaths = {}
	for context, n in pairs({crowd = crowd or 0, exit = exit or 0, boss = boss or 0}) do
		for _ = 1, n do deaths[#deaths + 1] = {context = context, task = "fight"} end
	end
	local r = {hero = AXE, difficulty = "5", match_id = id and tostring(id) or nil, started = 5000 + (id or 0) * 4000, first = 60, last = 1260,
		max_round = 9, boss_met = true, result = "loss", deaths = deaths}
	for k, v in pairs(extra or {}) do r[k] = v end
	return r
end
local function levels(m, hero, d)
	local p = m.profile(hero or AXE, d or 5)
	return p and p.levels.crowd .. p.levels.exit .. p.levels.boss or "none"
end
local function journal(first, last, make)
	local out = {}
	for i = first, last do out[#out + 1] = encode((make or row)(i, 1)) .. "\n" end
	return table.concat(out)
end

check("one long run raises, one death keeps, a clean run lowers", function()
	local m = boot()
	m.note_run(row(1, 2, 1, 0)) eq(levels(m), "100")
	m.note_run(row(2, 5, 2, 2)) eq(levels(m), "211", "raises by one only")
	m.note_run(row(3, 1, 1, 1)) eq(levels(m), "211", "one death")
	m.note_run(row(4, 2, 2, 2)) eq(levels(m), "322")
	m.note_run(row(5, 2, 2, 2)) eq(levels(m), "333", "upper bound")
	for i = 6, 10 do m.note_run(row(i)) end
	eq(levels(m), "000", "lower bound")
	local p = m.profile("axe", "5")
	eq(p.losses, 10) eq(p.wins, 0) eq(#p.runs, 8, "kept runs") eq(p.runs[1].id, "3") eq(p.best_round, 9)
	eq(p.deaths, 27) eq(p.causes.crowd, 12) eq(m.totals().runs, 10)
end)

check("runs without the situation teach nothing", function()
	local m = boot()
	m.note_run(row(1, 2, 2, 2)) eq(levels(m), "111")
	m.note_run(row(2, 3, 3, 0, {max_round = 2})) eq(levels(m), "111", "abandoned at round 2")
	m.note_run(row(3, 0, 0, 0, {max_round = 1})) eq(levels(m), "111", "abandoned at round 1")
	m.note_run(row(4, 1, 1, 0, {boss_met = false})) eq(levels(m), "111", "no boss met")
	for i, result in ipairs({"reload", "crash", "unknown", "active"}) do m.note_run(row(10 + i, 5, 5, 5, {result = result})) end
	eq(levels(m), "111", "no result") eq(m.totals().runs, 4)
	m.note_run(row(20, 1, 1, 0, {boss_met = true})) eq(levels(m), "110", "boss met and survived")
	local old = row(21, 1, 1, 0, {max_round = 3})
	old.boss_met = nil
	m.note_run(row(22, 1, 1, 2)) eq(levels(m), "111")
	m.note_run(old) eq(levels(m), "111", "old row before the first boss")
	for i, bad in ipairs({false, 5, {}, {result = "win"}, row(40, 2, 2, 2, {hero = "x;y"}), row(41, 2, 2, 2, {difficulty = "abc"}), row(42, 2, 2, 2, {deaths = 3})}) do
		local ok = pcall(m.note_run, bad)
		assert(ok, "bad record " .. i)
	end
	eq(m.totals().runs, 7)
end)

check("deaths under player control and in minigames do not teach", function()
	local m = boot()
	local r = row(1)
	r.deaths = {{context = "crowd", task = "paused"}, {context = "crowd", task = "dodge_manual"}, {context = "crowd", task = "fight"},
		{context = "minigame", minigame = true}, {context = "exit", minigame = true}, {context = "exit", task = "backstage"}, {context = "exit", task = "backstage"}}
	m.note_run(r)
	eq(levels(m), "010")
	eq(m.profile(AXE, 5).deaths, 5, "total deaths") eq(m.profile(AXE, 5).causes.crowd, 1)
end)

check("old minigame deaths are recognised by their room", function()
	local m = boot()
	local r = row(1)
	r.deaths = {{context = "crowd", room = "bonus_brawl"}, {context = "crowd", room = "sideshow_rope"}, {context = "unknown", room = "minigame_cannon"},
		{context = "combat", room = "bonus_brawl"}, {context = "crowd", room = "combat_4_bonus_room"}, 7}
	m.note_run(r)
	eq(levels(m), "000") eq(m.totals().deaths, 1) eq(m.totals().causes.crowd, 1) eq(m.totals().causes.unknown, 0)
end)

check("a run started before the import ends uses no levels", function()
	local m, w = boot({cfg = {}, on = true, files = {[RUNS] = journal(1, 3, function(i) return row(i, 3) end) .. journal(4, 6, function(i) return row(i) end)}})
	for _ = 1, 3 do w.clk = w.clk + 1 m.OnFrame() end
	eq(m.ready(), false) eq(encode(m.start_run(AXE, "5")), '{"boss":0,"crowd":0,"exit":0}', "partial history")
	eq(m.start_run(AXE, "5", {crowd = 2}).crowd, 2, "a resumed run keeps its levels")
	import(m, w) eq(levels(m), "000")
end)

check("a partly driven run may raise but never lower", function()
	local m = boot()
	m.note_run(row(1, 2, 2, 2)) m.note_run(row(2, 2, 2, 2)) eq(levels(m), "222")
	m.note_run(row(3, 0, 0, 0, {off_ticks = 2500})) eq(levels(m), "222", "paused a fifth of the run")
	m.note_run(row(4, 0, 0, 0, {first = 400, last = 1600})) eq(levels(m), "222", "joined late")
	m.note_run(row(5, 2, 0, 0, {off_ticks = 2500})) eq(levels(m), "322", "still raises")
	m.note_run(row(6, 0, 0, 0, {off_ticks = 2300})) eq(levels(m), "211", "short pause")
end)

check("three full strength failures start the lesson again", function()
	local m, w = boot()
	local full = {memory = {crowd = 3, exit = 0, boss = 0}}
	for i = 1, 6 do m.note_run(row(i, 3, 1, 1)) end
	eq(levels(m), "300", "memory off never backs off")
	m.note_run(row(7, 3, 1, 1, full)) m.note_run(row(8, 3, 1, 1, full)) eq(levels(m), "300")
	m = reboot(w)
	m.note_run(row(9, 3, 1, 1, full)) eq(levels(m), "000", "third in a row, also after a reload")
	for i = 10, 13 do m.note_run(row(i, 3, 1, 1)) end
	m.note_run(row(14, 3, 1, 1, full)) m.note_run(row(15, 1, 1, 1, full)) m.note_run(row(16, 3, 1, 1, full)) m.note_run(row(17, 3, 1, 1, full))
	eq(levels(m), "300", "a better run breaks the row")
end)

check("one match counts once", function()
	local m, w = boot()
	m.note_run(row(1, 2)) m.note_run(row(1, 2))
	eq(m.totals().runs, 1) eq(levels(m), "100")
	local revision = m.revision
	m.note_run(row(1, 2, 2, 2, {result = "win"}))
	eq(m.revision, revision, "duplicate must not refresh")
	m = reboot(w)
	m.note_run(row(1, 2)) eq(m.totals().runs, 1, "after a reload")
	m.note_run(row(nil, 2, 0, 0, {started = 777})) m.note_run(row(nil, 2, 0, 0, {started = 777}))
	eq(m.totals().runs, 2, "no match id")
	m.reset_all()
	m.note_run(row(1, 2)) eq(m.totals().runs, 0, "late duplicate after the wipe")
	m.note_run(row(2, 2)) eq(m.totals().runs, 1)
end)

check("heroes and difficulties are separate and the list is ordered", function()
	local m = boot()
	m.note_run(row(1, 2)) m.note_run(row(2, 0, 2, 0, {difficulty = 3})) m.note_run(row(3, 0, 0, 2, {hero = "npc_dota_hero_muerta_dc"}))
	m.note_run(row(4, 2, 0, 0, {result = "win"}))
	eq(levels(m), "200") eq(levels(m, AXE, 3), "010") eq(levels(m, "muerta", 5), "001") eq(levels(m, "lina", 5), "none")
	eq(m.profiles()[1].key, "axe_d5") eq(#m.profiles(), 3)
	eq(m.recent(2)[1].run.id, "4") eq(m.recent(2)[2].hero, "muerta") eq(#m.recent(2), 2) eq(#m.recent(99), 4)
	local t = m.totals()
	eq(t.wins, 1) eq(t.losses, 3) eq(t.causes.exit, 2)
end)

check("stored values survive a reload and broken ones are dropped alone", function()
	local m, w = boot()
	for i = 1, 9 do m.note_run(row(i, 2, 1, 2, {memory = {crowd = 1, exit = 2, boss = 3}})) end
	m.note_run(row(20, 2, 0, 0, {hero = "npc_dota_hero_lina"}))
	local good, before = w.cfg.axe_d5, encode(m.profile(AXE, 5))
	assert(#good < 1024, "profile size " .. #good)
	eq(encode(reboot(w).profile(AXE, 5)), before, "round trip")
	local bad = {"", "x", "2" .. good:sub(2), good .. good, good:gsub("^1;0,9", "1;-1,9"), good:gsub(";%d,%d,%d;", ";4,0,0;"), good:gsub(";%d,%d,%d;", ";1,0;"),
		good:gsub(":123:", ":124:", 1), good:gsub(":l:", ":z:", 1), good:gsub("|", "", 1), good .. "|" .. good:match("|(.-)|"), good .. (" "):rep(3000), good:gsub("%d$", "99999999999"), good:gsub("2:", "e:", 1) .. "\0"}
	for i, text in ipairs(bad) do
		w.cfg.axe_d5 = text
		local again = reboot(w)
		eq(again.profile(AXE, 5), nil, "bad value " .. i)
		eq(levels(again, "lina", 5), "100", "neighbour " .. i)
		again.totals() again.recent(5) again.note_run(row(500 + i, 2)) eq(levels(again), "100", "usable again")
		w.cfg.seen = nil
	end
	w.cfg.axe_d5 = good
	for i, index in ipairs({"axe_d5,../x_d5,AXE_d5,axe_d0x,,;,axe_d5", ("a"):rep(9000), "\0,\255"}) do
		w.cfg.index = index
		eq(#reboot(w).profiles(), i == 1 and 1 or 0, "index " .. i)
	end
	math.randomseed(7)
	w.cfg.index = "axe_d5,lina_d5"
	local keys = {"axe_d5", "lina_d5", "index", "seen", "imported"}
	for _ = 1, 400 do
		local cfg = {}
		for k, v in pairs(w.cfg) do cfg[k] = v end
		local k = keys[math.random(#keys)]
		local s = cfg[k] or ""
		local at = math.random(0, #s)
		cfg[k] = s:sub(1, at) .. ({"", "\0", "-1", "99999999999", ";", "|", "4", ","})[math.random(8)] .. s:sub(at + math.random(1, 4))
		local any = boot({cfg = cfg})
		any.totals() any.recent(5) any.profiles()
		any.enabled = yes
		any.start_run(AXE, 5)
		for _, c in ipairs({"crowd", "exit", "boss"}) do assert(any.level(c) >= 0 and any.level(c) <= 3) end
	end
	local throwing = assert(load(module_src("run_memory"), "run_memory", "t", setmetatable({
		Config = {ReadString = function() error("no config") end, WriteString = function() error("no config") end},
		__require = function(n) return n == "assets.dc_shared" and {run = {on = true}} or {} end}, {__index = _G})))()
	throwing.reset_all()
	throwing.note_run(row(1, 2))
	eq(levels(throwing), "100", "works without storage")
end)

check("the profile list is bounded", function()
	local m, w = boot()
	for i = 1, 100 do m.note_run(row(i, 2, 0, 0, {hero = "npc_dota_hero_" .. ("h"):rep(38) .. string.char(97 + i // 26, 97 + i % 26)})) end
	eq(#m.profiles(), 96) assert(#w.cfg.index < 8192) eq(#reboot(w).profiles(), 96)
	eq(m.profile(("h"):rep(38) .. "ab", 5), nil, "oldest dropped") eq(w.cfg[("h"):rep(38) .. "ab_d5"], "")
end)

check("levels are zero unless the switch and the bot are on", function()
	local m, w = boot()
	for i = 1, 3 do m.note_run(row(i, 2, 2, 2)) end
	eq(m.start_run(AXE, "5"), nil, "off by default") eq(m.level("crowd"), 0) eq(m.active(), nil)
	local on = true
	m.enabled = function() return on end
	eq(m.level("crowd"), 0, "switched on mid-run")
	local used = m.start_run(AXE, "5")
	eq(used.crowd, 3) eq(m.level("crowd"), 3) eq(m.level("exit"), 3) eq(m.level("boss"), 3) eq(m.level("blocked"), 0) eq(m.active().boss, 3)
	on = false eq(m.level("crowd"), 0, "off acts at once") eq(m.active(), nil)
	on = true eq(m.level("crowd"), 3)
	w.shared.run.on = false eq(m.level("crowd"), 0, "autoplay off")
	w.shared.run.on = true
	m.start_run("npc_dota_hero_lina", "5") eq(m.level("crowd"), 0, "unknown hero")
end)

check("levels are frozen for the whole run", function()
	local m = boot({on = true})
	m.note_run(row(1, 2)) m.start_run(AXE, "5") eq(m.level("crowd"), 1)
	m.note_run(row(2, 2)) eq(levels(m), "200") eq(m.level("crowd"), 1, "changed mid-run")
	eq(m.reset(AXE, "5"), true) eq(m.level("crowd"), 1, "reset mid-run")
	local revision = m.revision
	m.end_run() eq(m.level("crowd"), 0) eq(m.revision, revision + 1)
	m.end_run() eq(m.revision, revision + 1, "idle end_run")
	local used = m.start_run(AXE, "5", {crowd = 9, exit = "x", boss = 2.7})
	eq(used.crowd .. used.exit .. used.boss, "302", "saved values are clamped")
	used.crowd = 0 eq(m.level("crowd"), 3, "returned table is a copy")
end)

check("reset clears lessons, reset_all also statistics, neither imports again", function()
	local m, w = boot()
	m.note_run(row(1, 2, 2, 2)) m.note_run(row(2, 2, 0, 0, {hero = "npc_dota_hero_lina"}))
	eq(m.reset("kunkka", 5), false) eq(m.reset(AXE, 5), true)
	eq(levels(m), "000") eq(levels(m, "lina", 5), "100") eq(m.totals().runs, 2) eq(#m.profile(AXE, 5).runs, 1)
	eq(levels((reboot(w))), "000", "reset is stored")
	w.files[RUNS] = journal(50, 60)
	m.reset_all()
	eq(m.totals().runs, 0) eq(#m.recent(5), 0) eq(w.files[RUNS], journal(50, 60), "journal untouched")
	local again, w2 = reboot(w)
	eq(again.ready(), true)
	for _ = 1, 20 do w2.clk = w2.clk + 1 again.OnFrame() end
	eq(again.totals().runs, 0) eq(w2.opened, 0, "journal read again")
end)

check("history is imported once, a line per step and never in a match", function()
	local text = journal(1, 30) .. journal(30, 30) .. "{broken \"result\":\"win\"\n" .. encode(row(90, 5, 0, 0, {result = "crash"})) .. "\n" .. encode(row(31, 1))
	local m, w = boot({cfg = {}, files = {[RUNS] = text}, ingame = true})
	for _ = 1, 50 do w.clk = w.clk + 1 m.OnFrame() end
	eq(w.opened, 0, "read during a match") eq(m.ready(), false) eq(m.reset(AXE, 5), false)
	w.ingame = false
	for i = 1, 200 do
		local before = w.decoded
		w.clk = w.clk + 0.01
		m.OnFrame()
		assert(w.decoded - before <= 1, "more than one line in a frame")
		if i == 200 then assert(w.opened <= 21, "steps are not spaced " .. w.opened) end
	end
	eq(next(w.cfg), nil, "nothing is stored before the end")
	local m2, w2 = reboot(w)
	w2.ingame = false
	local steps = import(m2, w2)
	eq(steps, 35, "steps") eq(w2.decoded, 33, "only finished runs are decoded")
	eq(m2.totals().runs, 31) eq(w2.cfg.imported, "1") eq(m2.profile(AXE, 5).wins, 0)
	local m3, w3 = reboot(w2)
	eq(m3.ready(), true) w3.clk = w3.clk + 1 m3.OnFrame() eq(w3.opened, 0) eq(m3.totals().runs, 31)
	w3.cfg.imported = nil
	eq(reboot(w3).ready(), true, "lost flag must not double the runs")
	local none, w4 = boot({cfg = {}})
	eq(import(none, w4), 5, "no journal") eq(none.totals().runs, 0) eq(w4.cfg.imported, "1")
end)

check("runs finished during the import wait and are not doubled", function()
	local m, w = boot({cfg = {}, files = {[RUNS] = journal(1, 40)}})
	for _ = 1, 10 do w.clk = w.clk + 1 m.OnFrame() end
	m.note_run(row(41, 1)) m.note_run(row(3, 1)) m.note_run(row(42, 1))
	eq(m.totals().runs, 10)
	w.files[RUNS] = w.files[RUNS] .. journal(41, 41)
	import(m, w)
	eq(m.totals().runs, 42) eq(m.recent(1)[1].run.id, "42")
end)

check("a shortened or unreadable journal cannot double or block the import", function()
	local m, w = boot({cfg = {}, files = {[RUNS] = journal(1, 60)}})
	for _ = 1, 50 do w.clk = w.clk + 1 m.OnFrame() end
	w.files[RUNS] = journal(20, 61)
	import(m, w)
	eq(m.totals().runs, 61)
	m, w = boot({cfg = {}, files = {[RUNS] = journal(1, 5)}, io_error = true})
	eq(import(m, w), 5, "permanent read error")
	local text = journal(1, 9)
	m, w = boot({cfg = {}, files = {[RUNS] = text}})
	for _ = 1, 3 do w.clk = w.clk + 1 m.OnFrame() end
	w.files[RUNS] = nil
	for _ = 1, 4 do w.clk = w.clk + 1 m.OnFrame() end
	eq(m.ready(), false, "a short file lock ends the import") w.files[RUNS] = text
	import(m, w)
	eq(m.totals().runs, 9, "all rows after a short file lock")
	m, w = boot({cfg = {}, files = {[RUNS] = journal(1, 2) .. '[1,2,"result":"win"\n' .. journal(3, 4)}})
	import(m, w)
	eq(m.totals().runs, 4, "only the broken line is skipped")
	m, w = boot({cfg = {}, files = {[RUNS] = journal(1, 9)}})
	m.reset_all()
	eq(m.ready(), true) eq(m.totals().runs, 0) w.clk = 99 m.OnFrame() eq(m.totals().runs, 0, "wipe during the import")
end)

local function tick(w, n, seconds)
	for _ = 1, n or 1 do
		w.gt, w.clk = w.gt + (seconds or 0.2), w.clk + (seconds or 0.2)
		w.history.OnUpdate()
		w.history.OnFrame()
	end
end
local function begin(w, mid)
	w.mid, w.gt, w.alive, w.ingame, w.state, w.outcome = mid, 60, true, true, GS.DOTA_GAMERULES_STATE_GAME_IN_PROGRESS, ""
	w.shared.round_num, w.unix = 9, w.unix + 4000
	w.stats.difficulty, w.stats._diff_from_hud, w.stats._diff_mid = w.stats.difficulty or "5", true, tostring(mid)
end
local function die(w, foes)
	w.foes = foes or 8
	tick(w, 2)
	w.alive = false
	tick(w, 2)
	w.alive, w.foes = true, 0
	tick(w, 2)
end
local function lose(w)
	w.state, w.outcome = GS.DOTA_GAMERULES_STATE_POST_GAME, '{"match_outcome":"k_EMatchOutcome_DireVictory"}'
	tick(w, 5)
	w.history.OnGameEnd()
	w.clk = w.clk + 31
	w.history.OnFrame()
	w.ingame = false
	return decode(w.files[RUNS]:match("([^\n]+)\n$"))
end

check("a real run is learned and the next one uses and records it", function()
	local m, w = boot({on = true, with_history = true})
	begin(w, 101) tick(w, 5) eq(m.active().crowd, 0, "first run")
	die(w) die(w) eq(m.level("crowd"), 0, "raised mid-run")
	local first = lose(w)
	eq(first.result, "loss") eq(#first.deaths, 2) eq(first.deaths[1].context, "crowd") eq(encode(first.memory), '{"boss":0,"crowd":0,"exit":0}')
	eq(levels(m), "100") eq(m.active(), nil, "levels outlive the run")
	begin(w, 102) tick(w, 5) eq(m.level("crowd"), 1) eq(m.current.hero, AXE) eq(m.current.difficulty, "5")
	local second = lose(w)
	eq(encode(second.memory), '{"boss":0,"crowd":1,"exit":0}') eq(levels(m), "000", "clean run") eq(m.recent(1)[1].run.used, "100")
	w.on = false
	m.enabled = function() return w.on end
	begin(w, 103) tick(w, 5) w.on = true tick(w, 5)
	eq(m.level("crowd"), 0, "on mid-run") eq(m.active(), nil) die(w) die(w)
	eq(lose(w).memory, nil, "record without memory") eq(levels(m), "100", "learns while off")
end)

check("boss rooms and handed over time are noted in the record", function()
	local m, w = boot({with_history = true})
	begin(w, 201) tick(w, 10)
	w.shared.run.on = false tick(w, 10) w.shared.run.on = true
	w.shared.run.task = "dodge_manual" tick(w, 3) w.shared.run.task = "paused" tick(w, 4) w.shared.run.task = "fight" tick(w, 5)
	local r = lose(w)
	eq(r.boss_met, false) eq(r.off_ticks, 17)
	begin(w, 202) w.shared.run.objectives = {DefeatBoss = false} tick(w, 3) w.shared.run.objectives = {}
	r = lose(w)
	eq(r.boss_met, true) eq(r.off_ticks, nil)
end)

check("levels wait for the difficulty of this match", function()
	local m, w = boot({on = true, with_history = true})
	m.note_run(row(1, 2)) m.note_run(row(2, 2, 2, 0, {difficulty = 3}))
	begin(w, 301) w.stats._diff_mid = "300" tick(w, 5) eq(m.active(), nil, "difficulty of the previous match")
	w.stats._diff_mid, w.stats.difficulty = "301", "3" tick(w, 2)
	eq(m.active().exit, 1) w.stats.difficulty = "5" tick(w, 2) eq(m.active().exit, 1, "frozen once")
	w.stats.difficulty = "3" tick(w, 1) eq(lose(w).memory.exit, 1)
	begin(w, 302) w.stats.difficulty, w.stats._diff_from_hud = "5", nil tick(w, 5) eq(m.active(), nil, "unconfirmed")
	w.stats._diff_hud_tries = 6 tick(w, 1) eq(m.active().crowd, 1)
	w.mid, w.stats._diff_mid, w.gt = 303, "303", 10 tick(w, 2)
	eq(m.current.difficulty, "5") assert(m.active(), "rewind starts a new run")
end)

check("a reload in the middle of a run keeps one run and its levels", function()
	local m, w = boot({on = true, with_history = true})
	m.note_run(row(1, 2)) begin(w, 401) tick(w, 5) eq(m.level("crowd"), 1) die(w)
	w.history.OnPreReload()
	m, w = reboot(w, true)
	m.reset(AXE, 5) tick(w, 3)
	eq(m.level("crowd"), 1, "resumed levels") die(w)
	local r = lose(w)
	eq(#r.deaths, 2) eq(r.memory.crowd, 1) eq(m.totals().runs, 2) eq(levels(m), "100")

	m, w = boot({with_history = true})
	m.note_run(row(1, 2)) begin(w, 402) tick(w, 5) w.history.OnPreReload()
	m, w = reboot(w, true)
	tick(w, 5) eq(m.level("crowd"), 0, "switched on during the resumed run") eq(lose(w).memory, nil)
	begin(w, 403) tick(w, 5) assert(m.active(), "next run uses memory")
end)

check("a recovered result counts once", function()
	local m, w = boot({with_history = true})
	begin(w, 501) tick(w, 5) die(w) die(w)
	w.state, w.outcome = GS.DOTA_GAMERULES_STATE_POST_GAME, '{"match_outcome":"k_EMatchOutcome_DireVictory"}'
	tick(w, 5) w.history.OnGameEnd()
	assert(w.files[CKPT] ~= "", "fixture: checkpoint")
	m, w = reboot(w)
	eq(m.totals().runs, 1) eq(levels(m), "100")
	m = reboot(w) eq(m.totals().runs, 1)
	local cfg = {}
	m, w = boot({with_history = true, cfg = cfg, files = w.files}) import(m, w) eq(m.totals().runs, 1, "journal and recovery")
end)

check("history switched off ends the frozen levels", function()
	local m, w = boot({on = true, with_history = true})
	m.note_run(row(1, 2)) begin(w, 601) tick(w, 5) eq(m.level("crowd"), 1)
	w.widgets["Local Run History"].v = false tick(w, 2)
	eq(m.level("crowd"), 0) eq(m.active(), nil) local revision = m.revision tick(w, 20) eq(m.revision, revision)
end)

check("the report carries the levels and stays small", function()
	local m, w = boot({on = true, with_history = true})
	m.note_run(row(1, 2)) begin(w, 801) tick(w, 5)
	local r = lose(w)
	local plain = decode(encode(r))
	plain.memory, plain.boss_met = nil, nil
	assert(#encode(r) - #encode(plain) < 80, "record grew by " .. #encode(r) - #encode(plain))
	w.clk = w.clk + 60
	w.report.OnUpdate()
	eq(#w.requests, 1, "reports sent")
	local body = decode(w.requests[1].body)
	assert(body.log:find('"memory":{"boss":0,"crowd":1,"exit":0}', 1, true), "levels missing in the report")
	eq(body.key, r.started .. "/axe/801")
end)

assert(#failed == 0, "\n" .. table.concat(failed, "\n"))
print("run memory: rules, storage, import, history hooks and report OK")
