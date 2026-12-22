__modules[#__modules + 1] = {"autoplay", (function()
local autoplay = {}
local TEAM = __require("assets.dc_team")

local ok_pb, protobuf = pcall(__require, "protobuf")
if not ok_pb then protobuf = nil end
local ok_js, JSON_MOD = pcall(__require, "assets.JSON")
if not ok_js then JSON_MOD = JSON end
local PAGES = __require("assets.dc_menu")
local STATS = __require("assets.dc_stats")
local ACH = __require("assets.dc_ach")

local TEXT = {
	en = {
		pick = "Hero Select", auto_pick = "Auto Pick", ready = "Auto Ready",
		pick_tip = "Picks the first available unlocked hero from the list below.",
		ready_tip = "Clicks Ready once your hero is locked and upgrades are applied.",
		heroes = "Hero Priority", heroes_tip = "Checked heroes are picked strictly from top to bottom.",
		upgrades = "Upgrades", apply = "Auto-Spend Points",
		apply_tip = "Applies the best upgrade path for the picked hero.",
		buy_points = "Buy Points (Cogs)", buy_tip = "Spends Cogs on extra points. Cannot be refunded.",
		unlock = "Unlock heroes", unlock_modes = {"Off", "Only for 5+", "All in list"},
		unlock_tip = "Spends 100 Cogs per hero, cannot be refunded.\nOnly for 5+: when no free unlocked ticked hero without a Diff 5+ win is left, unlocks the next locked ticked one.\nWorks only in the 5+ pick modes and never for unticked heroes.\nAll in list: unlocks the locked ticked heroes from top to bottom.",
		priority = "Pick Mode", priority_modes = {"List Order", "Diff 5+ Heroes", "Role-Balanced (Party)", "Rotate Checked", "Souvenirs", "Relics", "Souvenirs + Relics", "5+ List + Auto"},
		order_modes = {"List Order", "Diff 5+ From List", "Role-Balanced (Party)", "Rotate Checked", "Diff 5+ Any Hero", "For Farm Goals"},
		priority_tip = "List Order: ticked heroes from top to bottom.\nDiff 5+ From List: ticked heroes without a Difficulty 5+ win go first. If none is free 15 s into hero selection, a cleared ticked hero is picked so the queue does not stall.\nRole-Balanced: ticked heroes ranked by the role your team lacks.\nRotate Checked: shuffles ticked heroes and avoids the last pick.\nFor Farm Goals: heroes that still miss what is turned on in Goals → Achievements. With souvenirs only, every unlocked hero counts and ticks are ignored.\nDiff 5+ Any Hero: ticked heroes first, then any free unlocked hero without a 5+ win. If none is free after 15 s, a cleared hero is picked.",
		pick_delay = "Pick Delay", pick_delay_tip = "Waits this long after hero selection opens before the first pick.",
		slot_stagger = "Party Slot Stagger", slot_stagger_tip = "Extra delay per team slot so teammates do not race for the same hero.",
		pick_retry = "Retry Delay", pick_retry_tip = "Time to wait for a pick to register before trying the next hero.",
		farm = "Farm Scarce Tickets", farm_tip = "Ranks heroes by their event ticket count, fewest first. Ties keep the current order. Purchases still need their own switches.",
		pool = {
			d5_wait = "5+ · waiting for clears and available heroes",
			d5_nodata = "5+ · no progress data, pick manually",
			d5_cleared = "5+ · all eligible heroes cleared",
			d5_none = "5+ · no available uncleared heroes",
			d5_unlock_off = "5+ · auto-unlock disabled · ",
			d5_cogs = "5+ · %s · cogs %d/%d · need %d more · pick manually",
			d5_unlock_ok = "5+ · unlock available · ",
			sv_sync = "Souvenirs · syncing collection",
			sv_nodata = "No collection data · refresh or pick manually",
			sv_none = "No eligible hero available · pick manually",
			sv_done = "All hero-specific souvenirs collected",
			sv_locked = "Only locked heroes need souvenirs",
			sv_wait = "Waiting for hero unlocks",
			empty = "Check heroes in Hero Priority",
			none = "No available picks · select manually",
		},
		diff5_warn = "[!] Select Difficulty 5 in game",
		diff5_warn_tip = "The bot does not pick the difficulty, choose Difficulty 5 or higher yourself.",
		build = "Preset", build_modes = {"Auto", "Caster", "Right-Click"},
		apply_now = "Apply Now",
		status_points = "points: %d · cogs: %d",
	},
	ru = {
		pick = "Выбор героя", auto_pick = "Авто-пик", ready = "Авто-готовность",
		pick_tip = "Берёт первого свободного открытого героя из списка ниже.",
		ready_tip = "Нажимает «Готов» после выбора героя и прокачки дерева.",
		heroes = "Список героев", heroes_tip = "Выбирает отмеченных героев строго сверху вниз.",
		upgrades = "Дерево улучшений", apply = "Тратить очки",
		apply_tip = "Автоматически распределяет очки улучшений под выбранного героя.",
		buy_points = "Покупать очки", buy_tip = "Тратит шестерёнки на очки улучшений. Не возвращаются.",
		unlock = "Открывать героев", unlock_modes = {"Нет", "Только для 5+", "Все по списку"},
		unlock_tip = "Тратит 100 шестерёнок на героя, не возвращаются.\nТолько для 5+: если свободных открытых отмеченных героев без победы на 5+ не осталось, открывает следующего закрытого отмеченного.\nРаботает только в режимах 5+ и никогда для неотмеченных героев.\nВсе по списку: открывает закрытых отмеченных героев сверху вниз.",
		priority = "Порядок выбора", priority_modes = {"По списку", "Герои 5+ (ачивка)", "Ролевой (пати)", "Ротация из списка", "Сувениры", "Реликвии", "Сувениры + реликвии", "5+ Список + авто"},
		order_modes = {"По списку", "Герои 5+ из списка", "Ролевой (пати)", "Ротация из списка", "Герои 5+ любые", "Под цели фарма"},
		priority_tip = "По списку: отмеченные герои сверху вниз.\nГерои 5+ из списка: сначала отмеченные герои без победы на 5+. Если через 15 с выбора свободных таких нет, берётся пройденный отмеченный, чтобы не стоять в лобби.\nРолевой: отмеченные герои по роли, которой не хватает команде.\nРотация: перемешивает отмеченных и не берёт прошлого героя.\nПод цели фарма: герои, которым не хватает того, что включено в «Цели → Ачивки». Если включены только сувениры, берутся все открытые герои, отметки не нужны.\nГерои 5+ любые: сначала отмеченные, затем любой свободный открытый герой без победы 5+. Если через 15 с таких нет, берётся пройденный.",
		pick_delay = "Задержка пика", pick_delay_tip = "Ждёт столько после начала выбора героев перед первым пиком.",
		slot_stagger = "Сдвиг по слоту", slot_stagger_tip = "Доп. задержка на каждый слот команды, чтобы союзники не брали одного героя.",
		pick_retry = "Повтор пика", pick_retry_tip = "Сколько ждать подтверждения пика перед следующим героем.",
		farm = "Фармить дефицитные билеты", farm_tip = "Учитывает сумму билетов героя при выборе и открытии: меньше билетов — раньше. При равенстве порядок сохраняется. Покупки включаются отдельно.",
		pool = {
			d5_wait = "5+ · жду данные о победах и доступных героях",
			d5_nodata = "5+ · нет данных о победах, выберите вручную",
			d5_cleared = "5+ · все подходящие герои пройдены",
			d5_none = "5+ · нет свободных героев без победы",
			d5_unlock_off = "5+ · автооткрытие выключено · ",
			d5_cogs = "5+ · %s · шестерёнки %d/%d · не хватает %d · выберите героя вручную",
			d5_unlock_ok = "5+ · открытие доступно · ",
			sv_sync = "Сувениры · обновляю коллекцию",
			sv_nodata = "Нет прогресса · обновите или выберите вручную",
			sv_none = "Нет свободных целей · выберите вручную",
			sv_done = "Все именные сувениры собраны",
			sv_locked = "Остались только закрытые герои",
			sv_wait = "Жду данные об открытых героях",
			empty = "Отметьте героев в списке",
			none = "Нет доступных героев · выберите вручную",
		},
		diff5_warn = "[!] Выберите 5-ю сложность в игре",
		diff5_warn_tip = "Бот не выбирает сложность сам, поставьте 5-ю или выше вручную.",
		build = "Стиль", build_modes = {"Авто", "Маг", "Физ. урон"},
		apply_now = "Применить сейчас",
		status_points = "очки: %d · шестерёнки: %d",
	},
}

local language_setting = Menu.Find("SettingsHidden", "", "", "", "Main", "Language")
local language_name = language_setting and language_setting:List()[language_setting:Get() + 1]
local language_code = language_name and language_name:match("%a+")
local S = TEXT[language_code] or TEXT.en

local function group(name, title)
	local g = PAGES.group(PAGES.pick, name)
	g:ForceLocalization(title)
	return g
end

local ui = {}
PAGES.pick_ui = ui
local pick_group = group("Hero Select", S.pick)
ui.auto_pick = pick_group:Find("Auto Pick") or pick_group:Switch("Auto Pick", true, "\u{f007}")
ui.auto_pick:ForceLocalization(S.auto_pick)
ui.auto_pick:ToolTip(__tipwrap(S.pick_tip))
ui.by_role = pick_group:Find("Fill Missing Role") or pick_group:Switch("Fill Missing Role", false)
ui.priority = pick_group:Find("Hero Priority Mode") or pick_group:Combo("Hero Priority Mode", S.priority_modes, 0)
if #ui.priority:List() < #S.priority_modes then ui.priority:Update(S.priority_modes, ui.priority:Get()) end
if ui.by_role:Get() then
	if ui.priority:Get() == 0 then ui.priority:Set(2) end
	ui.by_role:Set(false)
end
pcall(ui.by_role.Visible, ui.by_role, false)
pcall(ui.priority.Visible, ui.priority, false)
ui.order = pick_group:Find("Hero Order") or pick_group:Combo("Hero Order", S.order_modes, 0)
ui.order:Icon("\u{f521}")
ui.order:ForceLocalization(S.priority)
ui.order:ToolTip(__tipwrap(S.priority_tip))
do
	local GOALS = 5
	local order_of, mode_of = {[0] = 0, 1, 2, 3, GOALS, GOALS, GOALS, 4}, {[0] = 0, 1, 2, 3, 7}
	local seen
	function PAGES.sync_order()
		local a = PAGES.ach_ui
		local known = a ~= nil and a.souvenirs ~= nil and a.relics ~= nil
		local goal = known and (a.souvenirs:Get() and (a.relics:Get() and 6 or 4) or a.relics:Get() and 5) or nil
		local mode, order = ui.priority:Get(), ui.order:Get()
		if not seen or mode ~= seen.mode then
			ui.order:Set(order_of[mode] or 0)
		elseif order ~= seen.order or (order == GOALS and known and seen.known and goal ~= seen.goal) then
			ui.priority:Set(mode_of[order] or goal or (mode >= 4 and mode <= 6 and mode) or 6)
		end
		seen = {mode = ui.priority:Get(), order = ui.order:Get(), goal = goal, known = known}
	end
	PAGES.moved[#PAGES.moved + 1] = PAGES.sync_order
end
do
	local gear = ui.auto_pick:Gear("Pick Delay Settings")
	ui.pick_delay = gear:Find("Pick Delay") or gear:Slider("Pick Delay", 0, 20, 0, "%ds")
	ui.pick_delay:ForceLocalization(S.pick_delay)
	ui.pick_delay:ToolTip(__tipwrap(S.pick_delay_tip))
	ui.slot_stagger = gear:Find("Slot Stagger") or gear:Slider("Slot Stagger", 0, 3000, 600, "%dms")
	ui.slot_stagger:ForceLocalization(S.slot_stagger)
	ui.slot_stagger:ToolTip(__tipwrap(S.slot_stagger_tip))
	ui.pick_retry = gear:Find("Pick Retry Delay") or gear:Slider("Pick Retry Delay", 1, 10, 4, "%ds")
	ui.pick_retry:ForceLocalization(S.pick_retry)
	ui.pick_retry:ToolTip(__tipwrap(S.pick_retry_tip))
end
ui.farm = pick_group:Find("Farm Scarce Tickets") or pick_group:Switch("Farm Scarce Tickets", false, "\u{f145}")
ui.farm:ForceLocalization(S.farm)
ui.farm:ToolTip(__tipwrap(S.farm_tip))
ui.pool_status = pick_group:Find("Pool Status") or pick_group:Label("Pool Status")
pcall(ui.pool_status.Visible, ui.pool_status, false)
ui.diff5_warn = pick_group:Find("Diff5 Warning") or pick_group:Label("Diff5 Warning")
pcall(ui.diff5_warn.ForceLocalization, ui.diff5_warn, S.diff5_warn)
pcall(ui.diff5_warn.ToolTip, ui.diff5_warn, S.diff5_warn_tip)
ui.ready = pick_group:Find("Ready Up") or pick_group:Switch("Ready Up", true, "\u{f00c}")
ui.ready:ForceLocalization(S.ready)
ui.ready:ToolTip(__tipwrap(S.ready_tip))

local upgrade_group = group("Upgrades", S.upgrades)
ui.apply = upgrade_group:Find("Spend Upgrade Points") or upgrade_group:Switch("Spend Upgrade Points", true, "\u{f062}")
ui.apply:ForceLocalization(S.apply)
ui.apply:ToolTip(__tipwrap(S.apply_tip))
ui.build = upgrade_group:Find("Build") or upgrade_group:Combo("Build", S.build_modes, 0)
ui.build:Icon("\u{f0ad}")
ui.build:ForceLocalization(S.build)
ui.buy_points = upgrade_group:Find("Buy Points With Cogs") or upgrade_group:Switch("Buy Points With Cogs", false, "\u{f013}")
ui.buy_points:ForceLocalization(S.buy_points)
ui.buy_points:ToolTip(__tipwrap(S.buy_tip))
ui.unlock = upgrade_group:Find("Unlock Heroes Mode") or upgrade_group:Combo("Unlock Heroes Mode", S.unlock_modes, 0)
ui.unlock:Icon("\u{f09c}")
ui.unlock:ForceLocalization(S.unlock)
ui.unlock:ToolTip(__tipwrap(S.unlock_tip))
ui.apply_now = upgrade_group:Find("Apply Now") or upgrade_group:Button("Apply Now", function() end)
ui.apply_now:ForceLocalization(S.apply_now)

local warn_shown
local function sync_priority()
	PAGES.sync_order()
	local mode = ui.priority:Get()
	local d5 = mode == 1 or mode == 7
	ACH.mode_diff5, ACH.mode_diff5_autobuy = d5, ui.unlock:Get() == 1
	if d5 ~= warn_shown and ui.diff5_warn.Visible then
		warn_shown = d5
		pcall(ui.diff5_warn.Visible, ui.diff5_warn, d5)
	end
end
sync_priority()


local EVENT_ID = 54
local ACTION_LEVEL, ACTION_COGS_IN, ACTION_COGS_OUT = 12000, 9000, 9001
local LEVEL_MAX, LEVEL_BASE, LEVEL_STEP, UNLOCK_COST = 80, 20, 2, 100

local MSG = {
	points = 7387, points_reply = 7388,
	buy_level = 9131, buy_level_reply = 9132,
	save = 9133, save_reply = 9134,
	unlock = 9139, unlock_reply = 9140,
}

local BLESSINGS = {
	primary_stat_1 = {id = 48, cost = 1}, primary_stat_2 = {id = 49, cost = 1}, all_stat_1 = {id = 112, cost = 1},
	starting_augment_1 = {id = 19, cost = 3}, primary_stat_3 = {id = 93, cost = 2}, starting_augment_2 = {id = 20, cost = 2},
	all_stat_2 = {id = 129, cost = 2}, starting_augment_3 = {id = 21, cost = 6},
	health_per_level_1 = {id = 29, cost = 1}, mana_per_level_1 = {id = 32, cost = 1}, potion_recovery_1 = {id = 34, cost = 1},
	starting_life_1 = {id = 41, cost = 3}, potion_recovery_2 = {id = 35, cost = 2}, mana_per_level_2 = {id = 33, cost = 2},
	health_per_level_2 = {id = 30, cost = 2}, max_life_1 = {id = 46, cost = 6},
	attack_damage_1 = {id = 121, cost = 1}, attack_speed_1 = {id = 51, cost = 1}, attack_damage_2 = {id = 122, cost = 1},
	attack_range_1 = {id = 54, cost = 3}, attack_speed_2 = {id = 52, cost = 2}, attack_damage_3 = {id = 123, cost = 2},
	attack_speed_pct_1 = {id = 96, cost = 2}, lifesteal_1 = {id = 62, cost = 6},
	cast_range_1 = {id = 58, cost = 1}, spell_amp_1 = {id = 60, cost = 1}, cast_range_2 = {id = 59, cost = 1},
	cooldown_1 = {id = 108, cost = 3}, spell_amp_2 = {id = 61, cost = 2}, aoe_bonus_1 = {id = 56, cost = 4},
	spell_amp_3 = {id = 100, cost = 2}, spell_lifesteal_1 = {id = 64, cost = 6},
	magic_resistance_1 = {id = 125, cost = 1}, movement_speed_1 = {id = 42, cost = 1}, armor_1 = {id = 124, cost = 1},
	evasion_1 = {id = 126, cost = 3}, movement_speed_2 = {id = 43, cost = 2}, magic_resistance_2 = {id = 127, cost = 2},
	movement_speed_3 = {id = 92, cost = 2}, movement_speed_pct_1 = {id = 44, cost = 6},
	starting_gold_1 = {id = 7, cost = 1}, shop_reroll_cost_1 = {id = 11, cost = 1}, starting_gold_2 = {id = 8, cost = 1},
	lto_slot_1 = {id = 23, cost = 3}, free_reroll_2 = {id = 12, cost = 2}, starting_gold_3 = {id = 9, cost = 2},
	free_reroll_3 = {id = 111, cost = 2}, shop_slot_1 = {id = 22, cost = 6},
}

local PLANS = {
	caster = {
		"health_per_level_1", "mana_per_level_1", "potion_recovery_1", "starting_life_1",
		"primary_stat_1", "primary_stat_2", "all_stat_1", "starting_augment_1",
		"cast_range_1", "spell_amp_1", "cast_range_2", "cooldown_1",
		"starting_gold_1", "shop_reroll_cost_1", "starting_gold_2", "lto_slot_1",
		"potion_recovery_2", "mana_per_level_2", "health_per_level_2", "max_life_1",
		"primary_stat_3", "starting_augment_2", "all_stat_2", "starting_augment_3",
		"spell_amp_2", "aoe_bonus_1", "spell_amp_3", "spell_lifesteal_1",
		"free_reroll_2", "starting_gold_3", "free_reroll_3", "shop_slot_1",
		"magic_resistance_1", "movement_speed_1", "armor_1", "evasion_1",
	},
	attacker = {
		"health_per_level_1", "mana_per_level_1", "potion_recovery_1", "starting_life_1",
		"primary_stat_1", "primary_stat_2", "all_stat_1", "starting_augment_1",
		"attack_damage_1", "attack_speed_1", "attack_damage_2", "attack_range_1",
		"starting_gold_1", "shop_reroll_cost_1", "starting_gold_2", "lto_slot_1",
		"potion_recovery_2", "mana_per_level_2", "health_per_level_2", "max_life_1",
		"primary_stat_3", "starting_augment_2", "all_stat_2", "starting_augment_3",
		"attack_speed_2", "attack_damage_3", "attack_speed_pct_1", "lifesteal_1",
		"free_reroll_2", "starting_gold_3", "free_reroll_3", "shop_slot_1",
		"magic_resistance_1", "movement_speed_1", "armor_1", "evasion_1", "movement_speed_2",
	},
}

local BLESSING_ROWS = {
	power = {"primary_stat_1", "primary_stat_2", "all_stat_1", "starting_augment_1", "primary_stat_3", "starting_augment_2", "all_stat_2", "starting_augment_3"},
	resources = {"health_per_level_1", "mana_per_level_1", "potion_recovery_1", "starting_life_1", "potion_recovery_2", "mana_per_level_2", "health_per_level_2", "max_life_1"},
	attack = {"attack_damage_1", "attack_speed_1", "attack_damage_2", "attack_range_1", "attack_speed_2", "attack_damage_3", "attack_speed_pct_1", "lifesteal_1"},
	spells = {"cast_range_1", "spell_amp_1", "cast_range_2", "cooldown_1", "spell_amp_2", "aoe_bonus_1", "spell_amp_3", "spell_lifesteal_1"},
	survival = {"magic_resistance_1", "movement_speed_1", "armor_1", "evasion_1", "movement_speed_2", "magic_resistance_2", "movement_speed_3", "movement_speed_pct_1"},
	shop = {"starting_gold_1", "shop_reroll_cost_1", "starting_gold_2", "lto_slot_1", "free_reroll_2", "starting_gold_3", "free_reroll_3", "shop_slot_1"},
}

local HEROES = {
	gyrocopter = {id = 72, attacker = true},
	crystal_maiden = {id = 5},
	shredder = {id = 98},
	legion_commander = {id = 104, attacker = true},
	lina = {id = 25, attacker = true},
	axe = {id = 2, unlock = 12012, attacker = true},
	sniper = {id = 35, unlock = 12010, attacker = true},
	mirana = {id = 9, unlock = 12003, attacker = true},
	kunkka = {id = 23, attacker = true},
	dark_seer = {id = 55},
	hoodwink = {id = 123, attacker = true},
	troll_warlord = {id = 95, unlock = 12004, attacker = true},
	venomancer = {id = 40, unlock = 12007},
	snapfire = {id = 128, unlock = 12005, attacker = true},
	void_spirit = {id = 126, unlock = 12011},
	muerta = {id = 138, unlock = 12002, attacker = true},
	ursa = {id = 70, unlock = 12014, attacker = true},
	mars = {id = 129, unlock = 12021, attacker = true},
	windrunner = {id = 21, unlock = 12020, attacker = true},
	keeper_of_the_light = {id = 90, unlock = 12019},
	spirit_breaker = {id = 71, unlock = 12016, attacker = true},
	techies = {id = 105, unlock = 12006},
	marci = {id = 136, unlock = 12009, attacker = true},
	kez = {id = 145, unlock = 12001, attacker = true},
	dazzle = {id = 50, unlock = 12015},
	oracle = {id = 111, unlock = 12018},
	arc_warden = {id = 113, unlock = 12017, attacker = true},
	invoker = {id = 74, unlock = 12008},
	largo = {id = 155, unlock = 12013},
	bex = {id = 150},
	dawnbreaker = {id = 135, unlock = 12022, attacker = true},
}

