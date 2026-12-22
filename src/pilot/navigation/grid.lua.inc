local function cell_of(v) return math.floor(v / GRID) end
local function grid_key(cx, cy) return (cx + 1024) * 4096 + (cy + 1024) end

local function wall_cell_blocked(cells, k, t)
	if not cells then return false end
	local exp = cells[k]
	return exp ~= nil and t < exp
end

local function learn_wall_cell(x, y, ttl)
	local key = grid_key(cell_of(x), cell_of(y))
	local lh = Heroes.GetLocal()
	local lp = lh and Entity.GetAbsOrigin(lh)
	if lp and key == grid_key(cell_of(lp.x), cell_of(lp.y)) then return end
	run.wall_cells = run.wall_cells or {}
	local t = now()
	local ttl_eff = ttl or 45
	if run.wall_hits_of ~= run.wall_cells then run.wall_hits, run.wall_hits_of = {}, run.wall_cells end
	local hit = run.wall_hits[key]
	if not hit then run.wall_hits[key] = {1, t} elseif t - hit[2] > 1 then hit[1], hit[2] = hit[1] + 1, t end
	if run.backstage_since or run.timed_stage then ttl_eff = math.min(ttl_eff, 8) end
	local until_t = t + ttl_eff
	local cur = run.wall_cells[key]
	if cur and cur > t then
		run.wall_cells[key] = math.max(cur, until_t)
		return
	end
	run.wall_cells[key] = until_t
	run.wall_version = (run.wall_version or 0) + 1
	if t >= (run.wall_reset_at or 0) + 3 then run.wall_reset_at = t + 3 end
end

shared.learn_wall = learn_wall_cell
shared.blocked_at = function(x, y)
	return wall_cell_blocked(run.wall_cells, grid_key(cell_of(x), cell_of(y)), now())
end

function plates.refresh_trees()
	local f, t = GlobalVars.GetFrameCount(), now()
	local seen = run.temp_trees
	if seen and seen.f == f then return seen.coords end
	local n = TempTrees and TempTrees.GetAll and (not TempTrees.Count and -1 or TempTrees.Count()) or 0
	if seen and seen.n == n and t >= seen.at and (n == 0 or t < seen.at + 0.25) then
		seen.f = f
		return seen.coords
	end
	local coords = {}
	for _, tr in ipairs(n ~= 0 and TempTrees.GetAll() or {}) do
		local live = tr and Entity.IsEntity(tr)
		if live and Tree and Tree.IsActive then
			local ok, act = pcall(Tree.IsActive, tr)
			live = ok and act
		end
		local o = live and Entity.GetAbsOrigin(tr)
		if o then coords[#coords + 1], coords[#coords + 2] = o.x, o.y end
	end
	if seen and (t < seen.at or table.concat(seen.coords, ",") ~= table.concat(coords, ",")) then
		run.path, run.len_path, run.path_ok_cache, run.nav_stick, run.walk_detour = nil, nil, nil, nil, nil
		run.nav_cache, run.nav_cache_n, run.gnav_fast, run.tree_cache = nil, 0, nil, nil
		run.wall_version = (run.wall_version or 0) + 1
	end
	run.temp_trees = {n = n, at = t, coords = coords, f = f}
	return coords
end

function plates.get_tree_cache()
	local f = GlobalVars.GetFrameCount()
	local tc = run.tree_cache
	if tc and tc.last_f == f then return tc end
	local temp = plates.refresh_trees()
	tc = run.tree_cache
	local t = now()
	local hero = Heroes.GetLocal()
	local hpos = hero and Entity.GetAbsOrigin(hero) or nil
	if tc and t < tc.until_t and t >= tc.until_t - 2.5 then
		if not hpos or not tc.hx then tc.last_f = f; return tc end
		local dx, dy = hpos.x - tc.hx, hpos.y - tc.hy
		if dx * dx + dy * dy <= 750 * 750 then tc.last_f = f; return tc end
	end
	if not run._map_tree_chunks and Trees and Trees.GetAll then
		local chunks = {}
		for _, tr in ipairs(Trees.GetAll() or {}) do
			if tr and Entity.IsEntity(tr) then
				local o = Entity.GetAbsOrigin(tr)
				if o then
					local ck = grid_key(math.floor(o.x / 2048), math.floor(o.y / 2048))
					local list = chunks[ck]
					if not list then list = {}; chunks[ck] = list end
					list[#list + 1] = tr
					list[#list + 1] = o.x
					list[#list + 1] = o.y
				end
			end
		end
		if next(chunks) ~= nil then run._map_tree_chunks = chunks end
	end
	local cells, buckets = {}, {}
	local function stamp_xy(ox, oy)
		local bx, by = math.floor(ox / 256), math.floor(oy / 256)
		local bk = grid_key(bx, by)
		local list = buckets[bk]
		if not list then list = {}; buckets[bk] = list end
		list[#list + 1] = ox
		list[#list + 1] = oy
		local cx0, cy0 = cell_of(ox), cell_of(oy)
		for dx = -1, 1 do
			for dy = -1, 1 do
				local cx, cy = cx0 + dx, cy0 + dy
				local px, py = cx * GRID + 32, cy * GRID + 32
				local ddx, ddy = px - ox, py - oy
				if ddx * ddx + ddy * ddy <= 72 * 72 then
					cells[grid_key(cx, cy)] = true
				end
			end
		end
	end
	local chunks = run._map_tree_chunks
	if chunks and hpos then
		local hx, hy = hpos.x, hpos.y
		local check_act = Tree and Tree.IsActive or nil
		local r2 = 2600 * 2600
		for cx = math.floor((hx - 2600) / 2048), math.floor((hx + 2600) / 2048) do
			for cy = math.floor((hy - 2600) / 2048), math.floor((hy + 2600) / 2048) do
				local list = chunks[grid_key(cx, cy)]
				if list then
					for i = 1, #list, 3 do
						local ox, oy = list[i + 1], list[i + 2]
						local ddx, ddy = ox - hx, oy - hy
						if ddx * ddx + ddy * ddy <= r2 then
							local tr = list[i]
							if (not check_act) or (Entity.IsEntity(tr) and check_act(tr)) then
								stamp_xy(ox, oy)
							end
						end
					end
				end
			end
		end
	end
	for i = 1, #temp, 2 do
		if not hpos or (temp[i] - hpos.x) ^ 2 + (temp[i + 1] - hpos.y) ^ 2 <= 2600 * 2600 then stamp_xy(temp[i], temp[i + 1]) end
	end
	tc = {
		cells = cells, buckets = buckets, empty = (next(buckets) == nil),
		hx = hpos and hpos.x or nil, hy = hpos and hpos.y or nil,
		last_f = f,
		until_t = t + 2.5,
	}
	run.tree_cache = tc
	return tc
end

function plates.tree_blocked_pt(x, y, rad)
	local tc = plates.get_tree_cache()
	if not tc or tc.empty then return false end
	local buckets = tc.buckets
	local r = rad or 68
	local r2 = r * r
	local bx, by = math.floor(x / 256), math.floor(y / 256)
	for dx = -1, 1 do
		for dy = -1, 1 do
			local list = buckets[grid_key(bx + dx, by + dy)]
			if list then
				for i = 1, #list, 2 do
					local ddx, ddy = list[i] - x, list[i + 1] - y
					if ddx * ddx + ddy * ddy < r2 then return true end
				end
			end
		end
	end
	return false
end

function plates.grid_ok(x, y, z)
	local gc = run.gnav_fast
	local f = GlobalVars.GetFrameCount()
	if not gc or gc.n > 10000 then
		gc = {map = {}, n = 0, last_f = f, until_t = now() + 0.5}
		run.gnav_fast = gc
	elseif gc.last_f ~= f then
		local t = now()
		if t >= gc.until_t or t < gc.until_t - 0.5 then
			gc = {map = {}, n = 0, last_f = f, until_t = t + 0.5}
			run.gnav_fast = gc
		else
			gc.last_f = f
		end
	end
	local cx, cy = cell_of(x), cell_of(y)
	local k = grid_key(cx, cy)
	local v = gc.map[k]
	if v == nil then
		v = GridNav.IsTraversable(Vector(cx * GRID + 32, cy * GRID + 32, z))
		gc.map[k] = v
		gc.n = gc.n + 1
	end
	return v
end

shared.nav_grid_ok, shared.nav_tree_blocked = plates.grid_ok, plates.tree_blocked_pt

function plates.traversable_xyz(x, y, z, tree_rad)
	if not plates.grid_ok(x, y, z) then return false end
	return not plates.tree_blocked_pt(x, y, tree_rad or 68)
end

function plates.traversable(v, tree_rad)
	if not v then return false end
	return plates.traversable_xyz(v.x, v.y, v.z, tree_rad)
end

local function heap_push(hn, hf, node, f)
	local n = #hn + 1
	hn[n], hf[n] = node, f
	while n > 1 do
		local up = n // 2
		if hf[up] <= f then break end
		hn[n], hf[n] = hn[up], hf[up]
		n = up
	end
	hn[n], hf[n] = node, f
end
local function heap_pop(hn, hf)
	local size = #hn
	if size == 0 then return nil end
	local top = hn[1]
	local ln, lf = hn[size], hf[size]
	hn[size], hf[size] = nil, nil
	size = size - 1
	if size > 0 then
		local n = 1
		while true do
			local l = n * 2
			if l > size then break end
			local r = l + 1
			local m = (r <= size and hf[r] < hf[l]) and r or l
			if lf <= hf[m] then break end
			hn[n], hf[n] = hn[m], hf[m]
			n = m
		end
		hn[n], hf[n] = ln, lf
	end
	return top
end

local STEPS = {{1, 0, 1}, {-1, 0, 1}, {0, 1, 1}, {0, -1, 1}, {1, 1, 1.414}, {1, -1, 1.414}, {-1, 1, 1.414}, {-1, -1, 1.414}}

local function snap_walkable(cx, cy, ref_x, ref_y, max_r, is_free)
	if is_free(cx, cy) then return cx, cy end
	local bx, by, best_sc = nil, nil, math.huge
	for r = 1, max_r do
		for dx = -r, r do
			for dy = -r, r do
				if math.abs(dx) == r or math.abs(dy) == r then
					local nx, ny = cx + dx, cy + dy
					if is_free(nx, ny) then
						local sc = (dx * dx + dy * dy) * 100 + math.abs(nx - ref_x) + math.abs(ny - ref_y)
						if sc < best_sc then bx, by, best_sc = nx, ny, sc end
					end
				end
			end
		end
		if bx then return bx, by end
	end
	return cx, cy
end

function plates.route_scale(t)
	if not run.route_grid or t >= (run.route_until or 0) or run.in_airlock or run.ten_left
		or t < (run.finale_commit_until or 0) then return 0 end
	local left = (run.route_deadline or math.huge) - t
	if left >= 0 and left <= 10 then return 0 end
	return run.backstage_since and 0 or 1.65
end

function plates.hot_segment(a, b, goal, scale)
	if scale <= 0 then return false end
	local dx, dy = b.x - a.x, b.y - a.y
	local len = math.max(1, math.sqrt(dx * dx + dy * dy))
	for d = math.min(80, len), math.min(1500, len), 80 do
		local x, y = a.x + dx * d / len, a.y + dy * d / len
		local gap = math.max(math.abs(goal.x - x), math.abs(goal.y - y))
		if run.route_risk(x, y) * scale * math.min(1, gap / 380) > 0.32 then return true end
	end
	return false
end

local function find_path(from, goal, scale, loose_diag, max_budget, max_pad, max_sec)
	local z = from.z
	local t = now()
	local sx, sy, gx, gy = cell_of(from.x), cell_of(from.y), cell_of(goal.x), cell_of(goal.y)
	local pad = max_pad or 38
	local minx, maxx = math.min(sx, gx) - pad, math.max(sx, gx) + pad
	local miny, maxy = math.min(sy, gy) - pad, math.max(sy, gy) + pad
	local walls = run.wall_cells
	local tree_cells = plates.get_tree_cache().cells
	local nav = run.nav_cache
	local nav_n = run.nav_cache_n or 0
	if not nav or nav_n > 14000 or t >= (nav.until_t or 0) then
		nav, nav_n = {until_t = t + 0.5}, 0
		run.nav_cache = nav
	end
	local function raw_free(cx, cy)
		local k = grid_key(cx, cy)
		if tree_cells and tree_cells[k] then return false end
		local v = nav[k]
		if v == nil then
			v = GridNav.IsTraversable(Vector(cx * GRID + 32, cy * GRID + 32, z))
			nav[k] = v
			nav_n = nav_n + 1
		end
		return v
	end
	local function free(cx, cy)
		if cx < minx or cx > maxx or cy < miny or cy > maxy then return false end
		local k = grid_key(cx, cy)
		if walls and wall_cell_blocked(walls, k, t) then return false end
		return raw_free(cx, cy)
	end
	sx, sy = snap_walkable(sx, sy, gx, gy, 2, free)
	local ogx, ogy = gx, gy
	gx, gy = snap_walkable(gx, gy, sx, sy, 4, free)
	if not free(gx, gy) or not free(sx, sy) then
		run.nav_cache_n = nav_n
		return nil, nil, false
	end
	local snapped_goal = (gx ~= ogx or gy ~= ogy)
	local start, target = grid_key(sx, sy), grid_key(gx, gy)
	if start == target then
		run.nav_cache_n = nav_n
		return {snapped_goal and Vector(gx * GRID + 32, gy * GRID + 32, z) or goal}, (goal - from):Length2D(), false
	end
	local function wall_pen(cx, cy)
		local blk = 0
		if not raw_free(cx + 1, cy) then blk = blk + 1 end
		if not raw_free(cx - 1, cy) then blk = blk + 1 end
		if not raw_free(cx, cy + 1) then blk = blk + 1 end
		if not raw_free(cx, cy - 1) then blk = blk + 1 end
		if blk == 0 then return 0 end
		if blk == 1 then return 0.45 end
		return 0.95
	end
	local g, came, closed = {[start] = 0}, {}, {}
	local cx_of, cy_of = {[start] = sx}, {[start] = sy}
	local hn, hf = {}, {}
	heap_push(hn, hf, start, 0)
	local found, timed_out, budget = false, false, max_budget or 1600
	local deadline = os.clock() + (max_sec or 0.0045)
	while budget > 0 do
		if (budget % 32) == 0 and os.clock() >= deadline then
			timed_out = true
			break
		end
		local k = heap_pop(hn, hf)
		if not k then break end
		if k == target then found = true break end
		if not closed[k] then
			closed[k] = true
			budget = budget - 1
			local x, y = cx_of[k], cy_of[k]
			local gk = g[k]
			for i = 1, 8 do
				local s = STEPS[i]
				local nx, ny = x + s[1], y + s[2]
				local nk = grid_key(nx, ny)
				if not closed[nk] then
					local diag_ok = s[3] == 1
						or (loose_diag and (free(x + s[1], y) or free(x, y + s[2])))
						or (free(x + s[1], y) and free(x, y + s[2]))
					if diag_ok and (nk == target or free(nx, ny)) then
						local wpen = (nk == target) and 0 or wall_pen(nx, ny)
						local cost = gk + s[3] + wpen
						if scale > 0 then
							local gap = math.max(math.abs(nx - gx), math.abs(ny - gy))
							cost = cost + s[3] * scale * math.min(1, gap / 6) * run.route_risk(nx * GRID + 32, ny * GRID + 32)
						end
						local prev = g[nk]
						if not prev or cost < prev then
							g[nk], came[nk], cx_of[nk], cy_of[nk] = cost, k, nx, ny
							local hx, hy = math.abs(nx - gx), math.abs(ny - gy)
							heap_push(hn, hf, nk, cost + math.max(hx, hy) + 0.414 * math.min(hx, hy))
						end
					end
				end
			end
		end
	end
	run.nav_cache_n = nav_n
	if not found then return nil, nil, (not timed_out) and (budget > 0) end
	local rev = {}
	local k = target
	while k do
		rev[#rev + 1] = k
		k = came[k]
	end
	local ncells = #rev
	local cells = {}
	for i = 1, ncells do cells[i] = rev[ncells - i + 1] end
	local points = {}
	for i = 2, ncells do
		local a, b, c = cells[i - 1], cells[i], cells[i + 1]
		local turn = not c or (cx_of[b] - cx_of[a] ~= cx_of[c] - cx_of[b]) or (cy_of[b] - cy_of[a] ~= cy_of[c] - cy_of[b])
		if turn then points[#points + 1] = Vector(cx_of[b] * GRID + 32, cy_of[b] * GRID + 32, z) end
	end
	local final_pt = snapped_goal and Vector(gx * GRID + 32, gy * GRID + 32, z) or goal
	if #points == 0 then return {final_pt}, (final_pt - from):Length2D(), false end
	points[#points] = final_pt
	local total, prev = 0, from
	for _, pt in ipairs(points) do
		total, prev = total + (pt - prev):Length2D(), pt
	end
	return points, total, false
end

