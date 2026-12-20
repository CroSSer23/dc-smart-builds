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
		priority_tip = "List Order: ticked heroes from top to bottom.\nDiff 5+ Heroes: ticked heroes without a Difficulty 5+ win go first. If none is free 15 s into hero selection, a cleared ticked hero is picked so the queue does not stall.\nRole-Balanced: ticked heroes ranked by the role your team lacks.\nRotate Checked: shuffles ticked heroes and avoids the last pick.\nSouvenirs: every unlocked hero missing a hero souvenir, ticks ignored, no Cogs spent.\nRelics: ticked heroes whose build fits missing relics.\nSouvenirs + Relics: both goals among ticked heroes.\n5+ List + Auto: ticked heroes first, then any free unlocked hero without a 5+ win. If none is free after 15 s, a cleared hero is picked.",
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
		priority_tip = "По списку: отмеченные герои сверху вниз.\nГерои 5+: сначала отмеченные герои без победы на 5+. Если через 15 с выбора свободных таких нет, берётся пройденный отмеченный, чтобы не стоять в лобби.\nРолевой: отмеченные герои по роли, которой не хватает команде.\nРотация: перемешивает отмеченных и не берёт прошлого героя.\nСувениры: все открытые герои без именного сувенира, отметки не нужны, шестерёнки не тратятся.\nРеликвии: отмеченные герои, чья сборка подходит под недостающие реликвии.\nСувениры + реликвии: обе цели среди отмеченных.\n5+ Список + авто: сначала отмеченные, затем любой свободный открытый герой без победы 5+. Если через 15 с таких нет, берётся пройденный.",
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
local pick_group = group("Hero Select", S.pick)
ui.auto_pick = pick_group:Find("Auto Pick") or pick_group:Switch("Auto Pick", true, "\u{f007}")
ui.auto_pick:ForceLocalization(S.auto_pick)
ui.auto_pick:ToolTip(S.pick_tip)
ui.by_role = pick_group:Find("Fill Missing Role") or pick_group:Switch("Fill Missing Role", false)
ui.priority = pick_group:Find("Hero Priority Mode") or pick_group:Combo("Hero Priority Mode", S.priority_modes, 0)
if #ui.priority:List() < #S.priority_modes then ui.priority:Update(S.priority_modes, ui.priority:Get()) end
if ui.by_role:Get() then
	if ui.priority:Get() == 0 then ui.priority:Set(2) end
	ui.by_role:Set(false)
end
pcall(ui.by_role.Visible, ui.by_role, false)
ui.priority:Icon("\u{f521}")
ui.priority:ForceLocalization(S.priority)
ui.priority:ToolTip(S.priority_tip)
do
	local gear = ui.auto_pick:Gear("Pick Delay Settings")
	ui.pick_delay = gear:Find("Pick Delay") or gear:Slider("Pick Delay", 0, 20, 0, "%ds")
	ui.pick_delay:ForceLocalization(S.pick_delay)
	ui.pick_delay:ToolTip(S.pick_delay_tip)
	ui.slot_stagger = gear:Find("Slot Stagger") or gear:Slider("Slot Stagger", 0, 3000, 600, "%dms")
	ui.slot_stagger:ForceLocalization(S.slot_stagger)
	ui.slot_stagger:ToolTip(S.slot_stagger_tip)
	ui.pick_retry = gear:Find("Pick Retry Delay") or gear:Slider("Pick Retry Delay", 1, 10, 4, "%ds")
	ui.pick_retry:ForceLocalization(S.pick_retry)
	ui.pick_retry:ToolTip(S.pick_retry_tip)
end
ui.farm = pick_group:Find("Farm Scarce Tickets") or pick_group:Switch("Farm Scarce Tickets", false, "\u{f145}")
ui.farm:ForceLocalization(S.farm)
ui.farm:ToolTip(S.farm_tip)
ui.pool_status = pick_group:Find("Pool Status") or pick_group:Label("Pool Status")
pcall(ui.pool_status.Visible, ui.pool_status, false)
ui.diff5_warn = pick_group:Find("Diff5 Warning") or pick_group:Label("Diff5 Warning")
pcall(ui.diff5_warn.ForceLocalization, ui.diff5_warn, S.diff5_warn)
pcall(ui.diff5_warn.ToolTip, ui.diff5_warn, S.diff5_warn_tip)
ui.ready = pick_group:Find("Ready Up") or pick_group:Switch("Ready Up", true, "\u{f00c}")
ui.ready:ForceLocalization(S.ready)
ui.ready:ToolTip(S.ready_tip)

local upgrade_group = group("Upgrades", S.upgrades)
ui.apply = upgrade_group:Find("Spend Upgrade Points") or upgrade_group:Switch("Spend Upgrade Points", true, "\u{f062}")
ui.apply:ForceLocalization(S.apply)
ui.apply:ToolTip(S.apply_tip)
ui.build = upgrade_group:Find("Build") or upgrade_group:Combo("Build", S.build_modes, 0)
ui.build:Icon("\u{f0ad}")
ui.build:ForceLocalization(S.build)
ui.buy_points = upgrade_group:Find("Buy Points With Cogs") or upgrade_group:Switch("Buy Points With Cogs", false, "\u{f013}")
ui.buy_points:ForceLocalization(S.buy_points)
ui.buy_points:ToolTip(S.buy_tip)
ui.unlock = upgrade_group:Find("Unlock Heroes Mode") or upgrade_group:Combo("Unlock Heroes Mode", S.unlock_modes, 0)
ui.unlock:Icon("\u{f09c}")
ui.unlock:ForceLocalization(S.unlock)
ui.unlock:ToolTip(S.unlock_tip)
ui.apply_now = upgrade_group:Find("Apply Now") or upgrade_group:Button("Apply Now", function() end)
ui.apply_now:ForceLocalization(S.apply_now)

local warn_shown
local function sync_priority()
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

local ORDER = {
	"axe", "largo", "shredder", "sniper", "gyrocopter", "crystal_maiden", "legion_commander", "lina", "troll_warlord",
	"mirana", "kunkka", "ursa", "mars", "windrunner", "dark_seer", "hoodwink", "venomancer", "snapfire",
	"void_spirit", "muerta", "keeper_of_the_light", "spirit_breaker", "techies", "marci", "kez",
	"dazzle", "oracle", "arc_warden", "invoker",
	"bex", "dawnbreaker",
}

local COLLECTION_SOUVENIRS = {
	arc_warden = {"flux_repulsor", "double_bubble", "blastfire_wraith", "attunement_core"},
	axe = {"raging_rotor", "red_mist_war_drum", "executioners_whetstone", "bloody_stew"},
	bex = {"bloated_bilesac", "fertile_wraps", "curse_whistle", "engorgers_orb"},
	crystal_maiden = {"frosty_locket", "miniature_igloo", "chilling_cane", "arctic_coat"},
	dark_seer = {"damathryx_belt", "quantum_knuckles", "ishkafels_kaleidoscope", "pocket_mirror"},
	dawnbreaker = {"gleaming_hammer", "sunward_armor", "pulsar_explosion", "solar_battery"},
	dazzle = {"dezun_charm", "gravediggers_cloak", "hexbloom_orchid", "nothl_sigil"},
	gyrocopter = {"rocket_rig", "aviators_radio", "napalm_array", "wingmans_badge"},
	hoodwink = {"seed_repeater", "bandits_net", "conifer_caltrops", "squirrel_scope"},
	invoker = {"frostbound_compass", "resounding_gong", "emberfall_gauntlets", "meteoric_lodestone", "solar_mirror"},
	keeper_of_the_light = {"celestial_saddle", "sanctified_shroud", "prayer_beads", "wizards_staff"},
	kez = {"adepts_talon", "kraws_old_faithful", "resonant_uchigatana", "shadowhawks_charm"},
	kunkka = {"sea_legs", "captains_wheel", "claddish_cutlass", "tiny_boat"},
	largo = {"bottomless_gullet", "frogling_flippers", "swan_song_score", "stomping_metronome"},
	legion_commander = {"pyrebrand", "bronze_legion_emblem", "stonehall_gauntlet", "commanders_warhorn"},
	lina = {"dancing_dragon", "brightest_core", "smoldering_soul", "splintered_bolt"},
	marci = {"porters_gauntlets", "springstep_boots", "royal_escort_sash", "tempest_wraps"},
	mars = {"boomstick", "total_rebuke", "legion_standard", "colosseum"},
	mirana = {"starcallers_sight", "moonlit_fletching", "moonstrider_saddle", "sunburst_quiver"},
	muerta = {"revenant_charm", "deadeye_flintlocks", "restless_round", "veilwalkers_shroud"},
	oracle = {"wheel_of_fortune", "fatespinners_threads", "pyromancers_flint", "false_prophets_manuscripts"},
	shredder = {"warped_saw", "barbed_plate", "whirlwind_rig", "lifeline_chain"},
	snapfire = {"spread_shooter", "sugarsnaps", "autocannon", "dragon_shells"},
	sniper = {"drum_magazine", "sawed_off_barrel", "training_scope", "flak_bombs"},
	spirit_breaker = {"frenzied_whistle", "imperators_regalia", "heavy_dice", "planeshifting_gauntlets"},
	techies = {"medic_spring", "spare_coil", "cluster_charge", "bombastic_ordnance"},
	troll_warlord = {"trick_hatchets", "berserkers_kit", "rage_band", "hypnotic_salts"},
	ursa = {"rampage_paws", "bear_scouts_sash", "dirty_claws", "sharp_shredders"},
	venomancer = {"miasma_fang", "serpent_locket", "nesting_urn", "spiteblood_gland"},
	void_spirit = {"dimensional_blade", "rift_aid_kit", "reverberating_gloves", "aether_echoes"},
	windrunner = {"sunbreeze_twine", "behemoths_sinew", "bladed_fletchettes", "scattering_prism"},
}

local RELIC_FITS = {
	item_dc_apex = {axe = true, legion_commander = true, gyrocopter = true, ursa = true, invoker = true},
	item_dc_arcanists_armor = {largo = true, oracle = true, dazzle = true, dark_seer = true, keeper_of_the_light = true},
	item_dc_vermillion_robe = {axe = true, shredder = true, dark_seer = true, mars = true, bex = true},
	item_dc_vindicators_axe = {troll_warlord = true, ursa = true, legion_commander = true, marci = true},
	item_dc_trickster_cloak = {oracle = true, dazzle = true, largo = true, keeper_of_the_light = true},
	item_dc_vambrace = {axe = true, mars = true, dawnbreaker = true, spirit_breaker = true},
	item_dc_force_boots = {crystal_maiden = true, oracle = true, dazzle = true, techies = true, sniper = true},
	item_dc_minotaur_horn = {axe = true, mars = true, shredder = true, spirit_breaker = true},
	item_dc_penta_edged_sword = {kunkka = true, legion_commander = true, dawnbreaker = true, kez = true, ursa = true},
	item_dc_princes_knife = {hoodwink = true, windrunner = true, sniper = true, gyrocopter = true},
	item_dc_elven_tunic = {muerta = true, windrunner = true, gyrocopter = true, mirana = true, troll_warlord = true},
	item_dc_khanda = {lina = true, sniper = true, mirana = true, arc_warden = true},
	item_necronomicon_4 = {largo = true, venomancer = true, invoker = true, oracle = true, dark_seer = true},
	item_dc_devils_will = {techies = true, void_spirit = true, lina = true, oracle = true, invoker = true},
}

local TICKET_WORLD = {11, 12}
local TICKET_REWARDS = {
	[1] = {
		gyrocopter = {1, 7, 9}, crystal_maiden = {2, 1, 1}, shredder = {1, 10, 1}, legion_commander = {5, 5, 11},
		lina = {2, 2, 4}, axe = {8, 7, 7}, sniper = {8, 8, 7}, mirana = {9, 5, 6}, kunkka = {7, 5, 5},
		dark_seer = {3, 3, 8}, hoodwink = {1, 6, 2}, troll_warlord = {4, 5, 7}, venomancer = {11, 11, 10},
		snapfire = {6, 9, 1}, void_spirit = {8, 3, 3}, muerta = {11, 11, 11}, ursa = {5, 9, 6}, mars = {5, 7, 5},
		windrunner = {8, 7, 9}, keeper_of_the_light = {9, 9, 9}, spirit_breaker = {10, 7, 10}, techies = {1, 1, 11},
		marci = {8, 7, 7}, kez = {7, 7, 5}, dazzle = {9, 6, 6}, oracle = {3, 3, 3}, arc_warden = {6, 9, 6},
		invoker = {2, 2, 4}, largo = {9, 3, 9}, bex = {9, 11, 6}, dawnbreaker = {1, 7, 9},
	},
	[2] = {
		gyrocopter = {3, 9, 10}, crystal_maiden = {1, 5, 6}, shredder = {7, 8, 3}, legion_commander = {4, 4, 3},
		lina = {6, 7, 9}, axe = {10, 10, 3}, sniper = {4, 4, 9}, mirana = {8, 8, 3}, kunkka = {7, 10, 11},
		dark_seer = {2, 2, 11}, hoodwink = {1, 5, 8}, troll_warlord = {3, 6, 7}, venomancer = {1, 1, 6},
		snapfire = {1, 1, 9}, void_spirit = {11, 6, 11}, muerta = {10, 10, 8}, ursa = {1, 1, 3}, mars = {3, 3, 4},
		windrunner = {9, 1, 3}, keeper_of_the_light = {9, 9, 11}, spirit_breaker = {3, 3, 3}, techies = {7, 7, 9},
		marci = {3, 9, 1}, kez = {4, 3, 6}, dazzle = {2, 2, 10}, oracle = {2, 2, 11}, arc_warden = {11, 11, 6},
		invoker = {6, 6, 11}, largo = {9, 6, 1}, bex = {8, 11, 10}, dawnbreaker = {9, 9, 10},
	},
}

local GS = (Enum and Enum.GameState) or {}
local STATE_HERO_SELECTION = GS.DOTA_GAMERULES_STATE_HERO_SELECTION or 2
local STATE_STRATEGY = GS.DOTA_GAMERULES_STATE_STRATEGY_TIME or 3
local STATE_GAME_IN_PROGRESS = GS.DOTA_GAMERULES_STATE_GAME_IN_PROGRESS or 5
local STATE_POST_GAME = GS.DOTA_GAMERULES_STATE_POST_GAME or 6

do
	local list = {}
	for _, name in ipairs(ORDER) do
		list[#list + 1] = {name, "panorama/images/heroes/icons/npc_dota_hero_" .. name .. "_png.vtex_c", true}
	end
	ui.heroes = pick_group:Find("Heroes") or pick_group:MultiSelect("Heroes", list, false)
	ui.heroes:Icon("\u{f0c0}")
	ui.heroes:ForceLocalization(S.heroes)
	ui.heroes:ToolTip(S.heroes_tip)
end

local gc = {
	account = nil,
	known = false,
	level = 0, cogs = 0,
	unlocked = {},
	pending = nil,
	pending_since = 0,
	saved = false,
	asked_at = -100,
}

local pick = {tried = {}, current = nil, since = 0, done = false, ready_sent = false, ready_at = 0}
local post = {in_match_since = nil, saw_in_progress = false, end_seen_at = nil, next_dc = 0, tries = 0, next_ui_scan = 0}

local function now() return os.clock() end

local function json_encode(tbl)
	if not JSON_MOD then return nil end
	if type(JSON_MOD.encode) == "function" then
		local ok, res = pcall(JSON_MOD.encode, JSON_MOD, tbl)
		if ok and type(res) == "string" then return res end
		local ok2, res2 = pcall(JSON_MOD.encode, tbl)
		if ok2 and type(res2) == "string" then return res2 end
	end
	return nil
end

local function json_decode(str)
	if not (JSON_MOD and type(str) == "string" and str ~= "") then return nil end
	if type(JSON_MOD.decode) == "function" then
		local ok, res = pcall(JSON_MOD.decode, JSON_MOD, str)
		if ok and type(res) == "table" then return res end
		local ok2, res2 = pcall(JSON_MOD.decode, str)
		if ok2 and type(res2) == "table" then return res2 end
	end
	return nil
end

local function account_id(force)
	local id, epoch = ACH.load(force)
	if gc.account_epoch ~= epoch then
		gc.account, gc.account_epoch = id, epoch
		gc.known, gc.saved, gc.pending, gc.points_at = false, false, nil, nil
		gc.level, gc.cogs, gc.spent, gc.unlocked, gc.diff5 = 0, 0, 0, {}, {}
		gc.asked_at = -100
	end
	return id
end

local function send_gc(name, body, msg_type, reply)
	if not (protobuf and protobuf.encodeFromJSON and GC and GC.SendMessage) then return false end
	local payload = json_encode(body)
	if not payload then return false end
	local ok, request = pcall(protobuf.encodeFromJSON, name, payload)
	if not (ok and request and request.binary) then return false end
	local ok_s = pcall(GC.SendMessage, request.binary, msg_type, request.size)
	if not ok_s then return false end
	gc.pending, gc.pending_since = reply, now()
	if reply ~= MSG.points_reply then gc.buy_at = now() end
	gc.sent_at = os.time()
	return true
end

local function ask_event_points()
	local account = account_id(true)
	if not account then return end
	gc.asked_at = now()
	send_gc("CMsgDOTAGetEventPoints", {event_id = EVENT_ID, account_id = account}, MSG.points, MSG.points_reply)
end

__require("assets.dc_shared").ach_ask_points = function()
	if gc.pending and now() - (gc.pending_since or 0) < 6 then return end
	ask_event_points()
end

local function is_unlocked(name)
	local hero = HEROES[name]
	if not hero then return false end
	if not hero.unlock then return true end
	account_id()
	if not gc.known then return true end
	return gc.unlocked[hero.unlock] == true
end

local HERO_PLAN = __require("assets.dc_hero_plan")

local function pick_mode()
	return ui.priority:Get()
end

local function diff5_active()
	local mode = pick_mode()
	return mode == 1 or mode == 7
end

local function teammate_picked_ids()
	local taken = {}
	local lp = Players.GetLocal()
	local ok_all, plist = pcall(Players.GetAll)
	if ok_all and type(plist) == "table" then
		for _, p in ipairs(plist) do
			if p ~= lp then
				local ok_td, td = pcall(Player.GetTeamData, p)
				local hid = ok_td and td and tonumber(td.selected_hero_id) or 0
				if hid > 0 then taken[hid] = true end
			end
		end
	end
	return taken
end

local relic_fit = {}
local function fit_for(hero)
	if relic_fit[hero] then return relic_fit[hero] end
	local paths = {}
	for _, name in ipairs((HERO_PLAN[hero] or {}).items or {}) do
		if ACH.is_relic(name) then paths[name] = 12 end
	end
	for name, heroes in pairs(RELIC_FITS) do
		if heroes[hero] and not paths[name] and ACH.is_relic(name) then paths[name] = 4 end
	end
	if hero == "largo" or hero == "venomancer" or hero == "snapfire" then
		paths.item_slippers_of_the_abyss, paths.item_dc_vindicators_axe = nil, nil
	end
	relic_fit[hero] = paths
	return paths
end

local function souvenir_unlocked(name)
	local hero = HEROES[name]
	if not hero then return false end
	if not hero.unlock or gc.known then return is_unlocked(name) end
	return (tonumber((ACH.gc_actions or {})[tostring(hero.unlock)]) or 0) > 0
end

local function collection_order(names, mode)
	if mode < 4 or mode > 6 then return names end
	local ages, rank, locked = {}, {}, 0
	for i, n in ipairs(ACH.collection_recent or {}) do ages[n] = i end
	for i, hero in ipairs(names) do
		local unique, rel, score = 0, 0, 0
		if mode ~= 5 then
			for _, key in ipairs(COLLECTION_SOUVENIRS[hero] or {}) do
				if not ACH.has_souvenir(key) then unique = unique + 1 end
			end
		end
		if mode ~= 4 then
			for name, w in pairs(fit_for(hero)) do
				if not ACH.has_relic(name) then rel, score = rel + 1, score + w end
			end
		end
		if mode ~= 4 or (unique > 0 and souvenir_unlocked(hero)) then
			rank[#rank + 1] = {hero = hero, index = i, age = ages[hero] or 32, unique = unique, relics = rel,
				score = unique * 8 + score, goals = (unique > 0 and 1 or 0) + (rel > 0 and 1 or 0)}
		elseif unique > 0 then
			locked = locked + 1
		end
	end
	table.sort(rank, function(a, b)
		if (a.goals > 0) ~= (b.goals > 0) then return a.goals > 0 end
		if a.age ~= b.age then return a.age > b.age end
		if a.goals ~= b.goals then return a.goals > b.goals end
		if a.score ~= b.score then return a.score > b.score end
		return a.index < b.index
	end)
	local out = {}
	for i, r in ipairs(rank) do out[i] = r.hero end
	return out, rank, locked
end

local tickets = {}

local function ticket_request()
	if not (ui.farm:Get() and ui.auto_pick:Get()) then return false end
	local world = TICKET_WORLD[gc.season or 0]
	local account = account_id()
	if not (world and account and protobuf and protobuf.encodeFromJSON and GC and GC.SendMessage) then return false end
	local t = now()
	if tickets.account ~= account or tickets.world ~= world then
		tickets.account, tickets.world, tickets.count, tickets.done, tickets.counts, tickets.due = account, world, 0, false, nil, 0
	end
	if tickets.done or tickets.count >= 3 or t < tickets.due then return false end
	tickets.count, tickets.due = tickets.count + 1, t + 3
	if tickets.count == 1 then tickets.first_at = t end
	local payload = json_encode({overworld_id = world})
	if not payload then return false end
	local ok, req = pcall(protobuf.encodeFromJSON, "CMsgClientToGCOverworldGetUserData", payload)
	if not (ok and req and req.binary) then return false end
	local ok_s = pcall(GC.SendMessage, req.binary, 8944, req.size)
	return ok_s
end

local function ticket_accept(r)
	if type(r) ~= "table" or tickets.done or not tickets.world or not ui.farm:Get() then return end
	local account = account_id()
	local user = r.user_data
	if type(user) ~= "table" or not account or tickets.account ~= account then return end
	if r.account_id ~= nil and tonumber(r.account_id) ~= account then return end
	if user.account_id ~= nil and tonumber(user.account_id) ~= account then return end
	local world = tonumber(r.overworld_id or user.overworld_id)
	if world and world ~= tickets.world then return end
	local rows = user.token_inventory and user.token_inventory.token_counts
	if type(rows) ~= "table" then return end
	local counts = {}
	for _, row in ipairs(rows) do
		local id, count = tonumber(row.token_id), tonumber(row.token_count)
		if id and count and count >= 0 then counts[id] = count end
	end
	tickets.counts, tickets.done = counts, true
	Log.Write("[DCAutoplay] Билеты события получены, учитываем при выборе героя")
end

local function ticket_waiting()
	return ui.farm:Get() and ui.auto_pick:Get() and (tickets.count or 0) > 0 and not tickets.done
		and now() - (tickets.first_at or 0) < 3
end

local function ticket_rank(list)
	local rewards = TICKET_REWARDS[gc.season or 0]
	local counts = tickets.counts
	if not (ui.farm:Get() and ui.auto_pick:Get() and rewards and counts and tickets.account == gc.account
		and tickets.world == TICKET_WORLD[gc.season]) then return list end
	local d5 = diff5_active()
	local scored = {}
	for i, hero in ipairs(list) do
		local ids = rewards[hero]
		local total = ids and 0 or math.huge
		for _, id in ipairs(ids or {}) do total = total + (counts[id] or 0) end
		scored[i] = {hero = hero, total = total, index = i, done = d5 and ACH.has_diff5(hero) and 1 or 0}
	end
	table.sort(scored, function(a, b)
		if a.done ~= b.done then return a.done < b.done end
		if a.total ~= b.total then return a.total < b.total end
		return a.index < b.index
	end)
	local result = {}
	for i, row in ipairs(scored) do result[i] = row.hero end
	return result
end

local function ranked(order)
	return collection_order(ticket_rank(order), pick_mode())
end

local function pool_status(text)
	if pick.pool_status == text then return end
	pick.pool_status = text
	if text then
		pcall(ui.pool_status.ForceLocalization, ui.pool_status, text)
		Log.Write("[DCAutoplay] " .. text)
	end
	pcall(ui.pool_status.Visible, ui.pool_status, text ~= nil)
end

local function souvenir_wait()
	if pick_mode() ~= 4 or ACH.gc_synced then return end
	if now() - (pick.select_started or 0) < 4 then return S.pool.sv_sync end
	if not next(ACH.souvenirs or {}) then return S.pool.sv_nodata end
end

local function remember_selection(hero)
	if not (hero and HEROES[hero]) then return end
	pick.last_picked = hero
	local mode = pick_mode()
	local recent = ACH.collection_recent or {}
	if mode < 4 or mode > 6 or recent[1] == hero then return end
	local fresh = {hero}
	for _, h in ipairs(recent) do
		if h ~= hero and HEROES[h] and #fresh < 31 then fresh[#fresh + 1] = h end
	end
	ACH.collection_recent = fresh
	ACH.save()
end

local function hero_order()
	if pick_mode() == 4 then
		local all = {}
		for i, name in ipairs(ORDER) do all[i] = name end
		return all, #all
	end
	local out = {}
	if ui.heroes and ui.heroes.ListEnabled then
		local ok, enabled = pcall(ui.heroes.ListEnabled, ui.heroes)
		if ok and type(enabled) == "table" then
			for _, name in ipairs(enabled) do
				if HEROES[name] then out[#out + 1] = name end
			end
		end
	end
	if #out == 0 then
		for _, name in ipairs(ORDER) do
			if ui.heroes:Get(name) then
				out[#out + 1] = name
			end
		end
	end
	if not diff5_active() then return out, #out end
	local need = {}
	for _, name in ipairs(out) do
		if not ACH.has_diff5(name) then need[#need + 1] = name end
	end
	return need, #out, out
end

local function level_cost(level)
	return LEVEL_BASE + LEVEL_STEP * level
end

local function affordable_levels(level, cogs)
	local n, spent = 0, 0
	while level + n < LEVEL_MAX and spent + level_cost(level + n) <= cogs do
		spent = spent + level_cost(level + n)
		n = n + 1
	end
	return n
end

local function hero_id(name)
	local def = HEROES[name]
	if not def then return 0 end
	if def.id == 0 then
		local ok, id = pcall(Engine.GetHeroIDByName, "npc_dota_hero_" .. name)
		if ok and type(id) == "number" and id > 0 then def.id = id end
	end
	return def.id
end

local function selected_hero_id()
	local player = Players.GetLocal()
	if not player then return 0 end
	local ok, td = pcall(Player.GetTeamData, player)
	return (ok and td and td.selected_hero_id) or 0
end

local function chosen_hero()
	local sid = selected_hero_id()
	if sid > 0 then
		for name in pairs(HEROES) do
			if hero_id(name) == sid then return name end
		end
	end
	if pick.current then return pick.current end
	local o = ranked((hero_order()))
	for _, name in ipairs(o) do
		if is_unlocked(name) then return name end
	end
	if o[1] then return o[1] end
	return "gyrocopter"
end

local function brain_upgrade_stats(hero_name)
	if not (STATS and STATS.view and hero_name) then return nil, nil end
	local npc = "npc_dota_hero_" .. hero_name
	local view = STATS.view(npc)
	local up = view and view.data and view.data.upgrades
	local base = view and view.data and view.data.wr
	if type(up) ~= "table" or (up.players or 0) < 20 then
		local h = STATS.heroes and STATS.heroes[npc]
		local all = type(h) == "table" and h.by_difficulty and h.by_difficulty.all
		if all and type(all.upgrades) == "table" and (all.upgrades.players or 0) > (type(up) == "table" and up.players or 0) then
			up, base = all.upgrades, all.wr
		end
	end
	if type(up) ~= "table" or type(up.rows) ~= "table" or (up.players or 0) < 20 then return nil, nil end
	return up.rows, base or 0.5
end

local function stats_plan(hero_name, points, attacker, fallback)
	local rows_data, base_wr = brain_upgrade_stats(hero_name)
	if not rows_data then return end
	local row_names = {"power", "resources", "attack", "spells", "survival", "shop"}
	local node_score = {}
	for _, rname in ipairs(row_names) do
		local rlist = BLESSING_ROWS[rname]
		local cells = type(rows_data[rname]) == "table" and rows_data[rname] or {}
		for idx = 1, #rlist do
			local c = cells[idx]
			local rate = nil
			local wr = base_wr
			if type(c) == "table" and type(c.rate) == "number" then
				rate = c.rate
				wr = (type(c.n) == "number" and c.n >= 10 and type(c.wr) == "number") and c.wr or base_wr
			end
			local off_role = (attacker and rname == "spells") or ((not attacker) and rname == "attack")
			local role_mult = (off_role and (rate or 0) < 0.35) and 0.32 or 1.0
			local delta = wr - base_wr
			if delta < -0.14 then delta = -0.14 elseif delta > 0.25 then delta = 0.25 end
			local nkey = rlist[idx]
			local cid = BLESSINGS[nkey] and BLESSINGS[nkey].cost or 1
			local imbalance = (cid >= 6 and 1.6) or (cid >= 3 and 1.3) or 1.0
			if rate then
				node_score[nkey] = math.max(0.001, math.sqrt(rate) * (1.0 + delta * 2.0) * role_mult * imbalance)
			else
				node_score[nkey] = math.max(0.001, 0.38 * role_mult * imbalance)
			end
		end
	end

	local depth = {power = 0, resources = 0, attack = 0, spells = 0, survival = 0, shop = 0}
	local taken_id, ids, used = {}, {}, 0
	while used < points do
		local rem = points - used
		local best_row, best_len, best_val, best_cost = nil, 0, 0, 0
		for _, rname in ipairs(row_names) do
			local rlist = BLESSING_ROWS[rname]
			local d0 = depth[rname]
			local row_end = #rlist
			local b_cost, b_sum = 0, 0
			for step = 1, math.min(4, row_end - d0) do
				local nkey = rlist[d0 + step]
				local row = BLESSINGS[nkey]
				if not row then break end
				b_cost = b_cost + row.cost
				if b_cost > rem then break end
				b_sum = b_sum + (node_score[nkey] or 0)
				local vpp = b_sum / (b_cost ^ 0.12)
				if vpp > best_val then
					best_row, best_len, best_val, best_cost = rname, step, vpp, b_cost
				end
			end
		end
		if not best_row or best_val <= 0.001 then break end
		local rlist = BLESSING_ROWS[best_row]
		for step = 1, best_len do
			local nkey = rlist[depth[best_row] + step]
			local row = BLESSINGS[nkey]
			ids[#ids + 1] = row.id
			taken_id[row.id] = true
		end
		depth[best_row] = depth[best_row] + best_len
		used = used + best_cost
	end
	if used < points then
		local node_pos = {}
		for _, rname in ipairs(row_names) do
			for idx, nkey in ipairs(BLESSING_ROWS[rname]) do
				node_pos[nkey] = {r = rname, i = idx}
			end
		end
		for _, nkey in ipairs(fallback) do
			local row = BLESSINGS[nkey]
			local np = node_pos[nkey]
			if row and np and not taken_id[row.id] and depth[np.r] == np.i - 1 and used + row.cost <= points then
				ids[#ids + 1] = row.id
				taken_id[row.id] = true
				depth[np.r] = np.i
				used = used + row.cost
			end
		end
	end
	if #ids > 0 then
		return ids, used
	end
end

local function plan_for(hero_name, points)
	local mode = ui.build:Get()
	local attacker = mode == 2 or (mode == 0 and HEROES[hero_name] and HEROES[hero_name].attacker)
	local fallback = PLANS[attacker and "attacker" or "caster"]

	if mode == 0 and points > 0 then
		local ids, used = stats_plan(hero_name, points, attacker, fallback)
		if ids then return ids, used end
	end

	local ids, used = {}, 0
	for _, node in ipairs(fallback) do
		local row = BLESSINGS[node]
		if used + row.cost > points then break end
		used = used + row.cost
		ids[#ids + 1] = row.id
	end
	return ids, used
end

local function next_unlock(taken)
	if pick_mode() == 4 then return end
	local d5 = diff5_active()
	local order = ranked((hero_order()))
	for _, name in ipairs(order) do
		local h = HEROES[name]
		local hid = hero_id(name)
		if h and h.unlock and hid > 0 and gc.unlocked[h.unlock] ~= true
			and (not d5 or (not ACH.has_diff5(name) and not (taken and taken[hid]) and not pick.tried[name])) then
			return name
		end
	end
end

local function diff5_purchase()
	if not (gc.known and diff5_active() and ui.unlock:Get() ~= 0) or pick.current or pick.done or selected_hero_id() > 0 then return end
	local taken = teammate_picked_ids()
	if ui.unlock:Get() ~= 2 then
		local names = pick_mode() == 7 and ORDER or hero_order()
		for _, name in ipairs(names) do
			local hid = hero_id(name)
			if not ACH.has_diff5(name) and not (hid > 0 and taken[hid]) and is_unlocked(name) then return end
		end
	end
	return next_unlock(taken)
end

local function saving_for_diff5()
	if not (diff5_active() and ui.unlock:Get() ~= 0) then return false end
	if not gc.known then return true end
	local mode = pick_mode()
	local names = mode == 7 and ORDER or hero_order()
	for _, n in ipairs(names) do
		if HEROES[n] and HEROES[n].unlock and gc.unlocked[HEROES[n].unlock] ~= true and not ACH.has_diff5(n) and (mode ~= 7 or ui.heroes:Get(n)) then return true end
	end
	return false
end

local function unlock_status(taken)
	local name = next_unlock(taken)
	if not name then return end
	if ui.unlock:Get() == 0 then return S.pool.d5_unlock_off .. name end
	local balance = math.floor(tonumber(gc.cogs) or 0)
	if balance < UNLOCK_COST then
		return string.format(S.pool.d5_cogs, name, balance, UNLOCK_COST, UNLOCK_COST - balance)
	end
	return S.pool.d5_unlock_ok .. name
end

local function upgrade_step()
	if not protobuf then return true end
	local owner = account_id()
	if not owner then return end
	if gc.pending then
		if now() - gc.pending_since > 6 then gc.pending = nil end
		return
	end
	local unlock_all = ui.unlock:Get() == 2
	local d5 = diff5_active()
	local unlock_enabled = unlock_all or (d5 and ui.unlock:Get() == 1)
	local age = gc.points_at and os.difftime(os.time(), gc.points_at)
	if not gc.known or (unlock_enabled and (not age or age < 0 or age > 15)) then
		if now() - gc.asked_at > 8 then ask_event_points() end
		return
	end
	local name
	if d5 then name = diff5_purchase() elseif unlock_all then name = next_unlock() end
	if name and gc.cogs >= UNLOCK_COST and now() >= (gc.unlock_fail_until or 0) and hero_id(name) > 0 then
		if account_id(true) ~= owner or not gc.known then return end
		Log.Write(string.format("[DCAutoplay] Запрошено открытие %s за %d шестерёнок", name, UNLOCK_COST))
		gc.known, gc.points_at = false, nil
		send_gc("CMsgClientToGCDarkCarnivalPurchaseHeroUnlock", {hero_id = hero_id(name)}, MSG.unlock, MSG.unlock_reply)
		return
	end
	if ui.buy_points:Get() and now() >= (gc.buy_fail_until or 0) and not saving_for_diff5() and not (unlock_all and gc.cogs >= UNLOCK_COST and now() < (gc.unlock_fail_until or 0)) then
		local n = affordable_levels(gc.level, gc.cogs)
		if n > 0 then
			gc.known, gc.points_at = false, nil
			send_gc("CMsgClientToGCDarkCarnivalPurchaseBlessingLevel", {current_level = gc.level, num_levels = n},
				MSG.buy_level, MSG.buy_level_reply)
			return
		end
	end
	if ui.apply:Get() and gc.level > 0 then
		local hero = chosen_hero()
		if gc.saved and gc.saved_hero ~= hero then gc.saved = false end
		if not gc.saved then
			gc.saved_hero = hero
			local ids = plan_for(hero, gc.level)
			if #ids > 0 then
				send_gc("CMsgClientToGCDarkCarnivalSaveActivatedBlessings", {blessings = {blessing_ids = ids}}, MSG.save, MSG.save_reply)
				return
			end
			gc.saved = true
		end
	end
	return true
end

local function read_points(actions, expected)
	local spent = actions[ACTION_COGS_OUT] or 0
	gc.spent = math.max(spent, gc.spent)
	local diff5 = {}
	for id, times in pairs(actions) do
		if times > 0 then
			if id > ACTION_LEVEL and id < ACTION_LEVEL + 100 then gc.unlocked[id] = true end
			local hero = ACH.GC_DIFF5_HEROES[id] or ACH.DIFF5_HERO_ORDER[id - 14400 + 1]
			if hero then diff5[hero] = true end
		end
	end
	if not expected then
		gc.points_at = nil
		return
	end
	gc.level = actions[ACTION_LEVEL] or 0
	gc.cogs = (actions[ACTION_COGS_IN] or 0) - spent
	gc.diff5, gc.known = diff5, true
	gc.points_at = spent >= gc.spent and os.time() or nil
	Log.Write(string.format("[DCAutoplay] " .. S.status_points, math.floor(gc.level), math.floor(gc.cogs)))
end

local function decode(name, msg)
	if not (protobuf and protobuf.decodeToJSON) then return nil end
	local ok, js = pcall(protobuf.decodeToJSON, name, msg.binary_buffer_recv, msg.size)
	if not (ok and js) then return nil end
	return json_decode(js)
end

local function own_reply(name, msg)
	local r = decode(name, msg)
	if not r or (r.account_id ~= nil and tonumber(r.account_id) ~= gc.account) then return nil end
	return r
end

function autoplay.OnGCMessage(msg)
	if not (msg and msg.binary_buffer_recv) then return true end
	local t = msg.msg_type
	if t ~= MSG.points_reply and t ~= MSG.buy_level_reply and t ~= MSG.unlock_reply and t ~= MSG.save_reply and t ~= 8945 then return true end
	if not account_id(true) then return true end
	if t == 8945 then
		ticket_accept(decode("CMsgClientToGCOverworldGetUserDataResponse", msg))
		return true
	end
	local age = gc.sent_at and os.difftime(os.time(), gc.sent_at)
	local expected = gc.pending == t and age and age >= 0 and age <= 6 and now() - gc.pending_since <= 6
	if t == MSG.points_reply then
		local r = decode("CMsgDOTAGetEventPointsResponse", msg)
		local season = type(r) == "table" and tonumber(r.event_id) == EVENT_ID and tonumber(r.account_id) == gc.account and tonumber(r.active_season_id)
		if season and season > 0 then gc.season = season end
		local actions, matched = ACH.on_gc_event_points(r)
		if actions then
			read_points(actions, expected)
			if expected then gc.pending = nil end
		elseif matched then
			gc.points_at = nil
		end
		return true
	end
	if not expected then return true end
	if t == MSG.buy_level_reply then
		local r = own_reply("CMsgClientToGCDarkCarnivalPurchaseBlessingLevelResponse", msg)
		if not r then return true end
		gc.pending, gc.known = nil, false
		if r.result ~= nil and r.result ~= "k_eSuccess" then gc.buy_fail_until = now() + 60 end
		Log.Write("[DCAutoplay] buy points: " .. tostring(r.result) .. " level " .. tostring(r.blessing_level))
	elseif t == MSG.unlock_reply then
		local r = own_reply("CMsgClientToGCDarkCarnivalPurchaseHeroUnlockResponse", msg)
		if not r then return true end
		gc.pending, gc.known = nil, false
		if r.result ~= nil and r.result ~= "k_eSuccess" then gc.unlock_fail_until = now() + 60 end
		Log.Write("[DCAutoplay] unlock: " .. tostring(r.result))
	elseif t == MSG.save_reply then
		local r = own_reply("CMsgClientToGCDarkCarnivalSaveActivatedBlessingsResponse", msg)
		if not r then return true end
		gc.pending, gc.saved = nil, true
		Log.Write("[DCAutoplay] save upgrades: " .. tostring(r.result))
	end
	return true
end

local function hero_by_id(id)
	if not id or id <= 0 then return nil end
	for name in pairs(HEROES) do
		if hero_id(name) == id then return name end
	end
end

local function my_slot_index()
	local lp = Players.GetLocal()
	if not lp then return 1, 1 end
	local ok_mp, my_pid = pcall(Player.GetPlayerID, lp)
	if not (ok_mp and type(my_pid) == "number") then return 1, 1 end
	local ok_t, my_team = pcall(Entity.GetTeamNum, lp)
	if not ok_t then my_team = nil end
	local pids = {}
	local ok_all, plist = pcall(Players.GetAll)
	if ok_all and type(plist) == "table" then
		for _, p in ipairs(plist) do
			local ok_id, pid = pcall(Player.GetPlayerID, p)
			if ok_id and type(pid) == "number" and pid >= 0 then
				local ok_pt, pteam = pcall(Entity.GetTeamNum, p)
				if not my_team or not ok_pt or not pteam or pteam == my_team then pids[#pids + 1] = pid end
			end
		end
	end
	table.sort(pids)
	for i = 1, #pids do
		if pids[i] == my_pid then return i, #pids end
	end
	return 1, math.max(1, #pids)
end

local function rotated_order(order)
	local signature = table.concat(order, ",")
	if pick.rot_order and pick.rot_signature == signature then return pick.rot_order end
	pick.rot_signature = signature
	local fresh, last_h = {}, nil
	for _, nm in ipairs(order) do
		if nm == pick.last_picked then last_h = nm else fresh[#fresh + 1] = nm end
	end
	for i = #fresh, 2, -1 do
		local j = math.random(1, i)
		fresh[i], fresh[j] = fresh[j], fresh[i]
	end
	if last_h then fresh[#fresh + 1] = last_h end
	pick.rot_order = fresh
	return fresh
end

local function role_ranked_order(order, picked_names)
	local tanks, supports, aoe_dps, boss_dps = 0, 0, 0, 0
	for _, nm in ipairs(picked_names) do
		local pr = TEAM.hero_primary_role(nm)
		if pr == "TANK_AURA" then tanks = tanks + 1
		elseif pr == "SUPPORT_HEAL" then supports = supports + 1
		elseif pr == "CARRY_AOE" then aoe_dps = aoe_dps + 1
		else boss_dps = boss_dps + 1 end
	end
	local need
	if tanks == 0 then
		need = "TANK_AURA"
	elseif supports == 0 then
		need = "SUPPORT_HEAL"
	elseif aoe_dps <= boss_dps then
		need = "CARRY_AOE"
	else
		need = "CARRY_BOSS"
	end
	local wr_delta = {}
	if STATS and STATS.tiers then
		local rows, _, overall = STATS.tiers()
		if type(rows) == "table" then
			local base = (overall and overall.wr) or 0.5
			for _, row in ipairs(rows) do
				if type(row.hero) == "string" and type(row.wr) == "number" then
					local short = row.hero:lower():gsub("^npc_dota_hero_", "")
					wr_delta[short] = math.max(-10, math.min(20, (row.wr - base) * 100))
				end
			end
		end
	end
	local scored = {}
	local n = #order
	for i, name in ipairs(order) do
		local pr = TEAM.hero_primary_role(name)
		local sc = (TEAM.BOT_TIER_BONUS[name] or 0) + (wr_delta[name] or 0) + (1 - i / (n + 1)) * 2.0
		if pr == need then
			sc = sc + 36
		elseif (need == "CARRY_AOE" or need == "CARRY_BOSS") and (pr == "CARRY_AOE" or pr == "CARRY_BOSS") then
			sc = sc + 26
		elseif TEAM.role_score(name, need) >= 80 then
			sc = sc + 16
		end
		scored[#scored + 1] = {name = name, sc = sc, i = i}
	end
	table.sort(scored, function(a, b)
		if a.sc ~= b.sc then return a.sc > b.sc end
		return a.i < b.i
	end)
	local out = {}
	for i = 1, #scored do out[i] = scored[i].name end
	return out, need
end

local function try_pick()
	if pick.done then return end
	local cur_hid = selected_hero_id()
	if cur_hid > 0 then
		pick.done = true
		remember_selection(hero_by_id(cur_hid))
		pool_status(nil)
		return
	end
	if gc.pending == MSG.unlock_reply and now() - (gc.pending_since or 0) < 4.5 then return end
	local mode = pick_mode()
	local d5 = diff5_active()
	if d5 and not gc.known and (now() - (pick.select_started or 0) <= 15 or now() - (gc.buy_at or -100) <= 15) then
		pool_status(S.pool.d5_wait)
		return
	end
	local waiting = souvenir_wait()
	if waiting then
		pool_status(waiting)
		return
	end
	if ticket_waiting() then return end
	local order, checked, checked_all = hero_order()
	local slot, team_sz = my_slot_index()
	if not pick.current and (pick.select_started or 0) > 0 then
		local base_d = tonumber(ui.pick_delay:Get()) or 0
		local stag_ms = tonumber(ui.slot_stagger:Get()) or 600
		local stag_s = (team_sz >= 2 and #order >= 2) and ((slot - 1) * stag_ms / 1000) or 0
		local wait_s = math.max(0, base_d) + math.max(0, stag_s)
		if wait_s > 0 and now() - pick.select_started < wait_s then return end
	end
	local retry_s = math.max(1, tonumber(ui.pick_retry:Get()) or 4)
	if pick.current and now() - pick.since < retry_s then return end
	if pick.current then
		pick.tried[pick.current] = true
		Log.Write(string.format("[DCAutoplay] Пик %s не подтвердился за %.1f с", pick.current, now() - pick.since))
		local re_hid = selected_hero_id()
		if re_hid > 0 then
			pick.done, pick.current = true, nil
			remember_selection(hero_by_id(re_hid))
			pool_status(nil)
			return
		end
	end
	pick.current = nil
	local taken = teammate_picked_ids()
	local picked_names = {}
	for name in pairs(HEROES) do
		if taken[hero_id(name)] then picked_names[#picked_names + 1] = name end
	end
	local mode_tag = "list"
	if d5 then
		mode_tag = mode == 7 and "diff5/list+auto" or "diff5"
	elseif mode == 2 and #order >= 2 and #picked_names > 0 then
		local need_role
		order, need_role = role_ranked_order(order, picked_names)
		mode_tag = "role:" .. tostring(need_role)
	elseif mode == 3 and #order >= 2 then
		order = rotated_order(order)
		mode_tag = "rotate"
	elseif mode >= 4 and mode <= 6 then
		mode_tag = ({"souvenirs", "relics", "collection"})[mode - 3]
	end
	local detail, locked
	order, detail, locked = ranked(order)
	if mode == 7 then
		local listed, open = {}, {}
		for _, n in ipairs(order) do listed[n] = true end
		for _, n in ipairs(ORDER) do
			local hid = hero_id(n)
			if not listed[n] and not ACH.has_diff5(n) and not (hid > 0 and taken[hid]) and is_unlocked(n) then
				open[#open + 1] = n
			end
		end
		if #open > 1 then open = role_ranked_order(open, picked_names) end
		local merged = {}
		for i, n in ipairs(order) do merged[i] = n end
		for _, n in ipairs(open) do merged[#merged + 1] = n end
		order = merged
	end
	local sig = mode_tag .. "|" .. table.concat(order, ",")
	if pick.last_order ~= sig then
		pick.last_order = sig
		Log.Write(string.format("[DCAutoplay] Порядок пика (slot=%d/%d, mode=%s): %s",
			slot, team_sz, mode_tag, #order > 0 and table.concat(order, ",") or "(пусто)"))
	end
	local strict = d5 or (mode >= 4 and mode <= 6)
	local passes = (mode == 4 or d5 or (strict and gc.known)) and 1 or 2
	for pass = 1, passes do
		for index, name in ipairs(order) do
			local hid = hero_id(name)
			if not pick.tried[name] and not (hid > 0 and taken[hid]) and (not d5 or not ACH.has_diff5(name))
				and (pass == 2 or is_unlocked(name)) then
				pool_status(nil)
				local row = detail and detail[index]
				if row then
					Log.Write(string.format("[DCAutoplay] %s · именные сувениры %d, подходящие реликвии %d", name, row.unique, row.relics))
				end
				pick.current, pick.since = name, now()
				gc.saved = false
				Log.Write(string.format("[DCAutoplay] Авто-пик героя: %s (slot=%d/%d, mode=%s%s)", name, slot, team_sz, mode_tag,
					pass == 2 and ", GC-данные неполные — берём по списку галочек" or ""))
				pcall(Engine.ExecuteCommand, "dota_select_hero npc_dota_hero_" .. name)
				return
			end
		end
	end
	if d5 and now() - (pick.select_started or 0) > 15 and gc.pending ~= MSG.unlock_reply then
		for _, name in ipairs((mode == 7 and #(checked_all or {}) == 0) and ORDER or checked_all or {}) do
			local hid = hero_id(name)
			if not pick.tried[name] and not (hid > 0 and taken[hid]) and is_unlocked(name) then
				pool_status(nil)
				pick.current, pick.since = name, now()
				gc.saved = false
				Log.Write(string.format("[DCAutoplay] Авто-пик героя: %s (slot=%d/%d, mode=%s, нет доступных непройденных на 5+ — берём из списка)", name, slot, team_sz, mode_tag))
				pcall(Engine.ExecuteCommand, "dota_select_hero npc_dota_hero_" .. name)
				return
			end
		end
	end
	if mode == 4 then
		if #order > 0 then
			pool_status(S.pool.sv_none)
		elseif (locked or 0) == 0 then
			pool_status(S.pool.sv_done)
		elseif gc.known then
			pool_status(S.pool.sv_locked)
		else
			pool_status(S.pool.sv_wait)
		end
	elseif strict then
		if d5 and not gc.known then
			pool_status(S.pool.d5_nodata)
		elseif d5 and #order == 0 and ((checked or 0) > 0 or mode == 7) then
			pool_status(S.pool.d5_cleared)
		elseif d5 and #order > 0 then
			pool_status(unlock_status(taken) or S.pool.d5_none)
		elseif #order == 0 and mode ~= 7 then
			pool_status(S.pool.empty)
		else
			pool_status(S.pool.none)
		end
	end
end

local READY_BTN_JS = [[
(function(){
	try {
		var root = $.GetContextPanel();
		if (!root) return;
		var isReadyBlocked = function(p) {
			if (!p || !p.IsValid || !p.IsValid()) return true;
			if (p.visible === false || p.enabled === false) return true;
			if ((p.actuallayoutwidth || 0) <= 20 || (p.actuallayoutheight || 0) <= 14) return true;
			if (p.actualopacity !== undefined && p.actualopacity <= 0.1) return true;
			if (p.BHasClass && (p.BHasClass("Disabled") || p.BHasClass("AlreadyReady") || p.BHasClass("IsReady") || p.BHasClass("Ready") || p.BHasClass("Checked") || p.BHasClass("Hidden"))) return true;
			return false;
		};
		var ids = [
			"ReadyUpButton", "ReadyButton", "LockInButton", "LockInHeroButton",
			"SkipIntoGameButton", "ConfirmPickButton", "HeroPickReadyButton",
			"DarkCarnivalReadyButton", "StrategyReadyButton", "ReadyCheckButton",
			"EnterGameButton", "StartGameButton", "PlayButton"
		];
		for (var i = 0; i < ids.length; i++) {
			var p = root.FindChildTraverse ? root.FindChildTraverse(ids[i]) : null;
			if (p && !isReadyBlocked(p)) {
				$.DispatchEvent("Activated", p, "mouse");
				return;
			}
		}
		var badRe = /(cancel|decline|disconnect|leave|abandon|random|repick|suggest|ban|unlock|upgrade|buy|shop|settings|close|back|exit|chat|отмен|отклон|отключ|выйт|покин|случайн|репик|предлож|бан|открыт|разблок|улучш|куп|лавк|настрой|закры|назад|чат|ожидан|не\s+готов)/i;
		var okExact = /^(ready|ready\s*up|i'?m\s*ready|lock\s*in|confirm|confirm\s*pick|skip|enter\s*game|start\s*game|continue|готов[аы]?|к\s*игре\s*готов[аы]?|подтвердить|подтверди|зафиксировать|пропустить|в\s*игру|начать\s*игру|продолжить)!?$/i;
		var skipSub = {'hudchat':1,'scoreboard':1,'minimap_container':1,'combat_events':1,'HeroGrid':1};
		var found = null;
		var walk = function(p, d) {
			if (!p || found || d > 11 || p.visible === false) return;
			var pid = p.id || '';
			if (skipSub[pid] || skipSub[pid.toLowerCase()]) return;
			if (p.actualopacity !== undefined && p.actualopacity <= 0.1) return;
			var pt = p.paneltype || '';
			if (pt === 'Button' || pt === 'TextButton' || pt === 'ToggleButton') {
				if (!isReadyBlocked(p) && !badRe.test(pid)) {
					var lblText = '';
					var collect = function(q, qd) {
						if (!q || qd > 4 || q.visible === false) return;
						if (q.paneltype === 'Label' && q.text) {
							var tx = String(q.text).trim();
							if (tx) lblText = lblText ? (lblText + ' ' + tx) : tx;
						}
						var cn = q.GetChildCount ? q.GetChildCount() : 0;
						for (var j = 0; j < cn; j++) collect(q.GetChild(j), qd + 1);
					};
					collect(p, 0);
					if (lblText && lblText.length <= 28 && !badRe.test(lblText) && okExact.test(lblText)) {
						var lid = pid.toLowerCase();
						if (lid.indexOf('ready') !== -1 || lid.indexOf('lock') !== -1 || lid.indexOf('confirm') !== -1
							|| lid.indexOf('skip') !== -1 || lid.indexOf('start') !== -1 || lid.indexOf('play') !== -1
							|| (p.actuallayoutwidth || 0) >= 90) {
							found = p;
							return;
						}
					}
				}
			}
			var n = p.GetChildCount ? p.GetChildCount() : 0;
			for (var k = 0; k < n; k++) walk(p.GetChild(k), d + 1);
		};
		walk(root, 0);
		if (found) $.DispatchEvent("Activated", found, "mouse");
	} catch (e) {}
})();
]]

local function send_ready()
	pcall(Engine.ExecuteCommand, "skip_into_game")
	if not (Panorama and Panorama.GetPanelByName and Engine and Engine.RunScript) then return end
	local ok_h, hud = pcall(Panorama.GetPanelByName, "DotaHud", false)
	if ok_h and hud then
		pcall(Engine.RunScript, READY_BTN_JS, hud)
	end
	local ok_c, cur = pcall(Panorama.GetPanelByName, "CustomUIRoot", false)
	if ok_c and cur and cur ~= hud then
		pcall(Engine.RunScript, READY_BTN_JS, cur)
	end
end

local function local_result(t, ending)
	if not post.match_id or not post.saw_in_progress then return end
	if not ending then
		if post.diff5_hero or not (STATS and STATS.read_difficulty) then return end
		local ok_d, d = pcall(STATS.read_difficulty)
		d = ok_d and tonumber(d) or 0
		if d < 5 or d > 6 or not STATS._diff_from_hud then return end
		local hero = Heroes.GetLocal()
		if not (hero and Entity.IsEntity(hero)) then return end
		local name = (NPC.GetUnitName(hero) or ""):gsub("^npc_dota_hero_", "")
		if HEROES[name] then post.diff5_hero = name end
		return
	end
	if not post.diff5_hero or post.result_done or (post.result_next and t and t < post.result_next) then return end
	post.result_next = t and t + 1 or nil
	local ok, raw = pcall(GameRules.GetLobbyObjectJson)
	if not (ok and raw) then return end
	local outcome, mid = ACH.parse_lobby_outcome(raw)
	if not outcome or mid == "" or mid ~= tostring(post.match_id) then return end
	post.result_done = true
	if outcome == "win" then ACH.mark_diff5(post.diff5_hero) end
end

local function reset_post()
	post.diff5_hero, post.result_done, post.result_next = nil, nil, nil
	post.in_progress_since = nil
	post.saw_in_progress = false
	post.saw_zero_end_time = false
	post.end_seen_at = nil
	post.next_dc = 0
	post.tries = 0
end

local function in_mode()
	return Engine.GetLevelNameShort() == "camp"
end

local was_selecting = false
local manual = false

function autoplay.OnFrame()
	local t = now()
	if not manual and t < (post.frame_next or 0) then return end
	sync_priority()
	if STATS and STATS.load_hero and t >= (gc.stats_next or 0) then
		gc.stats_next = t + 5.0
		STATS.load_index()
		local ch = chosen_hero()
		if ch then STATS.load_hero("npc_dota_hero_" .. ch) end
	end
	if manual and upgrade_step() then manual = false end
	if not in_mode() then
		was_selecting = false
		reset_post()
		post.match_id = nil
		post.frame_next = t + 0.5
		return
	end
	local ok_ig, in_game = pcall(Engine.IsInGame)
	in_game = (ok_ig and in_game == true)
	local ok_st, state = pcall(GameRules.GetGameState)
	state = ok_st and state or 0
	post.frame_next = t + ((state == STATE_GAME_IN_PROGRESS) and 0.45 or 0.15)

	if in_game then
		local ok_mid, mid = false, 0
		if GameRules.GetMatchID then ok_mid, mid = pcall(GameRules.GetMatchID) end
		if ok_mid and mid and tostring(mid) ~= "0" and post.match_id ~= mid then
			if post.match_id then reset_post() end
			post.match_id = mid
		end
		if state == STATE_HERO_SELECTION or state == STATE_STRATEGY then reset_post() end
		local ok_et, end_t = false, 0
		if GameRules.GetGameEndTime then ok_et, end_t = pcall(GameRules.GetGameEndTime) end
		end_t = (ok_et and type(end_t) == "number") and end_t or 0
		if state == STATE_GAME_IN_PROGRESS then
			if not post.saw_in_progress then
				post.saw_in_progress = true
				post.in_progress_since = t
			end
			if end_t <= 0 then post.saw_zero_end_time = true end
			local_result(t, false)
		elseif state == STATE_POST_GAME then
			local_result(t, true)
		end

		if not post.dc_w then post.dc_w = PAGES.find(PAGES.service, "Auto-Leave", "Auto Disconnect End") end
		if not post.sp_w then post.sp_w = PAGES.find(PAGES.main, "Self-Play", "Enable") end
		local want_dc = post.dc_w and post.dc_w:Get() and (not post.sp_w or post.sp_w:Get())
		if want_dc and post.saw_in_progress and post.in_progress_since and (t - post.in_progress_since >= 15) then
			local by_end_t = post.saw_zero_end_time and end_t > 1 and state ~= STATE_GAME_IN_PROGRESS
				and state ~= STATE_HERO_SELECTION and state ~= STATE_STRATEGY
			if state == STATE_POST_GAME or by_end_t then
				post.end_seen_at = post.end_seen_at or t
				if not post.del_w then post.del_w = PAGES.find(PAGES.service, "Auto-Leave", "End Disconnect Delay") end
				local delay = (post.del_w and post.del_w:Get()) or 3
				if t - post.end_seen_at >= delay and t >= (post.next_dc or 0) and post.tries < 3 then
					post.next_dc = t + 3.0
					post.tries = post.tries + 1
					__require("assets.dc_shared").leaving_at = os.clock()
					local clicked = false
					if post.tries == 1 and Panorama and Panorama.GetPanelByName and Engine.RunScript then
						local ok_h, hud = pcall(Panorama.GetPanelByName, "DotaHud", false)
						local ok_b, btn = pcall(function()
							if not (ok_h and hud and hud:IsValid() and hud:IsVisible()) then return nil end
							local b = hud:FindChildTraverse("DarkCarnivalContinueButton") or hud:FindChildTraverse("ContinueButton")
							return b and b:IsValid() and b:IsVisible() and b or nil
						end)
						if ok_b and btn then
							local ok_c, r_c = pcall(Engine.RunScript, "try { $.DispatchEvent('Activated', $.GetContextPanel(), 'mouse'); } catch (e) {}", btn)
							clicked = ok_c and r_c ~= false
						end
					end
					Log.Write(string.format("[DCAutoplay] Матч завершён (state=%s, end_t=%.1f, why=%s) — %s (попытка %d/3).",
						tostring(state), end_t, state == STATE_POST_GAME and "POST_GAME" or "end_time",
						clicked and "нажата кнопка Продолжить" or "быстрый disconnect", math.floor(post.tries)))
					if not clicked then pcall(Engine.ExecuteCommand, "disconnect") end
				end
				return
			else
				post.end_seen_at = nil
			end
		else
			post.end_seen_at = nil
		end
	else
		reset_post()
	end

	local selecting = state == STATE_HERO_SELECTION or state == STATE_STRATEGY
	if selecting and not was_selecting then
		gc.known, gc.saved, gc.pending = false, false, nil
		pick.tried, pick.current, pick.since, pick.done, pick.ready_sent, pick.ready_at, pick.ready_tries = {}, nil, 0, false, false, 0, 0
		pick.sel_at, pick.select_started, pick.rot_order, pick.last_order = t, t, nil, nil
		tickets.account = nil
		pool_status(nil)
		local m = pick_mode()
		if ui.auto_pick:Get() and m >= 4 and m <= 6 then pcall(ACH.request_gc_sync) end
		pick.last_state = state
	elseif selecting and pick.last_state ~= state then
		pick.last_state = state
		pick.ready_sent, pick.ready_at, pick.ready_tries = false, 0, 0
	end
	was_selecting = selecting
	if not selecting then
		pool_status(nil)
		return
	end

	if state == STATE_HERO_SELECTION then ticket_request() end
	if ui.apply:Get() or ui.buy_points:Get() or ui.unlock:Get() == 2 or (ACH.diff5_mode() and ACH.mode_diff5_autobuy == true) then
		upgrade_step()
	elseif state == STATE_HERO_SELECTION and ui.auto_pick:Get() and not gc.known and (not gc.pending or t - gc.pending_since > 6) and t - gc.asked_at > 8 then
		ask_event_points()
	end
	if state == STATE_HERO_SELECTION and ui.auto_pick:Get() and (gc.known or t - gc.asked_at > 4) then
		try_pick()
	end
	if ui.ready:Get() and selected_hero_id() > 0 then
		local upgrades_busy = protobuf ~= nil and ((ui.apply:Get() and not gc.saved and gc.level > 0 and t - gc.asked_at < 12 and t - (pick.sel_at or 0) < 20) or (gc.pending ~= nil and t - gc.pending_since <= 6))
		if not upgrades_busy then
			if not pick.ready_sent then
				pick.ready_sent = true
				pick.ready_at = t
				pick.ready_tries = 1
				Log.Write("[DCAutoplay] Герой выбран — жмём Ready Up (skip_into_game + UI).")
				send_ready()
			elseif (pick.ready_tries or 0) < 8 and t - (pick.ready_at or 0) >= 3.0 then
				pick.ready_at = t
				pick.ready_tries = (pick.ready_tries or 0) + 1
				send_ready()
			end
		end
	end
end

function autoplay.OnGameEnd()
	local_result(nil, true)
	reset_post()
	post.match_id = nil
	post.frame_next = nil
	was_selecting = false
end

ui.apply_now:SetCallback(function()
	gc.known, gc.saved, gc.pending = false, false, nil
	manual = true
	ask_event_points()
end)

return autoplay
end)()}

