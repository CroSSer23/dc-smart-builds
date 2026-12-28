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
local function run_chunk(code, env)
	return assert(load(code, "r420", "t", strict(env)))()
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
	function w:Gear(n) self.gear = group(n) return self.gear end
	return w
end
local function bind(code)
	local w = widget("bind", "", code)
	function w:Buttons() return self.v, 0 end
	return w
end
function group(name, log)
	local g = {name = name, items = {}, gears = {}}
	if log then log[#log + 1] = name end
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
	function g:Bind(id, d) return add("bind", id, d) end
	function g:ForceLocalization(s) self.text = s end
	function g:Gear(n) local gg = group(n) self.gears[n] = gg return gg end
	return g
end

check("Quick start is the first group and nothing repeats the tabs", function()
	local order = {}
	local loaders = {}
	local env = {__loaders = loaders, Menu = {
		Find = function() return nil end,
		Create = function(_, _, _, page, name) return group(name, order) end,
	}}
	run_chunk(region('__loaders["assets.dc_menu"] = function()', '__loaders["assets.dc_menu"] = function()', "\nreturn M\nend\n") .. "\nreturn M\nend\n", env)
	local M = loaders["assets.dc_menu"]()
	assert(M.start and M.start.name == "Quick start", "no Quick start panel group")
	assert(order[1] == "Quick start", "Quick start must be created first")
	for _, n in ipairs(order) do assert(n ~= "Navigation", "links that repeat the tabs") end
end)

local function export(anchor, first, last, field)
	local P = {}
	local ui = run_chunk(region(anchor, first, last) .. "\nreturn ui", {PAGES = P})
	assert(type(ui) == "table", "control: ui table not created")
	assert(P[field] == ui, field .. " not exported")
end
check("widget tables exported for the quick start panel", function()
	export('tasks:ForceLocalization(S.tasks)', "local ui = {}\n", "local function switch(group, id, default, icon, title, tip)", "bot_ui")
	export('local function group(name, title)\n\tlocal g = PAGES.group(PAGES.pick, name)', "local ui = {}\n", 'local pick_group = group("Hero Select", S.pick)', "pick_ui")
	export('local menu = PAGES.group(PAGES.shop, "Build Helper")', "local ui = {}\n", "do\n\tui.enable = menu:Find(\"Enable\")", "shop_ui")
	export('local ach_group, goals = PAGES.group(PAGES.pick, "Achievements"), PAGES.group(PAGES.goals, "Achievements")', "local ui = {}\n", "ui.souvenirs = ", "ach_ui")
	export('local menu = PAGES.group(PAGES.fight, "Combo")', "local ui = {}\n", "ui.enable = menu:Find(\"Enable\")", "combo_ui")
end)

check("dodger mode widget exported", function()
	local dm = widget("combo", "Dodger Mode", 0)
	local sh = {}
	run_chunk(region('local dmode_w = key_g:Find("Dodger Mode")', "shared.dodger_custom = function()", "shared.auto_dodge_v4 = "), {shared = sh, dmode_w = dm})
	assert(type(sh.dodger_custom) == "function", "control: dodger_custom missing")
	assert(sh.dodger_mode_ui == dm, "dodger mode widget not exported")
end)

check("combo spell list stays hidden while it is empty", function()
	local made
	local menu = {Find = function() return made end, MultiSelect = function(_, id, list)
		made = widget("multi", id)
		made.list = list
		function made:List() local out = {} for i, r in ipairs(self.list) do out[i] = r[1] end return out end
		function made:Update(l) self.list = l end
		return made
	end}
	local spells = {}
	local ui = {}
	local env = {ui = ui, menu = menu, S = {}, __tipwrap = tostring, CONFIG = "c", PAGES = {show = function(w, on) w:Visible(on) end},
		NPC = {GetUnitName = function() return "npc_dota_hero_axe" end}, Ability = {GetName = function(a) return a end},
		Config = {ReadInt = function() return 1 end},
		fight = {hero_spells = function() return spells end, spell_setting = function(n) return n, 1 end, spell_icon_path = function(n) return n end}}
	local first = 'ui.abilities = menu:Find("Combo Abilities")'
	local make = region(first, first, "\nlocal item_list = {}")
	run_chunk(make, env)
	assert(ui.abilities.visible == false, "empty expanded list is drawn over the next row")
	local fill = 'local shown = ""\n\nlocal function spell_allowed(name)'
	local refresh = run_chunk(region(fill, fill, "\nui.abilities:SetCallback(") .. "\nreturn refresh_abilities", env)
	refresh("hero")
	assert(ui.abilities.visible == false, "still empty")
	spells = {"axe_battle_hunger", "axe_culling_blade"}
	refresh("hero")
	assert(ui.abilities.visible == true and #ui.abilities:List() == 2, "spells are not shown")
	run_chunk(make, env)
	assert(ui.abilities.visible == true, "a filled list is hidden after a reload")
	spells = {}
	refresh("hero")
	assert(ui.abilities.visible == false, "emptied list is still drawn")
end)

check("Umbrella minigames switch lives in the sideshow gear", function()
	local objg = group("Objectives")
	local ui = {}
	local function switch(g, id, d, icon, title, tip)
		local w = g:Find(id) or g:Switch(id, d, icon)
		w:ForceLocalization(title)
		w:ToolTip(tip)
		return w
	end
	run_chunk(region('ui.optional = switch(objg, "Optional Objectives"', '\tui.sideshows = switch(objg, "Sideshows"', "\tui.uni_unstick = switch("),
		{ui = ui, objg = objg, switch = switch, S = {sideshows = "Minigames"}, language_code = "en"})
	assert(ui.sideshows and ui.sideshows.id == "Sideshows", "control: sideshows switch missing")
	assert(ui.native_games, "Umbrella Minigames switch missing")
	assert(ui.native_games.id == "Umbrella Minigames" and ui.native_games.v == true, "wrong id or default")
	assert(ui.native_games.text == "Use Umbrella minigames", "wrong label")
	local gear = ui.sideshows.gear
	assert(gear and gear.name == "Minigame Settings" and gear.items["Umbrella Minigames"] == ui.native_games, "not in the Minigame Settings gear")
	local found
	for _, w in pairs(objg.items) do if w == ui.native_games then found = true end end
	assert(not found, "switch must sit in the Minigame Settings gear, not the group")
end)

check("autoplay state mirrors enable and pause", function()
	local code = region("function shared.autoplay_state()", "function shared.autoplay_state()", "\nend\n") .. "\nend\n"
	local function st(en, armed, on)
		local sh = {}
		run_chunk(code, {shared = sh, ui = {enable = {Get = function() return en end}}, run = {armed = armed, on = on}})
		return sh.autoplay_state()
	end
	assert(st(true, false, false) == true, "not armed yet must count as playing")
	assert(st(true, true, true) == true, "running must count as playing")
	assert(st(true, true, false) == false, "paused must not count as playing")
	assert(st(false, false, false) == false, "disabled must not count as playing")
end)

local QS = '__modules[#__modules + 1] = {"quick_start", (function()\n'
local function quick(o)
	o = o or {}
	local body = region(QS, QS, "\nend)()}\n") .. "\nend)()}\n"
	local function sw(v) return widget("switch", "", v) end
	local groups = {}
	local P = {is_ru = false, service = "svc", start = group("Quick start"), brief = function() end}
	if o.no_panel then P.start = nil end
	local cfg = o.cfg or {}
	function P.group(page, name)
		local k = page .. "/" .. name
		groups[k] = groups[k] or group(name)
		return groups[k]
	end
	P.bot_ui = {enable = sw(false), key = bind(70), manual_dodge = sw(false), status = sw(false), yield_manual = sw(false),
		fight = sw(true), items = sw(true), objectives = sw(false), level = sw(false), sideshows = sw(true), native_games = sw(o.native ~= false)}
	P.pick_ui = {auto_pick = sw(true), ready = sw(true), farm = sw(true), unlock = widget("combo", "", 2), priority = widget("combo", "", 3)}
	P.shop_ui = {enable = sw(true), adaptive = sw(false), bp_src = widget("combo", "", 0), shop_mode = widget("combo", "", 0), auto_pin = sw(false)}
	P.ach_ui = {relics = sw(false), souvenirs = sw(false)}
	P.combo_ui = {enable = sw(false), key = bind(65)}
	local st = {playing = o.playing ~= false, ingame = true, level = "camp", state = 5, clock = 0, logs = {}}
	local shared = {dodger_mode_ui = widget("combo", "", 0), autoplay_state = function() return st.playing end}
	local umb = {}
	local function put(v, ...) umb[table.concat({...}, "|")] = widget("switch", select(-1, ...), v) end
	put(true, "Miscellaneous", "Other", "Auto Pick", "Auto Pick & Ban", "Auto Pick", "Enable")
	put(true, "Miscellaneous", "In Game", "Armlet Abuse", "Main", "Armlet Abuse", "Enable")
	put(true, "Miscellaneous", "Other", "Dark Carnival", "Main", "Meta", "Shop Recommendations")
	put(false, "Miscellaneous", "Other", "Dark Carnival", "Main", "General", "Enable Dark Carnival")
	for _, id in ipairs({"Cannonball Auto Fire", "Collect Unicycle Race Rewards", "Mystery Boxes Auto Open",
		"Mystery Boxes Reveal", "Rolling Globe Helper", "Tightrope Helper", "Unicycle Race Helper"}) do
		if id ~= o.absent then put(id == o.preset_on, "Miscellaneous", "Other", "Dark Carnival", "", "Minigames Helpers", id) end
	end
	local mods = {}
	local env = {
		__modules = mods, __tipwrap = function(s) return s end,
		__require = function(n) if n == "assets.dc_menu" then return P end if n == "assets.dc_shared" then return shared end error(n) end,
		Menu = {Find = function(...) return umb[table.concat({...}, "|")] end, Opened = yes},
		Engine = {IsInGame = function() return st.ingame end, GetLevelNameShort = function() return st.level end},
		GameRules = {GetGameState = function() return st.state end},
		Heroes = {GetLocal = function() return nil end},
		Enum = {GameState = {DOTA_GAMERULES_STATE_HERO_SELECTION = 2, DOTA_GAMERULES_STATE_STRATEGY_TIME = 3, DOTA_GAMERULES_STATE_GAME_IN_PROGRESS = 5},
			ButtonCode = {KEY_F7 = 70, KEY_SPACE = 65, KEY_FIRST = 0}},
		Log = {Write = function(s) st.logs[#st.logs + 1] = s end},
		os = {clock = function() return st.clock end},
		Config = {ReadString = function(c, k, d) return cfg[c .. "/" .. k] or d end,
			WriteString = function(c, k, v) cfg[c .. "/" .. k] = v end},
	}
	run_chunk(body, env)
	local M = assert(mods[1] and mods[1][1] == "quick_start" and mods[1][2], "quick_start module not registered")
	local compat = groups["svc/Compatibility"]
	local function u(...) return umb[table.concat({...}, "|")] end
	local helper = function(id) return u("Miscellaneous", "Other", "Dark Carnival", "", "Minigames Helpers", id) end
	return {M = M, P = P, st = st, shared = shared, compat = compat, panel = P.start, u = u, helper = helper, cfg = cfg, umb = umb,
		pick = u("Miscellaneous", "Other", "Auto Pick", "Auto Pick & Ban", "Auto Pick", "Enable"),
		armlet = u("Miscellaneous", "In Game", "Armlet Abuse", "Main", "Armlet Abuse", "Enable"),
		hints = u("Miscellaneous", "Other", "Dark Carnival", "Main", "Meta", "Shop Recommendations"),
		master = u("Miscellaneous", "Other", "Dark Carnival", "Main", "General", "Enable Dark Carnival")}
end
local function press(q, id) q.panel.items[id].cb() end

check("quick start panel shows status, binds and buttons", function()
	local q = quick()
	local items = q.panel.items
	for _, id in ipairs({"Run status", "Current binds", "Normal run", "Farm achievements", "Manual run", "Start tip", "Undo start", "Release controls"}) do
		assert(items[id], "missing " .. id)
	end
	assert(q.panel.text == "Quick start", "panel title")
	assert(items["Undo start"].visible == false, "undo visible before any preset")
	assert(items["Current binds"].text == "Pause F7 · Combo SPACE", "binds " .. tostring(items["Current binds"].text))
	assert(items["Run status"].text == "Bot off", "status " .. tostring(items["Run status"].text))
	assert(items["Collection goal"] == nil, "a second place to choose what to farm")
end)

check("farm preset writes our settings and undo restores them", function()
	local q = quick()
	local b, p, s, a = q.P.bot_ui, q.P.pick_ui, q.P.shop_ui, q.P.ach_ui
	a.souvenirs.v = true
	press(q, "Farm achievements")
	assert(q.compat.items["Automatic setup"].v == true and q.shared.dodger_mode_ui.v == 1, "setup or dodger not enabled")
	assert(b.enable.v and b.status.v and b.yield_manual.v and b.objectives.v and b.level.v and b.native_games.v, "bot switches")
	assert(b.manual_dodge.v == false and q.P.combo_ui.enable.v == true, "manual dodge or combo")
	assert(p.priority.v == 4 and p.auto_pick.v and p.ready.v and p.farm.v == false and p.unlock.v == 0, "pick settings")
	assert(s.adaptive.v and s.bp_src.v == 1 and s.shop_mode.v == 2 and s.auto_pin.v, "shop settings")
	assert(a.souvenirs.v == true and a.relics.v == false, "farm goals must stay as the player set them")
	assert(q.panel.items["Start tip"].text == "Auto pick and ready enabled", tostring(q.panel.items["Start tip"].text))
	assert(q.panel.items["Undo start"].visible == true, "undo hidden")
	assert(q.panel.items["Run status"].text == "Bot on · Souvenirs", tostring(q.panel.items["Run status"].text))
	press(q, "Manual run")
	assert(b.enable.v == false and b.manual_dodge.v == true and p.auto_pick.v == false, "manual preset")
	assert(q.panel.items["Run status"].text == "Manual · dodger", tostring(q.panel.items["Run status"].text))
	press(q, "Undo start")
	assert(b.enable.v == false and b.manual_dodge.v == false and b.status.v == false and q.shared.dodger_mode_ui.v == 0, "bot not restored")
	assert(p.priority.v == 3 and p.auto_pick.v == true and p.farm.v == true and p.unlock.v == 2, "pick not restored")
	assert(s.adaptive.v == false and s.bp_src.v == 0 and s.shop_mode.v == 0 and a.relics.v == false and a.souvenirs.v == true, "shop not restored")
	assert(q.compat.items["Automatic setup"].v == true, "control: switch keeps its own default")
	assert(q.panel.items["Undo start"].visible == false and q.panel.items["Start tip"].text == "Settings restored", "undo state")
end)

check("farm button follows the goals page and the chosen hero order", function()
	local q = quick()
	press(q, "Farm achievements")
	assert(q.P.pick_ui.priority.v == 7, "pick mode")
	assert(q.P.ach_ui.relics.v == false and q.P.ach_ui.souvenirs.v == false, "collection enabled for 5+")
	assert(q.panel.items["Start tip"].text == "Choose difficulty 5+ in game", "tip")
	q = quick()
	q.P.ach_ui.relics.v = true
	press(q, "Farm achievements")
	assert(q.P.pick_ui.priority.v == 5 and q.P.ach_ui.relics.v == true and q.P.ach_ui.souvenirs.v == false, "relics goal")
	q = quick()
	q.P.ach_ui.relics.v, q.P.ach_ui.souvenirs.v = true, true
	press(q, "Farm achievements")
	assert(q.P.pick_ui.priority.v == 6, "both goals")
	q = quick()
	q.P.ach_ui.souvenirs.v, q.P.pick_ui.priority.v = true, 1
	press(q, "Farm achievements")
	assert(q.P.pick_ui.priority.v == 1 and q.P.ach_ui.souvenirs.v == true, "chosen 5+ order replaced")
	assert(q.panel.items["Start tip"].text == "Choose difficulty 5+ in game", "5+ tip")
	q = quick()
	press(q, "Normal run")
	assert(q.P.pick_ui.priority.v == 0 and q.P.pick_ui.auto_pick.v == false and q.P.pick_ui.ready.v == false, "normal run picks manually")
	assert(q.P.ach_ui.relics.v == false and q.P.bot_ui.enable.v == true, "normal run")
end)

check("hero order and farm goals stay in step without changing saved settings", function()
	local function order(mode, sv, rl)
		local P = {ach_ui = nil, moved = {}}
		local g = group("Hero Select")
		g.items["Hero Priority Mode"] = widget("combo", "Hero Priority Mode", mode)
		local ui = {priority = g.items["Hero Priority Mode"]}
		local first = "pcall(ui.priority.Visible, ui.priority, false)"
		run_chunk(region(first, first, 'do\n\tlocal gear = ui.auto_pick:Gear("Pick Delay Settings")'),
			{ui = ui, PAGES = P, pick_group = g, S = {order_modes = {}, priority = "Pick Mode", priority_tip = ""}, __tipwrap = tostring})
		P.sync_order()
		P.ach_ui = {souvenirs = widget("switch", "", sv), relics = widget("switch", "", rl)}
		P.sync_order()
		return ui, P
	end
	for mode, shown in pairs({[0] = 0, 1, 2, 3, 5, 5, 5, 4}) do
		local ui, P = order(mode, true, false)
		assert(ui.priority.visible == false and ui.order.v == shown and ui.priority.v == mode, "saved order " .. mode .. " changed on load")
		for _ = 1, 3 do P.sync_order() end
		assert(ui.priority.v == mode and ui.order.v == shown, "order " .. mode .. " drifts")
	end
	local ui, P = order(1, true, false)
	ui.order.v = 5 P.sync_order()
	assert(ui.priority.v == 4, "souvenirs only")
	P.ach_ui.relics.v = true P.sync_order()
	assert(ui.priority.v == 6 and ui.order.v == 5, "both goals")
	P.ach_ui.souvenirs.v = false P.sync_order()
	assert(ui.priority.v == 5, "relics only")
	P.ach_ui.relics.v = false P.sync_order()
	assert(ui.priority.v == 5 and ui.order.v == 5, "order lost when the goals are off")
	ui.order.v = 4 P.sync_order()
	assert(ui.priority.v == 7, "any 5+ hero")
	P.ach_ui.relics.v = true P.sync_order()
	assert(ui.priority.v == 7, "a goal switch replaced the 5+ order")
	ui.priority.v = 0 P.sync_order()
	assert(ui.order.v == 0, "preset change is not shown")
end)

check("souvenirs and relics are switched only on the lobby page", function()
	local g = {}
	local P = {goals = "Goals", pick = "Lobby", shop = "Shop", moved_switch = function(_, to, id, v) return to:Switch(id, v) end, retire = function(g) g.retired = true end, group = function(page, name) local k = page .. "/" .. name g[k] = g[k] or group(name) return g[k] end}
	local ui = {}
	local first = 'ui.souvenirs = PAGES.moved_switch('
	run_chunk(region(first, first, '\nif Config.ReadInt("dc_menu", "v2", 0)'), {ui = ui, PAGES = P, ach_group = P.group("Lobby", "Achievements"), goals = P.group("Goals", "Achievements"),
		S = {souvenirs = "Farm Souvenirs", relics = "Farm Relics", souvenirs_tip = "", relics_tip = ""}, __tipwrap = tostring})
	assert(ui.relics == g["Lobby/Achievements"].items["Farm Relics"] and ui.relics.visible == true and ui.relics.v == false, "relics are not on the lobby page")
	assert(g["Goals/Achievements"].retired, "the old page is not hidden")
	assert(g["Shop/Auto-Buy"] == nil and g["Lobby/Achievements"].items["Relic Shop Hint"] == nil, "relics are still in the shop")
end)

check("release controls stops everything", function()
	local q = quick()
	press(q, "Farm achievements")
	press(q, "Release controls")
	local b = q.P.bot_ui
	assert(b.enable.v == false and b.manual_dodge.v == false and q.shared.dodger_mode_ui.v == 0, "bot or dodger still on")
	assert(q.P.combo_ui.enable.v == false and q.P.pick_ui.auto_pick.v == false and q.P.pick_ui.ready.v == false, "combo or pick still on")
	assert(q.panel.items["Start tip"].text == "Autoplay, auto pick, combo and dodger off", "tip")
end)

check("a failed write reverts the whole preset", function()
	local q = quick()
	q.P.shop_ui.shop_mode.locked = true
	press(q, "Farm achievements")
	assert(q.panel.items["Start tip"].text == "Changes reverted", tostring(q.panel.items["Start tip"].text))
	assert(q.shared.dodger_mode_ui.v == 0 and q.P.bot_ui.status.v == false and q.P.shop_ui.bp_src.v == 0, "partial preset left behind")
	assert(q.panel.items["Undo start"].visible == false, "undo offered for a reverted preset")
end)

check("automatic setup enables Umbrella minigames and pauses duplicates while playing", function()
	local q = quick({preset_on = "Tightrope Helper"})
	q.M.OnGameRulesStateChange()
	assert(q.master.v == true, "Dark Carnival master not enabled")
	assert(q.helper("Rolling Globe Helper").v == true and q.helper("Tightrope Helper").v == true, "helpers not enabled")
	assert(q.armlet.v == false and q.hints.v == false, "duplicates not paused")
	assert(q.pick.v == true, "control: auto pick untouched in game")
	assert(q.compat.items["Minigame status"].visible == true and q.compat.items["Minigame status"].text == "Minigames · Umbrella", "status")
	q.M.OnGameEnd()
	assert(q.master.v == false and q.helper("Rolling Globe Helper").v == false, "helpers not restored")
	assert(q.helper("Tightrope Helper").v == true, "user-enabled helper switched off")
	assert(q.armlet.v == true and q.hints.v == true, "duplicates not restored")
	assert(q.compat.items["Minigame status"].visible == false, "status still visible")
end)

check("automatic setup pauses Umbrella auto pick only during selection", function()
	local q = quick()
	q.st.state = 2
	q.M.OnGameRulesStateChange()
	assert(q.pick.v == false, "Umbrella auto pick not paused during hero selection")
	assert(q.master.v == false and q.armlet.v == true, "in-game changes applied before the game")
	q.st.state = 5
	q.M.OnGameRulesStateChange()
	assert(q.pick.v == true and q.master.v == true, "pick not restored or helpers not enabled")
	q.M.OnPreReload()
	assert(q.master.v == false and q.armlet.v == true and q.hints.v == true, "reload left Umbrella changed")
end)

check("automatic setup negatives", function()
	local q = quick({playing = false})
	q.st.state = 2
	q.M.OnGameRulesStateChange()
	q.st.state = 5
	q.M.OnGameRulesStateChange()
	assert(q.pick.v == true and q.master.v == false and q.armlet.v == true, "changed Umbrella while not playing")
	q = quick()
	q.compat.items["Automatic setup"].v = false
	q.M.OnGameRulesStateChange()
	assert(q.master.v == false and q.armlet.v == true and q.hints.v == true, "changed Umbrella with setup off")
	q = quick({native = false})
	q.M.OnGameRulesStateChange()
	assert(q.master.v == false and q.helper("Rolling Globe Helper").v == false, "helpers enabled with Umbrella minigames off")
	assert(q.armlet.v == false, "control: armlet still paused")
	q = quick()
	q.st.level = "dota"
	q.M.OnGameRulesStateChange()
	assert(q.master.v == false and q.armlet.v == true, "changed Umbrella outside Dark Carnival")
	q = quick()
	q.M.OnGameRulesStateChange()
	q.st.playing = false
	q.st.clock = 1
	q.M.OnUpdate()
	assert(q.master.v == false and q.armlet.v == true, "pause did not restore Umbrella")
end)

check("missing helper is reported", function()
	local q = quick({absent = "Mystery Boxes Reveal"})
	q.M.OnGameRulesStateChange()
	local s = q.compat.items["Minigame status"]
	assert(s.visible and s.text == "Umbrella · missing 1" and s.tip == "Mystery Boxes Reveal", tostring(s.text))
	assert(#q.st.logs == 1 and q.st.logs[1]:find("Mystery Boxes Reveal", 1, true), "no log")
	q.st.clock = 1
	q.M.OnUpdate()
	assert(#q.st.logs == 1, "repeated log")
end)

check("compatibility button enables our dodger and setup", function()
	local q = quick()
	q.compat.items["Automatic setup"].v = false
	q.compat.items["Apply combat setup"].cb()
	assert(q.shared.dodger_mode_ui.v == 1 and q.compat.items["Automatic setup"].v == true, "not enabled")
	assert(q.master.v == true, "setup not applied")
	assert(q.compat.items["Apply combat setup"].text == "Set up compatibility", "label")
end)

check("Umbrella switches held by automatic setup survive a crash", function()
	local cfg = {}
	local q = quick({cfg = cfg})
	q.M.OnGameRulesStateChange()
	assert(q.master.v == true and q.armlet.v == false, "control: setup not applied")
	local held = cfg["dc_pilot/quick_start_held"] or ""
	assert(held:find("armlet=1", 1, true) and held:find("master=0", 1, true) and held:find("Rolling Globe Helper=0", 1, true), "originals not saved: " .. held)
	local q2 = quick({cfg = cfg})
	q2.master.v, q2.armlet.v, q2.hints.v = true, false, false
	q2.helper("Rolling Globe Helper").v = true
	q2.st.ingame = false
	q2.M.OnUpdate()
	assert(q2.master.v == false and q2.armlet.v == true and q2.hints.v == true and q2.helper("Rolling Globe Helper").v == false, "unclean exit left Umbrella changed")
	assert(cfg["dc_pilot/quick_start_held"] == "", "saved originals not cleared after restore")
	q.M.OnGameEnd()
	assert(cfg["dc_pilot/quick_start_held"] == "", "control: clean end left saved originals")
	local junk = {["dc_pilot/quick_start_held"] = "bogus=1|armlet=1"}
	local q3 = quick({cfg = junk})
	q3.armlet.v = false
	q3.st.ingame = false
	q3.M.OnUpdate()
	assert(q3.armlet.v == true and junk["dc_pilot/quick_start_held"] == "", "unknown saved ids kept or valid one ignored")
	local q4 = quick({cfg = {}})
	q4.armlet.v = false
	q4.st.ingame = false
	q4.M.OnUpdate()
	assert(q4.armlet.v == false, "negative: switch changed with nothing saved")
end)

check("missing Quick start group does not break the bundle", function()
	local q = quick({no_panel = true})
	assert(q.M.OnUpdate and q.M.OnGameEnd and q.M.OnGameRulesStateChange, "compatibility hooks lost without the panel")
	q.M.OnGameRulesStateChange()
	assert(q.master.v == true, "automatic setup stopped without the panel")
	assert(q.M.OnFrame == nil, "panel refresh registered without a panel")
end)

assert(#failed == 0, "\n" .. table.concat(failed, "\n"))
print("r420 ui OK")
