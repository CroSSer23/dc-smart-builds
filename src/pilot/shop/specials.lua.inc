local function read_specials(counts)
	local specials = {scrolls = {}, offers = {}, crafts = {}}
	local scrolls = find("EnchantmentScrollsContainer")
	if scrolls then
		local sp_parent = scrolls:GetParent()
		if sp_parent then
			each_child(sp_parent, function(p)
				if p == scrolls or not p:IsVisible() then return false end
				local lpid = (p:GetID() or ""):lower()
				local pt = p:GetPanelType() or ""
				if lpid:find("pin", 1, true) or lpid:find("lock", 1, true) or p:HasClass("PinButton") or p:HasClass("LockButton")
					or ((pt == "Button" or pt == "ToggleButton") and not specials.aug_pin_panel and (function()
						local pr = bounds(p)
						local lt = text_of(p)
						return pr and pr.w >= 14 and pr.w <= 60 and pr.h >= 14 and pr.h <= 60 and (not lt or lt == "")
					end)()) then
					specials.aug_pin_panel = p
					specials.aug_pinned = p:HasClass("Pinned") or p:HasClass("IsPinned") or p:HasClass("Locked")
						or p:HasClass("Selected") or p:HasClass("Active") or p:HasClass("Checked")
						or sp_parent:HasClass("Pinned") or sp_parent:HasClass("IsPinned") or sp_parent:HasClass("Locked")
				end
			end)
		end
	end
	for i = 0, scrolls and scrolls:GetChildCount() - 1 or -1 do
		local card = scrolls:GetChild(i)
		if card and card:IsVisible() then
			local entry = {rect = bounds(card), panel = card, kind = "scroll", index = i}
			each_child(card, function(p)
				if not p:IsVisible() then return false end
				local kind = p:GetPanelType()
				if kind == "DOTADarkCarnivalAugmentDetails" then entry.aug = read_augment(p) return false end
				local t = kind == "Label" and p:GetText()
				if t and is_number(t) then entry.price = number_of(t) end
			end)
			if entry.aug and entry.price then
				entry.aug.scroll_price = entry.price
				specials.scrolls[#specials.scrolls + 1] = entry
			end
		end
	end

	local offers = find("LimitedTimeOffersContainer")
	for i = 0, offers and offers:GetChildCount() - 1 or -1 do
		local card = offers:GetChild(i)
		if card and card:IsVisible() then
			local entry = {rect = bounds(card), panel = card, kind = "offer", index = i, augments = {}, discount = 0}
			local numbers = {}
			each_child(card, function(p)
				if not p:IsVisible() then return false end
				local kind = p:GetPanelType()
				if kind == "DOTADarkCarnivalAugmentDetails" then
					local aug = read_augment(p)
					if aug then
						aug.discounted = true
						entry.augments[#entry.augments + 1] = aug
					end
					return false
				end
				if kind == "Label" then
					local t = p:GetText()
					if t and t ~= "" then
						if t:find("%%") and t:find("-") then
							entry.discount = math.max(entry.discount, number_of(t) or 0)
						elseif is_number(t) then
							numbers[#numbers + 1] = number_of(t)
						elseif not entry.item then
							entry.item = item_by_title(t)
						end
					end
				end
			end)
			entry.price, entry.old = numbers[#numbers], numbers[1]
			if entry.item and entry.price then specials.offers[#specials.offers + 1] = entry end
		end
	end

	local life = find("LifeItem")
	if life and life:IsVisible() and not life:HasClass("AtMaxLives") and not life:HasClass("MaxLives") and not life:HasClass("Purchased") then
		local filled, total = 0, 0
		each_child(life, function(p)
			if p:HasClass("ShopLifeHeart") then
				total = total + 1
				local full
				for j = 0, p:GetChildCount() - 1 do
					local c = p:GetChild(j)
					if c and c:HasClass("ShopLifeHeartFilled") then full = c end
				end
				if full and full:IsVisible() then filled = filled + 1 end
				return false
			end
		end)
		local price, fallback_price, saw_max_lbl = nil, nil, false
		for _, t in ipairs(visible_labels(life)) do
			local up_l = upper(t)
			if up_l == "MAX" or up_l:find("MAX ", 1, true) or up_l:find("FULL", 1, true)
				or up_l:find("МАКС", 1, true) or up_l:find("ПОЛН", 1, true) then
				saw_max_lbl = true
			elseif is_number(t) then
				local n = number_of(t)
				if n and n >= 50 then price = n elseif n and n > 0 then fallback_price = n end
			end
		end
		price = price or fallback_price
		local at_max = saw_max_lbl or life:HasClass("FullLives")
		local raw_filled = filled
		local life_unknown = false
		if total > 0 and filled >= total then
			local dis_only = life:HasClass("Disabled") and not life:HasClass("CannotAfford")
			if at_max or dis_only then
				at_max = true
			else
				life_unknown = true
			end
		end
		if price and not at_max then specials.life = {price = price, filled = filled, total = total, unknown = life_unknown, rect = bounds(life), panel = life, kind = "life"} end
		local diag_k = string.format("%s|%d/%d|%d|%s", tostring(dialog and dialog.opened or 0), filled, total, raw_filled, tostring(at_max))
		if B.life_diag_key ~= diag_k then
			B.life_diag_key = diag_k
			Log.Write(string.format("[Build] Life read: filled %d/%d (raw %d, hearts counted by ShopLifeHeart/ShopLifeHeartFilled), at_max %s, max_lbl %s, FullLives %s, Disabled %s, CannotAfford %s, price %s",
				filled, total, raw_filled, tostring(at_max), tostring(saw_max_lbl), tostring(life:HasClass("FullLives")),
				tostring(life:HasClass("Disabled")), tostring(life:HasClass("CannotAfford")), tostring(price)))
		end
	end

	local reroll = find("RerollItem")
	if reroll and reroll:IsVisible() then
		local blocked = reroll:HasClass("Disabled") or reroll:HasClass("OutOfRerolls")
			or reroll:HasClass("NoRerolls") or reroll:HasClass("MaxRerolls")
			or reroll:HasClass("Locked") or reroll:HasClass("CannotAfford")
			or reroll:HasClass("Purchased")
		local ok_en, is_en = pcall(function() return reroll.IsEnabled and reroll:IsEnabled() end)
		if ok_en and is_en == false then blocked = true end
		local is_free, cost_num = false, nil
		for _, t in ipairs(visible_labels(reroll)) do
			local up_t = upper(t)
			if up_t:find("FREE", 1, true) or up_t:find("БЕСПЛАТ", 1, true) then
				is_free = true
			elseif is_number(t) then
				local n = number_of(t)
				if n and n >= 0 then cost_num = n end
			end
		end
		if is_free then
			specials.reroll = 0
		elseif cost_num ~= nil then
			specials.reroll = cost_num
		end
		specials.reroll_panel = reroll
		specials.reroll_ready = (not blocked) and (specials.reroll ~= nil)
	end
	read_craftable_specials(specials, counts)
	return specials
end

local LEVEL_GOLD = {[1] = 260, [2] = 500, [3] = 820, [4] = 1180, [5] = 1600, [6] = 2100, [7] = 2650, [8] = 3300}
local TIER_GOLD = {S = 3000, A = 2200, B = 1500, C = 900, D = 400}
local TOOL_GOLD = {
	item_dark_carnival_socket_tool_upgrade = 700, item_dark_carnival_socket_tool_duplicate = 900,
	item_dark_carnival_socket_tool_extract = 150, item_dark_carnival_socket_tool_cleanse = 1000,
}

local LINE_KINDS = {
	{0.45, {"PROJECTILE SPEED", "MISSILE SPEED", "СКОРОСТЬ СНАРЯД", "СКОРОСТИ СНАРЯД"}},
	{0.45, {"MOVESPEED", "MOVE SPEED", "MOVEMENT SPEED", "СКОРОСТЬ ПЕРЕДВ", "СКОРОСТИ ПЕРЕДВ"}},
	{1.5, {"LEVEL", "УРОВ"}},
	{1.35, {"WARD DAMAGE", "TOTEM DAMAGE", "УРОН ТОТЕМ", "УРОН ВАРД", "DPS", "DAMAGE PER SECOND", "УРОН В СЕК", "ПЕРИОДИЧЕСК"}},
	{1.3, {"DAMAGE", "УРОН", "CRIT", "КРИТ", "SPELL AMP", "УСИЛЕН"}},
	{1.25, {"COOLDOWN", "ПЕРЕЗАР", "TICK", "ИНТЕРВАЛ"}},
	{1.15, {"LIFESTEAL", "ВАМП", "HEAL", "ЛЕЧЕН", "HEALTH", "ЗДОРОВ", "ARMOR", "БРОН", "SHIELD", "БАРЬЕР", "ЩИТ"}},
	{1.1, {"ATTACK SPEED", "СКОРОСТЬ АТАК"}},
	{0.85, {"SLOW", "STUN", "ROOT", "ЗАМЕДЛ", "ОГЛУШ", "ОЦЕПЕН"}},
	{1.35, {"TARGETS", "STRIKES", "ROCKETS", "MISSILES", "PROJECTILES", "CHARGES", "COUNT", "ADDITIONAL", "EXTRA", "BOUNCES", "SPLITS",
		"ЦЕЛЕЙ", "УДАРОВ", "РАКЕТ", "СНАРЯДОВ", "ЗАРЯДОВ", "ДОПОЛНИТ", "ОТСКОК"}},
	{1.05, {"RADIUS", "AREA", "AOE", "РАДИУС", "ОБЛАСТ"}},
	{0.92, {"DURATION", "ДЛИТ"}},
	{0.65, {"CAST RANGE", "RANGE", "ДАЛЬН"}},
	{0.45, {"MANA", "МАН"}},
}

local LINE_STATS = {
	{"attack_speed", {"ATTACK SPEED", "СКОРОСТЬ АТАК"}},
	{"damage", {"DAMAGE", "УРОН"}},
	{"ms", {"MOVE", "ПЕРЕДВИЖ"}},
	{"hp", {"HEALTH", "ЗДОРОВ"}},
	{"mana", {"MANA", "МАН"}},
	{"spell_amp", {"SPELL AMP", "УСИЛЕН"}},
	{"str", {"STRENGTH", "СИЛ"}},
	{"agi", {"AGILITY", "ЛОВК"}},
	{"int", {"INTELL", "ИНТЕЛЛ"}},
	{"all", {"ALL", "ВСЕ"}},
	{"gold_cost", {"COST", "СТОИМ", "ЦЕН"}},
}

local function round(x)
	return math.floor(x + 0.5)
end

local function line_factor(line)
	local up = upper(line)
	local s = (up:match("(%-?)%d") == "-" and not (up:find("COOLDOWN", 1, true) or up:find("ПЕРЕЗАР", 1, true) or up:find("TICK", 1, true) or up:find("INTERVAL", 1, true) or up:find("ИНТЕРВАЛ", 1, true)
		or up:find("DAMAGE TAKEN", 1, true) or up:find("ПОЛУЧАЕМ", 1, true) or up:find("MANA COST", 1, true) or up:find("ЗАТРАТ", 1, true) or up:find("РАСХОД", 1, true)
		or up:find("СТОИМ", 1, true) or up:find("SLOW", 1, true) or up:find("ЗАМЕДЛ", 1, true))) and -1 or 1
	for _, entry in ipairs(LINE_KINDS) do
		for _, word in ipairs(entry[2]) do
			if up:find(word, 1, true) then return entry[1] * s end
		end
	end
	return 0.9 * s
end

local function line_gold(line, prof)
	local up = upper(line)
	local n = tonumber(up:match("(%d+%.?%d*)")) or 0
	for _, entry in ipairs(LINE_STATS) do
		for _, word in ipairs(entry[2]) do
			if up:find(word, 1, true) then
				if entry[1] == "gold_cost" then return n * 60 end
				return n * (GOLD_PER[entry[1]] or 50) * (prof.w[entry[1]] or 0.8)
			end
		end
	end
	return n * 20
end

B = {
	_pvalid = function(p) return p ~= nil and (p:IsValid() and true or false) end,
	_pbounds = function(p)
		if not p or not p:IsValid() then return nil end
		return p:GetBounds()
	end,
	_pfind = function(root, id) return root:FindChildTraverse(id) end,
	_ptext = function(p)
		if p:GetPanelType() == "Label" then return p:GetText() end
		return nil
	end,
	_pchild_cnt = function(p) return p:GetChildCount() end,
	_pchild_at = function(p, i) return p:GetChild(i) end,
	_pvis = function(p) return p:IsVisible() end,
	_pclass = function(p, cls) return p:HasClass(cls) end,
	_pid = function(p) return p:GetID() end,
	_pparent = function(p) return p:GetParent() end,
	NEVER_BUY = {
		item_flask = true, item_clarity = true, item_tango = true, item_tango_single = true,
		item_enchanted_mango = true, item_faerie_fire = true, item_blood_grenade = true,
		item_smoke_of_deceit = true, item_dust = true, item_ward_observer = true,
		item_ward_sentry = true, item_ward_dispenser = true, item_branches = true,
		item_tpscroll = true, item_famango = true, item_great_famango = true,
		item_greater_famango = true, item_bottle = true,
		item_rapier = true, item_caster_rapier = true,
	},
	EARLY_JUNK = {
		item_null_talisman = true, item_wraith_band = true, item_bracer = true, item_soul_ring = true,
		item_orb_of_corrosion = true, item_magic_wand = true, item_magic_stick = true,
		item_urn_of_shadows = true, item_falcon_blade = true, item_blight_stone = true,
		item_buckler = true, item_headdress = true, item_ring_of_basilius = true,
		item_dc_fairy_trinket = true, item_dc_keen_optic = true, item_quelling_blade = true,
		item_wind_lace = true, item_infused_raindrop = true, item_fluffy_hat = true,
		item_crown = true, item_diadem = true, item_cloak = true, item_ring_of_protection = true,
		item_gauntlets = true, item_slippers = true, item_mantle = true, item_circlet = true,
		item_sobi_mask = true, item_ring_of_regen = true, item_orb_of_venom = true,
		item_orb_of_frost = true, item_pers = true,
	},
	STANDALONE_NO_PARTS = {
		item_blink = true, item_ghost = true, item_glimmerdark_shield = true,
		item_guardian_shell = true, item_stonework_pendant = true, item_stony_coat = true,
		item_gravel_foot = true, item_carapace_of_qaldin = true, item_preserved_skull = true,
		item_sign_of_the_arachnid = true, item_ice_dragon_maw = true, item_ambient_sorcery = true,
		item_bogduggs_cudgel = true, item_bogduggs_lucky_femur = true,
		item_dagon_2 = true, item_dagon_3 = true, item_dagon_4 = true, item_dagon_5 = true,
	},
	SURVIVAL = {
		item_satanic = true, item_heart = true, item_skadi = true, item_black_king_bar = true,
		item_shivas_guard = true, item_octarine_core = true, item_bloodstone = true,
		item_assault = true, item_sange_and_yasha = true, item_kaya_and_sange = true,
		item_ristuls_devotion = true, item_consecrated_wraps = true, item_dc_giants_ring = true,
		item_eternal_shroud = true, item_berserkers_sabatons = true,
		item_slippers_of_the_abyss = true, item_treads_of_ermacor = true,
		item_dc_boots_of_bearing = true, item_dc_paladin_sword = true,
		item_vampire_fangs = true, item_lifesteal = true,
		item_sange = true, item_soul_booster = true,
	},
	SUPPORT_AURA = {
		item_mekansm = true, item_pavise = true, item_solar_crest = true, item_vladmir = true,
		item_glimmer_cape = true, item_pipe = true, item_crimson_guard = true,
		item_holy_locket = true, item_urn_of_shadows = true, item_spirit_vessel = true,
		item_medallion_of_courage = true, item_headdress = true, item_buckler = true,
		item_ring_of_basilius = true, item_force_staff = true, item_aeon_disk = true,
		item_lotus_orb = true, item_sphere = true, item_blade_mail = true,
		item_rod_of_atos = true, item_vanguard = true, item_dc_trickster_cloak = true,
		item_guardian_greaves = true, item_ancient_janggo = true, item_shadow_amulet = true,
	},
	swap_tried = {},
	swap_disabled = false,
	swap_next = 0,
	sockets_full_sig = nil,
}

function B.veno_d5()
	local ok, active = pcall(function()
		if not (Engine.IsInGame() and Engine.GetLevelNameShort() == "camp") then return false end
		local hero = Heroes.GetLocal()
		return hero and Entities.Contains(hero) and strip_dc(NPC.GetUnitName(hero)) == "npc_dota_hero_venomancer"
			and B.match_difficulty() == 5
	end)
	return ok and active == true
end

function B.clamp(x, lo, hi)
	if x < lo then return lo end
	if x > hi then return hi end
	return x
end

function B.stats_view()
	local hero = Heroes.GetLocal()
	return hero and STATS.view(NPC.GetUnitName(hero)) or nil
end

B.SKILL_AXES_SRC = {
	summon = "arc_warden_summon gyrocopter_side hoodwink_decoy invoker_forge",
	tank = "axe_one dark_seer_aggrandize dark_seer_normal invoker_quas kunkka_admirals mars_dauntless shredder_exposure",
	hit = "kez_kazurai marci_special mirana_celestial muerta_spectral snapfire_boomstick sniper_keen ursa_maul void_spirit_intrinsic",
	speed = "lina_fiery largo_double muerta_supernatural troll_warlord_switch legion_commander_outfight",
	magic = "bex_madness bex_tendril hoodwink_hunters invoker_emp invoker_exort kunkka_tidal legion_commander_overwhelming lina_flame shredder_flamethrower shredder_twisted shredder_whirling snapfire_scatterblast techies_mutually venomancer_poison void_spirit_aether",
	run = "gyrocopter_afterburner hoodwink_mistwoods invoker_ghost invoker_wex kez_grappling sniper_concussive spirit_breaker_bull windrunner_tailwind",
	heal = "crystal_maiden_glacial dawnbreaker_break dazzle_innate largo_healing oracle_diviners oracle_rain",
	cooldown = "hoodwink_bushwack hoodwink_bushwhack invoker_ice invoker_tornado keeper_of_the_light_bright keeper_of_the_light_will kez_falcon kez_talon largo_encore largo_fight",
}
