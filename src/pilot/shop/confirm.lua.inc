function B.craft_signature()
	local hero = Heroes.GetLocal()
	if not hero then return nil end
	local parts = {}
	for slot = 0, 8 do
		local it = NPC.GetItemByIndex(hero, slot)
		if it then
			if not Entities.Contains(it) then return nil end
			local name = Ability.GetName(it)
			if not name or name == "" then return nil end
			parts[#parts + 1] = tostring(Entity.GetIndex(it)) .. ":" .. name
		end
	end
	table.sort(parts)
	return table.concat(parts, "|")
end

function B.purchase_receipt(t, money)
	local ce, act = buyer.craft_expect, buyer.active
	local receipt = ce or (act and act.receipt)
	if not receipt then return end
	local paid = money < buyer.gold
	local age = t - receipt.sent
	if ce then
		local delivered
		if ce.unknown then
			local sig = B.craft_signature()
			delivered = ce.sig and sig and sig ~= ce.sig
		else
			delivered = ce.item and B.count_owned(ce.item) > ce.before
		end
		if delivered and (paid or ce.price == 0) then return "delivered" end
		if age >= 0 and age < ((paid or delivered) and 1.60 or 0.95) then return "wait" end
		if delivered and not ce.unknown then return "delivered" end
		return paid and "unverified" or "retry"
	end
	if not paid and age >= 0 then
		local got = (receipt.item and B.count_owned(receipt.item) > receipt.before)
			or B.count_owned(act.item) > act.before_count
		if age < (got and 1.38 or 0.92) then return "wait" end
		act.receipt = nil
		return got and "delivered" or "retry"
	end
	act.receipt = nil
end

function B.shop_heartbeat(t)
	local sh = __require("assets.dc_shared")
	if not sh or not dialog or not buyer.visit or buyer.done then return end
	local a = sh.shop_work
	if not a or a.visit ~= buyer.visit or a.done or t < a.at then
		a = {visit = buyer.visit, started = t, ent = dialog.entindex or sh.shop_entindex, stage = sh.run_stage}
		sh.shop_work = a
	end
	a.at, sh.shop_active_at = t, t
	return a
end

local function auto_buy()
	local t = os.clock()
	local work = B.shop_heartbeat(t)
	if buyer.sale and B.settle_swap(t) then return end
	if buyer.socket then
		local sh_s = __require("assets.dc_shared")
		if sh_s then sh_s.shop_active_at = t end
		socket_step()
		return
	end
	if buyer.done or t < buyer.next then return end

	local money = gold()
	if money == 0 and B.last_gold_src == "none" and (buyer.gold ~= nil or buyer.reroll_wait) then
		buyer.missing_balance = buyer.missing_balance or t
		if t - buyer.missing_balance < 2.8 then buyer.next = t + 0.15 return end
		B.wr_end("unverified", true)
		buyer.gold, buyer.reroll_wait, buyer.craft_expect, buyer.pending_tool, buyer.missing_balance = nil, nil, nil, nil, nil
		finish_shopping("не удалось подтвердить остаток золота")
		return
	end
	buyer.missing_balance = nil
	B.wr_settle()
	if B.settle_life(t, money, work) then return end

	if buyer.reroll_wait then
		local rw = buyer.reroll_wait
		force_read_shop(t)
		local cur_sig_shop = B.shop_signature()
		local gold_dropped = money < rw.gold
		local paid_synced = (rw.cost or 0) <= 0 or gold_dropped or t >= rw.until_t
		if (cur_sig_shop ~= rw.sig and paid_synced) or gold_dropped then
			B.wr_end(cur_sig_shop ~= rw.sig and "rerolled" or "unverified")
			local spent = math.max(0, rw.gold - money)
			if (rw.cost or 0) == 0 and spent == 0 then
				buyer.free_rerolls = (buyer.free_rerolls or 0) + 1
				Log.Write(string.format("[Build] Бесплатный реролл лавки #%d (осталось %d)", buyer.free_rerolls, math.floor(money)))
			else
				buyer.rerolls = (buyer.rerolls or 0) + 1
				buyer.reroll_spent = (buyer.reroll_spent or 0) + spent
			B.shop_rerolls_done = buyer.rerolls
				Log.Write(string.format("[Build] Реролл лавки #%d за %d (осталось %d)", buyer.rerolls, math.floor(spent), math.floor(money)))
			end
			buyer.reroll_wait = nil
			buyer.gold = nil
			buyer.skip = {}
			for fk in pairs(buyer.card_fail or {}) do buyer.skip[fk] = true end
			buyer.scroll_buys = nil
			buyer.pin_tries = {}
			buyer.misses = 0
			buyer.plan_logged = false
			buyer.next = t + 0.35
			return
		elseif t < rw.until_t + (rw.way == 1 and 0.8 or 0) then
			buyer.next = t + 0.30
			return
		elseif rw.way == 1 then
			rw.way = 2
			rw.until_t = t + 1.15
			B.wr_end("unverified")
			B.wr_reroll(2, rw.cost)
			buyer.next = t + 0.65
			return
		else
			B.wr_end("unverified")
			buyer.reroll_wait = nil
			buyer.reroll_blocked = true
			Log.Write("[Build] Реролл лавки не обновил товары — завершаем визит")
		end
	end

	if buyer.gold ~= nil then
		local receipt = B.purchase_receipt(t, money)
		if receipt == "wait" then buyer.next = t + 0.12 return end
		if money < buyer.gold or receipt == "delivered" then
			local spent = math.max(0, buyer.gold - money)
			local bought_life = buyer.key == "life:0"
			local ce = buyer.craft_expect
			buyer.craft_expect = nil
			if ce then
				local price_ok = ((ce.price or 0) == 0 and spent == 0)
					or ((ce.price or 0) > 0 and math.abs(spent - ce.price) <= math.max(80, ce.price * 0.25))
				if receipt ~= "delivered" or (ce.unknown and not price_ok) then
					B.wr_end("unverified", true)
					Log.Write(string.format("[Build] СТОП craft: списано %dg (ожидалось %dg), но %s не появился в инвентаре — отключаем craft в этой лавке!",
						math.floor(spent), math.floor(ce.price or 0), tostring(ce.item or "?")))
					buyer.skip[ce.key or buyer.key or "?"] = true
					buyer.craft_disabled = true
					buyer.misses, buyer.way, buyer.gold = 0, 1, nil
					force_read_shop(t)
					buyer.next = t + 0.50
					return
				end
			end
			if ce and ce.item and not ce.unknown then
				B.craft_ok = B.craft_ok or {}
				B.craft_ok[ce.item] = true
				B.craft_way = B.craft_way or {}
				B.craft_way[ce.item] = buyer.way
				if B.craft_fail then B.craft_fail[ce.item] = nil end
			end
			local rr_c = shop.specials and shop.specials.reroll
			local exp_c = buyer.active and (buyer.active.cost or buyer.active.price)
			if not buyer.active then exp_c = buyer.expect_price end
			local shop_rerolled = false
			if rr_c and rr_c > 0 and math.abs(spent - rr_c) <= 2 and exp_c then
				if math.abs(spent - exp_c) >= 20 then
					shop_rerolled = true
				elseif buyer.shop_sig then
					force_read_shop(t)
					local old_set, fresh = {}, 0
					for e in buyer.shop_sig:gmatch("[^|]+") do old_set[(e:gsub(":[^:]*$", ""))] = true end
					for e in B.shop_signature():gmatch("[^|]+") do
						if not old_set[(e:gsub(":[^:]*$", ""))] then fresh = fresh + 1 end
					end
					shop_rerolled = fresh >= 2
				end
			end
			if shop_rerolled then
				B.wr_end("accidental_reroll")
				buyer.pending_tool = nil
				Log.Write(string.format("[Build] Списано %dg (= цена реролла %dg вместо %s) — обновляем витрину лавки",
					math.floor(spent), math.floor(rr_c), tostring(buyer.last_part_name or buyer.key or "?")))
				if not buyer.active and buyer.last_kind == "scroll" then buyer.socket = nil end
				if buyer.key then buyer.skip[buyer.key] = true end
				buyer.acc_rerolls = (buyer.acc_rerolls or 0) + 1
				buyer.shop_sig = nil
				if buyer.acc_rerolls >= 2 then
					buyer.misses, buyer.way, buyer.gold = 0, 1, nil
					finish_shopping("лишние рероллы вместо покупки")
					return
				end
				buyer.misses, buyer.way, buyer.gold = 0, 1, nil
				force_read_shop(t)
				buyer.next = t + 0.45
				return
			end
			if buyer.pending_tool then
				local job = buyer.pending_tool
				buyer.pending_tool = nil
				buyer.skip[buyer.key] = true
				if spent == job.price then
					job.ready, job.deadline = t + 0.35, t + 5
					buyer.tool_job = job
					if job.cleanse then
						buyer.cleanse_paid = buyer.cleanse_paid or {}
						buyer.cleanse_paid[job.key] = true
					end
				elseif grid_open() then
					B.schedule_close_grid(t, 0.1)
				end
			end
			B.wr_end("spent", true, spent)
			if not buyer.active and buyer.key and buyer.last_kind == "offer" then buyer.skip[buyer.key] = true end
			if buyer.before_offer and not buyer.active and buyer.last_kind == "offer" and math.abs(spent - (buyer.expect_price or -1)) <= 2 then
				buyer.direct_parts = buyer.direct_parts or {}
				for _, row in ipairs(buyer.before_offer) do
					row.visit = buyer.visit
					buyer.direct_parts[row.idx] = row
				end
			end
			buyer.before_offer = nil
			if not buyer.active and buyer.key and buyer.last_kind == "scroll" then
				buyer.scroll_buys = buyer.scroll_buys or {}
				local sb = buyer.scroll_buys[buyer.key] or {n = 0}
				sb.n, sb.price = sb.n + 1, buyer.expect_price
				buyer.scroll_buys[buyer.key] = sb
			end
			if work then
				work.money = money
				work.gear = true
			end
			if buyer.last_part_name == "item_aghanims_shard" then B.shard_bought_at = t end
			if buyer.last_mode then B.preferred_buy_way = buyer.last_mode end
			Log.Write(string.format("[Build] Куплено %s за %d (осталось %d%s)",
				buyer.last_part_name or buyer.key or "?", math.floor(spent), math.floor(money),
				buyer.active and buyer.active.partial and ", часть" or ""))
			buyer.misses, buyer.way = 0, 1
			buyer.j_bought = (buyer.j_bought or 0) + 1
			buyer.gold = nil
			if bought_life then buyer.plan_logged = false end
			if buyer.active then
				buyer.active.wait_ui_until = t + 1.8
				buyer.active.last_spent_at = t
				buyer.active.sig_after = B.inv_signature()
				if buyer.active.partial then
					if buyer.active.item then
						buyer.crafted_items = buyer.crafted_items or {}
						buyer.crafted_items[buyer.active.item] = true
						B.crafted_items = buyer.crafted_items
					end
					buyer.active = nil
				end
			end
			B._held_rel_c = nil
			force_read_shop(t)
			buyer.next = t + (bought_life and 0.55 or 0.30)
			return
		else
			B.wr_end("failed", true)
			buyer.misses = buyer.misses + 1
			buyer.way = buyer.way + 1
			buyer.gold = nil
			local cf_item = buyer.craft_expect and buyer.craft_expect.item
			buyer.craft_expect = nil
			if buyer.active and buyer.last_mode and buyer.last_mode ~= 4 then B.preferred_buy_way = 4 end
			local tool_failed = buyer.pending_tool ~= nil
			buyer.pending_tool = nil
			local max_way = tool_failed and 1 or buyer.active and 4 or (buyer.last_kind == "craft" and 4 or 2)
			if buyer.way > max_way then
				local pinfo = buyer.last_part_name and string.format(" (id=%s, free=%d)", tostring(ITEM_IDS[buyer.last_part_name]), B.free_total_slots()) or ""
				Log.Write("[Build] Не удалось купить " .. tostring(buyer.last_part_name or buyer.key) .. pinfo .. ", пропуск")
				if buyer.active and buyer.active.partial and buyer.active.last_part_idx ~= nil then
					buyer.skip[(buyer.key or "?") .. ":p" .. tostring(buyer.active.last_part_idx)] = true
				else
					buyer.skip[buyer.key or "?"] = true
				end
				if buyer.active and buyer.key then
					local fk = (buyer.active.partial and buyer.active.last_part_idx ~= nil) and (buyer.key .. ":p" .. tostring(buyer.active.last_part_idx)) or buyer.key
					buyer.card_fail = buyer.card_fail or {}
					buyer.card_fail[fk] = true
				end
				if buyer.key == "life:0" then buyer.misses = math.max(0, buyer.misses - 2) end
				if cf_item then B.craft_fail = B.craft_fail or {} B.craft_fail[cf_item] = (B.craft_fail[cf_item] or 0) + 1 if B.craft_way then B.craft_way[cf_item] = nil end end
				buyer.way = 1
				buyer.active = nil
			elseif buyer.active then
				buyer.active.last_part_idx = nil
				buyer.active.wait_ui_until = 0
			end
		end
	end

	buyer.next = t + 0.70
	if buyer.misses >= 11 then
		finish_shopping("слишком много отказов")
		return
	end
