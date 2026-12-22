local function inventory_state(prof, v)
	local hero = Heroes.GetLocal()
	local state = {equipped = {}, backpack = {}, counts = {}, free = 6, bp_free = 3, surv_owned = 0, real_items = 0, cap_items = 0, empty_sockets = 0}
	if not hero then return state end
	local raw_slots = {}
	for slot = 0, 8 do
		local item = NPC.GetItemByIndex(hero, slot)
		if item then
			local name = Ability.GetName(item)
			local ok_c, ic = pcall(Item.GetCost, item)
			local c = B.item_cost(name, (ok_c and tonumber(ic)) or 1500)
			raw_slots[#raw_slots + 1] = {slot = slot, name = name, cost = c, item = item}
			state.counts[name] = (state.counts[name] or 0) + 1
			if slot <= 5 then B.count_equipped(state, name, c, item) end
		end
	end
	local gkey = B.inv_signature() .. "#" .. tostring(B.tool_revision or 0)
	local gc = B._inv_grid_c
	local gview
	if gc and gc.key == gkey and os.clock() < gc.until_t then
		gview = gc.view
	else
		gview = B.read_grid and B.read_grid(true) or nil
		if gview then B._inv_grid_c = {key = gkey, until_t = os.clock() + 0.5, view = gview} end
	end
	if gview and gview.cells then
		state.ermacor_sockets = 0
		for _, cell in ipairs(gview.cells) do
			if (cell.slot or 9) <= 5 then
				local it_c = NPC.GetItemByIndex(hero, cell.slot)
				local nm_c = it_c and Ability.GetName(it_c)
				local host = nm_c and B.socket_host(nm_c)
				for _, sock in ipairs(cell.sockets or {}) do
					if sock.empty then
						state.empty_sockets = state.empty_sockets + (host and 1 or 0)
						if host and nm_c == "item_treads_of_ermacor" then state.ermacor_sockets = state.ermacor_sockets + 1 end
					elseif B.orb_on() and B.orb_affix(sock) then
						state.orb_slots = state.orb_slots or {}
						state.orb_slots[cell.slot] = true
					end
				end
			end
		end
	end
	local seen = {}
	for _, r in ipairs(raw_slots) do
		local name = r.name
		local copies = seen[name] or 0
		seen[name] = copies + 1
		local bw = item_worth(name, prof, copies, r.cost) or math.max(r.cost, 1500)
		local tmp_cnt = state.counts[name]
		state.counts[name] = copies
		local mult = B.build_mult(name, v, state.counts, 6, state.surv_owned, prof, r.cost)
		state.counts[name] = tmp_cnt
		local d = ITEM_DATA[name]
		local entry = {
			slot = r.slot,
			name = name,
			cost = r.cost,
			base = bw,
			mult = mult,
			value = bw * math.max(mult, 0.35) + ((state.orb_slots and state.orb_slots[r.slot]) and 60000 or 0),
			boots = d and d.boots == true or false,
			survival = B.SURVIVAL[name] == true,
			raw = B.is_semi_component(name),
		}
		if r.slot <= 5 then
			state.equipped[#state.equipped + 1] = entry
		else
			state.backpack[#state.backpack + 1] = entry
		end
	end
	state.free = 6 - #state.equipped
	state.bp_free = math.max(0, 3 - #state.backpack - (B.orb_on() and 1 or 0))
	if gview and gview.cells then
		local at = {}
		for _, e in ipairs(state.equipped) do at[e.slot] = e end
		state.charge_sockets, state.sabre_socket = 0, 0
		for _, cell in ipairs(gview.cells) do
			local e = at[cell.slot or 9]
			local d = e and B.socket_host(e.name) and ITEM_DATA[e.name]
			if d and d.act and not B.TOGGLE_ONLY_ACT[e.name] and (e.cost or 0) >= 1800 then
				for _, sock in ipairs(cell.sockets or {}) do
					if sock.empty then state.charge_sockets = state.charge_sockets + 1 end
				end
			elseif e and e.name == "item_echo_sabre" and B.kunkka_sabre() and B.socket_host(e.name) then
				local free, held = 0, false
				for _, sock in ipairs(cell.sockets or {}) do
					if sock.empty then free = free + 1
					elseif not sock.ability or sock.ability == "" or sock.ability:find("extra_charge", 1, true) then held = true end
				end
				if free > 0 and not held then state.sabre_socket = 1 end
			end
		end
	end
	return state
end

local function slot_tax(free_after)
	if free_after >= 4 then return 120 end
	if free_after == 3 then return 260 end
	if free_after == 2 then return 440 end
	return 620
end

function B.match_consumed(consumed, state)
	local used_eq, used_bp, lost, main_freed, bp_freed, used_n = {}, {}, 0, 0, 0, 0
	local consumed_max_c, consumed_boot_c = 0, 0
	local function consumed_loss(e)
		local cur_val = math.min(e.value, e.base or e.value)
		if e.boots and e.cost <= 550 then return cur_val * 0.85 end
		if e.raw then return cur_val * 0.78 end
		return cur_val * 0.90
	end
	local function note_cost(e)
		if e.cost > consumed_max_c then consumed_max_c = e.cost end
		if e.boots and e.cost > consumed_boot_c then consumed_boot_c = e.cost end
	end
	for _, part in ipairs(consumed or {}) do
		local matched = false
		for i, e in ipairs(state.equipped) do
			if not used_eq[i] and B.same_item(e.name, part) then
				used_eq[i], lost, main_freed, used_n, matched = true, lost + consumed_loss(e), main_freed + 1, used_n + 1, true
				note_cost(e)
				break
			end
		end
		if not matched then
			for i, e in ipairs(state.backpack) do
				if not used_bp[i] and B.same_item(e.name, part) then
					used_bp[i], lost, bp_freed, used_n = true, lost + consumed_loss(e), bp_freed + 1, used_n + 1
					note_cost(e)
					break
				end
			end
		end
	end
	return used_eq, used_bp, lost, main_freed, bp_freed, used_n, consumed_max_c, consumed_boot_c
end

local function slot_change(item, consumed, state, prof, v, fallback_cost, is_pinned)
	local c = B.item_cost(item, fallback_cost)
	local bw = item_worth(item, prof, state.counts[item], c)
	if not bw then
		if v and ((v.path and v.path[item]) or (v.items and v.items[item])) and c > 0 then
			bw = c * 0.95
		else
			return -9999, 0, nil, {}, {}, nil, 0, "unknown", false
		end
	end
	local used_eq, used_bp, lost, main_freed, bp_freed, used_n, consumed_max_c, consumed_boot_c = B.match_consumed(consumed, state)
	local eff_free = state.free + main_freed
	local mult, tag, is_core = B.build_mult(item, v, state.counts, eff_free, state.surv_owned, prof, c, main_freed > 0 or bp_freed > 0, consumed_max_c, bw)

	local c_parent, _, c_depth, c_boot_parent = B.core_part_of(item, v, state.counts)
	local c_pair, pair_auto, pair_sib, pair_miss = B.pair_upgrade_info(item, state.counts, v)
	local is_instant_combine = (used_n == 0 and pair_auto == true and c_pair ~= nil)
	local is_stage_sibling = (used_n == 0 and not is_instant_combine and c_pair ~= nil and (pair_miss or 0) <= 1)
	local guided_tight = (c_parent ~= nil and c_depth == 1) or (c_pair ~= nil and (pair_miss or 99) <= 1)
	local is_ach_r = ACH.is_target_relic(item) and B.count_owned(item) == 0
	local ach_rp, ach_rp_sib = B.target_relic_part(item, state.counts)
	if not is_ach_r and not B.cap_allows(item, used_n, state, is_core, c, c_pair ~= nil, is_pinned, v, B.cap_orb == item) then
		return -9999, bw * mult, nil, used_eq, used_bp, nil, mult, tag .. "+cap", is_core, used_n
	end

	local min_mult = ((used_n > 0 or is_instant_combine) and not B.EARLY_JUNK[item] and not B.NEVER_BUY[item]) and 0.68
		or (is_stage_sibling and not B.EARLY_JUNK[item] and not B.NEVER_BUY[item] and 0.74 or 0.78)
	if is_ach_r then
		min_mult = 0.0
		if mult < 0.85 then mult = 0.85 end
	elseif ach_rp then
		min_mult = 0.35
		if mult < 0.76 then mult = 0.76 end
	end
	if mult < min_mult and (used_n or 0) >= 2 and consumed_max_c >= 1200 and not B.EARLY_JUNK[item] and not B.NEVER_BUY[item] then
		mult = min_mult
	end
	if mult < min_mult then
		return -c - 500, bw * mult, nil, used_eq, used_bp, nil, mult, tag, false, used_n
	end
	local is_guided_step = (not B.is_raw_component(item)) and ((c_parent ~= nil and c_depth == 1) or c_pair ~= nil)
	local eff_bw = is_guided_step and math.max(bw, c * 0.92) or bw
	if is_instant_combine then
		local pc = B.item_cost(c_pair, 0)
		local pw = item_worth(c_pair, prof, 0, pc) or pc
		local sc_sib = pair_sib and B.item_cost(pair_sib, 0) or 0
		eff_bw = math.max(eff_bw, pw - sc_sib * 0.88, c * 0.96)
	elseif is_stage_sibling then
		eff_bw = math.max(eff_bw, c * 0.90)
	end
	local worth = eff_bw * mult

	local data = ITEM_DATA[item]
	local is_boots = data and data.boots == true
	local boots_left = 0
	for i, e in ipairs(state.equipped) do
		if not used_eq[i] and e.boots then boots_left = boots_left + 1 end
	end

	local out
	if is_boots then
		for i, e in ipairs(state.equipped) do
			if not used_eq[i] and e.boots and (not out or e.value < state.equipped[out].value) then out = i end
		end
	end
	local bypass_full = is_instant_combine
		or (is_stage_sibling and (state.bp_free + bp_freed) >= 1 and (state.cap_items or 0) <= B.max_items_cap())
		or (guided_tight and (state.bp_free + bp_freed) >= 1)
		or ((is_ach_r or (ach_rp ~= nil and (ach_rp_sib or 0) > 0)) and (state.bp_free + bp_freed) >= 1)
	if not out and state.free + main_freed <= 0 and not bypass_full then
		for i, e in ipairs(state.equipped) do
			if not used_eq[i] and not (e.boots and boots_left <= 1) then
				if not out or e.value < state.equipped[out].value then out = i end
			end
		end
		local rep = out and state.equipped[out]
		if not rep then
			return -9999, worth, nil, used_eq, used_bp, nil, mult, tag .. "+full", is_core
		end
		local cur_money = state.money or gold() or 0
		local rich = cur_money >= 6000
		local rep_is_endgame = (not rep.raw) and rep.cost >= 4200 and (rep.mult or 1) >= 0.90
		local rep_too_high = rep_is_endgame
			or (not rich and (not rep.raw) and rep.cost >= 3200 and (rep.mult or 1) >= 0.78)
		local min_diff = rich and (((not rep.raw) and rep.cost >= 3200) and 1500 or 900) or 1350
		local strong_new = is_boots or is_core or guided_tight or (rich and mult >= 0.92 and c >= 2800) or (mult >= 0.95 and c >= 3200)
		local mid_core_ok = (not ((not rep.raw) and rep.cost >= 3200)) or is_core or is_boots or guided_tight
		local rep_junk = not B.is_cap_item(rep.name)
		if not rep_junk and ((state.bp_free + bp_freed <= 0) or (rep_too_high and not is_boots)
			or not strong_new or not mid_core_ok or (worth - rep.value < min_diff)) then
			return -9999, worth, rep, used_eq, used_bp, out, mult, tag .. "+full", is_core
		end
	end

	local replaced = out and state.equipped[out]
	local upg_bonus = 0
	local late_maxing = (state.cap_items or 0) >= 5 or (state.real_items or 0) >= 4
	if used_n > 0 then
		if is_boots then
			upg_bonus = consumed_boot_c >= 900 and 1200 or 900
		else
			if main_freed > 0 then
				upg_bonus = upg_bonus + (mult >= 0.95 and (late_maxing and 1250 or 950) or 700) * main_freed
			end
			if bp_freed > 0 then
				upg_bonus = upg_bonus + (mult >= 0.90 and (late_maxing and 900 or 550) or 350) * bp_freed
			end
			if consumed_max_c >= 1800 and c >= 3500 then
				upg_bonus = upg_bonus + (late_maxing and 600 or 400)
			end
			if used_n >= 2 then
				upg_bonus = upg_bonus + 750 * (used_n - 1)
			end
		end
	end
	if c_pair and used_n == 0 then
		if is_instant_combine then
			upg_bonus = upg_bonus + (late_maxing and 1300 or 920)
		elseif is_stage_sibling then
			upg_bonus = upg_bonus + (late_maxing and 680 or 460)
		else
			upg_bonus = upg_bonus + (late_maxing and 460 or 340)
		end
	end
	local tax = (main_freed == 0 and not replaced and not bypass_full) and slot_tax(state.free) or 0
	if tax > 0 then
		if is_boots and boots_left == 0 then
			tax = tax * 0.20
		elseif is_guided_step then
			tax = tax * ((c_boot_parent or c_pair) and 0.12 or 0.35)
		end
	end
	local rep_loss = 0
	if replaced then
		local keep_part = not is_boots and B.core_part_of(replaced.name, v, state.counts) ~= nil
		rep_loss = keep_part and (replaced.value * 0.78) or replaced.value
	end
	local core_bonus = is_core and 430 or 0
	local gain = worth - lost - rep_loss + upg_bonus - tax + core_bonus
	if gain > 0 and mult >= 1 and not is_pinned and not is_ach_r and not ach_rp
		and (item == "item_bloodstone" or item == "item_octarine_core" or item == "item_dc_trident")
		and not B.NEVER_BUY[item] and B.same_count(state.counts, item) == 0 then
		if B.veno_d5 and B.veno_d5() then
			if item ~= "item_dc_trident" then gain = gain * 1.06 end
			gain = gain * 1.04
		end
	end
	return gain, worth, replaced, used_eq, used_bp, out, mult, tag, is_core, used_n, is_instant_combine and c_pair
end

local function place_purchase(item, state, fallback_cost, worth, mult, used_eq, used_bp, out)
	local kept_eq, kept_bp, occupied = {}, {}, {}
	local moved
	for i, e in ipairs(state.equipped) do
		if used_eq[i] then
			state.counts[e.name] = math.max(0, (state.counts[e.name] or 1) - 1)
		elseif out == i then
			moved = e
		else
			kept_eq[#kept_eq + 1] = e
			occupied[e.slot] = true
		end
	end
	for i, e in ipairs(state.backpack) do
		if used_bp[i] then
			state.counts[e.name] = math.max(0, (state.counts[e.name] or 1) - 1)
		else
			kept_bp[#kept_bp + 1] = e
			occupied[e.slot] = true
		end
	end
	local function vacant(first, last)
		for slot = first, last do if not occupied[slot] then return slot end end
	end
	local bp_slot = vacant(6, 8)
	if moved and bp_slot then
		moved.slot = bp_slot
		kept_bp[#kept_bp + 1] = moved
	elseif moved then
		occupied[moved.slot] = true
		kept_eq[#kept_eq + 1] = moved
	end
	local slot = vacant(0, 5) or bp_slot
	if not slot then return false end
	local c = B.item_cost(item, fallback_cost)
	local d = ITEM_DATA[item]
	local entry = {
		slot = slot,
		name = item,
		cost = c,
		base = worth / math.max(mult or 1, 0.35),
		mult = mult or 1,
		value = worth,
		boots = d and d.boots == true or false,
		survival = B.SURVIVAL[item] == true,
		raw = B.is_semi_component(item),
	}
	local target = slot <= 5 and kept_eq or kept_bp
	target[#target + 1] = entry
	state.counts[item] = (state.counts[item] or 0) + 1
	state.equipped, state.backpack = kept_eq, kept_bp
	state.free, state.bp_free = 6 - #kept_eq, math.max(0, 3 - #kept_bp - (B.orb_on() and 1 or 0))
	state.cap_items, state.real_items, state.surv_owned = 0, 0, 0
	for _, e in ipairs(kept_eq) do B.count_equipped(state, e.name, e.cost) end
	return true
end

local function apply_purchase(item, consumed, state, prof, v, fallback_cost)
	local _, worth, _, used_eq, used_bp, out, mult, _, _, _, parent = slot_change(item, consumed, state, prof, v, fallback_cost)
	if parent then
		local parts, matched = {}, false
		for _, name in ipairs(ITEM_DATA[parent].parts) do
			if not matched and B.same_item(name, item) then matched = true
			else parts[#parts + 1] = name end
		end
		used_eq, used_bp = B.match_consumed(parts, state)
		item = parent
		worth = item_worth(item, prof, 0, B.item_cost(item, fallback_cost)) or worth
		mult = 1
	end
	return place_purchase(item, state, fallback_cost, worth, mult, used_eq, used_bp, out)
end

local TITLE_OF_ITEM = {}
for title, item in pairs(ITEM_BY_TITLE) do
	if not title:find("[\128-\255]") then TITLE_OF_ITEM[item] = title_case(title) end
end

