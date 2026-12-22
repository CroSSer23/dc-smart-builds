function B.direct_parts(hero, parent)
	local d = parent and ITEM_DATA[parent]
	if not hero or not (ui.sell_weak and ui.sell_weak:Get()) or not (d and d.parts) or B.same_count(shop.counts or {}, parent) > 0 then return nil end
	local rows = {}
	for slot = 0, 8 do
		local item = NPC.GetItemByIndex(hero, slot)
		local name = item and Entity.IsEntity(item) and Ability.GetName(item)
		if name and B.is_raw_component(name) and B.is_cap_item(name, item) and not name:find("^item_recipe_")
			and B.is_part_of(name, parent) and not B.wanted(name) then
			local idx = Entity.GetIndex(item)
			if idx and idx > 0 then rows[#rows + 1] = {hero = hero, item = item, idx = idx, name = name, parent = parent} end
		end
	end
	return rows
end

function B.spare_part(row, c, counts, offers)
	local p = c and c.six
	local name = row.name
	if not (p and counts) or B.same_count(counts, row.parent) < 1 or B.same_count(counts, name) < 1 or B.wanted(name)
		or B.target_relic(name) or B.target_relic_part(name, counts) then return false end
	for _, r in ipairs(p.slots or {}) do
		if not r.done and (B.same_item(name, r.id) or B.is_part_of(name, r.id, nil, counts)) then return false end
	end
	for _, id in ipairs(plan().items or {}) do
		if B.same_count(counts, id) == 0 and (B.same_item(name, id) or B.is_part_of(name, id, nil, counts)) then return false end
	end
	for _, o in ipairs(offers or {}) do
		if o.item and (o.pinned or o.manual_pin) and (B.same_item(name, o.item) or B.is_part_of(name, o.item)) then return false end
	end
	for _, entry in ipairs(shop.picked or {}) do
		local o = entry.live or entry
		if o.item and (B.same_item(name, o.item) or B.is_part_of(name, o.item)) then return false end
	end
	return true
end

function B.sell_spare_part(t)
	local rows = buyer.direct_parts
	if not rows or not next(rows) or not (ui.sell_weak and ui.sell_weak:Get()) or buyer.sale_blocked or buyer.sale or buyer.active
		or buyer.socket or buyer.tool_job or buyer.pending_tool or B.socket_move then return false end
	local hero = Heroes.GetLocal()
	local player = Players and Players.GetLocal and Players.GetLocal() or nil
	if not (hero and player and Entity.IsEntity(hero) and Entity.IsAlive(hero)) then return false end
	local view
	for idx, row in pairs(rows) do
		if hero ~= row.hero or row.visit ~= buyer.visit or not Entity.IsEntity(row.item) then
			rows[idx] = nil
		elseif B.spare_part(row, shop.strategy, shop.counts, shop.offers) then
			local slot, parent
			for i = 0, 8 do
				local item = NPC.GetItemByIndex(hero, i)
				if item and B.same_item(Ability.GetName(item), row.parent) then parent = true end
				if item == row.item and Entity.GetIndex(item) == idx and Ability.GetName(item) == row.name then slot = i end
			end
			if slot and parent and not (B.extract_locks and B.extract_locks[idx]) then
				if view == nil then view = B.read_grid and B.read_grid(true) or false end
				local empty = false
				for _, cell in ipairs(view and view.cells or {}) do
					if cell.slot == slot then
						empty = type(cell.sockets) == "table" and #cell.sockets > 0
						for _, sock in ipairs(cell.sockets or {}) do
							if not sock.empty then empty = false break end
						end
						break
					end
				end
				if empty then
					local ok_all, all = pcall(Abilities.GetAll)
					empty = ok_all and type(all) == "table"
					for _, ab in ipairs(empty and all or {}) do
						if Entities.Contains(ab) and (Ability.GetName(ab) or ""):find("^item_dark_carnival_affix_") and Entity.GetOwner(ab) == row.item then
							empty = false
							break
						end
					end
				end
				if empty then
					local raw, _, sizes, ids = B.AUG.read_affix_manager(B.game_mode())
					empty = sizes[idx] ~= nil and not next(ids[idx] or {}) and not next(raw[idx] or {})
				end
				if empty and NPC.GetItemByIndex(hero, slot) == row.item then
					local sell_ord = Enum.UnitOrder and Enum.UnitOrder.DOTA_UNIT_ORDER_SELL_ITEM or 17
					local issuer = Enum.PlayerOrderIssuer and Enum.PlayerOrderIssuer.DOTA_ORDER_ISSUER_PASSED_UNIT_ONLY or 3
					buyer.sale = {item = row.item, idx = idx, hero = hero, visit = buyer.visit, started = t, poll = t + 0.10,
						card = row.parent, nm = row.name, spare = true}
					local ok, accepted = pcall(Player.PrepareUnitOrders, player, sell_ord, nil, Vector(0, 0, 0), row.item, issuer, hero, false, false, false, true, "dc_build")
					if ok and accepted ~= false then
						Log.Write("[Build] Продаю лишнюю часть " .. row.name .. " после покупки " .. row.parent)
						return true
					end
					buyer.sale, buyer.sale_blocked = nil, true
					return false
				end
			end
		end
	end
	return false
end

function B.can_start_part(o, part, owned, used, cap, free, money, cost, target, final)
	if owned > 0 or o.is_boots_upgrade or o.is_ach_relic or o.is_ach_relic_part then return true end
	if part.price < 1200 and (used >= cap - 1 or (not final and money < cost * 0.36)) then return false end
	if part.price >= 900 or not B.is_raw_component(part.item) then return true end
	return not final and o.pinned and o.item == target and not o.defer and o.aug_fit ~= "curse"
		and used <= 3 and free >= 3 and money >= math.max(420, cost * 0.36)
		and part.price >= 300 and B.part_priority(part) >= 0
end

function B.can_reserve_part(o, final_s)
	if o.pinned or final_s or not (ui.auto_pin and ui.auto_pin:Get()) then return true end
	local n = 0
	for _, card in ipairs(shop.offers or {}) do
		if card.slot ~= nil and card.pinned then n = n + 1 end
	end
	return n < 3
end

function B.pick_partial_craft(money)
	local free_tot = B.free_total_slots()
	if free_tot <= 0 then return nil, nil end
	local cap = B.max_items_cap()
	local cur_cap = B.owned_cap_count(shop.state)
	local crafts = shop.specials and shop.specials.crafts or {}
	if #crafts > 0 and not buyer.craft_disabled then
		for _, cr in ipairs(crafts) do
			local ck = (cr.item or cr.kind or "?") .. ":" .. tostring(cr.slot or cr.index or 0)
			if not buyer.skip[ck] and cr.cost and cr.cost >= 0 and (cur_cap >= cap - 1 or money < cr.cost + 1200) then
				return nil, nil
			end
		end
	end
	local lam = shop.lambda or 0.90
	local final_s = B.is_final_shop and B.is_final_shop() or false
	if final_s and (shop.state and shop.state.free or 0) <= 0 then return nil, nil end
	local st_item = shop.save_target and shop.save_target.kind ~= "craft" and shop.save_target.item or nil
	local st_cost = shop.save_target and shop.save_target.cost or 0
	local active_started, active_next_need = nil, 0
	if not final_s then
		for _, o in ipairs(shop.offers or {}) do
			if o.item and not o.defer and o.parts and B.plan_allows(shop.strategy, o) and not B.already_owned(o) then
				local _, or_n, miss_n = B.card_part_counts(o)
				local is_st = (or_n > 0) or (buyer.crafted_items ~= nil and buyer.crafted_items[o.item] == true)
				local is_tgt = st_item ~= nil and o.item == st_item and (o.pinned or o.is_core or B.plan_index(o.item) ~= nil)
				if miss_n > 0 and (is_st or is_tgt) and (not active_started or is_st) then
					local np = B.next_unowned_part(o, nil, nil)
					active_started, active_next_need = o, (np and np.price) or o.cost or 0
				end
			end
		end
	end
	local protect_save = (not final_s) and (
		(active_started ~= nil and (active_next_need <= 0 or money >= active_next_need * 0.45))
		or (st_item ~= nil and st_cost > 0 and money >= st_cost * 0.40
			and (shop.save_target.pinned == true or shop.save_target.is_core == true or B.plan_index(st_item) ~= nil))
	)
	local best_offer, best_part, best_score
	for _, o in ipairs(shop.offers or {}) do
		local k = (o.item or "?") .. ":" .. tostring(o.slot or 0)
		if not o.defer and o.parts and #o.parts >= 2 and o.slot ~= nil and not buyer.skip[k] and not B.excluded(o.item) and not B.already_owned(o)
			and B.partial_useful(shop.strategy, o, money, final_s) and B.can_reserve_part(o, final_s)
			and not B.purchase_block(o.item) and B.allow_partial_aura(o, money) then
			local owned_n, owned_real, _, non_rec_miss = B.card_part_counts(o)
			local is_curse_noncore = (o.aug_fit == "curse") and not o.is_core
			local is_relic = o.aug_fit ~= "curse" and (o.is_ach_relic or o.is_ach_relic_part) or false
			local is_save_card = (st_item ~= nil and o.item == st_item) or (active_started ~= nil and o.item == active_started.item)
			if protect_save and not is_save_card and owned_real == 0 and not o.is_core
				and not (o.is_ach_relic and not (shop.save_target and shop.save_target.is_ach_relic)) then
			else
			local full_item_c = B.item_cost(o.item, o.cost or 0)
			local raw_held = 0
			if cur_cap >= cap - 1 and owned_real == 0 and shop.counts then
				for on, cnt in pairs(shop.counts) do
					if cnt > 0 and B.is_cap_item(on) and B.is_raw_component(on) and not (ITEM_DATA[on] and ITEM_DATA[on].boots) then
						raw_held = raw_held + cnt
					end
				end
			end
			local fresh_5_ok = (cur_cap < cap - 1) or (owned_real > 0) or (raw_held == 0 and full_item_c >= 3200 and (o.is_core or is_save_card))
			local allowed_by_cap = ((cur_cap < cap) and fresh_5_ok)
				or (owned_real > 0)
				or (o.is_boots_upgrade and owned_n > 0)
				or (is_relic and free_tot >= 1)
			local worth_craft = allowed_by_cap and (not is_curse_noncore) and (
				is_relic
				or (owned_real > 0 and (o.mult or 0) >= (final_s and 0.60 or 0.82))
				or (cur_cap < cap and o.is_core)
				or (cur_cap < cap - 1 and (o.mult or 0) >= 1.15 and (o.gain or 0) > lam * (o.cost or 0) * 0.95)
				or (cur_cap < cap and is_save_card)
			)
			local need_all = math.max(o.cost or 0, o.parts_sum or 0)
			local can_start = owned_real > 0 or is_relic or final_s or (o.part_net or 0) > 0
				or (o.item == st_item and B.pinned_start(o, money, need_all, cur_cap, free_tot))
			if can_start and worth_craft and non_rec_miss > 0 and need_all > money then
				local slot_ok = (non_rec_miss == 1 and owned_n > 0) or (is_relic and o.is_ach_relic) or (free_tot >= 2)
				if slot_ok then
					local pt = B.next_unowned_part(o, nil, money)
					if pt and not pt.recipe and (pt.price or 0) > 0 and (pt.price or 0) <= money and not B.excluded(pt.item) and not B.NEVER_BUY[pt.item]
						and B.spend_allowed(shop.strategy, o, money, pt.price) then
						local pk = k .. ":p" .. tostring(pt.index)
						if not buyer.skip[pk] and B.can_start_part(o, pt, owned_real, cur_cap, cap, free_tot, money, need_all, st_item, final_s) then
							local sc = (is_save_card and 2600 or 0)
								+ (is_relic and (o.is_ach_relic and 4200 or 1600) or 0)
								+ (o.is_core and 2600 or 0)
								+ (o.pinned and 1200 or 0)
								+ owned_real * 1100 + owned_n * 400
								+ (o.mult or 0) * 800
								+ B.part_priority(pt) * 0.15
								- (need_all - money) * 0.10
							if not best_score or sc > best_score then
								best_offer, best_part, best_score = o, pt, sc
							end
						end
					end
				end
			end
			end
		end
	end
	return best_offer, best_part
end

function B.slot_aug_worth(slot, nm, v)
	local gview = B.read_grid and B.read_grid(true) or nil
	local best = 0
	for _, cell in ipairs(gview and gview.cells or {}) do
		if cell.slot == slot then
			for _, sock in ipairs(cell.sockets or {}) do
				if not sock.empty then
					best = math.max(best, (augment_worth({ability = sock.ability or "", title = sock.title, rarity = sock.rarity or 1, lines = sock.lines or {}}, nm, hero_profile(v), v)))
				end
			end
		end
	end
	return best
end

function B.finish_cost(tgt, nm)
	local inside = {}
	for _, p in ipairs((ITEM_DATA[nm] or {}).parts or {}) do inside[p] = true end
	local cost = 0
	for _, p in ipairs((ITEM_DATA[tgt] or {}).parts or {}) do
		if not inside[p] and B.count_owned(p) == 0 and (p:find("^item_recipe_") or B.missing_parts(tgt, nm) > 0) then cost = cost + ((ITEM_DATA[p] or {}).c or 0) end
	end
	return cost
end

function B.missing_parts(tgt, nm)
	local inside = {}
	for _, p in ipairs((ITEM_DATA[nm] or {}).parts or {}) do inside[p] = true end
	local hero = Heroes.GetLocal()
	local seen_self = false
	for slot = 0, 8 do
		local it = hero and NPC.GetItemByIndex(hero, slot)
		local on = it and Ability.GetName(it)
		if on == nm and not seen_self then seen_self = true
		elseif on then
			inside[on] = true
			if B.DUAL_SWORDS[on] then
				for _, p in ipairs((ITEM_DATA[on] or {}).parts or {}) do inside[p] = true end
			end
		end
	end
	local n = 0
	for _, p in ipairs((ITEM_DATA[tgt] or {}).parts or {}) do
		if not inside[p] and not p:find("^item_recipe_") then n = n + 1 end
	end
	return n
end

function B.recipe_owned(tgt)
	for _, p in ipairs((ITEM_DATA[tgt] or {}).parts or {}) do
		if p:find("^item_recipe_") and B.count_owned(p) == 0 then return false end
	end
	return true
end
