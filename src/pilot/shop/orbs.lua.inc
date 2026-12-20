function B.orb_pump_report(p, why)
	local st = Entities.Contains(p.hero) and B.orb_stats(p.hero) or {}
	local base = p.base or st
	local function d(k) return (st[k] and base[k]) and st[k] - base[k] or 0 end
	local s, a, i = d("Strength"), d("Agility"), d("Intellect")
	local tot = B.orb_pump_total or {s = 0, a = 0, i = 0, n = 0}
	tot.s, tot.a, tot.i, tot.n = tot.s + s, tot.a + a, tot.i + i, tot.n + p.cycle
	B.orb_pump_total = tot
	if p.cycle == 0 then return end
	Log.Write(string.format("[OrbPump] шлюз раунда %s: %d перекладок, STR/AGI/INT %+.1f/%+.1f/%+.1f за %.1f с, всего за матч %+.1f/%+.1f/%+.1f (%d перекладок)%s",
		tostring(p.round), p.cycle, s, a, i, os.clock() - p.t0, tot.s, tot.a, tot.i, tot.n,
		(why and why ~= "раунд начался") and (", пауза: " .. why) or ""))
end

function B.orb_pump_tick(t)
	local hero = Heroes.GetLocal()
	if not (hero and Entities.Contains(hero)) then return end
	if B.orb_pump_lost and not B.orb_probe and t >= (B.orb_pump_lost_at or 0) then
		B.orb_pump_lost_at = t + 1
		local left = {}
		for _, m in ipairs(B.orb_pump_lost) do
			local cur = Entities.Contains(m.item) and B.orb_slot_of(hero, m.item)
			if cur and cur > 5 then
				left[#left + 1] = m
				if not NPC.GetItemByIndex(hero, m.home) then B.orb_move(hero, m.item, m.home) end
			end
		end
		B.orb_pump_lost = #left > 0 and left or nil
	end
	if not B.orb_on() or B.autotest or (B.orb_pump_nogain or 0) >= 2 or not B.between_rounds() then return end
	local sh = __require("assets.dc_shared")
	local p, c = B.orb_probe, B.orb_pump_cache
	if p and p.pump then sh.orb_pump_hold_until = os.clock() + 1.5 end
	if p or t < (B.orb_pump_next or 0) then return end
	B.orb_pump_next = t + 0.25
	if dialog or buyer.socket or buyer.tool_job or B.socket_move or B.close_grid_plan or B.orb_pump_abort(hero) then return end
	local now = GameRules.GetGameTime()
	if now < (sh.dodge_until or 0) or now < (sh.cog_until or 0)
		or (sh.globe_active and sh.globe_active(hero)) or (sh.cog_wheels and sh.cog_wheels(hero, now))
		or (sh.wheels_busy and sh.wheels_busy()) then return end
	if c and #c.hosts > 0 and #B.orb_pump_free_bp(hero) > 0 then sh.orb_pump_hold_until = os.clock() + 1.5 end
	B.orb_pump_begin(hero, t)
end

function B.local_cheats_apply(on)
	local cmds = on and {"sv_cheats true", "dota_hero_god_mode true", "host_timescale 3"} or {"host_timescale 1", "dota_hero_god_mode false"}
	for _, c in ipairs(cmds) do pcall(Engine.ExecuteCommand, c) end
	Log.Write("[LocalTest] " .. table.concat(cmds, "; "))
end

function B.orb_host(hero)
	local handles = {}
	for idx, nm in pairs(affix_set(handles)) do
		local aff = handles[idx]
		if B.ORB_AFFIX[nm] and aff and Entities.Contains(aff) then
			local owner = Entity.GetOwner(aff)
			local slot = owner and owner ~= hero and Entities.Contains(owner) and B.orb_slot_of(hero, owner)
			if slot and slot <= 5 then return owner, slot end
			local loose = false
			for _, q in ipairs(B.loose_queue or {}) do if q == idx then loose = true end end
			if not loose and not (owner and owner == hero and B.slotted_affixes and B.slotted_affixes[idx] == nil and B.seen_affixes == nil) then return true, nil end
		end
	end
	return nil
end

function B.autotest_sp(on)
	local w = PAGES.find(PAGES.main, "Self-Play", "Enable")
	if w then pcall(w.Set, w, on) end
end

function B.autotest_end(msg)
	local a = B.autotest
	if not a then return end
	B.autotest = nil
	Log.Write("[OrbProbe] " .. msg)
	if a.sp_prev ~= nil and a.sp_prev ~= selfplay_on() then
		B.autotest_sp(a.sp_prev)
		Log.Write("[OrbProbe] autotest: Self-Play возвращён в " .. tostring(a.sp_prev))
	end
end

function B.autotest_start(cycles)
	if B.autotest or B.orb_probe then Log.Write("[OrbProbe] autotest уже идёт") return end
	if hero_key() ~= "invoker" then Log.Write("[OrbProbe] autotest: нужен Invoker") return end
	B.local_cheats_apply(true)
	local sp = selfplay_on()
	if not sp then B.autotest_sp(true) end
	local ok_gt, gt = pcall(GameRules.GetGameTime)
	B.autotest = {phase = "farm", cycles = cycles, dl = ui.orb_delay and ui.orb_delay:Get() / 1000 or 0.35, sp_prev = sp, t0 = ok_gt and gt or 0, next = 0}
	Log.Write(string.format("[OrbProbe] autotest старт: циклов %d, Self-Play был %s, фарм до примочки на сферу", cycles, tostring(sp)))
end

function B.autotest_tick(t)
	local a = B.autotest
	if not a then return end
	if a.phase == "probe" then
		if not B.orb_probe then B.autotest_end("autotest done") end
		return
	end
	if t < a.next then return end
	a.next = t + 0.5
	local ok_gt, gt = pcall(GameRules.GetGameTime)
	if ok_gt and gt and gt - a.t0 > 1500 then
		pcall(Engine.ExecuteCommand, "host_timescale 1")
		B.autotest_end("autotest: 25 игровых минут без примочки на сферу, стоп, host_timescale 1")
		return
	end
	if B.orb_probe or shop_open() or dialog or buyer.socket or buyer.tool_job or B.socket_move or B.close_grid_plan then return end
	local hero = Heroes.GetLocal()
	if not (hero and Entities.Contains(hero) and Entity.IsAlive(hero)) then return end
	if not B.orb_host(hero) then return end
	local bp
	for s = 6, 8 do
		if not NPC.GetItemByIndex(hero, s) then bp = s break end
	end
	if not bp then
		a.full_since = a.full_since or t
		if t - a.full_since > 10 and not a.full_logged then
			a.full_logged = true
			Log.Write("[OrbProbe] autotest: примочка стоит, но рюкзак полон, нужен свободный слот 6-8")
		end
		return
	end
	a.full_since = nil
	pcall(Engine.ExecuteCommand, "host_timescale 1")
	Log.Write("[OrbProbe] autotest: условия есть, host_timescale 1, старт проверки")
	B.orb_probe_start(a.cycles, a.dl)
	if B.orb_probe then a.phase = "probe" else a.next = t + 3 end
end

B.HP_GEAR = {item_octarine_core = true, item_bloodstone = true, item_heart = true, item_dc_trident = true,
	item_ultimate_scepter = true, item_skadi = true, item_satanic = true, item_black_king_bar = true,
	item_hydras_breath = true, item_power_treads = true}

function B.keep_for_fight(hero, name)
	if name ~= "item_ultimate_scepter" and name ~= "item_ultimate_scepter_2" then return false end
	local key = (NPC.GetUnitName(hero) or ""):gsub("_dc$", "")
	return key == "npc_dota_hero_crystal_maiden" or key == "npc_dota_hero_largo"
end

function B.swap_hp_bonus(item, name)
	if B.HP_GEAR[name] then return true end
	local s = ITEM_DATA[name] and ITEM_DATA[name].s
	if s and ((s.str or 0) > 0 or (s.hp or 0) > 0 or (s.all or 0) > 0) then return true end
	if not item then return false end
	local ok_l, lvl = pcall(Ability.GetLevel, item)
	lvl = math.max(0, ((ok_l and tonumber(lvl)) or 1) - 1)
	for _, key in ipairs({"bonus_health", "bonus_hp", "bonus_strength", "bonus_all_stats"}) do
		local ok, val = pcall(Ability.GetLevelSpecialValueFor, item, key, lvl)
		if ok and type(val) == "number" and val > 0 then return true end
	end
	return false
end

function B.swap_locked(hero, slot, name)
	if B.keep_for_fight(hero, name) then return true end
	local hp, mhp = Entity.GetHealth(hero) or 0, Entity.GetMaxHealth(hero) or 0
	return mhp > 0 and hp < mhp * 0.5 and B.swap_hp_bonus(NPC.GetItemByIndex(hero, slot), name)
end

function B.try_swap_backpack()
	local t = os.clock()
	if B.orb_probe then return end
	if B.swap_disabled or t < (B.swap_next or 0) then return end
	if not Engine.IsInGame() or Engine.GetLevelNameShort() ~= "camp" then return end
	if not selfplay_on() or shop_open() then return end
	B.swap_next = t + 2.0
	local hero = Heroes.GetLocal()
	if not hero or not Entities.Contains(hero) then return end

	if B.pending_swap then
		local ps = B.pending_swap
		B.pending_swap = nil
		local cur = NPC.GetItemByIndex(hero, ps.dst)
		if cur and Entities.Contains(cur) and Entity.GetIndex(cur) == ps.idx then
			if ps.old_idx then B.swap_tried[ps.old_idx] = t + 15 end
			B.swap_fails = 0
			Log.Write(string.format("[Build] Переложил %s из рюкзака в слот %d вместо %s", ps.bp_name, ps.dst, ps.old_name))
		else
			B.swap_fails = (B.swap_fails or 0) + 1
			if B.swap_fails >= 3 then
				B.swap_fails, B.swap_tried, B.swap_next = 0, {}, t + 20
			end
			return
		end
	end

	local main, bp_cands, main_free, boots_main = {}, {}, false, 0
	for slot = 0, 8 do
		local it = NPC.GetItemByIndex(hero, slot)
		if it then
			if not Entities.Contains(it) then return end
			local name, idx = Ability.GetName(it), Entity.GetIndex(it)
			local boots = ITEM_DATA[name] and ITEM_DATA[name].boots == true
			if slot <= 5 then
				if boots then boots_main = boots_main + 1 end
				main[#main + 1] = {slot = slot, name = name, idx = idx, boots = boots}
			elseif t >= (B.swap_tried[idx] or 0) then
				local ok, recipe = pcall(Item.IsRecipe, it)
				local filler = B.is_raw_component(name) or B.EARLY_JUNK[name]
				if ok and not recipe and (main_free or not filler) then
					bp_cands[#bp_cands + 1] = {slot = slot, name = name, idx = idx, boots = boots, filler = filler}
				end
			end
		elseif slot <= 5 then
			main_free = true
			main[#main + 1] = {slot = slot, name = "<empty>", keep = 0}
		end
	end
	if #bp_cands == 0 then return end

	local v = B.stats_view()
	local prof = hero_profile(v)

	local sock_bonus = {}
	local gv = read_grid(true)
	if gv and gv.cells then
		for _, cell in ipairs(gv.cells) do
			local filled = 0
			for _, sk in ipairs(cell.sockets or {}) do
				if not sk.empty then
					filled = filled + ((B.orb_on() and B.orb_affix(sk)) and 200 or ((sk.rarity or 1) >= 3 and 2 or 1))
				end
			end
			if filled > 0 then sock_bonus[cell.slot] = filled * 340 end
		end
	end

	for _, dst in ipairs(main) do
		if dst.idx then
			dst.keep = B.keep_score(dst.name, prof, v, nil) + (sock_bonus[dst.slot] or 0)
			dst.lock = B.swap_locked(hero, dst.slot, dst.name)
		end
	end
	local best_bp, worst_main, best_gain, s_key
	for _, src in ipairs(bp_cands) do
		local keep = B.keep_score(src.name, prof, v, nil) + (sock_bonus[src.slot] or 0)
		for _, dst in ipairs(main) do
			local legal = not dst.lock and not (src.filler and dst.idx)
				and not (src.boots and boots_main > 0 and not dst.boots)
				and not (dst.boots and boots_main == 1 and not src.boots)
			local gain = keep - dst.keep
			if legal and (not dst.idx or gain >= 350) and (not best_gain or gain > best_gain) then
				local key = src.idx .. ":" .. dst.slot
				if t >= (B.swap_tried[key] or 0) then
					best_bp, worst_main, best_gain, s_key = src, dst, gain, key
				end
			end
		end
	end
	if not best_bp or not Entities.Contains(hero) then return end
	local shared, now = __require("assets.dc_shared"), GameRules.GetGameTime()
	if now < (shared.dodge_until or 0) or now < (shared.cog_until or 0) or shared.globe_active(hero) or shared.cog_wheels(hero, now)
		or (shared.wheels_busy and shared.wheels_busy()) then return end
	local item_idx, hero_idx = best_bp.idx, Entity.GetIndex(hero)
	local hud = Panorama.GetPanelByName("DotaHud", false)
	if not (hud and hud:IsValid()) then return end
	B.swap_tried[s_key] = t + 15
	local js = string.format(
		"try{var ot=(typeof dotaunitorder_t!=='undefined'&&dotaunitorder_t.DOTA_UNIT_ORDER_MOVE_ITEM)||19;var oi=(typeof PlayerOrderIssuer_t!=='undefined'&&PlayerOrderIssuer_t.DOTA_ORDER_ISSUER_PASSED_UNIT_ONLY)||3;if(typeof Game!=='undefined'&&Game.PrepareUnitOrders){Game.PrepareUnitOrders({OrderType:ot,TargetIndex:%d,AbilityIndex:%d,UnitIndex:%d,OrderIssuer:oi,Queue:false,ShowEffects:false});}}catch(e){}",
		math.floor(worst_main.slot), math.floor(item_idx), math.floor(hero_idx)
	)
	local ok_js = B.run_shop_script(js, hud)
	if ok_js then
		B.pending_swap = {dst = worst_main.slot, idx = item_idx, bp_name = best_bp.name, old_name = worst_main.name, old_idx = worst_main.idx}
	end
end

