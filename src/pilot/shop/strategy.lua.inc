B.pve_profiles = {
	crystal_maiden = {"channel", "arcane_boots", "kaya", "black_king_bar", "aether_lens"},
	lina = {"ranged", "power_treads", "maelstrom", "dragon_lance"},
	gyrocopter = {"ranged", "power_treads", "maelstrom", "lesser_crit"},
	dark_seer = {"frontline", "arcane_boots", "veil_of_discord", "kaya_and_sange"},
	legion_commander = {"duelist", "phase_boots", "armlet", "echo_sabre"},
	shredder = {"frontline", "arcane_boots", "kaya", "bloodstone"},
	kunkka = {"cleave", "phase_boots", "lesser_crit", "echo_sabre"},
	hoodwink = {"ranged", "power_treads", "maelstrom", "aether_lens"},
	axe = {"frontline", "phase_boots", "blade_mail", "vanguard"},
	largo = {"support", "arcane_boots", "mekansm", "kaya_and_sange", "kaya"},
	mars = {"cleave", "phase_boots", "echo_sabre", "sange"},
	sniper = {"ranged", "power_treads", "maelstrom", "dragon_lance"},
	techies = {"burst", "arcane_boots", "kaya", "veil_of_discord"},
	snapfire = {"ranged", "power_treads", "lesser_crit", "dragon_lance"},
	venomancer = {"summon", "arcane_boots", "veil_of_discord", "ultimate_scepter"},
	mirana = {"ranged", "power_treads", "maelstrom", "yasha"},
	void_spirit = {"burst", "arcane_boots", "kaya", "echo_sabre"},
	windrunner = {"ranged", "power_treads", "maelstrom", "dragon_lance"},
	muerta = {"ranged", "power_treads", "maelstrom", "dragon_lance"},
	marci = {"duelist", "phase_boots", "armlet", "basher"},
	troll_warlord = {"duelist", "power_treads", "maelstrom", "yasha"},
	kez = {"duelist", "phase_boots", "lesser_crit", "yasha"},
	dazzle = {"support", "arcane_boots", "mekansm", "aether_lens", "kaya"},
	arc_warden = {"summon", "power_treads", "maelstrom", "ultimate_scepter"},
	invoker = {"burst", "arcane_boots", "kaya", "ultimate_scepter"},
	keeper_of_the_light = {"burst", "tranquil_boots", "kaya", "aether_lens"},
	bex = {"channel", "arcane_boots", "kaya", "aether_lens"},
	dawnbreaker = {"cleave", "phase_boots", "echo_sabre", "armlet"},
	ursa = {"duelist", "phase_boots", "bfury", "basher"},
	spirit_breaker = {"cleave", "phase_boots", "sange", "yasha"},
	oracle = {"support", "arcane_boots", "aether_lens", "mekansm", "kaya", "kaya_and_sange", "ultimate_scepter", "octarine_core"},
}

function B.shop_mode()
	local i = ui.shop_mode and ui.shop_mode:Get() or 0
	return B.STRAT.modes[math.floor(i) + 1] or "current"
end

function B.is_pre_boss_shop()
	local rnd = B.current_round()
	local stg = tostring(__require("assets.dc_shared").run_stage or ""):lower()
	local sn = tonumber(stg:match("^combat_(%d+)"))
	if sn == 1 or rnd == 1 then return false end
	if B.is_final_shop() then return true end
	if sn then return sn == 3 or sn == 8 or sn >= 13 end
	return rnd == 3 or rnd == 8 or rnd >= 13
end

function B.boss_lives_only()
	return not ui.max_lives:Get() and ui.boss_lives ~= nil and ui.boss_lives:Get() == true and B.is_pre_boss_shop()
end

function B.record_departure(left)
	local r = B.current_round()
	if type(left) == "number" and left >= 0 and r > 0 then
		B.departure = {hero = Heroes.GetLocal(), round = r, left = left}
	end
end

function B.shop_budget(round, cash)
	local prev = B.departure
	if prev and (prev.hero ~= Heroes.GetLocal() or round < prev.round) then
		B.departure, B.income = nil, nil
	elseif prev and round > prev.round and cash > prev.left then
		local sample = (cash - prev.left) / (round - prev.round)
		B.income = B.clamp(B.income and (0.6 * B.income + 0.4 * sample) or sample, 800, 4000)
		B.departure = nil
	end
	return B.income or 1800
end

function B.save_ok(o, c, cash)
	if not (c and c.income) or (c.round or 0) <= 0 or o.kind == "craft" or o.is_ach_relic or o.is_ach_relic_part or o.pinned or B.wanted(o.item) then return true end
	local visits = math.ceil(math.max(0, (o.cost or 0) - cash) / c.income)
	if visits > math.min(3, 13 - c.round) then return false end
	if visits > 1 and not o.is_upgrade and (c.pre_boss or c.hurt or c.round <= 3) then
		return (c.six ~= nil and c.six.by[o.item] ~= nil) or B.trident_part(c, o) ~= nil or B.wind_step(c, o) or B.prism_step(c, o)
			or (visits <= 2 and B.priority_part(c, o) ~= nil)
	end
	return true
end

function B.save_delay(o, c, cash)
	local gap = math.max(0, (o.cost or 0) - cash)
	return gap * (c.pre_boss and 0.55 or 0.30) + math.max(0, math.ceil(gap / (c.income or 1800)) - 1) * 380
end

function B.late_fill(id, c, st, cost)
	local S = B.STRAT
	local visits = math.max(0, 13 - c.round)
	if c.round < 11 or (st.free or 0) <= visits or B.is_semi_component(id) then return false end
	local reserve = visits > 0 and math.max(0, 4500 - visits * (c.income or 1800)) or 0
	if cost > math.max(0, (st.money or 0) - reserve) then return false end
	if not c.attack then return S.spell[id] == true end
	if S.ranged_only[id] then return c.ranged == true end
	return S.physical[id] == true and not (S.melee_only[id] and c.ranged) and id ~= "item_armlet" and id ~= "item_mask_of_madness"
end

B.NOT_SOLD = {}
for name in ("abyssal_blade aeon_disk aghanims_shard_roshan ambient_sorcery angels_demise bear_cloak blade_mail blood_grenade bloodslinger bogduggs_baldric "
	.. "bogduggs_cudgel bogduggs_lucky_femur bottle branches carapace_of_qaldin caster_rapier cheese clarity cornucopia courier creed_of_omniscience "
	.. "dc_acorn_shot_tome dc_bushwhack_tome dc_cluster_bomb dc_demolitionists_boots dc_explosive_spring dc_moment_of_courage_tome dc_overwhelming_odds_tome "
	.. "dc_press_the_attack_tome dc_proximity_mine_tome dc_reactive_tazer_tome dc_revenants_tome dc_scurry_tome dc_sharpshooter_tome dc_sticky_bomb_tome "
	.. "dc_tesla_coil diffusal_blade disperser dust enchanted_mango essence_distiller eternal_shroud faerie_fire flask flying_courier gem glimmerdark_shield "
	.. "gravel_foot guardian_shell hand_of_midas heavens_halberd helm_of_the_dominator helm_of_the_overlord holy_locket ice_dragon_maw infused_raindrop "
	.. "invis_sword javelin longclaws_amulet lotus_orb magic_stick magic_wand nullifier oblivions_locket orb_of_corrosion paw_of_lucius "
	.. "pocket_roshan precious_egg preserved_skull refresher_shard royale_with_cheese sheepstick sign_of_the_arachnid silver_edge skypiercer "
	.. "smoke_of_deceit sphere spirit_vessel stonework_pendant stony_coat stout_shield tango tango_single tome_of_knowledge tpscroll travel_boots "
	.. "travel_boots_2 trident ultimate_scepter_roshan urn_of_shadows ward_dispenser ward_sentry winter_embrace"):gmatch("%S+") do B.NOT_SOLD["item_" .. name] = true end

function B.user_rules()
	local hk = strip_dc(hero_key())
	local R = B.rules or {by = {}}
	B.rules = R
	if hk == "" then return nil end
	if R.cur and R.cur.hero == hk then return R.cur end
	if R.cur then
		R.cur.want:Visible(false)
		R.cur.ban:Visible(false)
	end
	R.cur = nil
	if not R.choices then
		local keys, choices, ids = {}, {}, {}
		for id, d in pairs(ITEM_DATA) do
			if d.c and d.c > 0 and not id:find("^item_recipe_") and not id:find("^item_dark_carnival_") and not B.NOT_SOLD[id] then keys[#keys + 1] = id end
		end
		table.sort(keys)
		for _, id in ipairs(keys) do
			local text = item_title(id)
			if ids[text] then text = text .. " (DC)" end
			ids[text] = id
			choices[#choices + 1] = {text, "panorama/images/items/" .. (ITEM_DATA[id].tex or id:sub(6):gsub("^dc_", "")) .. "_png.vtex_c", false}
		end
		R.choices, R.ids = choices, ids
	end
	local row = R.by[hk]
	if not row then
		local ru = language_code == "ru"
		local g = PAGES.group(PAGES.shop, "Auto-Buy")
		local hero_name = title_case((hk:gsub("_", " ")))
		local function selector(key, label)
			local k = key .. " " .. hk
			local w = g:Find(k) or g:MultiSelect(k, R.choices, false)
			w:ForceLocalization(label .. " · " .. hero_name)
			w:ToolTip(__tipwrap(ru and "Только для этого героя. Запрет сильнее обязательных. Обязательные получают +45% к ценности (не меньше +700) и в адаптивных режимах встают первыми в план из шести целей"
				or "This hero only. Never-buy beats Required. Required items get +45% value (at least +700) and lead the six-target plan in adaptive modes"))
			return w
		end
		row = {hero = hk, want = selector("Build targets", ru and "Обязательные" or "Required"), ban = selector("Build exclusions", ru and "Не покупать" or "Never buy")}
		R.by[hk] = row
	end
	row.want:Visible(true)
	row.ban:Visible(true)
	row.at = nil
	R.cur = row
	return row
end

function B.rule_sets()
	local ok, row = pcall(B.user_rules)
	if not ok or not row then return nil end
	local t = os.clock()
	if row.at and t < row.at then return row end
	row.at = t + 1
	row.wset, row.bset, row.wlist = {}, {}, {}
	for _, key in ipairs({"want", "ban"}) do
		local w = row[key]
		local got, list = pcall(w.ListEnabled, w)
		for _, text in ipairs(got and type(list) == "table" and list or {}) do
			local id = B.rules.ids[text]
			if id and key == "ban" then
				row.bset[id] = true
			elseif id then
				row.wset[id] = true
				row.wlist[#row.wlist + 1] = id
			end
		end
	end
	return row
end

function B.rule_has(set, id)
	if not (set and id) then return false end
	if set[id] then return true end
	for k in pairs(set) do
		if B.same_item(k, id) then return true end
	end
	return false
end

function B.excluded(id)
	local row = id and B.rule_sets()
	return row ~= nil and B.rule_has(row.bset, id)
end

function B.wanted(id)
	local row = id and B.rule_sets()
	return row ~= nil and B.rule_has(row.wset, id) and not B.rule_has(row.bset, id)
end

function B.wanted_list()
	local row = B.rule_sets()
	local out = {}
	for _, id in ipairs(row and row.wlist or {}) do
		if not B.rule_has(row.bset, id) then out[#out + 1] = id end
	end
	return out
end

function B.strat_can_drain(c, physical)
	if not (c.attack or physical) or c.spike or c.gem or (c.share and c.share < 0.24) or (c.uptime and c.uptime < 0.20) then return false end
	if c.role == "frontline" and c.six and c.six.flexible and (c.share or 0) < 0.50
		and not ((c.uptime or 0) >= 0.45 and c.vector.phys > c.vector.tank) then return false end
	return not c.aps or c.aps == 0 or c.aps >= 0.65
end

function B.opening_boot(c, prof, options, money)
	local profile = B.pve_profiles[strip_dc(hero_key())] or {}
	local default = profile[2] and "item_" .. profile[2]
	if not default then return nil end
	local choice, weight = default, 0
	local function consider(id, score)
		local d = ITEM_DATA[id]
		if not d or not d.boots or score <= weight or B.purchase_block(id) then return end
		local base = d.parts and d.parts[1] or id
		if base == "item_boots" then base = id end
		if B.same_item(base, "item_tranquil_boots") then base = "item_tranquil_boots" end
		local physical = base == "item_power_treads" or base == "item_phase_boots"
		local magic = base == "item_arcane_boots" or base == "item_tranquil_boots"
		if (c.attack and physical) or (not c.attack and magic) then choice, weight = base, score end
	end
	if not c.attack and (prof.dry or profile[1] == "support") then
		choice = "item_arcane_boots"
	else
		consider((plan().items or {})[1], 0.25)
		local data = c.view and c.view.data
		if data and (data.games or 0) >= 40 then
			for _, step in ipairs(data.build_path or {}) do
				if (step.share or 0) >= 0.30 then consider(step.item, step.share) end
			end
		end
	end
	if choice == default then return default end
	local function available(id, price)
		return id and price and price > 0 and price <= money and B.same_item(id, choice)
	end
	for _, o in ipairs(options) do
		if o.item and o.aug_fit ~= "curse" and not B.purchase_block(o.item) then
			if available(o.item, o.cost) then return choice end
			for _, p in ipairs(o.parts or {}) do
				if not p.disabled and not p.owned and available(p.item, p.price) then return choice end
			end
		end
	end
	return default
end

function B.route_profile(c, prof, options, money)
	prof.meta_plan, prof.opening, prof.need = nil, nil, nil
	local p = c.six
	if not (p and p.flexible) then return end
	c.vector, c.role = B.run_vector(), B.shop_role(c, c.ranged)
	local fit = {}
	for id in pairs(p.meta) do fit[id] = true end
	for _, r in ipairs(p.slots) do fit[r.id] = true end
	for id in pairs(p.path) do fit[id] = true end
	c.preferred = fit
	if p.next and p.next.paid > 0 then c.finish = p.next.id end
	prof.meta_plan, prof.need = p, c.need
	if c.round > 3 then return end
	prof.opening = {}
	local boot = B.opening_boot(c, prof, options, money)
	if boot then prof.opening[boot] = true end
	for i, name in ipairs(B.pve_profiles[strip_dc(hero_key())] or {}) do
		if i > 2 then prof.opening["item_" .. name] = true end
	end
end

function B.shop_role(c, ranged)
	local hk = strip_dc(hero_key())
	local role = (B.pve_profiles[hk] or {})[1] or (c.attack and "ranged" or "burst")
	if c.focus == "spell" and (role == "ranged" or (role == "cleave" and hk ~= "spirit_breaker")) then return "burst" end
	if c.focus == "attack" and (role == "burst" or role == "support" or (role == "frontline" and hk == "dark_seer")) then
		return ranged and "ranged" or "duelist"
	end
	return role
end

function B.utility_bonus(o, g, c, state)
	local id = o.item
	local d = ITEM_DATA[id]
	local S, eq, s = B.STRAT, c.eq, d.s or {}
	local function unit(x) return B.clamp(x, 0, 1) end
	local function stats(a)
		local all = a.all or 0
		return (a.damage or 0) + (c.primary and ((a[c.primary] or 0) + all) or 0), (a.attack_speed or 0) + (a.agi or 0) + all,
			a.spell_amp or 0, a.cdr or 0, (a.hp or 0) + 22 * ((a.str or 0) + all)
	end
	local price = o.cost or 0
	local cost = B.item_cost(id, price)
	local upgrade = o.is_upgrade and (o.pair_target ~= nil or price <= cost * 0.60)
	local standout = o.aug_fit == "great" or (price <= cost * 0.65 and not o.is_upgrade)
	local fit = c.preferred[id]
	local is_def = S.defense[id] or (s.armor or 0) >= 5
	local emergency = c.hurt and (is_def or id == "item_bloodstone")
	local step = B.path_step(c.view, id)
	local typical = type(step) == "table" and tonumber(step.round) or nil
	local before = c.round < 10 and typical and typical - c.round >= 3
	local early = c.round <= 3 and eq.cores < 2
	local starter = S.tempo[id] and (fit or (S.physical[id] and c.attack) or (S.spell[id] and not c.attack))
	local uses_mana = S.mana[id] or (s.mana_regen or 0) >= 1 or (s.mana or 0) >= 175
	local active = c.uptime or 0.5
	local dmg, as, amp, cdr, hp = stats(s)
	local worn = {}
	for _, e in ipairs(state.equipped or {}) do worn[e.name] = (worn[e.name] or 0) + 1 end
	for _, part in ipairs(B.recipe_parts(id, state.counts)) do
		local used = ITEM_DATA[part]
		if (worn[part] or 0) > 0 and used and used.s then
			worn[part] = worn[part] - 1
			local a, b, e, f, h = stats(used.s)
			dmg, as, amp, cdr, hp = dmg - a, as - b, amp - e, cdr - f, hp - h
		end
	end
	local hit = unit(((1 + dmg / math.max(c.dmg, 75)) * (1 + as / math.max(c.aps * 160, 120)) - 1) * 2.1)
	local cast = unit(amp / 14 + cdr / 24)
	local output = c.attack and hit or cast
	local bias = B.build_bias()
	if bias and bias.attack then output = hit * bias.attack + cast * (1 - bias.attack) end
	if S.clear[id] and not eq.aoe and (not S.physical[id] or c.attack) then
		output = math.max(output, c.crowd and 1 or 0.72)
	elseif id == "item_greater_crit" and eq.damage then
		output = math.max(output, unit(0.45 + active))
	elseif id == "item_ultimate_scepter" and c.plan[id] then
		output = math.max(output, fit and 0.9 or 0.56)
	end
	local guard = unit(((s.hp or 0) + 22 * (s.str or 0)) / 650 + (s.armor or 0) / 14)
	if is_def then guard = math.max(guard, 0.64) end
	if id == "item_satanic" then guard = unit(active * 1.6) * unit(c.dmg * c.aps / 200 + 0.45) end
	if c.magic and (id == "item_black_king_bar" or (s.magic_res or 0) > 0) then guard = 1 end
	if not c.hurt and not c.pre_boss and c.role ~= "frontline" then guard = guard * 0.55 end
	local timing = typical and unit(0.75 + (c.round - typical) / 8) or 0.5
	if early and (starter or (d.boots and not eq.boots)) then timing = 1 end
	if c.phase == "late" or c.phase == "final" then timing = math.max(timing, 0.7) end
	local role_fit = fit and 1 or c.plan[id] and 0.8 or 0.45
	if not fit and ((S.physical[id] and not c.attack) or (S.spell[id] and c.attack and not c.plan[id])) then role_fit = 0 end
	local synergy = standout and 1 or o.aug_fit == "good" and 0.75 or 0.35
	for k, n in pairs(c.vector) do
		if type(n) == "number" and n >= 2 and B.SYNERGY_ITEMS[k] and B.SYNERGY_ITEMS[k][id] then synergy = math.max(synergy, 0.85) end
	end
	local row = c.view and B.item_stat(c.view, id)
	local confidence = 0.5
	if row and row.wr and c.view.data then
		local n = row.n or 0
		confidence = unit(0.5 + (row.wr - (c.view.data.wr or 0.5)) * n / (n + 80) * 3)
	end
	local economy = upgrade and 1 or unit(1 - price / 5500)
	local bonus = (0.25 * output + 0.20 * guard + 0.15 * timing + 0.15 * role_fit + 0.10 * synergy + 0.10 * confidence + 0.05 * economy - 0.42) * 2350
	local hero = strip_dc(hero_key())
	if c.finish and B.same_item(c.finish, id) and o.is_upgrade then bonus = bonus + 450 end
	if c.targets and c.targets[id] and o.is_upgrade and not c.spike and o.aug_fit ~= "curse" and hero ~= "oracle" then bonus = bonus + 420 end
	if hero == "oracle" and B.oracle_core[id] then
		bonus = bonus + (o.is_upgrade and 850 or 350)
		if (id == "item_octarine_core" and c.dry) or (id == "item_bloodstone" and c.hurt) then bonus = bonus + 450 end
	end
	if c.spike then bonus = bonus + unit(hp / 500) * 950
	elseif not c.attack and c.hurt and not eq.spell_drain and (s.spell_lifesteal or 0) > 0 then bonus = bonus + 550
	elseif c.attack and not eq.drain and (s.lifesteal or 0) > 0 and B.strat_can_drain(c) then bonus = bonus + (c.hurt and 850 or 450) end
	if c.goal == "damage" and not d.boots and dmg >= 15 then bonus = bonus + 400 end
	if c.goal == "speed" and as >= 20 then bonus = bonus + 350 end
	if c.dry and uses_mana then bonus = bonus + 750 end
	if emergency then bonus = bonus + 630 end
	if c.role == "frontline" and is_def and fit then bonus = bonus + 400 end
	if c.role == "channel" and id == "item_black_king_bar" and (c.pre_boss or c.magic) then bonus = bonus + 600 end
	if c.role == "support" and B.TEAM_AURAS[id] and o.is_core then bonus = bonus + 230 end
	if c.role == "summon" and id == "item_ultimate_scepter" then bonus = bonus + 220 end
	if c.role == "cleave" and id == "item_lesser_crit" then bonus = bonus + 190 end
	if c.role == "duelist" and id == "item_basher" and c.pre_boss then bonus = bonus + 180 end
	if c.role == "ranged" and (s.attack_range or 0) > 0 and active < 0.35 then bonus = bonus + 350 end
	if c.role == "burst" and (s.spell_amp or 0) > 0 and not c.dry then bonus = bonus + 180 end
	if c.phase == "mid" and eq.cores < 2 and starter and not eq.aoe and S.clear[id] then bonus = bonus + 280 end
	if c.phase == "boss" and (state.surv_owned or 0) == 0 and is_def then bonus = bonus + 210 end
	if early and starter then bonus = bonus + 380 end
	if d.boots and not eq.boots and cost <= 2000 then bonus = bonus + 520 end
	if c.pre_boss and c.attack and eq.damage and (s.attack_speed or 0) >= 20 then bonus = bonus + 220 end
	if c.crowd and not eq.aoe and S.clear[id] and (c.attack or not S.physical[id]) then bonus = bonus + 410 end
	if o.tag == "alternative" and eq.cores < 2 then bonus = bonus + (eq.cores == 0 and 520 or 290) end
	if o.aug_credit and o.aug_credit > 0 and not o.is_core and not fit and not upgrade then
		g = g - math.max(0, o.aug_credit - cost * (o.signature_aug and 0.40 or 0.14))
	end
	if not upgrade and not d.boots and not emergency then
		if before then g = g * (1 - math.min(0.34, (typical - c.round) * 0.041)) end
		if early and cost >= 3600 and not standout and not fit then g = g * 0.78 end
	end
	if role_fit == 0 and not o.is_core then g = g * (c.attack and 0.62 or 0.55) end
	if fit and not B.is_raw_component(id) then g = g * 1.06 end
	return g + bonus
end

function B.strat_unsupported(id, c)
	local S = B.STRAT
	if not c.attack or not S.mana_branch[id] or c.plan[id] or (c.six and c.six.flexible and c.six.meta[id]) then return false end
	local path = B.path_step(c.view, id)
	for _, parent in ipairs(S.mana_parents[id] or {}) do
		if c.plan[parent] then return false end
		path = path or B.path_step(c.view, parent)
	end
	local vec = B.run_vector and B.run_vector() or {spell = 0, phys = 0}
	return not (path and c.view and c.view.data and (c.view.data.games or 0) >= 40 and vec.spell >= 2 and vec.spell > vec.phys)
end

function B.boss_hint(c)
	if not c.pre_boss then return nil end
	local i = ui.next_boss and math.floor(ui.next_boss:Get()) or 0
	local key = B.STRAT.boss_keys[i]
	if key then return key end
	if c.round >= 13 then return "cogliacci" end
	return nil
end

function B.paid_toward(id, counts, spend)
	local pool = spend and counts or {}
	if not spend then
		for k, n in pairs(counts or {}) do pool[k] = n end
	end
	local function walk(x, depth)
		local d = ITEM_DATA[x]
		if depth > 5 or not (d and d.parts) then return 0 end
		local sum = 0
		for _, part in ipairs(B.recipe_parts(x, pool)) do
			if not part:find("^item_recipe_") then
				local key
				for k, n in pairs(pool) do
					if n > 0 and B.same_item(k, part) then
						key = k
						break
					end
				end
				if key then
					pool[key] = pool[key] - 1
					sum = sum + B.item_cost(part, 0)
				else
					sum = sum + walk(part, depth + 1)
				end
			end
		end
		return sum
	end
	return math.min(walk(id, 1), B.item_cost(id, 0))
end

function B.all_parts(id, out, depth, counts)
	out = out or {}
	depth = depth or 1
	local d = ITEM_DATA[id]
	if depth > 4 or not (d and d.parts) then return out end
	for _, part in ipairs(B.recipe_parts(id, counts)) do
		if not part:find("^item_recipe_") then
			out[#out + 1] = part
			B.all_parts(part, out, depth + 1, counts)
		end
	end
	return out
end

function B.strat_output(m, c, s, proc, crit)
	local agi = (s.agi or 0) + (s.all or 0)
	local str = (s.str or 0) + (s.all or 0)
	local main = c.primary
	local damage = m.atk + (s.damage or 0) + (main and ((s[main] or 0) + (s.all or 0)) or (str + agi + (s.int or 0) + (s.all or 0)) * 0.45)
	local aps = math.max(0, m.aps + ((s.attack_speed or 0) + agi) / 170)
	local casts = 1 / (1 - B.clamp((s.cdr or 0) / 100, -0.55, 0.55))
	local phys = damage * aps * crit
	local spell = m.magic * (1 + (s.spell_amp or 0) / 100) * casts
	local seconds = 0
	if m.reach and m.samples >= 8 and s.attack_range then
		local bins = math.floor(s.attack_range / 10)
		for bin, n in pairs(m.reach) do
			if bin > 0 and bin <= bins then
				seconds = seconds + n
			elseif bin <= 0 and bin > bins then
				seconds = seconds - n
			end
		end
		seconds = seconds * 10 / m.samples
	end
	local kit = m.kit or {}
	local enrage, shock, flames, nut = kit.ursa_enrage, kit.ursa_earthshock, kit.oracle_purifying_flames, kit.hoodwink_acorn_shot
	local function mitigation(a) return 1 - 0.06 * a / (1 + 0.06 * math.abs(a)) end
	local armor = m.armor + (s.armor or 0) + agi / 6
	local hp = math.max(1, m.hp + str * 22 + (s.hp or 0))
	local mix = c.magic and 0.7 or 0.35
	local reduction = mix * (1 - m.resist) * (1 - math.min(0.8, (s.magic_res or 0) / 100))
		+ (1 - mix) * mitigation(armor) * (1 - math.min(0.7, (s.evasion or 0) / 100))
	local ehp = hp / math.max(0.05, reduction)
	local heal = m.regen + (s.hp_regen or 0) + phys * (s.lifesteal or 0) / 100 + spell * (s.spell_lifesteal or 0) / 100
	local function target(n) return phys + spell + proc * aps * math.min(8, n) end
	return {phys = phys, spell = spell, ehp = ehp, heal = heal, boss = target(1),
		wave5 = target(5), wave10 = target(10), wave20 = target(20), reach_seconds = seconds,
		enrage = enrage and enrage.duration > 0 and math.min(60, 60 * casts * enrage.duration / enrage.cd) or nil,
		shock = shock and 60 * casts / shock.cd or nil,
		healing = flames and flames.heal > 0 and flames.heal * 60 * casts / flames.cd or nil,
		acorn = nut and nut.scale > 0 and (damage * nut.scale * crit + proc) * (1 + (c.crowd and nut.bounces or 0)) or nil,
		mana = m.mana + (s.mana or 0) + 12 * ((s.int or 0) + (s.all or 0)) - m.cycle}
end

function B.strat_estimate(c, id, removed)
	local m = c.metrics
	local function stats(x)
		local d = x and ITEM_DATA[x]
		return d and d.s or {}
	end
	local function proc(x)
		return x == "item_mjollnir" and 45 or x == "item_maelstrom" and 25 or 0
	end
	local delta = {}
	for k, v in pairs(stats(id)) do delta[k] = v end
	local chain = (m.chain or 0) + proc(id)
	local crit = id and B.STRAT.crits[id] or 1
	local lost = {}
	for _, old in ipairs(removed or {}) do
		for k, v in pairs(stats(old)) do delta[k] = (delta[k] or 0) - v end
		chain = chain - proc(old)
		lost[old] = true
	end
	for key, k in pairs(m.crits) do
		if not lost[key] then crit = math.max(crit, k) end
	end
	return B.strat_output(m, c, delta, math.max(0, chain), crit)
end

function B.kit_special(ab, key)
	local ok, n = pcall(Ability.GetLevelSpecialValueFor, ab, key, math.max(0, (Ability.GetLevel(ab) or 1) - 1))
	return ok and tonumber(n) or 0
end

function B.spell_kit(hero)
	if not plan().bp_route then return nil end
	local kit, special = {}, B.kit_special
	for i = 0, 11 do
		local ab = NPC.GetAbilityByIndex(hero, i)
		if ab and Entities.Contains(ab) and (Ability.GetLevel(ab) or 0) > 0 and not Ability.IsHidden(ab) then
			local name = strip_dc(Ability.GetName(ab) or "")
			local cd = Ability.GetCooldownLength(ab) or 0
			if cd >= 0.5 and cd <= 300 and not Ability.IsPassive(ab) then
				local row = {cd = cd}
				if name == "ursa_enrage" then
					row.duration = special(ab, "duration")
				elseif name == "oracle_purifying_flames" then
					row.heal = special(ab, "total_heal_tooltip")
					if row.heal <= 0 then row.heal = special(ab, "heal_per_second") * special(ab, "duration") end
				elseif name == "hoodwink_acorn_shot" then
					row.bounces = B.clamp(special(ab, "bounce_count"), 0, 12)
					row.scale = B.clamp(special(ab, "acorn_shot_damage_pct") / 100, 0, 2)
				end
				kit[name] = row
			end
		end
	end
	return kit
end

function B.strat_metrics(hero, c, state)
	local r = c.room
	local hp = math.max(1, Entity.GetMaxHealth(hero) or 1)
	local ok_a, armor, ok_r, resist = false, 0, false, 0.25
	if NPC.GetPhysicalArmorValue then ok_a, armor = pcall(NPC.GetPhysicalArmorValue, hero, false) end
	if not ok_a or type(armor) ~= "number" then armor = 0 end
	if NPC.GetMagicalArmorValue then ok_r, resist = pcall(NPC.GetMagicalArmorValue, hero) end
	if not ok_r or type(resist) ~= "number" then resist = 0.25 end
	if resist > 1 then resist = resist / 100 end
	local seconds = math.max(1, r and r.n * 0.5 or 0)
	local pack = r and (r.foes or 0) / math.max(1, r.n) or 0
	local m = {reach = r and r.reach, samples = r and r.n or 0, hp = hp, armor = armor, resist = B.clamp(resist, -0.5, 0.9),
		atk = c.dmg or 0, aps = c.aps or 0, magic = (r and r.cast_dmg or 0) / seconds, incoming = (r and r.incoming or 0) / seconds,
		regen = NPC.GetHealthRegen and NPC.GetHealthRegen(hero) or 0, mana = NPC.GetMaxMana(hero) or 0, cycle = r and r.mana_cycle or 0,
		group = pack >= 15 and "wave20" or pack >= 8 and "wave10" or "wave5", crits = {}, chain = 0, kit = B.spell_kit(hero)}
	for slot = 0, 5 do
		local it = NPC.GetItemByIndex(hero, slot)
		local id = it and Entities.Contains(it) and Ability.GetName(it)
		if B.STRAT.crits[id or ""] then
			local chance, scale = B.kit_special(it, "crit_chance"), B.kit_special(it, "crit_multiplier")
			m.crits[id] = chance > 0 and scale >= 100 and 1 + chance / 100 * (scale / 100 - 1) or B.STRAT.crits[id]
		end
	end
	for _, e in ipairs(state.equipped or {}) do
		m.chain = math.max(m.chain, e.name == "item_mjollnir" and 45 or e.name == "item_maelstrom" and 25 or 0)
	end
	return m
end

function B.adaptive_gain(o, g, rep, c, state)
	local id = o.item
	if not c.metrics or not id or not ITEM_DATA[id] or g <= 0 or (o.kind and o.kind ~= "offer" and o.kind ~= "craft") or o.is_ach_relic then return g end
	local removed, used = {}, {}
	for _, part in ipairs(B.recipe_parts(id, state.counts)) do
		if B.same_count(state.counts, part) > (used[part] or 0) then
			used[part] = (used[part] or 0) + 1
			removed[#removed + 1] = part
		end
	end
	if type(rep) == "table" and rep.name and not used[rep.name] then removed[#removed + 1] = rep.name end
	local before, after = c.baseline, B.strat_estimate(c, id, removed)
	local group = c.crowd and not c.pre_boss and c.metrics.group or "boss"
	local dps = (after[group] - before[group]) / math.max(50, before[group])
	local ehp = (after.ehp - before.ehp) / math.max(500, before.ehp)
	local bonus = B.clamp(dps * 0.17 + ehp * (c.hurt and 0.33 or 0.14) + (after.heal - before.heal) / 900, -0.09, 0.14)
	if c.dry and after.mana > before.mana then bonus = bonus + 0.04 end
	bonus = bonus + B.clamp((after.reach_seconds or 0) * 0.024, -0.09, 0.12)
	if after.enrage then bonus = bonus + B.clamp((after.enrage - before.enrage) / 40, -0.08, 0.10) end
	if after.shock then bonus = bonus + B.clamp((after.shock - before.shock) * 0.025, -0.06, 0.08) end
	if after.healing then bonus = bonus + B.clamp((after.healing - before.healing) / math.max(100, before.healing) * 0.35, -0.09, 0.12) end
	if after.acorn then bonus = bonus + B.clamp((after.acorn - before.acorn) / math.max(50, before.acorn) * 0.25, -0.09, 0.12) end
	local edge = c.edges[id] or 0
	if c.hurt and ehp <= 0 then edge = edge * 0.55 end
	o.projection = after
	return g * (1 + B.clamp(edge + bonus, -0.09, 0.55))
end

