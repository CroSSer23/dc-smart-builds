function plates.relic_on(hero, key)
	local stem = "dark_carnival_relic_" .. key
	return NPC.HasModifier(hero, "modifier_item_" .. stem) or NPC.HasModifier(hero, "modifier_" .. stem)
		or NPC.GetItem(hero, "item_" .. stem, true) ~= nil
end

function plates.skill_open(hero, key, lvl, t)
	local function get(id)
		local nm = key .. "_" .. id
		return NPC.GetAbility(hero, nm .. "_dc") or NPC.GetAbility(hero, nm)
	end
	local function free(ab, any)
		if ab and (any or Ability.GetLevel(ab) == 0) and not Ability.IsHidden(ab) and Ability.CanBeUpgraded(ab)
			and t >= (run.train_blocked[Entity.GetIndex(ab)] or 0) then return ab end
		return nil
	end
	local function first(id) return free(get(id)) end
	local function any(id) return free(get(id), true) end
	local has = plates.relic_on
	if key == "marci" and lvl >= 2 then
		local ab = any("unleash") or first("companion_run")
		if ab then return ab, "marci" end
	end
	for _, plan in ipairs(plates.SOUV[key] or {}) do
		if has(hero, plan[1]) then
			for i = 2, #plan do
				local ab = first(plan[i])
				if ab then return ab, "souvenir " .. plan[1] end
			end
		end
	end
	if key == "bex" and lvl >= 3 then
		local grip, q, e = first("eldritch_grasp"), get("cosmic_horrors"), get("shriek")
		if grip and not (lvl >= 6 and any("howling_mass")) and q and e and Ability.GetLevel(q) > 0 and Ability.GetLevel(e) > 0
			and (lvl >= 4 or has(hero, "deploy_turrets") or has(hero, "supernova")) then
			return grip, "early grasp"
		end
	elseif key == "techies" and lvl >= 4 then
		local w = first("reactive_tazer")
		if w and not (lvl >= 6 and any("land_mines")) then return w, "early disarm" end
	elseif key == "spirit_breaker" then
		local ab = (has(hero, "planeshifting_gauntlets") and first("nether_strike"))
			or first("greater_bash") or (has(hero, "imperators_regalia") and first("bulldoze"))
			or first("charge_of_darkness") or first("bulldoze")
		if ab then return ab, "sb_open" end
	elseif key == "crystal_maiden" then
		local ab = (has(hero, "arctic_coat") and first("freezing_field"))
			or (has(hero, "miniature_igloo") and first("frostbite"))
			or first("crystal_nova") or first("frostbite") or first("brilliance_aura")
		if ab then return ab, "cm_open" end
	elseif key == "gyrocopter" then
		local radio = has(hero, "aviators_radio")
		local ab = ((radio or has(hero, "wingmans_badge")) and first("call_down")) or (radio and first("homing_missile"))
			or (has(hero, "rocket_rig") and first("rocket_barrage"))
			or first("flak_cannon") or first("rocket_barrage") or first("homing_missile")
		if ab then return ab, "gyro_open" end
	elseif key == "hoodwink" then
		local calt, bnet, lens, seed = has(hero, "conifer_caltrops"), has(hero, "bandits_net"), has(hero, "squirrel_scope"), has(hero, "seed_repeater")
		if calt or bnet or lens or seed then
			local ab = (lens and first("sharpshooter")) or (bnet and first("bushwhack"))
				or first("acorn_shot") or (calt and first("scurry")) or first("bushwhack")
				or first("scurry") or any("sharpshooter") or (bnet and not calt and any("bushwhack"))
				or any("acorn_shot") or (calt and any("scurry"))
			if ab then return ab, "hw_relic" end
		end
	elseif key == "venomancer" then
		for _, id in ipairs({"noxious_plague", "plague_ward", "snakekiss", "venomous_gale"}) do
			local ab = first(id)
			if ab then return ab, "veno_open" end
		end
	elseif key == "largo" then
		local ab = first("amphibian_rhapsody")
		if ab then return ab, "largo_rescue" end
	end
	return nil
end

function plates.wait_prize(hero, t)
	if NPC.GetCurrentLevel(hero) ~= 1 then return false end
	local obj = run.objectives or {}
	local enc = run.encounter or ""
	if obj.Survive == false or obj.DefeatBoss == false or enc:find("^combat_") then return false end
	local w = run.skill_prize
	if not w or w.hero ~= hero or t < w.start then
		w = {hero = hero, start = t}
		run.skill_prize = w
	end
	if w.done or t - w.start >= 14 then return false end
	if obj.ClaimDoorPrize == false then
		w.last = t
		return true
	end
	if not w.last and not run.in_airlock and obj.ClaimDoorPrize == nil and enc ~= "" then return false end
	if t - (w.last or w.start) < 1.12 then
		if not w.poll or t >= w.poll then
			w.poll = t + 0.12
			for _, m in ipairs(NPC.GetModifiers(hero) or {}) do
				local nm = Modifier.GetName(m) or ""
				if nm:find("^modifier_item_dark_carnival_relic_") or nm:find("^modifier_dark_carnival_relic_") then
					w.done = true
					return false
				end
			end
		end
		return true
	end
	w.done = true
	return false
end

local function next_skill(hero)
	local t = now()
	local h_lvl = NPC.GetCurrentLevel(hero)
	local npc_name = NPC.GetUnitName(hero)
	local hkey = hero_key(hero)
	local is_invoker = hkey == "invoker"
	local INVOKED_SPELLS = {
		invoker_sun_strike = true, invoker_cataclysm = true, invoker_chaos_meteor = true,
		invoker_emp = true, invoker_tornado = true, invoker_deafening_blast = true,
		invoker_cold_snap = true, invoker_forge_spirit = true, invoker_alacrity = true,
		invoker_ghost_walk = true, invoker_ice_wall = true,
	}
	local function invoke_locked(nm)
		if not is_invoker or not nm then return false end
		local ln = nm:lower()
		if ln:find("_dc$") then ln = ln:gsub("_dc$", "") end
		if INVOKED_SPELLS[ln] then return true end
		return false
	end
	local function train_skipped(nm)
		if not nm or nm == "" then return false end
		local ln = nm:lower()
		if ln:gsub("_dc$", "") == "marci_companion_run" then return false end
		if ln:find("largo", 1, true) and (ln:find("frogstomp", 1, true) or ln:find("croak", 1, true)
			or ln:find("lick", 1, true) or ln:find("amphibian", 1, true) or ln:find("rhapsody", 1, true)) then
			return false
		end
		if is_invoker and (ln:find("^invoker_quas") or ln:find("^invoker_wex")
			or ln:find("^invoker_exort") or ln:find("^invoker_invoke")) then
			return false
		end
		if ln:find("timber_chain", 1, true) then return false end
		return fight.skipped(nm)
	end

	if hkey:gsub("_dc$", "") == "axe" then
		local drum = "item_dark_carnival_relic_red_mist_war_drum"
		local equipped = (NPC.HasModifier and NPC.HasModifier(hero, "modifier_" .. drum))
			or (NPC.GetItem and NPC.GetItem(hero, drum, true))
		local call
		for i=0,5 do
			local ab = NPC.GetAbilityByIndex(hero, i)
			if ab and not Ability.IsHidden(ab) and Ability.CanBeUpgraded(ab)
				and t >= (run.train_blocked[Entity.GetIndex(ab)] or 0) then
				if Ability.IsUltimate(ab) then return ab, "plan" end
				if (Ability.GetName(ab) or ""):gsub("_dc$", "") == "axe_berserkers_call"
					and (equipped or (h_lvl >= 2 and Ability.GetLevel(ab) == 0)) then call = ab end
			end
		end
		if call then return call, "plan" end
	end

	if ui.ported_extra:Get() then
		local op_ab, op_tag = plates.skill_open(hero, (hkey:gsub("_dc$", "")), h_lvl, t)
		if op_ab then return op_ab, op_tag end
	end

	local view = STATS and STATS.view and STATS.view(npc_name) or nil
	local sorder = view and view.data and view.data.skill_order
	if type(sorder) == "table" and #sorder > 0 then
		local by_name = {}
		local spent = 0
		local counted = {}
		for i = 0, 23 do
			local ab = NPC.GetAbilityByIndex(hero, i)
			if ab and not Ability.IsHidden(ab) then
				local nm = Ability.GetName(ab)
				if nm and nm ~= "" and not nm:find("^seasonal_") then
					by_name[nm] = ab
					local base = nm:gsub("_dc$", "")
					if not by_name[base] then by_name[base] = ab end
				end
			end
		end
		local function resolve_ab(raw)
			if type(raw) ~= "string" then return nil end
			return by_name[raw] or by_name[raw:gsub("_dc$", "")] or by_name[raw .. "_dc"]
		end
		for _, raw in ipairs(sorder) do
			local ab = resolve_ab(raw)
			if ab and not counted[ab] then
				counted[ab] = true
				spent = spent + Ability.GetLevel(ab)
			end
		end
		local free = math.max(1, Hero.GetAbilityPoints(hero) or 1)
		local win_end = math.min(#sorder, spent + free)
		local function pick_from_range(limit)
			local want, chosen, chosen_ult = {}, nil, false
			for i = 1, limit do
				local ab = resolve_ab(sorder[i])
				if ab then
					want[ab] = (want[ab] or 0) + 1
					local cur_lvl = Ability.GetLevel(ab)
					if want[ab] > cur_lvl then
						local idx = Entity.GetIndex(ab)
						local blocked = run.train_blocked[idx]
						local nm = Ability.GetName(ab) or ""
						local is_dead_talent = nm:find("^special_bonus") ~= nil and nm:find("^special_bonus_attributes") == nil
						local skip_early = train_skipped(nm) and h_lvl < 12
						if (not is_dead_talent) and Ability.CanBeUpgraded(ab) and not (blocked and t < blocked) and not skip_early and not invoke_locked(nm) then
							local is_ult = Ability.IsUltimate(ab)
							if not chosen or (is_ult and not chosen_ult) then
								chosen, chosen_ult = ab, is_ult
							end
						end
					end
				end
			end
			return chosen
		end
		local brain_pick = pick_from_range(win_end) or (win_end < #sorder and pick_from_range(#sorder) or nil)
		if brain_pick then
			return brain_pick, "brain"
		end
	end

	local plan = HERO_PLAN[hkey]
	local order_of = {}
	if plan then
		for i, name in ipairs(plan.abilities) do order_of[name] = i end
	end
	local best, best_rank
	for i = 0, 23 do
		local ab = NPC.GetAbilityByIndex(hero, i)
		local blocked = ab and run.train_blocked[Entity.GetIndex(ab)]
		if ab and Ability.CanBeUpgraded(ab) and not Ability.IsHidden(ab) and not (blocked and t < blocked) and not invoke_locked(Ability.GetName(ab)) then
			local name = Ability.GetName(ab)
			local short = name:gsub("^dc_", ""):gsub("^" .. hkey .. "_", ""):gsub("_dc$", "")
			local rank
			if name:find("^special_bonus_attributes") then
				rank = 700
			elseif name:find("^special_bonus") then
				rank = nil
			elseif name:find("^seasonal_") then
				rank = nil
			elseif train_skipped(name) then
				rank = h_lvl >= 12 and 950 or nil
			elseif Ability.IsUltimate(ab) then
				rank = 0
			elseif order_of[short] then
				local level = Ability.GetLevel(ab)
				rank = level == 0 and (10 + order_of[short]) or (20 + order_of[short] * 10 + level)
			else
				local info = fight.spell_info(ab)
				local damaging = info and (info.kind == "around" or info.kind == "ground" or info.kind == "line" or info.kind == "unit")
				rank = (Ability.GetLevel(ab) == 0 and 50 or 100) + (damaging and 0 or 50) + Ability.GetLevel(ab) * 5 + i
			end
			if rank and (not best_rank or rank < best_rank) then best, best_rank = ab, rank end
		end
	end
	return best, "plan"
end

