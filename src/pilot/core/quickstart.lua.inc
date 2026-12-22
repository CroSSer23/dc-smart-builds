__modules[#__modules + 1] = {"quick_start", (function()
local M = {}
local P = __require("assets.dc_menu")
local shared = __require("assets.dc_shared")
local ru, panel = P.is_ru, P.start
local bot, pick, shop, ach, combo = P.bot_ui, P.pick_ui, P.shop_ui, P.ach_ui, P.combo_ui
local dmode = shared.dodger_mode_ui
local function tr(a, b) if ru then return a else return b end end
local function playing() return shared.autoplay_state ~= nil and shared.autoplay_state() == true end

local compat = P.group(P.service, "Compatibility")
local auto = compat:Find("Automatic setup") or compat:Switch("Automatic setup", true)
P.setup = auto
auto:ForceLocalization(tr("Автонастройка", "Automatic setup"))
auto:ToolTip(__tipwrap(tr("Временно отключает дублирующие автопик, комбо, Armlet и подсказки лавки Umbrella. Включает помощников мини-игр Umbrella. Наш доджер сам временно выключает доджер Umbrella даже без автонастройки.",
	"Temporarily pauses duplicate Umbrella auto pick, combo, Armlet and shop hints. Enables Umbrella minigame helpers. Our dodger temporarily disables the Umbrella dodger even when automatic setup is off.")))
local apply_btn = compat:Find("Apply combat setup") or compat:Button("Apply combat setup", function() end)
apply_btn:ForceLocalization(tr("Настроить совместимость", "Set up compatibility"))
apply_btn:ToolTip(__tipwrap(tr("Включить автонастройку и наш доджер. Вне матча настройки применятся при запуске бота. Не включает автоигру, поиск или автопринятие.",
	"Enable automatic setup and our dodger. Outside a match, apply when autoplay starts. Leaves autoplay, queue and match acceptance unchanged.")))
local game_status = compat:Find("Minigame status") or compat:Label("Minigame status")
game_status:Visible(false)

local function find(...)
	local ok, w = pcall(Menu.Find, ...)
	if ok and w then return w end
	return nil
end
local function find_umb(group, widget)
	return find("Miscellaneous", "Other", "Dark Carnival", "Main", group, widget)
		or find("Miscellaneous", "Other", "Dark Carnival", "", group, widget)
end
local function switch_value(w)
	if not w or not w.Get or not w.Set then return nil end
	local ok, v = pcall(w.Get, w)
	if ok and type(v) == "boolean" then return v end
	return nil
end
local function write_switch(w, v)
	return pcall(w.Set, w, v) and switch_value(w) == v
end
local games = {"Cannonball Auto Fire", "Collect Unicycle Race Rewards", "Mystery Boxes Auto Open",
	"Mystery Boxes Reveal", "Rolling Globe Helper", "Tightrope Helper", "Unicycle Race Helper"}
local original, last_missing = {}, nil
local held = {pick = true, armlet = true, shop = true, master = true}
for _, id in ipairs(games) do held[id] = true end
local function persist()
	local parts = {}
	for id, v in pairs(original) do parts[#parts + 1] = id .. "=" .. (v and "1" or "0") end
	table.sort(parts)
	pcall(Config.WriteString, "dc_pilot", "quick_start_held", table.concat(parts, "|"))
end
do
	local ok, raw = pcall(Config.ReadString, "dc_pilot", "quick_start_held", "")
	if ok and type(raw) == "string" then
		for id, v in raw:gmatch("([^|=]+)=([01])") do
			if held[id] then original[id] = v == "1" end
		end
	end
end
local function manage(id, desired, finder, ...)
	local restoring = desired == nil
	if restoring then desired = original[id] end
	if desired == nil then return end
	local w = finder(...)
	local current = switch_value(w)
	if current == nil then return false end
	if current ~= desired then
		if not restoring and original[id] == nil then
			original[id] = current
			persist()
		end
		if not write_switch(w, desired) then return false end
	end
	if restoring then
		original[id] = nil
		persist()
	end
	return true
end
local function sync_native(on, selecting)
	if not (on or selecting or last_missing or next(original)) then return end
	local native = on and bot.sideshows:Get() and bot.native_games:Get() or nil
	local armlet, pk, hints
	if on and bot.fight:Get() and bot.items:Get() then armlet = false end
	if selecting then pk = false end
	if on and shop and shop.enable:Get() then hints = false end
	manage("pick", pk, find, "Miscellaneous", "Other", "Auto Pick", "Auto Pick & Ban", "Auto Pick", "Enable")
	manage("armlet", armlet, find, "Miscellaneous", "In Game", "Armlet Abuse", "Main", "Armlet Abuse", "Enable")
	manage("shop", hints, find_umb, "Meta", "Shop Recommendations")
	local missing = {}
	if native and not manage("master", true, find_umb, "General", "Enable Dark Carnival") then
		missing[1] = "Enable Dark Carnival"
	end
	for _, id in ipairs(games) do
		if not manage(id, native, find_umb, "Minigames Helpers", id) and native then
			missing[#missing + 1] = id
		end
	end
	if not native then manage("master", nil, find_umb, "General", "Enable Dark Carnival") end
	local message = native and table.concat(missing, ", ") or nil
	if message == last_missing then return end
	last_missing = message
	game_status:Visible(native == true)
	if native then
		game_status:ForceLocalization(#missing == 0 and tr("Мини-игры · Umbrella", "Minigames · Umbrella")
			or tr("Umbrella · недоступно ", "Umbrella · missing ") .. #missing)
		game_status:ToolTip(#missing == 0 and table.concat(games, ", ") or message)
		if #missing > 0 then Log.Write("[CarnivalPilot] Check Umbrella minigame helpers in compatibility settings: " .. message) end
	end
end
local hero_names = {shredder = "Timbersaw", windrunner = "Windranger", zuus = "Zeus", skeleton_king = "Wraith King",
	nevermore = "Shadow Fiend", furion = "Nature's Prophet", rattletrap = "Clockwerk", obsidian_destroyer = "Outworld Destroyer"}
P.hero_names = hero_names
local function display_name(hero)
	local key = (NPC.GetUnitName(hero) or ""):match("^npc_dota_hero_(.+)$")
	if not key then return nil end
	key = key:gsub("_dc$", "")
	return hero_names[key] or (key:gsub("_", " "):gsub("%f[%a]%a", string.upper))
end
local function hero_widget(name, id)
	return find("Heroes", "Hero List", name, "Main Settings", "Hero Settings", id)
end
local paused = {}
local function persist_paused()
	local parts = {}
	for name, id in pairs(paused) do parts[#parts + 1] = name .. "=" .. id end
	table.sort(parts)
	pcall(Config.WriteString, "dc_pilot", "quick_start_combo", table.concat(parts, "|"))
end
do
	local ok, raw = pcall(Config.ReadString, "dc_pilot", "quick_start_combo", "")
	if ok and type(raw) == "string" then
		for entry in raw:gmatch("[^|]+") do
			local name, id = entry:match("^([^=]+)=([^=]+)$")
			if id == "Auto Combo" or id == "Enable" then paused[name] = id end
		end
	end
end
local function hero_setup(name)
	local clean = true
	for old, id in pairs(paused) do
		if old ~= name then
			local w = hero_widget(old, id)
			local s = switch_value(w)
			if s or (s == false and write_switch(w, true)) then
				paused[old] = nil
				persist_paused()
				Log.Write("[CarnivalPilot] Umbrella " .. old .. " " .. id .. " restored")
			else
				clean = false
			end
		end
	end
	if not name then return clean end
	local id = paused[name] or "Auto Combo"
	local w = hero_widget(name, id)
	local enabled = switch_value(w)
	if enabled == nil and not paused[name] then
		id = "Enable"
		w = hero_widget(name, id)
		enabled = switch_value(w)
	end
	if enabled == nil then return false end
	if enabled then
		if not paused[name] then
			paused[name] = id
			persist_paused()
		end
		if not pcall(w.Set, w, false) or switch_value(w) ~= false then return false end
		Log.Write("[CarnivalPilot] Umbrella " .. name .. " " .. id .. " paused by automatic setup")
	end
	return clean
end
local stopped, next_setup = false, 0
local function release_setup(selecting)
	sync_native(false, selecting)
	hero_setup(nil)
end
local function setup(force)
	local t = os.clock()
	if not force and t < next_setup then return end
	next_setup = t + 0.25
	local on = playing()
	if not Engine.IsInGame() or Engine.GetLevelNameShort() ~= "camp" then
		stopped = false
		return release_setup()
	end
	if not auto:Get() or stopped then return release_setup() end
	local state, gs = GameRules.GetGameState(), Enum.GameState
	if state ~= (gs.DOTA_GAMERULES_STATE_GAME_IN_PROGRESS or 5) then
		return release_setup(on and (state == (gs.DOTA_GAMERULES_STATE_HERO_SELECTION or 2)
			or state == (gs.DOTA_GAMERULES_STATE_STRATEGY_TIME or 3)))
	end
	local manual = not bot.enable:Get() and not shared.halted and bot.manual_dodge:Get() and combo ~= nil and combo.enable:Get()
	if not (on or manual) then return release_setup() end
	sync_native(on, false)
	local hero = Heroes.GetLocal()
	hero_setup(hero and (manual or bot.fight:Get()) and display_name(hero) or nil)
end
auto:SetCallback(function() setup(true) end)
apply_btn:SetCallback(function()
	if dmode:Get() ~= 1 then dmode:Set(1) end
	if not auto:Get() then auto:Set(true) end
	setup(true)
end)
function M.OnGameRulesStateChange()
	if GameRules.GetGameState() == Enum.GameState.DOTA_GAMERULES_STATE_GAME_IN_PROGRESS then
		stopped, next_setup = false, 0
	end
	setup(true)
end
function M.OnGameEnd() stopped = true release_setup() end
function M.OnPreReload() stopped = true release_setup() end
function M.OnUpdate() setup(false) end
if not panel then return M end

panel:ForceLocalization(tr("Быстрый старт", "Quick start"))
local function label(id)
	return panel:Find(id) or panel:Label(id)
end
local state, keys = label("Run status"), label("Current binds")
keys:ToolTip(__tipwrap(tr("Пауза меняется в «Главная → Бот». Клавиша комбо — в «Бой → Комбо».",
	"Change Pause in Autoplay → Bot and Combo Key in Fight → Combo.")))
local function button(id, title, tip, cb)
	local btn = panel:Find(id) or panel:Button(id, function() end)
	btn:ForceLocalization(title)
	btn:ToolTip(__tipwrap(tip))
	btn:SetCallback(cb)
	return btn
end
local key_names = {}
local function key_name(n)
	if type(n) ~= "number" or n <= 0 then return nil end
	if not key_names[n] then
		local name
		pcall(function()
			for id, code in pairs(Enum.ButtonCode) do
				if code == n and type(id) == "string" and not id:find("_FIRST") and not id:find("_LAST") then
					name = id:gsub("^KEY_", ""):gsub("^MOUSE_", "MOUSE "):gsub("_", " ")
					break
				end
			end
		end)
		key_names[n] = name or ("#" .. n)
	end
	return key_names[n]
end
local function binding(w)
	local ok, a, b = pcall(function() return w:Buttons() end)
	if not ok or type(a) ~= "number" then a, b = w:Get(), nil end
	local x, y = key_name(a), key_name(b)
	if x and y then return x .. "+" .. y end
	return x or y or tr("нет", "unset")
end
local targets = tr({"Сувениры", "Реликвии", "Сувениры + реликвии", "Герои 5+"},
	{"Souvenirs", "Relics", "Souvenirs + relics", "Heroes 5+"})
local modes = {4, 5, 6, 7}
local titles = {[4] = targets[1], [5] = targets[2], [6] = targets[3], [7] = targets[4], [1] = targets[4]}
local old_state, old_keys, next_check
local function refresh()
	local mode
	if bot.enable:Get() then
		mode = pick.auto_pick:Get() and (titles[pick.priority:Get()] or tr("Автовыбор", "Auto pick"))
			or tr("Выбор вручную", "Manual pick")
		mode = (playing() and tr("Бот включён", "Bot on") or tr("Пауза", "Paused")) .. " · " .. mode
	else
		mode = tr("Бот выключен", "Bot off")
		if shared.halted then mode = tr("Остановлено клавишей", "Stopped by key")
		elseif bot.manual_dodge:Get() and dmode:Get() == 1 then mode = tr("Ручная игра · доджер", "Manual · dodger") end
	end
	if old_state ~= mode then old_state = mode state:ForceLocalization(mode) end
	local text = tr("Пауза ", "Pause ") .. binding(bot.key) .. tr(" · Комбо ", " · Combo ") .. binding(combo.key)
	if old_keys ~= text then old_keys = text keys:ForceLocalization(text) end
end
local saved, undo, result
local function preset(mode)
	if mode == "stop" then
		return {{bot.enable, false}, {bot.manual_dodge, false}, {dmode, 0}, {combo.enable, false},
			{pick.auto_pick, false}, {pick.ready, false}}
	end
	local manual = mode == "manual"
	local farm = type(mode) == "number"
	local rows = {
		{auto, true}, {dmode, 1}, {bot.manual_dodge, manual},
		{bot.status, true}, {bot.yield_manual, true}, {combo.enable, true},
	}
	if manual then
		rows[#rows + 1] = {pick.auto_pick, false}
		rows[#rows + 1] = {pick.ready, false}
	else
		local collection = farm and mode ~= 7
		local extra = {
			{bot.fight, true}, {bot.items, true}, {bot.objectives, true}, {bot.level, true},
			{bot.sideshows, true}, {bot.native_games, true},
			{shop.enable, true}, {shop.adaptive, true}, {shop.bp_src, 1}, {shop.shop_mode, 2},
			{shop.auto_pin, true}, {ach.relics, collection},
			{ach.souvenirs, mode == 4 or mode == 6},
			{pick.farm, false}, {pick.unlock, 0},
			{pick.priority, farm and mode or 0}, {pick.auto_pick, farm}, {pick.ready, farm},
		}
		for _, r in ipairs(extra) do rows[#rows + 1] = r end
	end
	rows[#rows + 1] = {bot.enable, not manual}
	return rows
end
local function snapshot(rows)
	local copy = {}
	for i, r in ipairs(rows) do
		local old = r[1]:Get()
		assert(type(old) == type(r[2]))
		copy[i] = {r[1], old}
	end
	return copy
end
local function write(r)
	local w, v = r[1], r[2]
	if w:Get() ~= v then w:Set(v) end
	assert(w:Get() == v)
end
local function apply(mode)
	local restoring = mode == "undo"
	local rows = saved
	if not restoring then rows = preset(mode) end
	if not rows then return end
	local ok, prior = pcall(snapshot, rows)
	if not ok then
		result:ForceLocalization(tr("Проверьте установку скрипта", "Check the script installation"))
		return
	end
	for _, r in ipairs(rows) do
		if not pcall(write, r) then
			local clean = true
			for _, old in ipairs(prior) do if not pcall(write, old) then clean = false end end
			result:ForceLocalization(clean and tr("Изменения отменены", "Changes reverted")
				or tr("Проверьте настройки вручную", "Check settings manually"))
			refresh()
			return
		end
	end
	if restoring then
		saved = nil
	else
		saved = saved or {}
		for _, old in ipairs(prior) do
			local found = false
			for _, kept in ipairs(saved) do if kept[1] == old[1] then found = true break end end
			if not found then saved[#saved + 1] = old end
		end
	end
	undo:Visible(saved ~= nil)
	if mode == "manual" then shared.halted = nil end
	result:ForceLocalization(restoring and tr("Настройки возвращены", "Settings restored")
		or mode == "stop" and tr("Автоигра, автовыбор, комбо и доджер выключены", "Autoplay, auto pick, combo and dodger off")
		or mode == 7 and tr("Выберите сложность 5+ в игре", "Choose difficulty 5+ in game")
		or mode == "manual" and tr("Удерживайте клавишу комбо", "Hold the combo key")
		or mode == "normal" and tr("Выберите героя и нажмите «Готов»", "Pick a hero and ready up")
		or tr("Автовыбор и готовность включены", "Auto pick and ready enabled"))
	setup(true)
	refresh()
end
button("Normal run", tr("Автоматическое прохождение", "Automatic run"),
	tr("Выберите героя сами. Бот играет, покупает по адаптивной мете и проходит этапы. Поиск матча вручную.",
		"Pick and ready manually. Autoplay with adaptive builds. Start the queue yourself."), function() apply("normal") end)
local goal = panel:Find("Collection goal") or panel:Combo("Collection goal", targets, 0)
goal:ForceLocalization(tr("Цель фарма", "Achievement goal"))
goal:ToolTip(__tipwrap(tr("Выберите цель, затем нажмите «Фарм достижений». Сложность 5+ выберите в самой игре.",
	"Choose a goal, then press Farm achievements. Set difficulty 5+ in game.")))
button("Farm achievements", tr("Фарм достижений", "Farm achievements"),
	tr("Автовыбор и готовность. Для коллекций включаются покупки за золото. Новые герои за шестерёнки не открываются.",
		"Auto pick and ready. Collections allow achievement purchases with gold. No hero unlocks with cogs."),
	function() apply(modes[goal:Get() + 1] or 4) end)
button("Manual run", tr("Ручная игра", "Manual play"),
	tr("Отключить бота, автовыбор и автоготовность. Оставить ручное комбо и уклонение. Бинды сохраняются.",
		"Stop autoplay, auto pick and auto ready. Keep manual combo and dodging with your binds."), function() apply("manual") end)
result = label("Start tip")
result:ForceLocalization(tr("Выберите режим. Поиск запускается вручную", "Choose a mode. Queue manually"))
undo = button("Undo start", tr("Вернуть мои настройки", "Restore my settings"),
	tr("Возвращает настройки до первого выбора режима. Доступно до перезагрузки Lua.",
		"Restore settings from before the first preset. Available until Lua reload."), function() apply("undo") end)
undo:Visible(false)
button("Release controls", tr("Отключить и вернуть Umbrella", "Stop and restore Umbrella"),
	tr("Выключает бота, автовыбор, готовность, комбо и доджер. Возвращает временно изменённые настройки Umbrella.",
		"Stop autoplay, auto pick, ready, combo and dodging. Restore temporary Umbrella changes."),
	function() apply("stop") end)
refresh()
function M.OnFrame()
	if not Menu.Opened() then return end
	local t = os.clock()
	if next_check and t < next_check then return end
	next_check = t + 0.25
	refresh()
end
return M
end)()}
