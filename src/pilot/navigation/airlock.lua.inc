function plates.is_bad_npc(npc)
	if not npc or not run.bad_airlock_npcs then return false end
	local t = now()
	local idx = Entity.GetIndex(npc)
	local rec = run.bad_airlock_npcs[idx]
	if rec and t < rec.until_t then return true end
	local o = Entity.GetAbsOrigin(npc)
	if o then
		for _, r in pairs(run.bad_airlock_npcs) do
			if t < r.until_t and r.pos then
				local dx, dy = o.x - r.pos.x, o.y - r.pos.y
				if dx * dx + dy * dy <= 165 * 165 then return true end
			end
		end
	end
	return false
end

function plates.ban_npc(npc, dur, reason)
	if not npc then return end
	run.bad_airlock_npcs = run.bad_airlock_npcs or {}
	local idx = Entity.GetIndex(npc)
	local o = Entity.GetAbsOrigin(npc)
	run.bad_airlock_npcs[idx] = {until_t = now() + (dur or 45), pos = o and {x = o.x, y = o.y, z = o.z or 0} or nil}
	log("airlock: banned unreachable target", NPC.GetUnitName(npc) or "?", idx, reason or "wall")
end

function plates.track_airlock_entities(hero)
	if not run.in_airlock or not hero then return end
	local t = now()
	if t < (run.next_al_track or 0) then return end
	run.next_al_track = t + 0.8
	if type(run.cur_airlock_seen) ~= "table" or type(run.cur_airlock_seen.npcs) ~= "table" or type(run.cur_airlock_seen.als) ~= "table" then
		run.cur_airlock_seen = {npcs = {}, als = {}}
	end
	local seen_n = run.cur_airlock_seen.npcs
	local seen_a = run.cur_airlock_seen.als
	local hpos = Entity.GetAbsOrigin(hero)
	for _, n in ipairs(fight.world()) do
		if Entity.IsAlive(n) and not Entity.IsDormant(n) then
			local nm = NPC.GetUnitName(n) or ""
			if nm:find(NPC_PREFIX, 1, true) == 1 or nm == SHOPKEEPER or nm == "npc_dota_dark_carnival_shrine"
				or nm == "npc_dota_dark_carnival_elite_chest" or nm:find("door_prize", 1, true)
				or nm == "npc_dota_building_airlock_indicator" then
				local o = Entity.GetAbsOrigin(n)
				if o and (o - hpos):Length2D() < 1600 and plates.point_visible(o) ~= false then
					seen_n[Entity.GetIndex(n)] = o
				end
			end
		end
	end
	local _, airlocks = plates.get_scene_lists()
	for _, e in ipairs(airlocks) do
		if Entities.Contains(e) and not Entity.IsDormant(e) then
			local o = Entity.GetAbsOrigin(e)
			if o and (o - hpos):Length2D() < 1600 and plates.point_visible(o) ~= false then
				seen_a[Entity.GetIndex(e)] = o
			end
		end
	end
end

function plates.retire_airlock(origin_override)
	run.old_npcs = run.old_npcs or {}
	run.old_airlocks = run.old_airlocks or {}
	run.old_npc_pts = run.old_npc_pts or {}
	run.old_al_pts = run.old_al_pts or {}
	run.old_plate_pts = run.old_plate_pts or {}
	if run.cur_airlock_seen then
		for idx, o in pairs(run.cur_airlock_seen.npcs or {}) do
			run.old_npcs[idx] = o
			push_old_pt(run.old_npc_pts, o, 110)
		end
		for idx, o in pairs(run.cur_airlock_seen.als or {}) do
			run.old_airlocks[idx] = o
			push_old_pt(run.old_al_pts, o, 140)
		end
	end
	if run.airlock and Entities.Contains(run.airlock) then
		local o = Entity.GetAbsOrigin(run.airlock)
		run.old_airlocks[Entity.GetIndex(run.airlock)] = o
		push_old_pt(run.old_al_pts, o, 140)
	end
	for idx, o in pairs(run.entry_airlocks or {}) do
		run.old_airlocks[idx] = o
		push_old_pt(run.old_al_pts, o, 140)
	end
	local hero = Heroes.GetLocal()
	local hpos = origin_override or (hero and Entity.GetAbsOrigin(hero)) or nil
	local ref = origin_override or run.airlock_entry or hpos
	local function near_room(o, r)
		if not o then return false end
		if ref and (o - ref):Length2D() < r then return true end
		if not origin_override and hpos and (o - hpos):Length2D() < r then return true end
		return false
	end
	if ref or hpos then
		local anchor_p = ref or hpos
		local retired_als = {}
		local all_ents = fight.entities()
		for _, e in ipairs(all_ents) do
			if Entity.GetClassName(e) == "CDOTA_DarkCarnival_Logic_Airlock" then
				local o = Entity.GetAbsOrigin(e)
				if near_room(o, 1100) then
					run.old_airlocks[Entity.GetIndex(e)] = o
					push_old_pt(run.old_al_pts, o, 140)
					retired_als[#retired_als + 1] = o
				end
			end
		end
		if #retired_als > 0 then
			for _, e in ipairs(all_ents) do
				if Entity.GetClassName(e) == "C_DynamicProp" then
					local o = Entity.GetAbsOrigin(e)
					if o and plates.is_button_model(plates.prop_model(e)) then
						for _, ao in ipairs(retired_als) do
							if (o - ao):Length2D() <= 460 then
								push_old_pt(run.old_plate_pts, o, 75)
								break
							end
						end
					end
				end
			end
		end
		for _, n in ipairs(fight.world()) do
			if Entity.IsAlive(n) then
				local nm = NPC.GetUnitName(n) or ""
				if nm:find(NPC_PREFIX, 1, true) == 1 or nm == SHOPKEEPER or nm == "npc_dota_dark_carnival_shrine"
					or nm == "npc_dota_dark_carnival_elite_chest" or nm:find("door_prize", 1, true)
					or nm == "npc_dota_building_airlock_indicator" then
					local o = Entity.GetAbsOrigin(n)
					local vis = plates.point_visible(o)
					local is_lit = not Entity.IsDormant(n) and vis ~= false
					local in_cur = (is_lit and near_room(o, 2600) and (not plates.near_path_ok or plates.near_path_ok(anchor_p, o, 220)))
						or near_room(o, 650)
					if in_cur then
						run.old_npcs[Entity.GetIndex(n)] = o
						push_old_pt(run.old_npc_pts, o, 110)
					end
				end
			end
		end
	end
end

local function find_airlock(hero)
	local peers, ready, team_c = plates.ally_info(hero)
	local hpos = Entity.GetAbsOrigin(hero)
	local bad_map = run.bad_airlocks or {}
	local old_map = run.old_airlocks or {}
	local function is_old_al(e, o)
		local prev = old_map[Entity.GetIndex(e)]
		if prev ~= nil and (o - prev):Length2D() < 280 then return true end
		if run.old_al_pts then
			for _, p in ipairs(run.old_al_pts) do
				local dx, dy = o.x - p.x, o.y - p.y
				if dx * dx + dy * dy <= 310 * 310 and math.abs((o.z or 0) - p.z) < 160 then
					return true
				end
			end
		end
		return false
	end
	local function ready_near(o)
		for _, rp in ipairs(ready) do
			if (rp.pos - o):Length2D() <= 680 then return true end
		end
		return false
	end
	if run.in_airlock and run.airlock and Entities.Contains(run.airlock) then
		local cidx = Entity.GetIndex(run.airlock)
		local cached_o = Entity.GetAbsOrigin(run.airlock)
		local bad = bad_map[cidx] == true or is_old_al(run.airlock, cached_o)
			or (plates.is_entry_airlock(run.airlock, cached_o) and not ready_near(cached_o))
		for _, rp in ipairs(ready) do
			if (rp.pos - cached_o):Length2D() > 700 then bad = true break end
		end
		if not bad and not ready[1] and team_c and run.airlock_entry then
			local td = (team_c - run.airlock_entry):Length2D()
			local cd = (cached_o - run.airlock_entry):Length2D()
			if td > cd + 700 and (team_c - cached_o):Length2D() > 800 then bad = true end
		end
		if not bad then return run.airlock end
		run.airlock = nil
	end
	local anchor = Entity.GetAbsOrigin(hero)
	if ready[1] then
		anchor = ready[1].pos
	elseif run.in_airlock then
		local entry = run.airlock_entry
		local npc = nearest_npc(hero, function(name, n)
			if not (name:find(NPC_PREFIX, 1, true) == 1 or name == SHOPKEEPER) then return false end
			if plates.is_old_npc(n) or plates.is_bad_npc(n) then return false end
			local no = Entity.GetAbsOrigin(n)
			if plates.point_visible(no) == false then return false end
			if plates.near_path_ok and not plates.near_path_ok(hpos, no, 150) then return false end
			return not entry or (no - entry):Length2D() > 380
		end, 4600) or nearest_npc(hero, function(name, n)
			if not (name:find(NPC_PREFIX, 1, true) == 1 or name == SHOPKEEPER) then return false end
			if plates.is_old_npc(n) or plates.is_bad_npc(n) then return false end
			local no = Entity.GetAbsOrigin(n)
			if plates.near_path_ok and not plates.near_path_ok(hpos, no, 150) then return false end
			return true
		end, 4600)
		if team_c and entry and (team_c - entry):Length2D() > 500 then
			anchor = team_c
		elseif npc then
			anchor = Entity.GetAbsOrigin(npc)
		elseif team_c then
			anchor = team_c
		elseif entry then
			local best_p, best_pd = nil, 450
			for _, pe in ipairs(peers) do
				local pd = (pe.pos - entry):Length2D()
				if pd > best_pd then best_p, best_pd = pe.pos, pd end
			end
			if best_p then anchor = best_p end
		end
	elseif run.arrow then
		anchor = run.arrow
	elseif team_c then
		anchor = team_c
	end
	local cands = {}
	local _, airlocks = plates.get_scene_lists()
	for _, e in ipairs(airlocks) do
		if Entities.Contains(e) then
			local o = Entity.GetAbsOrigin(e)
			local d = (o - anchor):Length2D()
			if d < 5800 then
				cands[#cands + 1] = {
					e = e, o = o, d = d,
					bad = bad_map[Entity.GetIndex(e)] == true,
					old = is_old_al(e, o),
					entry = plates.is_entry_airlock(e, o),
				}
			end
		end
	end
	local has_non_spawn = false
	if not run.in_airlock and run.safe and not ready[1] then
		for _, c in ipairs(cands) do
			if (c.o - run.safe):Length2D() > 850 and not c.old then has_non_spawn = true break end
		end
	end
	local best, pick = math.huge, nil
	for _, c in ipairs(cands) do
		local skip = false
		local sc = c.d
		if run.in_airlock then
			if (c.entry or c.old or c.bad) and not ready_near(c.o) then skip = true end
			if not skip and not ready_near(c.o) and plates.near_path_ok and not plates.near_path_ok(hpos, c.o, 220) then
				sc = sc + 3400
			end
		elseif not ready[1] then
			if c.old or c.bad then skip = true end
			if has_non_spawn and (c.o - run.safe):Length2D() < 750 then skip = true end
		end
		if run.in_airlock and not ready_near(c.o) and plates.point_visible(c.o) == false then
			sc = sc + 2600
		end
		if not skip and sc < best then
			best, pick = sc, c.e
		end
	end
	if run.in_airlock then run.airlock = pick end
	return pick
end

