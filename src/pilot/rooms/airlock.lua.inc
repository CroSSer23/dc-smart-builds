local function airlock_step(hero)
	local al_left = phase_left()
	if run.in_airlock and (not al_left or al_left > 8) and ext.shop_working() then
		set_task("shop", "pending")
		return true
	end
	local waiting_barrier = false
	if run.in_airlock then
		if run.airlock_clock_seen == nil then
			run.airlock_clock_seen = (al_left ~= nil)
		elseif not run.airlock_clock_seen and al_left ~= nil then
			run.airlock_clock_seen = true
			run.airlock_open_at = now()
			run.talk_watch, run.approach_watch, run.talk_direct_until = nil, nil, nil
			run.progress, run.walk_direct, run.walk_detour, run.walk_osc = nil, nil, nil, nil
			run.path, run.last_move, run.nav_stick = nil, nil, nil
			run.barrier_locked, run.barrier_cache, run.barrier_tgt = nil, nil, nil
			run.wall_cells, run.wall_version = nil, (run.wall_version or 0) + 1
			run.plate_spot, run.plate_arrived, run.plate_settled, run.plate_recheck, run.plate_direct_until = nil, nil, nil, nil, nil
			run.bad_airlock_npcs = {}
			run.talk_retries = {}
			run.shop_timeout_at = {}
			if run.talked then
				for k, v in pairs(run.talked) do
					if v == "timeout" then run.talked[k] = nil end
				end
			end
			log("airlock: barrier opened (clock started) - resetting shop/nav state")
		end
		if al_left == nil then
			local team = Entity.GetTeamNum(hero)
			for _, u in ipairs(fight.heroes()) do
				if u ~= hero and Entity.GetTeamNum(u) == team and NPC.IsHero(u) and not NPC.IsIllusion(u) then
					waiting_barrier = true
					break
				end
			end
		end
	end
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

	local function is_backstage_chest(name, n, for_quest)
		if for_quest and name ~= "npc_dota_dark_carnival_elite_chest" then return false end
		return plates.interact.chest_available(n, name, hero)
	end
	local function open_chest_npc(chest)
		return plates.interact.chest(hero, chest)
	end

