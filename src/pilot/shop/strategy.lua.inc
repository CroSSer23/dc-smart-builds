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

function B.late_fill(id, c, prof, st, cost)
	local S = B.STRAT
	local visits = math.max(0, 13 - c.round)
	if c.round < 11 or (st.free or 0) <= visits or B.is_semi_component(id) then return false end
	local reserve = visits > 0 and math.max(0, 4500 - visits * (c.income or 1800)) or 0
	if cost > math.max(0, (st.money or 0) - reserve) then return false end
	if not c.attack then return S.spell[id] == true end
	if S.ranged_only[id] then return c.ranged == true end
	return S.physical[id] == true and not (S.melee_only[id] and c.ranged) and id ~= "item_armlet" and id ~= "item_mask_of_madness"
end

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
			if d.c and d.c > 0 and not id:find("^item_recipe_") and not id:find("^item_dark_carnival_") then keys[#keys + 1] = id end
		end
		table.sort(keys)
		for _, id in ipairs(keys) do
			local text = item_title(id)
			if ids[text] then text = text .. " (DC)" end
			ids[text] = id
			choices[#choices + 1] = {text, "panorama/images/items/" .. id:sub(6) .. "_png.vtex_c", false}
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
	return not c.aps or c.aps == 0 or c.aps >= 0.65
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
	local function mitigation(a) return 1 - 0.06 * a / (1 + 0.06 * math.abs(a)) end
	local armor = m.armor + (s.armor or 0) + agi / 6
	local hp = math.max(1, m.hp + str * 22 + (s.hp or 0))
	local mix = c.magic and 0.7 or 0.35
	local reduction = mix * (1 - m.resist) * (1 - math.min(0.8, (s.magic_res or 0) / 100))
		+ (1 - mix) * mitigation(armor) * (1 - math.min(0.7, (s.evasion or 0) / 100))
	local ehp = hp / math.max(0.05, reduction)
	local heal = m.regen + (s.hp_regen or 0) + phys * (s.lifesteal or 0) / 100 + spell * (s.spell_lifesteal or 0) / 100
	local base = mix * (1 - m.resist) + (1 - mix) * mitigation(m.armor)
	local loss = m.incoming * reduction / math.max(0.05, base) - heal
	local function target(n) return phys + spell + proc * aps * math.min(8, n) end
	return {phys = phys, spell = spell, ehp = ehp, heal = heal, ttd = loss > 0 and hp / loss or nil, boss = target(1),
		wave5 = target(5), wave10 = target(10), wave20 = target(20), reach_seconds = seconds,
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
		group = pack >= 15 and "wave20" or pack >= 8 and "wave10" or "wave5", crits = {}, chain = 0}
	for _, e in ipairs(state.equipped or {}) do
		if B.STRAT.crits[e.name] then m.crits[e.name] = B.STRAT.crits[e.name] end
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
	local edge = c.edges[id] or 0
	if c.hurt and ehp <= 0 then edge = edge * 0.55 end
	o.projection = after
	o.per1000 = (after[group] - before[group]) * 1000 / math.max(1, o.cost or 0)
	return g * (1 + B.clamp(edge + bonus, -0.09, 0.55))
end

