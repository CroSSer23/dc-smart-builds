function B.count_owned(item_name)
	local hero = Heroes.GetLocal()
	if not (hero and item_name) then return 0 end
	local n = 0
	for slot = 0, 8 do
		local it = NPC.GetItemByIndex(hero, slot)
		if it and Ability.GetName(it) == item_name then n = n + 1 end
	end
	return n
end

function B.run_shop_script(js, panel)
	if not (Engine and Engine.RunScript) then return false end
	local ok, executed = pcall(Engine.RunScript, js, panel)
	return ok and executed == true
end

function B.part_panel_valid(part)
	if not (part and part.panel) then return false end
	local ok_v, val = pcall(part.panel.IsValid, part.panel)
	return ok_v and val == true
end

function B.all_parts_buyable(offer)
	if not (offer and offer.parts and #offer.parts > 0 and offer.slot ~= nil) then
		return false, "нет списка частей"
	end
	local missing = 0
	for _, part in ipairs(offer.parts) do
		if not part.owned then
			missing = missing + 1
			local has_id = part.item ~= nil and ITEM_IDS[part.item] ~= nil
			local has_panel = B.part_panel_valid(part)
			if not has_id and not has_panel then
				if not part.item then
					return false, "не распознана часть #" .. tostring(part.index)
				end
				return false, "нет ITEM_ID для " .. tostring(part.item)
			end
			if part.index == nil then
				return false, "нет индекса части " .. tostring(part.item or "?")
			end
		end
	end
	if missing == 0 then return false, "все части уже есть" end
	return true, nil
end

function B.slots_can_fit(offer)
	local hero = Heroes.GetLocal()
	if not hero then return false, 0 end
	local main_free, bp_free, counts_now = 0, 0, {}
	for slot = 0, 5 do
		local it = NPC.GetItemByIndex(hero, slot)
		if not it then main_free = main_free + 1
		else local nm = Ability.GetName(it); if nm then counts_now[nm] = (counts_now[nm] or 0) + 1 end end
	end
	for slot = 6, 8 do
		local it = NPC.GetItemByIndex(hero, slot)
		if not it then bp_free = bp_free + 1
		else local nm = Ability.GetName(it); if nm then counts_now[nm] = (counts_now[nm] or 0) + 1 end end
	end
	local total_free = main_free + bp_free
	local non_recipe_missing, owned_parts, has_recipe_missing = 0, 0, false
	for _, part in ipairs(offer.parts or {}) do
		if part.owned then
			owned_parts = owned_parts + 1
		elseif part.recipe then
			has_recipe_missing = true
		else
			non_recipe_missing = non_recipe_missing + 1
		end
	end
	if non_recipe_missing == 0 then return true, total_free end
	if non_recipe_missing == 1 and owned_parts > 0 then return true, total_free end
	if non_recipe_missing == 1 and offer.item then
		local _, auto_comb = B.pair_upgrade_info(offer.item, counts_now, nil)
		if auto_comb then return true, total_free end
	end
	local need_free = (not has_recipe_missing and non_recipe_missing >= 2) and (non_recipe_missing - 1) or non_recipe_missing
	return total_free >= need_free, total_free
end

function B.part_priority(part)
	local sc = part.price or 0
	for _, aug in ipairs(part.augments or {}) do
		if aug.fit == "great" then sc = sc + 5000
		elseif aug.fit == "good" then sc = sc + 1800
		elseif (aug.rarity or 1) < 0 then sc = sc - 2500 end
	end
	if part.price and part.old and part.price < part.old then sc = sc + 900 end
	return sc
end

function B.next_unowned_part(offer, skip_idx, max_price)
	local best, best_sc
	local any_non_recipe = false
	local bought_at = (buyer and buyer.bought_at) or nil
	for _, part in ipairs(offer.parts or {}) do
		local bought_recently = bought_at and part.item and bought_at[part.item] and (os.clock() - bought_at[part.item]) < 2.6
		if not bought_recently and not part.owned and part.index ~= nil and not (part.item and B.SWORDS[part.item] and B.sword_redundant(part.item, shop.counts or {})) then
			local can_buy = (part.item and ITEM_IDS[part.item]) or B.part_panel_valid(part)
			if not part.recipe then
				any_non_recipe = true
				local p = part.price or 0
				if can_buy and part.index ~= skip_idx and not part.disabled and (not max_price or (p > 0 and p <= max_price)) then
					local sc = B.part_priority(part)
					if not best or sc > best_sc then best, best_sc = part, sc end
				end
			end
		end
	end
	if best then return best end
	if any_non_recipe then return nil end
	for _, part in ipairs(offer.parts or {}) do
		if not part.owned and part.index ~= nil and part.index ~= skip_idx and not part.disabled and not (part.item and B.SWORDS[part.item] and B.sword_redundant(part.item, shop.counts or {})) then
			local can_buy = (part.item and ITEM_IDS[part.item]) or B.part_panel_valid(part)
			local p = part.price or 0
			if can_buy and (not max_price or (p > 0 and p <= max_price)) then
				return part
			end
		end
	end
	return nil
end

function B.find_offer(slot, item_name)
	for _, o in ipairs(shop.offers or {}) do
		if o.slot == slot and o.item == item_name then return o end
	end
	for _, o in ipairs(shop.offers or {}) do
		if o.item == item_name then return o end
	end
	return nil
end

B.ORB_AFFIX = {
	item_dark_carnival_affix_invoker_quas_level = "quas",
	item_dark_carnival_affix_invoker_wex_level = "wex",
	item_dark_carnival_affix_invoker_exort_level = "exort",
}

function B.orb_stats(hero)
	local out = {}
	for _, k in ipairs({"Strength", "Agility", "Intellect"}) do
		local v
		for _, fn in ipairs({"Get" .. k .. "Total", "Get" .. k}) do
			if v == nil and type(Hero[fn]) == "function" then
				local ok, r = pcall(Hero[fn], hero)
				if ok and type(r) == "number" then v = r end
			end
		end
		if v == nil and Entity.GetField then
			for _, f in ipairs({"m_fl" .. k .. "Total", "m_fl" .. k}) do
				if v == nil then
					local ok, r = pcall(Entity.GetField, hero, f)
					if ok and type(r) == "number" then v = r end
				end
			end
		end
		out[k] = v
	end
	for _, o in ipairs({"quas", "wex", "exort"}) do
		local ab = NPC.GetAbility(hero, "invoker_" .. o) or NPC.GetAbility(hero, "invoker_" .. o .. "_dc")
		local ok, lv = pcall(Ability.GetLevel, ab)
		out[o] = ab and ok and lv or nil
	end
	return out
end

function B.orb_fmt(st)
	local function f(v) return v and string.format("%.1f", v) or "?" end
	return string.format("Q%s W%s E%s | STR %s AGI %s INT %s", tostring(st.quas), tostring(st.wex), tostring(st.exort),
		f(st.Strength), f(st.Agility), f(st.Intellect))
end

function B.orb_move(hero, item, slot)
	local hud = Panorama.GetPanelByName("DotaHud", false)
	if not (hud and hud:IsValid()) then return false end
	local js = string.format(
		"try{var ot=(typeof dotaunitorder_t!=='undefined'&&dotaunitorder_t.DOTA_UNIT_ORDER_MOVE_ITEM)||19;var oi=(typeof PlayerOrderIssuer_t!=='undefined'&&PlayerOrderIssuer_t.DOTA_ORDER_ISSUER_PASSED_UNIT_ONLY)||3;if(typeof Game!=='undefined'&&Game.PrepareUnitOrders){Game.PrepareUnitOrders({OrderType:ot,TargetIndex:%d,AbilityIndex:%d,UnitIndex:%d,OrderIssuer:oi,Queue:false,ShowEffects:false});}}catch(e){}",
		math.floor(slot), math.floor(Entity.GetIndex(item)), math.floor(Entity.GetIndex(hero)))
	return pcall(Engine.RunScript, js, hud) == true
end

function B.orb_slot_of(hero, item)
	local want = Entity.GetIndex(item)
	for s = 0, 8 do
		local it = NPC.GetItemByIndex(hero, s)
		if it and Entities.Contains(it) and Entity.GetIndex(it) == want then return s end
	end
	return nil
end

function B.orb_probe_start(cycles, dl, known)
	if buyer.socket or buyer.tool_job or B.socket_move or B.close_grid_plan or shop_open() then Log.Write("[OrbProbe] занят сокет/магазин, позже") return end
	local hero = Heroes.GetLocal()
	if not (hero and Entities.Contains(hero) and Entity.IsAlive(hero)) then Log.Write("[OrbProbe] нет живого героя") return end
	if hero_key() ~= "invoker" then Log.Write("[OrbProbe] герой не Invoker: " .. hero_key()) return end
	local handles, host, host_slot, orb, seen = {}, nil, nil, nil, nil
	if known and known.item and Entities.Contains(known.item) then
		local ks = B.orb_slot_of(hero, known.item)
		if ks and ks <= 5 then host, host_slot, orb = known.item, ks, known.orb end
	end
	for idx, nm in pairs(host and {} or affix_set(handles)) do
		local o = B.ORB_AFFIX[nm]
		local aff = handles[idx]
		if o and aff and Entities.Contains(aff) then
			local owner = Entity.GetOwner(aff)
			local slot = owner and owner ~= hero and Entities.Contains(owner) and B.orb_slot_of(hero, owner)
			Log.Write(string.format("[OrbProbe] примочка %s lv=%s в %s слот %s", o, tostring(select(2, pcall(Ability.GetLevel, aff))),
				owner and owner ~= hero and Entities.Contains(owner) and tostring(Ability.GetName(owner)) or "?", tostring(slot)))
			if slot and slot <= 5 and not host then host, host_slot, orb = owner, slot, o end
			seen = seen or o
		end
	end
	local st0 = B.orb_stats(hero)
	Log.Write("[OrbProbe] старт: " .. B.orb_fmt(st0))
	if not host and seen then
		local gv = read_grid(true)
		for _, cell in ipairs(gv and gv.cells or {}) do
			if cell.slot <= 5 and not host then
				for _, sk in ipairs(cell.sockets or {}) do
					local ab = (sk.ability or ""):lower()
					local ti = (sk.title or ""):upper()
					if ab:find("invoker_" .. seen, 1, true) or ti:find(seen:upper(), 1, true) then
						local it = NPC.GetItemByIndex(hero, cell.slot)
						if it and Entities.Contains(it) then host, host_slot, orb = it, cell.slot, seen end
					end
				end
			end
		end
		if host then Log.Write(string.format("[OrbProbe] хост найден по окну гнёзд: слот %d", host_slot)) end
	end
	local scan
	if not host and seen then
		scan = {}
		for s = 0, 5 do
			local it = NPC.GetItemByIndex(hero, s)
			if it and Entities.Contains(it) then scan[#scan + 1] = {item = it, slot = s} end
		end
		if #scan > 0 then
			host, host_slot, orb = scan[1].item, scan[1].slot, seen
			Log.Write(string.format("[OrbProbe] владелец примочки не виден, ищу перебором %d предметов по падению уровня %s", #scan, seen))
		else
			scan = nil
		end
	end
	if not host then Log.Write("[OrbProbe] нет примочки на сферу в слотах 0-5") return end	local bp
	for s = 6, 8 do
		if not NPC.GetItemByIndex(hero, s) then bp = s break end
	end
	if not bp then Log.Write("[OrbProbe] рюкзак полон, освободи слот 6-8") return end
	B.orb_probe = {hero = hero, item = host, name = Ability.GetName(host), home = host_slot, bp = bp, orb = orb,
		cycle = 0, cycles = cycles or 3, phase = scan and "scan_out" or "out", scan = scan, scan_i = 1, at = 0, dl = dl or 0.35, deadline = 0, st0 = st0, base = st0, back_tries = 0}
	Log.Write(string.format("[OrbProbe] предмет %s слот %d, сфера %s, рюкзак %d, циклов %d", B.orb_probe.name, host_slot, orb, bp, B.orb_probe.cycles))
end

function B.orb_probe_step(t)
	local p = B.orb_probe
	if not p then return false end
	if p.pump then return B.orb_pump_step(p, t) end
	local hero = p.hero
	if not (Entities.Contains(hero) and Entities.Contains(p.item)) then
		Log.Write("[OrbProbe] герой или предмет пропал, стоп")
		B.orb_probe = nil
		return false
	end
	if t < p.at then return true end
	local cur = B.orb_slot_of(hero, p.item)
	if p.phase == "scan_out" then
		B.orb_move(hero, p.item, p.bp)
		p.phase, p.at, p.deadline = "scan_wait", t + p.dl, t + 3
	elseif p.phase == "scan_wait" then
		if cur == p.bp then
			local st1 = B.orb_stats(hero)
			local was, now_lv = p.st0[p.orb] or 0, st1[p.orb] or 0
			p.found = now_lv < was
			Log.Write(string.format("[OrbProbe] перебор: %s слот %d -> %s %d->%d %s", tostring(p.name), p.home, p.orb, was, now_lv, p.found and "ЭТО ОН" or "нет"))
			B.orb_move(hero, p.item, p.home)
			p.phase, p.at, p.deadline = "scan_back", t + p.dl, t + 3
		elseif t > p.deadline then
			Log.Write("[OrbProbe] перебор: предмет не ушёл в рюкзак, стоп")
			p.phase, p.at = "restore", t
		else
			p.at = t
		end
	elseif p.phase == "scan_back" then
		if cur == p.home then
			if p.found then
				local st = B.orb_stats(hero)
				p.st0, p.base, p.scan = st, st, nil
				Log.Write(string.format("[OrbProbe] хост: %s слот %d, начинаю %d циклов", tostring(p.name), p.home, p.cycles))
				p.phase, p.at = "out", t + p.dl * 2
			else
				p.scan_i = p.scan_i + 1
				local nx = p.scan and p.scan[p.scan_i]
				while nx and not Entities.Contains(nx.item) do
					p.scan_i = p.scan_i + 1
					nx = p.scan[p.scan_i]
				end
				if not nx then
					Log.Write("[OrbProbe] перебор: ни один предмет в слотах 0-5 не снижает уровень сферы, стоп")
					B.orb_probe = nil
					return false
				end
				p.item, p.home, p.name = nx.item, nx.slot, Ability.GetName(nx.item)
				p.phase, p.at = "scan_out", t + p.dl
			end
		elseif t > p.deadline then
			Log.Write("[OrbProbe] перебор: предмет не вернулся, возвращаю")
			p.phase, p.at = "restore", t
		else
			p.at = t
		end
	elseif p.phase == "out" then
		B.orb_move(hero, p.item, p.bp)
		p.phase, p.at, p.deadline = "wait_out", t + p.dl, t + 3
	elseif p.phase == "wait_out" then
		if cur == p.bp then
			local st1 = B.orb_stats(hero)
			if not p.pump or (p.cycle + 1) % 10 == 0 then Log.Write(string.format("[OrbProbe] #%d в рюкзаке: %s", p.cycle + 1, B.orb_fmt(st1))) end
			B.orb_move(hero, p.item, p.home)
			p.phase, p.at, p.deadline = "wait_back", t + p.dl, t + 3
		elseif t > p.deadline then
			Log.Write("[OrbProbe] предмет не ушёл в рюкзак за 3 с, стоп")
			p.phase, p.at = "restore", t
		else
			p.at = t
		end
	elseif p.phase == "wait_back" then
		if cur == p.home then
			p.phase, p.at = "measure", t + p.dl * 2 + 0.05
		elseif t > p.deadline then
			Log.Write("[OrbProbe] предмет не вернулся за 3 с, возвращаю")
			p.phase, p.at = "restore", t
		else
			p.at = t
		end
	elseif p.phase == "measure" then
		local st2 = B.orb_stats(hero)
		p.cycle = p.cycle + 1
		local function d(k) return (st2[k] and p.st0[k]) and string.format("%+.1f", st2[k] - p.st0[k]) or "?" end
		local okc, cd = pcall(Ability.GetCooldown, p.item)
		if not p.pump or p.cycle % 10 == 0 then
			Log.Write(string.format("[OrbProbe] #%d вернул: %s | дельта STR %s AGI %s INT %s | кд предмета %s",
				p.cycle, B.orb_fmt(st2), d("Strength"), d("Agility"), d("Intellect"), okc and string.format("%.1f", cd or 0) or "?"))
		end
		local g = 0
		for _, k in ipairs({"Strength", "Agility", "Intellect"}) do
			if st2[k] and p.st0[k] then g = g + st2[k] - p.st0[k] end
		end
		p.pos = (p.pos or 0) + (g > 0.05 and 1 or 0)
		p.st0 = st2
		if p.cycle >= p.cycles then
			local function tot(k) return (st2[k] and p.base[k]) and string.format("%+.1f", st2[k] - p.base[k]) or "?" end
			local function avg(k) return (st2[k] and p.base[k]) and string.format("%+.2f", (st2[k] - p.base[k]) / p.cycle) or "?" end
			Log.Write(string.format("[OrbProbe] итог за %d циклов: STR %s AGI %s INT %s", p.cycle, tot("Strength"), tot("Agility"), tot("Intellect")))
			Log.Write(string.format("[OrbProbe] в среднем за цикл: STR %s AGI %s INT %s | рост в %d/%d циклах: %s", avg("Strength"), avg("Agility"), avg("Intellect"), p.pos, p.cycle, p.pos == p.cycle and "стабильно" or "нестабильно"))
			B.orb_probe = nil
			return false
		end
		p.phase, p.at = "out", t + p.dl
	elseif p.phase == "restore" then
		if cur == p.home or (cur and cur <= 5) then
			Log.Write("[OrbProbe] предмет на месте, стоп")
			B.orb_probe = nil
			return false
		end
		p.back_tries = p.back_tries + 1
		if p.back_tries > 10 then
			Log.Write("[OrbProbe] не смог вернуть предмет из рюкзака, верни вручную: " .. tostring(p.name))
			B.orb_probe = nil
			return false
		end
		B.orb_move(hero, p.item, p.home)
		p.at = t + 0.5
	end
	return true
end

