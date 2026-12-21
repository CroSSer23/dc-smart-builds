function plates.exit_window(left, travel, buf)
	if not left then return false end
	local window = math.min(35, math.max(12, travel + buf + 4))
	local h = run.hold
	if h then
		if h.prepare_at and left <= h.prepare_at then return true end
		h.prepare_at = left <= window and left or nil
	end
	return left <= window
end

function plates.exit_pressure(pos, units, dist, left, travel)
	if dist <= 490 or left > math.min(14, math.max(10, travel + 4)) or #units < 4 then return false end
	local n, w = 0, 0
	for _, u in ipairs(units) do
		if u.visible ~= false and not (u.decoy or u.attack_only or u.prio_destroy)
			and (u.hp or 1) > 0 and (u.x - pos.x) ^ 2 + (u.y - pos.y) ^ 2 <= 1050 ^ 2 then
			n, w = n + 1, w + math.max(1, u.weight or 1)
			if n >= 8 or (n >= 4 and w >= 9) then return true end
		end
	end
	return false
end

function plates.exit_deadline(left, travel, dist, hp, weight)
	if dist <= 490 or left > 22 then return false end
	return left <= travel + (hp < 0.44 and 4 or (weight >= 6 and 2.8 or 1.25))
end

function plates.gate_late(hero, pos, hold, left)
	if not hold or not left then return false end
	local d = (hold - pos):Length2D()
	return d > 170 and d <= 360 and left <= 1.3 + 1.25 * d / math.max(100, NPC.GetMoveSpeed(hero) or 300)
end

function plates.step_safe(pos, dest, hull)
	if not GridNav.IsTraversable(dest) or not plates.clear_line_wide(pos, dest, math.max(12, hull - 3)) then return false end
	if spot.active and spot.best and not spot.point_inside(dest.x, dest.y, 42) then return false end
	return not (shared.danger_at and (shared.danger_at(dest.x, dest.y) or 0) > 0)
end

function plates.lane_gap(pos, dest, near, hull)
	local dx, dy = dest.x - pos.x, dest.y - pos.y
	local len2 = dx * dx + dy * dy
	if len2 < 36 ^ 2 then return nil end
	local nearest = 360
	for _, u in ipairs(near) do
		local x, y = u.x - pos.x, u.y - pos.y
		local pad = hull + (u.hull or 24) + 4
		local proj = (dx * x + dy * y) / len2
		local f = math.max(0, math.min(1, proj))
		if proj > 0 and (x - dx * f) ^ 2 + (y - dy * f) ^ 2 < pad * pad then return nil end
		local gap = math.sqrt((x - dx) ^ 2 + (y - dy) ^ 2) - pad
		if gap < 10 then return nil end
		nearest = math.min(nearest, gap)
	end
	return nearest
end

function spot.point_hazard(x, y)
	return shared.danger_at and (shared.danger_at(x, y) or 0) * ((shared.dc_dodger_native_active == true) and 2.5 or 6) or 0
end

function plates.pressure_ring(pos, units)
	local close, press = {}, 0
	for _, u in ipairs(units) do
		local d2 = (u.x - pos.x) ^ 2 + (u.y - pos.y) ^ 2
		if d2 < (350 + (u.hull or 24)) ^ 2 and u.visible ~= false and not u.decoy then
			close[#close + 1] = u
			if not u.prio_destroy and not u.caster_boss and not (u.big and spot.is_stage_boss(u.npc, u.name))
				and d2 < (185 + (u.hull or 24)) ^ 2 and clear_line(pos, Vector(u.x, u.y, pos.z)) then
				press = press + 1
			end
		end
	end
	return close, press
end

function plates.breakout_lane(pos, dest, near, hull, can_phase)
	local dx, dy = dest.x - pos.x, dest.y - pos.y
	local len2 = dx * dx + dy * dy
	if len2 < 36 ^ 2 then return nil end
	local nearest, needs_phase = 360, false
	for _, u in ipairs(near) do
		local x, y = u.x - pos.x, u.y - pos.y
		local pad = hull + (u.hull or 24) + 4
		local proj = (dx * x + dy * y) / len2
		local f = math.max(0, math.min(1, proj))
		if proj > 0 and (x - dx * f) ^ 2 + (y - dy * f) ^ 2 < pad * pad then
			if not can_phase then return nil end
			needs_phase = true
		end
		local gap = math.sqrt((x - dx) ^ 2 + (y - dy) ^ 2) - pad
		if gap < 10 then return nil end
		nearest = math.min(nearest, gap)
	end
	return nearest, needs_phase
end

function plates.breakout_safe(hero, pos, dest, hull, t)
	if not plates.clear_line_wide(pos, dest, math.max(12, hull - 3))
		or not walkable(dest.x, dest.y, pos.z, pos.x, pos.y, t) then return false end
	if spot.active and spot.best and ui.spotlight and ui.spotlight:Get()
		and not spot.point_inside(dest.x, dest.y, 42) then return false end
	if shared.dc_dodger_native_active and run._dodger then
		local dd = run._dodger
		if dd.breakout_clear then return dd.breakout_clear(hero, dest, run._dctx) end
	end
	return spot.point_hazard(dest.x, dest.y) < 0.8
end

