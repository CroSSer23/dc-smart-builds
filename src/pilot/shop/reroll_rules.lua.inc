function B.already_owned(o)
	return B.sword_redundant(o.item, shop.counts) or B.count_owned(o.item) > 0 and not B.needs_copy(shop.strategy, o.item, shop.counts)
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
