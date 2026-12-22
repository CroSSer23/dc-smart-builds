B.ROUTE_RANGED_ONLY = B.word_set("hydras_breath dc_ballista")
B.ROUTE_MELEE_ONLY = B.word_set("echo_sabre bfury")
B.ROUTE_MELEE_HEROES = {axe = true, dark_seer = true, dawnbreaker = true, kez = true, kunkka = true, largo = true,
	legion_commander = true, marci = true, mars = true, shredder = true, spirit_breaker = true, ursa = true, void_spirit = true}

function B.route_reject(id, bias)
	if not bias or not id or not B.hero_route(bias.hero) then return false end
	local h = bias.hero
	local melee = B.ROUTE_MELEE_HEROES[h]
	if h ~= "troll_warlord" and ((melee and B.ROUTE_RANGED_ONLY[id]) or (not melee and B.ROUTE_MELEE_ONLY[id])) then return true end
	if bias.caster and B.word_set(B.ROUTE_ATTACK_ONLY)[id] then return true end
	if h == "axe" and (id == "item_greater_crit" or id == "item_lesser_crit" or id == "item_maelstrom" or id == "item_mjollnir") then return true end
	if B.hero_route(h).weight >= 0.76 and B.word_set(B.ROUTE_SPELL_ONLY)[id] then return true end
	return false
end

function B.route_skip(o, partial)
	local id = o.item
	local bias = B.build_bias()
	if not bias or not id then return false end
	local avoid = B.route_reject(id, bias) or B.route_reject(o.part_item, bias)
		or (partial and bias.caster and (id == "item_dc_trident" or id == "item_trident"))
	if not avoid or o.is_ach_relic or o.is_ach_relic_part or B.keep_pin(o)
		or B.wanted(id) or (o.part_item and B.wanted(o.part_item)) or B.target_relic(id) then return false end
	return true
end

function B.trident_part(c, o, counts)
	local p = c and c.six
	local id = o.item
	if not (id == "item_yasha" or id == "item_kaya" or id == "item_sange") then return end
	if not (p and p.flexible and p.meta and (p.meta.item_dc_trident == 2 or p.by.item_dc_trident))
		or o.aug_fit == "curse" or B.purchase_block("item_dc_trident") then return end
	counts = counts or p.counts
	if B.same_count(counts, "item_dc_trident") > 0 or B.same_count(counts, id) > 0 or B.has_finished_parent_of(id, counts) then return end
	local need, missing = false, 0
	for _, key in ipairs(B.recipe_parts("item_dc_trident", counts)) do
		if not key:find("^item_recipe_") and B.same_count(counts, key) == 0 then
			if key == id then need = true end
			missing = missing + 1
		end
	end
	if not need then return end
	return missing == 1 and "finish" or "hold"
end

function B.route_blocked(c, o, counts, partial)
	if not B.route_skip(o, partial) then return false end
	return not B.trident_part(c, o, counts)
end

function B.plan_allows(c, o, counts)
	return not B.sustain_conflict(c and c.six, o.item, counts or shop.counts)
end

function B.plan_rank(c, o)
	local p = c and c.six
	if not p or not o.item or o.aug_fit == "curse" or o.defer then return 0 end
	if not p.by[o.item] and B.is_raw_component(o.item) then return 0 end
	local row = p.by[o.item] or p.path[o.item]
	if not row then return 0 end
	if row.done then return 0 end
	return (row == p.next and 8 or 0) + 7 - (row.index or 7)
end

B.BOOT_BRANCH = {
	item_dc_boots_of_bearing = "tranquil", item_boots_of_bearing = "tranquil",
	item_guardian_greaves = "arcane", item_treads_of_ermacor = "treads",
	item_berserkers_sabatons = "phase", item_power_treads = "treads",
	item_phase_boots = "phase", item_arcane_boots = "arcane", item_tranquil_boots = "tranquil",
	item_dc_tranquil_boots = "tranquil", item_dc_force_boots = "force",
}

function B.conflicting_boot(id, counts)
	local d = ITEM_DATA[id]
	if not d or not d.boots then return false end
	local branch = B.owned_boot_branch(counts)
	if not branch then return false end
	return branch == "t3_done" or (B.BOOT_BRANCH[id] ~= nil and B.BOOT_BRANCH[id] ~= branch) or B.is_wrong_boot_sibling(id, branch, counts)
end

function B.route_meta(c, state, p, route)
	local counts = state.counts
	p.flexible = c.mode_req == "adaptive"
	p.meta, p.required, p.counts, p.parents = {}, {}, {}, {}
	for k, n in pairs(counts) do p.counts[k] = n end
	local function include(id, grade, need, depth)
		if not id or not ITEM_DATA[id] or depth > 8 or id:find("^item_recipe_") then return end
		p.meta[id] = math.max(grade, p.meta[id] or 0)
		need[id] = (need[id] or 0) + 1
		if B.same_count(counts, id) >= need[id] then return end
		local function descend(row, out)
			for _, key in ipairs(row) do
				p.parents[key] = p.parents[key] or {}
				p.parents[key][id] = true
				include(key, 1, out, depth + 1)
			end
		end
		local variants = B.RECIPE_VARIANTS[id]
		if not variants then
			descend(B.recipe_parts(id, counts), need)
			return
		end
		local rows, tags = {ITEM_DATA[id].parts or {}}, {}
		for tag in pairs(variants) do tags[#tags + 1] = tag end
		table.sort(tags)
		for _, tag in ipairs(tags) do rows[#rows + 1] = variants[tag] end
		local seen = {}
		for _, row in ipairs(rows) do
			local candidate
			for _, key in ipairs(row) do
				if not key:find("^item_recipe_") and B.same_count(counts, key) == 0 then candidate = key end
			end
			local active = B.recipe_parts(id, counts, candidate)
			if not seen[active] then
				seen[active] = true
				local tmp = {}
				descend(active, tmp)
				for key, n in pairs(tmp) do need[key] = math.max(n, need[key] or 0) end
			end
		end
	end
	local function target(id)
		if not id or not ITEM_DATA[id] then return end
		local owned = B.same_count(counts, id) > 0
		if (B.sustain_conflict(p, id, counts) and not owned) or B.excluded(id) or B.is_banned_item(id, c.view)
			or (not owned and B.conflicting_boot(id, counts)) then return end
		for key, n in pairs(counts) do
			if n > 0 and key ~= id and B.is_part_of(id, key) then return end
		end
		local need = {}
		include(id, 2, need, 1)
		for key, n in pairs(need) do p.required[key] = math.max(n, p.required[key] or 0) end
	end
	for _, name in ipairs(route.core or {}) do target("item_" .. name) end
	target(route.boots and "item_" .. route.boots)
end

function B.route_targets(c, state)
	local a = B.build_bias()
	if not a then return end
	local rule = B.hero_route(a.hero)
	local counts = state.counts
	local meta = plan().bp_route
	local targets
	if rule and a.attack then
		targets = B.route_prefer(c, a, rule, meta, counts)
	end
	local p = c.six
	if p then
		if p.flexible then
			targets = {}
			for id, grade in pairs(p.meta) do
				if grade == 2 then targets[id] = true end
			end
		end
		targets = targets or {}
		for _, r in ipairs(p.slots) do targets[r.id] = true end
	end
	c.targets, c.hero = targets, hero_key()
end

function B.route_prefer(c, a, rule, meta, counts)
	local attack = a.attack
	if c.share and not a.caster then attack = attack + B.clamp((c.share - attack) * 0.28, -0.09, 0.09) end
	if meta and a.hero == "kunkka" then
		if meta.skill == "kunkka_tidebringer" then
			attack = math.max(attack, 0.60)
		elseif attack <= 0.65 then
			attack = math.min(attack, 0.48)
		end
	end
	local focus = attack >= 0.54 and "attack" or "spell"
	local targets = {}
	local function prefer(id)
		if id and ITEM_DATA[id] and not B.purchase_block(id) and not B.route_reject(id, a) and not B.conflicting_boot(id, counts) then
			targets[id] = true
		end
	end
	if meta then
		for i, name in ipairs(meta.core or {}) do
			if not (i > 3 and name == "bfury" and not c.crowd and (counts.item_pers or 0) == 0) then prefer("item_" .. name) end
			if name == "dc_spell_prism" then prefer("item_dc_quickening_charm") end
		end
		if c.round >= 10 and (counts.item_wind_waker or 0) == 0 then prefer("item_cyclone") end
		prefer(meta.boots and "item_" .. meta.boots)
	end
	local attack_only = B.word_set(B.ROUTE_ATTACK_ONLY)
	for _, id in ipairs(rule.core) do
		if not (attack < 0.5 and attack_only[id] and rule.weight >= 0.40) then prefer(id) end
	end
	for _, id in ipairs(rule[focus]) do prefer(id) end
	if c.hurt or c.spike then prefer(rule.defense) end
	if (c.dry or (c.baseline and c.baseline.mana < 0)) and attack < 0.60 then prefer("item_octarine_core") end
	local held, w = a.held, a.weights
	if a.caster and (w.heal or 0) > 0 then prefer("item_guardian_greaves") end
	if (w.summon or 0) > 0 and ((B.pve_profiles[a.hero] or {})[1] == "summon" or a.hero == "bex") then prefer("item_ristuls_devotion") end
	if held.frogling_flippers or held.pyrebrand then prefer("item_heart") end
	if held.raging_rotor then prefer("item_octarine_core") end
	if held.frosty_locket then prefer("item_dc_spell_prism") end
	if held.frenzied_whistle or held.imperators_regalia then prefer("item_berserkers_sabatons") end
	if held.conifer_caltrops then prefer("item_treads_of_ermacor") end
	if held.flak_bombs and c.crowd then prefer("item_mjollnir") end
	if held.moonstrider_saddle then prefer("item_mjollnir") end
	return targets
end
