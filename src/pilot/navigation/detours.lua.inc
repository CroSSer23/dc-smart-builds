local function creep_toward(pos, goal, max_dist)
	local dx, dy = goal.x - pos.x, goal.y - pos.y
	local len = math.max(1, math.sqrt(dx * dx + dy * dy))
	local ux, uy = dx / len, dy / len
	local walls = run.wall_cells
	local t = now()
	local best = nil
	local limit = math.min(len, max_dist or 1500)
	for d = 0, limit, 30 do
		local cx, cy = pos.x + ux * d, pos.y + uy * d
		if not plates.traversable_xyz(cx, cy, pos.z, 64) then break end
		if walls and wall_cell_blocked(walls, grid_key(cell_of(cx), cell_of(cy)), t) then break end
		best = Vector(cx, cy, pos.z)
	end
	return best
end

local pick_skirt_detour

local function waypoint(pos, goal)
	plates.refresh_trees()
	local t = now()
	local wd_act = run.walk_detour
	if wd_act and t < wd_act.until_t and (wd_act.goal - goal):Length2D() < 340
		and (wd_act.pt - pos):Length2D() > 85 and plates.clear_line_wide(pos, wd_act.pt, 22) then
		return wd_act.pt
	end
	local stick = run.nav_stick
	local scale = plates.route_scale(t)
	if stick and t < stick.until_t and (stick.goal - goal):Length2D() < 120
		and (stick.pos - pos):Length2D() > 60 and stick.walls == run.wall_version and stick.scale == scale
		and stick.exit == run.backstage_since
		and (plates.clear_line_wide(pos, stick.pos, 20) or clear_line(pos, stick.pos) or stick.native) then
		return stick.pos
	end
	run.nav_stick = nil
	if (pos - goal):Length2D() <= 900 and plates.clear_line_wide(pos, goal, 26)
		and not plates.hot_segment(pos, goal, goal, scale) then
		return goal
	end
	local c = ensure_path(pos, goal, false)
	local points = c.points
	if (not points or #points == 0) and run.backstage_since then
		local snapped = snap_goal_traversable(pos, goal, 480)
		run.nav_stick = {goal = goal, pos = snapped, until_t = t + 1.8, walls = run.wall_version, scale = scale,
			exit = run.backstage_since, native = true}
		return snapped
	end
	if not points or #points == 0 then
		local creep = creep_toward(pos, goal, 1500)
		local creep_d = creep and (creep - pos):Length2D() or 0
		if (not run.in_airlock) and (goal - pos):Length2D() > 320
			and ((not creep) or ((creep - goal):Length2D() > 320 and creep_d < 280)) then
			local sk = pick_skirt_detour(pos, goal, run.detour_side or 1)
			if sk and (sk - pos):Length2D() > 70 then
				sk = plates.nudge_center(sk)
				run.nav_stick = {goal = goal, pos = sk, until_t = t + 1.2, walls = run.wall_version, scale = scale, exit = run.backstage_since}
				return sk
			end
		end
		if creep and creep_d > 70 then return plates.nudge_center(creep) end
		return pos
	end
	local function choose(path)
		local pts = path.points
		local idx = math.max(1, math.min(#pts, path.idx or 1))
		while idx < #pts do
			local dp = (pts[idx] - pos):Length2D()
			if dp < 55 or (dp < 115 and plates.clear_line_wide(pos, pts[idx + 1], 24)
				and not plates.hot_segment(pos, pts[idx + 1], goal, scale)) then
				idx = idx + 1
			else
				break
			end
		end
		local pick
		for pass = 1, 2 do
			for i = idx, math.min(#pts, idx + 8) do
				if i > idx and plates.hot_segment(pos, pts[i], goal, scale) then break end
				if (pass == 1 and plates.clear_line_wide(pos, pts[i], 26)) or (pass == 2 and clear_line(pos, pts[i])) then
					pick = i
				elseif pick then
					break
				end
			end
			if pick then break end
		end
		return pick, idx
	end
	local pick, idx = choose(c)
	if not pick and t - c.built_at >= 0.45 then
		c = ensure_path(pos, goal, true)
		points = c.points
		if (not points or #points == 0) and run.backstage_since then
			local snapped = snap_goal_traversable(pos, goal, 480)
			run.nav_stick = {goal = goal, pos = snapped, until_t = t + 1.8, walls = run.wall_version, scale = scale,
				exit = run.backstage_since, native = true}
			return snapped
		end
		if not points or #points == 0 then return creep_toward(pos, goal, 1500) or pos end
		pick, idx = choose(c)
	end
	c.idx = pick or idx
	local chosen = points[c.idx]
	if c.idx < #points then
		local centered = plates.nudge_center(chosen)
		if clear_line(pos, centered) then chosen = centered end
	end
	if not pick and plates.path_hits_walls({chosen}, t, pos)
		and not wall_cell_blocked(run.wall_cells, grid_key(cell_of(pos.x), cell_of(pos.y)), t)
		and plates.path_hits_walls({chosen}, t, Vector(cell_of(pos.x) * GRID + 32, cell_of(pos.y) * GRID + 32, pos.z)) then return pos end
	run.nav_stick = {goal = goal, pos = chosen, until_t = t + (scale > 0 and 0.65 or 1.8),
		walls = run.wall_version, scale = scale, exit = run.backstage_since}
	return chosen
end

pick_skirt_detour = function(pos, goal, prefer_side)
	local base_a = math.atan(goal.y - pos.y, goal.x - pos.x)
	local side = prefer_side or 1
	local offsets = {0.65, 1.05, 1.48, 1.92, 2.35}
	local best_pt, best_sc = nil, -math.huge
	local z = pos.z
	local cells = run.wall_cells
	local t = now()
	local scale = plates.route_scale(t)
	for _, sgn in ipairs({side, -side}) do
		for _, off in ipairs(offsets) do
			local a = base_a + sgn * off
			local ca, sa = math.cos(a), math.sin(a)
			local reach = 0
			for dist_r = 64, 480, 48 do
				local tx, ty = pos.x + ca * dist_r, pos.y + sa * dist_r
				if not plates.traversable(Vector(tx, ty, z), 66)
					or (cells and wall_cell_blocked(cells, grid_key(cell_of(tx), cell_of(ty)), t)) then
					break
				end
				reach = dist_r
			end
			if reach >= 160 then
				local fx, fy = pos.x + ca * reach, pos.y + sa * reach
				local open_tip = 0
				for k = 0, 7 do
					local ka = k * 0.78539816
					if plates.traversable(Vector(fx + math.cos(ka) * 112, fy + math.sin(ka) * 112, z), 66) then
						open_tip = open_tip + 1
					end
				end
				local fwd = 0
				local gdx, gdy = goal.x - fx, goal.y - fy
				local gd = math.max(1, math.sqrt(gdx * gdx + gdy * gdy))
				local gcx, gcy = gdx / gd, gdy / gd
				for fd = 64, 320, 64 do
					if plates.traversable(Vector(fx + gcx * fd, fy + gcy * fd, z), 66) then
						fwd = fd
					else
						break
					end
				end
				local sc = reach * 1.15 + open_tip * 68 + fwd * 1.35 + (sgn == side and 95 or 0) - off * 55
				if scale > 0 then sc = sc - 220 * scale * run.route_risk(fx, fy) end
				if sc > best_sc then
					best_sc = sc
					best_pt = Vector(fx, fy, z)
				end
			end
		end
	end
	return best_pt
end

function plates.door_through_pt(hero, exit_goal, sweep_step)
	if not (hero and exit_goal) then return exit_goal end
	local hpos = Entity.GetAbsOrigin(hero)
	local route = run.exit_route or plates.exit_plan(hero, exit_goal, now())
	local ix, iy = route.ux, route.uy
	local px, py = -iy, ix
	local lane = ((Entity.GetIndex(hero) % 3) - 1) * 50
	local step = sweep_step or 0
	local side = lane < 0 and -1 or 1
	local lat = ({lane, 0, 78 * side, -78 * side})[step + 1] or 0
	if step == 1 and lane == 0 then lat = -52 end
	local depth = route.depth or 0
	local first = step == 0 and 195 or 285
	local fallback
	for _, off in ipairs({lat, 0, -lat}) do
		for _, f in ipairs({first, 145, 85}) do
			local fd = math.max(f, math.min(560, depth + 145))
			local cand = Vector(exit_goal.x + ix * fd + px * off, exit_goal.y + iy * fd + py * off, exit_goal.z)
			if not GridNav.IsTraversable or GridNav.IsTraversable(cand) then
				fallback = fallback or cand
				if route.phase ~= "cross" or plates.clear_line_wide(hpos, cand, 22) then return cand end
			end
		end
	end
	return fallback or exit_goal
end

function plates.try_exit_push(pos, goal, dist, t)
	if t < (run.exit_push_ban or 0) or t < (shared.dodge_until or 0) or t < (shared.cog_until or 0) then return false end
	local ep = run.exit_push
	if ep and t - (ep.seen_t or t) > 0.6 then ep.best, ep.chk_t = dist, t end
	if not ep then
		ep = {goal = goal, until_t = t + 3.0, best = dist, chk_t = t}
		run.exit_push = ep
		log("exit: pushing through the open gate directly", string.format("dist=%.0f", dist))
	end
	ep.seen_t = t
	if dist < ep.best - 30 then
		ep.best, ep.chk_t = dist, t
		ep.until_t = math.max(ep.until_t, t + 1.5)
	end
	if t - ep.chk_t > 1.3 then
		run.exit_push, run.exit_push_ban, run.exit_blocked_goal = nil, t + 2.5, goal
		run.walk_direct, run.path, run.nav_stick, run.last_move = nil, nil, nil, nil
		local f = math.min(1, 86 / math.max(1, dist))
		learn_wall_cell(pos.x + (goal.x - pos.x) * f, pos.y + (goal.y - pos.y) * f, 2.5)
		log("exit: direct push stalled, back to A*", string.format("dist=%.0f", dist))
		return false
	end
	set_task("backstage")
	local dest = goal
	if run.backstage_open and not run.in_vestibule and dist <= 780 and dist > 145 then
		local hero = Heroes.GetLocal()
		if hero and Entities.Contains(hero) then
			local pt = plates.door_through_pt(hero, goal, 0)
			if plates.clear_line_wide(pos, pt, 22) then dest = pt end
		end
	end
	move_to(dest, false)
	return true
end

