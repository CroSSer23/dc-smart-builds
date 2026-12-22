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
	if buyer.sale or buyer.sale_blocked or buyer.tool_job or buyer.socket then return false end
	if ui.sell_weak and not ui.sell_weak:Get() then return false end
	if (buyer.swaps or 0) >= 2 or t < (buyer.next_swap_t or 0) then return false end
	local st = shop.state
	local cap = B.max_items_cap()
	if not st or B.owned_cap_count(st) < cap then return false end
	local hero = Heroes.GetLocal()
	local player = Players and Players.GetLocal and Players.GetLocal() or nil
	if not (hero and player and Entity.IsEntity(hero) and Entity.IsAlive(hero)) then return false end
	local rich = (money or 0) >= (final_s and 4500 or 6500)
	local junk = false
	for slot = 0, 8 do
		local it = NPC.GetItemByIndex(hero, slot)
		local nm = it and Entity.IsEntity(it) and Ability.GetName(it)
		if nm and B.EARLY_JUNK[nm] and B.is_cap_item(nm, it) then junk = true break end
	end
	if not (rich or (junk and (money or 0) >= 2500)) then return false end
	local craft_used = {}
	if not buyer.craft_disabled then
		for _, cr in ipairs((shop.specials and shop.specials.crafts) or {}) do
			local ck = (cr.item or cr.kind or "?") .. ":" .. tostring(cr.slot or cr.index or 0)
			if not buyer.skip[ck] and cr.cost and cr.cost >= 0 and money >= cr.cost then
				for _, cn in ipairs(cr.consumed or {}) do craft_used[cn] = true end
			end
		end
	end

	local best_card, best_cs = nil, -math.huge
	local free_now = B.free_total_slots()
	for _, o in ipairs(shop.offers or {}) do
		local k = (o.item or "?") .. ":" .. tostring(o.slot or 0)
		if o.item and o.parts and o.slot ~= nil and not buyer.skip[k]
			and not B.NEVER_BUY[o.item] and not B.excluded(o.item) and not B.EARLY_JUNK[o.item]
			and not (B.REMOVED_742 and B.REMOVED_742[o.item])
			and B.count_owned(o.item) == 0 then
			local od = ITEM_DATA[o.item]
			local is_dup_boot = od and od.boots == true and B.owned_boot_branch(shop.counts) ~= nil
			local need_g = math.max(o.cost or 0, o.parts_sum or 0)
			local full_c = B.item_cost(o.item, need_g)
			local mult = o.mult or 0
			local curse_bad = (o.aug_fit == "curse") and not o.is_core
			if (not is_dup_boot) and (not curse_bad) and not o.defer and (full_c >= 3800 or junk) and need_g > 0 and money >= need_g
				and mult >= 1.05 and B.all_parts_buyable(o) then
				local _, _, _, non_rec_miss = B.card_part_counts(o)
				local req_slots = math.max(1, non_rec_miss or 1)
				if (free_now + 1) >= req_slots then
					local sc = full_c * mult + (o.is_core and 1800 or 0)
					if sc > best_cs then best_card, best_cs = o, sc end
				end
			end
		end
	end
	if not best_card then return false end
	local new_c = B.item_cost(best_card.item, best_card.cost or 0)

	local filled_by_slot = {}
	local gview = B.read_grid and B.read_grid(true) or nil
	if not (gview and gview.cells) then return false end
	if gview and gview.cells then
		for _, cell in ipairs(gview.cells) do
			if cell.slot ~= nil then
				local f = 0
				for _, sock in ipairs(cell.sockets or {}) do
					if not sock.empty then f = f + (((B.orb_on() and B.orb_affix(sock)) or (sock.rarity or 1) >= 3) and 9 or 1) end
				end
				filled_by_slot[cell.slot] = f
			end
		end
	end

	local boot_br = B.owned_boot_branch(shop.counts)
	local victim, victim_nm, victim_c, victim_pri = nil, nil, 0, -math.huge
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
				local filled = filled_by_slot[slot] or 0
				if (not is_boot) and (not used_by_card) and not craft_used[nm] and oc < 2400 and filled <= 1 then
					local wrong_boot = B.is_wrong_boot_sibling(nm, boot_br, shop.counts)
					local dup_base = B.has_finished_parent_of(nm, shop.counts) ~= nil
					local is_raw = B.is_raw_component(nm)
					local is_junk = B.EARLY_JUNK[nm] == true
					local pri = nil
					if rich and (wrong_boot or dup_base) and new_c >= 3800 then
						pri = 5000 - filled * 800 - oc
					elseif (is_junk or (rich and is_raw and new_c >= 3800)) and oc <= 1500 and filled == 0 then
						pri = 4200 - oc
					elseif (is_raw or is_junk) and oc <= 1400 and filled == 1 and money >= 9000 and new_c >= oc + 3000 then
						pri = 3000 - oc
					elseif filled == 0 and oc <= 1950 and (best_card.mult or 0) >= 1.15 and new_c >= 4400
						and ((final_s and money >= 7500) or money >= 11000) then
						pri = 2200 - oc
					end
					if pri and pri > victim_pri then
						victim, victim_nm, victim_c, victim_pri = it, nm, oc, pri
					end
				end
			end
		end
	end
	if not victim or not Entity.IsEntity(victim) then return false end
	local idx = Entity.GetIndex(victim)
	if type(idx) ~= "number" or idx <= 0 then return false end

	if not best_card.pinned and ui.auto_pin and ui.auto_pin:Get() then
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
	if (buyer.reroll_spent or 0) + cost > budget or (final and (buyer.rerolls or 0) >= 6) then return false, "budget" end
	return true
end

function B.already_owned(o)
	return B.count_owned(o.item) > 0
end

function B.free_search_ok(sp, st, can_socket, search_build)
	local c = shop.strategy or {}
	local open = false
	for _, o in ipairs(shop.offers or {}) do
		local id = o.item
		if not id then return false end
		if not o.pinned then
			open = true
			if not B.excluded(id) and not B.is_banned_item(id, shop.view) and not B.already_owned(o) then
				if B.wanted(id) or B.target_relic(id) or o.is_ach_relic or o.is_ach_relic_part then return false end
				if not o.defer and B.plan_allows(c, o) and o.aug_fit ~= "curse" and not B.route_blocked(c, o, shop.counts)
					and (B.plan_rank(c, o) > 0 or ((not c.six or not c.six.strict) and (o.is_core or o.is_upgrade)) or id == c.finish or (not c.six and c.targets and c.targets[id])
						or (buyer.crafted_items and buyer.crafted_items[id])
						or (not search_build and (o.mult or 0) >= 1)) then return false end
			end
		end
	end
	if sp and not sp.aug_pinned and can_socket then
		for _, sc in ipairs(sp.scrolls or {}) do
			if not sc.is_curse and B.scroll_fits(sc, st) and (sc.top_scroll or (sc.extra_charge and (st.sabre_socket or 0) > 0)) then return false end
		end
	end
	return open
end

function B.search_before_purchase(p, money)
	local c = shop.strategy
	local meta = B.bp_plan()
	local priority = ui.roll_priority and ui.roll_priority:Get() or 0
	local sp = shop.specials
	if not p or priority == 0 or not (c and meta and sp and sp.reroll_ready and B.roll_enabled(sp.reroll, money))
		or c.spike or shop.save_target or p.pinned or p.signature_aug or p.top_scroll or TOOL_GOLD[p.item]
		or not B.underbuilt(money) then return false end
	if sp.reroll > 0 and (priority < 2 or money - sp.reroll < (p.price or p.cost or 0)) then return false end
	if priority == 2 and p.kind == "scroll" then return not p.extra_charge and not sp.aug_pinned end
	if not p.item or (p.kind and p.kind ~= "offer") or (p.cost or 0) < money * 0.60
		or not B.is_cap_item(p.item) or p.pinned or p.is_upgrade or p.is_boots_upgrade or p.is_ach_relic
		or p.is_ach_relic_part or p.is_good_souvenir or p.signature_aug or p.strategy == "dodge"
		or p.item == "item_cyclone" or p.item == "item_wind_waker" or B.wanted(p.item)
		or p.item == c.finish or (ITEM_DATA[p.item] or {}).boots then return false end
	local meta_index = {}
	if c.six then
		if B.plan_rank(c, p) > 0 then return false end
	else
		for _, id in ipairs(meta.items or {}) do
			meta_index[id] = true
			if id == p.item or B.is_part_of(p.item, id) then return false end
		end
	end
	for _, o in ipairs(shop.picked or {}) do
		local item = (o.live or o).item
		if item and ((c.six and c.six.by[item]) or (not c.six and meta_index[item])) then return false end
	end
	return true
end

function B.can_reroll(money, life, want_max_life)
	if not (ui.auto_reroll and ui.auto_reroll:Get()) then return false, nil end
	if buyer.reroll_blocked then return false, nil end
	local final_s = B.is_final_shop()
	local counts = shop.counts or {}
	for _, o in ipairs(shop.offers or {}) do
		if not o.defer and o.pinned and o.item and o.parts and o.slot ~= nil and not B.NEVER_BUY[o.item]
			and B.plan_allows(shop.strategy, o) and not B.route_blocked(shop.strategy, o, shop.counts) then
			local k = (o.item or "?") .. ":" .. tostring(o.slot or 0)
			if not buyer.skip[k] and not B.already_owned(o) then
				local need_g = math.max(o.cost or 0, o.parts_sum or 0)
				local owned_all = math.max(B.card_part_counts(o), B.effective_owned_parts(o, counts))
				local has_pair = B.owned_pair_upgrade(o.item, counts, shop.view) ~= nil
				if need_g > 0 and money >= need_g and ((o.mult or 0) >= 0.80 or o.is_ach_relic or o.is_ach_relic_part)
					and B.cap_allows(o.item, owned_all, shop.state, o.is_core, o.cost, has_pair, true)
					and B.all_parts_buyable(o) and B.slots_can_fit(o) then
					return false, nil
				end
			end
		end
	end
	if not final_s and shop.save_target and shop.save_target.kind ~= "craft" and not shop.save_target.pinned then
		return false, nil
	end
	local sp = shop.specials
	if not (sp and sp.reroll_ready and sp.reroll ~= nil and sp.reroll_panel and sp.reroll_panel:IsValid()) then
		return false, nil
	end
	local cost = sp.reroll
	if not B.roll_enabled(cost, money) then return false, nil end
	if not final_s and ui.roll_payment:Get() == 0 and shop.save_target and not shop.save_target.pinned then return false, nil end
	local st = shop.state
	local cap_n = B.owned_cap_count(st)
	local phase = B.build_phase(st, shop.view)
	local paid = buyer.rerolls or 0
	local has_open_sockets = st and (st.empty_sockets or 0) > 0 and not (B.sockets_full_sig and B.sockets_full_sig == B.inv_signature())
	local pinned_offers, unpinned_offers, pinned_need = 0, 0, 0
	local has_good_unpinned = false
	for _, o in ipairs(shop.offers or {}) do
		if o.item then
			if o.pinned then
				pinned_offers = pinned_offers + 1
				pinned_need = pinned_need + math.max(o.cost or 0, o.parts_sum or 0)
			else
				unpinned_offers = unpinned_offers + 1
				if not o.defer and B.plan_allows(shop.strategy, o) and (B.plan_rank(shop.strategy, o) > 0 or o.is_core or (o.mult or 0) >= 1.00) and o.aug_fit ~= "curse" and not B.already_owned(o) then
					has_good_unpinned = true
				end
			end
		end
	end
	local aug_pinned = sp.aug_pinned == true
	if cost == 0 then
		if (buyer.free_rerolls or 0) >= 6 then return false, nil end
		local search_build = not final_s and B.underbuilt(money)
		if not final_s and (ui.roll_payment:Get() == 0 or search_build) then
			if B.free_search_ok(sp, st, has_open_sockets, search_build) then return true, 0 end
			return false, nil
		end
		if unpinned_offers == 0 and (aug_pinned or not has_open_sockets) then return false, nil end
		if final_s then return true, 0 end
		local any_buyable_now = false
		for _, o in ipairs(shop.offers or {}) do
			if o.item and not o.pinned then
				local need = math.max(o.cost or 0, o.parts_sum or 0)
				if o.defer or (need > 0 and money >= need) then any_buyable_now = true break end
			end
		end
		local aug_use = has_open_sockets and not aug_pinned
		if not any_buyable_now and not aug_use then return false, nil end
		if pinned_offers >= 2 and unpinned_offers <= 1 and not (phase == "affixes" and aug_use) then
			return false, nil
		end
		if has_good_unpinned and not final_s then return false, nil end
		return true, 0
	end
	buyer.visit_money = buyer.visit_money or money
	local reserve = 0
	if life and life.price and B.life_urgent(life) then reserve = life.price end
	if not final_s and shop.strategy and shop.strategy.six then
		local p = shop.strategy.six
		reserve = reserve + math.max(p.reserve or 0, p.finish and p.finish.amount or 0)
	end
	if (money - cost) < reserve then
		return false, nil
	end
	if (not final_s and (money < 1200 or (money - cost) < 750))
		or (final_s and (money < 650 or (money - cost) < 400)) then
		return false, nil
	end
	if unpinned_offers == 0 then
		if not (has_open_sockets and not aug_pinned and money >= (final_s and 1800 or 3600)) then
			return false, nil
		end
	elseif pinned_offers >= 2 then
		local hunting_scroll = phase == "affixes" and has_open_sockets and not aug_pinned and money >= 3200
		local rich_surplus = (final_s and money >= 1800)
			or (money >= math.max(7000, pinned_need + 2200) and (money - cost) >= 3500)
		if not hunting_scroll and not rich_surplus then
			return false, nil
		end
	end
	if not final_s then
		for _, cr in ipairs(sp.crafts or {}) do
			if not cr.defer and B.plan_allows(shop.strategy, cr) and cr.cost and cr.cost > 0 and money < cr.cost + 900 then
				return false, nil
			end
		end
		if shop.save_target and shop.save_target.cost and shop.save_target.cost > money then
			local gap = shop.save_target.cost - money
			if gap <= 1200 or (money >= shop.save_target.cost * 0.45 and money < 6000) then
				return false, nil
			end
		end
		local last_life = want_max_life and life and (life.filled or 0) <= 1
		if last_life and life.price and money < life.price
			and money >= life.price * 0.72 and (life.price - money) <= 1100 then
			return false, nil
		end
	end
	if final_s then
		if money >= 650 and cost <= money * 0.45 and money - cost >= 400 then
			return true, cost
		end
		return false, nil
	end
	if phase == "affixes" and has_open_sockets then
		local max_ap = money >= 9000 and 8 or 4
		if money >= 1600 and paid < max_ap and cost <= math.min(900, money * 0.16) and (money - cost) >= 900 then
			return true, cost
		end
		if money < 2400 then return false, nil end
	elseif cap_n >= B.max_items_cap() and money < 2400 then
		return false, nil
	end
	if st and (st.free or 0) <= 0 and (st.bp_free or 0) <= 0 and phase ~= "affixes" and money < 4200 then
		return false, nil
	end
	if ACH and ACH.relic_mode and ACH.relic_mode() and pinned_offers < 2 and unpinned_offers >= 2 then
		local has_relic_shown = false
		for _, o in ipairs(shop.offers or {}) do
			if o.is_ach_relic then has_relic_shown = true break end
		end
		if not has_relic_shown and money >= 2600 and paid < 5 and cost <= math.min(600, money * 0.14) and (money - cost) >= 1800 then
			return true, cost
		end
	end
	local all_weak = unpinned_offers >= 2
	for _, o in ipairs(shop.offers or {}) do
		if not o.pinned and (o.is_core or (o.mult or 0) >= 0.96) and o.aug_fit ~= "curse" then
			all_weak = false
			break
		end
	end
	if money < 11000 and not all_weak then return false, nil end
	if money >= 18000 then
		if paid < 12 and cost <= math.min(2400, money * 0.12) and (money - cost) >= 6500 then return true, cost end
	elseif money >= 11000 then
		if paid < 8 and cost <= math.min(1600, money * 0.14) and (money - cost) >= 4800 then return true, cost end
	elseif money >= 7000 then
		if paid < 6 and cost <= math.min(1200, money * 0.16) and (money - cost) >= 3400 then return true, cost end
	elseif money >= 4500 then
		if paid < 4 and cost <= math.min(800, money * 0.14) and (money - cost) >= 2600 then return true, cost end
	elseif money >= 2800 then
		if paid < 3 and cost <= math.min(500, money * 0.13) and (money - cost) >= 1700 then return true, cost end
	elseif money >= 1400 and unpinned_offers >= 2 and (all_weak or (st and (st.real_items or 0) <= 2)) then
		local max_p = all_weak and 2 or 1
		if paid < max_p and cost <= math.min(220, money * 0.12) and (money - cost) >= 1000 then return true, cost end
	end
	return false, nil
end
