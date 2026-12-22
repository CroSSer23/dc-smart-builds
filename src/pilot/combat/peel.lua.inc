function spot.guard_eggs(units, pos, hp)
	if hp >= 0.39 then return units end
	local egg, threat = false, false
	for _, u in ipairs(units) do
		if u.name and u.name:find("broodmother_egg", 1, true) then egg = true
		elseif u.visible ~= false and not (u.decoy or u.prio_destroy)
			and (u.x - pos.x) ^ 2 + (u.y - pos.y) ^ 2 < (u.big and 770 or 585) ^ 2 then threat = true end
		if egg and threat then break end
	end
	if not (egg and threat) then return units end
	local out = {}
	for _, u in ipairs(units) do
		if not (u.name and u.name:find("broodmother_egg", 1, true)) then out[#out + 1] = u
		elseif run.focus == u.npc then run.focus = nil end
	end
	return out
end

function spot.burst_pressure(t, hp)
	local p = run.pressure
	return hp <= 0.82 and p ~= nil and p.room == run.encounter and p.until_t ~= nil and t >= p.start and t < p.until_t
end

function spot.peel(hero, pos, units, near, t, hp, goal, retreat, gate, box_chaser)
	local old = run.peel
	if old and (t < old.at or t > old.until_t or old.room ~= run.encounter or (old.box and not box_chaser)) then run.peel, old = nil, nil end
	local burst = spot.burst_pressure(t, hp)
	local shift = gate and 0 or 0.02 * (run.care or 0)
	if (hp > 0.53 + shift and not burst and not old and not box_chaser) or fight.brawl or run.minigame or run.guard_zone or spot.active or shared.dc_spotlight_active
		or shared.dc_dodger_pending or t < (shared.dodge_until or 0) or NPC.IsStunned(hero)
		or NPC.HasModifier(hero, "modifier_item_satanic_unholy") or NPC.HasModifier(hero, "modifier_item_satanic_active")
		or fight.busy(hero) then
		run.peel = nil
		return false
	end
	local close, total, pursued = 0, 0, false
	local danger = run.heavy_melee
	if danger and not (danger.room == run.encounter and t >= danger.t and t - danger.t < 2.9
		and NPC.IsRanged(hero) and Entity.GetHealth(hero) <= danger.amount * 1.14) then danger = nil end
	local chaser = box_chaser
	if box_chaser then pursued = true end
	for _, u in ipairs(units) do
		if u.visible ~= false and not (u.decoy or u.prio_destroy or u.caster_boss) then
			local d2 = (pos.x - u.x) ^ 2 + (pos.y - u.y) ^ 2
			if not box_chaser and danger and u.npc == danger.npc and d2 < 610 ^ 2 and not NPC.IsStunned(u.npc)
				and (u.hp or 0) > math.max(50, (NPC.GetMinDamage(hero) or 0) + (NPC.GetBonusDamage(hero) or 0)) then
				local reach = math.min(490, math.max(155, NPC.GetAttackRange(u.npc) or 0) + (u.hull or 24) + (NPC.GetHullRadius(hero) or 24) + 218)
				if math.min(d2, (u.x - pos.x + (u.vx or 0) * 0.46) ^ 2 + (u.y - pos.y + (u.vy or 0) * 0.46) ^ 2) < reach ^ 2 then
					chaser, pursued = u, true
				end
			end
			if d2 < 490 ^ 2 then
				total = total + 1
				if d2 < 290 ^ 2 then close = close + 1 end
				if hp <= 0.19 then
					local px, py = u.x - pos.x + (u.vx or 0) * 0.46, u.y - pos.y + (u.vy or 0) * 0.46
					if px * px + py * py < 280 ^ 2 then pursued = true end
				end
			end
		end
	end
	local hurt = run.hit_at and t >= run.hit_at and t - run.hit_at <= 1.35
	local crowd = plates.crowded_route(pos, units, goal, hp)
	local critical = pursued or (hp <= 0.22 and close > 0 and (total >= 2 or hp <= 0.09))
	if not old and not (gate or critical or crowd or (burst and close >= 3 and total >= 5) or (hp <= 0.22 and hurt and close > 0 and (goal or total >= 2))
		or (hp <= 0.36 + shift and close >= 2 and total >= 4) or (hp <= 0.48 + shift and hurt and total >= 7 and close >= 3)) then return false end
	local hull = NPC.GetHullRadius(hero) or 24
	local ms = Enum.ModifierState
	local phased = (ms.MODIFIER_STATE_NO_UNIT_COLLISION and NPC.HasState(hero, ms.MODIFIER_STATE_NO_UNIT_COLLISION))
		or NPC.HasModifier(hero, "modifier_item_phase_boots_active") or NPC.HasModifier(hero, "modifier_item_spider_legs_active")
		or (fight.has_relic and fight.has_relic(hero, "spectral_prowlers"))
	local function valid(p)
		return plates.breakout_lane(pos, p, near, hull, phased) and plates.breakout_safe(hero, pos, p, hull, t)
	end
	local stall = old and t - old.at >= 0.26 and (pos - old.pos):Length2D() < 24
	if old and not stall and (not gate or old.gate) and (old.dest - pos):Length2D() > 78 and valid(old.dest)
		and (t - old.at < 0.24 or NPC.IsRunning(hero)) then
		set_task("evade")
		shared.kiting_until = t + 0.28
		return true
	end
	run.peel = nil
	if not (gate or crowd or pursued) and (close == 0 or (hp > 0.36 + shift and total < 5)) then return false end
	if run.peel_retry and t < run.peel_retry and t >= run.peel_retry - 0.18 and not (critical and old) then return false end
	run.peel_retry = t + 0.14
	local angle = goal and math.atan(goal.y - pos.y, goal.x - pos.x) or 0
	local gdist = goal and (goal - pos):Length2D() or 0
	local len = math.min(425, math.max(235, gdist > 0 and gdist or 395))
	if gate then
		len = math.min(365, math.max(155, gate.speed * math.min(0.90, gate.left - 0.18)))
	end
	local options = {}
	local prev = old and math.atan(old.dest.y - old.pos.y, old.dest.x - old.pos.x)
	for j = 0, 15 do
		local a = angle + j * math.pi / 8
		local dx, dy = math.cos(a) * len, math.sin(a) * len
		local p = Vector(pos.x + dx, pos.y + dy, pos.z)
		local gap = plates.breakout_lane(pos, p, near, hull, phased)
		if gap then
			local progress = goal and gdist - (p - goal):Length2D() or 0
			local score = gap * 0.68 + progress * (gate and (gdist > 450 and 1.25 or 0.40) or run.survive_boss and 1.85 or retreat and 1.38 or 0.62)
				- 60 * stuck_cost(pos.x, pos.y, p.x, p.y, t)
			if crowd then
				local forward = math.cos(a - angle)
				score = score - math.max(0, forward - 0.64) * 810 - math.max(0, -forward) * 380
			end
			if gate then
				local back = math.max(0, (p - goal):Length2D() - math.max(gdist, math.min(470, gate.speed * gate.left * 0.7)))
				score = score - back * 1.6
			end
			if prev then score = score + math.cos(a - prev) * (stall and -155 or gate and 168 or 95) end
			for _, u in ipairs(units) do
				if u.visible ~= false and not u.decoy then
					local x = u.x + (u.vx or 0) * 0.4 - pos.x
					local y = u.y + (u.vy or 0) * 0.4 - pos.y
					local d2 = (x - dx) ^ 2 + (y - dy) ^ 2
					local radius = u == chaser and 590 or u.big and 540 or 365
					local reach = gate and gate.threats[u]
					if reach then
						local along = math.max(0, math.min(1, (x * dx + y * dy) / (len * len)))
						if along > 0 and (x - dx * along) ^ 2 + (y - dy * along) ^ 2 < (reach + 32) ^ 2 then score = score - 890 end
						if d2 < (reach + 107) ^ 2 then score = score - 760 end
					end
					if crowd then
						local along = math.max(0, math.min(1, (x * dx + y * dy) / (len * len)))
						if along > 0 and (x - dx * along) ^ 2 + (y - dy * along) ^ 2 < 145 ^ 2 then score = score - 355 end
					end
					if d2 < radius * radius then score = score - (1 - d2 / (radius * radius)) * (u == chaser and 1060 or u.big and 510 or 165) end
				end
			end
			options[#options + 1] = {dest = p, score = score}
		end
	end
	table.sort(options, function(a, b) return a.score > b.score end)
	for i = 1, math.min(#options, 8) do
		local p = options[i].dest
		if plates.breakout_safe(hero, pos, p, hull, t) then
			set_task("evade")
			local sent, actual, redirected = order(ORDER.DOTA_UNIT_ORDER_MOVE_TO_POSITION, nil, p)
			if not sent then return false end
			local dest = actual or p
			if not redirected then run.peel = {dest = dest, pos = pos, at = t, until_t = t + 0.71, room = run.encounter, gate = gate ~= nil, box = box_chaser ~= nil} end
			run.flee_lock, run.mv, run.spot, run.swing = nil, nil, nil, nil
			run.last_move = {pos = dest, attack = false, sent_t = t, until_t = t + 0.67}
			shared.kiting_until = t + 0.32
			return true
		end
	end
	return false
end

function spot.caltrops_step(hero, units, pos, t)
	if not NPC.HasModifier(hero, "modifier_hoodwink_scurry_active") or not fight.has_relic(hero, "conifer_caltrops")
		or NPC.HasModifier(hero, "modifier_item_satanic_unholy") or spot.point_hazard(pos.x, pos.y, t) >= 0.5 then
		run.hw_arc = nil
		return
	end
	local prev = run.hw_arc
	if prev and (prev.hero ~= hero or t < prev.last or t - prev.last > 0.8) then prev = nil end
	local speed = math.max(200, NPC.GetMoveSpeed(hero) or 350)
	local travelled = prev and math.min(speed * (t - prev.last) + 30, fight.dist(prev.x, prev.y, pos.x, pos.y)) or 0
	local path = (prev and prev.path or 0) + travelled
	local upcoming = 400 - path % 400
	local pack, nearest, d = {}, nil, math.huge
	for _, u in ipairs(units) do
		if u.npc and u.visible ~= false and not (u.decoy or u.immune or u.attack_only or u.prio_destroy)
			and Entity.IsAlive(u.npc) and (u.hp or 0) > 0 then
			local gap = fight.dist(pos.x, pos.y, u.x, u.y)
			if gap < 1100 then pack[#pack + 1] = u end
			if gap < d then d, nearest = gap, u end
		end
	end
	if not nearest or d > 820 then run.hw_arc = nil return end
	local function score(x, y)
		local dest = Vector(x, y, pos.z)
		if not clear_line(pos, dest) then return end
		local length = fight.dist(pos.x, pos.y, x, y)
		local total = 0
		for i = 1, 4 do
			local f = i == 4 and math.min(1, upcoming / length) or i / 3
			local px, py = pos.x + (x - pos.x) * f, pos.y + (y - pos.y) * f
			if not walkable(px, py, pos.z, pos.x, pos.y, t) or spot.point_hazard(px, py, t) >= 0.5
				or spot.outside_penalty(px, py) > 0 then return end
			local near, count = math.huge, 0
			local delay = math.min(0.65, length * f / speed)
			for _, u in ipairs(pack) do
				local gap = fight.dist(px, py, u.x + (u.vx or 0) * delay, u.y + (u.vy or 0) * delay)
				if gap < math.min(145, d * 0.85) or (gap < 850 and u.name and u.name:find("flamethrower", 1, true)
					and spot.boss_front_dot(u.npc, px, py) > 0.75) then return end
				if gap <= 490 then count = count + 1 end
				near = math.min(near, gap)
			end
			if i == 3 and near > math.max(490, d - 100) then return end
			total = total + (math.min(count, 4) * 0.45 - math.abs(near - 390) / 100 + (count > 0 and 2 or 0)) * (i == 4 and 1.5 or 1)
		end
		return total, dest
	end
	local stuck = prev and t - prev.at >= 0.26 and path - prev.base < 32
	local dir = prev and prev.dir or 1
	local dest
	if prev and not stuck and t - prev.at < 0.72 and fight.dist(pos.x, pos.y, prev.tx, prev.ty) > 70 then
		local _, safe = score(prev.tx, prev.ty)
		if safe then dest = safe end
	end
	if not dest then
		local angle = math.atan(pos.y - nearest.y, pos.x - nearest.x)
		local best
		for _, turn in ipairs({dir, -dir, dir * 0.55, -dir * 0.55, dir * 1.35, -dir * 1.35}) do
			local a = angle + turn * (d > 510 and 0.4 or 0.7)
			local x, y = nearest.x + 410 * math.cos(a), nearest.y + 410 * math.sin(a)
			local sc, p = score(x, y)
			if sc and (not stuck or fight.dist(x, y, prev.tx, prev.ty) > 115) then
				sc = sc + (turn * dir > 0 and 2 or 0)
				if not best or sc > best then best, dest = sc, p end
			end
		end
		if not dest then
			for i = 0, 9 do
				local a = angle + i * math.pi / 5
				local x, y = pos.x + 210 * math.cos(a), pos.y + 210 * math.sin(a)
				local sc, p = score(x, y)
				if sc and (not stuck or fight.dist(x, y, prev.tx, prev.ty) > 115) and (not best or sc > best) then best, dest = sc, p end
			end
		end
		if not dest then run.hw_arc = nil return end
		local cross = (pos.x - nearest.x) * (dest.y - nearest.y) - (pos.y - nearest.y) * (dest.x - nearest.x)
		prev = {hero = hero, at = t, base = path, tx = dest.x, ty = dest.y, dir = cross >= 0 and 1 or -1}
		run.hw_arc = prev
	end
	prev.x, prev.y, prev.last, prev.path = pos.x, pos.y, t, path
	return dest
end
