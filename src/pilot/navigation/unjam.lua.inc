function plates.combat_move_active(hero, last, dest, t)
	if not (last and last.pos and last.attack == false and t < (last.until_t or 0)
		and (last.pos - dest):Length2D() < 60) then return false end
	local same = not last.stamped or (last.task == run.task and last.room == run.encounter
		and (last.sent_t or 0) >= (shared.dodge_until or -1) and (last.sent_t or 0) >= (run.hazard_hold or -1))
	if not same then return false end
	return NPC.IsRunning(hero) or (last.sent_t ~= nil and t >= last.sent_t and t - last.sent_t < 0.24)
end

function plates.exit_unjam(hero, pos, units, goal, t)
	local watch = run.exit_jam
	if not watch or watch.room ~= run.encounter or t < watch.last or t - watch.last > 0.65
		or (watch.pos - pos):Length2D() > 62 then
		run.exit_jam = {room = run.encounter, since = t, last = t, pos = pos}
		return false
	end
	watch.last = t
	if t - watch.since < 0.40 or t < (watch.next_try or 0) or NPC.IsStunned(hero)
		or NPC.IsChannellingAbility(hero) or shared.dc_spotlight_active or shared.dc_dodger_pending then return false end
	local close = {}
	for _, u in ipairs(units) do
		if u.visible ~= false and not (u.decoy or u.attack_only) and (u.hp or 1) > 0
			and (pos.x - u.x) ^ 2 + (pos.y - u.y) ^ 2 <= 290 ^ 2 then close[#close + 1] = u end
	end
	if #close < 2 then return false end
	watch.next_try = t + 0.38
	if plates.breakout_step(hero, pos, close, t, goal, #close) then
		run.last_move, run.walk_direct, run.walk_detour, run.path = nil, nil, nil, nil
		watch.since = t
		return true
	end
	return false
end

function plates.defend_exit(hero, units, hold, left, distance, speed, pull, open)
	if open or #units == 0 or distance > 360 or pull < 1.15 then return false end
	if distance > 170 and left <= 1.3 + 1.25 * distance / speed then return false end
	return combat_step(hero, units, nil, pull, hold, nil, false, left)
end

function plates.exit_lane_step(hero, pos, units, goal, t, hp, slack)
	if not goal or #units < 4 or (hp > 0.85 and #units < 7) or slack < 0.7
		or shared.dc_dodger_pending or spot.active or shared.dc_spotlight_active
		or t < (shared.dodge_until or 0) or t < (shared.cog_until or 0) or hero_restricted(hero) or NPC.IsStunned(hero)
		or NPC.IsChannellingAbility(hero) then return false end
	local dx, dy = goal.x - pos.x, goal.y - pos.y
	local d = math.sqrt(dx * dx + dy * dy)
	if d < 225 then return false end
	local hull = NPC.GetHullRadius(hero) or 24
	local act = run.exit_side
	if act and act.room == run.encounter and t >= act.at and t - act.at < 0.38
		and (act.dest - pos):Length2D() > 75 and (t - act.at < 0.18 or (act.pos - pos):Length2D() >= 20)
		and (act.dest - goal):Length2D() < d + 10 and plates.step_safe(pos, act.dest, hull) then return true end
	local near = {}
	for _, u in ipairs(units) do
		if u.visible ~= false and not (u.decoy or u.attack_only or u.prio_destroy)
			and (u.hp or 1) > 0 and (pos.x - u.x) ^ 2 + (pos.y - u.y) ^ 2 <= 550 ^ 2 then
			near[#near + 1] = u
		end
	end
	if #near < 4 then return false end
	local step = math.min(315, d)
	local dt = math.min(0.52, step / math.max(200, NPC.GetMoveSpeed(hero) or 300))
	local function risk(dest)
		local s = 0
		for _, u in ipairs(near) do
			local gap = math.min(fight.dist(u.x + (u.vx or 0) * dt, u.y + (u.vy or 0) * dt, dest.x, dest.y), fight.dist(u.x, u.y, dest.x, dest.y))
			if gap < 270 then s = s + (270 - gap) * (u.ranged and 0.28 or 1) end
			if gap < hull + (u.hull or 24) + 15 then s = s + 360 end
		end
		return s
	end
	local straight = Vector(pos.x + dx / d * step, pos.y + dy / d * step, pos.z)
	local risk0 = risk(straight)
	local open = plates.lane_gap(pos, straight, near, hull)
	if risk0 < 190 and open and hp >= 0.43 then return false end
	local sign = act and act.room == run.encounter and t >= act.at and t - act.at < 0.7 and act.side or 1
	local best, side, score
	if hp < 0.43 and open and risk0 < 260 and plates.step_safe(pos, straight, hull) then best, side, score = straight, sign, 0 end
	local heading = math.atan(dy, dx)
	local wide = slack > 1.3 and 1.12 or 0.74
	for _, off in ipairs({0.36, 0.70, wide}) do
		for _, dir in ipairs({sign, -sign}) do
			local a = heading + dir * off
			local dest = Vector(pos.x + step * math.cos(a), pos.y + step * math.sin(a), pos.z)
			local progress = d - (dest - goal):Length2D()
			if progress >= 45 and plates.lane_gap(pos, dest, near, hull) then
				local better = risk0 - risk(dest) - (step - progress) * 0.45
				if better > 100 and (not score or better > score) and plates.step_safe(pos, dest, hull) then
					best, side, score = dest, dir, better
				end
			end
		end
	end
	if not best then return false end
	if order(ORDER.DOTA_UNIT_ORDER_MOVE_TO_POSITION, nil, best) == false then return false end
	run.exit_side = {dest = best, pos = pos, room = run.encounter, side = side, at = t}
	run.last_move = {pos = best, attack = false, until_t = t + 0.38}
	run.spot, run.mv, run.walk_direct, run.walk_detour = nil, nil, nil, nil
	set_task("to_exit", "pack")
	return true
end

function plates.exit_late(hero, pos, hold, units, dist, left, travel, hp, cw, t)
	local h = run.hold
	if not h or not hold then return false end
	local ap = h.crowd_approach
	if ap and (t < ap or t - ap > 1.3 or left > 14 or dist <= 490) then h.crowd_approach = nil end
	if plates.exit_pressure(pos, units, dist, left, travel) then h.crowd_approach = t end
	local late = plates.exit_deadline(left, travel, dist, hp, cw)
	if not late and not (h.crowd_approach and not stalled(pos, hold, 1.1)) then return false end
	set_task("to_exit", late and "deadline" or "pack")
	local via = waypoint(pos, hold) or hold
	shared.goal = {x = via.x, y = via.y, until_t = t + 0.65}
	if late and ui.fight:Get() and cw >= 2 and plates.exit_unjam(hero, pos, units, via, t) then return true end
	walk_to(hold, false)
	return true
end

function plates.crowded_route(pos, units, goal, hp)
	if hp > 0.42 or not goal then return false end
	local gx, gy = goal.x - pos.x, goal.y - pos.y
	local len = math.sqrt(gx * gx + gy * gy)
	if len < 96 then return false end
	local dx, dy = gx / len, gy / len
	local n = 0
	for _, u in ipairs(units) do
		if u.visible ~= false and not (u.decoy or u.prio_destroy) then
			local x, y = u.x - pos.x + (u.vx or 0) * 0.32, u.y - pos.y + (u.vy or 0) * 0.32
			local fwd = x * dx + y * dy
			if fwd > 0 and fwd < math.min(660, len + 165) and math.abs(x * dy - y * dx) < 232 then
				n = n + (u.big and 2 or 1)
				if n >= (hp < 0.24 and 2 or 3) then return true end
			end
		end
	end
	return false
end

function plates.evade_at_gate(hero, pos, units, hold, left, dist, speed, hp, t)
	if not hold or left <= 0.40 or left > 12 or dist > 850 or hp > 0.48 or #units == 0
		or hero_restricted(hero) or spot.active or shared.dc_spotlight_active or shared.dc_dodger_pending
		or t < (shared.dodge_until or 0) or run.backstage_since then return false end
	local hull = NPC.GetHullRadius(hero) or 24
	local prev = run.peel
	if prev and (prev.room ~= run.encounter or t < prev.at or t >= prev.until_t) then run.peel, prev = nil, nil end
	if prev and (prev.dest - pos):Length2D() > 60 and plates.step_safe(pos, prev.dest, hull) then
		set_task("evade")
		move_to(prev.dest, false)
		return true
	end
	local dx, dy = hold.x - pos.x, hold.y - pos.y
	local len = math.max(1, math.sqrt(dx * dx + dy * dy))
	local threats, pressing = {}, plates.crowded_route(pos, units, hold, hp)
	for _, u in ipairs(units) do
		if u.visible ~= false and not (u.decoy or u.prio_destroy or u.attack_only) and (u.hp or 1) > 0
			and u.npc and Entities.Contains(u.npc) and Entity.IsAlive(u.npc) and not NPC.IsRanged(u.npc) and not NPC.IsStunned(u.npc) then
			local reach = math.min(480, math.max(145, NPC.GetAttackRange(u.npc) or 0) + hull + (u.hull or 24))
			local r = reach + (hp < 0.24 and 145 or 97)
			local x, y = u.x - pos.x + (u.vx or 0) * 0.38, u.y - pos.y + (u.vy or 0) * 0.38
			local f = math.max(0, math.min(1, (dx * x + dy * y) / (len * len), 390 / len))
			if (x - dx * f) ^ 2 + (y - dy * f) ^ 2 < r * r or (u.x - pos.x) ^ 2 + (u.y - pos.y) ^ 2 < (reach + 30) ^ 2 then pressing = true end
			threats[#threats + 1] = {x = u.x, y = u.y, r = reach}
		end
	end
	if not pressing or #threats == 0 then return false end
	local function cost(p)
		local c = (p - hold):Length2D() * 0.15
		for _, th in ipairs(threats) do
			local gap = fight.dist(p.x, p.y, th.x, th.y) - th.r
			if gap < 140 then c = c + (140 - gap) * 2 end
		end
		return c
	end
	local ux, uy = dx / len, dy / len
	local stay = cost(pos)
	local best, best_c
	for _, side in ipairs({1, -1}) do
		for _, fwd in ipairs({0.45, 0, -0.35}) do
			local ex, ey = -uy * side + ux * fwd, ux * side + uy * fwd
			local el = math.max(0.01, math.sqrt(ex * ex + ey * ey))
			local p = Vector(pos.x + ex / el * 260, pos.y + ey / el * 260, pos.z)
			if (p - hold):Length2D() / math.max(100, speed) + 0.6 < left and plates.step_safe(pos, p, hull) then
				local c = cost(p)
				if c < stay - 40 and (not best_c or c < best_c) then best, best_c = p, c end
			end
		end
	end
	if not best then return false end
	run.peel = {dest = best, pos = pos, at = t, until_t = t + 0.71, room = run.encounter}
	set_task("evade")
	move_to(best, false)
	return true
end

