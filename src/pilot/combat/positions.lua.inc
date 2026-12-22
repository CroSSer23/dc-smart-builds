local function unit_depth(u, d, rm)
	return (d < rm and u.threat * (rm - d) / 100 or 0) + (d < 900 and u.threat * 0.08 * (900 - d) / 900 or 0)
end

local function spot_cost(x, y, units, margin, focus, range, want)
	local c = spot.point_hazard(x, y) + spot.outside_penalty(x, y)
	local zone = run.guard_zone
	if zone then
		c = c + math.min(10, math.max(0, fight.dist(x, y, zone.x, zone.y) - zone.r + 80) / 55)
	end
	local stand = run.standoff
	local m = margin or 0
	for i = 1, #units do
		local u = units[i]
		if not (u.prio_destroy or u.decoy) then
			local d = math.sqrt((x - u.x) ^ 2 + (y - u.y) ^ 2)
			if u.caster_boss then
				local aura, body = u.reach or 0, (u.hull or 48) + 95
				if aura > 0 and d < aura + 25 then c = c + 2.8 * (aura + 25 - d) / 100 end
				if d < body then c = c + 5.5 * (1 - d / body) end
			else
				local rm = u.reach + m
				local pen, near = unit_depth(u, d, rm), d
				local body = (u.hull or 48) + 120
				if u.big and u.threat >= 2 and d < body then pen = pen + 6.5 * (1 - d / body) end
				local sx, sy = (u.vx or 0) * 0.45, (u.vy or 0) * 0.45
				if sx ~= 0 or sy ~= 0 then
					local k = math.min(1, 450 / math.sqrt(sx * sx + sy * sy))
					local fd = math.sqrt((x - u.x - sx * k) ^ 2 + (y - u.y - sy * k) ^ 2)
					pen, near = math.max(pen, unit_depth(u, fd, rm) * 0.85), math.min(d, fd)
				end
				c = c + pen
				if stand and not u.ranged and near > rm + 140 then
					c = c - u.threat * 0.05 * math.min(1.6, (near - rm - 140) / 420)
				end
			end
		end
	end
	if focus then
		local gap = fight.dist(x, y, focus.x, focus.y) - range
		if gap > 0 then c = c + want * gap / 150 end
	end
	local t = now()
	local field, arena = fight.aw_field, fight.lc_arena
	if field and t < field.until_t and c < 0.35 and fight.dist(x, y, field.x, field.y) <= (field.r or 325) - 10 then c = c - 0.55 end
	if arena and t < (arena.until_t or 0) and c < 1.8 and fight.dist(x, y, arena.x, arena.y) <= math.max(120, (arena.r or 450) - 40) then
		c = c - 0.75
	end
	return c
end

local CELL = 128
local function cell_key(x, y) return math.floor(x / CELL) * 65536 + math.floor(y / CELL) end
local function known_ground(x, y)
	local g = run.ground
	return g ~= nil and g[cell_key(x, y)] == true
end
local function mark_ground(hero)
	local g = run.ground
	if not g then g = {} run.ground = g end
	local p = Entity.GetAbsOrigin(hero)
	g[cell_key(p.x, p.y)] = true
	local nearby = fight.enemies(hero, p, 2000)
	local sample, farthest = {}, nil
	for _, u in ipairs(nearby) do
		if u.npc and Entities.Contains(u.npc) then
			g[cell_key(u.x, u.y)] = true
			local d2 = (u.x - p.x) ^ 2 + (u.y - p.y) ^ 2
			if math.abs((u.z or p.z) - p.z) <= 290 and (#sample < 20 or d2 < sample[farthest].d2) then
				local i = #sample < 20 and #sample + 1 or farthest
				sample[i] = {npc = u.npc, name = u.name, x = u.x, y = u.y, vx = u.vx, vy = u.vy,
					hero = u.hero, big = u.big, hp = u.hp, hull = u.hull, d2 = d2}
				if #sample == 20 then
					farthest = 1
					for j = 2, #sample do
						if sample[j].d2 > sample[farthest].d2 then farthest = j end
					end
				end
			end
		end
	end
	run.route_grid = nil
	if #sample == 0 or run.in_airlock then return end
	size_up(sample, hero)
	local grid = {}
	local function paint(x, y, radius, weight)
		local cx, cy = math.floor(x / CELL), math.floor(y / CELL)
		local n = math.ceil(radius / CELL)
		for i = cx - n, cx + n do
			local dx = (i + 0.5) * CELL - x
			for j = cy - n, cy + n do
				local dy = (j + 0.5) * CELL - y
				local f = 1 - (dx * dx + dy * dy) / (radius * radius)
				if f > 0 then
					local k = i * 65536 + j
					if weight > 0 then
						grid[k] = math.min(1, (grid[k] or 0) + f * weight)
					elseif grid[k] then
						grid[k] = grid[k] * (1 + f * weight)
					end
				end
			end
		end
	end
	for _, u in ipairs(sample) do
		local vx, vy = u.vx or 0, u.vy or 0
		local lead = math.min(0.38, 240 / math.max(1, math.sqrt(vx * vx + vy * vy)))
		local r = math.max(260, math.min(960, u.reach + 135))
		local w = math.min(0.85, 0.19 + 0.14 * u.threat)
		paint(u.x, u.y, r, w * 0.55)
		paint(u.x + vx * lead, u.y + vy * lead, r, w * 0.45)
	end
	if not fight.brawl then
		local team = Entity.GetTeamNum(hero)
		for _, ally in ipairs(fight.heroes()) do
			if ally ~= hero and Entities.Contains(ally) and Entity.IsAlive(ally) and Entity.GetTeamNum(ally) == team
				and not NPC.IsIllusion(ally) then
				local q = Entity.GetAbsOrigin(ally)
				if (q - p):Length2D() < 2100 then paint(q.x, q.y, 580, -0.18) end
			end
		end
	end
	run.route_grid, run.route_until = grid, now() + 0.75
end

function run.route_risk(x, y)
	return run.route_grid and run.route_grid[cell_key(x, y)] or 0
end

local function learned_wall(x, y, now_t)
	local walls = run.walls
	if not walls then return false end
	local t = now_t or now()
	for _, w in ipairs(walls) do
		local dx, dy = w.x - x, w.y - y
		if dx * dx + dy * dy < 4900 and t < w.until_t then return true end
	end
	return false
end

local function blocked(x, y, z, now_t)
	return not plates.grid_ok(x, y, z) or learned_wall(x, y, now_t)
end

local function lane_cost(hx, hy, z, angle, units, pushing, dx_in, dy_in, now_t)
	local dx = dx_in or math.cos(angle)
	local dy = dy_in or math.sin(angle)
	local c = 0
	for d = 64, 900, 64 do
		if blocked(hx + dx * d, hy + dy * d, z, now_t) then
			c = c + (d < 300 and 8 or d < 550 and 4 or 2)
			break
		end
	end
	if not known_ground(hx + dx * 250, hy + dy * 250) then
		c = c + (pushing and 0.25 or 2)
	end
	if not known_ground(hx + dx * 500, hy + dy * 500) then
		c = c + (pushing and 0.15 or 1)
	end
	local ax, ay = hx + dx * 500, hy + dy * 500
	local bx, by = hx + dx * 900, hy + dy * 900
	for i = 1, #units do
		local u = units[i]
		local adx, ady = ax - u.x, ay - u.y
		if adx * adx + ady * ady < 122500 then c = c + u.threat end
		local bdx, bdy = bx - u.x, by - u.y
		if bdx * bdx + bdy * bdy < 160000 then c = c + u.threat * 0.5 end
	end
	return c
end

local OPEN_DIRS = {}
for i = 0, 7 do OPEN_DIRS[#OPEN_DIRS + 1] = {math.cos(i * math.pi / 4), math.sin(i * math.pi / 4)} end
local function closed_cost(x, y, z, pushing, now_t)
	local c = 0
	local u_near = pushing and 0.05 or 0.3
	local u_far = pushing and 0.02 or 0.1
	for _, d in ipairs(OPEN_DIRS) do
		local ax, ay, bx, by = x + d[1] * 350, y + d[2] * 350, x + d[1] * 700, y + d[2] * 700
		if blocked(ax, ay, z, now_t) then c = c + 0.6
		elseif not known_ground(ax, ay) then c = c + u_near
		elseif blocked(bx, by, z, now_t) then c = c + 0.25
		elseif not known_ground(bx, by) then c = c + u_far end
	end
	return c
end

local function hug_cost(x, y, z, now_t)
	local c = 0
	for _, d in ipairs(OPEN_DIRS) do
		if blocked(x + d[1] * 160, y + d[2] * 160, z, now_t) then c = c + 0.55
		elseif blocked(x + d[1] * 300, y + d[2] * 300, z, now_t) then c = c + 0.2 end
	end
	return c
end

local function near_wall(x, y, fx, fy, now_t)
	local walls = run.walls
	if not walls then return false end
	local t = now_t or now()
	local sx, sy = x - fx, y - fy
	local len2 = math.max(1, sx * sx + sy * sy)
	for _, w in ipairs(walls) do
		if t < w.until_t then
			local k = math.max(0, math.min(1, ((w.x - fx) * sx + (w.y - fy) * sy) / len2))
			local ddx, ddy = (fx + sx * k) - w.x, (fy + sy * k) - w.y
			if k > 0 and ddx * ddx + ddy * ddy < 5184 then return true end
		end
	end
	return false
end

local function walkable(x, y, z, fx, fy, now_t)
	local ddx, ddy = x - fx, y - fy
	local d = math.sqrt(ddx * ddx + ddy * ddy)
	local steps = math.max(1, math.ceil(d / 40))
	local inv = 1 / steps
	for i = 1, steps do
		local k = i * inv
		local px, py = fx + ddx * k, fy + ddy * k
		if not plates.traversable_xyz(px, py, z, 62) then return false end
	end
	return not near_wall(x, y, fx, fy, now_t)
end

local AOE_ATTACK_BUFFS = {"flak", "magnetic_field", "overwhelming_odds", "gladiators_unite"}
local function attack_buff_up(hero)
	local t = now()
	if run.buff_check and t < run.buff_check.until_t then return run.buff_check.up end
	local up = false
	for _, m in ipairs(NPC.GetModifiers(hero) or {}) do
		local name = Modifier.GetName(m) or ""
		for _, part in ipairs(AOE_ATTACK_BUFFS) do
			if name:find(part, 1, true) then up = true break end
		end
		if up then break end
	end
	run.buff_check = {up = up, until_t = t + 0.25}
	return up
end

local function attack_interval(hero)
	local v = NPC.GetSecondsPerAttack(hero, false)
	if v > 0.2 then return v end
	local aps = NPC.GetAttacksPerSecond(hero, false)
	if aps > 0 then return 1 / aps end
	return 1.6
end

local function attack_point(hero)
	local v = NPC.GetAttackAnimPoint(hero)
	if v > 0 and v < 1.5 then return v end
	return 0.35
end

local function face_time(hero, target)
	local v = NPC.GetTimeToFace(hero, target)
	if v >= 0 and v < 2 then return v end
	return 0.15
end

local PILOT

function ext.elite_finish(hero, units, pos, range)
	local best, rank, dmg
	local st = Enum.ModifierState
	for _, u in ipairs(units) do
		local n = u.npc
		if u.prio_destroy and not u.decoy and u.visible ~= false and (u.hp or 0) > 0 then return end
		if n and u.elite ~= false and u.visible ~= false and not (u.decoy or u.attack_only)
			and (pos.x - u.x) ^ 2 + (pos.y - u.y) ^ 2 <= math.max(0, range + (u.hull or 24) - 16) ^ 2
			and Entity.IsEntity(n) and Entity.IsAlive(n) and not Entity.IsDormant(n)
			and (u.elite or NPC.HasModifier(n, "modifier_dark_carnival_elite")) then
			dmg = dmg or math.max(1, (NPC.GetMinDamage(hero) or 0) + (NPC.GetBonusDamage(hero) or 0))
			local hp = Entity.GetHealth(n)
			local frac = hp / math.max(1, u.max_hp or Entity.GetMaxHealth(n))
			if hp > 0 and (hp <= dmg * 1.6 or (frac <= 0.16 and hp <= dmg * 4))
				and not NPC.HasState(n, st.MODIFIER_STATE_INVULNERABLE)
				and not (st.MODIFIER_STATE_ATTACK_IMMUNE and NPC.HasState(n, st.MODIFIER_STATE_ATTACK_IMMUNE))
				and not NPC.HasState(n, st.MODIFIER_STATE_OUT_OF_GAME)
				and clear_line(pos, Vector(u.x, u.y, u.z or pos.z)) then
				local cost = hp / dmg + frac + face_time(hero, n)
				if not rank or cost < rank then best, rank = u, cost end
			end
		end
	end
	return best
end

function spot.can_interrupt_drain(hero, src, t)
	local name = NPC.GetUnitName(src)
	if name ~= "npc_dota_pugna_automaton" and name ~= "npc_dota_dark_carnival_pugna_automaton" then return false end
	if not run.on or not ui.fight:Get() or run.in_airlock or run.survive_boss or run.minigame
		or not (wants("DefeatBoss") or run.encounter == "combat_4_pugna_automaton")
		or t < (run.manual_until or 0) or PILOT.yielding(t) or hp_frac(hero) < 0.55
		or NPC.IsStunned(hero) or fight.busy(hero) or Entity.IsSameTeam(hero, src)
		or Entity.IsDormant(src) or (NPC.IsVisible and not NPC.IsVisible(src))
		or not spot.boss_live_state(src, name, t).life_drain then return false end
	local p, q = Entity.GetAbsOrigin(hero), Entity.GetAbsOrigin(src)
	return (p and q and fight.can_strike(hero, {npc = src, name = name, x = q.x, y = q.y}, 0) and clear_line(p, q)) == true
end
__require("assets.dc_hazard").can_interrupt_drain = spot.can_interrupt_drain

function spot.drain_target(hero, units, t)
	for _, u in ipairs(units) do
		if u.boss_state and u.boss_state.life_drain and fight.can_strike(hero, u, 0.12)
			and spot.can_interrupt_drain(hero, u.npc, t) then return u end
	end
end

local function target_in_range(hero, units, hx, hy, range, z, no_box, shot_time)
	if not PILOT.loaded(hero) then return end
	local t = now()
	local tm = PILOT.team(hero, hx, hy, t)
	local preferred = not fight.brawl and #tm.list > 0 and TEAM.priority_target(units, shot_time)
	local spear = fight.spear_focus(hero, t)
	local spear_prio = spear and not fight.brawl and TEAM.priority_target(units, shot_time)
	local spear_dmg = spear and math.max(1, (NPC.GetMinDamage(hero) or 0) + (NPC.GetBonusDamage(hero) or 0))
	local ranged = NPC.IsRanged(hero)
	local origin = z and Vector(hx, hy, z) or nil
	local boss_on, has_real = wants("DefeatBoss"), false
	for _, u in ipairs(units) do
		if not u.decoy and PILOT.visible(u) then
			has_real = true
			if u.big and spot.is_boss_unit(u.name, u.npc) then boss_on = true break end
		end
	end
	if not boss_on and not fight.brawl and (NPC.GetUnitName(hero) or ""):find("sniper", 1, true) then
		local flak = fight.sniper_flak_target(hero, units, hx, hy, range, 0.25)
		if flak then return flak end
	end
	local box_ok, box = false, nil
	if has_real and not fight.brawl and not no_box and not run.survive_boss then
		for _, u in ipairs(units) do
			if u.decoy and (u.name or ""):find("summon_box", 1, true) and (not box or (run.coffin_tgt and u.npc == run.coffin_tgt.npc)) then box = u end
		end
		if box then
			local hpf = Entity.GetHealth(hero) / math.max(1, Entity.GetMaxHealth(hero))
			local clowns, close = 0, false
			for _, u in ipairs(units) do
				if (u.name or ""):find("box_clown", 1, true) then clowns = clowns + 1 end
				if not u.decoy and not u.ranged and fight.dist(hx, hy, u.x, u.y) < (u.reach or 150) + 95 then close = true end
			end
			box_ok = not close and hpf >= 0.45 and not PILOT.yielding(t)
				and t >= (run.boss_block_until or 0) and not spot.is_bad_target(box.npc, t)
				and PILOT.coffin_ok(hero, hx, hy, box, units, t)
			run.jl("j_box", 2, string.format("hp %.0f d %.0f clowns %d me %.2f ok %s", box.hp or 0, fight.dist(hx, hy, box.x, box.y), clowns, hpf, tostring(box_ok)))
		end
	end
	local cone = run.cleave and fight.tide_cone(hero, attack_point(hero))
	local best, best_score
	for _, u in ipairs(units) do
		local dx, dy = hx - u.x, hy - u.y
		local lim = range + (u.hull or 24)
		local d2 = dx * dx + dy * dy
		if d2 <= lim * lim and not (has_real and u.decoy and not (box_ok and u == box)) and PILOT.visible(u) then
			local d = math.sqrt(d2)
			local dps, reach, support = PILOT.pressure(tm, u, d, t)
			local score = PILOT.rank(tm, u, d, dps, reach, support, t, boss_on)
			if preferred == u then score = score + 0.18 end
			if shot_time and #units > 1 and TEAM.covered(u, shot_time) and TEAM.target_score(u) < 550 then score = score - 0.5 end
			if run.snap_physical and run.snap_target == u.npc and not u.decoy and run.last_shot and t - run.last_shot >= 0 and t - run.last_shot < 0.85 then score = score + 0.9 end
			if cone and u.prio_destroy then
				score = score + 1000
			elseif cone and score >= 0 and not run.guard_zone and not (preferred and preferred.prio_destroy) then
				score = score + fight.cleave_score(cone, units, u, hx, hy) * 0.375
			end
			if spear == u.npc and not (u.decoy or u.prio_destroy or run.guard_zone) and (not spear_prio or spear_prio.npc == u.npc)
				and ((u.hp or 0) >= spear_dmg * 2 or u.big or u.hero) then score = math.min(score + 1.25 * 0.375, math.floor(score) + 0.999) end
			if box_ok and u == box then score = 1e9 end
			if u.name == "npc_dota_creature_bonus_chicken" and ui.chicken and ui.chicken:Get() and not (fight.brawl or boss_on or run.survive_boss)
				and Entity.GetHealth(hero) >= 0.55 * Entity.GetMaxHealth(hero) then score = 1e8 end
			if not best or score > best_score then
				local los = not origin or d <= 185 or clear_line(origin, Vector(u.x, u.y, u.z or z))
				if not los then score = score * 0.65 end
				if (ranged or los) and (not best or score > best_score) then best, best_score = u, score end
			end
		end
	end
	return best
end


function spot.largo_position(hero, units, pos, goal, anchor, t, hp, defending)
	local hx, hy, z = pos.x, pos.y, pos.z
	local team = fight.largo_support(hero, t)
	local link = not (goal or defending) and team.link or nil
	local lead = fight.nearest(hx, hy, units) or link
	if not lead or (#units == 0 and (not link or link.d <= 525)) then return false end
	local watch = run.largo_walk
	if not watch or watch.defending ~= defending or watch.hero ~= hero or t < watch.last or t - watch.last > 0.85 or watch.stage ~= run.encounter then
		watch = {hero = hero, last = t, stage = run.encounter, bad = {}, defending = defending}
		run.largo_walk = watch
	end
	watch.last = t
	local function safe(x, y)
		return (not spot.active or spot.point_inside(x, y, 35)) and spot.point_hazard(x, y, t) < 0.8
	end
	local danger = not safe(hx, hy)
	if not danger and t < (watch.retry or 0) then return not defending end
	local dest = watch.dest
	if dest then
		local left = fight.dist(hx, hy, dest.x, dest.y)
		if left < 56 or not safe(dest.x, dest.y) or not run.last_move or run.last_move.sent_t ~= watch.sent then
			watch.dest = nil
		elseif left < watch.left - 30 then
			watch.left, watch.progress = left, t
		elseif t - watch.progress >= 0.44 then
			watch.bad[#watch.bad + 1] = {a = math.atan(dest.y - hy, dest.x - hx), stop = t + 1.45}
			watch.dest, run.last_move = nil, nil
		end
	end
	if not danger and watch.dest and t - watch.sent < 0.44 and not team.urgent then return true end
	for i = #watch.bad, 1, -1 do if t >= watch.bad[i].stop then table.remove(watch.bad, i) end end
	local function score(x, y)
		local risk = spot.point_hazard(x, y, t)
		if risk >= 0.8 then return math.huge end
		local cost = risk * 1400
		local closest = 1500
		for _, u in ipairs(units) do
			local d = fight.dist(x, y, u.x + (u.vx or 0) * 0.22, u.y + (u.vy or 0) * 0.22)
			closest = math.min(closest, d)
			local gap = (u.ranged and 235 or math.max(300, math.min(480, (u.reach or 150) + 135))) + (hp < 0.5 and 90 or 0)
			if u.name == "npc_dota_lich_automaton" then gap = hp < 0.5 and 570 or 485 end
			cost = cost + math.max(0, gap - d) * 1.6
		end
		if hp >= 0.5 then cost = cost + math.max(0, closest - 510) * 0.75 end
		local cover = math.huge
		for _, a in ipairs(team.allies) do
			local critical = a.hp < 0.65 or a.falling
			local d = fight.dist(x, y, a.x, a.y)
			if a.hp >= 0.6 then cover = math.min(cover, d) end
			local weight = defending and 0.25 or (critical and 3.2 or (a.hp < 0.76 and 1.65 or 0.24))
			cost = cost + math.max(0, d - team.radius + 110) * weight
			if not defending and critical and a.inside and d > team.radius then cost = cost + 600 end
		end
		if link then
			local gap = fight.dist(x, y, link.x, link.y)
			local weight = (hp < 0.5 or team.urgent) and 0.45 or 1.35
			cost = cost + weight * (math.max(0, gap - 475) + math.max(0, gap - 600) * 0.55 + math.max(0, gap - 940))
		end
		if cover < math.huge then cost = cost + math.max(0, cover - 325) * (hp < 0.6 and 0.65 or 0.28) end
		if goal then cost = cost + fight.dist(x, y, goal.x, goal.y) * (hp < 0.5 and 0.35 or 1.55) end
		if anchor then cost = cost + math.max(0, fight.dist(x, y, anchor.x, anchor.y) - 320) * 1.4 end
		return cost
	end
	local here = score(hx, hy)
	local best, at = here - (team.urgent and 25 or 54), nil
	local step = hp < 0.5 and 270 or 215
	local angle = math.atan(lead.y - hy, lead.x - hx)
	for i = 0, 11 do
		local a = angle + i * math.pi / 6
		local dx, dy = math.cos(a), math.sin(a)
		local blocked = false
		for _, b in ipairs(watch.bad) do if math.cos(a - b.a) > 0.70 then blocked = true break end end
		if not blocked then
			local x, y = hx + step * dx, hy + step * dy
			local cost = score(x, y)
			for _, u in ipairs(units) do
				local rx, ry = u.x - hx, u.y - hy
				local along = dx * rx + dy * ry
				if along > 0 and along < step and math.abs(rx * dy - ry * dx) < (u.hull or 24) + 30 then
					cost = cost + 540
					break
				end
			end
			if cost < best and (not spot.active or spot.point_inside(x, y, 35))
				and walkable(x, y, z, hx, hy, t) and clear_line(pos, Vector(x, y, z))
				and (danger or safe((hx + x) * 0.5, (hy + y) * 0.5)) then
				best, at = cost, Vector(x, y, z)
			end
		end
	end
	if watch.dest and not danger then
		local old = score(watch.dest.x, watch.dest.y)
		if old <= best + 65 or (at and (watch.dest - at):Length2D() < 100) then return true end
	end
	if at then
		set_task(goal and "to_exit" or "kite")
		move_to(at, false)
		local sent = run.last_move
		if sent and sent.pos and sent.sent_t and math.abs(sent.sent_t - t) < 0.04 then
			watch.dest, watch.sent, watch.progress = sent.pos, sent.sent_t, t
			watch.left = (sent.pos - pos):Length2D()
		else
			watch.dest, watch.retry = nil, t + 0.15
			if defending then return false end
		end
	elseif defending then return false
	else
		set_task("fight")
	end
	return true
end
