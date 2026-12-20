function sready.unicycle_mount(hero, only_reachable)
	local pos = Entity.GetAbsOrigin(hero)
	local t = now()
	local allies = sready.mount_allies(hero, {unicycle = true})
	side.uni_bad = side.uni_bad or {}
	local function is_bad_id(id)
		return id ~= nil and side.uni_bad[id] ~= nil and t < side.uni_bad[id]
	end
	local list = {}
	local function add_cand(id, npc, o, prio)
		if is_bad_id(id) or not o then return end
		local d = (o - pos):Length2D()
		if d >= 5500 or plates.is_old_point(o, 260) then return end
		for _, c in ipairs(list) do
			if (c.pos - o):Length2D() < 95 then return end
		end
		local tk, ct = sready.spot_status(hero, pos, o, allies, 140, 175, 260)
		if tk then return end
		local wp = GridNav.IsTraversable(o) and o or spot.snap_walkable(o, 180)
		if not wp then return end
		local reach = plates.near_path_ok(pos, wp, 140)
		list[#list + 1] = {id = id, npc = npc, pos = o, wp = wp, d = d, reach = reach, taken = tk, contested = ct, prio = prio}
	end
	local all_props = plates.get_scene_lists()
	for _, e in ipairs(all_props) do
		if Entities.Contains(e) then
			local eid = Entity.GetIndex(e)
			local m = not is_bad_id(eid) and sready.prop_model(e) or nil
			if m and (m:find("unicycle", 1, true) or m:find("motorcycle", 1, true) or m:find("motorbike", 1, true))
				and not m:find("target", 1, true) and not m:find("debris", 1, true)
				and not m:find("projectile", 1, true) and not m:find("dummy", 1, true)
				and not m:find("button", 1, true) and not m:find("plate", 1, true) then
				add_cand(eid, nil, Entity.GetAbsOrigin(e), 1)
			end
		end
	end
	local room_o = sready.find_room_origin(hero, "unicycle")
	if room_o then
		for i, off in ipairs(sready.MAP_OFFSETS.unicycle.pts) do
			local o = sready.offset_pt(room_o, off, pos.z)
			add_cand("map_uni_" .. i, nil, o, 2)
		end
	end
	for _, n in ipairs(fight.world()) do
		if n ~= hero and Entity.IsAlive(n) and not Entity.IsDormant(n) and not NPC.IsHero(n) and not plates.is_old_npc(n) then
			local ln = (NPC.GetUnitName(n) or ""):lower()
			local skip_n = ln == "npc_dota_dark_carnival_unicycle_race"
				or ln:find("thinker", 1, true) or ln:find("target", 1, true)
				or ln:find("banana", 1, true) or ln:find("coin", 1, true)
				or ln:find("pickup", 1, true) or ln:find("drop", 1, true)
				or ln:find("button", 1, true) or ln:find("plate", 1, true)
				or ln:find("dummy", 1, true)
			local is_veh = not skip_n and (ln == "npc_dota_ringmaster_unicycle"
				or ln:find("unicycle", 1, true) ~= nil
				or ln:find("motorcycle", 1, true) ~= nil
				or ln:find("motorbike", 1, true) ~= nil
				or (ln:find("bike", 1, true) ~= nil and not ln:find("spike", 1, true))
				or ln:find("vehicle", 1, true) ~= nil)
			if is_veh and not sready.npc_is_occupied(hero, n, allies, 175) then
				add_cand(Entity.GetIndex(n), n, Entity.GetAbsOrigin(n), 3)
			end
		end
	end
	if #list == 0 then
		side.uni_tgt = nil
		return false
	end
	table.sort(list, sready.mount_order)
	local best = sready.sticky_mount(list, side.uni_tgt, 80)
	if not best then
		best = list[1]
		side.uni_tgt = best and {npc = best.npc, pos = best.pos, id = best.id} or nil
		side.uni_mount_id, side.uni_mount_since = nil, nil
	end
	if not best or (only_reachable and not best.reach) then
		if only_reachable then sready.mount_nav_clear(t) end
		return false
	end
	local d_wp = (best.wp - pos):Length2D()
	if d_wp > 140 and stalled(pos, best.wp, 3.0) then
		side.uni_bad[best.id] = t + 8.0
		side.uni_tgt, side.uni_mount_id, side.uni_mount_since = nil, nil, nil
		return true
	end
	set_task("sideshow", "unicycle: getting on")
	if best.npc then
		if best.d > 190 then
			side.uni_mount_id, side.uni_mount_since = best.id, nil
			walk_to(best.wp, false)
		else
			if side.uni_mount_id ~= best.id or not side.uni_mount_since then
				side.uni_mount_id, side.uni_mount_since = best.id, t
			elseif t - side.uni_mount_since > 4.5 then
				side.uni_bad[best.id] = t + 9.0
				side.uni_tgt, side.uni_mount_id, side.uni_mount_since = nil, nil, nil
				log("unicycle: skipping unresponsive ride", best.id)
				return true
			end
			if t >= (side.uni_mount_flip or 0) then
				side.uni_mount_flip = t + 0.70
				run.last_move = nil
				order(ORDER.DOTA_UNIT_ORDER_ATTACK_TARGET, best.npc, nil, nil, true)
			else
				move_to(best.wp, false)
			end
		end
		return true
	end
	if d_wp > 105 then
		side.uni_mount_id, side.uni_mount_since = best.id, nil
		walk_to(best.wp, false)
	else
		if side.uni_mount_id ~= best.id or not side.uni_mount_since then
			side.uni_mount_id, side.uni_mount_since = best.id, t
		elseif t - side.uni_mount_since > 3.8 then
			side.uni_bad[best.id] = t + 9.0
			side.uni_tgt, side.uni_mount_id, side.uni_mount_since = nil, nil, nil
			log("unicycle: skipping unresponsive trigger", best.id)
			return true
		end
		if d_wp > 35 then
			move_to(best.wp, false)
		elseif (best.pos - pos):Length2D() > 30 then
			move_to(best.pos, false)
		end
	end
	return true
end

function sready.mount_allies(hero, opts)
	local team = Entity.GetTeamNum(hero)
	local seen, out = {}, {}
	local function add_hero(u)
		if not u or u == hero or not Entity.IsAlive(u) or Entity.GetTeamNum(u) ~= team then return end
		if not NPC.IsHero(u) or NPC.IsIllusion(u) then return end
		local idx = Entity.GetIndex(u)
		if seen[idx] then return end
		seen[idx] = true
		local p = Entity.GetAbsOrigin(u)
		if not p then return end
		local mounted = sready.has_ready_mod(u, opts)
		if not mounted and opts and opts.unicycle then
			if side.has_unicycle_race_mod(u, true) then
				mounted = true
			end
		end
		out[#out + 1] = {unit = u, pos = p, idx = idx, mounted = mounted}
	end
	for _, u in ipairs(fight.heroes()) do add_hero(u) end
	for _, u in ipairs(fight.world()) do add_hero(u) end
	return out
end

function sready.spot_status(hero, pos, pt, allies, free_r, mounted_r, contest_r)
	local my_d = (pt - pos):Length2D()
	local my_idx = Entity.GetIndex(hero)
	local contested = false
	for _, a in ipairs(allies) do
		local ad = (a.pos - pt):Length2D()
		if a.mounted and ad < (mounted_r or free_r) then
			return true, true
		end
		if ad < free_r then
			return true, true
		end
		if contest_r and not a.mounted and ad < contest_r then
			if ad + 55 < my_d or (math.abs(ad - my_d) <= 55 and a.idx < my_idx) then
				contested = true
			end
		end
	end
	return false, contested
end

function sready.npc_is_occupied(hero, n, allies, rad)
	if not n then return false end
	if NPC.IsRunning(n) then return true end
	for _, m in ipairs(NPC.GetModifiers(n) or {}) do
		local mn = (Modifier.GetName(m) or ""):lower()
		if mn:find("rider", 1, true) or mn:find("mounted", 1, true)
			or mn:find("occupied", 1, true) or mn:find("in_use", 1, true)
			or mn:find("driver", 1, true) then
			return true
		end
	end
	local o = Entity.GetAbsOrigin(n)
	if o then
		for _, a in ipairs(allies) do
			if (a.pos - o):Length2D() < (rad or 180) then return true end
		end
	end
	return false
end

function sready.globe_mount(hero, only_reachable)
	local pos = Entity.GetAbsOrigin(hero)
	local t = now()
	local g = side.globe
	g.bad_mounts = g.bad_mounts or {}
	side.prune_fx(t)
	local allies = sready.mount_allies(hero, {globe = true})
	local occupied_balls = {}
	local live_balls = {}
	for _, ball in ipairs(plates.get_globe_balls()) do
		if Entities.Contains(ball) and not Entity.IsDormant(ball) then
			local bo = Entity.GetAbsOrigin(ball)
			if bo and (bo - pos):Length2D() < 5200 and not plates.is_old_point(bo, 240) then
				local occ = false
				for _, a in ipairs(allies) do
					local ad = (a.pos - bo):Length2D()
					local az = (a.pos.z or 0) - (bo.z or 0)
					if ad < 145 or (a.mounted and ad < 190) or (az >= 65 and ad < 165) then
						occ = true
						break
					end
				end
				if not occ and Entity.GetField then
					for _, rf in ipairs({"m_hRider", "m_hHero", "m_hOwnerEntity"}) do
						local ok_r, rv = pcall(Entity.GetField, ball, rf, false)
						if ok_r and rv and rv ~= hero and Entity.IsEntity(rv) and Entity.IsHero(rv) then
							occ = true
							break
						end
					end
				end
				if occ then
					occupied_balls[#occupied_balls + 1] = bo
				else
					live_balls[#live_balls + 1] = {ent = ball, pos = bo, id = Entity.GetIndex(ball)}
				end
			end
		end
	end
	local free_ball_npcs = {}
	for _, n in ipairs(fight.world()) do
		if n ~= hero and Entity.IsAlive(n) and not Entity.IsDormant(n) and not NPC.IsHero(n) and not plates.is_old_npc(n) then
			local ln = (NPC.GetUnitName(n) or ""):lower()
			local tag = plates.entity_tag(n)
			local s = tag ~= "" and (ln .. " " .. tag) or ln
			local skip_n = ln == "npc_dota_dark_carnival_rolling_globe"
				or s:find("thinker", 1, true) or s:find("target", 1, true) or s:find("cannon", 1, true)
				or s:find("fireball", 1, true) or s:find("snowball", 1, true) or s:find("bone_ball", 1, true)
				or s:find("bomb", 1, true) or s:find("drop", 1, true) or s:find("pickup", 1, true)
				or s:find("button", 1, true) or s:find("plate", 1, true) or s:find("dummy", 1, true)
				or s:find("shopkeeper", 1, true) or s:find("shrine", 1, true) or s:find("souvenir", 1, true)
			local ok_m = not skip_n and (s:find("rolling_globe", 1, true) ~= nil or s:find("carnival_ball", 1, true) ~= nil
				or s:find("player_ball", 1, true) ~= nil or s:find("globe", 1, true) ~= nil
				or s:find("sphere", 1, true) ~= nil or s:find("ball", 1, true) ~= nil)
			if ok_m then
				local bo = Entity.GetAbsOrigin(n)
				if bo then
					if sready.npc_is_occupied(hero, n, allies, 140) then
						occupied_balls[#occupied_balls + 1] = bo
					else
						free_ball_npcs[#free_ball_npcs + 1] = {npc = n, pos = bo, id = Entity.GetIndex(n)}
					end
				end
			end
		end
	end
	local function is_bad_id(id)
		return id ~= nil and g.bad_mounts[id] ~= nil and t < g.bad_mounts[id]
	end
	local function eval_taken(pt, relaxed_taken)
		for _, bo in ipairs(occupied_balls) do
			if (bo - pt):Length2D() < 165 then return true, true end
		end
		if relaxed_taken then
			for _, a in ipairs(allies) do
				local ad = (a.pos - pt):Length2D()
				if ad < 120 or (a.mounted and ad < 185) then return true, true end
			end
			local _, ct = sready.spot_status(hero, pos, pt, allies, 120, 185, 250)
			return false, ct
		end
		local tk, ct = sready.spot_status(hero, pos, pt, allies, 130, 185, 250)
		if tk then return true, true end
		return false, ct
	end
	local function build_list(ignore_bad, relaxed_taken)
		local out_l = {}
		local function add_cand(id, npc, o, prio, check_dz)
			if (not ignore_bad and is_bad_id(id)) or not o then return end
			local d = (o - pos):Length2D()
			if d >= 5200 or plates.is_old_point(o, 240) then return end
			if check_dz and math.abs((o.z or pos.z) - pos.z) > 360 then return end
			for _, c in ipairs(out_l) do
				if (c.pos - o):Length2D() < 110 then
					if npc and not c.npc then c.npc = npc end
					return
				end
			end
			local wp = GridNav.IsTraversable(o) and o or spot.snap_walkable(o, 256)
			if not wp then return end
			local tk, ct = eval_taken(o, relaxed_taken)
			if tk then return end
			local reach = plates.near_path_ok(pos, wp, 160)
				or (GridNav.IsTraversableFromTo ~= nil and GridNav.IsTraversableFromTo(pos, wp, false) == true)
			if not npc then
				for _, fn in ipairs(free_ball_npcs) do
					if (fn.pos - o):Length2D() < 130 then npc = fn.npc; break end
				end
			end
			out_l[#out_l + 1] = {id = id, npc = npc, pos = o, wp = wp, d = d, reach = reach, taken = tk, contested = ct, prio = prio}
		end
		for _, lb in ipairs(live_balls) do
			add_cand(lb.id, nil, lb.pos, 0.5, true)
		end
		local all_props = plates.get_scene_lists()
		for _, e in ipairs(all_props) do
			if Entities.Contains(e) then
				local eid = Entity.GetIndex(e)
				local tag = (ignore_bad or not is_bad_id(eid)) and plates.entity_tag(e) or ""
				if tag ~= "" and (tag:find("carnival_ball", 1, true) or tag:find("rolling_globe", 1, true)
					or tag:find("player_ball", 1, true) or tag:find("globe", 1, true))
					and not tag:find("target", 1, true) and not tag:find("cannon", 1, true)
					and not tag:find("debris", 1, true) and not tag:find("projectile", 1, true)
					and not tag:find("dummy", 1, true) and not tag:find("button", 1, true) and not tag:find("plate", 1, true) then
					add_cand(eid, nil, Entity.GetAbsOrigin(e), 1.0, true)
				end
			end
		end
		local room_o = sready.find_room_origin(hero, "globe")
		if room_o then
			for i, off in ipairs(sready.MAP_OFFSETS.globe.pts) do
				local o = sready.offset_pt(room_o, off, pos.z)
				add_cand("map_globe_" .. i, nil, o, 1.8, false)
			end
		end
		if g.fx_spots then
			for fidx, fx in pairs(g.fx_spots) do
				local fo = side_ent_pos(fx)
				if fo then
					add_cand("fx_globe_" .. tostring(fidx), nil, fo, 2.2, true)
				end
			end
		end
		for _, fn in ipairs(free_ball_npcs) do
			add_cand(fn.id, fn.npc, fn.pos, 2.5, true)
		end
		return out_l
	end
	local list = build_list(false, false)
	if #list == 0 then
		list = build_list(false, true)
	end
	if #list == 0 and next(g.bad_mounts) ~= nil then
		g.bad_mounts = {}
		list = build_list(true, true)
	end
	if #list == 0 then
		g.tgt = nil
		if t - (g.last_nav_clear or 0) >= 1.2 then
			g.last_nav_clear = t
			plates.clear_nav_cache()
		end
		return false
	end
	table.sort(list, sready.mount_order)
	local best = sready.sticky_mount(list, g.tgt, 90)
	if not best then
		best = list[1]
		g.tgt = best and {npc = best.npc, pos = best.pos, id = best.id} or nil
		g.mount_id, g.mount_since, g.mount_try = nil, nil, 0
	end
	if not best or (only_reachable and not best.reach) then
		if only_reachable then sready.mount_nav_clear(t) end
		return false
	end
	g.explore_pt = nil
	local d_wp = (best.wp - pos):Length2D()
	if d_wp > 140 and stalled(pos, best.wp, 3.2) then
		g.bad_mounts[best.id] = t + 8.0
		g.tgt, g.mount_id, g.mount_since, g.mount_try = nil, nil, nil, 0
		return true
	end
	set_task("sideshow", "globe: mount")
	if best.npc and Entity.IsEntity(best.npc) and Entities.Contains(best.npc) and Entity.IsAlive(best.npc) then
		if best.d > 210 then
			g.mount_id, g.mount_since, g.mount_try = best.id, nil, 0
			walk_to(best.wp, false)
		else
			if g.mount_id ~= best.id or not g.mount_since then
				g.mount_id, g.mount_since, g.mount_try = best.id, t, 0
			elseif t - g.mount_since > 4.5 then
				g.bad_mounts[best.id] = t + 9.0
				g.tgt, g.mount_id, g.mount_since, g.mount_try = nil, nil, nil, 0
				log("globe: skipping unresponsive mount", best.id)
				return true
			end
			if t >= (g.mount_flip or 0) then
				g.mount_flip = t + 0.65
				g.mount_try = (g.mount_try or 0) + 1
				local mode = (g.mount_try - 1) % 3
				run.last_move = nil
				if mode == 0 then
					order(ORDER.DOTA_UNIT_ORDER_MOVE_TO_TARGET, best.npc, nil, nil, true)
				elseif mode == 1 then
					order(ORDER.DOTA_UNIT_ORDER_ATTACK_TARGET, best.npc, nil, nil, true)
				else
					order(ORDER.DOTA_UNIT_ORDER_MOVE_TO_POSITION, nil, best.pos, nil, true)
				end
			end
		end
		return true
	end
	if d_wp > 120 then
		g.mount_id, g.mount_since, g.mount_try = best.id, nil, 0
		walk_to(best.wp, false)
	else
		if g.mount_id ~= best.id or not g.mount_since then
			g.mount_id, g.mount_since, g.mount_try = best.id, t, 0
		elseif t - g.mount_since > 4.2 then
			g.bad_mounts[best.id] = t + 9.0
			g.tgt, g.mount_id, g.mount_since, g.mount_try = nil, nil, nil, 0
			log("globe: skipping unresponsive trigger", best.id)
			return true
		end
		if t >= (g.mount_step_t or 0) then
			local d_pos = (best.pos - pos):Length2D()
			local step_tgt = (d_wp > 28) and best.wp or best.pos
			if d_pos <= 28 and (t - g.mount_since) > 1.1 then
				g.mount_try = (g.mount_try or 0) + 1
				local ang = (g.mount_try * 1.5707963)
				local wig = Vector(best.pos.x + math.cos(ang) * 26, best.pos.y + math.sin(ang) * 26, best.pos.z)
				step_tgt = GridNav.IsTraversable(wig) and wig or best.pos
			end
			if (step_tgt - pos):Length2D() > 16 then
				g.mount_step_t = t + 0.45
				run.last_move = nil
				order(ORDER.DOTA_UNIT_ORDER_MOVE_TO_POSITION, nil, step_tgt, nil, true)
			end
		end
	end
	return true
end

