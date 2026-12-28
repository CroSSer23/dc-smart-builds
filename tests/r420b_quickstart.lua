local f = assert(io.open(assert(arg[1]), "rb"))
local src = f:read("a"):gsub("\r\n", "\n")
f:close()
local function region(anchor, first, last)
	local a = assert(src:find(anchor, 1, true), anchor)
	local i = assert(src:find(first, a, true), first)
	local j = assert(src:find(last, i + #first, true), last)
	return src:sub(i, j - 1)
end
local function strict(env)
	return setmetatable(env, {__index = _G, __newindex = function(_, k) error("global write " .. tostring(k), 2) end})
end
local failed = {}
local function check(name, fn)
	local ok, err = pcall(fn)
	if not ok then failed[#failed + 1] = name .. ": " .. tostring(err) end
end
local function yes() return true end

local group
local function widget(kind, id, v)
	local w = {kind = kind, id = id, v = v, visible = true}
	function w:Get() return self.v end
	function w:Set(x) if not self.locked then self.v = x end end
	function w:ForceLocalization(s) self.text = s end
	function w:ToolTip(s) self.tip = s end
	function w:Visible(b) self.visible = b end
	function w:SetCallback(cb) self.cb = cb end
	function w:Icon() end
	return w
end
local function bind(code)
	local w = widget("bind", "", code)
	function w:Buttons() return self.v, 0 end
	return w
end
function group(name)
	local g = {name = name, items = {}}
	local function add(kind, id, v)
		local w = widget(kind, id, v)
		g.items[id] = w
		return w
	end
	function g:Find(id) return self.items[id] end
	function g:Switch(id, d) return add("switch", id, d) end
	function g:Label(id) return add("label", id) end
	function g:Button(id) return add("button", id) end
	function g:Combo(id, list, d) local w = add("combo", id, d) w.list = list return w end
	function g:ForceLocalization(s) self.text = s end
	return g
end

local QS = '__modules[#__modules + 1] = {"quick_start", (function()\n'
local function hero_key(name, id) return table.concat({"Heroes", "Hero List", name, "Main Settings", "Hero Settings", id}, "|") end
local function quick(o)
	o = o or {}
	local body = region(QS, QS, "\nend)()}\n") .. "\nend)()}\n"
	local function sw(v) return widget("switch", "", v) end
	local groups = {}
	local P = {is_ru = false, service = "svc", start = group("Quick start"), brief = function() end}
	local cfg = o.cfg or {}
	function P.group(page, name)
		local k = page .. "/" .. name
		groups[k] = groups[k] or group(name)
		return groups[k]
	end
	P.bot_ui = {enable = sw(o.enable ~= false), key = bind(70), manual_dodge = sw(o.manual == true), status = sw(false), yield_manual = sw(false),
		fight = sw(o.fight ~= false), items = sw(true), objectives = sw(false), level = sw(false), sideshows = sw(true), native_games = sw(true)}
	P.pick_ui = {auto_pick = sw(true), ready = sw(true), farm = sw(true), unlock = widget("combo", "", 2), priority = widget("combo", "", 3)}
	P.shop_ui = {enable = sw(true), adaptive = sw(false), bp_src = widget("combo", "", 0), shop_mode = widget("combo", "", 0), auto_pin = sw(false)}
	P.ach_ui = {relics = sw(false), souvenirs = sw(false)}
	P.combo_ui = {enable = sw(o.combo == true), key = bind(65)}
	local st = {playing = o.playing ~= false, ingame = true, level = "camp", state = 5, clock = 0, logs = {},
		hero = {unit = o.unit or "npc_dota_hero_skeleton_king"}, writes = {}}
	local shared = {dodger_mode_ui = widget("combo", "", 0), autoplay_state = function() return st.playing and P.bot_ui.enable:Get() end}
	local umb = {}
	local function put(w, ...) umb[table.concat({...}, "|")] = w return w end
	local function switch_at(v, ...) return put(widget("switch", select(-1, ...), v), ...) end
	switch_at(true, "Miscellaneous", "Other", "Auto Pick", "Auto Pick & Ban", "Auto Pick", "Enable")
	switch_at(true, "Miscellaneous", "In Game", "Armlet Abuse", "Main", "Armlet Abuse", "Enable")
	switch_at(true, "Miscellaneous", "Other", "Dark Carnival", "Main", "Meta", "Shop Recommendations")
	switch_at(false, "Miscellaneous", "Other", "Dark Carnival", "Main", "General", "Enable Dark Carnival")
	for _, id in ipairs({"Cannonball Auto Fire", "Collect Unicycle Race Rewards", "Mystery Boxes Auto Open",
		"Mystery Boxes Reveal", "Rolling Globe Helper", "Tightrope Helper", "Unicycle Race Helper"}) do
		switch_at(false, "Miscellaneous", "Other", "Dark Carnival", "", "Minigames Helpers", id)
	end
	local heroes = o.heroes or {["Wraith King"] = {["Auto Combo"] = true, Enable = true}}
	for name, ws in pairs(heroes) do
		for id, v in pairs(ws) do
			local w = type(v) == "number" and bind(v) or widget("switch", id, v)
			umb[hero_key(name, id)] = w
		end
	end
	local mods = {}
	local env = {
		__modules = mods, __tipwrap = function(s) return s end,
		__require = function(n) if n == "assets.dc_menu" then return P end if n == "assets.dc_shared" then return shared end error(n) end,
		Menu = {Find = function(...) return umb[table.concat({...}, "|")] end, Opened = yes},
		Engine = {IsInGame = function() return st.ingame end, GetLevelNameShort = function() return st.level end},
		GameRules = {GetGameState = function() return st.state end},
		Heroes = {GetLocal = function() return st.hero end},
		NPC = {GetUnitName = function(h) return h and h.unit end},
		Enum = {GameState = {DOTA_GAMERULES_STATE_HERO_SELECTION = 2, DOTA_GAMERULES_STATE_STRATEGY_TIME = 3, DOTA_GAMERULES_STATE_GAME_IN_PROGRESS = 5},
			ButtonCode = {KEY_F7 = 70, KEY_SPACE = 65, KEY_FIRST = 0}},
		Log = {Write = function(s) st.logs[#st.logs + 1] = s end},
		os = {clock = function() return st.clock end},
		Config = {ReadString = function(c, k, d) return cfg[c .. "/" .. k] or d end,
			WriteString = function(c, k, v)
				cfg[c .. "/" .. k] = v
				if o.on_write then o.on_write(c .. "/" .. k, v) end
			end},
	}
	assert(load(body, "r420b", "t", strict(env)))()
	local M = assert(mods[1] and mods[1][1] == "quick_start" and mods[1][2], "quick_start module not registered")
	local function hw(name, id) return umb[hero_key(name, id)] end
	local function tick() st.clock = st.clock + 1 M.OnUpdate() end
	return {M = M, P = P, st = st, cfg = cfg, umb = umb, hw = hw, tick = tick, compat = groups["svc/Compatibility"], panel = P.start,
		armlet = umb["Miscellaneous|In Game|Armlet Abuse|Main|Armlet Abuse|Enable"],
		master = umb["Miscellaneous|Other|Dark Carnival|Main|General|Enable Dark Carnival"]}
end
local KEY = "dc_pilot/quick_start_combo"
local function held(q) return q.cfg[KEY] or "" end

check("autoplay start pauses Umbrella hero Auto Combo and saves it first", function()
	local seen
	local q
	q = quick({on_write = function(k, v)
		if k == KEY and v:find("Wraith King=Auto Combo", 1, true) and seen == nil then seen = q.hw("Wraith King", "Auto Combo").v end
	end})
	q.M.OnGameRulesStateChange()
	assert(q.hw("Wraith King", "Auto Combo").v == false, "Auto Combo not paused while the bot plays")
	assert(q.hw("Wraith King", "Enable").v == true, "profile Enable touched although Auto Combo is a switch")
	assert(held(q) == "Wraith King=Auto Combo", "pause not persisted: " .. held(q))
	assert(seen == true, "pause saved after the switch was written, a crash would lose it")
	assert(q.master.v == true and q.armlet.v == false, "control: native setup not applied")
end)

check("display names follow the Umbrella hero list", function()
	local q = quick({unit = "npc_dota_hero_shredder_dc", heroes = {Timbersaw = {["Auto Combo"] = true}}})
	q.M.OnGameRulesStateChange()
	assert(q.hw("Timbersaw", "Auto Combo").v == false, "alias or _dc suffix not resolved")
	q = quick({unit = "npc_dota_hero_dark_willow", heroes = {["Dark Willow"] = {["Auto Combo"] = true}}})
	q.M.OnGameRulesStateChange()
	assert(q.hw("Dark Willow", "Auto Combo").v == false, "title case name not resolved")
end)

check("profile Enable is used when Auto Combo is not a switch", function()
	local q = quick({heroes = {["Wraith King"] = {["Auto Combo"] = 65, Enable = true}}})
	q.M.OnGameRulesStateChange()
	assert(q.hw("Wraith King", "Auto Combo").v == 65, "a boolean was written to a bind")
	assert(q.hw("Wraith King", "Enable").v == false, "profile Enable not paused")
	assert(held(q) == "Wraith King=Enable", "Enable pause not persisted: " .. held(q))
	q.st.playing = false
	q.tick()
	assert(q.hw("Wraith King", "Enable").v == true and held(q) == "", "profile Enable not restored on pause")
	q = quick({heroes = {["Wraith King"] = {Enable = true}}})
	q.M.OnGameRulesStateChange()
	assert(q.hw("Wraith King", "Enable").v == false, "missing Auto Combo did not fall back to Enable")
end)

check("release, stop and setup off restore the hero profile", function()
	local q = quick()
	q.M.OnGameRulesStateChange()
	assert(q.hw("Wraith King", "Auto Combo").v == false, "control: not paused")
	q.panel.items["Release controls"].cb()
	assert(q.hw("Wraith King", "Auto Combo").v == true and held(q) == "", "Release controls left Auto Combo off")
	for _, ev in ipairs({"OnGameEnd", "OnPreReload", "setup off"}) do
		q = quick()
		q.M.OnGameRulesStateChange()
		assert(q.hw("Wraith King", "Auto Combo").v == false, "control: not paused before " .. ev)
		if ev == "setup off" then
			local a = q.compat.items["Automatic setup"]
			a.v = false
			a.cb()
		else
			q.M[ev]()
		end
		assert(q.hw("Wraith King", "Auto Combo").v == true and held(q) == "", ev .. " left Auto Combo off")
	end
	q = quick()
	q.M.OnGameRulesStateChange()
	q.st.ingame = false
	q.tick()
	assert(q.hw("Wraith King", "Auto Combo").v == true, "leaving the match left Auto Combo off")
end)

check("manual play with our combo pauses the profile", function()
	local q = quick({enable = false, playing = false, manual = true, combo = true})
	q.M.OnGameRulesStateChange()
	assert(q.hw("Wraith King", "Auto Combo").v == false, "manual dodge and combo did not pause Umbrella combo")
	assert(q.armlet.v == true and q.master.v == false, "manual play changed autoplay-only switches")
	q.P.combo_ui.enable.v = false
	q.tick()
	assert(q.hw("Wraith King", "Auto Combo").v == true, "turning our combo off did not restore Umbrella combo")
end)

check("negative controls", function()
	local q = quick({playing = false})
	q.M.OnGameRulesStateChange()
	assert(q.hw("Wraith King", "Auto Combo").v == true and held(q) == "", "paused while not playing")
	q = quick({enable = false, playing = false, manual = true, combo = false})
	q.M.OnGameRulesStateChange()
	assert(q.hw("Wraith King", "Auto Combo").v == true, "paused in manual play without our combo")
	q = quick({fight = false})
	q.M.OnGameRulesStateChange()
	assert(q.hw("Wraith King", "Auto Combo").v == true, "paused while Cast Spells is off")
	assert(q.master.v == true, "control: setup not applied")
	q = quick()
	q.compat.items["Automatic setup"].v = false
	q.M.OnGameRulesStateChange()
	assert(q.hw("Wraith King", "Auto Combo").v == true, "paused with automatic setup off")
	q = quick({heroes = {["Wraith King"] = {["Auto Combo"] = false, Enable = true}}})
	q.M.OnGameRulesStateChange()
	assert(q.hw("Wraith King", "Enable").v == true and held(q) == "", "an already off Auto Combo was replaced by Enable")
	q.M.OnGameEnd()
	assert(q.hw("Wraith King", "Auto Combo").v == false, "restore turned on a combo the user had off")
	q = quick({heroes = {}})
	q.M.OnGameRulesStateChange()
	assert(held(q) == "", "recorded a profile that does not exist")
end)

check("switching heroes restores the previous profile", function()
	local q = quick({heroes = {["Wraith King"] = {["Auto Combo"] = true}, Zeus = {["Auto Combo"] = true}}})
	q.M.OnGameRulesStateChange()
	assert(q.hw("Wraith King", "Auto Combo").v == false, "control: not paused")
	q.st.hero = {unit = "npc_dota_hero_zuus"}
	q.tick()
	assert(q.hw("Wraith King", "Auto Combo").v == true, "previous hero left paused")
	assert(q.hw("Zeus", "Auto Combo").v == false and held(q) == "Zeus=Auto Combo", "new hero not paused: " .. held(q))
end)

check("unclean exit restores the profile on the next load", function()
	local cfg = {}
	local q = quick({cfg = cfg})
	q.M.OnGameRulesStateChange()
	assert(cfg[KEY] == "Wraith King=Auto Combo", "control: not saved")
	local q2 = quick({cfg = cfg, heroes = {["Wraith King"] = {["Auto Combo"] = false}}})
	q2.st.ingame = false
	q2.tick()
	assert(q2.hw("Wraith King", "Auto Combo").v == true and cfg[KEY] == "", "crash left Auto Combo off")
	local q3 = quick({cfg = {[KEY] = "Wraith King=Auto Combo"}, heroes = {}})
	q3.st.ingame = false
	q3.tick()
	assert(q3.cfg[KEY] == "Wraith King=Auto Combo", "pending restore dropped while the menu is missing")
	q3.umb[hero_key("Wraith King", "Auto Combo")] = widget("switch", "Auto Combo", false)
	q3.tick()
	assert(q3.hw("Wraith King", "Auto Combo").v == true and q3.cfg[KEY] == "", "late menu not restored")
end)

check("junk saved ids are ignored", function()
	local cfg = {[KEY] = "Wraith King=Bogus|Zeus=Enable|garbage|=Enable|Lina=Auto Combo=x"}
	local q = quick({cfg = cfg, heroes = {["Wraith King"] = {["Auto Combo"] = false, Bogus = false}, Zeus = {Enable = false},
		Lina = {["Auto Combo"] = false}}})
	q.st.ingame = false
	q.tick()
	assert(q.hw("Wraith King", "Bogus").v == false and q.hw("Wraith King", "Auto Combo").v == false, "junk id written")
	assert(q.hw("Lina", "Auto Combo").v == false, "malformed entry written")
	assert(q.hw("Zeus", "Enable").v == true, "valid saved id ignored")
	assert(cfg[KEY] == "", "junk kept: " .. tostring(cfg[KEY]))
	local q2 = quick({cfg = {}, heroes = {["Wraith King"] = {["Auto Combo"] = false}}})
	q2.st.ingame = false
	q2.tick()
	assert(q2.hw("Wraith King", "Auto Combo").v == false, "negative: switch changed with nothing saved")
end)

check("tooltip names the combo pause", function()
	local q = quick()
	local tip = q.compat.items["Automatic setup"].tip or ""
	assert(tip:find("combo", 1, true), "tooltip does not mention combo: " .. tip)
end)

assert(#failed == 0, "\n" .. table.concat(failed, "\n"))
print("r420b quickstart OK")
