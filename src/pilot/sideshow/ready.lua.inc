function sready.log_once(hero, pos, ready_peers)
	if sready.logged then return end
	sready.logged = true
	local mods = {}
	for _, rp in ipairs(ready_peers) do
		for _, m in ipairs(NPC.GetModifiers(rp.unit) or {}) do
			local mn = Modifier.GetName(m) or ""
			if mn:find("dark_carnival", 1, true) then mods[#mods + 1] = mn end
		end
		if #mods >= 4 then break end
	end
	local units = {}
	for _, npc in ipairs(fight.world()) do
		if npc ~= hero and Entity.IsAlive(npc) and not NPC.IsHero(npc) then
			local d = (Entity.GetAbsOrigin(npc) - pos):Length2D()
			if d < 1800 then
				local n = NPC.GetUnitName(npc) or ""
				if n ~= "" and n ~= "npc_dota_thinker" and #units < 6 then
					units[#units + 1] = string.format("%s@%.0f", n:gsub("^npc_dota_dark_carnival_", "dc_"), d)
				end
			end
		end
	end
	Log.Write(string.format("[Self-Play] Поиск стартовой кнопки (%s): ready_peers=%d mods=[%s] near=[%s]",
		tostring(run.encounter), #ready_peers, table.concat(mods, ","), table.concat(units, ",")))
end

function sready.step(hero, label, anchor, opts)
	local enc = run.encounter or ""
	if sready.enc ~= enc then sready.reset(enc) end
	local pos = Entity.GetAbsOrigin(hero)
	local t = now()

	if sready.has_ready_mod(hero, opts) then
		local r_peers, r_ready = sready.update_peers(hero, t, opts)
		local sharer, individual = nil, false
		for _, pe in ipairs(r_peers) do
			if (pe.pos - pos):Length2D() < 116 and math.abs(pe.pos.z - pos.z) <= 65
				and (not (opts and opts.rope) or (sready.has_ready_mod(pe.unit, opts) and Entity.GetIndex(pe.unit) < Entity.GetIndex(hero))) then
				sharer = pe
				break
			end
		end
		if sharer then
			if opts and (opts.rope or opts.mystery or opts.brawl) then
				individual = true
			else
				for _, rp in ipairs(r_ready) do
					if (rp.pos - pos):Length2D() > 140 then individual = true break end
				end
			end
		end
		local passing_ally_pad = sharer and individual and sready.cur
			and (sready.cur.pos - pos):Length2D() > 110
			and not sready.occupied(r_peers, sready.cur.pos, (opts and opts.brawl) and 105 or 96)
		if passing_ally_pad then
			sready.overlap_since, sready.ready_since = nil, nil
		elseif sharer and individual then
			sready.overlap_since = sready.overlap_since or t
			sready.ready_since = sready.ready_since or t
			local my_id = Entity.GetIndex(hero)
			local s_id = Entity.GetIndex(sharer.unit)
			local ov = t - sready.overlap_since
			if (my_id > s_id and ov >= 0.7) or (not (opts and opts.rope) and ov >= 2.0) then
				sready.tried[#sready.tried + 1] = Vector(pos.x, pos.y, pos.z)
				sready.cur, sready.arrived, sready.clicked = nil, nil, false
				sready.overlap_since, sready.ready_since = nil, nil
				log("sready: yielding shared start button to ally", label)
			else
				set_task("sideshow", label .. ": ready")
				return true
			end
		else
			sready.overlap_since = nil
			sready.ready_since = sready.ready_since or t
			if opts and opts.rope and rope.logic and not rope_pad_offset then
				rope_pad_offset = pos - rope.logic
				log("rope pad learned on ready", string.format("%.0f,%.0f", rope_pad_offset.x, rope_pad_offset.y))
			end
			if NPC.IsRunning(hero) then
				if sready.cur and (sready.cur.pos - pos):Length2D() <= 95 then
					if (sready.cur.pos - pos):Length2D() > 24 then
						move_to(sready.cur.pos, false)
					end
				elseif t >= (sready.hold_sent or 0) then
					sready.hold_sent = t + 0.45
					order(ORDER.DOTA_UNIT_ORDER_HOLD_POSITION)
					run.last_move, run.path = nil, nil
					sready.cur, sready.arrived = nil, nil
				end
			else
				sready.cur, sready.arrived = nil, nil
			end
			set_task("sideshow", label .. ": ready")
			return true
		end
	else
		sready.overlap_since, sready.ready_since = nil, nil
	end

	if not (opts and opts.rope) and not (opts and opts.cannon) and not (opts and opts.brawl) and not (opts and opts.globe) and not (opts and opts.mystery) then
		local _, rpeers, team_c = plates.ally_info(hero)
		local airlock = find_airlock(hero)
		if airlock and (not (opts and opts.strict) or wants("StandOnPressurePlate") or #rpeers > 0) then
			local ao = Entity.GetAbsOrigin(airlock)
			local is_old_spawn = (not run.in_airlock) and (
				(run.safe and (ao - run.safe):Length2D() < 1100)
				or (run.stage_start_pos and (ao - run.stage_start_pos):Length2D() < 1100)
			)
			local peer_elsewhere = (rpeers[1] and (rpeers[1].pos - ao):Length2D() > 550)
				or (team_c and (team_c - ao):Length2D() > 750)
			if (ao - pos):Length2D() < 1600 and not is_old_spawn and not peer_elsewhere then
				return stand_on_plate(hero)
			end
		end
	end

	if sready.cur then
		local cur = sready.cur
		local d = (cur.pos - pos):Length2D()
		local cur_peers = sready.update_peers(hero, t, opts)
		local taken = (cur.prio < 8.5) and sready.occupied(cur_peers, cur.pos, (opts and opts.brawl) and 105 or 96)
		if d < 52 then
			sready.arrived = sready.arrived or t
			if cur.click and not sready.clicked and cur.npc and Entity.IsEntity(cur.npc) and Entity.IsAlive(cur.npc) and t - sready.arrived > 0.45 then
				sready.clicked = true
				talk_to(cur.npc)
			end
		end
		local hit_wall = d > 95 and stalled(pos, cur.pos, 3.4)
		local hold_lim = (opts and opts.brawl and cur.prio <= 2.85) and 3.6
			or ((opts and opts.mystery and cur.prio <= 2.5) and 1.6 or 0.95)
		local expired = (taken and (d > 85 or (sready.arrived and t - sready.arrived > 0.55)))
			or (sready.arrived and t - sready.arrived > hold_lim)
			or hit_wall
		if expired then
			if hit_wall then
				sready.bad_wall = sready.bad_wall or {}
				sready.bad_wall[#sready.bad_wall + 1] = {pos = Vector(cur.pos.x, cur.pos.y, cur.pos.z), until_t = t + 28.0}
				log("sready: skipping behind-wall/stalled start button", string.format("%.0f,%.0f", cur.pos.x, cur.pos.y))
			elseif taken then
				sready.mark_cooldown(cur.pos, 6.5)
				log("sready: yielding start pad (teammate claimed it)", string.format("%.0f,%.0f", cur.pos.x, cur.pos.y))
			elseif opts and opts.mystery and sready.arrived then
				local _, _, team_c = plates.ally_info(hero)
				if team_c and (team_c - cur.pos):Length2D() > 850 then
					sready.mark_cooldown(cur.pos, 10.0, 820)
					log("sready: skipping inactive mystery airlock row", string.format("%.0f,%.0f", cur.pos.x, cur.pos.y))
				end
			end
			sready.tried[#sready.tried + 1] = cur.pos
			sready.cur, sready.arrived, sready.clicked = nil, nil, false
		end
	end

	if not sready.cur then
		local cands, found, _, ready_peers = sready.gather(hero, pos, anchor, opts)
		if #cands == 0 then
			if not (opts and opts.strict) and (#sready.tried > 0 or #(sready.cooldown or {}) > 0) then
				sready.tried, sready.cooldown = {}, {}
				cands, found, _, ready_peers = sready.gather(hero, pos, anchor, opts)
			end
			if #cands == 0 then
				if not (opts and opts.strict) and t - sready.started > 4 then
					sready.log_once(hero, pos, ready_peers)
				end
				return false
			end
		end
		if t - sready.started > 4 then sready.log_once(hero, pos, ready_peers) end
		sready.cur = cands[1]
		sready.arrived, sready.clicked = nil, false
	end

	set_task("sideshow", label .. ": start button")
	local cur = sready.cur
	local cur_d = (cur.pos - pos):Length2D()
	if cur.click and cur.npc and Entity.IsEntity(cur.npc) and Entity.IsAlive(cur.npc) and cur_d < 190 then
		talk_to(cur.npc)
	elseif cur_d <= 26 then
		return true
	elseif cur.pad or cur_d <= 135 then
		move_to(cur.pos, false)
	else
		walk_to(cur.pos)
	end
	return true
end

function sready.advance_into_room(hero, label, opts)
	local pos = Entity.GetAbsOrigin(hero)
	local t = now()
	local peers, ready_peers = sready.update_peers(hero, t, opts)
	local rope_from_old = (opts and opts.rope) and run.stage_start_pos ~= nil and plates.is_old_point(run.stage_start_pos, 650)
	local start_p = (not run.in_airlock and not backstage_open() and (rope_from_old or plates.start_is_old())) and run.stage_start_pos or nil
	local my_from_start = start_p and (pos - start_p):Length2D() or 0
	local is_mys = opts and opts.mystery
	local is_brawl = opts and opts.brawl
	local is_rope = opts and opts.rope
	local is_globe = opts and opts.globe
	local is_cannon = opts and opts.cannon
	local is_near = is_mys or is_brawl or is_rope or is_globe or is_cannon
	local function is_old(pt)
		if not pt then return true end
		if start_p and (pt - start_p):Length2D() < (is_rope and 560 or (is_near and 180 or 560)) then return true end
		if plates.is_old_point and plates.is_old_point(pt, is_rope and 560 or (is_mys and 430 or (is_near and 240 or (start_p and 520 or 320)))) then return true end
		return false
	end
	local dest = nil
	if #ready_peers > 0 then
		local sx, sy, sz, cnt = 0, 0, 0, 0
		for _, rp in ipairs(ready_peers) do
			if not is_old(rp.pos) then
				sx, sy, sz, cnt = sx + rp.pos.x, sy + rp.pos.y, sz + rp.pos.z, cnt + 1
			end
		end
		if cnt > 0 then
			local c = Vector(sx / cnt, sy / cnt, sz / cnt)
			local min_rp_d = is_globe and 900 or 220
			if (c - pos):Length2D() > min_rp_d then dest = c end
		end
	end
	if not dest and #peers > 0 then
		local best_p, best_score = nil, -1
		for _, pe in ipairs(peers) do
			if not is_old(pe.pos) and not (is_globe and pe.ready) then
				local d_me = (pe.pos - pos):Length2D()
				local d_st = start_p and (pe.pos - start_p):Length2D() or d_me
				local ahead = (not start_p and d_me > 260) or (start_p and d_st > my_from_start + 200 and d_me > 220)
				if ahead and d_me < 4800 and plates.near_path_ok(pos, pe.pos, 160) then
					if d_st > best_score then best_p, best_score = pe.pos, d_st end
				end
			end
		end
		if best_p then dest = best_p end
	end
	if not dest then
		local mys_ctr = nil
		if is_mys then
			local bx, by, bz, bn = 0, 0, 0, 0
			for _, n in ipairs(fight.world()) do
				if n ~= hero and Entity.IsEntity(n) then
					local un = NPC.GetUnitName(n) or ""
					if un == "npc_dota_dark_carnival_mystery_box" then
						local o = Entity.GetAbsOrigin(n)
						if o and (o - pos):Length2D() < 5000 then mys_ctr = o break end
					elseif un == "npc_dota_dark_carnival_ringmaster_box" then
						local o = Entity.GetAbsOrigin(n)
						if o and (o - pos):Length2D() < 5200 then
							bx, by, bz, bn = bx + o.x, by + o.y, bz + o.z, bn + 1
						end
					end
				end
			end
			if not mys_ctr and bn >= 1 then mys_ctr = Vector(bx / bn, by / bn, bz / bn) end
		end
		local brawl_ctr = is_brawl and sready.find_room_origin(hero, "brawl") or nil
		local globe_ctr = is_globe and sready.find_room_origin(hero, "globe") or nil
		local cannon_ctr = is_cannon and sready.find_room_origin(hero, "cannon") or nil
		local cands = {
			opts and opts.fallback_pos,
			mys_ctr,
			brawl_ctr,
			globe_ctr,
			cannon_ctr,
			hint_spot(hero),
			run.arrow,
			spot.arena_center and spot.arena_center(hero, pos),
		}
		for ci = 1, 8 do
			local cand = cands[ci]
			if cand and not is_old(cand) and (cand - pos):Length2D() > 260 and plates.near_path_ok(pos, cand, 160) then
				dest = cand
				break
			end
		end
	end
	if dest then
		set_task("sideshow", label .. ": into room")
		walk_to(dest, false)
		return true
	end
	if not is_rope and ((not start_p) or my_from_start < 650) then
		local best_ray, best_reach = nil, 240
		for k = 0, 11 do
			local ang = k * (math.pi / 6)
			local ca, sa = math.cos(ang), math.sin(ang)
			local reach, last_ok = 0, nil
			for dist_r = 96, 780, 64 do
				local cand = Vector(pos.x + ca * dist_r, pos.y + sa * dist_r, pos.z)
				if not GridNav.IsTraversable(cand) then break end
				if is_old(cand) and dist_r > 260 then break end
				reach, last_ok = dist_r, cand
			end
			if last_ok and not is_old(last_ok) and reach > best_reach then
				best_reach, best_ray = reach, last_ok
			end
		end
		if best_ray then
			set_task("sideshow", label .. ": into room")
			walk_to(best_ray, false)
			return true
		end
	end
	if is_globe and side.globe then
		local g = side.globe
		g.explored = g.explored or {}
		local ep = g.explore_pt
		if ep then
			local cur_d = (ep.pos - pos):Length2D()
			if cur_d <= 160 then
				g.explored[#g.explored + 1] = ep.pos
				g.explore_pt = nil
			elseif t >= ep.until_t or (ep.last_d and cur_d > ep.last_d - 45 and t - (ep.last_t or t) > 2.2) then
				g.explored[#g.explored + 1] = ep.pos
				if cur_d > 160 then
					local ux, uy = (ep.pos.x - pos.x) / math.max(cur_d, 1), (ep.pos.y - pos.y) / math.max(cur_d, 1)
					learn_wall_cell(pos.x + ux * 90, pos.y + uy * 90, 22)
				end
				g.explore_pt = nil
			else
				if not ep.last_d or cur_d < ep.last_d - 45 then ep.last_d, ep.last_t = cur_d, t end
				set_task("sideshow", label .. ": into room")
				walk_to(ep.pos, false)
				return true
			end
		end
		local ref_old = start_p
		if not ref_old and run.old_al_pts and #run.old_al_pts > 0 then
			local od = math.huge
			for _, op in ipairs(run.old_al_pts) do
				local dd = math.sqrt((pos.x - op.x) ^ 2 + (pos.y - op.y) ^ 2)
				if dd < od then od, ref_old = dd, Vector(op.x, op.y, op.z or pos.z) end
			end
		end
		local fx, fy = 0, 0
		if ref_old then
			local dx, dy = pos.x - ref_old.x, pos.y - ref_old.y
			local dl = math.sqrt(dx * dx + dy * dy)
			if dl > 60 then fx, fy = dx / dl, dy / dl end
		end
		local function pick_globe_explore(ignore_visited)
			local step = 128
			local sx, sy = math.floor(pos.x / step), math.floor(pos.y / step)
			local q = {{sx, sy, 0}}
			local vis_m = {[(sx + 1024) * 4096 + (sy + 1024)] = true}
			local cells = run.wall_cells
			local z = pos.z
			local dirs = {{1,0},{-1,0},{0,1},{0,-1},{1,1},{1,-1},{-1,1},{-1,-1}}
			local head = 1
			local best_pt, best_sc = nil, -math.huge
			while head <= #q and head <= 240 do
				local cur = q[head]
				head = head + 1
				local cx, cy, dist = cur[1], cur[2], cur[3]
				if dist >= 4 and dist <= 16 then
					local wx, wy = (cx + 0.5) * step, (cy + 0.5) * step
					local wv = Vector(wx, wy, z)
					local skip = is_old(wv)
					if not skip and not ignore_visited then
						for _, vp in ipairs(g.explored) do
							if (vp - wv):Length2D() < 420 then skip = true; break end
						end
					end
					if not skip then
						local sc = dist * 55
						if ref_old then
							sc = sc + math.min(1800, (wv - ref_old):Length2D() * 0.55)
							if fx ~= 0 or fy ~= 0 then
								local vx, vy = wx - pos.x, wy - pos.y
								local vl = math.sqrt(vx * vx + vy * vy)
								if vl > 1 then sc = sc + ((vx * fx + vy * fy) / vl) * 350 end
							end
						end
						if plates.point_visible(wv) == false then sc = sc + 480 end
						if sc > best_sc then best_sc, best_pt = sc, wv end
					end
				end
				if dist < 16 then
					for _, dv in ipairs(dirs) do
						local nx, ny = cx + dv[1], cy + dv[2]
						local mk = (nx + 1024) * 4096 + (ny + 1024)
						if not vis_m[mk] then
							local wx, wy = (nx + 0.5) * step, (ny + 0.5) * step
							local mx, my = (cx + nx + 1) * 64, (cy + ny + 1) * 64
							local wk = grid_key(cell_of(wx), cell_of(wy))
							if not wall_cell_blocked(cells, wk, t) then
								local nv = Vector(wx, wy, z)
								if GridNav.IsTraversable(nv) and GridNav.IsTraversable(Vector(mx, my, z)) then
									vis_m[mk] = true
									q[#q + 1] = {nx, ny, dist + 1}
								end
							end
						end
					end
				end
			end
			return best_pt
		end
		local next_pt = pick_globe_explore(false)
		if not next_pt and #g.explored > 0 then
			g.explored = {Vector(pos.x, pos.y, pos.z)}
			next_pt = pick_globe_explore(true)
		end
		if next_pt and (next_pt - pos):Length2D() > 220 then
			g.explore_pt = {pos = next_pt, until_t = t + 6.5, last_d = (next_pt - pos):Length2D(), last_t = t}
			set_task("sideshow", label .. ": into room")
			walk_to(next_pt, false)
			return true
		end
	end
	return false
end

