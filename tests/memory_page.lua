local f = assert(io.open(assert(arg[1]), "rb"))
local src = f:read("a"):gsub("\r\n", "\n")
f:close()
local function region(anchor, first, last)
	local a = assert(src:find(anchor, 1, true), anchor)
	local i = assert(src:find(first, a, true), first)
	local j = assert(src:find(last, i + #first, true), last)
	return src:sub(i, j - 1)
end
local function module_src(name)
	local head = '__modules[#__modules + 1] = {"' .. name .. '", (function()\n'
	return region(head, head, "\nend)()}\n") .. "\nend)()}\n"
end
local failed = {}
local function check(name, fn)
	local ok, err = pcall(fn)
	if not ok then failed[#failed + 1] = name .. ": " .. tostring(err) end
end
local function eq(got, want, what)
	if got ~= want then error((what or "value") .. ": got " .. tostring(got) .. ", want " .. tostring(want), 2) end
end

local CAUSES = {"crowd", "exit", "boss", "blocked", "combat", "unknown"}
local function run_row(result, round, deaths, duration, finish)
	return {id = "r" .. finish, result = result, round = round, deaths = deaths, duration = duration, finish = finish}
end
local function profile(hero, difficulty, wins, losses, levels, causes, runs)
	local p = {key = hero .. "_d" .. difficulty, hero = hero, difficulty = difficulty, wins = wins, losses = losses, deaths = 0,
		best_round = 0, levels = {crowd = levels[1], exit = levels[2], boss = levels[3]}, causes = {}, runs = runs or {}}
	for i, c in ipairs(CAUSES) do p.causes[c] = (causes or {})[i] or 0 end
	for _, r in ipairs(p.runs) do
		p.deaths, p.best_round = p.deaths + r.deaths, math.max(p.best_round, r.round)
	end
	return p
end
local function stub(list)
	local m = {revision = 0, list = list or {}, loaded = true, resets = {}}
	local function short(h) return (h:gsub("^npc_dota_hero_", ""):gsub("_dc$", "")) end
	function m.enabled() return false end
	function m.recording() return m.unrecorded ~= true end
	function m.ready() return m.loaded end
	function m.active() return m.enabled() and m.frozen or nil end
	function m.profile(hero, difficulty)
		for _, p in ipairs(m.list) do if p.hero == short(hero) and p.difficulty == difficulty then return p end end
	end
	function m.profiles()
		m.reads = (m.reads or 0) + 1
		local out = {table.unpack(m.list)}
		table.sort(out, function(a, b)
			local x, y = a.wins + a.losses, b.wins + b.losses
			if x ~= y then return x > y end
			return a.key < b.key
		end)
		return out
	end
	function m.recent(n)
		local out = {}
		for _, p in ipairs(m.list) do for _, r in ipairs(p.runs) do out[#out + 1] = {hero = p.hero, difficulty = p.difficulty, run = r} end end
		table.sort(out, function(a, b) return a.run.finish > b.run.finish end)
		for i = #out, n + 1, -1 do out[i] = nil end
		return out
	end
	function m.totals()
		local t = {runs = 0, wins = 0, losses = 0, deaths = 0, causes = {}}
		for _, c in ipairs(CAUSES) do t.causes[c] = 0 end
		for _, p in ipairs(m.list) do
			t.wins, t.losses, t.deaths = t.wins + p.wins, t.losses + p.losses, t.deaths + p.deaths
			for _, c in ipairs(CAUSES) do t.causes[c] = t.causes[c] + p.causes[c] end
		end
		t.runs = t.wins + t.losses
		return t
	end
	function m.reset(hero, difficulty)
		m.resets[#m.resets + 1] = short(hero) .. "_d" .. difficulty
		local p = m.profile(hero, difficulty)
		if not m.loaded or not p then return false end
		p.levels = {crowd = 0, exit = 0, boss = 0}
		m.revision = m.revision + 1
		return true
	end
	function m.reset_all()
		m.resets[#m.resets + 1] = "all"
		m.list, m.loaded, m.revision = {}, true, m.revision + 1
		return true
	end
	return m
end

local writes = 0
local new_group
local function widget(kind, id, v)
	local w = {kind = kind, id = id, v = v, default = v, visible = true, sets = {}, texts = 0}
	function w:Get() return self.v end
	function w:Set(x)
		self.sets[#self.sets + 1] = x
		if self.reject and x == self.reject then return end
		self.v = x
		if self.cb then self.cb() end
	end
	function w:List() return self.list or {} end
	function w:Update(list) self.list = list end
	function w:ForceLocalization(s) writes = writes + 1 self.text, self.texts = s, self.texts + 1 end
	function w:ToolTip(s) self.tip = s end
	function w:Visible(b) writes = writes + 1 self.visible = b end
	function w:SetCallback(cb) self.cb = cb end
	function w:Icon() end
	function w:Buttons() return self.v, 0 end
	function w:IsPressed() return self.pressed == true and self.v ~= 0 end
	function w:Gear(name) self.gear = self.gear or new_group(name) return self.gear end
	return w
end
function new_group(name)
	local g = {name = name, items = {}, order = {}}
	local function add(kind, id, v)
		assert(not g.items[id], "duplicate widget " .. id)
		local w = widget(kind, id, v)
		g.items[id], g.order[#g.order + 1] = w, id
		return w
	end
	function g:Find(id) return self.items[id] end
	function g:Switch(id, v) return add("switch", id, v) end
	function g:Label(id) return add("label", id) end
	function g:Button(id, cb) local w = add("button", id) w.cb = cb return w end
	function g:Combo(id, list, v) local w = add("combo", id, v) w.list = list return w end
	function g:Slider(id, _, _, v) return add("slider", id, v) end
	function g:Bind(id, v) return add("bind", id, v) end
	function g:ForceLocalization(s) self.text = s end
	function g:Open() self.opened = true end
	return g
end

local function world(o)
	o = o or {}
	local st = {clock = 0, opened = true, ingame = true, captured = false, popup = false, state = 5, cfg = o.cfg or {}, log = {}}
	local groups, mods, loaders = o.groups or {}, {}, {}
	local shared = {run = {on = true}, sp_on = true, run_memory = o.memory, dodger_mode_ui = widget("combo", "Dodger Mode", 1)}
	shared.autoplay_state = function() return st.P.bot_ui.enable:Get() and shared.run.on end
	local env = {
		__modules = mods, __loaders = loaders, DC_VERSION = "0.0.0",
		__require = function(n)
			if n == "assets.dc_menu" then return st.P end
			if n == "assets.dc_shared" then return shared end
			if n == "assets.dc_bp" then return nil end
			error("unexpected require " .. n)
		end,
		Menu = {
			Find = function(a, _, _, _, _, f6)
				if a == "SettingsHidden" and f6 == "Language" then
					return {List = function() return {"en", "ru"} end, Get = function() return o.ru and 1 or 0 end}
				end
			end,
			Create = function(_, _, _, page, name)
				assert(type(page) == "string", "group without a page: " .. tostring(name))
				local k = page .. "/" .. name
				groups[k] = groups[k] or new_group(name)
				return groups[k]
			end,
			Opened = function() return st.opened end,
		},
		Engine = {IsInGame = function() return st.ingame end, GetLevelNameShort = function() return "camp" end},
		GameRules = {GetGameState = function() return st.state end},
		Heroes = {GetLocal = function() return nil end},
		Input = {IsInputCaptured = function() return st.captured end, IsPopupOpen = function() return st.popup end},
		Enum = {ButtonCode = {KEY_NONE = 0, KEY_F7 = 70, KEY_SPACE = 65},
			GameState = {DOTA_GAMERULES_STATE_HERO_SELECTION = 2, DOTA_GAMERULES_STATE_STRATEGY_TIME = 3, DOTA_GAMERULES_STATE_GAME_IN_PROGRESS = 5}},
		Log = {Write = function(s) st.log[#st.log + 1] = s end},
		Config = {ReadInt = function(s, k, d) return tonumber(st.cfg[s .. "/" .. k]) or d end, WriteInt = function(s, k, v) st.cfg[s .. "/" .. k] = tostring(v) end,
			ReadString = function(s, k, d) return st.cfg[s .. "/" .. k] or d end,
			WriteString = function(s, k, v) st.cfg[s .. "/" .. k] = v end},
		os = {clock = function() return st.clock end},
	}
	setmetatable(env, {__index = _G, __newindex = function(_, k) error("global write " .. tostring(k), 2) end})
	local function run(code, extra)
		local e = env
		if extra then e = setmetatable(extra, {__index = env, __newindex = function(_, k) error("global write " .. tostring(k), 2) end}) end
		return assert(load(code, "page", "t", e))()
	end
	rawset(env, "__tipwrap", run(region("local function __tipwrap(s)", "local function __tipwrap(s)", "\nlocal __pchan = {}") .. "\nreturn __tipwrap"))
	local menu_head = '__loaders["assets.dc_menu"] = function()'
	run(region(menu_head, menu_head, "\nreturn M\nend\n") .. "\nreturn M\nend\n")
	st.P = loaders["assets.dc_menu"]()
	local P = st.P
	local S = setmetatable({fight_style_modes = {"a", "b", "c"}, auto_leave_modes = {}, sess = {idle = ""}}, {__index = function(_, k) return k end})
	local main_head = 'local main = PAGES.group(PAGES.main, "Self-Play")'
	local main_block = "do\n\tui.enable = switch(main,"
	run(region(main_head, main_head, main_block) .. region(main_block, main_block, "\nend\n") .. "\nend\n", {PAGES = P, S = S, language_code = o.ru and "ru" or "en", shared = shared, DC_COMBAT = {}})
	local shop_head = 'local menu = PAGES.group(PAGES.shop, "Build Helper")'
	run(region(shop_head, shop_head, "\tui.boss_lives:ForceLocalization") .. "\nend\n",
		{PAGES = P, S = S, language_code = o.ru and "ru" or "en", STATS = false, BP = false, shared = shared})
	local function sw(v) return widget("switch", "", v) end
	P.pick_ui = {auto_pick = sw(false), ready = sw(false), farm = sw(false), unlock = widget("combo", "", 0), priority = widget("combo", "", 0)}
	P.ach_ui = {relics = sw(false), souvenirs = sw(false)}
	P.shop_ui.auto_pin = P.shop_ui.auto_pin or sw(false)
	P.combo_ui = {enable = sw(true), key = widget("bind", "", 65)}
	run(module_src("quick_start"))
	if o.before then o.before(P, st) end
	run(module_src("memory_page"))
	st.shared, st.groups, st.env, st.run, st.quick, st.page = shared, groups, env, run, mods[1][2], mods[2][2]
	assert(mods[1][1] == "quick_start" and mods[2][1] == "memory_page", "module order")
	function st.w(id)
		for _, name in ipairs({"Run Memory", "Run Statistics", "Emergency Stop"}) do
			local g = groups[(name == "Emergency Stop" and P.main or P.service) .. "/" .. name]
			if g and g.items[id] then return g.items[id] end
		end
		error("no widget " .. id)
	end
	function st.frame(dt)
		st.clock = st.clock + (dt or 0.3)
		st.page.OnFrame()
	end
	function st.click(id) st.w(id).cb() end
	return st
end

local function sample()
	return stub({
		profile("muerta", 5, 1, 4, {2, 1, 0}, {20, 12, 8}, {run_row("loss", 9, 6, 1500, 100), run_row("win", 15, 14, 1700, 200)}),
		profile("invoker", 5, 3, 4, {3, 3, 0}, {30, 5, 1, 2}, {run_row("loss", 15, 10, 1680, 300)}),
		profile("shredder", 3, 1, 0, {0, 0, 0}, {}, {run_row("win", 6, 1, 600, 50)}),
		profile("lina", 7, 0, 21, {0, 0, 1}, {}, {run_row("loss", 4, 0, 29, 10)}),
	})
end

check("page, navigation and texts in English", function()
	local m = sample()
	m.current = {hero = "npc_dota_hero_muerta", difficulty = 5}
	local s = world({memory = m})
	eq(s.P.memory, "Memory & Stats", "page name")
	eq(s.groups[s.P.main .. "/Navigation"], nil, "links that repeat the tabs")
	eq(s.groups[s.P.service .. "/Play Style"], nil, "second fight style control")
	assert(s.w("Learn From Runs").tip:gsub("%s+", " "):find("The changes are small.", 1, true), "memory tooltip")
	eq(s.w("Learn From Runs").default, false, "memory default")
	eq(s.w("Memory Status").text, "Muerta D5 · 5 runs")
	eq(s.w("Memory Crowd").text, "Crowd 2/3: 12% smaller packs")
	eq(s.w("Memory Exit").text, "Exit 1/3: 1.25 s earlier")
	eq(s.w("Memory Boss").text, "Boss 0/3")
	eq(s.w("Memory Effect").text, "Memory is off")
	eq(s.w("Stats Total").text, "Won 5 of 34 (15%)")
	eq(s.w("Stats Deaths").text, "31 deaths · mostly: surrounded")
	eq(s.w("Top Hero 1").text, "Lina D7 · won 0 of 21")
	eq(s.w("Top Hero 2").text, "Invoker D5 · won 3 of 7")
	eq(s.w("Top Hero 2").tip, "43% won, best round 15")
	eq(s.w("Top Hero 4").text, "Timbersaw D3 · won 1 of 1")
	eq(s.w("Top Hero 5").visible, false, "unused hero row")
	eq(s.w("Last Run 1").text, "Lost · Invoker D5")
	eq(s.w("Last Run 1").tip, "Round 15 · deaths 10 · 28 min")
	eq(s.w("Last Run 4").text, "Won · Timbersaw D3")
	eq(s.w("Last Run 4").tip, "Round 6 · deaths 1 · 10 min")
	eq(s.w("Last Run 5").text, "Lost · Lina D7")
	s.w("Learn From Runs").v = true
	assert(m.enabled() == true, "switch not connected")
	s.frame()
	eq(s.w("Memory Effect").text, "Starts with the next run")
end)

check("texts in Russian with plurals", function()
	local m = sample()
	local s = world({memory = m, ru = true})
	eq(s.P.memory, "Память и статистика", "page name")
	eq(s.w("Memory Status").text, "Invoker D5 · 7 игр", "falls back to the last run")
	eq(s.w("Memory Crowd").text, "Толпа 3/3: пачки меньше на 18%")
	eq(s.w("Memory Exit").text, "Выход 3/3: раньше на 3,75 с")
	eq(s.w("Memory Boss").text, "Босс 0/3")
	eq(s.w("Memory Effect").text, "Память выключена")
	assert(s.w("Memory Exit").tip:find("Жадина", 1, true), "greedy style note")
	eq(s.w("Stats Total").text, "Побед 5 из 34 (15%)")
	eq(s.w("Stats Deaths").text, "Смертей 31 · чаще: окружение")
	eq(s.w("Last Run 1").text, "Поражение · Invoker D5")
	eq(s.w("Last Run 1").tip, "Раунд 15 · смертей 10 · 28 мин")
	eq(s.w("Last Run 2").text, "Победа · Muerta D5")
	assert(s.w("Learn From Runs").tip:gsub("%s+", " "):find("Изменения небольшие.", 1, true), "memory tooltip")
	s.w("Learn From Runs").v = true
	s.frame()
	eq(s.w("Memory Effect").text, "Начнёт со следующей игры")
	m.unrecorded = true
	s.frame()
	eq(s.w("Memory Effect").text, "Включите «Записывать забеги»")
	m.unrecorded = nil
	for n, word in pairs({[1] = "1 игра", [2] = "2 игры", [5] = "5 игр", [11] = "11 игр", [14] = "14 игр", [21] = "21 игра", [22] = "22 игры", [112] = "112 игр"}) do
		m.list = {profile("lina", 5, n, 0, {0, 0, 2}, {}, {run_row("win", 5, 0, 60, 1)})}
		m.revision = m.revision + 1
		s.frame()
		eq(s.w("Memory Status").text, "Lina D5 · " .. word)
	end
	eq(s.w("Memory Boss").text, "Босс 2/3: осторожно до 51% HP")
	eq(s.w("Stats Deaths").text, "Смертей 0", "no cause without deaths")
end)

check("every page widget has a title and wrapped tooltip", function()
	for _, ru in ipairs({false, true}) do
		local s = world({memory = sample(), ru = ru})
		for _, name in ipairs({"Run Memory", "Run Statistics", "Emergency Stop"}) do
			local g = s.groups[(name == "Emergency Stop" and s.P.main or s.P.service) .. "/" .. name]
			assert(g and g.text, name .. " has no title")
			for id, w in pairs(g.items) do
				assert(w.text or not w.visible, id .. " has no title")
				if w.kind ~= "label" then assert(w.tip, id .. " has no tooltip") end
				for line in ((w.tip or "") .. "\n"):gmatch("(.-)\n") do assert(utf8.len(line) <= 70, id .. " tooltip not wrapped") end
				if not ru then assert(not (w.text or "" .. (w.tip or "")):find("[\208\209]"), id .. " Russian text in English") end
			end
		end
	end
end)

check("page labels are short enough for the panel", function()
	for _, ru in ipairs({false, true}) do
		local m = sample()
		m.list[#m.list + 1] = profile("legion_commander", 5, 9, 90, {3, 3, 3}, {0, 0, 0, 900}, {run_row("loss", 15, 99, 5000, 900)})
		m.current = {hero = "npc_dota_hero_legion_commander", difficulty = 5}
		local s = world({memory = m, ru = ru})
		s.w("Learn From Runs").v = true
		local function sweep()
			for _, name in ipairs({"Run Memory", "Run Statistics"}) do
				for id, w in pairs(s.groups[s.P.service .. "/" .. name].items) do
					assert(not w.text or utf8.len(w.text) <= 36, id .. " is cut: " .. w.text)
				end
			end
		end
		s.frame()
		sweep()
		m.unrecorded = true
		s.click("Forget All")
		sweep()
		m.loaded = false
		s.frame(5)
		sweep()
	end
end)

check("effect follows the frozen levels of the current run", function()
	local m = sample()
	m.current = {hero = "npc_dota_hero_muerta", difficulty = 5}
	local s = world({memory = m})
	s.w("Learn From Runs").v = true
	s.frame()
	eq(s.w("Memory Effect").text, "Starts with the next run", "note before a run")
	m.frozen = {crowd = 1, exit = 0, boss = 3}
	s.frame()
	eq(s.w("Memory Effect").text, "Active in this run", "run start without a revision change")
	eq(s.w("Memory Crowd").text, "Crowd 1/3: 6% smaller packs")
	eq(s.w("Memory Exit").text, "Exit 0/3")
	eq(s.w("Memory Boss").text, "Boss 3/3: careful below 54% HP")
	s.click("Forget Hero")
	s.click("Forget Hero")
	eq(s.w("Memory Status").text, "Muerta D5 · 5 runs")
	eq(s.w("Memory Crowd").text, "Crowd 1/3: 6% smaller packs", "after a reset in the run")
	m.frozen = nil
	s.frame()
	eq(s.w("Memory Effect").text, "The bot plays as usual")
	eq(s.w("Memory Crowd").text, "Crowd 0/3", "reset levels after the run")
	m.current, m.frozen = {hero = "npc_dota_hero_bex_dc", difficulty = 4}, {crowd = 0, exit = 0, boss = 0}
	m.revision = m.revision + 1
	s.frame()
	eq(s.w("Memory Status").text, "Bex D4 · 0 runs", "first run of a hero")
end)

check("no history and unfinished import", function()
	local s = world({memory = stub()})
	eq(s.w("Memory Status").text, "No runs yet")
	eq(s.w("Stats Total").text, "No runs yet")
	for _, id in ipairs({"Memory Crowd", "Memory Exit", "Memory Boss", "Stats Deaths", "Stats Difficulty", "Top Hero 1", "Last Run 1"}) do eq(s.w(id).visible, false, id) end
	local m = sample()
	m.loaded = false
	s = world({memory = m})
	eq(s.w("Memory Status").text, "Old runs load in the Dota menu")
	eq(s.w("Memory Effect").visible, false, "effect while reading")
	eq(s.w("Top Hero 1").visible, false, "partial statistics shown")
	s.click("Forget Hero")
	eq(s.w("Forget Hero").text, "Old runs load in the Dota menu")
	s.click("Forget Hero")
	eq(#m.resets, 0, "reset during import")
	s.ingame = false
	s.frame()
	eq(s.w("Memory Status").text, "Reading old runs…", "in the main menu")
	eq(s.w("Stats Total").text, "Reading old runs…", "in the main menu")
	m.loaded = true
	s.frame(5)
	eq(s.w("Forget Hero").text, "Forget lessons for this hero")
	eq(s.w("Memory Effect").visible, true, "effect after import")
	eq(s.w("Top Hero 1").visible, true, "statistics after import")
end)

check("difficulty filter affects the hero list only", function()
	local s = world({memory = sample()})
	local before = s.w("Stats Total").text
	s.w("Stats Difficulty").v = 3
	s.frame()
	eq(s.w("Top Hero 1").text, "Timbersaw D3 · won 1 of 1")
	eq(s.w("Top Hero 2").visible, false, "second row")
	s.w("Stats Difficulty").v = 6
	s.frame()
	eq(s.w("Top Hero 1").text, "Lina D7 · won 0 of 21")
	s.w("Stats Difficulty").v = 1
	s.frame()
	eq(s.w("Top Hero 1").text, "No runs at this difficulty")
	eq(s.w("Top Hero 1").visible, true, "empty filter note")
	eq(s.w("Stats Total").text, before, "totals")
	eq(s.w("Last Run 1").visible, true, "last runs")
end)

check("labels refresh only on a change and with the menu open", function()
	local m = sample()
	local s = world({memory = m})
	writes, m.reads = 0, 0
	for _ = 1, 200 do s.frame(0.3) end
	eq(writes, 0, "menu writes without a change")
	eq(m.reads, 0, "statistics rebuilt without a change")
	m.list[1].levels.crowd = 3
	m.revision, s.opened = m.revision + 1, false
	for _ = 1, 20 do s.frame(0.3) end
	eq(writes, 0, "writes with the menu closed")
	s.opened = true
	s.frame(0.3)
	eq(m.reads, 1, "one rebuild")
	m.revision = m.revision + 1
	s.frame(0.1)
	eq(m.reads, 1, "rebuild faster than 0.25 s")
	s.frame(0.2)
	eq(m.reads, 2, "second rebuild")
	eq(writes, 0, "unchanged texts written again")
	m.list[2].wins = 4
	m.revision = m.revision + 1
	s.frame()
	eq(writes, 3, "only status, total and one hero row change")
end)

check("reset needs a second click within four seconds", function()
	local m = sample()
	local s = world({memory = m})
	local forget, erase = s.w("Forget Hero"), s.w("Forget All")
	s.click("Forget Hero")
	eq(forget.text, "Click again to confirm")
	eq(#m.resets, 0, "one click resets")
	s.frame(3.9)
	eq(forget.text, "Click again to confirm", "expired too early")
	s.frame(0.3)
	eq(forget.text, "Forget lessons for this hero", "title after expiry")
	s.click("Forget Hero")
	s.clock = s.clock + 4
	s.click("Forget Hero")
	eq(#m.resets, 0, "late second click resets")
	s.clock = s.clock + 1
	s.click("Forget Hero")
	eq(table.concat(m.resets, ","), "invoker_d5")
	eq(forget.text, "Forget lessons for this hero", "title after reset")
	eq(s.w("Stats Total").text, "Won 5 of 34 (15%)", "statistics after a hero reset")
	s.click("Forget Hero")
	s.click("Forget All")
	eq(forget.text, "Forget lessons for this hero", "other button keeps the first armed")
	eq(erase.text, "Click again to confirm")
	s.click("Forget Hero")
	eq(#m.resets, 1, "armed state survived the other button")
	s.click("Forget All")
	s.click("Forget All")
	eq(table.concat(m.resets, ","), "invoker_d5,all")
	eq(s.w("Stats Total").text, "No runs yet")
	eq(s.w("Last Run 1").visible, false, "last runs after erase")
	s.click("Forget Hero")
	s.click("Forget Hero")
	eq(#m.resets, 2, "reset without a profile")
end)

check("a hero change between the clicks asks again", function()
	local m = sample()
	local s = world({memory = m})
	s.click("Forget Hero")
	m.current, m.revision = {hero = "npc_dota_hero_muerta", difficulty = 5}, m.revision + 1
	s.click("Forget Hero")
	eq(#m.resets, 0, "another hero was reset")
	s.click("Forget Hero")
	eq(table.concat(m.resets, ","), "muerta_d5")
end)

local function press(s)
	local key = s.w("Emergency Stop Key")
	key.pressed = true
	s.frame(0.01)
	key.pressed = false
end
local function never_on(s)
	for _, v in ipairs(s.P.bot_ui.enable.sets) do assert(v == false, "the key turned autoplay on") end
end

check("emergency stop while running, paused and off", function()
	for _, case in ipairs({{true, true}, {true, false}, {false, false}}) do
		for _, opened in ipairs({true, false}) do
			local s = world({memory = sample()})
			s.P.bot_ui.enable.v, s.shared.run.on, s.shared.sp_on, s.opened = case[1], case[2], case[2], opened
			s.w("Emergency Stop Key").v = 90
			press(s)
			eq(s.P.bot_ui.enable:Get(), false, "autoplay")
			eq(s.shared.run.on, false, "run.on")
			eq(s.shared.sp_on, false, "sp_on")
			eq(s.shared.halted, true, "halted")
			eq(#s.P.bot_ui.enable.sets, case[1] and 1 or 0, "writes to Enable")
			press(s)
			never_on(s)
			eq(s.P.bot_ui.enable:Get(), false, "second press")
		end
	end
end)

check("emergency stop guards", function()
	local s = world({memory = sample()})
	s.P.bot_ui.enable.v = true
	eq(s.w("Emergency Stop Key").default, 0, "default key")
	press(s)
	eq(s.P.bot_ui.enable:Get(), true, "unbound key fired")
	s.w("Emergency Stop Key").v = 90
	s.frame()
	eq(s.P.bot_ui.enable:Get(), true, "fired without a press")
	s.captured = true
	press(s)
	eq(s.P.bot_ui.enable:Get(), true, "fired while typing")
	eq(s.shared.halted, nil, "halted without a stop")
	s.captured, s.popup = false, true
	press(s)
	eq(s.P.bot_ui.enable:Get(), false, "a popup blocks the stop")
	eq(s.shared.halted, true, "stop with a popup")
	for _, word in ipairs({"chat", "shop", "console", "Manual play"}) do assert(s.w("Emergency Stop Key").tip:gsub("%s+", " "):find(word, 1, true), "tooltip without " .. word) end
	s.P.bot_ui.enable.v, s.shared.halted, s.popup, s.ingame = true, nil, false, false
	press(s)
	eq(s.P.bot_ui.enable:Get(), false, "stop in the main menu")
	eq(s.shared.halted, nil, "a stop outside a match must not mute the next one")
	s.ingame = true
	press(s)
	eq(s.shared.halted, true, "control")
	s.page.OnGameEnd()
	eq(s.shared.halted, nil, "match end")
end)

check("quick start releases the manual setup after a stop", function()
	local s = world({memory = sample()})
	local synced = 0
	local body = region("local function setup(force)", "local function setup(force)", "\nauto:SetCallback") .. "\nreturn setup"
	local bot = s.P.bot_ui
	bot.enable.v, bot.manual_dodge.v = false, true
	local setup = s.run(body, {stopped = false, next_setup = 0, auto = widget("switch", "", true), bot = bot, combo = s.P.combo_ui, shared = s.shared,
		playing = function() return false end, release_setup = function() synced = synced - 1 end, sync_native = function() synced = synced + 1 end,
		hero_setup = function() end, display_name = function() end})
	setup(true)
	eq(synced, 1, "control: manual setup")
	local shown = s.groups[s.P.main .. "/Quick start"].items["Run status"]
	s.quick.OnFrame()
	eq(shown.text, "Manual · dodger", "control: status")
	s.shared.halted = true
	setup(true)
	eq(synced, 0, "manual setup kept after a stop")
	s.clock = s.clock + 1
	s.quick.OnFrame()
	eq(shown.text, "Stopped by key", "status after a stop")
	s.groups[s.P.main .. "/Quick start"].items["Manual run"].cb()
	eq(shown.text, "Manual · dodger", "status after Manual play")
	eq(s.shared.halted, nil, "Manual play must wake the dodger again")
end)

check("autoplay body stays silent after a stop until Enable", function()
	local calls, shared = {}, {halted = true}
	local enable = widget("switch", "", false)
	local function rec(name) return function(v) calls[name] = (calls[name] or 0) + 1 calls[name .. "_v"] = v end end
	local function noop() end
	local env = setmetatable({fight = {largo_results = noop}, run = {}, shared = shared, set_task = noop, plates = {interact = {cancel = rec("cancel")}},
		ui = {enable = enable, manual_dodge = widget("switch", "", true), key = widget("bind", "", 0)}, in_mode = function() return false end,
		ext = {custom = function() return true end, release_manual = rec("release_manual"), release_dodge = rec("release_dodge"),
			chg_dodger = rec("chg_dodger"), manual_dodge = rec("manual_dodge")}}, {__index = _G})
	local head = "local function selfplay_on_update_body()\n"
	local body = assert(load(region(head, head, "\tlocal hero = Heroes.GetLocal()\n") .. "end\nreturn selfplay_on_update_body", "body", "t", env))()
	body()
	eq(calls.manual_dodge, nil, "manual dodge after a stop")
	eq(calls.release_dodge, 1, "dodge not released")
	eq(calls.chg_dodger_v, false, "Umbrella dodger not restored")
	eq(calls.cancel, 1, "interaction not cancelled")
	shared.halted = nil
	body()
	eq(calls.manual_dodge, 1, "control: manual dodge")
	shared.halted, enable.v = true, true
	body()
	eq(shared.halted, nil, "Enable does not clear the stop")
end)

check("captain finisher sends nothing after a stop", function()
	local shared, holds = {halted = true}, 0
	local code = "local charging, next_check, last_cast = true, 0, 0\nlocal sniper = {}\n"
		.. region("function sniper.OnUpdate()", "function sniper.OnUpdate()", "\nreturn sniper") .. "\nreturn sniper"
	local env = setmetatable({shared = shared, Heroes = {GetLocal = function() return {} end}, hold_charge = function() holds = holds + 1 return true end,
		Engine = {GetLevelNameShort = function() error("ran past the guard") end}}, {__index = _G})
	assert(load(code, "sniper", "t", env))().OnUpdate()
	eq(holds, 0, "charge still aimed")
	shared.halted = nil
	assert(load(code, "sniper", "t", env))().OnUpdate()
	eq(holds, 1, "control")
end)

local function shown(g)
	local out = {}
	for _, id in ipairs(g.order) do if g.items[id].visible then out[#out + 1] = id end end
	return table.concat(out, ", ")
end
local TUCKED = {pt_abuse = {"Power Treads Abuse", "Use Items", true}, ally_wind = {"Wind Waker Ally Lift", "Use Items", false},
	box_eul = {"Eul Before Box", "Use Items", true}, meteor_auto = {"Meteor Hammer auto-use", "Use Items", false},
	chicken = {"Focus Bonus Chicken", "Fight", false}, arena_tactics = {"Arena Tactics", "Fight", false}, exp_tactics = {"Ported Tactics", "Fight", false}}

check("fight page is short, rare switches live in the gears", function()
	local s = world({memory = sample()})
	local tasks = s.groups[s.P.fight .. "/What It Does"]
	eq(shown(tasks), "Fight, Combat Style, Use Items")
	s.P.all:Set(true)
	s.P.sync_folds()
	eq(shown(tasks), "Fight, Combat Style, Use Items, Level Spells, Party Roles")
	for key, t in pairs(TUCKED) do
		local w = s.P.bot_ui[key]
		eq(w, tasks.items[t[2]].gear.items[t[1]], key .. " is not in the gear")
		eq(w.v, t[3], key .. " default")
		assert(w.visible and w.text and w.tip, key .. " has no title")
	end
	eq(s.P.bot_ui.ported_extra:Get(), true, "current behaviour must stay on")
	for _, k in ipairs({"dc_engage_gate_ui", "dc_brain_only_ui", "dc_channel_guard_ui"}) do eq(s.shared[k], nil, k .. " still switchable") end
	eq(s.P.bot_ui.uni_unstick.visible, false, "wall detour does nothing while Umbrella plays the minigames")
	s.P.bot_ui.native_games.v = false
	s.P.sync_folds()
	eq(s.P.bot_ui.uni_unstick.visible, true, "wall detour hidden when it works")
end)

check("saved values move into the gears once and later changes stay", function()
	local groups = {}
	local old = new_group("What It Does")
	for _, t in pairs(TUCKED) do old:Switch(t[1], not t[3]) end
	groups["Fight/What It Does"] = old
	local s = world({memory = sample(), groups = groups})
	for key, t in pairs(TUCKED) do
		eq(s.P.bot_ui[key]:Get(), not t[3], key .. " lost the saved value")
		eq(old.items[t[1]].visible, false, key .. " shown twice")
		s.P.bot_ui[key]:Set(t[3])
		eq(old.items[t[1]].v, t[3], key .. " not kept in step")
	end
end)

check("saved combat style names are not renamed", function()
	eq(table.concat(world({memory = sample()}).P.bot_ui.fight_style.list, "|"), "a|b|c", "control: list comes from the texts")
	local code = region("fight_style_modes = {\"Старый", "fight_style_modes = {\"Старый", "}")
	eq(code, 'fight_style_modes = {"Старый (аккуратный)", "Нынешний (агрессивный)", "Жадина (Greedy)"')
end)

check("shop page shows a setting only where it works", function()
	local s = world({memory = sample()})
	local ui = s.P.shop_ui
	eq(ui.kunkka_sabre, ui.item_rules.gear.items["Kunkka Echo Sabre"], "hero rule is not in the gear")
	local head = "\tPAGES.reveal(ui.shop_mode, {ui.next_boss}"
	s.run(region(head, head, "\n\n\tlocal dbg_menu"), {PAGES = s.P, ui = ui})
	eq(ui.refresh_stats.visible, false, "rare setting shown in the short menu")
	eq(ui.bp_src.visible, true, "build choice is hidden in the short menu")
	s.P.all:Set(true)
	for mode, want in pairs({[0] = "false true", [1] = "false true", [2] = "true true", [3] = "true false", [5] = "true true"}) do
		ui.shop_mode.v = mode
		s.P.sync_folds()
		eq(tostring(ui.next_boss.visible) .. " " .. tostring(ui.survivability.visible), want, "purchase mode " .. mode)
	end
end)

check("page tolerates a missing memory module", function()
	local s = world({})
	eq(next(s.page), nil, "module must be empty")
	eq(s.groups[s.P.service .. "/Run Memory"], nil, "group created")
end)

check("page never writes to the journal or another script section", function()
	local s = world({memory = sample()})
	s.click("Forget All")
	s.click("Forget All")
	for k in pairs(s.cfg) do assert(k:find("^dc_pilot/quick_start") or k == "dc_menu/hearts" or k == "dc_menu/page_lang", "wrote " .. k) end
	local body = module_src("memory_page")
	assert(not body:find("io.", 1, true) and not body:find("enable:Set(true)", 1, true), "file access or autoplay start in the page")
end)

assert(#failed == 0, "\n" .. table.concat(failed, "\n"))
print("memory page OK")
