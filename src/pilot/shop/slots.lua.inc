function B.sustain_conflict(p, id, counts)
	if not (p and p.sustain_pair and id) then return false end
	if id ~= "item_satanic" and id ~= "item_vladmir" and id ~= "item_ristuls_devotion" and id ~= "item_wraith_pact" then return false end
	counts = counts or shop.counts or {}
	if B.wanted(id) then return false end
	if id == "item_satanic" then
		return B.same_count(counts, "item_vladmir") > 0 or B.same_count(counts, "item_ristuls_devotion") > 0
			or B.same_count(counts, "item_wraith_pact") > 0
	end
	return B.same_count(counts, "item_satanic") > 0 and B.same_count(counts, "item_vladmir") == 0
		and not (id == "item_vladmir" and (B.wanted("item_ristuls_devotion") or B.wanted("item_wraith_pact")))
end

function B.route_sustain(route)
	local aura, drain = false, false
	for _, name in ipairs(route.core or {}) do
		aura = aura or name == "vladmir" or name == "ristuls_devotion" or name == "wraith_pact"
		drain = drain or name == "satanic"
	end
	return aura and drain
end

function B.bp_slots(c, state, p, route, confidence, add)
	local counts = state.counts
	local branch = B.owned_boot_branch(counts)
	local boots = {
		item_dc_boots_of_bearing = "tranquil", item_boots_of_bearing = "tranquil",
		item_guardian_greaves = "arcane", item_treads_of_ermacor = "treads",
		item_berserkers_sabatons = "phase", item_power_treads = "treads",
		item_phase_boots = "phase", item_arcane_boots = "arcane", item_tranquil_boots = "tranquil",
		item_dc_tranquil_boots = "tranquil", item_dc_force_boots = "force",
	}
	local strength = confidence * (c.spike and 0.42 or c.hurt and 0.7 or 1)
	local function allowed(id)
		if not ITEM_DATA[id] or B.NEVER_BUY[id] or B.excluded(id) then return false end
		if branch and ITEM_DATA[id].boots and B.same_count(counts, id) == 0
			and (branch == "t3_done" or (boots[id] and branch ~= boots[id])) then return false end
		return not B.is_wrong_boot_sibling(id, branch, counts)
	end
	local function boost(id, amount)
		c.edges[id] = (c.edges[id] or 0) + amount * strength
	end
	p.core, p.open = {}, {}
	for i, name in ipairs(route.core or {}) do
		local id = "item_" .. name
		if allowed(id) then
			local late = not p.strict and i > 3 and id == "item_bfury" and not c.crowd and (counts.item_pers or 0) == 0
			p.core[id] = i
			add(id, 135 - 9 * i - (late and 28 or 0), "meta")
			boost(id, late and 0.10 or (i <= 3 and 0.79 - i * 0.07 or 0.53 - i * 0.045))
		end
	end
	local boot = route.boots and "item_" .. route.boots
	if boot and branch ~= "t3_done" and allowed(boot) then
		p.core[boot] = 0
		add(boot, 146, "boots")
		boost(boot, 0.30)
	end
	if c.round <= 3 then
		for i, name in ipairs(route.open or {}) do
			local id = "item_" .. name
			if allowed(id) and (not p.flexible or p.meta[id]) then
				p.open[id] = i
				boost(id, 0.12)
			end
		end
	end
	if p.core.item_dc_spell_prism and allowed("item_dc_quickening_charm") then
		boost("item_dc_quickening_charm", 0.30)
	end
end

function B.plan_six(c, state, options, money)
	local hk = strip_dc(hero_key())
	local flex = B.STRAT.flex[hk]
	local income = math.max(1, c.income or 1800)
	local mode = c.mode_req
	local build_plan = plan()
	local bias = B.build_bias()
	local rule = bias and B.hero_route(hk)
	local on_route = build_plan.bp_route ~= nil and B.adaptive_on()
	local strict = on_route and mode == "strict"
	local attack = c.attack
	if c.focus then attack = c.focus == "attack" end
	local p = {slots = {}, by = {}, path = {}, alternatives = {}, visits = math.max(0, 13 - c.round), reserve = 0,
		strict = strict, flexible = strict or (on_route and mode == "adaptive") or false}
	p.budget = money + income * p.visits
	local prices = {}
	for _, o in ipairs(options) do
		if o.item and o.cost and o.cost > 0 and o.aug_fit ~= "curse" and (o.kind == nil or o.kind == "offer" or o.kind == "craft") then
			prices[o.item] = math.min(prices[o.item] or math.huge, o.cost)
		end
	end
	if on_route then
		p.sustain_pair = B.route_sustain(build_plan.bp_route)
		if p.flexible then B.route_meta(c, state, p, build_plan.bp_route) end
	end
	local boot_branch = B.owned_boot_branch(state.counts)
	local pool, by = {}, {}
	local function add(id, w, why)
		local d = id and ITEM_DATA[id]
		if not d or not d.c or d.c <= 0 or id:find("^item_recipe_") or B.excluded(id) then return end
		if by[id] then
			if by[id].base < w then by[id].base, by[id].reason = w, why end
			return
		end
		local done = B.same_count(state.counts, id) > 0
		if bias and B.route_reject(id, bias) then return end
		if not done then
			if B.NEVER_BUY[id] or B.sustain_conflict(p, id, state.counts) or B.conflicting_boot(id, state.counts) then return end
			if p.flexible and not p.meta[id] and why ~= "priority" and why ~= "fallback" then return end
			for key, n in pairs(state.counts) do
				if n > 0 and key ~= id and B.is_part_of(id, key, 1, state.counts) then return end
			end
		end
		local row = {id = id, base = w, reason = why, done = done}
		pool[#pool + 1] = row
		by[id] = row
	end
	for i, id in ipairs(B.wanted_list()) do add(id, 180 - i, "priority") end
	if on_route then
		B.bp_slots(c, state, p, build_plan.bp_route, build_plan.confidence, add)
	else
		for i, id in ipairs(build_plan.items or {}) do add(id, 135 - 9 * i, "plan") end
	end
	for _, e in ipairs(state.equipped or {}) do
		local d = ITEM_DATA[e.name]
		if d and d.boots then
			add(e.name, p.core and B.owned_boot_branch(state.counts) == "t3_done" and 155 or 42, "owned")
		elseif not strict and d and (d.c or 0) >= 3000 and not B.is_raw_component(e.name) then
			add(e.name, 85, "owned")
		end
	end
	local route_boot = on_route and build_plan.bp_route.boots
	if route_boot and boot_branch and not by["item_" .. route_boot] then
		for _, id in ipairs({"item_treads_of_ermacor", "item_berserkers_sabatons", "item_guardian_greaves", "item_dc_boots_of_bearing"}) do
			add(id, 130, "boots")
		end
	end
	if B.kunkka_sabre() then
		add("item_echo_sabre", 205, "priority")
		if B.wanted("item_dc_penta_edged_sword") then add("item_dc_penta_edged_sword", 195, "priority") end
	end
	if flex and not strict then
		if c.hurt or c.spike or c.mode_req == "survival" then
			add("item_" .. flex[1], c.spike and 195 or 132, "health")
			if rule then add(rule.defense, mode == "survival" and 124 or 87, "health") end
		end
		if c.round >= 10 or c.pre_boss or c.mode_req == "survival" then
			add("item_" .. flex[4], (c.round >= 12 or c.mode_req == "survival") and 121 or 101, "dodge")
		end
		add("item_" .. flex[attack and 2 or 3], c.mode_req == "damage" and 143 or 89, attack and "damage" or "spells")
		if c.dry and not attack then add("item_octarine_core", 119, "mana") end
		local held = bias and bias.held or {}
		if held.raging_rotor then add("item_octarine_core", 124, "cooldown") end
		if held.frosty_locket then add("item_dc_spell_prism", 126, "cooldown") end
		if held.conifer_caltrops then add("item_treads_of_ermacor", 152, "boots") end
		if (held.flak_bombs and c.crowd) or held.moonstrider_saddle then add("item_mjollnir", 124, "affix") end
		if hk == "ursa" and c.crowd and not c.pre_boss then add("item_bfury", 111, "packs") end
	end
	if on_route and rule and not p.flexible then
		for i, id in ipairs(rule.core) do add(id, 51 - i, "fallback") end
		for i, id in ipairs(rule[attack and "attack" or "spell"]) do add(id, 48 - i, "fallback") end
		add(rule.defense, 37, "fallback")
		for _, id in ipairs({"item_ultimate_scepter", "item_heart", "item_black_king_bar", "item_shivas_guard", "item_assault", "item_force_staff"}) do
			add(id, 25, "fallback")
		end
	end
	for _, r in ipairs(pool) do
		local full = ITEM_DATA[r.id].c
		r.possible = r.done and full or B.paid_toward(r.id, state.counts)
		local cost = prices[r.id] or math.max(0, full - r.possible)
		local adjust = 0
		if not strict and r.base < 180 then
			adjust = math.min(19, ((c.edges[r.id] or 0) + (c.pref and c.pref[r.id] or 0)) * 20) + math.min(21, r.possible / math.max(1, full) * 24)
			if not r.done and cost > p.budget then adjust = adjust - 32 end
			if mode == "damage" and c.baseline and c.metrics then
				local group = c.crowd and not c.pre_boss and c.metrics.group or "boss"
				local gain = B.strat_estimate(c, r.id)[group] - c.baseline[group]
				adjust = adjust + B.clamp(gain / math.max(50, c.baseline[group]) * 36, 0, 24)
			end
		end
		r.weight = r.base + adjust
		if p.flexible and not strict and p.meta[r.id] == 2 and r.base < 180 then r.weight = r.weight + 44 end
	end
	table.sort(pool, function(a, b)
		if a.weight == b.weight then return a.id < b.id end
		return a.weight > b.weight
	end)
	for _, r in ipairs(pool) do
		local clash = false
		for _, s in ipairs(p.slots) do
			if B.same_item(s.id, r.id) or (ITEM_DATA[s.id].boots and ITEM_DATA[r.id].boots)
				or B.is_part_of(s.id, r.id, 1, state.counts) or B.is_part_of(r.id, s.id, 1, state.counts) then
				clash = true
				break
			end
		end
		if not clash and #p.slots < 6 then
			p.slots[#p.slots + 1] = r
			r.index = #p.slots
			p.by[r.id] = r
		elseif not clash and r.base >= 70 then
			p.alternatives[r.id] = true
		end
	end
	local top, forecast, left = -math.huge, 0, {}
	for k, n in pairs(state.counts) do left[k] = n end
	for _, r in ipairs(p.slots) do
		local full = ITEM_DATA[r.id].c
		r.paid = r.done and full or B.paid_toward(r.id, left, true)
		r.cost = r.done and 0 or prices[r.id] and prices[r.id] + math.max(0, r.possible - r.paid) or math.max(0, full - r.paid)
		if not r.done then
			forecast = forecast + r.cost
			r.visits = math.ceil(math.max(0, forecast - money) / income)
			for _, part in ipairs(B.all_parts(r.id, nil, nil, state.counts)) do
				if not p.path[part] then p.path[part] = r end
			end
			local score = r.weight + (r.paid > 0 and 24 or 0) + (prices[r.id] and 10 or 0)
			if ITEM_DATA[r.id].boots and boot_branch and c.round > 3 then score = score - 36 end
			if r.cost > p.budget then score = score - 120 end
			if score > top then top, p.next = score, r end
		end
	end
	local nx = p.next
	if nx and p.visits > 0 and not c.spike and not c.hurt and nx.cost <= p.budget then
		p.reserve = B.clamp(nx.cost - income, 0, money)
	end
	return p
end

function B.plan_gain(o, g, rep, c, state)
	local p = c.six
	if not p or g <= 0 or not o.item or o.is_ach_relic or o.is_ach_relic_part or o.aug_fit == "curse" then return g end
	local id = o.parent_item or o.item
	if not ITEM_DATA[id] or id:find("^item_dark_carnival_") or TOOL_GOLD[id] or id == "item_aghanims_shard"
		or o.kind == "life" or o.kind == "scroll" or o.kind == "affix" then return g end
	local row = p.by[id] or p.path[id]
	if type(rep) == "table" and rep.name and p.by[rep.name] and not row and not c.spike and not B.wanted(id) then
		o.defer = "protect"
		return -9999
	end
	local mult = 1
	local flex = p.flexible
	if row and not row.done then
		local main = p.by[id] ~= nil and o.kind ~= "part"
		mult = 1 + (main and (flex and 0.63 or 0.32) or (flex and 0.34 or 0.17)) * (1 - 0.07 * row.index)
		if row == p.next then mult = mult + (flex and 0.28 or 0.14) end
		if row.paid > 0 and main then mult = mult + (flex and 0.12 or 0.06) end
		if c.spike and row.reason ~= "health" and row.reason ~= "dodge" then mult = 1 + (mult - 1) * 0.20 end
		o.plan_reason = row.reason
	elseif flex and B.meta_grade(c, o) == 2 then
		mult, o.plan_reason = 1.48, "meta"
	elseif p.open and p.open[id] and (flex or not c.spike and not c.hurt) then
		mult, o.plan_reason = 1.20, "opening"
	elseif flex and p.meta[id] == 1 and not B.is_raw_component(id) then
		mult, o.plan_reason = 1.08, "meta_part"
	elseif not o.is_upgrade and not o.pinned and not o.signature_aug and not B.wanted(id) and not c.spike and not c.hurt and not c.dry
		and p.visits > 0 and B.is_cap_item(id) and not c.plan[id] then
		mult = flex and (p.alternatives[id] and 0.91 or 0.72) or 0.86
		o.plan_reason = "alternative"
		if p.reserve > 0 and p.next and (not flex or B.same_count(state.counts, p.next.id) == 0) and (state.money or 0) - (o.cost or 0) < p.reserve
			and (o.cost or 0) > math.max(900, (state.money or 0) * 0.35) then
			mult = mult * (flex and 0.52 or 0.6)
			o.plan_reason = "reserve"
		end
	end
	local after, base = o.projection, c.baseline
	if after and base then
		local group = c.crowd and not c.pre_boss and c.metrics.group or "boss"
		if c.mode_req == "damage" then
			mult = mult + B.clamp((after[group] - base[group]) / math.max(50, base[group]), -0.12, 0.44)
		elseif c.mode_req == "survival" then
			mult = mult + B.clamp((after.ehp - base.ehp) / math.max(500, base.ehp) + (after.heal - base.heal) / 300, -0.12, 0.45)
		end
	end
	return g * mult
end

function B.strict_allows(o, c)
	local id = o.parent_item or o.item
	if not id or o.kind == "life" or o.kind == "scroll" or o.kind == "affix" or o.kind == "craft" or TOOL_GOLD[id]
		or id == "item_aghanims_shard" or o.is_ach_relic or o.is_ach_relic_part or o.pinned or id:find("^item_dark_carnival_") then return true end
	if B.wanted(id) or B.path_step(c.view, id) then return true end
	local d = ITEM_DATA[id]
	if d and d.boots and not c.eq.boots then return true end
	for pid in pairs(c.plan) do
		if B.same_item(pid, id) or B.is_part_of(id, pid) then return true end
	end
	return false
end

function B.strategy_veto(o, c, state)
	local id = o.item
	if not id or o.is_ach_relic or o.is_ach_relic_part or o.kind == "craft" or (o.kind and o.kind ~= "offer") then return nil end
	local d = ITEM_DATA[id]
	if not d or not B.is_cap_item(id) or TOOL_GOLD[id] then return nil end
	local S, eq = B.STRAT, c.eq
	local price = o.cost or 0
	local cost = B.item_cost(id, price)
	if B.strat_unsupported(id, c) and not o.is_upgrade and not o.pinned and not B.trident_part(c, o, state.counts) then return "branch" end
	local upgrade = o.is_upgrade and price <= cost * 0.60
	local standout = o.aug_fit == "great" or (price <= cost * 0.65 and not o.is_upgrade)
	local fit = c.preferred and c.preferred[id]
	if not c.preferred then fit = c.plan[id] or c.need[id] or (c.six and c.six.by[id]) end
	local emergency = c.hurt and (S.defense[id] or (d.s and (d.s.armor or 0) >= 5) or id == "item_bloodstone")
	local early = c.round <= 3 and eq.cores < 2
	local fresh = eq.cores == 0 and c.round < 7
	local step = B.path_step(c.view, id)
	local typical = type(step) == "table" and tonumber(step.round) or nil
	local before = c.round < 10 and typical and typical - c.round >= 3
	local catch_up = fresh and not early and not eq.damage and c.attack and S.physical[id] and not B.is_semi_component(id) and price <= (state.money or 0)
	local physical = c.attack or (id == "item_satanic" and c.six and c.six.core and c.six.core[id]
		and eq.cores > 0 and eq.damage and (eq.speed or c.dmg >= 145))
	if (id == "item_satanic" or id == "item_lifesteal") and not upgrade then
		if not B.strat_can_drain(c, physical) then return "sustain" end
		if eq.drain and not c.hurt and not o.is_upgrade then return "covered" end
	end
	if c.phase ~= "final" and not upgrade then
		if id == "item_satanic" then
			local hits = c.uptime == nil or c.uptime >= 0.20
			local ready = physical and hits and (eq.damage or c.dmg >= 145) and (eq.speed or c.aps >= 1.35)
			local exceptional = ready and (c.hurt or standout) and (eq.cores > 0 or c.dmg * c.aps >= 240)
			if not exceptional and (not physical or not hits or early or eq.cores == 0 or (c.round < 7 and not ready)) then return "sustain" end
		elseif (early or fresh) and (S.late[id] or (before and cost >= 4000)) and not fit and not emergency and not standout
			and not d.boots and not o.is_upgrade and not catch_up then
			return "timing"
		end
	end
	return nil
end

function B.strategy_bonus(o, g, rep, c, state, prof)
	local id = o.item
	local d = id and ITEM_DATA[id]
	if not d or o.kind == "craft" or o.kind == "part" or (o.kind and o.kind ~= "offer") or not B.is_cap_item(id) or TOOL_GOLD[id] then return g end
	local S, eq = B.STRAT, c.eq
	local s = d.s or {}
	local price = o.cost or 0
	if c.six and c.six.flexible and c.preferred and g > 0 then
		local gain = B.utility_bonus(o, g, c, state)
		if rep == nil and (state.free or 0) > 0 and B.late_fill(id, c, prof, state, price) and gain < price then
			gain, o.strategy = price, "late_fill"
		end
		return gain
	end
	local cost = B.item_cost(id, price)
	local upgrade = o.is_upgrade and price <= cost * 0.60
	local emergency = c.hurt and (S.defense[id] or (s.armor or 0) >= 5 or id == "item_bloodstone")
	local step = B.path_step(c.view, id)
	local typical = type(step) == "table" and tonumber(step.round) or nil
	local bonus = 0
	if c.finish and B.same_item(c.finish, id) and o.is_upgrade then bonus = bonus + 450 end
	if c.need[id] then bonus = bonus + 300 end
	if c.goal == "damage" and not d.boots and (s.damage or 0) >= 15 then bonus = bonus + 400 end
	if c.goal == "speed" and (s.attack_speed or 0) >= 20 then bonus = bonus + 350 end
	if c.dry and (S.mana_branch[id] or (s.mana_regen or 0) >= 1 or (s.mana or 0) >= 175) then bonus = bonus + 750 end
	if emergency then bonus = bonus + 630 end
	if c.spike then bonus = bonus + B.clamp(((s.hp or 0) + 22 * ((s.str or 0) + (s.all or 0))) / 500, 0, 1) * 950 end
	if d.boots and not eq.boots and cost <= 2000 then bonus = bonus + 520 end
	if c.crowd and not eq.aoe and S.clear[id] and (c.attack or not S.physical[id]) then bonus = bonus + 410 end
	if c.attack and not eq.drain and (s.lifesteal or 0) > 0 and B.strat_can_drain(c) then bonus = bonus + (c.hurt and 850 or 450) end
	local gain = g
	if o.aug_credit and o.aug_credit > 0 and not o.is_core and not upgrade
		and not (c.plan[id] or c.need[id] or (c.six and c.six.by[id])) then
		gain = gain - math.max(0, o.aug_credit - cost * (o.signature_aug and 0.40 or 0.14))
	end
	if not upgrade and not d.boots and not emergency and typical and c.round < 10 and typical - c.round >= 3 then
		gain = gain * (1 - math.min(0.34, (typical - c.round) * 0.041))
	end
	if rep == nil and (state.free or 0) > 0 and B.late_fill(id, c, prof, state, price) then
		gain = math.max(gain, price)
		o.strategy = "late_fill"
	end
	return gain + bonus
end

function B.offer_affix(o, prefix)
	for _, aug in ipairs(o.augments or {}) do
		local key = (aug.ability or ""):lower():gsub("^item_dark_carnival_affix_", "")
		if (key == prefix or key:sub(1, #prefix + 1) == prefix .. "_") and (aug.worth or 0) > 0 then return true end
	end
	return false
end

function B.route_floor(o, g, rep, c, state)
	local p = c.six
	local id, price = o.item, o.cost or 0
	if not (p and p.flexible) or rep or g <= -5000 or not id or price <= 0 or price > (state.money or 0) or (state.free or 0) < 1
		or o.is_ach_relic or o.is_ach_relic_part or o.aug_fit == "curse" or B.is_banned_item(id, c.view) then return nil end
	local grade, counts, fair = p.meta[id], state.counts, B.item_cost(id, price)
	if o.kind and not (o.kind == "offer" and (grade or B.wind_step(c, o, counts))) then return nil end
	if B.needs_copy(c, id, counts) and g >= 0 then return math.min(fair, price) * 1.15, "upgrade" end
	if B.same_count(counts, id) > 0 or (B.has_finished_parent_of(id, counts) and not B.open_component(p, id, counts)) then return nil end
	local mult, slot, ursa = o.mult or 0, p.by[id], strip_dc(hero_key()) == "ursa"
	if grade == 1 and p.open[id] and p.required[id] and state.free >= 3 and B.is_raw_component(id) and mult > 0 and price <= fair * 1.12 then
		return price + 150, "opening"
	end
	if slot and not slot.done and mult >= 0.65 then
		return math.min(price, fair) * (slot == p.next and 1.32 or 1.12), slot.reason
	end
	if id == "item_dc_quickening_charm" and B.same_count(counts, "item_pers") > 0 and price <= 900
		and (p.meta.item_dc_spell_prism == 2 or (ursa and B.held_relics().rampage_paws)) then
		return price + 700, "cooldown"
	end
	if id == "item_wraith_band" and ursa and state.free >= 3 and c.round <= 9 and price <= 850
		and (state.money or 0) - price >= 1600 and B.offer_affix(o, "ursa_fury_swipes") then
		local loss = 0
		for _, aug in ipairs(o.augments) do loss = loss + math.max(0, -(aug.worth or 0)) end
		if loss <= 300 then return price + 640 - loss, "affix" end
	end
	if B.wind_step(c, o, counts) and price <= fair * 1.25 then return price + 700, "wind_waker" end
	if id == "item_cyclone" and price <= 3000
		and (c.round >= 10 or (ursa and state.money - price >= 2000 and B.offer_affix(o, "ursa_enrage"))) then return price + 550, "dodge" end
	if grade == 1 and p.visits > 0 and not c.spike and mult >= 0.85 and price <= fair * 1.12 then
		if B.priority_part(c, o, counts) then return price + 180, "meta_part" end
		if p.required[id] and state.free >= 2 and not B.is_raw_component(id) then return math.min(price, fair) * 1.12, "meta_part" end
	end
	return nil
end

function B.strategy_score(o, g, rep, c, state, prof)
	if o.kind == "life" or g <= -9999 then return g end
	o.defer, o.strategy, o.plan_reason = nil, nil, nil
	local id = o.parent_item or o.item
	if id and (B.excluded(id) or (o.part_item and B.excluded(o.part_item))) then
		o.defer = "user_ban"
		return -9999
	end
	if B.sustain_conflict(c.six, id, state.counts) then
		o.defer = "covered"
		return -9999
	end
	if B.flexible_covered(c, o, state.counts) then
		o.defer = "covered_part"
		return -9999
	end
	if not B.plan_allows(c, o, state.counts) or (c.mode == "strict" and not c.six and not B.strict_allows(o, c)) then
		o.defer = "strict"
		return -9999
	end
	if c.strat then
		local veto = B.strategy_veto(o, c, state)
		if not veto and (id == "item_mask_of_madness" or id == "item_dc_mask_of_madness") then
			local hk = strip_dc(hero_key())
			if (hk == "snapfire" or hk == "venomancer") and (c.hurt or o.aug_fit == "curse" or (state.free or 0) < 1
				or (o.cost or 0) > (state.money or 0) or (state.counts.item_armlet or 0) > 0
				or (B.is_final_shop() and B.count_owned("item_talisman_of_evasion") == 0)) then veto = "relic_delay" end
		end
		if veto then
			o.defer = veto
			return -9999
		end
		if (o.is_ach_relic or o.is_ach_relic_part) and type(rep) == "table" and not rep.raw and (rep.cost or 0) >= 1500 then
			o.defer = "relic_delay"
			return -9999
		end
		local floor, source = B.route_floor(o, g, rep, c, state)
		if g > 0 or floor then
			g = B.strategy_bonus(o, g, rep, c, state, prof)
			if floor and g < floor then g, o.strategy = floor, source end
			g = B.adaptive_gain(o, g, rep, c, state)
			g = B.plan_gain(o, g, rep, c, state)
			if c.mode_req == "collection" and (o.is_ach_relic or o.is_ach_relic_part or o.tag == "ach_souvenir") then g = g * 1.35 end
		end
	end
	if g > -5000 and not o.defer and id == o.item and (o.kind == nil or o.kind == "offer") then
		local price = o.cost or 0
		local step = B.boot_step(c, o, state.counts) and "boots" or B.prism_step(c, o, state.counts) and "cooldown"
		if step and price > 0 and price <= (state.money or 0) and (state.free or 0) >= 1 and price <= B.item_cost(id, price) * 1.25 then
			local floor = price + math.max(180, 500 + math.min(0, o.aug_total or 0))
			if g < floor then g, o.strategy = floor, step end
		end
	end
	if g > 0 and id and not c.spike and (B.wanted(id) or (o.part_item and B.wanted(o.part_item))) then
		g = g + math.max(g * 0.45, 700)
		o.strategy = "priority"
	end
	return g
end

function B.strategy_prepare(ctx, state, options, money, prof)
	local mode = B.shop_mode()
	if mode == "current" then return end
	local S = B.STRAT
	local c = ctx
	local hero = Heroes.GetLocal()
	c.view = shop.view
	c.attack = prof.attacker == true
	c.ranged = hero ~= nil and NPC.IsRanged(hero) == true
	c.plan = {}
	for _, id in ipairs(plan().items or {}) do c.plan[id] = true end
	local eq = {cores = 0}
	for _, e in ipairs(state.equipped or {}) do
		local d = ITEM_DATA[e.name] or {}
		local s = d.s or {}
		if d.boots then
			eq.boots = true
		elseif (e.cost or 0) >= 1500 and not B.is_raw_component(e.name) then
			eq.cores = eq.cores + 1
			if S.physical[e.name] or (s.damage or 0) >= 20 or (s.agi or 0) >= 15 then eq.damage = true end
			if S.clear[e.name] then eq.aoe = true end
		end
		if (s.attack_speed or 0) >= 15 or (s.agi or 0) >= 15 then eq.speed = true end
		if (s.lifesteal or 0) > 0 then eq.drain = true end
		if (s.spell_lifesteal or 0) > 0 then eq.spell_drain = true end
		if S.spell[e.name] then eq.spell = true end
	end
	c.eq = eq
	if mode == "strict" and not (plan().bp_route and B.adaptive_on()) then
		c.mode = mode
		return
	end
	c.mode_req = mode
	c.phase = c.round >= 13 and "final" or c.round >= 10 and "late" or c.round >= 7 and "boss" or c.round >= 4 and "mid" or "start"
	c.pre_boss = B.is_pre_boss_shop()
	c.aps = hero and NPC.GetAttacksPerSecond and NPC.GetAttacksPerSecond(hero, false) or 0
	c.dmg = hero and ((NPC.GetMinDamage and NPC.GetMinDamage(hero) or 0) + (NPC.GetBonusDamage and NPC.GetBonusDamage(hero) or 0)) or 0
	c.primary = hero and ATTRIBUTE[Hero.GetPrimaryAttribute(hero)] or nil
	c.income = B.shop_budget(c.round, money)
	c.edges = {}
	local held = B.held_relics()
	c.gem = held.gorgons_gem ~= nil
	if held.jaw_of_the_vile then eq.drain = true end
	local need = {}
	if c.round <= 6 and (state.real_items or 0) < 2 and (state.free or 0) >= 2 and ((c.attack and not eq.damage) or (not c.attack and not eq.spell)) then
		for id in pairs(B.item_set(c.attack and (c.ranged and S.alt_ranged or S.alt_melee) or S.alt_magic)) do need[id] = true end
	end
	if c.attack and c.crowd and not eq.aoe then need.item_maelstrom = true end
	if c.attack and c.ranged and (c.uptime or 1) < 0.35 then need.item_dragon_lance = true end
	if c.dry and not c.attack then need.item_aether_lens = true end
	if c.hurt and not c.ranged and (state.surv_owned or 0) == 0 then
		for id in pairs(S.tank) do need[id] = true end
	end
	local hk = (hero_key():gsub("_dc$", ""))
	if hk == "ursa" and c.crowd and not eq.aoe then need.item_bfury = true end
	if c.round >= 7 then
		if hk == "mars" and (c.hurt or not eq.speed) then need.item_sange_and_yasha = true end
		if hk == "sniper" and (c.hurt or c.dry) then need.item_skadi = true end
		if hk == "muerta" and c.hurt and (c.share or 1) < 0.50 then need.item_dc_paladin_sword = true end
	end
	if hk == "oracle" then
		need.item_ultimate_scepter, need.item_kaya_and_sange = true, true
		if c.dry or (state.counts.item_tiara_of_selemene or 0) > 0 then need.item_octarine_core = true end
		if c.hurt then need.item_bloodstone, need.item_shivas_guard = true, true end
	end
	if c.spike then
		c.goal = "health"
		if c.attack then need.item_sange = true end
	elseif c.dry and not c.attack then
		c.goal = "mana"
	elseif not eq.boots and (eq.cores > 0 or (c.uptime or 1) < 0.20) then
		c.goal = "mobility"
	elseif c.attack and not eq.damage then
		c.goal = "damage"
	elseif not c.attack and not eq.spell then
		c.goal = "spells"
	elseif c.attack and not eq.speed then
		c.goal = "speed"
		need.item_yasha = true
	else
		c.goal = "upgrade"
	end
	for id in pairs(need) do
		if not ITEM_DATA[id] or B.excluded(id) then need[id] = nil end
	end
	c.need = need
	if not (c.spike or c.dry or (eq.cores == 0 and not eq.boots)) then
		local route, best = B.route, 0
		local function allowed(id)
			return id and B.same_count(state.counts, id) == 0 and not B.excluded(id) and not B.NEVER_BUY[id] and not B.strat_unsupported(id, c)
		end
		for _, e in ipairs(state.equipped or {}) do
			if not B.is_raw_component(e.name) then
				if route and route.hero == hero and route.part == e.name and c.round >= route.round and c.round - route.round <= 2 and allowed(route.item) then
					c.finish, c.route = route.item, nil
					break
				end
				local w = (e.boots and 0.4 or 1) * (e.cost or 0)
				if w > best then
					local target, _, depth = B.core_part_of(e.name, c.view, state.counts)
					if depth == 1 and allowed(target) then
						best, c.finish = w, target
						c.route = {hero = hero, part = e.name, item = target, round = c.round}
					end
				end
			end
		end
		if c.route then B.route = c.route end
	end
	c.boss_key = B.boss_hint(c)
	for id in pairs(c.boss_key and S.bosses[c.boss_key] or (c.pre_boss and S.boss_any) or {}) do
		c.edges[id] = (c.edges[id] or 0) + (c.boss_key and 0.16 or 0.07)
	end
	if hero and Entities.Contains(hero) then
		c.metrics = B.strat_metrics(hero, c, state)
		c.baseline = B.strat_estimate(c, nil)
	end
	local bias = B.build_bias()
	if bias and B.hero_route(bias.hero) and bias.attack then
		c.route_targets = B.route_prefer(c, bias, B.hero_route(bias.hero), plan().bp_route, state.counts)
	end
	c.six = B.plan_six(c, state, options, money)
	c.mode, c.strat = mode, true
end

