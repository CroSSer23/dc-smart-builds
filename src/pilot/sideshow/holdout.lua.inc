function sready.holdout_plate_step(hero)
	local enc = run.encounter or ""
	if sready.enc ~= enc then sready.reset(enc) end
	local pos = Entity.GetAbsOrigin(hero)
	local t = now()
	local all_props = plates.get_scene_lists()
	local hlogic = run.ent_cache and run.ent_cache.holdout_logic
	if hlogic and not Entities.Contains(hlogic) then hlogic = nil end
	local is_holdout = (hlogic ~= nil) or (enc:lower():find("holdout", 1, true) ~= nil)
	local peers, ready_peers, team_c = plates.ally_info(hero)
	local start_old = plates.start_is_old()

	local strict_btns, any_btns = {}, {}
	for _, e in ipairs(all_props) do
		if Entities.Contains(e) then
			local m = plates.prop_model(e)
			if m and plates.is_button_model(m) then
				local o = Entity.GetAbsOrigin(e)
				if o and (o - pos):Length2D() <= 4600 and math.abs((o.z or pos.z) - pos.z) <= 560
					and not plates.is_old_point(o, 520)
					and not (start_old and run.stage_start_pos and (o - run.stage_start_pos):Length2D() < 560) then
					any_btns[#any_btns + 1] = o
					if m:find("pressure_trigger", 1, true) or m:find("ancient_trigger", 1, true) then
						strict_btns[#strict_btns + 1] = o
					end
				end
			end
		end
	end

	local function check_2x2(g)
		local cx = (g[1].x + g[2].x + g[3].x + g[4].x) * 0.25
		local cy = (g[1].y + g[2].y + g[3].y + g[4].y) * 0.25
		local rmin, rmax = math.huge, 0
		local zmin, zmax = math.huge, -math.huge
		for i = 1, 4 do
			local p = g[i]
			local rd = math.sqrt((p.x - cx) ^ 2 + (p.y - cy) ^ 2)
			if rd < rmin then rmin = rd end
			if rd > rmax then rmax = rd end
			if p.z < zmin then zmin = p.z end
			if p.z > zmax then zmax = p.z end
		end
		if (zmax - zmin) > 45 then return false end
		if rmin < 120 or rmax > 260 or rmax > rmin * 1.35 then return false end
		local min_edge = math.huge
		for a = 1, 4 do
			for b = a + 1, 4 do
				local ed = (g[a] - g[b]):Length2D()
				if ed < min_edge then min_edge = ed end
			end
		end
		if min_edge < 170 then return false end
		return true, Vector(cx, cy, (zmin + zmax) * 0.5)
	end

	local function find_square(pts)
		local n = #pts
		if n < 4 then return nil end
		local visited = {}
		local best_sq, best_sc = nil, math.huge
		local ref = (hlogic and Entity.GetAbsOrigin(hlogic)) or (ready_peers[1] and ready_peers[1].pos) or pos
		for i = 1, n do
			if not visited[i] then
				local comp = {i}
				visited[i] = true
				local head = 1
				while head <= #comp do
					local cp = pts[comp[head]]
					head = head + 1
					for j = 1, n do
						if not visited[j] then
							local jp = pts[j]
							if math.abs(jp.z - cp.z) <= 45 then
								local d = (jp - cp):Length2D()
								if d >= 165 and d <= 385 then
									visited[j] = true
									comp[#comp + 1] = j
								end
							end
						end
					end
				end
				if #comp == 4 then
					local g = {pts[comp[1]], pts[comp[2]], pts[comp[3]], pts[comp[4]]}
					local ok_sq, ctr = check_2x2(g)
					if ok_sq then
						local sc = (ctr - ref):Length2D()
						if sc < best_sc then best_sq, best_sc = g, sc end
					end
				elseif #comp > 4 and #comp <= 8 then
					for a = 1, #comp - 3 do
						for b = a + 1, #comp - 2 do
							for c = b + 1, #comp - 1 do
								for d_i = c + 1, #comp do
									local g = {pts[comp[a]], pts[comp[b]], pts[comp[c]], pts[comp[d_i]]}
									local ok_sq, ctr = check_2x2(g)
									if ok_sq then
										local sc = (ctr - ref):Length2D()
										if sc < best_sc then best_sq, best_sc = g, sc end
									end
								end
							end
						end
					end
				end
			end
		end
		return best_sq
	end

	local square = find_square(strict_btns)
	if not square and #any_btns >= 4 then
		square = find_square(any_btns)
	end
	if not square then
		local ref2 = hlogic and Entity.GetAbsOrigin(hlogic) or pos
		local raw = {}
		for _, e in ipairs(all_props) do
			if Entities.Contains(e) then
				local o = Entity.GetAbsOrigin(e)
				if o and (o - ref2):Length2D() <= 850 and math.abs((o.z or ref2.z) - ref2.z) <= 60 then
					local wp = GridNav.IsTraversable(o) and o or (spot.snap_walkable and spot.snap_walkable(o, 40))
					if wp then raw[#raw + 1] = o end
				end
			end
		end
		if #raw > 14 then
			table.sort(raw, function(a, b) return (a - ref2):Length2D() < (b - ref2):Length2D() end)
			local trimmed = {}
			for i = 1, 14 do trimmed[i] = raw[i] end
			raw = trimmed
		end
		if #raw >= 4 then
			local sq = find_square(raw)
			if sq then
				square = sq
				log("holdout: 2x2 button square found via model-agnostic fallback")
			end
		end
	end

	if not square then
		if not is_holdout then return false end
		sready.holdout_entered_at = sready.holdout_entered_at or t
		local goals = {}
		if hlogic then
			local ho = Entity.GetAbsOrigin(hlogic)
			if ho then
				if (ho - pos):Length2D() > 380 and (t - sready.holdout_entered_at) < 8.5 then
					goals[#goals + 1] = ho
					goals[#goals + 1] = Vector(ho.x, ho.y + 704, pos.z)
				else
					goals[#goals + 1] = Vector(ho.x, ho.y + 704, pos.z)
					goals[#goals + 1] = ho
				end
			end
		end
		local hs = hint_spot(hero)
		if hs then goals[#goals + 1] = hs end
		if ready_peers[1] and ready_peers[1].pos then goals[#goals + 1] = ready_peers[1].pos end
		if team_c then goals[#goals + 1] = team_c end
		local ac = spot.arena_center(hero, pos)
		if ac then goals[#goals + 1] = ac end
		for _, g in ipairs(goals) do
			local wp = GridNav.IsTraversable(g) and g or spot.snap_walkable(g, 240)
			if wp and (wp - pos):Length2D() > 160 and plates.near_path_ok(pos, wp, 160) then
				set_task("plate_go", "holdout")
				walk_to(wp, false)
				return true
			end
		end
		return false
	end

	local keep_bad = {}
	for _, b in ipairs(sready.holdout_bad or {}) do
		if t < b.until_t then keep_bad[#keep_bad + 1] = b end
	end
	sready.holdout_bad = keep_bad
	local function is_bad_pt(pt)
		for _, b in ipairs(sready.holdout_bad) do
			if (b.pos - pt):Length2D() < 75 then return true end
		end
		return false
	end
	local function ban_pt(pt, ttl)
		sready.holdout_bad[#sready.holdout_bad + 1] = {pos = Vector(pt.x, pt.y, pt.z), until_t = t + (ttl or 7.0)}
	end
	local function ally_on_pt(pt, rad)
		for _, pe in ipairs(peers) do
			if math.abs((pe.pos.z or pt.z) - pt.z) <= 55 then
				local pd = (pe.pos - pt):Length2D()
				if pd < rad and (NPC.HasModifier(pe.unit, PLATE) or not NPC.IsRunning(pe.unit) or pd < 62) then
					return pe
				end
			end
		end
		return nil
	end

	local my_pt, my_d = nil, math.huge
	for _, pt in ipairs(square) do
		local d = (pt - pos):Length2D()
		if d < my_d then my_pt, my_d = pt, d end
	end
	if NPC.HasModifier(hero, PLATE) and my_pt and my_d < 95 then
		local sharer = ally_on_pt(pos, 95)
		if sharer then
			sready.holdout_overlap_since = sready.holdout_overlap_since or t
			local ov = t - sready.holdout_overlap_since
			local my_id = Entity.GetIndex(hero)
			local s_id = Entity.GetIndex(sharer.unit)
			if (my_id > s_id and ov >= 0.7) or ov >= 2.0 then
				ban_pt(my_pt, 7.0)
				sready.holdout_cur = nil
				sready.holdout_overlap_since = nil
				log("holdout: yielding shared 2x2 plate to ally")
			else
				set_task("plate", "holdout")
				return true
			end
		else
			sready.holdout_overlap_since = nil
			sready.holdout_cur = my_pt
			if NPC.IsRunning(hero) then order(ORDER.DOTA_UNIT_ORDER_STOP) end
			set_task("plate", "holdout")
			return true
		end
	else
		sready.holdout_overlap_since = nil
	end

	local cands = {}
	for _, pt in ipairs(square) do
		local wp = GridNav.IsTraversable(pt) and pt or spot.snap_walkable(pt, 95)
		if wp then
			local d = (wp - pos):Length2D()
			local reach = (d <= 120) or plates.near_path_ok(pos, wp, 105)
			cands[#cands + 1] = {
				pos = pt,
				wp = wp,
				d = d,
				reach = reach,
				occ = ally_on_pt(pt, 95) ~= nil,
				bad = is_bad_pt(pt),
			}
		end
	end
	if #cands == 0 then return false end
	table.sort(cands, function(a, b)
		if a.occ ~= b.occ then return not a.occ end
		if a.bad ~= b.bad then return not a.bad end
		if a.reach ~= b.reach then return a.reach end
		return a.d < b.d
	end)

	local best = nil
	if sready.holdout_cur then
		for _, c in ipairs(cands) do
			if not c.occ and not c.bad and c.reach and (c.pos - sready.holdout_cur):Length2D() < 65 then
				best = c
				break
			end
		end
	end
	best = best or cands[1]
	if not best or not best.reach then return false end
	sready.holdout_cur = best.pos

	local d_wp = (best.wp - pos):Length2D()
	if d_wp > 120 and stalled(pos, best.wp, 3.0) then
		ban_pt(best.pos, 7.0)
		sready.holdout_cur = nil
		return true
	end
	set_task("plate", "holdout")
	if d_wp > 105 then
		walk_to(best.wp, false)
	elseif d_wp > 32 then
		move_to(best.wp, false)
	end
	return true
end

