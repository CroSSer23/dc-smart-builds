B.ROUTE_RANGED_ONLY = B.word_set("hydras_breath dc_ballista")
B.ROUTE_MELEE_ONLY = B.word_set("echo_sabre bfury")
B.ROUTE_MELEE_HEROES = {axe = true, dark_seer = true, dawnbreaker = true, kez = true, kunkka = true, largo = true,
	legion_commander = true, marci = true, mars = true, shredder = true, spirit_breaker = true, ursa = true, void_spirit = true}

function B.route_item(id)
	local route = plan().bp_route
	local mode = route and B.shop_mode()
	if mode ~= "adaptive" and mode ~= "strict" then return false end
	if route.boots and id == "item_" .. route.boots then return true end
	for _, name in ipairs(route.core or {}) do
		if id == "item_" .. name then return true end
	end
	return false
end

function B.route_reject(id, bias)
	if not bias or not id or not B.hero_route(bias.hero) then return false end
	local h = bias.hero
	local melee = B.ROUTE_MELEE_HEROES[h]
	if h ~= "troll_warlord" and ((melee and B.ROUTE_RANGED_ONLY[id]) or (not melee and B.ROUTE_MELEE_ONLY[id])) then return true end
	if B.route_item(id) then return false end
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
	if B.same_count(counts, "item_dc_trident") > 0 or B.same_count(counts, id) > 0
		or (B.has_finished_parent_of(id, counts) and not B.brine_kaya(p, id, counts)) then return end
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

function B.meta_grade(c, o)
	local p = c and c.six
	local id = o.parent_item or o.item
	if not (p and p.flexible and p.meta and id) then return 0 end
	local grade = math.max(B.same_count(p.meta, id), p.open and p.open[id] and 1 or 0)
	return o.kind == "part" and math.min(grade, 1) or grade
end

function B.plan_allows(c, o, counts)
	local p = c and c.six
	local id = o.parent_item or o.item
	if B.keep_pin(o) then return true end
	if B.sustain_conflict(p, id, counts or shop.counts) then return false end
	if not (p and p.flexible) or not id or o.unknown_craft or o.is_ach_relic or o.is_ach_relic_part or o.tag == "ach_souvenir" then return true end
	if B.meta_grade(c, o) > 0 or B.wanted(id) or o.spare or B.spare_started(p, id) then return true end
	local relic = id:match("^item_dark_carnival_relic_(.+)$")
	if relic then return B.bp_souv(relic) ~= nil end
	if o.kind == "life" or o.kind == "scroll" or o.kind == "affix" or TOOL_GOLD[id] or id == "item_aghanims_shard" then return true end
	if o.kind == "craft" and #(o.consumed or {}) >= 2 and B.is_late_shop() and B.owned_cap_count(shop.state) >= B.max_items_cap()
		and not (ITEM_DATA[id] and ITEM_DATA[id].boots) and B.same_count(counts or shop.counts, id) == 0 then
		local free = o.mult ~= 0 and (o.cost or o.price or 0) <= (shop.money or 0) and not B.route_blocked(c, o, counts or shop.counts)
		for _, part in ipairs(o.consumed) do
			if B.wanted(part) or B.same_count(p.required, part) > 0 then free = false end
			for _, card in ipairs(shop.offers or {}) do
				if card.pinned and card.item and card.item ~= id and (B.same_item(part, card.item) or B.is_part_of(part, card.item)) then free = false end
			end
		end
		if free then return true end
	end
	local row = p.by[id] or p.path[id]
	return row ~= nil and row.reason == "priority" and not row.done
end

B.BOOT_UPGRADE = {phase = "item_berserkers_sabatons", treads = "item_treads_of_ermacor",
	arcane = "item_guardian_greaves", tranquil = "item_dc_boots_of_bearing"}

function B.spare_items(rule, flex, attack, branch)
	local S, out = B.STRAT, {}
	local function put(list, rank)
		for _, id in ipairs(list or {}) do
			if ITEM_DATA[id] and not ITEM_DATA[id].boots then out[id] = math.max(rank, out[id] or 0) end
		end
	end
	for _, set in ipairs({attack and S.physical or S.spell, S.defense}) do
		for id in pairs(set) do
			if B.item_cost(id, 0) >= 2500 and not B.is_semi_component(id) then put({id}, 1.02) end
		end
	end
	put({"item_ultimate_scepter", "item_heart", "item_black_king_bar", "item_shivas_guard", "item_assault"}, 1.12)
	if flex then put({"item_" .. flex[1], "item_" .. flex[attack and 2 or 3]}, 1.22) end
	if rule then
		put(rule[attack and "attack" or "spell"], 1.25)
		put({rule.defense}, 1.25)
		put(rule.core, 1.30)
	end
	out.item_armlet, out.item_mask_of_madness = nil, nil
	if B.BOOT_UPGRADE[branch] then out[B.BOOT_UPGRADE[branch]] = 1.10 end
	return out
end

function B.spare_started(p, id)
	return p ~= nil and p.spare ~= nil and p.spare[id] ~= nil
		and ((buyer.active and buyer.active.item == id) or (buyer.crafted_items and buyer.crafted_items[id])) or false
end

function B.spare_rank(c, o, st)
	local p, id = c.six, o.item
	local rank = p and p.spare and p.spare[id]
	local price = math.max(o.cost or 0, o.parts_sum or 0)
	if not rank or c.round < 10 or (o.kind and o.kind ~= "offer") or price <= 0 or o.aug_fit == "curse" or B.NEVER_BUY[id] or B.same_count(st.counts, id) > 0
		or B.strat_unsupported(id, c) or B.route_blocked(c, o, st.counts) then return nil end
	if strip_dc(hero_key()) ~= "troll_warlord" and ((c.ranged and B.STRAT.melee_only[id]) or (not c.ranged and B.STRAT.ranged_only[id])) then return nil end
	if id == "item_berserkers_sabatons" and B.target_relic("item_slippers_of_the_abyss") then return nil end
	local left = (st.money or 0) - price
	if B.spare_started(p, id) then return left >= 0 and rank or nil end
	local boots = ITEM_DATA[id].boots
	if (st.free or 0) < 1 and not boots then return nil end
	local nx = p.visits > 0 and p.next
	if left < (nx and math.max(0, nx.cost - (c.income or 1800)) or 0) then return nil end
	if p.visits > 0 and not boots and st.free < 2 and left < 4500 then return nil end
	return rank
end

function B.needs_copy(c, id, counts)
	local p = c and c.six
	if not (p and p.flexible and p.required and id) then return false end
	local n = B.same_count(counts or p.counts, id)
	return n > 0 and n < B.same_count(p.required, id)
end

function B.open_parent(p, id, counts, depth)
	if not p.parents or not p.parents[id] or depth > 8 then return true end
	for parent in pairs(p.parents[id]) do
		if not B.sustain_conflict(p, parent, counts) and B.same_count(counts, parent) < (p.required[parent] or 1)
			and B.open_parent(p, parent, counts, depth + 1) then return true end
	end
	return false
end

function B.open_component(p, id, counts)
	return p ~= nil and p.flexible and p.parents ~= nil and p.parents[id] ~= nil and p.required[id] ~= nil
		and B.same_count(counts, id) < p.required[id] and B.open_parent(p, id, counts, 1)
end

function B.plan_covered(c, o, counts)
	local p = c and c.six
	local id = o.item
	if not (p and p.flexible and p.required and id and ITEM_DATA[id]) or o.kind == "scroll" or o.kind == "life" or o.kind == "affix"
		or TOOL_GOLD[id] or id == "item_aghanims_shard" then return false end
	counts = counts or p.counts
	if o.kind == "part" and o.part_item and B.same_count(counts, o.part_item) > B.same_count(p.counts, o.part_item)
		and B.same_count(counts, o.part_item) >= math.max(1, B.same_count(p.required, o.part_item)) then return true end
	if B.same_count(counts, id) > 0 then return not B.needs_copy(c, id, counts) end
	if B.REPEAT_CRAFT[id] and p.meta[id] == 1 and p.required.item_dc_vambrace then
		local row = B.recipe_parts("item_dc_vambrace", counts, id)
		if not B.same_item(row[1], id) or B.same_count(counts, "item_dc_vambrace") > 0 then return true end
	end
	if B.same_count(p.required, id) > 0 then return p.parents ~= nil and not B.open_parent(p, id, counts, 1) end
	for key, n in pairs(counts) do
		if n > 0 and B.is_part_of(id, key) then return true end
	end
	return false
end

function B.brine_kaya(p, id, counts)
	return id == "item_kaya" and p ~= nil and p.parents ~= nil and p.parents[id] ~= nil and p.parents[id].item_wand_of_the_brine == true
		and B.same_count(counts, "item_wand_of_the_brine") == 0 and B.open_component(p, id, counts)
end

function B.flexible_covered(c, o, counts)
	if B.plan_covered(c, o, counts) then return true end
	local p = c and c.six
	if not (p and p.flexible) then return false end
	counts = counts or p.counts
	for _, id in ipairs({o.item or false, o.part_item or false}) do
		if id and B.sword_redundant(id, counts) and not B.brine_kaya(p, id, counts) then return true end
	end
	return false
end

function B.late_mask(c, o, money, counts)
	local p = c and c.six
	if o.item ~= "item_satanic" or not (p and p.flexible and p.meta.item_satanic == 2) or (c.round or 0) < 12
		or B.sustain_conflict(p, o.item, counts or p.counts) or B.excluded("item_lifesteal") or B.purchase_block(o.item) then return nil end
	counts = counts or p.counts
	if B.same_count(counts, "item_lifesteal") > 0 or B.same_count(counts, o.item) > 0 then return nil end
	for _, part in ipairs(o.parts or {}) do
		if part.item == "item_lifesteal" and not part.owned and not part.recipe and not part.disabled
			and (part.price or 0) > 0 and part.price <= money and part.price <= 1250 then
			for _, aug in ipairs(part.augments or {}) do
				if (aug.rarity or 0) < 0 then return nil end
			end
			return B.next_unowned_part({item = o.item, parts = {part}}, nil, money)
		end
	end
end

function B.partial_useful(c, o, money, final_s)
	local p = c and c.six
	if not (p and p.flexible) or B.keep_pin(o) or B.wanted(o.item) or o.is_ach_relic or o.is_ach_relic_part then return true end
	if B.late_mask(c, o, money) then return true end
	local cost = math.max(o.parent_cost or o.cost or 0, o.parts_sum or 0)
	if cost <= money then return true end
	if final_s or cost > money + math.max(0, p.visits or 0) * (c.income or 1800) then return false end
	return B.meta_grade(c, o) > 0
end

function B.wind_step(c, o, counts)
	local p = c and c.six
	if not o or o.item ~= "item_cyclone" or o.aug_fit == "curse"
		or not (p and p.flexible and p.meta.item_wind_waker == 2 and p.required.item_cyclone) then return false end
	counts = counts or p.counts
	return B.same_count(counts, "item_cyclone") == 0 and B.same_count(counts, "item_wind_waker") == 0
		and not B.purchase_block("item_wind_waker") and not B.purchase_block("item_cyclone")
end

function B.finish_reserve(c, options, money, final_s)
	local p = c and c.six
	if not p then return end
	p.finish = nil
	if not p.flexible or final_s or (p.visits or 0) <= 0 then return end
	local income = math.max(1, c.income or 1800)
	local best
	for _, o in ipairs(options) do
		local id = o.item
		local price = math.max(o.cost or 0, o.parts_sum or 0)
		if id and (o.kind == "craft" or (not o.kind and o.parts)) and not o.defer
			and price > 0 and price <= money + income and (o.gain or 0) > 0 and o.aug_fit ~= "curse"
			and B.meta_grade(c, o) > 0 and not B.plan_covered(c, o) and not B.purchase_block(id)
			and not (buyer.skip and buyer.skip[id .. ":" .. tostring(o.slot or o.index or 0)]) then
			local _, held, _, missing = B.card_part_counts(o)
			local craft = o.kind == "craft" and not o.unknown_craft and not buyer.craft_disabled
			local started = not o.kind and held > 0 and missing <= 1
				and (o.pinned or missing == 0 or (buyer.crafted_items and buyer.crafted_items[id]))
			if craft or started then
				local rank = (price <= money and 8 or 0) + (craft and 4 or 0) + B.meta_grade(c, o)
				if not best or rank > best.rank or (rank == best.rank and price < best.price) then
					local keep = price <= money and price or math.min(money, math.max(math.ceil(price * 0.85), price - income))
					best = {id = id, price = price, amount = keep, rank = rank, craft = craft, offer = o}
				end
			end
		end
	end
	p.finish = best
	return best
end

function B.spend_allowed(c, o, money, cost, counts)
	local p = c and c.six
	local r = p and p.finish
	if not r or not money or B.same_count(counts or shop.counts, r.id) > B.same_count(p.counts, r.id) then return true end
	if money - (cost or o.cost or o.price or 0) >= r.amount then return true end
	if o.kind == "life" then return (o.filled or 0) < 1 or B.is_pre_boss_shop() or B.is_final_shop() end
	local id = o.parent_item or o.item
	if id and not r.craft then
		for _, part in ipairs(r.offer.parts or {}) do
			if not part.owned and part.item and B.same_item(id, part.item) then return true end
		end
	end
	return (id ~= nil and (B.same_item(id, r.id) or B.wanted(id))) or B.keep_pin(o) or false
end

function B.plan_rank(c, o)
	local p = c and c.six
	if not p or not o.item or o.aug_fit == "curse" or o.defer then return 0 end
	if not p.by[o.item] and B.is_raw_component(o.item) then return 0 end
	local row = p.by[o.item] or p.path[o.item]
	if not row then return B.meta_grade(c, o) * 2 end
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

function B.route_meta(state, p, route)
	local counts = state.counts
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
		if (B.sustain_conflict(p, id, counts) and not owned) or B.is_banned_item(id)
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
		targets = c.route_targets or B.route_prefer(c, a, rule, meta, counts)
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
	local targets, edges, pref = {}, c.edges or {}, {}
	c.focus, c.pref = focus, pref
	local function prefer(id, value, extra)
		if id and ITEM_DATA[id] and not B.purchase_block(id) and not B.route_reject(id, a) and not B.conflicting_boot(id, counts) then
			targets[id] = true
			if extra then
				edges[id] = (edges[id] or 0) + extra
			else
				pref[id] = (pref[id] or 0) + (value or 0)
			end
		end
	end
	if meta then
		for i, name in ipairs(meta.core or {}) do
			if not (i > 3 and name == "bfury" and not c.crowd and (counts.item_pers or 0) == 0) then prefer("item_" .. name) end
			if name == "dc_spell_prism" then prefer("item_dc_quickening_charm") end
		end
		if c.round >= 10 and (counts.item_wind_waker or 0) == 0 then prefer("item_cyclone", nil, 0.28) end
		prefer(meta.boots and "item_" .. meta.boots)
	end
	local attack_only = B.word_set(B.ROUTE_ATTACK_ONLY)
	for i, id in ipairs(rule.core) do
		if not (attack < 0.5 and attack_only[id] and rule.weight >= 0.40) then prefer(id, 0.24 - 0.03 * i) end
	end
	for i, id in ipairs(rule[focus]) do prefer(id, 0.25 - 0.04 * i) end
	if c.hurt or c.spike then prefer(rule.defense, nil, 0.32) end
	if (c.dry or (c.baseline and c.baseline.mana < 0)) and attack < 0.60 then prefer("item_octarine_core", nil, 0.26) end
	local held, w = a.held, a.weights
	if a.caster and (w.heal or 0) > 0 then prefer("item_guardian_greaves", 0.18) end
	if (w.summon or 0) > 0 and ((B.pve_profiles[a.hero] or {})[1] == "summon" or a.hero == "bex") then prefer("item_ristuls_devotion", 0.19) end
	if held.frogling_flippers or held.pyrebrand then prefer("item_heart", 0.24) end
	if held.raging_rotor then prefer("item_octarine_core", 0.23) end
	if held.frosty_locket then prefer("item_dc_spell_prism", 0.20) end
	if held.frenzied_whistle or held.imperators_regalia then prefer("item_berserkers_sabatons", 0.23) end
	if held.conifer_caltrops then prefer("item_treads_of_ermacor", 0.20) end
	if held.flak_bombs and c.crowd then prefer("item_mjollnir", 0.22) end
	if held.moonstrider_saddle then prefer("item_mjollnir", 0.18) end
	return targets
end
