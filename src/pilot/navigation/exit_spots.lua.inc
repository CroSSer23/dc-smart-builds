local function exit_spot(hero, allow_fallback)
	if run.arrow then return run.arrow end
	local cached = run.exit_cache
	local spot = nil
	if cached and now() < cached.until_t and (cached.pos or not allow_fallback) then
		spot = cached.pos
	else
		local safe = run.safe
		local pick = nearest_npc(hero, function(name, npc)
			if name ~= "npc_dota_building_airlock_indicator" or plates.is_old_npc(npc) then return false end
			local p = Entity.GetAbsOrigin(npc)
			return not plates.is_old_point(p, 420) and (not safe or (p - safe):Length2D() > 1500)
		end)
		if not pick and safe then
			local farthest, far_d = nil, 450
			for _, npc in ipairs(fight.world()) do
				if Entity.IsAlive(npc) and NPC.GetUnitName(npc) == "npc_dota_building_airlock_indicator" and not plates.is_old_npc(npc) then
					local no = Entity.GetAbsOrigin(npc)
					if not plates.is_old_point(no, 420) then
						local d = (no - safe):Length2D()
						if d > far_d then farthest, far_d = npc, d end
					end
				end
			end
			pick = farthest
		end
		spot = pick and Entity.GetAbsOrigin(pick)
		if spot then run.exit_last = spot else spot = run.exit_last end
		run.exit_cache = {pos = spot, until_t = now() + 2.5}
	end
	if spot or not allow_fallback then return spot end
	local hpos = Entity.GetAbsOrigin(hero)
	local peers, rpeers, team_c = plates.ally_info(hero)
	for _, rp in ipairs(rpeers) do
		if rp.pos and not plates.is_old_point(rp.pos, 420) then return rp.pos end
	end
	local al = find_airlock(hero)
	if al and Entities.Contains(al) then
		local ao = Entity.GetAbsOrigin(al)
		if ao and not plates.is_old_point(ao, 420)
			and (not run.safe or (ao - run.safe):Length2D() > 500)
			and (not plates.near_path_ok or plates.near_path_ok(hpos, ao, 160)) then
			return ao
		end
	end
	local next_npc = nearest_npc(hero, function(name, n)
		if plates.is_old_npc(n) or plates.is_bad_npc(n) then return false end
		local is_room = (name == SHOPKEEPER) or (name:find(NPC_PREFIX, 1, true) == 1)
			or (name == "npc_dota_dark_carnival_elite_chest") or (name:find("door_prize", 1, true) ~= nil)
		if not is_room then return false end
		local no = Entity.GetAbsOrigin(n)
		if plates.is_old_point(no, 420) then return false end
		return (not plates.near_path_ok) or plates.near_path_ok(hpos, no, 160)
	end, 4800)
	if next_npc then
		return Entity.GetAbsOrigin(next_npc)
	end
	if team_c and (team_c - hpos):Length2D() > 300 and not plates.is_old_point(team_c, 420)
		and ((not run.safe) or (team_c - run.safe):Length2D() > (hpos - run.safe):Length2D() + 140)
		and ((not plates.near_path_ok) or plates.near_path_ok(hpos, team_c, 160)) then
		return team_c
	end
	local lead_p, lead_d = nil, (run.safe and (hpos - run.safe):Length2D() + 180 or 320)
	for _, pe in ipairs(peers) do
		if pe.pos and not plates.is_old_point(pe.pos, 420) and (pe.pos - hpos):Length2D() > 300 then
			local pd = run.safe and (pe.pos - run.safe):Length2D() or (pe.pos - hpos):Length2D()
			if pd > lead_d and ((not plates.near_path_ok) or plates.near_path_ok(hpos, pe.pos, 160)) then
				lead_p, lead_d = pe.pos, pd
			end
		end
	end
	if lead_p then return lead_p end
	return nil
end

local function hint_spot(hero)
	if not run.hints then return nil end
	local pos = Entity.GetAbsOrigin(hero)
	local best, best_d
	for _, h in pairs(run.hints) do
		local p = h.pos
		if h.entindex and h.entindex > 0 then
			local e = Entity.Get(h.entindex)
			if e and Entity.IsEntity(e) and Entity.IsAlive(e) then p = Entity.GetAbsOrigin(e) end
		end
		if p and (math.abs(p.x) + math.abs(p.y)) > 64 then
			local d = (p - pos):Length2D()
			if d > 180 and (not best_d or d < best_d) then best, best_d = p, d end
		end
	end
	return best
end

local function hold_spot(exit, hero_pos)
	local over = run.hold_override
	if over and now() < over.until_t then return over.pos end
	local cached = run.hold
	if cached and (not cached.retry or now() < cached.retry) and (cached.exit - exit):Length2D() < 50 then return cached.pos end
	local from = hero_pos or run.safe or exit
	local dx, dy = from.x - exit.x, from.y - exit.y
	local len = math.sqrt(dx * dx + dy * dy)
	local base_a = len > 1 and math.atan(dy, dx) or 0
	local spot = nil
	if len > 1 then
		for _, d in ipairs({420, 540, 280}) do
			local p = Vector(exit.x + dx / len * d, exit.y + dy / len * d, exit.z)
			if GridNav.IsTraversable(p) and clear_line(exit, p) and (not hero_pos or plates.path_ok(hero_pos, p)) then
				spot = p
				break
			end
		end
	end
	if not spot then
		local best_p, best_sc = nil, math.huge
		for _, d in ipairs({420, 300, 620}) do
			for k = 0, 4 do
				local ang = base_a + (k == 0 and 0 or ((k % 2 == 1 and 1 or -1) * math.ceil(k / 2) * 0.78539816))
				local p = Vector(exit.x + math.cos(ang) * d, exit.y + math.sin(ang) * d, exit.z)
				if (p.x - exit.x) * dx + (p.y - exit.y) * dy >= 0
					and GridNav.IsTraversable(p) and ((not hero_pos) or plates.path_ok(hero_pos, p)) then
					local sc = d + math.abs(math.atan(math.sin(ang - base_a), math.cos(ang - base_a))) * 140
					if sc < best_sc then best_p, best_sc = p, sc end
				end
			end
			if best_p then break end
		end
		spot = best_p
	end
	if not hero_pos then return spot or run.safe end
	local keep = cached and (cached.exit - exit):Length2D() < 50 and cached or nil
	if not spot then
		run.hold = {exit = exit, pos = hero_pos, retry = now() + 1, prepare_at = keep and keep.prepare_at, crowd_approach = keep and keep.crowd_approach}
		return hero_pos
	end
	run.hold = {exit = exit, pos = spot, prepare_at = keep and keep.prepare_at, crowd_approach = keep and keep.crowd_approach}
	return spot
end

local function plate_spots(hero, airlock)
	local _, ready, team_c = plates.ally_info(hero)
	local c = airlock and Entity.GetAbsOrigin(airlock) or nil
	local avoid_p = run.in_airlock and run.airlock_entry or ((not backstage_open() and plates.start_is_old()) and run.stage_start_pos or nil)
	local avoid_r = run.in_airlock and 560 or 680
	if ready[1] and (not c or (ready[1].pos - c):Length2D() > 550) then
		local cl = plates.find_cluster(hero, ready[1].pos, 4200, avoid_p, avoid_r)
		if #cl >= 2 then return cl end
	end
	if not c then
		return plates.find_cluster(hero, run.arrow or team_c, 4800, avoid_p, avoid_r)
	end
	local anchor = (ready[1] and ready[1].pos) or team_c or Entity.GetAbsOrigin(hero)
	local npc = nearest_npc(hero, function(name, n)
		return (name:find(NPC_PREFIX, 1, true) == 1 or name == SHOPKEEPER) and not plates.is_old_npc(n)
	end, 4200)
	if npc and not ready[1] and run.in_airlock then anchor = Entity.GetAbsOrigin(npc) end
	local rx, ry = anchor.x - c.x, anchor.y - c.y
	if math.abs(rx) >= math.abs(ry) then rx, ry = rx > 0 and 1 or -1, 0 else rx, ry = 0, ry > 0 and 1 or -1 end
	local front, both = {}, {}
	local entry = run.in_airlock and run.airlock_entry or nil
	local all_props = plates.get_scene_lists()
	for _, e in ipairs(all_props) do
		if Entities.Contains(e) then
			local o = Entity.GetAbsOrigin(e)
			local d_entry = entry and (o - entry):Length2D() or 9999
			if d_entry >= 260 then
				local dx, dy = o.x - c.x, o.y - c.y
				local d = math.sqrt(dx * dx + dy * dy)
				if d_entry >= 320 and d > 95 and d < 580 and dx * rx + dy * ry > 5 and GridNav.IsTraversable(o) then
					front[#front + 1] = o
				end
				if d > 85 and d < 760 and GridNav.IsTraversable(o) then both[#both + 1] = o end
			end
		end
	end
	if #front >= 2 then return front end
	local paired = {}
	for i, a in ipairs(both) do
		for j, b in ipairs(both) do
			if i ~= j and math.abs(a.z - b.z) < 40 then
				local pd = (a - b):Length2D()
				if pd >= 85 and pd <= 340 then paired[#paired + 1] = a break end
			end
		end
	end
	if #paired >= 2 then return paired end
	if #front > 0 then return front end
	local cl = plates.find_cluster(hero, run.arrow or team_c or c, 4800, avoid_p, avoid_r)
	if #cl >= 2 then return cl end
	return both
end

function plates.assign_spot(hero, peers, points, claimed)
	if #points <= 1 then return points[1] end
	local options, assigned, used = {}, {}, {}
	local function add_opts(u, origin)
		local id = Entity.GetIndex(u)
		for _, pt in ipairs(points) do
			local d = (pt - origin):Length2D()
			if u == hero or (d <= 1150 and math.abs(pt.z - origin.z) <= 90) then
				options[#options + 1] = {id = id, pt = pt, distance = math.floor(d / 24)}
			end
		end
	end
	add_opts(hero, Entity.GetAbsOrigin(hero))
	for _, peer in ipairs(peers) do
		if not peer.ready and not peer.old_start and not peer.mounted and not (claimed and claimed[peer.unit]) then add_opts(peer.unit, peer.pos) end
	end
	table.sort(options, function(a, b)
		if a.distance ~= b.distance then return a.distance < b.distance end
		if a.id ~= b.id then return a.id < b.id end
		if a.pt.x ~= b.pt.x then return a.pt.x < b.pt.x end
		return a.pt.y < b.pt.y
	end)
	local me, closest_pt = Entity.GetIndex(hero), nil
	for _, pick in ipairs(options) do
		if pick.id == me and not closest_pt then closest_pt = pick.pt end
		if not assigned[pick.id] and not used[pick.pt] then
			if pick.id == me then return pick.pt end
			assigned[pick.id], used[pick.pt] = true, true
		end
	end
	return closest_pt
end

