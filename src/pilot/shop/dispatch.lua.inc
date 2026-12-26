local function send_purchase(pick, way, forced_part)
	if not B.plan_allows(shop.strategy, pick, shop.counts) or not B.spend_allowed(shop.strategy, pick, shop.money, forced_part and forced_part.price, shop.counts) then return false end
	if B.route_blocked(shop.strategy, pick, shop.counts, pick.kind == "part" or (forced_part and pick.cost and shop.money and pick.cost > shop.money)) then return false end
	local blocked = B.purchase_block(pick.item, true) or (forced_part and B.purchase_block(forced_part.item, true))
	if not blocked and pick.kind == "part" and not B.allow_partial_aura(pick, shop.money) then return false end
	if blocked then
		if blocked == "ally_aura" then Log.Write("[Build] Покупка отменена, аура уже у союзника: " .. tostring(pick.item)) end
		return false
	end
	if ui.protect:Get() and (forced_part or pick.item) then
		local ready = B.protect_part(pick, forced_part, shop.view, shop.counts)
		if ready == false then return false, nil, "wait_lock" end
		if ready == nil then return false end
	end
	pcall(B.wr_begin, pick, forced_part, tostring(pick.kind or "card") .. ":" .. tostring(way))
	local act = buyer.active
	local component = act and (forced_part or (pick.parts and B.next_unowned_part(pick)))
	local rec = component and {sent = os.clock(), item = component.item, before = B.count_owned(component.item)}
	local ok, sent, part, mode = pcall(B.wr_dispatch, pick, way, forced_part)
	if ok and sent and rec and part and part.item == rec.item then act.receipt = rec end
	if not ok then
		B.wr_end("failed")
		error(sent, 0)
	end
	if not sent then B.wr_end("failed") end
	return sent, part, mode
end

function B.click_craft_panel(pick)
	local pn = pick.panel
	if not pn or pn == (shop.specials and shop.specials.reroll_panel) then return false end
	local ok_v, val = pcall(pn.IsValid, pn)
	return ok_v and val == true and B.run_shop_script(B.BUY_PANEL_JS, pn)
end

function B.wr_dispatch(pick, way, forced_part)
	local function buy_by_id(id)
		net.send("dark_carnival_buy_item", {
			{"item_id", id},
			{"affix_id", -1},
			{"affix_level", 0},
			{"shop_item_index", -1},
			{"shop_component_index", -1},
		})
	end
	local function click_panel()
		if not (way == 2 and pick.panel) then return false end
		local ok_v, val = pcall(pick.panel.IsValid, pick.panel)
		return ok_v and val and B.run_shop_script(B.BUY_PANEL_JS, pick.panel)
	end
	if pick.kind == "craft" then
		local rid, rec_name, item_id = nil, nil, nil
		local is_free_craft = (pick.no_recipe == true) or ((pick.cost or pick.price or 0) == 0)
		if pick.item and not pick.unknown_craft then
			item_id = ITEM_IDS[pick.item]
			local short = pick.item:gsub("^item_", "")
			rec_name = "item_recipe_" .. short
			rid = ITEM_IDS[rec_name]
			if not rid and short:find("^dc_") then
				local alt = "item_recipe_" .. short:gsub("^dc_", "")
				if ITEM_IDS[alt] then rec_name, rid = alt, ITEM_IDS[alt] end
			elseif not rid then
				local alt = "item_recipe_dc_" .. short
				if ITEM_IDS[alt] then rec_name, rid = alt, ITEM_IDS[alt] end
			end
		end
		if is_free_craft then
			if way == 1 and (rid or item_id) then
				local nid = rid or item_id
				buy_by_id(nid)
				Log.Write(string.format("[Build] Бесплатный крафт 0g (net %s#%d): %s (way=1)",
					nid == rid and "recipe " or "", math.floor(nid), tostring(pick.item):gsub("^item_", "")))
				return true, nil
			end
			if way <= 3 and not pick.synthetic then
				if way <= 2 and B.click_craft_panel(pick) then
					Log.Write(string.format("[Build] Бесплатный крафт 0g (кнопка): %s (way=%d)",
						tostring(pick.item or "?"):gsub("^item_", ""), way))
					return true, nil
				end
				local sent, no_click = B.buy_craft_by_root_js(pick.unknown_craft and "" or pick.item, 0, pick.unique_price)
				if sent then
					Log.Write(string.format("[Build] Бесплатный крафт 0g (JS): %s (way=3)",
						tostring(pick.item or "?"):gsub("^item_", "")))
					return true, nil
				end
				if not no_click and not rid then return false, nil end
			end
			local fid = (way >= 4 and item_id) or rid or item_id
			if pick.synthetic then fid = (way == 2 and item_id and rid and rid ~= item_id) and item_id or nil end
			if fid then
				buy_by_id(fid)
				Log.Write(string.format("[Build] Бесплатный крафт 0g (net %s#%d): %s (way=%d)",
					fid == rid and "recipe " or "", math.floor(fid), tostring(pick.item):gsub("^item_", ""), way))
				return true, nil
			end
			return false, "free craft failed"
		end
		if way == 1 and rid then
			buy_by_id(rid)
			Log.Write(string.format("[Build] Крафт рецепта (net #%d): %s (%dg, way=1)",
				math.floor(rid), rec_name:gsub("^item_recipe_", ""), math.floor(pick.cost or 0)))
			return true, nil
		end
		if pick.synthetic then return false, "synthetic net recipe failed" end
		if way <= 3 then
			if way <= 2 and B.click_craft_panel(pick) then
				Log.Write(string.format("[Build] Крафт из инвентаря (кнопка): %s (%dg, way=%d)",
					tostring(pick.item or "?"):gsub("^item_", ""), math.floor(pick.cost or 0), way))
				return true, nil
			end
			if not B.buy_craft_by_root_js(pick.unknown_craft and "" or pick.item, pick.cost, pick.unique_price) then return false, nil end
			Log.Write(string.format("[Build] Крафт из инвентаря: %s (%dg, way=3)",
				tostring(pick.item or "?"):gsub("^item_", ""), math.floor(pick.cost or 0)))
			return true, nil
		end
		if rid then
			buy_by_id(rid)
			return true, nil
		end
		return false, nil
	elseif pick.kind == "life" then
		if click_panel() then return true, nil end
		net.send("dark_carnival_purchase_life", {})
		return true, nil
	elseif pick.kind == "scroll" and pick.index ~= nil then
		if pick.needs_active or pick.needs_neighbors then
			B._emp_sock_sig = nil
			local pst = inventory_state(shop.prof, shop.view)
			if not B.scroll_fits(pick, pst) then
				Log.Write("[Build] Пропуск свитка: нет свободного гнезда в активном предмете")
				return false, "нет свободного гнезда в активном предмете"
			end
			if pick.needs_neighbors and (pst.amplifier_sockets or 0) == 0 then
				Log.Write("[Build] Пропуск свитка: нет соседнего гнезда для усилителя")
				return false, "нет соседнего гнезда для усилителя"
			end
		end
		local job = {before = affix_set(), until_t = os.clock() + 2.8, aug = pick.aug, final = B.is_final_shop()}
		if click_panel() then buyer.socket = job return true, nil end
		local ok, sent = pcall(net.send, "dark_carnival_purchase_enchantment_scroll", {{"purchase_index", pick.index}})
		if not ok or sent == false then return false, nil end
		buyer.socket = job
		return true, nil
	elseif pick.kind == "offer" and pick.index ~= nil then
		if TOOL_GOLD[pick.item] and not B.prepare_tool(pick) then return false, nil end
		buyer.before_offer = B.direct_parts(Heroes.GetLocal(), pick.item)
		if click_panel() then return true, nil end
		net.send("dark_carnival_purchase_limited_time_offer", {{"purchase_index", pick.index}})
		return true, nil
	elseif pick.parts and pick.slot ~= nil then
		local part = forced_part or B.next_unowned_part(pick)
		local id = part and part.item and ITEM_IDS[part.item]
		if part and part.index ~= nil then
			if way == 1 or not buyer.mode_base then buyer.mode_base = B.preferred_buy_way or 4 end
			local mode = ((buyer.mode_base - 1 + (way - 1)) % 4) + 1
			if not id and (mode == 1 or mode == 3) then mode = (way % 2 == 1) and 2 or 4 end
			if mode == 2 and B.part_panel_valid(part) then
				if B.run_shop_script(B.BUY_ROW_JS, part.panel) then return true, part, mode end
			elseif mode == 4 then
				if B.buy_row_by_root_js(pick.slot, part.index, part.vis_index or part.index) then return true, part, mode end
			end
			if id then
				local affix, level = row_affix(part, mode == 3 and 2 or 1)
				net.send("dark_carnival_buy_item", {{"item_id", id}, {"affix_id", affix}, {"affix_level", level},
					{"shop_item_index", pick.slot}, {"shop_component_index", part.index}})
				buyer.bought_at[part.item or ("slot:" .. tostring(part.index))] = os.clock()
				return true, part, mode
			end
			if B.part_panel_valid(part) and B.run_shop_script(B.BUY_ROW_JS, part.panel) then
				return true, part, 2
			end
			if B.buy_row_by_root_js(pick.slot, part.index, part.vis_index or part.index) then
				return true, part, 4
			end
		end
	end
	return false, nil, nil
end

local function pick_key(pick)
	return (pick.item or (pick.aug and pick.aug.ability) or pick.kind or "?") .. ":" .. tostring(pick.slot or pick.index or 0)
end

local function finish_shopping(reason)
	buyer.done = true
	buyer.review_seen = {}
	for _, o in ipairs(shop.offers or {}) do
		if o.pinned and o.slot ~= nil then buyer.review_seen[o.slot] = o.item end
	end
	buyer.active = nil
	B.shop_done_at = os.clock()
	B.shop_finish_why = reason
	pcall(B.history_note)
	local sh = __require("assets.dc_shared")
	if sh and sh.shop_work then sh.shop_work.done = true end
	local eid = (dialog and dialog.entindex) or (sh and sh.shop_entindex) or -1
	Config.WriteString("dc_shared", "shop_done", tostring(eid))
	local extra = reason and (" (" .. reason .. ")") or ""
	local g_end = gold()
	pcall(B.record_departure, g_end)
	Log.Write("[Build] Лавка завершена, золото: " .. tostring(g_end) .. extra)
	local nb, ns, sk = 0, 0, {}
	for _ in pairs(buyer.bought_at or {}) do nb = nb + 1 end
	nb = math.max(nb, buyer.j_bought or 0)
	for k in pairs(buyer.skip or {}) do
		ns = ns + 1
		if ns <= 10 then sk[#sk + 1] = tostring(k) end
	end
	local st = shop.state
	local summary = string.format("gold %s -> %s, rerolls %d paid + %d free, bought %d, skipped %d [%s], empty sockets %s, swaps %d%s",
		type(buyer.j_g0) == "number" and string.format("%.0f", buyer.j_g0) or "?", type(g_end) == "number" and string.format("%.0f", g_end) or "?",
		math.floor(buyer.rerolls or 0), math.floor(buyer.free_rerolls or 0), nb, ns, table.concat(sk, " "),
		st and tostring(st.empty_sockets or 0) or "?", math.floor(buyer.swaps or 0), extra)
	summary = summary .. string.format(", mode %s, roll payment %s", tostring(ui.shop_mode and ui.shop_mode:Get()), tostring(ui.roll_payment and ui.roll_payment:Get()))
	Log.Write("[Build] Итог лавки: " .. summary)
	if sh and sh.jlog then pcall(sh.jlog, "j_shop", "round", tostring(sh.round_num or "?"), summary) end
	buyer.j_g0 = nil
end

local function force_read_shop(t, light)
	if shop.read_t and t - shop.read_t < 0.2 then return end
	if light then
		if shop.light_t and t - shop.light_t < 0.2 then return end
		shop.light_t = t
	else
		shop.read_t = t
		shop.next = t + 1.0
	end
	local profile_started = shop.profile_start()
	read_shop(buyer.skip["life:0"], light)
	shop.profile_finish("read", profile_started)
end

local function log_shop_plan(money)
	if buyer.plan_logged then return end
	buyer.plan_logged = true
	buyer.j_g0 = buyer.j_g0 or money
	local v = shop.view
	local src = (v and v.data and (v.data.games or 0) >= 12)
		and string.format("stats:%dg", math.floor(v.data.games)) or "offline_plan"
	local items = {}
	for i, p in ipairs(shop.picked or {}) do
		local nm = p.item or (p.aug and p.aug.ability) or p.kind or "?"
		local da_txt = (p.discount ~= nil or p.augments ~= nil) and string.format(",disc=%d,augs=%d", math.floor(tonumber(p.discount) or 0), #(p.augments or {})) or ""
		items[#items + 1] = string.format("%d)%s[%s,c=%d,net=%+d%s]", i, (nm:gsub("^item_", "")), tostring(p.tag or ""), math.floor(p.cost or 0), math.floor(p.net or 0), da_txt)
	end
	local save_txt = ""
	if shop.save_target then
		local st_tag = shop.save_target.kind == "craft" and "рецепт " or ""
		save_txt = string.format(" | копим на %s%s (%d/%d)", st_tag, (shop.save_target.item or "?"):gsub("^item_", ""), math.floor(money), math.floor(shop.save_target.cost or 0))
	end
	local craft_txt = ""
	local crs = shop.specials and shop.specials.crafts or {}
	if #crs > 0 then
		local cn = {}
		for _, cr in ipairs(crs) do
			cn[#cn + 1] = string.format("%s(%dg)", (cr.item or "recipe"):gsub("^item_", ""), math.floor(cr.cost or 0))
		end
		craft_txt = " | craft: " .. table.concat(cn, ",")
	end
	local cap_n = B.owned_cap_count(shop.state)
	local off_n = #(shop.offers or {})
	local gnote = money == 0 and ("/" .. tostring(B.last_gold_src or "?")) or ""
	local ph = B.build_phase(shop.state, shop.view)
	local ph_ru = ph == "affixes" and "примочки" or (ph == "upgrade" and "апгрейд" or "сбор")
	local lf = shop.specials and shop.specials.life
	local life_txt = lf and string.format(" | life %d/%d %dg", math.floor(lf.filled or 0), math.floor(lf.total or 0), math.floor(lf.price or 0)) or " | life -"
	Log.Write(string.format("[Build] План (%s, gold=%d%s, offers=%d, items=%d/%d [%s], lam=%.2f): %s%s%s%s",
		src, math.floor(money), gnote, math.floor(off_n), math.floor(cap_n), math.floor(B.max_items_cap()), ph_ru, shop.lambda or 0.95,
		#items > 0 and table.concat(items, " ") or "копить", save_txt, craft_txt, life_txt))
end

B.hist = {}
function B.history_key()
	local t = os.clock()
	local kc = B.hist_kc
	if kc and t < kc.at then return kc.key end
	local hk = hero_key()
	local key = (hk and hk ~= "") and (hk .. "_" .. tostring(B.match_difficulty())) or nil
	B.hist_kc = {at = t + 2, key = key}
	return key
end

function B.history_rec(key)
	local r = B.hist[key]
	if r then return r end
	r = {}
	local ok, raw = pcall(Config.ReadString, "dc_build_results", key, "")
	if ok and type(raw) == "string" then
		for id, n, w in raw:gmatch("([%w_]+),(%d+),(%d+);") do r[id] = {tonumber(n), tonumber(w)} end
	end
	B.hist[key] = r
	return r
end

function B.history_note()
	if not (ui.build_history and ui.build_history:Get()) then return end
	local ok, mid = pcall(GameRules.GetMatchID)
	mid = ok and tostring(mid or 0) or "0"
	local key, hero = B.history_key(), Heroes.GetLocal()
	if mid == "0" or not key or not hero then return end
	local owned = {}
	for i = 0, 5 do
		local it = NPC.GetItemByIndex(hero, i)
		local id = it and Ability.GetName(it)
		if id and ITEM_DATA[id] then owned[id] = true end
	end
	B.hist_pending = {mid = mid, key = key, owned = owned}
	local sh = __require("assets.dc_shared")
	if sh then sh.finish_build = B.finish_history end
end

function B.finish_history(outcome)
	local p = B.hist_pending
	if not p or (outcome ~= "win" and outcome ~= "loss") then return end
	B.hist_pending = nil
	local ok_m, cur_mid = pcall(GameRules.GetMatchID)
	cur_mid = ok_m and tostring(cur_mid or 0) or "0"
	if cur_mid ~= "0" and cur_mid ~= p.mid then return end
	local ok_l, last = pcall(Config.ReadString, "dc_build_results", "last", "")
	if ok_l and last == p.mid then return end
	local r = B.history_rec(p.key)
	p.owned._total = true
	for id in pairs(p.owned) do
		local row = r[id] or {0, 0}
		row[1], row[2] = row[1] + 1, row[2] + (outcome == "win" and 1 or 0)
		r[id] = row
	end
	local parts = {}
	for id, row in pairs(r) do parts[#parts + 1] = id .. "," .. row[1] .. "," .. row[2] .. ";" end
	Config.WriteString("dc_build_results", p.key, table.concat(parts))
	Config.WriteString("dc_build_results", "last", p.mid)
	Log.Write(string.format("[Build] История сборок: %s, %s, предметов %d", p.key, outcome, #parts - 1))
end

function B.history_mult(name, mult)
	if not (ui.build_history and ui.build_history:Get()) then return mult end
	local key = B.history_key()
	local r = key and B.history_rec(key)
	local row, tot = r and r[name], r and r._total
	if not (row and tot and row[1] >= 4 and tot[1] >= 6) then return mult end
	local delta = row[2] / row[1] - tot[2] / tot[1]
	return mult * (1 + B.clamp(delta * 0.3, -0.06, 0.06))
end

function B.special_live(pick)
	local pn = pick.panel
	if not pn then return true end
	local ok, gone = pcall(function()
		if not pn:IsValid() then return false end
		return pn:HasClass("Purchased") or pn:HasClass("SoldOut") or (pick.kind == "offer" and pn:HasClass("Owned"))
	end)
	return not (ok and gone)
end

function B.last_shop_check(t, money, final_s)
	if money < 1500 or not buyer.visit or buyer.rechecked == buyer.visit then return false end
	if not final_s and (shop.save_target or not B.underbuilt(money)) then return false end
	buyer.rechecked = buyer.visit
	cached["Currency"], cached["ShopFrame"], cached["BasicItemsContainer"], shop.read_t = nil, nil, nil, nil
	buyer.plan_logged, buyer.next, shop.next = false, t + 0.38, 0
	Log.Write(string.format("[Build] %s: ещё раз читаю лавку перед уходом (золото %d, карточек %d)",
		final_s and "Финал" or "Есть свободные слоты", math.floor(money), #(shop.offers or {})))
	return true
end

function B.draw_plan_panel(fr)
	local now = os.clock()
	local pc = B._plan_pc
	if not pc or now >= pc.at then
		local ru = language_code == "ru"
		local money = shop.money or 0
		local st = shop.state
		local rows = {}
		rows[1] = string.format(ru and "золото %d · предметы %d/%d · рероллы %d + %d беспл." or "gold %d · items %d/%d · rerolls %d + %d free",
			math.floor(money), math.floor(st and B.owned_cap_count(st) or 0), math.floor(B.max_items_cap()),
			math.floor(buyer.rerolls or 0), math.floor(buyer.free_rerolls or 0))
		local sv = shop.save_target
		if sv and (sv.cost or 0) > 0 then
			rows[#rows + 1] = string.format(ru and "копим: %s %d/%d (%d%%)" or "saving: %s %d/%d (%d%%)",
				(tostring(sv.item or sv.kind or "?"):gsub("^item_", "")), math.floor(money), math.floor(sv.cost),
				math.floor(math.min(1, money / sv.cost) * 100))
		end
		for i, p in ipairs(shop.picked or {}) do
			if i > 8 then break end
			local nm = p.item or (p.aug and p.aug.ability) or p.kind or "?"
			rows[#rows + 1] = string.format("%d) %s · %s · %dg · %+d", i, (tostring(nm):gsub("^item_", "")),
				tostring(p.tag or p.kind or "-"), math.floor(p.cost or p.price or 0), math.floor(p.net or 0))
		end
		if #(shop.picked or {}) == 0 then rows[#rows + 1] = ru and "план: нет выгодных покупок" or "plan: nothing worth buying" end
		local sk = 0
		for _ in pairs(buyer.skip or {}) do sk = sk + 1 end
		if sk > 0 then rows[#rows + 1] = string.format(ru and "пропущено: %d" or "skipped: %d", sk) end
		if buyer.done and B.shop_finish_why then rows[#rows + 1] = (ru and "итог: " or "done: ") .. tostring(B.shop_finish_why) end
		local w = 0
		for _, r in ipairs(rows) do w = math.max(w, measure(12, r).x) end
		pc = {at = now + 0.5, rows = rows, w = math.min(440, w + 20), title = ru and "РЕШЕНИЯ ЛАВКИ" or "SHOP DECISIONS"}
		B._plan_pc = pc
	end
	local h = 30 + #pc.rows * 16
	local x = fr.x - pc.w - 14
	local y = fr.y
	if x < 8 then x, y = fr.x, fr.y + fr.h + 8 end
	Render.FilledRect(Vec2(x, y), Vec2(x + pc.w, y + h), Color(16, 16, 20, 225), 6, Enum.DrawFlags.RoundCornersAll)
	Render.Text(font, 13, pc.title, Vec2(x + 10, y + 7), Color(235, 195, 110, 255))
	for i, r in ipairs(pc.rows) do
		Render.Text(font, 12, r, Vec2(x + 10, y + 12 + i * 16), Color(215, 215, 222, 255))
	end
end

