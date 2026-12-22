path_length = function(pos, goal)
	local main = run.path
	local own = main and main.goal and (main.goal - goal):Length2D() < 55
	local c = ensure_path(pos, goal, false, not own and "len_path" or nil)
	if not own then
		local lp, li = c and c.points, c and c.idx or 1
		while lp and li < #lp and (lp[li + 1] - pos):Length2D() <= (lp[li + 1] - lp[li]):Length2D() do li = li + 1 end
		if c then c.idx = li end
	end
	local points = c and c.points
	if not points or #points == 0 then return (goal - pos):Length2D() end
	local idx = math.max(1, math.min(#points, c.idx or 1))
	local sum = (points[idx] - pos):Length2D()
	for i = idx + 1, #points do
		sum = sum + (points[i] - points[i - 1]):Length2D()
	end
	return math.max((goal - pos):Length2D(), sum + (points[#points] - goal):Length2D())
end

function plates.path_ok(from, to)
	if not from or not to then return false, math.huge, false end
	local d = (to - from):Length2D()
	local t = now()
	plates.refresh_trees()
	if d <= 180 and not plates.path_hits_walls({to}, t, from) then return true, d, false end
	local cache = run.path_ok_cache
	if not cache or (cache._n or 0) > 220 or cache.walls ~= run.wall_version
		or cache.stage ~= run.stage_start_at or cache.room ~= run.encounter or cache.exit ~= run.backstage_since then
		cache = {_n = 0, walls = run.wall_version, stage = run.stage_start_at, room = run.encounter, exit = run.backstage_since}
		run.path_ok_cache = cache
	end
	local key = string.format("%d:%d:%d:%d",
		math.floor(from.x / 128), math.floor(from.y / 128),
		math.floor(to.x / 128), math.floor(to.y / 128))
	local hit = cache[key]
	if hit and t >= hit.at and t < hit.until_t then
		return hit.ok, hit.len, hit.ex
	end
	local ok, len, ex = false, math.huge, false
	local bp = GridNav.BuildPath(from, to, false)
	if bp and #bp > 0 and (bp[#bp] - to):Length2D() <= 220 and not plates.path_hits_walls(bp, t, from)
		and (bp[#bp] - from):Length2D() >= 40 then
		local sum, prev = 0, from
		for i = 1, #bp do
			sum = sum + (bp[i] - prev):Length2D()
			prev = bp[i]
		end
		ok, len, ex = true, math.max(d, sum + (prev - to):Length2D()), false
	else
		local pts, plen, ex2 = find_path(from, to, 0, true, 650, 18, 0.0025)
		ok = pts ~= nil and (pts[#pts] - to):Length2D() <= 220 and (pts[#pts] - from):Length2D() >= 40
		len = ok and math.max(d, plen or d) or math.huge
		ex = ex2 == true
	end
	cache[key] = {at = t, ok = ok, len = len, ex = ex, until_t = t + (ok and 3.5 or 2.8)}
	cache._n = (cache._n or 0) + 1
	return ok, len, ex
end

function plates.near_path_ok(from, to, rad)
	local ok, plen, ex = plates.path_ok(from, to)
	if ok or ex then return ok, plen end
	local r = rad or 150
	for k = 0, 3 do
		local ang = k * 1.5707963
		local cand = Vector(to.x + math.cos(ang) * r, to.y + math.sin(ang) * r, to.z or 0)
		if GridNav.IsTraversable(cand) then
			local ok2, plen2, ex2 = plates.path_ok(from, cand)
			if ok2 then return true, plen2 end
			if ex2 then return false, math.huge end
		end
	end
	return false, math.huge
end

function plates.watch_approach(hero, npc, label)
	if not hero or not npc then return false end
	local t = now()
	local idx = Entity.GetIndex(npc)
	local hpos = Entity.GetAbsOrigin(hero)
	local npos = Entity.GetAbsOrigin(npc)
	local d = (npos - hpos):Length2D()
	local aw = run.approach_watch
	if not aw or aw.idx ~= idx then
		run.approach_watch = {idx = idx, best_d = d, best_t = t, started = t}
		return true
	end
	if d < aw.best_d - 75 or d <= 215 then
		aw.best_d = math.min(aw.best_d, d)
		aw.best_t = t
		return true
	end
	if hero_restricted(hero) or run.dialog ~= nil or (t < (run.talk_direct_until or 0) and run.talk_direct_npc == idx and NPC.IsRunning(hero)) then
		aw.best_t = t
		return true
	end
	if run.in_airlock and phase_left() == nil and (label == "shopkeeper" or label == SHOPKEEPER or wants("GoShopping")) and t - aw.started < 55 then
		aw.best_t = t
		return true
	end
	if run.in_airlock and d > 215 and t - aw.best_t >= 3.2 then
		local vis_close = d <= 900 and plates.point_visible(npos) ~= false
		if d > 420 then
			local ux, uy = (npos.x - hpos.x) / math.max(d, 1), (npos.y - hpos.y) / math.max(d, 1)
			local px, py = -uy, ux
			for _, sd in ipairs({85, 145}) do
				learn_wall_cell(hpos.x + ux * sd, hpos.y + uy * sd, 40)
				learn_wall_cell(hpos.x + ux * sd + px * 58, hpos.y + uy * sd + py * 58, 35)
				learn_wall_cell(hpos.x + ux * sd - px * 58, hpos.y + uy * sd - py * 58, 35)
			end
		end
		local ban_dur = vis_close and 8 or 45
		plates.ban_npc(npc, ban_dur, string.format("fence_stall(%s d=%.0f)", tostring(label or "npc"), d))
		run.approach_watch = nil
		run.talk_watch = nil
		run.talk_direct_until = nil
		run.path, run.progress, run.last_move = nil, nil, nil
		return false
	end
	return true
end

function plates.barrier_wait_spot(hero, entry_ref)
	if not hero then return nil end
	local t = now()
	local pos = Entity.GetAbsOrigin(hero)
	local cache = run.barrier_cache
	if cache and cache.pos and t < cache.until_t and (cache.from - pos):Length2D() < 260 then
		return cache.pos
	end
	local z = pos.z
	local entry = entry_ref or run.airlock_entry or run.safe
	local fwd_tgt, fwd_d = nil, math.huge
	for _, n in ipairs(fight.world()) do
		if n ~= hero and Entity.IsAlive(n) and not Entity.IsDormant(n) and not plates.is_old_npc(n) and not plates.is_bad_npc(n) then
			local nm = NPC.GetUnitName(n) or ""
			local idx = Entity.GetIndex(n)
			local is_fwd = ((nm == SHOPKEEPER)
				and not ((run.objectives and run.objectives.GoShopping == true) or run.talked[idx] or (run.visits and (run.visits[idx] or 0) > 0) or (run.shop_finishes and (run.shop_finishes[idx] or 0) > 0)))
				or ((nm:find(NPC_PREFIX, 1, true) == 1) and not (run.talked[idx] or (run.visits and (run.visits[idx] or 0) > 0)))
				or ((nm == "npc_dota_dark_carnival_elite_chest")
					and not ((run.objectives and run.objectives.OpenEliteChest == true) or (run.opened_chests and run.opened_chests[idx])))
				or (nm:find("door_prize", 1, true) ~= nil)
				or (nm:find("airlock", 1, true) ~= nil and not plates.is_old_point(Entity.GetAbsOrigin(n), 360) and not plates.is_entry_airlock(n, Entity.GetAbsOrigin(n)))
			if is_fwd then
				local o = Entity.GetAbsOrigin(n)
				if math.abs(o.z - z) <= 260 then
					local d = (o - pos):Length2D()
					if d > 180 and d <= 4800 and d < fwd_d then
						if not entry or (o - entry):Length2D() > (pos - entry):Length2D() - 80 then
							fwd_tgt, fwd_d = o, d
						end
					end
				end
			end
		end
	end
	if not fwd_tgt and run.hints then
		for _, h in pairs(run.hints) do
			local ho = h.pos
			if ho and (math.abs(ho.x) > 1 or math.abs(ho.y) > 1) and math.abs((ho.z or z) - z) <= 260 then
				local d = (ho - pos):Length2D()
				if d > 220 and d <= 4800 and d < fwd_d then
					if not entry or (ho - entry):Length2D() > (pos - entry):Length2D() then
						fwd_tgt, fwd_d = ho, d
					end
				end
			end
		end
	end

	local sx, sy = cell_of(pos.x), cell_of(pos.y)
	local q = {{sx, sy, 0}}
	local vis_map = {[grid_key(sx, sy)] = true}
	local cells = run.wall_cells
	local head = 1
	local dirs = {{1,0},{-1,0},{0,1},{0,-1},{1,1},{1,-1},{-1,1},{-1,-1}}
	local best_pt, best_sc = nil, -math.huge
	local function open_neighbors(cx, cy)
		local cnt = 0
		for ni = 1, 4 do
			local nv = Vector((cx + dirs[ni][1] + 0.5) * GRID, (cy + dirs[ni][2] + 0.5) * GRID, z)
			if GridNav.IsTraversable(nv) then cnt = cnt + 1 end
		end
		return cnt
	end
	local shrine_pos = nil
	local sn = nearest_npc(hero, function(nm) return nm == "npc_dota_dark_carnival_shrine" end, 1100)
	if sn then shrine_pos = Entity.GetAbsOrigin(sn) end

	while head <= #q and head <= 320 do
		local cur = q[head]
		head = head + 1
		local cx, cy, dist = cur[1], cur[2], cur[3]
		if dist >= 1 and dist <= 22 then
			local wx, wy = (cx + 0.5) * GRID, (cy + 0.5) * GRID
			local wv = Vector(wx, wy, z)
			local is_back_arena = run.safe and entry and (wv - run.safe):Length2D() + 60 < (entry - run.safe):Length2D()
			if not is_back_arena and not plates.is_old_point(wv, 220) then
				local nbrs = open_neighbors(cx, cy)
				local sc
				if fwd_tgt then
					local df = (wv - fwd_tgt):Length2D()
					sc = -df + nbrs * 14
					if entry then sc = sc + math.min(260, (wv - entry):Length2D() * 0.25) end
				else
					local de = entry and (wv - entry):Length2D() or 0
					sc = de * 1.15 + nbrs * 18 + wx * 0.0001 + wy * 0.00001
					if shrine_pos then sc = sc + math.min(320, (wv - shrine_pos):Length2D() * 0.42) end
					if nbrs == 3 then sc = sc + 55 end
				end
				if sc > best_sc then
					best_sc, best_pt = sc, wv
				end
			end
		end
		if dist < 22 then
			for _, dv in ipairs(dirs) do
				local nx, ny = cx + dv[1], cy + dv[2]
				local nk = grid_key(nx, ny)
				if not vis_map[nk] and not wall_cell_blocked(cells, nk, t) then
					local nv = Vector((nx + 0.5) * GRID, (ny + 0.5) * GRID, z)
					if GridNav.IsTraversable(nv) and (fwd_tgt or plates.point_visible(nv) ~= false or dist <= 7) then
						vis_map[nk] = true
						q[#q + 1] = {nx, ny, dist + 1}
					end
				end
			end
		end
	end
	if best_pt and (not entry or (best_pt - entry):Length2D() >= 110) then
		run.barrier_cache = {pos = best_pt, from = pos, until_t = t + 0.30}
		return best_pt
	end
	return nil
end

