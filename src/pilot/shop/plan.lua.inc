function B.finish_value(o, net, money, lambda)
	if not (o.item and o.cost and net and net > 0) or o.defer or o.order or (o.kind and o.kind ~= "craft" and o.kind ~= "offer")
		or not (o.kind == "craft" or o.is_upgrade or o.is_boots_upgrade) then return nil end
	local need = math.max(o.cost, o.parts_sum or 0)
	if need > money or (o.kind ~= "craft" and need <= 0) or B.purchase_block(o.item) or (o.parts and not B.all_parts_buyable(o)) then return nil end
	return net + (lambda or 0) * o.cost
end

function B.compare_finish(best, net, finish, value, money, lambda, ctx)
	if not (best and finish and value and best.cost) or best == finish then return best end
	local need = math.max(finish.cost, finish.parts_sum or 0)
	local paid = (net or 0) + (lambda or 0) * best.cost
	if best.kind == "scroll" then
		return (best.cost + need <= money or finish.pinned or value >= paid) and finish or best
	end
	local relic = best.item and best.item:match("^item_dark_carnival_relic_(.+)$")
	local core = ctx.six and ctx.six.core
	if not (relic and core) or best.tag == "ach_souvenir" or best.pinned or best.is_ach_relic or finish.aug_fit == "curse"
		or best.cost + need <= money then return best end
	local rank = B.bp_souv(relic)
	if finish.pinned or B.wanted(finish.item) or ctx.finish == finish.item
		or ((core[finish.item] or finish.is_core) and value >= paid * (rank == 1 and 1.15 or rank and 0.90 or 0.70)) then return finish end
	return best
end

local function plan_shop(options, money, inventory, prof)
	local function copy_state(t)
		local copy = {}
		for k, value in pairs(t) do
			copy[k] = type(value) == "table" and copy_state(value) or value
		end
		return copy
	end
	local state = copy_state(inventory)
	local ctx = B.shop_context(B.current_round())
	local final_s, late_s = ctx.round >= 13, ctx.round >= 10
	pcall(B.strategy_prepare, ctx, state, options, money, prof or {})
	pcall(B.route_targets, ctx, state)
	if prof then pcall(B.route_profile, ctx, prof, options, money) end
	shop.strategy = ctx
	local have = B.shop_coverage(ctx, state)
	for name, count in pairs(state.counts or {}) do
		local key = name:match("^item_dark_carnival_relic_(.+)$")
		if key and count > 0 then ctx.relics[key] = true end
	end
	local function eff_lambda(rem, st)
		if final_s then
			if (st.empty_sockets or 0) > 0 then return 0.25 end
			return rem >= 2200 and 0.44 or 0.56
		end
		local ph = B.build_phase(st, shop.view)
		if ph == "affixes" then
			if rem >= 3000 then return 0.52 end
			return (st.empty_sockets or 0) > 0 and 0.68 or 0.78
		end
		if (st.free or 0) == 0 then
			if rem <= 3000 then return late_s and 0.78 or 0.88 end
			return math.max(0.46, 0.88 - (rem - 3000) / 10000)
		end
		if (st.free or 0) == 1 and rem >= 2600 then
			local base_l = late_s and 0.78 or 0.86
			return math.max(0.56, base_l - (rem - 2600) / 12500)
		end
		if (st.real_items or 0) <= 1 and rem >= 1500 then
			return 0.86
		elseif rem >= 3600 then
			return math.max(late_s and 0.60 or 0.68, 0.92 - (rem - 3600) / 14500)
		end
		return late_s and 0.84 or 0.92
	end

	local CASTER_CORE = {
		item_octarine_core = true, item_ultimate_scepter = true, item_kaya_and_sange = true,
		item_yasha_and_kaya = true, item_bloodstone = true, item_shivas_guard = true,
		item_refresher = true, item_dc_spell_prism = true, item_dc_timeless_relic = true,
		item_aghanims_shard = true, item_veil_of_discord = true, item_dc_boots_of_bearing = true,
		item_guardian_greaves = true,
	}
	local PHYS_ONLY = {
		item_sange_and_yasha = true, item_greater_crit = true, item_lesser_crit = true,
		item_desolator = true, item_bfury = true, item_monkey_king_bar = true,
		item_butterfly = true, item_mjollnir = true, item_maelstrom = true,
		item_echo_sabre = true, item_harpoon = true, item_mask_of_madness = true,
		item_armlet = true, item_basher = true, item_abyssal_blade = true,
		item_dc_ballista = true, item_hydras_breath = true,
	}
	local CASTER_ONLY = {
		item_octarine_core = true, item_kaya_and_sange = true, item_veil_of_discord = true,
		item_aether_lens = true, item_dc_timeless_relic = true, item_wand_of_the_brine = true,
	}
	local hplan = plan()
	local is_attacker = (hplan and hplan.attacker == true) or (prof and prof.attacker == true)
	local plan_set = {}
	if hplan and hplan.items then
		for _, itn in ipairs(hplan.items) do plan_set[itn] = true end
	end

	state.money = money
	local function quality_ok(o)
		return not o.replaced or o.kind == "craft" or o.is_core or (o.mult or 0) >= 0.92 or ACH.is_target_relic(o.item)
	end
	local function score(o, st)
		st = st or state
		local g, rep = o.worth(st)
		if g and (o.kind == nil or o.kind == "offer") and not o.is_upgrade and B.drain_block(o.item) then g = -9999 end
		if g and g > 0 and o.kind ~= "life" then
			g = g * B.shop_adjust(ctx, have, o, st, prof, shop.view, rep)
		end
		if g and g > 0 and o.item and o.kind ~= "affix" and o.kind ~= "life" and not (ctx.six and ctx.six.flexible) then
			local iname = o.item
			if plan_set[iname] then
				g = g * 1.18
			elseif not is_attacker then
				if CASTER_CORE[iname] then g = g * 1.22
				elseif PHYS_ONLY[iname] then g = g * 0.55 end
			else
				if CASTER_ONLY[iname] then g = g * 0.62 end
			end
		end
		local ok_s, g_s = pcall(B.strategy_score, o, g or 0, rep, ctx, st, prof or {})
		if ok_s then g = g_s end
		o.gain, o.replaced, o.net = g or 0, rep, nil
	end
	for _, o in ipairs(options) do
		o.order, o.replaced_then, o.part_net = nil, nil, nil
		score(o)
	end
	local reserve = B.finish_reserve(ctx, options, money, final_s)
	local synth = {}
	local part_slots_free = ((state and state.free) or 0) + ((state and state.bp_free) or 0)
	for _, o in ipairs(options) do
		if o.kind == nil and o.parts and o.slot ~= nil and (o.cost or 0) > money and part_slots_free > 0
			and (not final_s or (state.free or 0) > 0) and B.partial_useful(ctx, o, money, final_s) then
			local mask = (state.free or 0) > 0 and B.late_mask(ctx, o, money, state.counts)
			local _, owned = B.card_part_counts(o)
			local relic_step = o.is_ach_relic or o.is_ach_relic_part
			local distant = not final_s and ctx.strat and not B.save_ok(o, ctx, money)
			local boots_step = not final_s and B.boot_step(ctx, o, state.counts)
			local want = mask or not distant and (o.pinned or o.is_core or relic_step or boots_step or (ctx.strat and B.plan_rank(ctx, o) > 0)
				or (o.is_upgrade and (o.mult or 0) >= 0.85)
				or (final_s and owned > 0 and (o.mult or 0) >= 0.60)
				or (o.mult or 0) >= 0.90
				or (final_s and (o.mult or 0) >= 0.78 and (o.gain or 0) > 0))
			if want and (mask or o.gain > 0) and o.aug_fit ~= "curse" and not B.NEVER_BUY[o.item] and B.allow_partial_aura(o, money) then
				local budget = boots_step and reserve and reserve.craft and money - reserve.amount or money
				local part = mask or B.next_unowned_part and B.next_unowned_part(o, nil, budget) or nil
				if boots_step and part and B.part_priority(part) < 0 then part = nil end
				if part and not part.recipe and not B.NEVER_BUY[part.item] and (part.price or 0) > 0 and part.price <= money
					and (mask or B.can_start_part(o, part, owned, B.owned_cap_count(state), B.max_items_cap(), part_slots_free,
						money, math.max(o.cost or 0, o.parts_sum or 0), o.pinned and o.item, final_s)) then
					local unowned_non_recipe = 0
					for _, p in ipairs(o.parts) do
						if not p.owned and not p.recipe then unowned_non_recipe = unowned_non_recipe + 1 end
					end
					local base_w = item_worth(part.item, prof or {}, 0, part.price or 0)
					if not base_w then base_w = (part.price or 0) * 0.94 end
					local pw = base_w * 0.92 + (o.pinned and 140 or 0) + (o.is_boots_upgrade and 240 or 0)
						+ (o.is_ach_relic and 1400 or o.is_ach_relic_part and 750 or 0)
						+ (part.item == "item_boots" and not B.owned_boot_branch(state.counts) and 300 or 0)
					local six = ctx.six
					if six and six.open and six.open[part.item] and six.core[o.item] and not ctx.spike
						and part.price <= B.item_cost(part.item, 0) * 1.12 then
						pw = math.max(pw, part.price + 150)
					end
					if boots_step and part.price <= B.item_cost(part.item, 0) * 1.65 then
						pw = math.max(pw, part.price + 300)
					end
					if mask then pw = math.max(pw, part.price + 450) end
					o.part_net = pw - eff_lambda(money, state) * part.price
					local pin = part.item or ("row:" .. tostring(part.index))
					local ptag = string.format("шаг->%s:%s",
						tostring(o.item):gsub("^item_", ""), tostring(pin):gsub("^item_", ""))
					local popt = { kind = "part", item = o.item, slot = o.slot, parts = mask and {part} or o.parts,
						is_ach_relic = o.is_ach_relic, is_ach_relic_part = o.is_ach_relic_part,
						cost = part.price, tag = ptag, mult = o.mult, is_core = o.is_core,
						is_upgrade = true, is_save_step = true, pinned = o.pinned,
						parent_cost = o.cost, parent_item = o.item, part_item = part.item }
					popt.worth = function(st)
						if (st.free or 0) + (st.bp_free or 0) <= 0 then return -9999 end
						local progress = B.clamp(st.money / o.cost, 0, 1)
						return pw + ((not final_s and unowned_non_recipe <= 1) and 650 * progress or 0)
					end
					popt.apply = function(st)
						return place_purchase(pin, st, part.price, base_w, 1, {}, {})
					end
					synth[#synth + 1] = popt
				end
			end
		end
	end
	for _, p in ipairs(synth) do
		score(p)
		options[#options + 1] = p
	end
	local lambda = eff_lambda(money, state)

	local save_target, save_net
	if not final_s then
		local best_craft_save, best_craft_cost
		for _, o in ipairs(options) do
			if o.kind == "craft" and o.cost and o.cost > money and (o.gain or 0) > lambda * o.cost then
				if not best_craft_save or o.cost < best_craft_cost then
					best_craft_save, best_craft_cost = o, o.cost
				end
			end
		end
		if best_craft_save then
			save_target, save_net = best_craft_save, 1e9
		end
	end

	if not save_target and not final_s then
		local cur_cap_sv = B.owned_cap_count(state)
		local cap_sv = B.max_items_cap()
		for _, o in ipairs(options) do
			local ach_r_sv = ACH.is_target_relic(o.item) and o.aug_fit ~= "curse" and B.count_owned(o.item) == 0
			local rank_sv = ctx.strat and B.plan_rank(ctx, o) or 0
			local high_prio = rank_sv > 0 or o.is_core or (o.is_upgrade and (o.mult or 0) >= 0.95) or ((o.mult or 0) >= 1.15 and o.parts) or ach_r_sv
			local allowed_sv = ((cur_cap_sv < cap_sv) or o.is_upgrade or (not B.is_cap_item(o.item))) or ach_r_sv
			if allowed_sv and high_prio and not TOOL_GOLD[o.item] and o.kind ~= "craft" and o.kind ~= "offer" and o.item and o.cost and o.cost > money and o.gain and o.gain > lambda * o.cost and o.aug_fit ~= "curse"
				and (not ctx.strat or B.save_ok(o, ctx, money)) then
				local min_frac = o.parts and 0.30 or 0.58
				if money >= o.cost * min_frac or (o.cost - money) <= 2000 or o.pinned then
					local sn = (o.gain - lambda * o.cost) + (o.pinned and 300 or 0) + (o.is_core and 430 or 0) + (o.is_upgrade and 350 or 0)
						+ rank_sv * 110 - (ctx.strat and B.save_delay(o, ctx, money) or 0)
					if not save_target or sn > save_net then save_target, save_net = o, sn end
				end
			end
		end
	end
	if save_target and ctx.strat and not B.save_ok(save_target, ctx, money) then save_target = nil end
	if reserve and reserve.price > money then save_target = reserve.offer end
	shop.save_target = save_target

	local live = {}
	for _, o in ipairs(options) do live[o] = {o.gain, o.replaced} end
	local picked, invalid, life = {}, {}, nil
	for _, option in ipairs(options) do
		if option.kind == "life" and (option.cost or 0) > 0 then life = option break end
	end
	local function commit(o)
		local applied = o.apply(state)
		state._ph = nil
		if applied == false then
			invalid[o] = true
			o.gain, o.net = -9999, -9999
			return false
		end
		o.order, o.replaced_then = #picked + 1, o.replaced
		picked[#picked + 1] = o
		money = money - o.cost
		state.money = money
		local relic = o.item and o.item:match("^item_dark_carnival_relic_(.+)$")
		if relic and o.kind ~= "part" then ctx.relics[relic] = true end
		have = B.shop_coverage(ctx, state)
		return true
	end
	for _ = 1, #options do
		if #picked >= 10 then break end
		local priority = life and not life.order and money >= life.cost
		local urgent = priority and B.life_urgent(life)
		state.money = money
		local lam = eff_lambda(money, state)
		local best, best_net, ready, recipe, finish, finish_value
		for _, o in ipairs(options) do
			if o.kind ~= "life" and not invalid[o] and not o.order and o.cost and (o.cost > 0 or (o.kind == "craft" and o.cost == 0)) and o.cost <= money then
				if #picked > 0 then score(o) end
				local blocked_by_save = save_target and TOOL_GOLD[o.item] ~= nil
				local same_save_step = o.is_save_step and save_target and o.parent_item == save_target.item
				if save_target and o.kind ~= "life" and o.kind ~= "craft" and not same_save_step
					and (save_target.kind == "craft" or B.meta_grade(ctx, o) == 0) then
					if save_target.kind == "craft" then
						local keep_need = save_target.cost * 0.85
						if (money - o.cost) < keep_need and not (o.item == "item_aghanims_shard" and money >= o.cost + save_target.cost * 0.5) then
							blocked_by_save = true
						end
					elseif o.kind == "part" and not final_s then
						if not (o.part_item and B.is_part_of(o.part_item, save_target.item))
							and not (o.is_ach_relic and not save_target.is_ach_relic)
							and (money - o.cost) < save_target.cost * 0.65 then
							blocked_by_save = true
						end
					elseif not o.is_core
						and not o.is_ach_relic
						and not o.is_ach_relic_part
						and not o.is_good_souvenir
						and not o.is_boots_upgrade
						and not (o.is_upgrade and (o.mult or 0) >= 0.96)
						and not (o.item and B.is_part_of(o.item, save_target.item)) then
						if (money - o.cost) < save_target.cost * 0.62 then
							blocked_by_save = true
						end
					end
				end
				if not blocked_by_save and B.spend_allowed(ctx, o, money, nil, state.counts)
					and (o.kind ~= nil or not o.parts or B.parts_fit(o, state)) then
					local net = quality_ok(o) and (o.gain - lam * o.cost) or -9999
					if net > 0 and not urgent and B.meta_grade(ctx, o) == 2 and o.aug_fit ~= "curse" then
						if o.kind == "craft" and (not recipe or net > recipe.net) then recipe = o end
						if not ready or net > ready.net then ready = o end
					end
					local value = ctx.strat and not urgent and B.finish_value(o, net, money, lam)
					if value and (not finish or value > finish_value) then finish, finish_value = o, value end
					if net > 0 and not urgent and (not best or net > best_net) then
						best, best_net = o, net
					end
					o.net = net
				end
			end
		end
		ready = recipe or ready
		if best and ready and not best.is_ach_relic and not best.is_ach_relic_part and best.tag ~= "ach_souvenir" and not B.wanted(best.item) then
			best, best_net = ready, ready.net
		end
		local initial = best
		best = B.compare_finish(best, best_net, finish, finish_value, money, lam, ctx)
		if best and best == initial and best.kind == nil and #picked == 0 and ctx.strat then
			local pair = B.best_pair(options, best, best_net, money, state, eff_lambda, copy_state, score, invalid)
			if not ready or B.meta_grade(ctx, pair) == 2 then best = pair end
		end
		if not best and urgent then best = life end
		if not best then break end
		commit(best)
	end
	if final_s and #picked == 0 then
		local best_left, best_gain
		for _, o in ipairs(options) do
			if o.kind ~= "life" and o.cost and o.cost > 0 and o.cost <= money and quality_ok(o) then
				local g = o.gain
				if g > 0 and not (save_target and TOOL_GOLD[o.item]) and (not best_gain or g > best_gain) then best_left, best_gain = o, g end
			end
		end
		if best_left and commit(best_left) then
			Log.Write(string.format("[Build] Финальная лавка: тратим остаток золота на %s (+%d)",
				tostring(best_left.item or best_left.tag or "?"):gsub("^item_", ""), math.floor(best_gain or 0)))
		end
	end
	for o, row in pairs(live) do
		if not o.order then o.gain, o.replaced = row[1], row[2] end
	end
	return picked, money, lambda
end

