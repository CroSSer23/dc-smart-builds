function B.sale_present(hero, job)
	if not hero or not Entity.IsEntity(hero) or not Entity.IsAlive(hero) then return true end
	for slot = 0, 16 do
		local it = NPC.GetItemByIndex(hero, slot)
		if it and (it == job.item or not Entity.IsEntity(it) or Entity.GetIndex(it) == job.idx) then return true end
	end
	return false
end

function B.settle_swap(t)
	local job = buyer.sale
	if not job then return false end
	local hero = Heroes.GetLocal()
	if hero ~= job.hero or job.visit ~= buyer.visit or t < job.started then
		buyer.sale, buyer.sale_blocked = nil, true
		buyer.plan_logged, shop.next = false, 0
		return false
	end
	if t < job.poll then return true end
	job.poll = t + 0.10
	local ok, present = pcall(B.sale_present, hero, job)
	if not ok or present then
		job.absent = nil
	elseif not job.absent then
		job.absent = t
	elseif t - job.absent >= 0.09 and (job.event or t - job.started >= 0.35) then
		buyer.sale = nil
		if job.spare then
			if buyer.direct_parts then buyer.direct_parts[job.idx] = nil end
			buyer.skip = {}
		else
			buyer.swaps = (buyer.swaps or 0) + 1
			buyer.next_swap_t = t + 3.0
		end
		buyer.skip[job.card] = nil
		buyer.plan_logged = false
		shop.next = 0
		Log.Write("[Build] Продажа подтверждена: " .. tostring(job.nm))
		return false
	end
	if t - job.started < 1.6 or (job.absent == t and t - job.started < 8) then return true end
	buyer.sale, buyer.sale_blocked = nil, true
	buyer.plan_logged = false
	shop.next = 0
	Log.Write("[Build] Продажа не подтверждена: " .. tostring(job.nm) .. " — замены в этой лавке выключены")
	return false
end

function B.try_swap_weak_slot(money, final_s, t)
	if buyer.sale or buyer.sale_blocked then return false end
	if ui.sell_weak and not ui.sell_weak:Get() then return false end
	if buyer.tool_job or buyer.socket then return false end
	local relic_mode_on = ACH and ACH.relic_mode and ACH.relic_mode()
	local ctx = shop.strategy
	local targets = hero_key() == "oracle" and B.oracle_core or ctx and ctx.hero == hero_key() and ctx.targets
	local late = targets and B.is_late_shop() and not final_s and not relic_mode_on
	local min_gold = relic_mode_on and 2400 or (final_s and 2500 or (late and 3800 or 6500))
	if (money or 0) < min_gold then return false end
	local max_swaps = final_s and 3 or 2
	if (buyer.swaps or 0) >= max_swaps or t < (buyer.next_swap_t or 0) then return false end
	local st = shop.state
	local cap = B.max_items_cap()
	if not st or B.owned_cap_count(st) < cap then return false end
	for _, cr in ipairs((shop.specials and shop.specials.crafts) or {}) do
		local ck = (cr.item or cr.kind or "?") .. ":" .. tostring(cr.slot or cr.index or 0)
		if not cr.defer and not buyer.skip[ck] and cr.cost and cr.cost >= 0 and money >= cr.cost and not buyer.craft_disabled then
			return false
		end
	end
	local hero = Heroes.GetLocal()
	local player = Players and Players.GetLocal and Players.GetLocal() or nil
	if not (hero and player and Entity.IsEntity(hero) and Entity.IsAlive(hero)) then return false end

	local filled_by_slot, max_rar_by_slot, occupied = {}, {}, {}
	local _, _, counts, ids = B.AUG.read_affix_manager(B.game_mode())
	local function confirmed_other_item(job)
		if not job then return true end
		for other = 0, 8 do
			local it = NPC.GetItemByIndex(hero, other)
			local idx = it and Entity.GetIndex(it)
			if idx and idx ~= job.item_idx then
				for _, aff in pairs(ids[idx] or {}) do
					if aff == job.aff_idx then return true end
				end
			end
		end
		return false
	end
	local gview = B.read_grid and B.read_grid(true) or nil
	if gview and gview.cells then
		for _, cell in ipairs(gview.cells) do
			if cell.slot ~= nil then
				local f, mr = 0, 0
				for _, sock in ipairs(cell.sockets or {}) do
					if not sock.empty then
						f = f + 1
						local r = sock.rarity or 99
						if r > mr then mr, occupied[cell.slot] = r, sock end
					end
				end
				filled_by_slot[cell.slot] = f
				max_rar_by_slot[cell.slot] = mr
			end
		end
	end
	local junk, last_junk = {}, false
	for slot = 0, final_s and 5 or -1 do
		local it = NPC.GetItemByIndex(hero, slot)
		local nm = it and Entity.IsEntity(it) and Ability.GetName(it)
		if nm and B.EARLY_JUNK[nm] and not B.plan_keep(ctx, nm, shop.counts, shop.offers) then
			local idx = Entity.GetIndex(it)
			local filled = filled_by_slot[slot] or (counts[idx] == 0 and 0 or 99)
			if (B.extract_locks and B.extract_locks[idx]) or (filled == 0 and ids[idx] and next(ids[idx])) then filled = 99 end
			if filled <= 2 and (max_rar_by_slot[slot] or 0) < 5 then junk[slot], last_junk = true, true end
		end
	end

	local best_card, best_cs = nil, -math.huge
	local free_now = B.free_total_slots()
	local roomy = {free = 1, money = money, counts = shop.counts or {}}
	for _, o in ipairs(shop.offers or {}) do
		local k = (o.item or "?") .. ":" .. tostring(o.slot or 0)
		local spare = ctx and ctx.strat and ctx.round >= 11 and (not o.defer or o.defer == "strict")
			and not B.sustain_conflict(ctx.six, o.item, shop.counts) and not B.flexible_covered(ctx, o, shop.counts) and B.spare_rank(ctx, o, roomy) or nil
		if (spare or not o.defer and B.plan_allows(shop.strategy, o)) and not (ctx and ctx.strat and B.strategy_veto(o, ctx, roomy)) and not B.route_blocked(shop.strategy, o, shop.counts) and o.item and o.parts and o.slot ~= nil and not buyer.skip[k]
			and not B.NEVER_BUY[o.item] and not B.EARLY_JUNK[o.item]
			and not (B.REMOVED_742 and B.REMOVED_742[o.item])
			and B.count_owned(o.item) == 0 then
			local od = ITEM_DATA[o.item]
			local is_ach_r = B.target_relic(o.item) and (o.aug_fit ~= "curse")
			local is_dup_boot = (not is_ach_r) and od and od.boots == true and B.owned_boot_branch(shop.counts) ~= nil
			local need_g = math.max(o.cost or 0, o.parts_sum or 0)
			local full_c = B.item_cost(o.item, need_g)
			local mult = math.max(o.mult or 0, spare or 0)
			local curse_bad = (o.aug_fit == "curse") and not o.is_core
			local route_upgrade = late and targets[o.item] and mult >= 1.05 and o.aug_fit ~= "curse"
				and (shop.state.free or 0) == 0
			local qual_ok = is_ach_r or (full_c >= (last_junk and 2500 or 3800) and mult >= (final_s and 0.95 or 1.05)
				and (money >= (final_s and (last_junk and 2500 or 4000) or 6500) or route_upgrade))
			if (not is_dup_boot) and (not curse_bad) and qual_ok and need_g > 0 and money >= need_g and B.spend_allowed(shop.strategy, o, money, need_g) and B.all_parts_buyable(o) then
				local _, _, _, non_rec_miss = B.card_part_counts(o)
				local req_slots = math.max(1, non_rec_miss or 1)
				if (free_now + 1) >= req_slots then
					local sc = full_c * math.max(mult, 0.85) + (o.is_core and 1800 or 0) + (is_ach_r and 6500 or 0)
					if sc > best_cs then best_card, best_cs = o, sc end
				end
			end
		end
	end
	if not best_card then return false end
	local first = B.next_unowned_part(best_card)
	if not first or B.purchase_block(best_card.item, true) or B.purchase_block(first.item, true) then return false end
	local new_c = B.item_cost(best_card.item, best_card.cost or 0)
	local route_swap = late and targets[best_card.item] and best_card.aug_fit ~= "curse"
	if route_swap then
		for _, part in ipairs(best_card.parts) do
			if not part.owned and (not part.item or B.purchase_block(part.item, true) or B.excluded(part.item)) then return false end
		end
	end
	local swapping_for_relic = B.target_relic(best_card.item)
	local held = best_card.pinned or not best_card.released and ui.auto_pin and ui.auto_pin:Get()

	local cur_rnd = B.current_round and B.current_round() or 0
	local endgame_swap = (final_s or cur_rnd >= 11) and money >= 7500
	local boot_br = B.owned_boot_branch(shop.counts)
	local victim, victim_nm, victim_c, victim_pri, victim_slot = nil, nil, 0, -math.huge, nil
	for slot = 0, 8 do
		local it = NPC.GetItemByIndex(hero, slot)
		if it and Entity.IsEntity(it) then
			local nm = Ability.GetName(it)
			if nm and B.is_cap_item(nm, it) then
				local d = ITEM_DATA[nm]
				local is_boot = d and d.boots == true
				local ok_c, ic = pcall(Item.GetCost, it)
				local oc = B.item_cost(nm, (ok_c and tonumber(ic)) or 1500)
				local used_by_card = B.is_part_of and B.is_part_of(nm, best_card.item, 1)
				local idx = Entity.GetIndex(it)
				local lock = B.extract_locks and B.extract_locks[idx]
				if lock and confirmed_other_item(lock) then B.extract_locks[idx], lock = nil, nil end
				local filled = filled_by_slot[slot]
				if filled == nil then filled = counts[idx] == 0 and 0 or 99 end
				if lock or (filled == 0 and ids[idx] and next(ids[idx])) then filled = 99 end
				local max_victim_c = swapping_for_relic and 2900 or (endgame_swap and 3600 or (final_s and 2900 or 2400))
				if (not is_boot) and (not used_by_card) and oc < max_victim_c and filled <= (junk[slot] and 2 or 1)
					and not B.plan_keep(ctx, nm, shop.counts, shop.offers) then
					local wrong_boot = B.is_wrong_boot_sibling(nm, boot_br, shop.counts)
					local dup_base = B.has_finished_parent_of and (B.has_finished_parent_of(nm, shop.counts) ~= nil)
					local is_raw = B.is_raw_component(nm)
					local is_junk = B.EARLY_JUNK[nm] == true
					local pri = nil
					if route_swap then
						if B.route_replaceable(nm, slot, oc, filled, best_card, shop.offers, targets) and new_c >= oc + 1800
							and not (Item.IsCombineLocked and Item.IsCombineLocked(it)) then
							pri = 4800 - oc
						end
					elseif junk[slot] and oc <= 1500 and new_c >= oc + 1500 and held then
						pri = 4600 - filled * 200 - oc
					elseif (new_c < 3800 or final_s and money < 4000) and not swapping_for_relic then
						pri = nil
					elseif (wrong_boot or dup_base) and (new_c >= 3800 or swapping_for_relic) then
						pri = 5000 - filled * 800 - oc
					elseif (is_raw or is_junk) and oc <= 1500 and filled == 0 then
						pri = 4200 - oc
					elseif swapping_for_relic and slot >= 6 and filled == 0 then
						pri = 3600 - oc
					elseif (is_raw or is_junk) and oc <= 1400 and filled == 1 and (money >= 9000 or final_s and (max_rar_by_slot[slot] or 99) < 3) and new_c >= oc + 3000 then
						pri = 3000 - oc
					elseif endgame_swap and oc <= 3400 and filled <= 1 and (best_card.mult or 0) >= 1.12 and new_c >= oc + 1600 then
						pri = 2600 - filled * 500 - oc
					elseif filled == 0 and oc <= (final_s and 2850 or 1950) and ((best_card.mult or 0) >= (final_s and 0.95 or 1.15) or swapping_for_relic)
						and (new_c >= math.max(4000, oc + 1400) or swapping_for_relic)
						and ((final_s and money >= 4000) or money >= 11000 or swapping_for_relic) then
						pri = 2200 - oc
					end
					if pri and pri > victim_pri then
						victim, victim_nm, victim_c, victim_pri, victim_slot = it, nm, oc, pri, slot
					end
				end
			end
		end
	end
	if not victim or not Entity.IsEntity(victim) then return false end
	local idx = Entity.GetIndex(victim)
	if type(idx) ~= "number" or idx <= 0 then return false end

	local v_filled = filled_by_slot[victim_slot] or 0
	local v_mrar = max_rar_by_slot[victim_slot] or 0
	if v_filled > 0 and v_mrar >= 3 and not (junk[victim_slot] and held) then
		local socket = occupied[victim_slot]
		local aff_idx = socket and ids[idx] and ids[idx][socket.index]
		if not aff_idx or v_mrar == 99 or not (shop.specials and shop.specials.offers) then return false end
		if not B.extract_destination(hero, idx, gview, counts, ids) then return false end
		for _, lto in ipairs(shop.specials.offers) do
			if lto.item == "item_dark_carnival_socket_tool_extract" and lto.price and money >= lto.price + math.max(best_card.cost or 0, best_card.parts_sum or 0)
				and B.spend_allowed(ctx, lto, money, lto.price) and B.spend_allowed(ctx, best_card, money - lto.price, math.max(best_card.cost or 0, best_card.parts_sum or 0)) then
				if ui.auto_pin and ui.auto_pin:Get() and not best_card.pinned and not best_card.released and best_card.slot ~= nil then
					if B.send_lock_item(best_card.slot, best_card.item, true) then best_card.pinned = true end
				end
				if lto.panel and lto.panel:IsValid() then
					if not B.run_shop_script(B.BUY_ROW_JS, lto.panel) then return false end
					B.extract_locks = B.extract_locks or {}
					B.extract_locks[idx] = {item_idx = idx, aff_idx = aff_idx}
					buyer.tool_job = {tool = "item_dark_carnival_socket_tool_extract", hero = hero, extract_slot = victim_slot,
						item_idx = idx, aff_idx = aff_idx, socket_idx = socket.index, expected_rarity = v_mrar,
						before = affix_set(), started = t, until_t = t + 4.5}
					buyer.next_swap_t = t + 4.0
					Log.Write(string.format("[Build] Покупаю Extract Tool перед продажей %s (сохраняем примочку r=%d)!",
						victim_nm:gsub("^item_", ""), math.floor(v_mrar)))
					return true
				end
			end
		end
		return false
	end

	if not best_card.pinned and not best_card.released and ui.auto_pin and ui.auto_pin:Get() then
		local ok_pin, pinned = pcall(B.send_lock_item, best_card.slot, best_card.item, true)
		if not (ok_pin and pinned) then return false end
		best_card.pinned = true
	end
	local sell_ord = Enum.UnitOrder and Enum.UnitOrder.DOTA_UNIT_ORDER_SELL_ITEM or 17
	local issuer = Enum.PlayerOrderIssuer and Enum.PlayerOrderIssuer.DOTA_ORDER_ISSUER_PASSED_UNIT_ONLY or 3
	buyer.sale = {item = victim, idx = idx, hero = hero, visit = buyer.visit, started = t, poll = t + 0.10,
		card = (best_card.item or "?") .. ":" .. tostring(best_card.slot or 0), nm = victim_nm}
	local ok_sell, accepted = pcall(Player.PrepareUnitOrders, player, sell_ord, nil, Vector(0, 0, 0), victim, issuer, hero, false, false, false, true, "dc_build")
	if ok_sell and accepted ~= false then
		Log.Write(string.format("[Build] Замена слабого слота: продаём %s (%dg) ради %s (%dg, gold=%d)",
			victim_nm:gsub("^item_", ""), math.floor(victim_c),
			best_card.item:gsub("^item_", ""), math.floor(new_c), math.floor(money)))
		return true
	end
	buyer.sale, buyer.sale_blocked = nil, true
	return false
end

function build.OnUnitInventoryUpdated(unit)
	if not unit or unit ~= Heroes.GetLocal() or not Entity.IsEntity(unit) then return end
	if buyer.sale and buyer.sale.hero == unit then buyer.sale.event = true end
	if dialog and dialog.npc == SHOPKEEPER then shop.next = math.min(shop.next or 0, os.clock() + 0.12) end
end

function B.underbuilt(money)
	local st = shop.state
	local slots = ui.roll_priority and ui.roll_priority:Get() == 2 and 1 or 2
	return money >= 3500 and st ~= nil and (st.free or 0) >= slots and B.owned_cap_count(st) < B.max_items_cap()
end

function B.reroll_visit(round, hero, t)
	local prev = buyer.reroll_round
	if not prev or prev.hero ~= hero or round <= 0 or prev.round ~= round or t < prev.t then
		buyer.rerolls, buyer.free_rerolls, buyer.reroll_spent, buyer.visit_money = 0, 0, 0, nil
		buyer.cleanse_paid = {}
	end
	buyer.reroll_round = {round = round, hero = hero, t = t}
	B.shop_rerolls_done = buyer.rerolls or 0
end

function B.roll_enabled(cost, money)
	if not (ui.auto_reroll and ui.auto_reroll:Get()) or buyer.reroll_blocked then return false, "off" end
	if type(cost) ~= "number" or cost < 0 or cost > money then return false, "price" end
	if math.max(1, B.current_round()) < ui.roll_round:Get() then return false, "round" end
	if money < ui.roll_gold:Get() then return false, "balance" end
	if cost == 0 then return (buyer.free_rerolls or 0) < 6, "free limit" end
	local mode = ui.roll_payment:Get()
	local final = B.is_final_shop()
	if mode ~= 2 and not (mode == 1 and final) then return false, "paid off" end
	if money - cost < ui.roll_reserve:Get() then return false, "reserve" end
	local start = buyer.visit_money or money
	local budget = final and math.min(2400, math.floor(start * 0.25)) or math.max(500, start * 0.14)
	local rich = final and money - cost >= 2000
	if ((buyer.reroll_spent or 0) + cost > budget and not rich) or (final and (buyer.rerolls or 0) >= (rich and 10 or 6)) then return false, "budget" end
	return true
end
