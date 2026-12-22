function plates.find_roshan(hero)
	if not hero then return nil, nil, math.huge end
	local t = now()
	local pos = Entity.GetAbsOrigin(hero)
	local rc = run.roshan_cache
	if rc and t < rc.until_t then
		local rn = rc.npc
		if rn and Entities.Contains(rn) and Entity.IsAlive(rn) and not Entity.IsDormant(rn) then
			local rp = Entity.GetAbsOrigin(rn)
			if rp then return rn, rp, (rp - pos):Length2D() end
		end
		return nil, nil, math.huge
	end
	local found = nil
	for _, n in ipairs(fight.world()) do
		if n ~= hero and Entity.IsAlive(n) and not Entity.IsDormant(n) and not NPC.IsHero(n) then
			local nm = (NPC.GetUnitName(n) or ""):lower()
			if nm == "npc_dota_cosmic_roshan" or (nm:find("roshan", 1, true) and not Entity.IsSameTeam(hero, n)) then
				found = n
				break
			end
		end
	end
	run.roshan_cache = {npc = found, until_t = t + 0.25}
	if found then
		local rp = Entity.GetAbsOrigin(found)
		if rp then return found, rp, (rp - pos):Length2D() end
	end
	return nil, nil, math.huge
end

function plates.roshan_escape_pt(pos, goal, rpos)
	if not (pos and rpos) then
		run.roshan_steer = nil
		return nil
	end
	local rdist = (rpos - pos):Length2D()
	if rdist >= (goal and 920 or 760) then
		run.roshan_steer = nil
		return nil
	end
	local z = pos.z
	local t = now()
	local function open_xy(x, y)
		return GridNav.IsTraversable(Vector(x, y, z)) and not shared.blocked_at(x, y) and not plates.tree_blocked_pt(x, y, 64)
	end
	local ux, uy, glen = 0, 0, 0
	if goal then
		local gdx, gdy = goal.x - pos.x, goal.y - pos.y
		glen = math.sqrt(gdx * gdx + gdy * gdy)
		if glen > 1 then ux, uy = gdx / glen, gdy / glen end
	end
	local need_steer = rdist < 560
	if goal and glen > 1 then
		local rx, ry = rpos.x - pos.x, rpos.y - pos.y
		local proj = rx * ux + ry * uy
		local perp = math.abs(rx * (-uy) + ry * ux)
		if rdist > 1 and -proj / rdist > 0.35 then
			local clear = true
			local chk = math.min(320, glen)
			local at_gate = run.backstage_since and run.last_exit_goal and (run.last_exit_goal - pos):Length2D() <= 800
			for i = 1, math.ceil(chk / 48) do
				local d = math.min(i * 48, chk)
				if not at_gate and not open_xy(pos.x + ux * d, pos.y + uy * d) then
					clear = false
					break
				end
			end
			if clear then
				run.roshan_steer = nil
				return nil
			end
		end
		if not need_steer and proj > 0 and proj < math.min(glen, 780) and perp < 490 then need_steer = true end
	end
	if not need_steer then
		run.roshan_steer = nil
		return nil
	end
	local st = run.roshan_steer
	if st and (st.stage ~= run.stage_start_at or st.room ~= run.encounter or t < (st.last_t or 0)) then st = nil end
	if st and st.pt and t < st.until_t then
		local sdx, sdy = st.pt.x - pos.x, st.pt.y - pos.y
		local sdist = math.sqrt(sdx * sdx + sdy * sdy)
		if sdist > 120 then
			local sux, suy = sdx / sdist, sdy / sdist
			local ok_st, min_st = true, math.huge
			for i = 1, math.ceil(sdist / 48) do
				local d = math.min(sdist, i * 48)
				local tx, ty = pos.x + sux * d, pos.y + suy * d
				if not open_xy(tx, ty) then
					ok_st = false
					break
				end
				local rd = math.sqrt((tx - rpos.x) ^ 2 + (ty - rpos.y) ^ 2)
				if rd < min_st then min_st = rd end
			end
			if ok_st and min_st >= 460 and (not goal or (st.pt - goal):Length2D() < glen + 70) then return st.pt end
		end
	end
	local prev_dx, prev_dy = nil, nil
	if st and st.dx and t - (st.last_t or 0) < 1.6 then prev_dx, prev_dy = st.dx, st.dy end
	local base_a = goal and math.atan(goal.y - pos.y, goal.x - pos.x) or math.atan(pos.y - rpos.y, pos.x - rpos.x)
	local best_pt, best_sc, best_ca, best_sa = nil, -math.huge, nil, nil
	for k = 0, 15 do
		local a = base_a + k * (math.pi / 8)
		local ca, sa = math.cos(a), math.sin(a)
		local reach = 0
		local min_r = math.huge
		for dist_r = 48, 480, 48 do
			local tx, ty = pos.x + ca * dist_r, pos.y + sa * dist_r
			if not open_xy(tx, ty) then break end
			local rd = math.sqrt((tx - rpos.x) ^ 2 + (ty - rpos.y) ^ 2)
			if rd < min_r then min_r = rd end
			reach = dist_r
		end
		if reach >= 160 then
			local fx, fy = pos.x + ca * reach, pos.y + sa * reach
			local end_r = math.sqrt((fx - rpos.x) ^ 2 + (fy - rpos.y) ^ 2)
			local g_gain = goal and (glen - math.sqrt((goal.x - fx) ^ 2 + (goal.y - fy) ^ 2)) or 0
			local sc = math.min(end_r, 850) * 2.4 + math.min(min_r, 620) * 1.6 + g_gain * 1.15 + reach * 0.35
			if goal and glen > 1 then
				sc = math.min(end_r, 640) * 1.5 + math.min(min_r, 540) * 1.8 + g_gain * 3.1 + reach * 0.25
				if g_gain < -70 then sc = sc - 480 end
			end
			if min_r < 460 then sc = sc - 1800 - (460 - min_r) * 6 end
			if prev_dx then
				local dot_p = ca * prev_dx + sa * prev_dy
				sc = sc + (dot_p >= 0 and dot_p * 420 or (dot_p * 250 - 850))
			end
			if sc > best_sc then
				best_sc, best_ca, best_sa = sc, ca, sa
				best_pt = Vector(fx, fy, z)
			end
		end
	end
	if not best_pt then
		run.roshan_steer = nil
		return nil
	end
	local final_pt = plates.nudge_center(best_pt) or best_pt
	if (final_pt - rpos):Length2D() < 460 or (final_pt - best_pt):Length2D() > 75 then final_pt = best_pt end
	run.roshan_steer = {stage = run.stage_start_at, room = run.encounter, pt = final_pt, dx = best_ca, dy = best_sa, until_t = t + 0.55, last_t = t}
	return final_pt
end

function plates.backstage_interior_done()
	if not run.in_airlock then return false end
	if run.shop_closed and run.airlock_at and run.shop_closed >= run.airlock_at - 1 then return true end
	if run.shop_finishes and next(run.shop_finishes) ~= nil then return true end
	if run.talked and next(run.talked) ~= nil then return true end
	local obj = run.objectives
	if obj and run.airlock_at and (now() - run.airlock_at) > 1.5
		and (obj.GoShopping == true or obj.TalkToEventNPC == true or obj.OpenEliteChest == true) then
		return true
	end
	return false
end

function plates.forget_walls()
	if run.wall_cells then run.wall_cells, run.wall_version = nil, (run.wall_version or 0) + 1 end
end

function plates.step_to_barrier(hero, entry_ref)
	if not hero then return false end
	local t = now()
	local pos = Entity.GetAbsOrigin(hero)
	if run.task == "plate" or run.task == "plate_go" then return false end
	if plates.backstage_interior_done() then
		run.barrier_locked, run.barrier_tgt, run.barrier_walk_since = nil, nil, nil
		return false
	end
	local peers = plates.ally_info(hero)
	local my_de = entry_ref and (pos - entry_ref):Length2D() or 0
	for _, pe in ipairs(peers) do
		if pe.pos and entry_ref and (pe.pos - entry_ref):Length2D() > my_de + 220 and (pe.pos - pos):Length2D() > 180 then
			run.barrier_locked, run.barrier_cache = nil, nil
			plates.forget_walls()
			return false
		end
	end
	local bspot = plates.barrier_wait_spot(hero, entry_ref)
	if not bspot then
		run.barrier_locked = nil
		return false
	end
	local bl = run.barrier_locked
	if bl and bl.spot then
		local new_de = entry_ref and (bspot - entry_ref):Length2D() or (bspot - pos):Length2D()
		local old_de = entry_ref and (bl.spot - entry_ref):Length2D() or 0
		if (entry_ref and new_de > old_de + 160) or ((not entry_ref) and (bspot - bl.spot):Length2D() > 210) then
			run.barrier_locked = nil
			plates.forget_walls()
			bl = nil
		end
	end
	if bl and t >= bl.until_t then
		run.barrier_locked, run.barrier_walk_since, run.progress = nil, nil, nil
		bl = nil
	end
	if bl and t < bl.until_t and (bl.pos - pos):Length2D() < 130 then
		set_task("barrier")
		return true
	end
	local function hold_at_barrier()
		if NPC.IsRunning(hero) and t >= (run.curtain_hold_t or 0) then
			run.curtain_hold_t = t + 0.60
			run.last_move, run.path = nil, nil
			order(ORDER.DOTA_UNIT_ORDER_HOLD_POSITION)
		end
		set_task("barrier")
		return true
	end
	local bd = (bspot - pos):Length2D()
	if bd <= 112 then
		run.explore_pt = nil
		run.barrier_locked = {pos = Vector(pos.x, pos.y, pos.z), spot = bspot, until_t = t + 2.0}
		return hold_at_barrier()
	end
	if run.barrier_tgt and entry_ref and GridNav.IsTraversable(run.barrier_tgt)
		and (run.barrier_tgt - pos):Length2D() <= 1250 then
		local td = (run.barrier_tgt - entry_ref):Length2D()
		local nd = (bspot - entry_ref):Length2D()
		if nd <= td + 220 then
			bspot = run.barrier_tgt
			bd = (bspot - pos):Length2D()
		end
	end
	run.barrier_tgt = bspot
	if bd <= 1250 then
		if run.task ~= "barrier" or not run.barrier_walk_since then
			run.barrier_walk_since = t
			run.progress = nil
		end
		local moved_from_entry = (not entry_ref) or (my_de >= 140)
		if t - run.barrier_walk_since >= 1.5 and stalled(pos, bspot, 1.5) then
			if moved_from_entry then
				run.barrier_locked = {pos = Vector(pos.x, pos.y, pos.z), spot = bspot, until_t = t + 2.0}
				run.barrier_walk_since, run.progress = nil, nil
				run.explore_pt = nil
				return hold_at_barrier()
			end
			return false
		end
		set_task("barrier")
		if bd <= 165 then move_to(bspot, false) else walk_to(bspot, false) end
		return true
	end
	return false
end

function plates.explore_corridor(hero)
	if not hero or (not run.in_airlock and not run.in_vestibule) then return false end
	local t = now()
	local pos = Entity.GetAbsOrigin(hero)
	local peers, ready = plates.ally_info(hero)
	if run.in_airlock and (ready[1] or run.plate_settled or (run.airlock and Entities.Contains(run.airlock))) then
		run.explore_pt = nil
		set_task("wait", "backstage")
		return true
	end
	if plates.step_to_barrier(hero, run.airlock_entry) then return true end
	local post_shop = plates.backstage_interior_done()
	if (run.explore_steps or 0) >= ((post_shop or wants("StandOnPressurePlate")) and 6 or 2) then
		local any_near_ally = false
		for _, pe in ipairs(peers) do
			if (pe.pos - pos):Length2D() <= 1600 then any_near_ally = true break end
		end
		if any_near_ally or (run.airlock_at and t - run.airlock_at >= 14) then
			run.explore_pt = nil
			set_task("wait", "backstage")
			return true
		end
	end
	local entry = run.airlock_entry
	local ep = run.explore_pt
	if ep and (ep.pos - pos):Length2D() <= 140 then
		run.explore_pt = nil
		if run.explore_next and run.explore_next > t + 0.35 then run.explore_next = t + 0.35 end
		ep = nil
	end
	if ep and t < ep.until_t and (ep.pos - pos):Length2D() > 140 then
		if ep.last_d and (ep.pos - pos):Length2D() > ep.last_d - 40 and t - ep.last_t > 2.4 then
			local dd = (ep.pos - pos):Length2D()
			local ux, uy = (ep.pos.x - pos.x) / math.max(dd, 1), (ep.pos.y - pos.y) / math.max(dd, 1)
			learn_wall_cell(pos.x + ux * 85, pos.y + uy * 85, 35)
			run.explore_pt = nil
		else
			local cur_d = (ep.pos - pos):Length2D()
			if not ep.last_d or cur_d < ep.last_d - 40 then ep.last_d, ep.last_t = cur_d, t end
			set_task("explore")
			walk_to(ep.pos, false)
			return true
		end
	end
	if run.explore_next and t < run.explore_next then
		set_task("wait", "backstage")
		return true
	end
	run.explore_next = t + 4.0
	run.explore_steps = (run.explore_steps or 0) + 1
	local sx, sy = cell_of(pos.x), cell_of(pos.y)
	local q = {{sx, sy, 0}}
	local vis_map = {[grid_key(sx, sy)] = true}
	local best_pt, best_sc = nil, -math.huge
	local cells = run.wall_cells
	local z = pos.z
	local head = 1
	local dirs = {{1,0},{-1,0},{0,1},{0,-1},{1,1},{1,-1},{-1,1},{-1,-1}}
	while head <= #q and head <= 220 do
		local cur = q[head]
		head = head + 1
		local cx, cy, dist = cur[1], cur[2], cur[3]
		if dist >= 5 and dist <= 18 then
			local wx, wy = (cx + 0.5) * GRID, (cy + 0.5) * GRID
			local wv = Vector(wx, wy, z)
			local skip = plates.is_old_point(wv, 320)
				or (run.explore_prev and (wv - run.explore_prev):Length2D() < 340)
			if not skip and run.bad_airlock_npcs then
				for _, r in pairs(run.bad_airlock_npcs) do
					if t < r.until_t and r.pos and (wx - r.pos.x) ^ 2 + (wy - r.pos.y) ^ 2 < 420 * 420 then
						skip = true; break
					end
				end
			end
				if not skip then
				local sc = dist * 42
				if entry then sc = sc + (wv - entry):Length2D() * 0.9 end
				if run.safe then sc = sc + math.min(420, (wv - run.safe):Length2D() * 0.10) end
				local pv = plates.point_visible(wv)
				if pv == true then sc = sc + 350 elseif pv == false then sc = sc - 180 end
				if sc > best_sc then best_sc, best_pt = sc, wv end
			end
		end
		if dist < 18 then
			for _, dv in ipairs(dirs) do
				local nx, ny = cx + dv[1], cy + dv[2]
				local nk = grid_key(nx, ny)
				if not vis_map[nk] and not wall_cell_blocked(cells, nk, t) then
					local nv = Vector((nx + 0.5) * GRID, (ny + 0.5) * GRID, z)
					if GridNav.IsTraversable(nv) then
						vis_map[nk] = true
						q[#q + 1] = {nx, ny, dist + 1}
					end
				end
			end
		end
	end
	if best_pt and (best_pt - pos):Length2D() > 260 then
		local min_gain = (post_shop and wants("StandOnPressurePlate")) and -120 or 140
		if entry and (best_pt - entry):Length2D() < (pos - entry):Length2D() + min_gain and (pos - entry):Length2D() > 850 then
			return false
		end
		run.explore_prev = Vector(pos.x, pos.y, pos.z)
		run.explore_pt = {pos = best_pt, until_t = t + 5.5, last_d = (best_pt - pos):Length2D(), last_t = t}
		set_task("explore")
		walk_to(best_pt, false)
		log("airlock: exploring open corridor", string.format("%.0f,%.0f", best_pt.x, best_pt.y))
		return true
	end
	return false
end

