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
		or ACH.is_target_relic(name) or B.target_relic_part(name, counts) then return false end
	for _, r in ipairs(p.slots or {}) do
		if not r.done and (B.same_item(name, r.id) or B.is_part_of(name, r.id, nil, counts)) then return false end
	end
	for _, id in ipairs(plan().items or {}) do
		if B.same_count(counts, id) == 0 and (B.same_item(name, id) or B.is_part_of(name, id, nil, counts)) then return false end
	end
	for _, o in ipairs(offers or {}) do
		if o.item and o.pinned and (B.same_item(name, o.item) or B.is_part_of(name, o.item)) then return false end
	end
	for _, o in ipairs(shop.picked or {}) do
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
			if slot and parent then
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
	local st_item = shop.save_target and shop.save_target.kind ~= "craft" and shop.save_target.item or nil
	local st_cost = shop.save_target and shop.save_target.cost or 0
	local active_started, active_next_need = nil, 0
	if not final_s then
		for _, o in ipairs(shop.offers or {}) do
			if o.item and o.parts and B.count_owned(o.item) == 0 then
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
		if not o.defer and o.parts and #o.parts >= 2 and o.slot ~= nil and not buyer.skip[k] and not B.excluded(o.item) and B.count_owned(o.item) == 0 then
			local owned_n, owned_real, _, non_rec_miss = B.card_part_counts(o)
			local is_curse_noncore = (o.aug_fit == "curse") and not o.is_core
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
			local worth_craft = allowed_by_cap and (not is_curse_noncore) and (
				(owned_real > 0 and (o.mult or 0) >= 0.82)
				or (cur_cap < cap and o.is_core)
				or (cur_cap < cap - 1 and (o.mult or 0) >= 1.15 and (o.gain or 0) > lam * (o.cost or 0) * 0.95)
				or (cur_cap < cap and is_save_card)
			)
			local need_all = math.max(o.cost or 0, o.parts_sum or 0)
			if worth_craft and non_rec_miss > 0 and need_all > money then
				local slot_ok = (non_rec_miss == 1 and owned_n > 0) or (free_tot >= 2)
				if slot_ok then
					local pt = B.next_unowned_part(o, nil, money)
					if pt and not pt.recipe and (pt.price or 0) > 0 and (pt.price or 0) <= money and not B.excluded(pt.item) and not B.NEVER_BUY[pt.item] then
						local pk = k .. ":p" .. tostring(pt.index)
						if not buyer.skip[pk] and B.can_start_part(o, pt, owned_real, cur_cap, cap, free_tot, money, need_all, st_item, final_s) then
							local sc = (is_save_card and 2600 or 0)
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

function B.trident_target(v, tgt)
	tgt = tgt or "item_dc_trident"
	if B.count_owned(tgt) > 0 then return false end
	if B.plan_index(tgt) then return true end
	for _, p in ipairs((ITEM_DATA[tgt] or {}).parts or {}) do
		if p:find("^item_recipe_") and B.count_owned(p) > 0 then return true end
	end
	if buyer.crafted_items and buyer.crafted_items[tgt] then return true end
	for _, o in ipairs(shop.offers or {}) do
		if o.item == tgt and o.pinned then return true end
	end
	return false
end

function B.dual_blocks_trident(name, v)
	if not name then return false end
	for tgt, set in pairs(B.DISASM_FOR) do
		if set[name] and B.trident_target(v, tgt) then
			if not B.DUAL_SWORDS[name] then return not B.part_wanted(name), tgt end
			return not B.plan_index(name), tgt
		end
	end
	return false
end

function B.eats_reserved(name, v)
	if name and B.DUAL_SWORDS[name] and (B.count_owned("item_dc_trident") > 0 or B.count_owned("item_trident") > 0) then return true, "item_dc_trident" end
	if name and (name == "item_yasha" or name == "item_sange" or name == "item_kaya")
		and (B.count_owned("item_dc_trident") > 0 or B.count_owned("item_trident") > 0) then
		for _, o in ipairs({"item_yasha", "item_sange", "item_kaya"}) do
			if o ~= name and B.count_owned(o) > 0 then return true, "item_dc_trident" end
		end
	end
	local d = name and ITEM_DATA[name]
	if not (d and d.parts) then return false end
	for tgt, set in pairs(B.DISASM_FOR) do
		local td = ITEM_DATA[tgt]
		if name ~= tgt and not set[name] and td and td.parts then
			local hit = false
			for _, p in ipairs(td.parts) do
				if p == name then hit = false break end
				if not hit and not p:find("^item_recipe_") then
					for _, q in ipairs(d.parts) do
						if q == p then hit = B.count_owned(p) > 0 break end
					end
				end
			end
			if hit and B.trident_target(v, tgt) then return true, tgt end
		end
	end
	return false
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

function B.disassemble_duals_for_trident(t)
	local hero = Heroes.GetLocal()
	local player = Players and Players.GetLocal and Players.GetLocal() or nil
	if not (hero and player and Entity.IsAlive(hero)) then return false end
	local free = B.free_total_slots()
	local v = shop.view or B.stats_view()
	buyer.disasm = buyer.disasm or {}
	for slot = 0, 8 do
		local it = NPC.GetItemByIndex(hero, slot)
		local nm = it and Ability.GetName(it)
		local blk, tgt = B.dual_blocks_trident(nm, v)
		local need = blk and B.DISASM_FOR[tgt][nm]
		local why = blk and (need == true or B.count_owned(need) == 0) and (B.missing_parts(tgt, nm) > 0 and "missing part" or free < 1 and "no free slot"
			or gold() - (ui.max_lives:Get() and not buyer.skip["life:0"] and shop.specials and shop.specials.life and shop.specials.life.price or 0) < B.finish_cost(tgt, nm) and "gold"
			or not (B.missing_parts(tgt, nm) == 0 and B.recipe_owned(tgt)) and B.slot_aug_worth(slot, nm, v) > 300 and "socket worth" or "ok")
		if why and why ~= "ok" then
			buyer.disasm_note = buyer.disasm_note or {}
			if t >= (buyer.disasm_note[nm .. why] or 0) then
				buyer.disasm_note[nm .. why] = t + 30
				Log.Write("[Build] shop: keep " .. nm .. " for " .. tgt .. ": " .. why)
			end
		end
		if why == "ok" then
			local ok_d, can_d = pcall(Item.IsDisassemblable, it)
			local key = Entity.GetIndex(it)
			local rec = buyer.disasm[key] or {at = 0, n = 0}
			buyer.disasm[key] = rec
			if not (ok_d and can_d == false) and rec.n < 3 and t >= rec.at then
				rec.at, rec.n = t + 2.0, rec.n + 1
				local issuer = Enum.PlayerOrderIssuer and Enum.PlayerOrderIssuer.DOTA_ORDER_ISSUER_PASSED_UNIT_ONLY or 3
				if pcall(Player.PrepareUnitOrders, player, Enum.UnitOrder.DOTA_UNIT_ORDER_DISASSEMBLE_ITEM, nil, Vector(0, 0, 0), it, issuer, hero, false, false, false, true, "dc_build") then
					Log.Write("[Build] shop: disassemble " .. nm .. " for " .. (tgt:gsub("^item_", ""):gsub("^dc_", "")))
					return true
				end
			end
		end
	end
	return false
end

function B.unlock_reserved_parts(t, only)
	local hero = Heroes.GetLocal()
	local player = Players and Players.GetLocal and Players.GetLocal() or nil
	if not (hero and player and Entity.IsAlive(hero)) then return false end
	local inv, have = {}, {}
	for slot = 0, 14 do
		local it = NPC.GetItemByIndex(hero, slot)
		local nm = it and Ability.GetName(it)
		if nm then
			inv[#inv + 1] = {it, nm}
			have[nm] = true
		end
	end
	buyer.unlock = buyer.unlock or {}
	local found = false
	for tgt in pairs(only and {[only] = true} or B.DISASM_FOR) do
		local td = ITEM_DATA[tgt]
		if td and td.parts and (not only or only == tgt) and not have[tgt] then
			local rk = (tgt:gsub("^item_", ""):gsub("^dc_", ""))
			local full, part = true, {}
			for _, p in ipairs(td.parts) do
				if p:find("^item_recipe_") then
					local rec = have[p] == true
					for nm in pairs(have) do
						if not rec and nm:find("^item_recipe_") and nm:sub(-#rk) == rk then rec = true end
					end
					full = full and rec
				else
					part[p] = true
					full = full and have[p] == true
				end
			end
			if full then
				for _, e in ipairs(inv) do
					local it, nm = e[1], e[2]
					local ok_l, lk = pcall(Item.IsCombineLocked, it)
					if part[nm] and ok_l and lk then
						found = true
						local key = Entity.GetIndex(it)
						local rec = buyer.unlock[key] or {at = 0, n = 0}
						buyer.unlock[key] = rec
						if rec.n < 4 and t >= rec.at then
							rec.at, rec.n = t + 1.0, rec.n + 1
							local issuer = Enum.PlayerOrderIssuer and Enum.PlayerOrderIssuer.DOTA_ORDER_ISSUER_PASSED_UNIT_ONLY or 3
							local ord = Enum.UnitOrder.DOTA_UNIT_ORDER_SET_ITEM_COMBINE_LOCK or 32
							local sent = false
							local hud = rec.n > 2 and Panorama.GetPanelByName("DotaHud", false)
							if hud and hud:IsValid() then
								local ok_r, r = pcall(Engine.RunScript, string.format("try{Game.PrepareUnitOrders({OrderType:%d,AbilityIndex:%d,TargetIndex:0,UnitIndex:%d,OrderIssuer:%d,Queue:false,ShowEffects:false});}catch(e){$.Msg('dc unlock: '+e)}", math.floor(ord), math.floor(key), math.floor(Entity.GetIndex(hero)), math.floor(issuer)), hud)
								sent = ok_r and r ~= false
							else
								sent = pcall(Player.PrepareUnitOrders, player, ord, nil, Vector(0, 0, 0), it, issuer, hero, false, false, false, true, "dc_build")
							end
							if sent then
								Log.Write("[Build] shop: unlock combine " .. nm .. " for " .. tgt)
							else
								Log.Write("[Build] shop: unlock combine FAILED " .. nm .. " for " .. tgt)
							end
						end
					end
				end
			end
		end
	end
	return found
end

