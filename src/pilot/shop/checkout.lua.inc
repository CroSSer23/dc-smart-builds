	if buyer.direct_parts and B.sell_spare_part(t) then
		buyer.next = t + 0.25
		return
	end
	if buyer.active then
		local act = buyer.active
		local function pin_partial(offer)
			buyer.crafted_items = buyer.crafted_items or {}
			buyer.crafted_items[act.item] = true
			if not (ui.auto_pin and ui.auto_pin:Get() and not offer.pinned and offer.slot ~= nil) then return false end
			if not B.send_lock_item(offer.slot, offer.item, true) then return false end
			offer.pinned = true
			buyer.pin_tries = buyer.pin_tries or {}
			buyer.pin_tries[string.format("slot:%d:%s:1", math.floor(offer.slot), offer.item)] = 1
			shop.next = 0
			buyer.pin_next = t + 0.45
			return true
		end
		force_read_shop(t, true)
		if B.count_owned(act.item) > act.before_count then
			Log.Write(string.format("[Build] Собрано полностью: %s (%.1fs, free %d)", tostring(act.item), t - (act.started or t), B.free_total_slots()))
			buyer.active = nil
			B.sockets_full_sig = nil
			buyer.next = t + 0.35
			return
		end
		local offer = B.find_offer(act.slot, act.item)
		if act.manual_pin and offer and not B.keep_pin(offer) then
			buyer.active = nil
			return
		end
		if not offer then
			Log.Write("[Build] Карточка завершена/закрыта: " .. tostring(act.item))
			buyer.active = nil
			buyer.next = t + 0.35
			return
		end
		if act.last_part_idx ~= nil and t < (act.wait_ui_until or 0) then
			for _, pt in ipairs(offer.parts or {}) do
				if pt.index == act.last_part_idx and not pt.owned then
					buyer.next = t + 0.25
					return
				end
			end
			act.last_part_idx = nil
		end
		local next_part = B.next_unowned_part(offer, act.last_part_idx, act.partial and money or nil)
		if not next_part then
			local still_missing = act.partial and B.next_unowned_part(offer, nil, nil) or nil
			if still_missing then
				if pin_partial(offer) then
					Log.Write(string.format("[Build] Куплена часть %s — закрепили карточку для докрафта (осталось %d)",
						(act.item or "?"):gsub("^item_", ""), math.floor(money)))
				end
			elseif not act.partial then
				Log.Write("[Build] Все части куплены: " .. tostring(act.item))
			end
			buyer.active = nil
			buyer.next = t + 0.50
			return
		end
		if next_part.price and next_part.price > money then
			Log.Write(string.format("[Build] Не хватило золота дособрать %s (%s стоит %d, есть %d) — закрепляем",
				tostring(act.item), tostring(next_part.item), math.floor(next_part.price), math.floor(money)))
			pin_partial(offer)
			buyer.skip[pick_key(offer)] = true
			buyer.active = nil
			return
		end
		if t - act.started > 18 then
			Log.Write("[Build] Таймаут сборки карточки " .. tostring(act.item))
			buyer.skip[pick_key(offer)] = true
			buyer.active = nil
			return
		end
		buyer.key = pick_key(offer)
		buyer.last_part_name = next_part.item or ("part#" .. tostring(next_part.index))
		local ok_s, sent, mode = send_purchase(offer, buyer.way, next_part)
		if mode == "wait_lock" then return end
		if ok_s and sent then
			act.last_part_idx = sent.index
			act.price = sent.price
			buyer.last_mode = mode
			buyer.gold, buyer.shop_sig = money, B.shop_signature()
		else
			buyer.skip[buyer.key] = true
			buyer.active = nil
		end
		return
	end

	if not buyer.plan_logged then
		local tries = buyer.zero_gold_tries or 0
		if tries < 2 and (money == 0 or #(shop.offers or {}) == 0) then
			cached["Currency"], cached["ShopFrame"], cached["BasicItemsContainer"], B._gold_zero_until, shop.read_t = nil, nil, nil, nil, nil
			force_read_shop(t)
			money = gold()
			if money == 0 or #(shop.offers or {}) == 0 then
				buyer.zero_gold_tries = tries + 1
				buyer.next = t + 0.55
				return
			end
		end
	end
	force_read_shop(t)
	money = shop.money or gold()
	if money > 0 and not buyer.visit_money then buyer.visit_money = money end
	if work then work.planned, work.money = true, money end
	log_shop_plan(money)

	local cur_sig = B.inv_signature()
	local final_s = B.is_final_shop()
	if final_s and (buyer.socket or B.socket_move or B.final_unplaced) and B.final_step(t, money, pick_key) then return end
	local sh_act = __require("assets.dc_shared")
	local life = shop.specials and shop.specials.life
	if life and type(life.filled) == "number" then
		sh_act.wr_life, sh_act.wr_life_at = life.filled, GameRules.GetGameTime()
	end
	local life_key = life and pick_key(life) or "life:0"
	local want_life_prio = B.want_life_priority(life)
	local want_max_life = want_life_prio and not buyer.life_blocked and not buyer.skip[life_key]
		and B.spend_allowed(shop.strategy, life, money, life and life.price)
	local pick
	if want_max_life and money >= life.price then
		local fresh = B.read_lives({}).life
		if fresh then
			fresh.filled = math.max(fresh.filled, life.filled)
			life = fresh
		end
		want_max_life = B.want_life_priority(fresh) and B.spend_allowed(shop.strategy, life, money, life.price)
	end
	if want_max_life and money >= life.price then
		pick = life
	end
	if not pick then
		local save
		pick, save = B.manual_choice(money, final_s)
		if save then
			if B.manage_pins(money) then
				if sh_act then sh_act.shop_active_at = t end
				buyer.next = t + 0.45
				return
			end
			if not want_max_life and B.pinned_start(save, money, math.max(save.cost or 0, save.parts_sum or 0), B.owned_cap_count(shop.state), B.free_total_slots()) then
				pick = {}
				for k, v in pairs(save) do pick[k] = v end
				pick.kind = "part"
			else
				finish_shopping("копим на закреплённый вручную " .. save.item)
				return
			end
		end
	end
	if not pick and not buyer.craft_disabled then
		for _, p in ipairs(shop.picked or {}) do
			if p.kind == "craft" and (p.cost or p.price or 0) == 0 and not p.unknown_craft and not buyer.skip[pick_key(p)] then
				pick = p
				break
			end
		end
	end
	if not pick then
		for i, p in ipairs(shop.picked or {}) do
			local k = pick_key(p)
			if not buyer.skip[k] and p.kind ~= "life" and not (final_s and p.kind == "scroll")
				and B.spend_allowed(shop.strategy, p, money)
				and (p.kind ~= "part" or (B.partial_useful(shop.strategy, p, money, final_s) and B.can_reserve_part(p, final_s))) then
				if p.kind == "craft" and (p.cost or 0) <= money then
					if buyer.craft_disabled then
						buyer.skip[k] = true
					else
						pick = p
						break
					end
				elseif p.kind == "scroll" and buyer.scroll_buys and buyer.scroll_buys[k]
					and (buyer.scroll_buys[k].n >= 2 or buyer.scroll_buys[k].price == p.price) then
				elseif p.kind == "scroll" and B.sockets_full_sig and B.sockets_full_sig == cur_sig and not (shop.state and (shop.state.empty_sockets or 0) > 0) then
					buyer.skip[k] = true
					Log.Write("[Build] Пропуск свитка (нет пустых сокетов)")
				elseif p.parts and p.slot ~= nil then
					local need_gold = math.max(p.cost or 0, p.parts_sum or 0)
					local buyable, why_no = B.all_parts_buyable(p)
					local fits, free_tot = B.slots_can_fit(p)
					if p.kind == "part" then
						free_tot = B.free_total_slots()
						fits = free_tot >= 1
					end
					local owned_all = math.max(B.card_part_counts(p), B.effective_owned_parts(p, shop.counts))
					local has_pair = B.owned_pair_upgrade(p.item, shop.counts or {}, shop.view) ~= nil
					if not (final_s and p.kind == "part" and shop.state and (shop.state.free or 0) >= 1)
						and not B.cap_allows(p.item, owned_all, shop.state, p.is_core, p.cost, has_pair, p.pinned, shop.view) then
						buyer.skip[k] = true
						Log.Write(string.format("[Build] Пропуск %s: лимит предметов (%d/%d, только апгрейды)",
							tostring(p.item):gsub("^item_", ""), math.floor(B.owned_cap_count(shop.state)), math.floor(B.max_items_cap())))
					elseif not buyable then
						buyer.skip[k] = true
						Log.Write("[Build] Пропуск " .. tostring(p.item) .. ": " .. tostring(why_no))
					elseif money < need_gold then
						buyer.skip[k] = true
					elseif not fits then
						buyer.skip[k] = true
						Log.Write(string.format("[Build] Пропуск %s: мало слотов (свободно %d)", tostring(p.item), math.floor(free_tot or 0)))
					else
						pick = p
						break
					end
				elseif (p.cost or 0) <= money then
					local is_equip_lto = p.kind == "offer" and p.item
						and p.item ~= "item_aghanims_shard"
						and not p.item:find("^item_dark_carnival_relic_")
						and not TOOL_GOLD[p.item]
					local lto_pair = is_equip_lto and B.owned_pair_upgrade(p.item, shop.counts or {}, shop.view) ~= nil
					if is_equip_lto and not B.cap_allows(p.item, 0, shop.state, p.is_core, p.cost, lto_pair, false, shop.view) then
						buyer.skip[k] = true
						Log.Write(string.format("[Build] Пропуск LTO %s: лимит предметов (%d/%d, только апгрейды)",
							tostring(p.item):gsub("^item_", ""), math.floor(B.owned_cap_count(shop.state)), math.floor(B.max_items_cap())))
					elseif is_equip_lto and B.free_total_slots() < 1 then
						buyer.skip[k] = true
						Log.Write("[Build] Пропуск LTO " .. tostring(p.item) .. ": нет свободных слотов (9/9)")
					else
						pick = p
						break
					end
				end
			end
		end
	end

	if not pick then
		local best_pin, best_pm
		for _, o in ipairs(shop.offers or {}) do
			local k = pick_key(o)
			if not o.defer and o.item and o.parts and o.slot ~= nil and not buyer.skip[k] and B.plan_allows(shop.strategy, o) and not B.purchase_block(o.item) and not B.NEVER_BUY[o.item] and not B.excluded(o.item) and not B.already_owned(o) then
				local owned_all, owned_real = B.card_part_counts(o)
				local eff_owned = math.max(owned_all, B.effective_owned_parts(o, shop.counts))
				local started = owned_real > 0 or (buyer.crafted_items and buyer.crafted_items[o.item] == true)
				local curse_bad = (o.aug_fit == "curse") and not o.is_core
				if (o.pinned or started) and not B.route_blocked(shop.strategy, o, shop.counts) and not curse_bad and ((o.mult or 0) >= ((final_s and started) and 0.60 or 0.80) or o.is_ach_relic or o.is_ach_relic_part) then
					local need_gold = math.max(o.cost or 0, o.parts_sum or 0)
					local has_pair = B.owned_pair_upgrade(o.item, shop.counts or {}, shop.view) ~= nil
					if need_gold > 0 and money >= need_gold and B.spend_allowed(shop.strategy, o, money, need_gold)
						and B.cap_allows(o.item, eff_owned, shop.state, o.is_core, o.cost, has_pair, o.pinned, shop.view)
						and B.all_parts_buyable(o) and B.slots_can_fit(o) then
						local pm = B.meta_grade(shop.strategy, o) * 5 + (started and 2.0 or 0) + (o.is_core and 1.0 or 0) + (o.mult or 0)
						if not best_pin or pm > best_pm then best_pin, best_pm = o, pm end
					end
				end
			end
		end
		if best_pin then
			pick = best_pin
			Log.Write(string.format("[Build] Покупаем закреплённый/начатый %s за %dg (items=%d/%d)",
				(pick.item or "?"):gsub("^item_", ""), math.floor(pick.cost or 0),
				math.floor(B.owned_cap_count(shop.state)), math.floor(B.max_items_cap())))
		end
	end

	local last_life = want_max_life and life and (life.filled or 0) <= 1
	local saving_last_life = (not final_s) and last_life and life.price and money < life.price
		and money >= life.price * 0.75 and (life.price - money) <= 1000
	if pick and saving_last_life and pick.kind ~= "life" and pick.kind ~= "craft" then
		if B.manage_pins(money) then
			if sh_act then sh_act.shop_active_at = t end
			buyer.next = t + 0.45
			return
		end
		finish_shopping(string.format("копим %d/%d на последнюю жизнь", math.floor(money), math.floor(life.price)))
		return
	end

	if not pick then
		if not final_s and not saving_last_life and B.last_shop_check(t, money, false) then return end
		if not saving_last_life and B.try_swap_weak_slot and B.try_swap_weak_slot(money, final_s, t) then
			if sh_act then sh_act.shop_active_at = t end
			buyer.next = t + 0.65
			return
		end
		if not saving_last_life then
			local p_offer, p_part = B.pick_partial_craft(money)
			if p_offer and p_part then
				local pk = pick_key(p_offer)
				if pk ~= buyer.key then buyer.way = 1 end
				buyer.key = pk
				buyer.active = {
					item = p_offer.item,
					slot = p_offer.slot,
					started = t,
					before_count = B.count_owned(p_offer.item),
					last_part_idx = nil,
					wait_ui_until = 0,
					partial = true,
				}
				buyer.last_part_name = p_part.item or ("part#" .. tostring(p_part.index))
				Log.Write(string.format("[Build] Пошаговый крафт %s: берём %s (%d/%d)",
					(p_offer.item or "?"):gsub("^item_", ""),
					(buyer.last_part_name):gsub("^item_", ""),
					math.floor(p_part.price or 0), math.floor(money)))
				local ok_s, sent, mode = send_purchase(p_offer, buyer.way, p_part)
				if mode == "wait_lock" then buyer.active = nil return end
				if ok_s and sent then
					if sh_act then sh_act.shop_active_at = t end
					buyer.active.last_part_idx = sent.index
					buyer.active.price = sent.price
					buyer.last_mode = mode
					buyer.gold, buyer.shop_sig = money, B.shop_signature()
					return
				else
					buyer.skip[pk .. ":p" .. tostring(p_part.index)] = true
					buyer.active = nil
				end
			end
		end

		if final_s then
			local busy
			busy, pick = B.final_step(t, money, pick_key)
			if busy then return end
		end
	end
	if not pick or B.search_before_purchase(pick, money) then
		if B.manage_pins(money) then
			if sh_act then sh_act.shop_active_at = t end
			buyer.next = t + 0.45
			return
		end
		local do_reroll, rcost = B.can_reroll(money, life, want_max_life)
		if do_reroll then
			local sig_before = B.shop_signature()
			if B.wr_reroll(1, rcost) then
				if pick then Log.Write("[Build] Замена до покупки альтернативы " .. tostring(pick.item or pick.kind)) end
				if sh_act then sh_act.shop_active_at = t end
				buyer.gold, buyer.shop_sig = nil, nil
				buyer.reroll_wait = {
					sig = sig_before,
					gold = money,
					cost = rcost,
					way = 1,
					until_t = t + 1.15,
				}
				buyer.next = t + 0.70
				return
			else
				buyer.reroll_blocked = true
				Log.Write("[Build] Замена отменена при повторной проверке кнопки или отказе интерфейса")
			end
		end
	end
	if not pick and final_s then
		if B.last_shop_check(t, money, true) then return end
		if life and ui.final_hearts:Get() and (ui.max_lives:Get() or ui.boss_lives:Get())
			and ui.hearts_boss:Get() > 0 and not buyer.life_blocked and not buyer.skip[life_key] then
			local check = B.read_lives({})
			local f = check.life
			if f and f.price and f.price > 0 and f.price <= money and check.measured_hearts
				and f.filled >= life.filled and f.filled >= (B._life_visit_floor or 0)
				and f.filled < (f.raw_total or 0) then pick = f end
		end
	end
	if not pick then
		local why = shop.save_target
			and string.format("копим на %s (%d%s)", (shop.save_target.item or "?"):gsub("^item_", ""),
				math.floor(shop.save_target.cost or 0), shop.save_target.pinned and ", закреплён" or "")
			or (final_s and "финальный закуп завершён" or "нет выгодных покупок")
		finish_shopping(why)
		return
	end

	if (pick.kind == "offer" or pick.kind == "scroll") and not B.special_live(pick) then
		buyer.skip[pick_key(pick)] = true
		Log.Write("[Build] Пропуск " .. tostring(pick.item or (pick.aug and pick.aug.ability) or pick.kind) .. ": карточка уже куплена или закрыта")
		buyer.next = t + 0.25
		return
	end
	if sh_act then sh_act.shop_active_at = t end

	local key = pick_key(pick)
	if key ~= buyer.key then buyer.way = (pick.kind == "craft" and B.craft_way and B.craft_way[pick.item]) or 1 end
	buyer.key = key
	if pick.parts and pick.slot ~= nil then
		local is_part_step = (pick.kind == "part")
		buyer.active = {
			item = pick.item,
			slot = pick.slot,
			started = t,
			before_count = B.count_owned(pick.item),
			last_part_idx = nil,
			wait_ui_until = 0,
			partial = is_part_step,
			manual_pin = B.keep_pin(pick),
		}
		local first_part = B.next_unowned_part(pick, nil, is_part_step and money or nil)
		buyer.last_part_name = first_part and (first_part.item or ("part#" .. tostring(first_part.index))) or pick.item
		local ok_s, sent, mode = send_purchase(pick, buyer.way, first_part)
		if mode == "wait_lock" then buyer.active = nil return end
		if ok_s and sent then
			buyer.active.last_part_idx = sent.index
			buyer.active.price = sent.price
			buyer.last_mode = mode
			buyer.gold, buyer.shop_sig = money, B.shop_signature()
		else
			Log.Write("[Build] Невозможно купить " .. key)
			buyer.skip[key] = true
			buyer.active = nil
		end
	else
		buyer.last_kind, buyer.expect_price = pick.kind, pick.cost or pick.price
		buyer.last_part_name = (pick.kind == "life" and (pick.tag or "life")) or pick.item or (pick.aug and pick.aug.ability) or pick.kind
		if pick.kind == "craft" then
			local signature = pick.unknown_craft and B.craft_signature()
			if pick.unknown_craft and not signature then
				buyer.skip[key] = true
				buyer.next = t + 0.25
				return
			end
			buyer.craft_expect = {
				key = key,
				item = pick.item,
				unknown = pick.unknown_craft == true,
				before = pick.item and B.count_owned(pick.item) or 0,
				sig = signature,
				sent = t,
				price = pick.cost or pick.price or 0,
			}
		else
			buyer.craft_expect = nil
		end
		local ok_sv, record_sv = pcall(B.wr_sv_offer, pick)
		local ok_s, _, mode = send_purchase(pick, buyer.way)
		if mode == "wait_lock" then buyer.craft_expect = nil return end
		if ok_s then
			if ok_sv and record_sv then pcall(record_sv) end
			if pick.kind == "life" then
				buyer.life_job = {sent = t, visit = buyer.visit, filled = pick.filled, before = money, price = pick.price}
			end
			buyer.gold, buyer.shop_sig = money, B.shop_signature()
		else
			Log.Write("[Build] Невозможно купить " .. key)
			buyer.skip[key] = true
			buyer.craft_expect = nil
			if pick.kind == "craft" and pick.item then B.craft_fail = B.craft_fail or {} B.craft_fail[pick.item] = (B.craft_fail[pick.item] or 0) + 1 end
		end
	end
end

