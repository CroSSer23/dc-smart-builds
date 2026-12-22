local function clear_line(a, b)
	local dx, dy, dz = b.x - a.x, b.y - a.y, (b.z or a.z) - a.z
	local steps = math.max(1, math.ceil(math.sqrt(dx * dx + dy * dy) / 24))
	local cells = run.wall_cells
	local t = cells and now() or 0
	for i = 1, steps do
		local k = i / steps
		local x, y, z = a.x + dx * k, a.y + dy * k, a.z + dz * k
		if not plates.traversable_xyz(x, y, z, 64) then return false end
		if cells and wall_cell_blocked(cells, grid_key(cell_of(x), cell_of(y)), t) then return false end
	end
	return true
end
fight.clear_line = clear_line

function plates.clear_line_wide(a, b, half_w)
	local dx, dy, dz = b.x - a.x, b.y - a.y, (b.z or a.z) - a.z
	local dist = math.sqrt(dx * dx + dy * dy)
	if dist < 1 then return true end
	local hw = half_w or 26
	local px, py = (-dy / dist) * hw, (dx / dist) * hw
	local steps = math.max(1, math.ceil(dist / 28))
	local cells = run.wall_cells
	local t = cells and now() or 0
	for i = 1, steps do
		local k = i / steps
		local x, y, z = a.x + dx * k, a.y + dy * k, a.z + dz * k
		if not plates.traversable_xyz(x, y, z, 66) then return false end
		if cells and wall_cell_blocked(cells, grid_key(cell_of(x), cell_of(y)), t) then return false end
		if i < steps then
			if cells and (shared.blocked_at(x + px, y + py) or shared.blocked_at(x - px, y - py)) then return false end
			if not plates.traversable_xyz(x + px, y + py, z, 52) then return false end
			if not plates.traversable_xyz(x - px, y - py, z, 52) then return false end
		end
	end
	return true
end

function plates.nudge_center(pt)
	if not pt then return pt end
	local z = pt.z or 0
	local ox, oy, blocked = 0, 0, 0
	for _, d in ipairs({{42, 0}, {-42, 0}, {0, 42}, {0, -42}}) do
		if plates.traversable_xyz(pt.x + d[1], pt.y + d[2], z, 66) and not shared.blocked_at(pt.x + d[1], pt.y + d[2]) then
			ox, oy = ox + d[1], oy + d[2]
		else
			blocked = blocked + 1
		end
	end
	if blocked == 0 or (ox == 0 and oy == 0) then return pt end
	local len = math.sqrt(ox * ox + oy * oy)
	local nx, ny = pt.x + (ox / len) * 26, pt.y + (oy / len) * 26
	return plates.traversable_xyz(nx, ny, z, 66) and not shared.blocked_at(nx, ny) and Vector(nx, ny, z) or pt
end

function plates.simplify_path(pos, raw_path)
	if not raw_path or #raw_path == 0 then return nil, 0 end
	local out = {}
	local prev = pos
	local total = 0
	local n = #raw_path
	for i = 1, n do
		local pt = raw_path[i]
		local d = (pt - prev):Length2D()
		local is_corner = false
		if i < n and d >= 55 then
			local nxt = raw_path[i + 1]
			local dx1, dy1 = pt.x - prev.x, pt.y - prev.y
			local dx2, dy2 = nxt.x - pt.x, nxt.y - pt.y
			local l1 = math.sqrt(dx1 * dx1 + dy1 * dy1)
			local l2 = math.sqrt(dx2 * dx2 + dy2 * dy2)
			if l1 > 1 and l2 > 1 and ((dx1 * dx2 + dy1 * dy2) / (l1 * l2)) < 0.92 then
				is_corner = true
			end
		end
		if i == n or d >= 110 or is_corner then
			local kept = (i == n) and pt or plates.nudge_center(pt)
			out[#out + 1] = kept
			total = total + (kept - prev):Length2D()
			prev = kept
		end
	end
	if #out == 0 then return {raw_path[n]}, (raw_path[n] - pos):Length2D() end
	return out, total
end

function plates.path_hits_walls(raw_path, t, from)
	if not raw_path then return false end
	local cells = run.wall_cells
	local has_walls = cells and next(cells) ~= nil
	local trees = #plates.refresh_trees() > 0 and plates.get_tree_cache().cells
	if not has_walls and not trees then return false end
	local prev = from or raw_path[1]
	for _, pt in ipairs(raw_path) do
		local dx, dy = pt.x - prev.x, pt.y - prev.y
		local len = math.sqrt(dx * dx + dy * dy)
		local steps, side = math.max(1, math.ceil(len / 24)), 18 / math.max(1, len)
		for i = 1, steps do
			local x, y = prev.x + dx * i / steps, prev.y + dy * i / steps
			if trees and trees[grid_key(cell_of(x), cell_of(y))] then return true end
			for s = -1, has_walls and 1 or -2 do
				if wall_cell_blocked(cells, grid_key(cell_of(x - dy * side * s), cell_of(y + dx * side * s)), t) then return true end
			end
		end
		prev = pt
	end
	return false
end

local function snap_goal_traversable(pos, goal, max_r)
	if GridNav.IsTraversable(goal) then return goal end
	local dx, dy = pos.x - goal.x, pos.y - goal.y
	local dl = math.sqrt(dx * dx + dy * dy)
	local base_a = dl > 1 and math.atan(dy, dx) or 0
	local best, best_d = nil, math.huge
	for _, r in ipairs({80, 160, 250, 360, max_r or 480}) do
		for k = 0, 7 do
			local ang = base_a + (k == 0 and 0 or ((k % 2 == 1 and 1 or -1) * math.ceil(k / 2) * 0.78539816))
			local cand = Vector(goal.x + math.cos(ang) * r, goal.y + math.sin(ang) * r, goal.z or pos.z)
			if GridNav.IsTraversable(cand) then
				local dc = (cand - goal):Length2D()
				if dc < best_d then
					best, best_d = cand, dc
				end
			end
		end
		if best then return best end
	end
	return goal
end

function plates.unlearn_walls_along(from, pts)
	local cells = run.wall_cells
	if not cells or not pts then return false end
	local hits, t = run.wall_hits_of == cells and run.wall_hits or nil, now()
	local cleared = false
	local ax, ay = from.x, from.y
	for i = 1, #pts do
		local dx, dy = pts[i].x - ax, pts[i].y - ay
		local n = math.max(1, math.ceil(math.sqrt(dx * dx + dy * dy) / (GRID * 0.5)))
		for s = 0, n do
			local cx, cy = cell_of(ax + dx * s / n), cell_of(ay + dy * s / n)
			for ox = -1, 1 do
				for oy = -1, 1 do
					local k = grid_key(cx + ox, cy + oy)
					local h = hits and hits[k]
					if cells[k] and not (h and (h[1] >= 2 or t - h[2] < 10)) then
						cells[k] = nil
						cleared = true
					end
				end
			end
		end
		ax, ay = pts[i].x, pts[i].y
	end
	if cleared then run.wall_version = (run.wall_version or 0) + 1 end
	return cleared
end

local function ensure_path(pos, goal, force, slot)
	slot = slot or "path"
	plates.refresh_trees()
	local t = now()
	local c = run[slot]
	if c and (t < c.built_at or c.room ~= run.encounter or c.stage ~= run.stage_start_at or c.exit ~= run.backstage_since) then c = nil end
	local d_goal = (goal - pos):Length2D()
	local goal_tol = math.min(180, math.max(55, d_goal * 0.14))
	local scale = plates.route_scale(t)
	if not force and c and t < c.until_t and (c.goal - goal):Length2D() < goal_tol and c.walls == (run.wall_version or 0)
		and c.scale == scale and not (c.points and not c.dead and (c.points[#c.points] - pos):Length2D() < 40 and d_goal > 140) then
		return c
	end
	local old = not force and c and c.points and #c.points > 0 and not c.dead and c.walls == (run.wall_version or 0)
		and (c.goal - goal):Length2D() < goal_tol and (c.points[#c.points] - pos):Length2D() >= 40 and (scale > 0 or (c.scale or 0) <= 0) and c or nil
	local points, plen, used_native
	local exiting = run.backstage_since ~= nil
	local native_path = GridNav.BuildPath(pos, goal, false)
	local function near(np)
		local d = np and #np > 0 and (np[#np] - goal):Length2D()
		return d and (d < (exiting and 720 or 520) or d < d_goal - (exiting and 90 or 200))
	end
	if not near(native_path) and exiting and run.last_exit_goal and (run.last_exit_goal - goal):Length2D() > 40 then
		local np_arch = GridNav.BuildPath(pos, run.last_exit_goal, false)
		if np_arch and #np_arch > 0 then native_path = np_arch end
	end
	if not near(native_path) then
		local snapped = snap_goal_traversable(pos, goal, exiting and 560 or 480)
		if snapped ~= goal then
			local np2 = GridNav.BuildPath(pos, snapped, false)
			if np2 and #np2 > 0 then native_path = np2 end
		end
	end
	local native_last = native_path and #native_path > 0 and native_path[#native_path] or nil
	local native_progress = native_last and ((native_last - goal):Length2D() < d_goal - (exiting and 90 or 180)
		and (native_last - pos):Length2D() > (exiting and 90 or 150)) or false
	local native_ok = native_last and ((native_last - goal):Length2D() < (exiting and 740 or 540) or native_progress)
		and (d_goal <= 140 or (native_last - pos):Length2D() >= 40)
		and not plates.path_hits_walls(native_path, t, pos)
	local hot = false
	if native_ok then
		points, plen = plates.simplify_path(pos, native_path)
		if plates.path_hits_walls(points, t, pos) then
			points, plen = nil, nil
		elseif scale > 0 then
			local prev = pos
			for i = 1, math.min(#points, 12) do
				if plates.hot_segment(prev, points[i], goal, scale) then hot = true break end
				prev = points[i]
			end
		end
	end
	used_native = points ~= nil
	if not points or hot then
		local pts, len = find_path(pos, goal, scale, false, 1600, 36, 0.004)
		if not pts and not points then
			pts, len = find_path(pos, goal, scale, true, 1000, 30, 0.0025)
		end
		if pts then points, plen, used_native = pts, len, false end
	end
	if not points and native_last and t >= (run.wall_reset_at or 0)
		and ((native_last - goal):Length2D() < 540 or native_progress) and (d_goal <= 140 or (native_last - pos):Length2D() >= 40)
		and plates.unlearn_walls_along(pos, native_path) then
		run.wall_reset_at = t + 6
		log("nav: unlearned walls along engine route")
		points, plen = plates.simplify_path(pos, native_path)
		if plates.path_hits_walls(points, t, pos) then points, plen = nil, nil end
		used_native = points ~= nil
	end
	if old and points and plen and old.walls == (run.wall_version or 0) then
		local oi = math.max(1, math.min(#old.points, old.idx or 1))
		local rest = table.move(old.points, oi, #old.points, 1, {})
		local orem = (rest[1] - pos):Length2D()
		for i = 2, #rest do orem = orem + (rest[i] - rest[i - 1]):Length2D() end
		local keep = plen >= orem * 0.8 and not plates.path_hits_walls(rest, t, pos)
			and ((rest[1] - pos):Length2D() < 60 or plates.clear_line_wide(pos, rest[1], 20))
		local prev = pos
		for i = 1, math.min(#rest, 12) do
			if not keep then break end
			if plates.hot_segment(prev, rest[i], goal, scale) then keep = false end
			prev = rest[i]
		end
		if keep then
			old.until_t, old.scale = t + (scale > 0 and 0.85 or 2.2), scale
			return old
		end
	end
	local ttl = points and (scale > 0 and 0.85 or 2.2) or 1.2
	c = {goal = goal, until_t = t + ttl, built_at = t, points = points, idx = 1, len = plen,
		walls = run.wall_version or 0, native = used_native, scale = scale,
		engine = used_native and native_path or nil, from = pos,
		room = run.encounter, stage = run.stage_start_at, exit = run.backstage_since,
		dead = points ~= nil and (points[#points] - pos):Length2D() < 40 and d_goal > 140}
	run[slot] = c
	return c
end

