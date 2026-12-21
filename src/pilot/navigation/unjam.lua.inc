function plates.combat_move_active(hero, last, dest, t)
	if not (last and last.pos and last.attack == false and t < (last.until_t or 0)
		and (last.pos - dest):Length2D() < 60) then return false end
	if not ext.same_walk(last) then return false end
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
		run.last_move, run.walk_direct, run.walk_detour, run.path, run.nav_stick = nil, nil, nil, nil, nil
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
	local issued, _, redirected = order(ORDER.DOTA_UNIT_ORDER_MOVE_TO_POSITION, nil, best)
	if issued ~= true or redirected then return issued ~= false end
	run.exit_side = {dest = best, pos = pos, room = run.encounter, side = side, at = t}
	run.last_move = {pos = best, attack = false, until_t = t + 0.38}
	run.spot, run.mv, run.walk_direct, run.walk_detour = nil, nil, nil, nil
	set_task("to_exit", "pack")
	return true
end

function plates.bex_exit_cover(hero, units, goal, t, slack, hp)
	if not run._is_bex or not fight.bex_cover or slack < 0.88 or hp < 0.33 or t < (run.next_order or 0)
		or shared.dc_dodger_pending or spot.active or shared.dc_spotlight_active or t < (shared.dodge_until or 0)
		or hero_restricted(hero) or fight.busy(hero) or fight.bex_mass_active(hero)
		or (run.bex_cover_at and t >= run.bex_cover_at and t - run.bex_cover_at < 0.92) then return false end
	local p = Entity.GetAbsOrigin(hero)
	if shared.danger_at and (shared.danger_at(p.x, p.y) or 0) > 0.25 then return false end
	local ctx = fight.context(hero, units, nil, "dc_selfplay", ext.enabled())
	ctx.caster, ctx.no_dash, ctx.kiting, ctx.exit_rush = true, true, true, true
	ctx.max_cast_point, ctx.danger_fn = 0.36, shared.danger_at
	local state, cp = fight.bex_cover(hero, ctx, goal)
	if state ~= "cast" then return false end
	ext.pt_on_cast(hero, cp or 0)
	run.bex_cover_at, run.next_order, run.last_move = t, t + (cp or 0.30) + 0.085, nil
	return true
end

function plates.arc_cover(hero, units, t, slack, hp, boxed, step)
	if not (NPC.GetUnitName(hero) or ""):find("arc_warden", 1, true) or slack < 1.25 or hp < 0.24 or run.swing
		or t < (run.next_order or 0) or shared.dc_dodger_pending or spot.active or shared.dc_spotlight_active
		or t < (shared.dodge_until or 0) or hero_restricted(hero) or fight.busy(hero)
		or NPC.IsStunned(hero) or NPC.IsChannellingAbility(hero) then return false end
	local ctx = fight.context(hero, units, nil, "dc_selfplay", ext.enabled())
	ctx.kiting, ctx.trapped, ctx.exit_rush = true, boxed, not (boxed or step)
	ctx.max_cast_point, ctx.danger_fn = 0.36, shared.danger_at
	local cast, cp
	if boxed then cast, cp = fight.aw_overlap(hero, ctx, PILOT.spell_ok) end
	if not cast then cast, cp = fight.aw_peel(hero, ctx, PILOT.spell_ok) end
	if not cast then return false end
	ext.pt_on_cast(hero, cp or 0)
	run.next_order, run.last_move = t + (cp or 0) + 0.10, nil
	return true
end

function plates.sb_exit_cover(hero, pos, goal, t)
	if fight.spell_silenced(hero) then return false end
	if shared.dc_dodger_pending or shared.dc_spotlight_active or hero_restricted(hero)
		or fight.busy(hero) or t < (run.next_order or 0) or (run.sb_check and t >= run.sb_check and t - run.sb_check < 0.14)
		or (run.sb_exit_cast and t < run.sb_exit_cast and t >= run.sb_exit_cast - 0.5) then return false end
	run.sb_check = t
	local units = fight.enemies(hero, pos, 2380)
	local ctx = fight.context(hero, units, nil, "dc_selfplay", ext.enabled())
	ctx.danger_fn, ctx.exit_rush, ctx.kiting, ctx.max_cast_point = shared.danger_at, true, true, 0.15
	local function route(x, y)
		local p = Vector(x, y, pos.z)
		return clear_line(pos, p) and plates.clear_line_wide(pos, p, 20)
	end
	local cast, cp = fight.sb_exit(hero, ctx, goal, PILOT.spell_ok, route)
	if not cast then return false end
	ext.pt_on_cast(hero, cp or 0)
	run.sb_exit_cast = t + (cp or 0) + 0.13
	run.next_order, run.last_move, run.path = run.sb_exit_cast, nil, nil
	return true
end

function plates.axe_exit_cover(hero, goal, t, slack, hp, units)
	if not run._is_axe or not ui.fight:Get() or not goal or hp >= 0.76 or fight.brawl
		or run.in_airlock or run.minigame or run.guard_zone or run.dialog or run.interaction or run.swing
		or spot.active or shared.dc_spotlight_active or shared.dc_dodger_pending
		or hero_restricted(hero) or NPC.IsStunned(hero) or fight.spell_silenced(hero)
		or t < (shared.dodge_until or 0) then return false end
	if run.axe_exit_until and t < run.axe_exit_until and t >= run.axe_exit_until - 0.8 then return true end
	if t < (run.next_order or 0) or fight.busy(hero) or NPC.IsChannellingAbility(hero) then return false end
	local pos = Entity.GetAbsOrigin(hero)
	if (goal - pos):Length2D() < 245 then return false end
	units = units or fight.enemies(hero, pos, 1100)
	local ctx = fight.context(hero, units, nil, "dc_selfplay", ext.enabled())
	ctx.exit_rush, ctx.kiting, ctx.max_cast_point, ctx.danger_fn = true, true, 0.36, shared.danger_at
	local sent, cp = fight.axe_escape(hero, ctx, goal, slack, PILOT.spell_ok)
	if not sent then return false end
	ext.pt_on_cast(hero, cp or 0)
	local delay = (cp or 0) + 0.085
	if fight.last_cast_nm == "axe_culling_blade_dc" then delay = math.max(delay, 0.33) end
	run.axe_exit_until, run.next_order, run.last_move = t + delay, t + delay, nil
	return true
end

function plates.techies_depart(hero, goal, t, roshan)
	local ms = Enum.ModifierState
	if not run._is_techies or not ui.fight:Get() or not goal or not Entity.IsAlive(hero)
		or run.in_airlock or run.minigame or run.guard_zone or run.dialog or run.interaction or fight.brawl
		or shared.dc_dodger_pending or shared.dc_spotlight_active or spot.active or t < (shared.dodge_until or 0)
		or t < (run.manual_until or 0) or t < (run.hazard_hold or 0) or t < (run.next_order or 0)
		or hero_restricted(hero) or fight.spell_silenced(hero) or fight.busy(hero)
		or NPC.HasState(hero, ms.MODIFIER_STATE_ROOTED)
		or (ms.MODIFIER_STATE_TETHERED and NPC.HasState(hero, ms.MODIFIER_STATE_TETHERED)) then return false end
	local function safe(pos, dest, eta, prep)
		if roshan and ((pos - roshan):Length2D() < 950 or (dest - roshan):Length2D() < 900
			or ((pos + dest) * 0.5 - roshan):Length2D() < 800) then return false end
		if shared.danger_at and (shared.danger_at(pos.x, pos.y) or 0) > 0.05 then return false end
		return plates.cm_exit_guard(hero, pos, prep) and plates.cm_exit_safe(hero, pos, dest, eta)
			and spot.landing_safe(hero, dest.x, dest.y, eta, false)
	end
	local eta, _, cp = fight.techies_depart(hero, goal, t, "dc_selfplay", PILOT.spell_ok, safe)
	if not eta then return false end
	run.next_order, run.last_move, run.swing = t + 0.12, nil, nil
	run.walk_direct, run.walk_detour, run.path, run.nav_stick = nil, nil, nil, nil
	ext.pt_on_cast(hero, cp)
	return true
end

function plates.cm_exit_guard(hero, p, delay)
	local dd = run._dodger
	return not (shared.dc_dodger_native_active and dd and dd.cm_exit_path) or dd.cm_exit_path(hero, p, nil, delay)
end

function plates.cm_exit_safe(hero, p, dest, delay)
	if not plates.clear_line_wide(p, dest, math.max(18, (NPC.GetHullRadius(hero) or 24) - 2))
		or not GridNav.IsTraversable(dest) then return false end
	if World and World.GetGroundZ then
		local z = World.GetGroundZ(dest.x, dest.y)
		if z and math.abs(z - p.z) > 64 then return false end
	end
	if shared.danger_at and (shared.danger_at(dest.x, dest.y) or 0) > 0.05 then return false end
	local dd = run._dodger
	return not (shared.dc_dodger_native_active and dd and dd.cm_exit_path) or dd.cm_exit_path(hero, p, dest, delay)
end

function plates.cm_depart(hero, goal, t, distance, slack, rush, cross, roshan, units, wait_gate)
	local ms = Enum.ModifierState
	if not (run._is_cm and ui.fight:Get() and goal and Entity.IsAlive(hero)) or run.in_airlock
		or run.minigame or run.guard_zone or run.dialog or run.interaction or fight.brawl
		or shared.dc_dodger_pending or shared.dc_spotlight_active or spot.active or t < (shared.dodge_until or 0) then return false end
	local state = run.cm_depart
	if not state or state.room ~= run.encounter or state.hero ~= hero or t < state.last or t - state.last > 3 then
		state = {room = run.encounter, hero = hero}
		run.cm_depart = state
	end
	state.last = t
	if t < (state.hold or 0) then return true end
	if distance < 85 or t < (run.next_order or 0) or t < (state.probe or 0)
		or hero_restricted(hero) or fight.spell_silenced(hero) or fight.busy(hero)
		or NPC.HasState(hero, ms.MODIFIER_STATE_ROOTED)
		or (ms.MODIFIER_STATE_TETHERED and NPC.HasState(hero, ms.MODIFIER_STATE_TETHERED)) then return false end
	state.probe = t + 0.12
	local cfg = {state = state, tag = TAG, hp = hp_frac(hero), units = units, distance = distance,
		wait_gate = wait_gate, rush = rush, cross = cross, roshan = roshan, slack = slack,
		danger = shared.danger_at, guard = plates.cm_exit_guard}
	local used, delay, why = fight.cm_exit_run(hero, goal, cfg, PILOT.spell_ok, plates.cm_exit_safe)
	if not used then return false end
	state.hold = t + delay + 0.055
	run.next_order, run.next_think, run.last_move, run.swing = state.hold, state.hold, nil, nil
	run.walk_direct, run.walk_detour, run.path, run.spot = nil, nil, nil, nil
	ext.pt_on_cast(hero, delay)
	log("cm_depart", why, string.format("d=%.0f", distance))
	return true
end

function plates.grapple_exit(hero, pos, goal, t, rosh)
	if not goal or run.in_airlock or run.minigame or run.dialog or run.interaction or spot.active
		or shared.dc_dodger_pending or shared.dc_spotlight_active or t < (shared.dodge_until or 0)
		or t < (run.hazard_hold or 0) or (run.grapple_next and t < run.grapple_next and t > run.grapple_next - 1.6)
		or (goal - pos):Length2D() < 300 or hero_restricted(hero) then return false end
	local harp = ui.items:Get() and NPC.GetItem(hero, "item_harpoon", false)
	if harp and not PILOT.brain_item_ok(harp) then harp = nil end
	local claw
	if ui.fight:Get() and (NPC.GetUnitName(hero) or ""):find("hero_kez", 1, true) then
		claw = NPC.GetAbility(hero, "kez_grappling_claw") or NPC.GetAbility(hero, "kez_grappling_claw_dc")
		if claw and not PILOT.spell_ok(claw) then claw = nil end
	end
	if not (harp or claw) then return false end
	run.grapple_next = t + 0.23
	local b = __require("assets.dc_dodger").grapple_exit(hero, pos, goal, t, rosh, harp or nil, claw, TAG)
	if not b then return false end
	run.grapple_next = t + math.max(1.05, b.eta + 0.32)
	run.path, run.nav_stick, run.last_move, run.walk_direct, run.exit_push = nil, nil, nil, nil, nil
	run.next_order = t
	log("grapple_exit", Ability.GetName(b.ab), string.format("%.2f", b.gain))
	return true
end

function plates.exit_bend(owner, pos, goal, t)
	if not owner or run.in_airlock or fight.brawl or spot.active or shared.dc_spotlight_active
		or (run.encounter or ""):find("^bonus_") or not ui.ported_extra:Get() then return end
	if (goal - pos):Length2D() < 420 then owner.bend = nil return end
	local r = owner.bend
	local stale = r and (r.room ~= run.encounter or r.stage ~= run.stage_start_at or r.exit ~= run.backstage_since
		or r.walls ~= run.wall_version or t < r.seen or t - r.seen > 0.75
		or r.seen < (shared.dodge_until or 0) or r.seen < (shared.cog_until or 0) or r.seen < (run.manual_until or 0)
		or (r.goal - goal):Length2D() > 64 or (pos - r.pos):Length2D() > 480)
	if r and not stale then
		local p = r.path[r.index]
		local a, b = p - r.pos, p - pos
		stale = b:Length2D() > 78 and a.x * b.x + a.y * b.y < 0
	end
	if stale then owner.bend, r = nil, nil end
	if not r then
		if owner.retry_bend and t < owner.retry_bend and t >= owner.retry_bend - 0.65 then return end
		local slot = owner == run and "path" or "len_path"
		local old = run[slot]
		local force = stale or (old and (t < old.built_at or (old.goal - goal):Length2D() > 64))
		local c = ensure_path(pos, goal, force, slot)
		local tail = plates.exit_tail(c, goal)
		if not tail then return end
		if (c.from - pos):Length2D() > 78 then
			c = ensure_path(pos, goal, true, slot)
			tail = plates.exit_tail(c, goal)
			if not tail then return end
		end
		r = {goal = goal, room = run.encounter, stage = run.stage_start_at, walls = run.wall_version,
			exit = run.backstage_since, path = c.engine, index = 1, tail = tail}
		owner.bend = r
	end
	r.seen, r.pos = t, pos
	local p = r.path[r.index]
	while p and (p - pos):Length2D() <= 78 do
		r.index, r.best = r.index + 1, nil
		local next_pt = r.path[r.index]
		if next_pt then r.tail = r.tail - (next_pt - p):Length2D() end
		p = next_pt
	end
	if not p or plates.path_hits_walls({p}, t, pos) or plates.hot_segment(pos, p, goal, plates.route_scale(t)) then
		owner.bend = nil
		return
	end
	local d = (p - pos):Length2D()
	if not r.best or d < r.best - 22 then
		r.best, r.last, r.mark = d, t, pos
	elseif t - r.last > 0.95 then
		owner.bend, owner.retry_bend = nil, t + 0.65
		run.path, run.len_path, run.nav_stick, run.last_move = nil, nil, nil, nil
		if (pos - r.mark):Length2D() <= 62 then
			run.exit_jam = {room = run.encounter, pos = pos, since = r.last, last = t}
		end
		return
	end
	return p, d + r.tail
end

function plates.exit_tail(c, goal)
	local path = c.engine
	if not path or c.dead or #path < 2 or (path[#path] - goal):Length2D() > 240 then return end
	if c.engine_length == nil then
		local len = 0
		for i = #path, 2, -1 do len = len + (path[i] - path[i - 1]):Length2D() end
		c.engine_length = len
	end
	local tail = c.engine_length + (goal - path[#path]):Length2D()
	local direct = (goal - c.from):Length2D()
	if tail + (c.from - path[1]):Length2D() >= direct + math.max(130, direct * 0.08) then return tail end
end

function plates.follow_exit_bend(bend, task, t)
	run.progress, run.walk_detour, run.walk_direct, run.walk_osc, run.nav_stick = nil, nil, nil, nil, nil
	run.exit_push = nil
	set_task(task, "bend")
	shared.goal = {x = bend.x, y = bend.y, until_t = t + 0.6}
	move_to(bend, false)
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
	if not late and ui.fight:Get() and cw >= 2 and plates.arc_cover(hero, units, t, left - travel, hp, false) then return true end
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

