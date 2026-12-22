function B.local_cheats_apply(on)
	local cmds = on and {"sv_cheats true", "dota_hero_god_mode true", "host_timescale 3"} or {"host_timescale 1", "dota_hero_god_mode false"}
	for _, c in ipairs(cmds) do pcall(Engine.ExecuteCommand, c) end
	Log.Write("[LocalTest] " .. table.concat(cmds, "; "))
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
	if #bp_cands == 0 or NPC.IsStunned(hero) or NPC.IsChannellingAbility(hero) then return end
	local shared = __require("assets.dc_shared")
	local fighting = not shared.in_airlock and #__require("assets.dc_fight").enemies(hero, Entity.GetAbsOrigin(hero), 1600) > 0
	if fighting and not main_free then return end

	local v = B.stats_view()
	local prof = hero_profile(v)

	local sock_bonus = {}
	local gv = read_grid(true)
	if gv and gv.cells then
		for _, cell in ipairs(gv.cells) do
			local filled = 0
			for _, sk in ipairs(cell.sockets or {}) do
				if not sk.empty then
					filled = filled + ((sk.rarity or 1) >= 3 and 2 or 1)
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
			local legal = not dst.lock and not (fighting and dst.idx) and not (src.filler and dst.idx)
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
	local now = GameRules.GetGameTime()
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

