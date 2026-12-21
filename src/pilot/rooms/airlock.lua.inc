local function airlock_step(hero)
	local function in_this_room(n)
		return n ~= nil and not Entity.IsDormant(n) and not plates.is_old_npc(n) and not plates.is_bad_npc(n)
	end
	local hpos_room = Entity.GetAbsOrigin(hero)
	local function pick_room_npc(pred, max_r)
		local list = {}
		for _, n in ipairs(fight.world()) do
			if n ~= hero and Entity.IsAlive(n) and in_this_room(n) then
				local nm = NPC.GetUnitName(n) or ""
				if pred(nm, n) then
					local o = Entity.GetAbsOrigin(n)
					local d = (o - hpos_room):Length2D()
					if d <= (max_r or 4600) then
						local vis = plates.point_visible(o)
						list[#list + 1] = {n = n, o = o, d = d, vis = vis}
					end
				end
			end
		end
		if #list == 0 then return nil, math.huge end
		local best_it, best_sc = nil, math.huge
		for _, it in ipairs(list) do
			local ok, plen = plates.near_path_ok(hpos_room, it.o, 220)
			if ok then
				local sc = plen
				if it.vis == false then sc = sc + 2800 end
				if it.d > 260 and plen > it.d * 2.8 + 750 then sc = sc + 2200 end
				if sc < best_sc then best_sc, best_it = sc, it end
			end
		end
		if best_it then return best_it.n, best_it.d end
		return nil, math.huge
	end
	if not ui.objectives:Get() then return false end

	local function hero_chest_channeling()
		if NPC.IsChannellingAbility(hero) then return true end
		for _, m in ipairs(NPC.GetModifiers(hero) or {}) do
			local mn = (Modifier.GetName(m) or ""):lower()
			if mn:find("open_chest", 1, true) or mn:find("channel_chest", 1, true)
				or mn:find("channel_outpost", 1, true) or mn:find("elite_chest", 1, true) then
				return true
			end
		end
		return false
	end
	local function find_chest_spell()
		local direct = NPC.GetAbility(hero, "ability_dark_carnival_open_chest")
			or NPC.GetAbility(hero, "ability_dark_carnival_channel_chest")
			or NPC.GetAbility(hero, "ability_dark_carnival_channel_outpost")
			or NPC.GetAbility(hero, "ability_capture")
		if direct then return direct end
		for ai = 0, 15 do
			local ab = NPC.GetAbilityByIndex(hero, ai)
			if ab then
				local an = (Ability.GetName(ab) or ""):lower()
				if an ~= "" and not an:find("^special_bonus") and not an:find("balloon", 1, true) and not an:find("pie", 1, true)
					and (an:find("open_chest", 1, true) or an:find("channel_chest", 1, true) or an:find("capture", 1, true)
						or (an:find("dark_carnival", 1, true) and (an:find("chest", 1, true) or an:find("interact", 1, true)))) then
					return ab
				end
			end
		end
		return nil
	end
	local function is_backstage_chest(name, n, for_quest)
		if not name or name == "" then return false end
		local ln = name:lower()
		if ln:find("ringmaster_box", 1, true) or ln:find("mystery_box", 1, true)
			or ln:find("thinker", 1, true) or ln:find("shopkeeper", 1, true) then
			return false
		end
		local is_elite = (ln == "npc_dota_dark_carnival_elite_chest")
		local is_ch = is_elite
			or ln:find("chest", 1, true) ~= nil
			or ln:find("treasure", 1, true) ~= nil
			or ln:find("coffer", 1, true) ~= nil
			or ln:find("strongbox", 1, true) ~= nil
			or ln == "npc_dota_crate" or ln == "npc_dota_vase"
		if not is_ch then return false end
		local idx = Entity.GetIndex(n)
		if for_quest then
			if not is_elite or NPC.HasModifier(n, "modifier_dark_carnival_teleport_then_delete") then return false end
			local st_q = Enum.ModifierState and Enum.ModifierState.MODIFIER_STATE_OUT_OF_GAME
			if st_q and NPC.HasState(n, st_q) then return false end
			if run.opened_chests and run.opened_chests[idx] then
				run.quest_chest_retry = run.quest_chest_retry or {}
				local rt = run.quest_chest_retry[idx] or (now() + 4)
				run.quest_chest_retry[idx] = rt
				if now() < rt then return false end
				run.opened_chests[idx], run.quest_chest_retry[idx] = nil, nil
			end
			return true
		end
		if run.opened_chests and run.opened_chests[idx] then return false end
		if is_elite and not for_quest and run.objectives and run.objectives.OpenEliteChest == true then
			run.opened_chests = run.opened_chests or {}
			run.opened_chests[idx] = true
			return false
		end
		local st_enum = Enum.ModifierState
		local st_oog = st_enum and st_enum.MODIFIER_STATE_OUT_OF_GAME
		local st_unsel = st_enum and st_enum.MODIFIER_STATE_UNSELECTABLE
		if (st_oog and NPC.HasState(n, st_oog))
			or (not for_quest and st_unsel and NPC.HasState(n, st_unsel)) then
			run.opened_chests = run.opened_chests or {}
			run.opened_chests[idx] = true
			return false
		end
		if NPC.HasModifier(n, "modifier_dark_carnival_teleport_then_delete") then return false end
		for _, m in ipairs(NPC.GetModifiers(n) or {}) do
			local mn = (Modifier.GetName(m) or ""):lower()
			if mn:find("opened", 1, true) or mn:find("looted", 1, true) or mn:find("empty", 1, true)
				or mn:find("chest_open", 1, true) or mn:find("claimed", 1, true)
				or mn:find("complete", 1, true) or mn:find("captured", 1, true)
				or mn:find("unlocked", 1, true) or mn:find("activated", 1, true)
				or mn:find("already_open", 1, true) or mn:find("reward_given", 1, true)
				or mn:find("disabled", 1, true) or mn:find("inactive", 1, true)
				or mn:find("_used", 1, true) or mn:find("chest_used", 1, true) then
				run.opened_chests = run.opened_chests or {}
				run.opened_chests[idx] = true
				return false
			end
		end
		return true
	end
	local function open_chest_npc(chest, is_quest)
		local idx = Entity.GetIndex(chest)
		local ok_cn, cn_tmp = pcall(NPC.GetUnitName, chest)
		local cname = ((ok_cn and cn_tmp) or "chest"):lower()
		local cpos = Entity.GetAbsOrigin(chest)
		local cd = (cpos - hpos_room):Length2D()
		local t = now()
		run.opened_chests = run.opened_chests or {}
		local cw = run.chest_watch
		if not cw or cw.idx ~= idx then
			cw = {idx = idx, started = t, arrived = nil, wait_until = 0, tries = 0, channeling = false, chan_end = nil, room = run.encounter}
			run.chest_watch = cw
		end
		local is_elite = (cname == "npc_dota_dark_carnival_elite_chest")
		if is_elite and run.objectives and run.objectives.OpenEliteChest == true then
			run.opened_chests[idx] = true
			run.chest_watch = nil
			run.chest_stick = nil
			run.chest_loot_until = t + 2.6
			run.next_pickup_scan = 0
			return false
		end
		if hero_chest_channeling() then
			cw.channeling = true
			cw.chan_end = nil
			cw.arrived = cw.arrived or t
			cw.tries = 0
			set_task("chest")
			run.chest_loot_until = t + 2.6
			if t - cw.started < 11.5 then return true end
		elseif cw.channeling then
			cw.chan_end = cw.chan_end or t
			if t - cw.chan_end >= 0.45 then
				run.opened_chests[idx] = true
				run.chest_watch = nil
				run.chest_stick = nil
				run.chest_loot_until = t + 2.6
				run.next_pickup_scan = 0
				log("chest: channel finished", cname, idx)
				return false
			end
			set_task("chest")
			return true
		end
		if not cw.channeling and (cw.tries or 0) >= 6 and cw.arrived and t - cw.arrived > 3.5 then
			run.opened_chests = run.opened_chests or {}
			run.opened_chests[idx] = true
			run.chest_watch = nil
			run.chest_stick = nil
			log("chest: giving up (no channel after 6 tries)", cname, idx)
			return false
		end
		if cd <= 220 then cw.arrived = cw.arrived or t end
		local ally_ch = false
		if cd <= 420 then
			for _, u in ipairs(fight.heroes()) do
				if u ~= hero and Entity.IsAlive(u) and NPC.IsHero(u) and not NPC.IsIllusion(u) and Entity.IsSameTeam(hero, u) then
					if (Entity.GetAbsOrigin(u) - cpos):Length2D() <= 240 and NPC.IsChannellingAbility(u) then
						ally_ch = true
						break
					end
				end
			end
		end
		local arrive_lim = ally_ch and 6.0 or (is_quest and 3.8 or 2.6)
		if (cw.arrived and t - cw.arrived > arrive_lim) or (t - cw.started > 9.5) then
			run.opened_chests[idx] = true
			run.chest_watch = nil
			run.chest_stick = nil
			run.chest_loot_until = t + 2.0
			local mnames = {}
			for _, m in ipairs(NPC.GetModifiers(chest) or {}) do
				local mn = Modifier.GetName(m) or ""
				if mn ~= "" and #mnames < 4 then mnames[#mnames + 1] = mn end
			end
			log("chest: done/skip", cname, idx, #mnames > 0 and table.concat(mnames, ",") or "nomods")
			return false
		end
		if not plates.watch_approach(hero, chest, cname) then
			run.opened_chests[idx] = true
			run.chest_watch = nil
			run.chest_stick = nil
			return false
		end
		set_task("chest")
		run.chest_loot_until = t + 2.2
		local is_crate = (cname == "npc_dota_crate" or cname == "npc_dota_vase")
		local inv_s = Enum.ModifierState and Enum.ModifierState.MODIFIER_STATE_INVULNERABLE or 8
		local can_hit = (not Entity.IsSameTeam(hero, chest)) and not NPC.HasState(chest, inv_s)
		if is_crate and can_hit then
			if t >= (cw.wait_until or 0) then
				cw.wait_until = t + 0.75
				order(ORDER.DOTA_UNIT_ORDER_ATTACK_TARGET, chest)
			end
			return true
		end
		if t < (cw.wait_until or 0) and cd <= 420 then
			return true
		end
		if cd > 360 then
			if cd < (cw.best_d or math.huge) - 60 then cw.best_d, cw.started = cd, t end
			walk_to(cpos)
			return true
		end
		cw.tries = (cw.tries or 0) + 1
		local cspell = find_chest_spell()
		local can_spell = cspell ~= nil and Ability.IsCastable(cspell, NPC.GetMana(hero))
		local m = cw.tries % 3
		if can_spell and (cw.tries % 2 == 1) then
			Ability.CastTarget(cspell, chest, false, ext.enabled(), true, TAG)
			log("chest: cast interact", Ability.GetName(cspell) or "?", string.format("d=%.0f", cd))
			run.last_move = nil
			cw.wait_until = t + 0.85
		elseif m == 1 then
			run.last_move = nil
			order(ORDER.DOTA_UNIT_ORDER_MOVE_TO_TARGET, chest, nil, nil, true)
			cw.wait_until = t + (cd > 200 and 1.3 or 0.65)
		elseif m == 2 then
			if not order_interact(chest) then
				order(ORDER.DOTA_UNIT_ORDER_ATTACK_TARGET, chest, nil, nil, true)
			end
			cw.wait_until = t + 0.65
		else
			run.last_move = nil
			order(ORDER.DOTA_UNIT_ORDER_ATTACK_TARGET, chest, nil, nil, true)
			cw.wait_until = t + 0.65
		end
		return true
	end

