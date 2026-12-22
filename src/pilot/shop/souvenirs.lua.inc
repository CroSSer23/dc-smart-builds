B.COLLECTION_SOUV = {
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
B.SOUV_RANGED = {side_gunner = true, admirals_cutlass = false, nishai_totem = false, dark_rift_scythe = false}
B.SOUV_CONFLICT = {berserkers_blood = "gorgons_gem", gorgons_gem = "berserkers_blood"}
B.SOUV_DISABLED = {unicycle = true, monkeys_paw = true, riftshadow_crystal = true}
B.RELIC_ROLE = {
	side_gunner = "phys", admirals_cutlass = "phys", dark_rift_scythe = "phys", berserkers_blood = "phys",
	gorgons_gem = "spell", aviators_radio = "spell", wingmans_badge = "spell", nishai_totem = "spell",
	supernova = "tank", veil_of_avernus = "tank", holy_persuasion = "summon", death_ward = "summon",
	chaotic_sacrifice = "summon", juxtapose = "summon", deploy_turrets = "summon",
	moon_glaive = "phys", blade_dance = "phys", tag_team = "phys", healing_hammer = "phys",
	napalm_array = "phys", gatling_core = "phys", lightning_hands = "phys", seed_repeater = "phys",
	kazurai_katana = "phys", tailwind = "phys", mark = "phys",
	chilling_cane = "spell", rocket_rig = "spell", arctic_coat = "spell", arcane_bolt = "spell", flak_bombs = "spell",
	aether_echoes = "spell", autocannon = "spell", wheel_of_fortune = "spell", ishkafels_kaleidoscope = "spell",
	aggrons_lucky_tibia = "spell", frostbite_skull = "spell", sun_beam = "spell", caustic_finale = "spell",
	barbed_plate = "tank", counter_helix = "tank", kraken_shell = "tank", bristleback = "tank",
	strygwyrs_tooth = "tank", jaw_of_the_vile = "tank", wild_raptors = "summon", froglings = "summon", bone_guard = "summon",
}
B.MOBILITY_ITEMS = {
	item_blink = "item_blink", item_arcane_blink = "item_arcane_blink", item_swift_blink = "item_swift_blink",
	item_overwhelming_blink = "item_overwhelming_blink", item_recipe_arcane_blink = "item_arcane_blink",
	item_recipe_swift_blink = "item_swift_blink", item_recipe_overwhelming_blink = "item_overwhelming_blink",
	item_wind_waker = "item_wind_waker", item_recipe_wind_waker = "item_wind_waker",
	item_cyclone = "item_cyclone", item_recipe_cyclone = "item_cyclone",
}
B.IMMOBILE_HEROES = {
	sniper = true, crystal_maiden = true, venomancer = true, dazzle = true, oracle = true, lina = true, muerta = true,
	keeper_of_the_light = true, gyrocopter = true, invoker = true, bex = true, axe = true, legion_commander = true,
	largo = true, dark_seer = true, kunkka = true, snapfire = true,
}
B.LARGO_CRITS = {"item_lesser_crit", "item_greater_crit", "item_dc_imp_claw", "item_imp_claw", "item_dc_khanda", "item_khanda"}
B.MOM_ITEMS = {"item_mask_of_madness", "item_dc_mask_of_madness", "item_slippers_of_the_abyss", "item_dc_slippers_of_the_abyss"}
B.AURA_FAMILY = {
	item_vladmir = "vladmir", item_ristuls_devotion = "vladmir", item_wraith_pact = "vladmir",
	item_mekansm = "greaves", item_guardian_greaves = "greaves",
	item_ancient_janggo = "bearing", item_boots_of_bearing = "bearing", item_dc_boots_of_bearing = "bearing",
	item_pipe = "pipe", item_crimson_guard = "crimson", item_assault = "assault", item_shivas_guard = "shiva",
}
B.UTILITY_KIND = {
	item_pipe = "magic", item_crimson_guard = "physical", item_mekansm = "heal", item_guardian_greaves = "heal",
	item_cyclone = "escape", item_wind_waker = "escape", item_force_staff = "escape", item_hurricane_pike = "escape",
	item_meteor_hammer = "area", item_starforge = "area", item_shivas_guard = "area", item_maelstrom = "area", item_mjollnir = "area",
}

function B.souv_owner()
	if B._souv_owner then return B._souv_owner end
	local owner = {}
	for hk, names in pairs(B.COLLECTION_SOUV) do
		for _, name in ipairs(names) do
			if name ~= "seed_repeater" then owner[name] = hk end
		end
	end
	B._souv_owner = owner
	return owner
end

function B.augment_relic(id)
	if type(id) ~= "string" then return nil end
	if id:find("shredder_twisted_chakram", 1, true) then return "warped_saw" end
	if not id:find("relic_", 1, true) then return nil end
	local name = id:gsub("^item_dark_carnival_affix_", ""):gsub("^item_dark_carnival_relic_", "relic_"):gsub("^dark_carnival_relic_", "relic_"):match("^relic_(.+)$")
	while name do
		if SOUVENIR_TIER[name] or ITEM_IDS["item_dark_carnival_relic_" .. name] then return name end
		name = name:match("^(.+)_[^_]+$")
	end
	return nil
end

function B.held_relics()
	local hero, now = Heroes.GetLocal(), os.clock()
	local c = B._held_rel_c
	if c and c.hero == hero and now < c.expires then return c.set end
	local set = {}
	B._held_rel_c = {hero = hero, expires = now + 1, set = set}
	if not (hero and Entities.Contains(hero)) then return set end
	for i, m in ipairs(NPC.GetModifiers(hero) or {}) do
		if i > 96 then break end
		local name = (Modifier.GetName(m) or ""):gsub("^modifier_", ""):gsub("^item_", "")
		local key = name:find("^dark_carnival_relic_") and B.augment_relic(name)
		if key then set[key] = true end
	end
	for _, slot in ipairs({0, 1, 2, 3, 4, 5, 6, 7, 8, 15, 16}) do
		local item = NPC.GetItemByIndex(hero, slot)
		local key = item and Entities.Contains(item) and (Ability.GetName(item) or ""):match("^item_dark_carnival_relic_(.+)$")
		if key then set[key] = true end
	end
	return set
end

function B.skip_souvenir(name)
	if type(name) ~= "string" then return false end
	local key = name:gsub("^item_dark_carnival_relic_", "")
	if B.SOUV_DISABLED[key] then return true end
	local hero = Heroes.GetLocal()
	if not hero then return false end
	local owner = B.souv_owner()[key]
	if owner then return strip_dc(hero_key()) ~= owner end
	local other = B.SOUV_CONFLICT[key]
	if other then return B.held_relics()[other] == true end
	local need = B.SOUV_RANGED[key]
	if need == nil then return false end
	return NPC.IsRanged(hero) ~= need
end

function B.souvenir_conflict(key, selected)
	return selected ~= nil and (selected[key] == true or selected[B.SOUV_CONFLICT[key] or ""] == true)
end

function B.inactive_affix(id, host)
	local key = B.augment_relic(id)
	if not key then return false end
	if B.skip_souvenir(key) then return true end
	if host == "item_dark_carnival_relic_" .. key then return false end
	return not Heroes.GetLocal() or not B.held_relics()[key]
end

function B.souvenir_fit(key, prof)
	if B.skip_souvenir(key) or B.held_relics()[key] then return 0 end
	if key == "kraken_shell" and B.kunkka_sabre() then return 1.45 end
	if not prof or not B.item_rules_on() then return 1 end
	local hero = Heroes.GetLocal()
	local primary = prof.primary or (hero and ATTRIBUTE[Hero.GetPrimaryAttribute(hero)])
	local role = (B.pve_profiles[prof.hero or strip_dc(hero_key())] or {})[1]
	if key == "berserkers_blood" then
		if prof.pressure or not prof.attacker then return 0 end
		return (primary == "str" and prof.surv) and 0.97 or 0.58
	elseif key == "gorgons_gem" then
		if primary == "str" then return 0 end
		if prof.dry or prof.pressure then return 0.48 end
		return prof.attacker and 0.65 or 1.12
	elseif key == "veil_of_avernus" and prof.pressure then return 0.80
	elseif key == "old_pebble" then
		if prof.attacker and primary ~= "str" then return (B.current_round() or 0) < 8 and 0.58 or 0.86 end
		return (role == "frontline" or (role == nil and prof.surv)) and 1.08 or 0.90
	elseif prof.dry and (key == "chilling_cane" or key == "frenzied_whistle") then return 0.54 end
	local group = B.RELIC_ROLE[key]
	if not group then return 1 end
	local fit = 1
	if group == "phys" then fit = prof.attacker and 1.16 or 0.76
	elseif group == "spell" then fit = prof.attacker and 0.83 or 1.12
	elseif group == "tank" then fit = (role == "frontline" or prof.surv or prof.pressure) and 1.18 or 0.94
	elseif group == "summon" and role == "summon" then fit = 1.18 end
	return fit + math.min(0.15, (B.run_vector()[group] or 0) * 0.05)
end

function B.largo_crit(name)
	if type(name) ~= "string" then return false end
	if name:sub(1, 12) == "item_recipe_" then name = "item_" .. name:sub(13) end
	local crit = false
	for _, n in ipairs(B.LARGO_CRITS) do if n == name then crit = true break end end
	return crit and strip_dc(hero_key()) == "largo"
end

function B.aura_family(name)
	if type(name) ~= "string" then return end
	if name:sub(1, 8) == "item_dc_" then name = "item_" .. name:sub(9) end
	return B.AURA_FAMILY[name] or B.AURA_FAMILY[(name:gsub("_dc$", ""))]
end

function B.purchase_block(name, refresh)
	local rules = B.item_rules_on()
	if rules and B.largo_crit(name) then return "largo_crit" end
	if type(name) ~= "string" then return end
	if name:sub(1, 12) == "item_recipe_" then name = "item_" .. name:sub(13) end
	if B.excluded(name) then return "user_ban" end
	if B.kunkka_sabre() then
		if name == "item_harpoon" or name == "item_dragon_lance" then return "keep_sabre" end
		if name == "item_echo_sabre" and B.count_owned("item_dragon_lance") > 0 then return "lance_owned" end
	end
	if B.skip_souvenir(name) then return "skip_souvenir" end
	if not rules then return end
	if name == "item_mask_of_madness" or name == "item_dc_mask_of_madness"
		or name == "item_slippers_of_the_abyss" or name == "item_dc_slippers_of_the_abyss" then
		local key = strip_dc(hero_key())
		local reason = key == "venomancer" and "veno_mom" or (key == "snapfire" and "snap_mom")
		if reason and not B.safe_slippers() then return reason end
	end
	local group = B.aura_family(name)
	if group and B.scan_ally_auras(refresh)[group] then return "ally_aura" end
	if name:find("^item_dc_craft_%d+$") and B.scan_ally_auras(refresh).vladmir
		and (B.count_owned("item_lifesteal") > 0 or B.count_owned("item_buckler") > 0 or B.count_owned("item_vladmir") > 0) then
		return "unverified_aura"
	end
end

function B.is_banned_item(name, v)
	if not name then return true end
	if B.purchase_block(name) then return true end
	return B.NEVER_BUY[name] == true
end

function B.mobility_ok(target, v, key)
	if not (ui.mobility and ui.mobility:Get()) then return false end
	if target == "item_cyclone" or target == "item_wind_waker" then
		if B.count_owned("item_wind_waker") > 0 then return false end
		if B.plan_index(target) or B.plan_index("item_wind_waker") or B.path_step(v, target) or B.path_step(v, "item_wind_waker") then
			return true
		end
		local rnd = B.current_round() or 0
		return target == "item_cyclone" and #(plan().items or {}) > 0 and (rnd >= 10 or (key == "ursa" and rnd >= 6))
	end
	if B.match_difficulty() < 4 or not B.IMMOBILE_HEROES[key] then return false end
	if not (v and v.data and (v.data.games or 0) >= 20) then return false end
	if B.path_step(v, target) then return true end
	local ss = B.smart_step(v, target)
	if ss and (ss.rank or 99) <= 8 and (ss.delta or 0) >= 0.02 then return true end
	local it = B.item_stat(v, target)
	return it ~= nil and (it.n or 0) >= 20 and (it.rate or 0) >= 0.12 and it.wr ~= nil and it.wr >= (v.data.wr or 0.5) + 0.025
end

function B.safe_slippers()
	if not ACH.is_target_relic("item_slippers_of_the_abyss") then return false end
	if B.count_owned("item_phase_boots") == 0 or B.count_owned("item_armlet") > 0
		or B.count_owned("item_berserkers_sabatons") > 0 or B.count_owned("item_slippers_of_the_abyss") > 0 then return false end
	local hero = Heroes.GetLocal()
	if not hero then return false end
	local cores = 0
	for slot = 0, 5 do
		local item = NPC.GetItemByIndex(hero, slot)
		local id = item and Ability.GetName(item)
		local d = id and ITEM_DATA[id]
		if d and not d.boots and id ~= "item_mask_of_madness" and id ~= "item_dc_mask_of_madness"
			and B.is_cap_item(id, item) and not B.is_raw_component(id) and B.item_cost(id, 0) >= 1500 then
			cores = cores + 1
			if cores >= 2 then return true end
		end
	end
	return false
end

function B.can_drain_now()
	local prof = shop.prof
	local att
	if prof then att = prof.attacker == true else att = not is_caster() end
	if not att or B.held_relics().gorgons_gem then return false end
	local hero = Heroes.GetLocal()
	local aps = hero and NPC.GetAttacksPerSecond and NPC.GetAttacksPerSecond(hero, false) or 0
	return aps == 0 or aps >= 0.65
end

function B.drain_block(name)
	if name ~= "item_satanic" and name ~= "item_lifesteal" then return false end
	if B.plan_index(name) then return false end
	if not B.can_drain_now() then return true end
	return name == "item_lifesteal" and (B.count_owned("item_satanic") > 0 or B.held_relics().jaw_of_the_vile == true)
end

function B.dyn_bans()
	local hero, now = Heroes.GetLocal(), os.clock()
	local c = B._dyn_ban_c
	if c and c.hero == hero and now < c.expires then return c.set end
	local set = {}
	B._dyn_ban_c = {hero = hero, expires = now + 1, set = set}
	local key = hero and strip_dc(hero_key()) or ""
	local v = hero and B.stats_view() or nil
	local mob_on = ui.mobility ~= nil and ui.mobility:Get() == true
	for name, target in pairs(B.MOBILITY_ITEMS) do
		if not (hero and B.mobility_ok(target, v, key)) and not (hero and mob_on and B.count_owned(name) > 0) then
			set[name] = true
		end
	end
	if not hero or not B.item_rules_on() then return set end
	local function started(name)
		local direct = 0
		for _, part in ipairs((ITEM_DATA[name] or {}).parts or {}) do
			if not part:find("^item_recipe_") and B.count_owned(part) > 0 then direct = direct + 1 end
		end
		if direct >= 2 then return true end
		for _, part in ipairs(B.all_parts(name)) do
			local d = ITEM_DATA[part]
			if d and d.parts and #d.parts > 0 and not d.boots and not B.SEMI_COMPONENTS[part] and B.count_owned(part) > 0 then return true end
		end
		return false
	end
	local function ban(name)
		if B.count_owned(name) == 0 and not B.plan_index(name) and not B.path_step(v, name) and not started(name) then
			set[name] = true
			set[name:gsub("^item_", "item_recipe_")] = true
		end
	end
	if key == "largo" then
		for _, name in ipairs(B.LARGO_CRITS) do ban(name) end
	end
	if (key == "venomancer" or key == "snapfire") and not B.safe_slippers() then
		for _, name in ipairs(B.MOM_ITEMS) do ban(name) end
	end
	local has, size = B.scan_ally_auras()
	if size >= 2 then
		local groups = {}
		for name in pairs(has) do
			local g = B.AURA_FAMILY[name]
			if g then groups[g] = true end
		end
		if next(groups) then
			local mine = {}
			for name, g in pairs(B.AURA_FAMILY) do
				if B.count_owned(name) > 0 then mine[g] = true end
			end
			for name, g in pairs(B.AURA_FAMILY) do
				if groups[g] and not mine[g] and not ACH.is_target_relic(name) then ban(name) end
			end
		end
	end
	return set
end

setmetatable(B.NEVER_BUY, {__index = function(_, k)
	if B.dyn_bans()[k] then return true end
	if type(k) == "string" and k:find("^item_") and B.purchase_block(k) then return true end
end})

function B.allow_partial_aura(o, money)
	if not o or B.AURA_FAMILY[o.item or ""] ~= "vladmir" or not B.item_rules_on() then return true end
	local _, n = B.scan_ally_auras()
	if n < 2 then return true end
	local total = math.max(o.cost or 0, o.parts_sum or 0)
	return total > 0 and (money or 0) >= total
end

function B.utility_loss(ctx, o, state, replaced)
	local kind = replaced and B.UTILITY_KIND[replaced.name]
	if not kind or kind == B.UTILITY_KIND[o.item or ""] then return 0 end
	if ctx.team and select(4, B.shop_roles(ctx, replaced.name)) then return 0 end
	local n = 0
	for _, e in ipairs(state.equipped or {}) do
		if B.UTILITY_KIND[e.name] == kind then n = n + 1 end
	end
	if n > 1 then return 0 end
	local need = (kind == "magic" and ctx.magic) or (kind == "physical" and ctx.team and not ctx.magic)
		or (kind == "heal" and ctx.team) or (kind == "escape" and (ctx.boss or ctx.hurt))
		or (kind == "area" and (ctx.wave or ctx.crowd) and not ctx.boss)
	return need and -0.08 or 0
end

function B.scroll_s_tier(aug, v, top, main)
	local wr_d = 0
	if v and v.scrolls and v.data and v.data.wr then
		local m = STATS.match_augment(v, B.affix_name(aug) or aug.ability, aug.lines or {})
		local row = m and v.scrolls[m]
		if row and row.wr then wr_d = row.wr - v.data.wr end
	end
	return (top and wr_d >= 0.03) or (main and (aug.rarity or 1) >= 3 and wr_d >= -0.005) or false
end

function B.charge_room(state, id)
	local erm = 0
	for _, e in ipairs(state.equipped or {}) do
		local d = ITEM_DATA[e.name]
		local act = (d and d.act and not B.TOGGLE_ONLY_ACT[e.name]) or (e.name == "item_echo_sabre" and B.kunkka_sabre())
		if not act and id and d and d.act and B.active_affix(e.name, id) and (e.cost or 0) >= 1800 then erm = erm + 1 end
	end
	erm = erm > 0 and math.max(0, math.min((state.ermacor_sockets or 0) - (state.ermacor_used or 0), state.empty_sockets or math.huge)) or 0
	local charge = state.charge_sockets or 0
	local free = math.max(0, math.min(charge - (state.charge_used or 0), state.empty_sockets or charge))
	return free + ((id and id:find("extra_charge", 1, true)) and (state.sabre_socket or 0) or 0) + erm, erm
end

function B.scroll_fits(entry, state)
	if not entry.needs_active then return true end
	return state ~= nil and B.charge_room(state, B.affix_name(entry.aug) or entry.aug.ability or "") > 0
end

