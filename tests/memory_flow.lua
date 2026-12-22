local f = assert(io.open(assert(arg[1]), "rb"))
local src = f:read("a"):gsub("\r\n", "\n")
f:close()
local function cut(first, last)
	local i = assert(src:find(first, 1, true), first)
	return src:sub(i, assert(src:find(last, i + #first, true), last) - 1)
end
local function eq(got, want, what)
	if got ~= want then error((what or "value") .. ": got " .. tostring(got) .. ", want " .. tostring(want), 2) end
end
local function noop() end
local function yes() return true end
local function copy(v)
	if type(v) ~= "table" then return v end
	local out = {}
	for k, x in pairs(v) do out[k] = copy(x) end
	return out
end

local order, places = {"run_memory", "run_history", "memory_page"}, {}
for i, name in ipairs(order) do places[i] = assert(src:find('__modules[#__modules + 1] = {"' .. name .. '", ', 1, true), name) end
assert(places[1] < places[2] and places[2] < places[3], "module order in the bundle")

local ALLOW = cut("\tlocal allow_mul = easy_pack", "\tlocal blocked, ring_walls = 0, 0") .. "\nreturn " .. cut("pack > math.max(4, allowance * 2)", " and #angles")
local PUMP = cut("\tlocal pump = (fight.brawl and hp >= 0.55)", "\tlocal pump_target = target") .. "\nreturn pump"
local LEAD = cut("\t\t\tlocal buf = in_danger and 10", "\t\t\tgreedy_stay = greedy and not in_danger") .. "\nreturn buf"
local function decide(shared)
	local run = shared.run
	local function ask(code, extra)
		extra.shared, extra.run, extra.hero, extra.t, extra.fight, extra.wants = shared, run, "h", 100, {}, noop
		extra.NPC, extra.Entity = {IsStunned = noop}, {GetHealth = function() return 1000 end}
		return assert(load(code, "decision", "t", setmetatable(extra, {__index = _G})))()
	end
	local out = {}
	for pack = 12, 18 do out[#out + 1] = ask(ALLOW, {pack = pack, hp = 0.6, limit = 6.3, bold = 1.24}) and "leave" or "fight" end
	for hp = 44, 56 do out[#out + 1] = ask(PUMP, {hp = hp / 100, boss_fight_mode = true}) and "boss" or "keep" end
	out[#out + 1] = ask(LEAD, {carrying_crystal = noop, spot = {escort_active = noop}})
	return table.concat(out, " ")
end
local TODAY = "fight fight fight fight fight leave leave keep" .. (" boss"):rep(12) .. " 5"
local LEVEL1 = "fight fight fight fight leave leave leave keep keep keep keep" .. (" boss"):rep(9) .. " 6.25"
local LEVEL2 = "fight fight fight leave leave leave leave" .. (" keep"):rep(7) .. (" boss"):rep(6) .. " 7.5"

local DIR = "C:\\cheat"
local RUNS = DIR .. "\\dc_pilot_runs.jsonl"
local AXE = "npc_dota_hero_axe"
local GS = {DOTA_GAMERULES_STATE_GAME_IN_PROGRESS = 5, DOTA_GAMERULES_STATE_POST_GAME = 6}
local function world(files, cfg, store)
	local w = {files = files, cfg = cfg, store = store, clk = 0, gt = 0, unix = 900000, mid = 0, ingame = false, alive = true, foes = 0, state = 5, outcome = "", items = {}}
	local hero = {}
	local shared = {run = {on = false, encounter = "room", task = "fight", objectives = {}, jr_gold = function() return 0 end}, report_note = noop, enqueue_report = noop}
	local stats = {_diff_from_hud = true}
	w.shared, w.stats = shared, stats
	local function widget(id, v)
		local x = {v = v}
		function x:Get() return self.v end
		function x:Set(n) self.v = n end
		function x:IsPressed() return self.pressed == true end
		function x:SetCallback(cb) self.cb = cb end
		function x:ForceLocalization(s) self.text = s end
		function x:Visible(b) self.shown = b end
		x.ToolTip, x.Icon = noop, noop
		w.items[id] = x
		return x
	end
	local function make(_, id, v) return widget(id, v) end
	local group = {Find = function(_, id) return w.items[id] end, Switch = make, Input = make, Bind = make, Label = function(_, id) return widget(id) end,
		Button = function(_, id) return widget(id) end, Combo = function(_, id, _, v) return widget(id, v) end, ForceLocalization = noop}
	local menu = {main = "Autoplay", service = "Leave & Service", memory = "Memory & Stats", is_ru = false, group = function() return group end,
		bot_ui = {enable = widget("Enable", true), fight_style = widget("Combat Style", 0)}, shop_ui = {}}
	local codec = {}
	function codec.encode(_, v)
		if type(v) ~= "table" then return tostring(v) end
		store[#store + 1] = copy(v)
		return '{"ref":' .. #store .. ',"result":"' .. tostring(v.result) .. '"}'
	end
	function codec.decode(_, s) return copy(assert(store[tonumber(s:match('"ref":(%d+)'))], "json")) end
	local modules = {["assets.dc_menu"] = menu, ["assets.dc_shared"] = shared, ["assets.dc_stats"] = stats, ["assets.JSON"] = codec}
	local function open(path, mode)
		if mode:find("r") and not files[path] then return nil end
		if mode:find("w") or not files[path] then files[path] = "" end
		local pos = 0
		return {
			seek = function(_, whence, off) pos = whence == "end" and #files[path] or off or 0 return pos end,
			read = function(_, how)
				local s = files[path]:sub(pos + 1)
				if how == "L" then s = s:match("^[^\n]*\n") or s if s == "" then return nil end end
				pos = pos + #s
				return s
			end,
			write = function(self, ...) files[path] = files[path] .. table.concat({...}) return self end,
			close = yes,
		}
	end
	local env = setmetatable({
		DC_VERSION = "1.0.0", __modules = {}, __tipwrap = function(s) return s end,
		__require = function(name) return assert(modules[name], name) end,
		Config = {ReadString = function(s, k, d) return cfg[s .. "/" .. k] or d end, WriteString = function(s, k, v) cfg[s .. "/" .. k] = v end},
		io = {open = open}, os = {clock = function() return w.clk end, time = function() return w.unix end, date = os.date},
		Log = {Write = noop}, Menu = {Find = noop, Opened = yes}, Input = {IsInputCaptured = noop, IsPopupOpen = noop},
		Engine = {GetCheatDirectory = function() return DIR end, IsInGame = function() return w.ingame end, GetLevelNameShort = function() return "camp" end},
		GameRules = {GetGameTime = function() return w.gt end, GetMatchID = function() return w.mid end, GetGameState = function() return w.state end,
			GetGameEndTime = function() return 0 end, GetLobbyObjectJson = function() return w.outcome end},
		Enum = {GameState = GS, TeamType = {TEAM_ENEMY = 3}, ButtonCode = {KEY_NONE = 0}},
		Heroes = {GetLocal = function() return hero end, GetAll = function() return {hero} end},
		Entities = {Contains = function(e) return e ~= nil end, GetAll = function() return {} end},
		Entity = {IsAlive = function(e) return e ~= hero or w.alive end, GetTeamNum = function() return 2 end, GetAbsOrigin = function() return {} end, GetHealth = function() return 1000 end},
		NPC = {GetUnitName = function() return AXE end, GetItemByIndex = noop},
		NPCs = {InRadius = function() local t = {} for i = 1, w.foes do t[i] = {} end return t end},
		Panorama = {GetPanelByName = noop},
	}, {__index = _G, __newindex = function(_, k) error("new global " .. tostring(k)) end})
	for i, name in ipairs(order) do
		assert(load(src:sub(places[i], assert(src:find("\nend)()}", places[i], true)) + 7), name, "t", env))()
		w[name] = env.__modules[i][2]
	end
	function w.tick(n)
		for _ = 1, n or 1 do
			w.gt, w.clk = w.gt + 0.3, w.clk + 0.3
			if w.ingame then w.run_history.OnUpdate() end
			w.run_memory.OnFrame()
			w.run_history.OnFrame()
			w.memory_page.OnFrame()
		end
	end
	function w.begin(mid)
		w.mid, w.gt, w.alive, w.ingame, w.state, w.outcome, w.unix = mid, 60, true, true, 5, "", w.unix + 4000
		shared.run.on, shared.round_num, stats.difficulty, stats._diff_mid = true, 9, "5", tostring(mid)
		w.tick(5)
	end
	function w.die(foes, boss, exit)
		w.foes, shared.run.objectives, shared.run.backstage_since = foes, {DefeatBoss = not boss}, exit and w.gt or nil
		w.tick(2)
		w.alive = false
		w.tick(2)
		w.alive, w.foes, shared.run.objectives, shared.run.backstage_since = true, 0, {}, nil
		w.tick(2)
	end
	function w.lose()
		w.state, w.outcome = 6, '{"match_outcome":"k_EMatchOutcome_DireVictory"}'
		w.tick(5)
		w.run_history.OnGameEnd()
		w.clk = w.clk + 31
		w.ingame, shared.run.on = false, false
		w.tick(2)
		return codec.decode(nil, files[RUNS]:match("([^\n]+)\n$"))
	end
	function w.text(id) return w.items[id].text end
	function w.levels()
		local l = w.run_memory.profile(AXE, 5).levels
		return l.crowd .. l.exit .. l.boss
	end
	return w
end

local function start(on)
	local store, lines = {}, {}
	local function add(id, hero, result, contexts)
		local r = {hero = hero, difficulty = "5", match_id = id, started = tonumber(id) * 4000, first = 60, last = 1260, max_round = 9, result = result, deaths = {}}
		for _, c in ipairs(contexts) do r.deaths[#r.deaths + 1] = {context = c, task = "fight"} end
		store[#store + 1] = r
		lines[#lines + 1] = '{"ref":' .. #store .. ',"result":"' .. result .. '"}\n'
	end
	add("1", "npc_dota_hero_lina", "loss", {"crowd", "crowd"})
	add("3", AXE, "loss", {"crowd", "crowd", "boss", "boss"})
	add("4", AXE, "win", {"crowd", "exit", "exit", "boss"})
	add("4", AXE, "win", {"crowd", "exit", "exit", "boss"})
	add("5", AXE, "crash", {"crowd", "crowd", "crowd"})
	local w = world({[RUNS] = table.concat(lines)}, {}, store)
	eq(w.items["Learn From Runs"].v, false, "memory default")
	eq(w.text("Memory Status"), "Reading old runs…")
	w.tick(12)
	eq(w.run_memory.ready(), true, "import")
	eq(w.text("Memory Status"), "Axe D5: crowd 1/3, exit 1/3, boss 1/3 · 2 runs")
	eq(w.text("Stats Total"), "3 runs · 1 won · 2 lost · 33% won")
	eq(w.text("Memory Effect"), "Memory is off, the bot plays as usual")
	eq(decide(w.shared), TODAY, "main menu")
	w.items["Learn From Runs"]:Set(on)
	return w
end
local function hard_run(w, mid, expected)
	w.begin(mid)
	eq(decide(w.shared), expected, "start of run " .. mid)
	for _ = 1, 2 do w.die(8) w.die(1, true) w.die(1, false, true) end
	eq(decide(w.shared), expected, "changed inside run " .. mid)
	return w.lose()
end
local function used(record)
	local m = record.memory
	return m and m.crowd .. m.exit .. m.boss or "none"
end

local base = {run = {}}
eq(decide(base), TODAY, "without the module")

local w = start(true)
w.tick(2)
eq(w.text("Memory Effect"), "From the next run: takes 6% smaller crowds; heads to the exit 1.25 s earlier; plays the boss safer below 48% HP")
local first = hard_run(w, 101, LEVEL1)
eq(#first.deaths, 6) eq(used(first), "111") eq(w.levels(), "222")
eq(w.text("Memory Status"), "Axe D5: crowd 2/3, exit 2/3, boss 2/3 · 3 runs")
eq(w.text("Memory Effect"), "From the next run: takes 12% smaller crowds; heads to the exit 2.5 s earlier; plays the boss safer below 51% HP")
eq(w.text("Stats Total"), "4 runs · 1 won · 3 lost · 25% won")
assert(w.text("Last Run 1"):find("^Axe D5 · lost · round 9 · 6 deaths"), w.text("Last Run 1"))
eq(decide(w.shared), TODAY, "between runs")
w.begin(102)
eq(decide(w.shared), LEVEL2, "second run")
eq(w.text("Memory Effect"), "takes 12% smaller crowds; heads to the exit 2.5 s earlier; plays the boss safer below 51% HP")
w.items["Learn From Runs"]:Set(false) w.tick()
eq(decide(w.shared), TODAY, "switched off in the run") eq(w.text("Memory Effect"), "Memory is off, the bot plays as usual")
w.items["Learn From Runs"]:Set(true) w.tick()
eq(decide(w.shared), LEVEL2, "switched back on")
w.items["Local Run History"]:Set(false) w.tick(2)
eq(decide(w.shared), TODAY, "recording off") eq(w.text("Memory Effect"), "Turn on \"Record runs\", memory does not work without it")
w.items["Local Run History"]:Set(true)
w = start(true) hard_run(w, 101, LEVEL1) w.begin(102)
local second = w.lose()
eq(used(second), "222") eq(w.levels(), "112", "a clean run lowers crowd and exit, no boss was met")
eq(w.text("Memory Status"), "Axe D5: crowd 1/3, exit 1/3, boss 2/3 · 4 runs")
local again = world(w.files, w.cfg, w.store)
again.tick(12)
eq(again.levels(), "112", "after a reload") eq(again.run_memory.totals().runs, 5)
again.items["Learn From Runs"]:Set(true)
again.begin(103)
local key = again.items["Emergency Stop Key"]
key.pressed = true
again.tick()
eq(again.items.Enable.v, false, "emergency stop") eq(again.shared.halted, true) eq(again.run_memory.level("crowd"), 0, "level after a stop")
eq(decide(again.shared), TODAY, "decisions after a stop")
key.pressed = false
again.items["Forget All"].cb() again.items["Forget All"].cb()
eq(again.text("Memory Status"), "Axe D5: crowd 0/3, exit 0/3, boss 0/3 · 0 runs", "erased page") eq(again.text("Stats Total"), "No runs yet")
eq(again.files[RUNS] ~= "", true, "journal kept")

local off = start(false)
off.tick(2)
local plain = hard_run(off, 101, TODAY)
eq(used(plain), "none") eq(off.levels(), "222", "still learns") eq(off.text("Memory Status"), "Axe D5: crowd 2/3, exit 2/3, boss 2/3 · 3 runs")
plain = hard_run(off, 102, TODAY)
eq(used(plain), "none") eq(off.levels(), "333")
eq(off.text("Memory Effect"), "Memory is off, the bot plays as usual")

print("run memory flow: import, two runs, page and decisions OK")
