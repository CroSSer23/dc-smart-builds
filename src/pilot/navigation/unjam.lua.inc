function plates.combat_move_active(hero, last, dest, t)
	if not (last and last.pos and last.attack == false and t < (last.until_t or 0)
		and (last.pos - dest):Length2D() < 60) then return false end
	if not ext.same_walk(last) then return false end
	return NPC.IsRunning(hero) or (last.sent_t ~= nil and t >= last.sent_t and t - last.sent_t < 0.24)
end

function plates.exit_unjam(hero, pos, units, goal, t)
	local function crowd()
		local close = {}
		for _, u in ipairs(units) do
			if u.visible ~= false and not (u.decoy or u.attack_only) and (u.hp or 1) > 0
				and (pos.x - u.x) ^ 2 + (pos.y - u.y) ^ 2 <= 290 ^ 2 then close[#close + 1] = u end
		end
		return close
	end
	local held = NPC.IsStunned(hero) or NPC.IsChannellingAbility(hero) or shared.dc_spotlight_active or shared.dc_dodger_pending
	local act = run.breakout
	if run._is_sb and not held and ui.fight:Get() and not ext.hold_ground(hero) and #crowd() >= 5 then
		local jam = run.exit_jam
		local stuck = act and act.dest and act.t and act.room == run.encounter and t - act.t > 0.26 and t < act.until_t and (act.pos - pos):Length2D() < 26
			or jam and jam.room == run.encounter and t >= jam.last and t - jam.last <= 0.65 and t - jam.since >= 0.4 and (jam.pos - pos):Length2D() <= 62
		if plates.sb_exit_cover(hero, pos, goal, t, stuck and true or nil) then return true end
	end
	if act and act.dest and act.t and act.room == run.encounter and t >= act.t and t < act.until_t and not held
		and (act.dest - pos):Length2D() > 45 then
		local close = crowd()
		if #close >= 2 and plates.breakout_step(hero, pos, close, t, goal, #close) then return true end
	end
	local watch = run.exit_jam
	if not watch or watch.room ~= run.encounter or t < watch.last or t - watch.last > 0.65
		or (watch.pos - pos):Length2D() > 62 then
		run.exit_jam = {room = run.encounter, since = t, last = t, pos = pos}
		return false
	end
	watch.last = t
	if t - watch.since < 0.40 or t < (watch.next_try or 0) or held then return false end
	local close = crowd()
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
	local critical = hp < 0.24
	local minimum = critical and 2 or 4
	if not goal or #units < minimum or (hp > 0.85 and #units < 7) or slack < 0.7
		or shared.dc_dodger_pending or spot.active or shared.dc_spotlight_active
		or t < (shared.dodge_until or 0) or t < (shared.cog_until or 0) or hero_restricted(hero) or NPC.IsStunned(hero)
		or NPC.IsChannellingAbility(hero) or fight.busy(hero) then return false end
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
	if #near < minimum then return false end
	local step = math.min(315, d)
	local dt = math.min(0.52, step / math.max(200, NPC.GetMoveSpeed(hero) or 300))
	local function safe(dest)
		if not plates.step_safe(pos, dest, hull) then return false end
		if critical and shared.danger_at then
			for i = 1, 3 do
				if (shared.danger_at(pos.x + (dest.x-pos.x)*i/4, pos.y + (dest.y-pos.y)*i/4) or 0) > 0 then return false end
			end
		end
		return true
	end
	local function risk(dest)
		local s = 0
		for _, u in ipairs(near) do
			local gap = math.min(fight.dist(u.x + (u.vx or 0) * dt, u.y + (u.vy or 0) * dt, dest.x, dest.y), fight.dist(u.x, u.y, dest.x, dest.y))
			if critical then
				local x, y = u.x - pos.x, u.y - pos.y
				local rx, ry = dest.x - pos.x - (u.vx or 0)*dt, dest.y - pos.y - (u.vy or 0)*dt
				local k = math.min(1, (x*rx+y*ry)/math.max(1, rx*rx+ry*ry))
				if k > 0 then
					local cross = math.sqrt((x-rx*k)^2+(y-ry*k)^2)
					if cross < 185 then s = s + (185-cross) * (u.ranged and 0.35 or 1) end
					if cross < hull + (u.hull or 24) + 4 then s = s + 360 end
				end
			end
			if gap < 270 then s = s + (270 - gap) * (u.ranged and 0.28 or 1) end
			if gap < hull + (u.hull or 24) + 15 then s = s + 360 end
		end
		return s
	end
	local straight = Vector(pos.x + dx / d * step, pos.y + dy / d * step, pos.z)
	local risk0 = risk(straight)
	local open = plates.breakout_lane(pos, straight, near, hull)
	if risk0 < 190 and open and hp >= 0.43 then return false end
	local sign = act and act.room == run.encounter and t >= act.at and t - act.at < 0.7 and act.side or 1
	local best, side, score
	if hp < 0.43 and open and risk0 < 260 and safe(straight) then best, side, score = straight, sign, 0 end
	local heading = math.atan(dy, dx)
	local wide = slack > 1.3 and 1.12 or 0.74
	for _, off in ipairs({0.36, 0.70, wide}) do
		for _, dir in ipairs({sign, -sign}) do
			local a = heading + dir * off
			local dest = Vector(pos.x + step * math.cos(a), pos.y + step * math.sin(a), pos.z)
			local progress = d - (dest - goal):Length2D()
			if progress >= 45 and plates.breakout_lane(pos, dest, near, hull) then
				local better = risk0 - risk(dest) - (step - progress) * 0.45
				if better > 100 and (not score or better > score) and safe(dest) then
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

function plates.sb_exit_cover(hero, pos, goal, t, jammed)
	if fight.spell_silenced(hero) then return false end
	if shared.dc_dodger_pending or shared.dc_spotlight_active or hero_restricted(hero)
		or fight.busy(hero) or t < (run.next_order or 0) or (run.sb_check and t >= run.sb_check and t - run.sb_check < 0.14)
		or (run.sb_exit_cast and t < run.sb_exit_cast and t >= run.sb_exit_cast - 0.5) then return false end
	run.sb_check = t
	local units = fight.enemies(hero, pos, 2380)
	local ctx = fight.context(hero, units, nil, "dc_selfplay", ext.enabled())
	ctx.danger_fn, ctx.exit_rush, ctx.kiting, ctx.max_cast_point = shared.danger_at, true, true, 0.36
	ctx.wave_left, ctx.door_open, ctx.exit_goal, ctx.jammed = phase_left(), backstage_open(), goal, jammed
	local function route(x, y)
		local p = Vector(x, y, pos.z)
		return clear_line(pos, p) and plates.clear_line_wide(pos, p, 20)
	end
	local cast, cp = fight.sb_exit(hero, ctx, goal, PILOT.spell_ok, route)
	if not cast then return false end
	ext.pt_on_cast(hero, cp or 0)
	log("brain", "spirit_breaker", fight.last_cast_nm or "charge", "exit")
	run.sb_exit_cast = t + (cp or 0) + 0.13
	run.next_order, run.last_move, run.path = run.sb_exit_cast, nil, nil
	return true
end

function plates.sb_flee(hero, pos, t)
	if shared.dc_dodger_pending or shared.dc_spotlight_active or spot.active or hero_restricted(hero) or fight.spell_silenced(hero)
		or fight.busy(hero) or t < (run.next_order or 0) or t < (shared.dodge_until or 0) or not ui.fight:Get() or ext.hold_ground(hero) then return false end
	if run.sb_flee_at and t >= run.sb_flee_at and t - run.sb_flee_at < 0.14 then return false end
	run.sb_flee_at = t
	local ctx = fight.context(hero, fight.enemies(hero, pos, 2380), nil, "dc_selfplay", ext.enabled())
	ctx.danger_fn, ctx.trapped = shared.danger_at, true
	spot.boss_context(ctx)
	if run._dodger and run._dodger.primal_close and run._dodger.primal_close(hero, t) then return false end
	ctx.wave_left, ctx.door_open, ctx.exit_goal = phase_left(), backstage_open(), exit_spot(hero)
	local cast, cp = fight.sb_flee(hero, ctx, PILOT.spell_ok)
	if not cast then return false end
	log("brain", "spirit_breaker", fight.last_cast_nm or "charge", "units", #ctx.units, ctx.aim_log or "")
	ext.pt_on_cast(hero, cp or 0)
	run.next_order, run.last_move, run.path, run.breakout, run.body_jam = t + (cp or 0) + 0.13, nil, nil, nil, nil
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
	if not owner or (owner ~= run.exit_route and (run.in_airlock or fight.brawl or spot.active or shared.dc_spotlight_active
		or (run.encounter or ""):find("^bonus_") or not ui.ported_extra:Get())) then return end
	if (goal - pos):Length2D() < 420 then owner.bend = nil return end
	local r = owner.bend
	plates.refresh_trees()
	local stale = r and (r.room ~= run.encounter or r.stage ~= run.stage_start_at or r.exit ~= run.backstage_since
		or r.walls ~= run.wall_version or t < r.seen or t - r.seen > 0.75
		or (r.goal - goal):Length2D() > 64 or (pos - r.pos):Length2D() > 480)
	if r and not stale and not r.native_order then
		local p = r.path[r.index]
		local a, b = p - r.pos, p - pos
		stale = b:Length2D() > 78 and a.x * b.x + a.y * b.y < 0
	end
	if stale then owner.bend, r = nil, nil end
	if not r then
		if owner.retry_bend and t < owner.retry_bend and t >= owner.retry_bend - 1.4 then return end
		local slot = owner == run and "path" or "len_path"
		local old = run[slot]
		local force = stale or (old and (t < old.built_at or (old.goal - goal):Length2D() > 64))
		local c = ensure_path(pos, goal, force, slot)
		local tail = plates.exit_tail(c, goal)
		if tail and (c.from - pos):Length2D() > 78 then
			c = ensure_path(pos, goal, true, slot)
			tail = plates.exit_tail(c, goal)
		end
		if tail then
			r = {goal = goal, room = run.encounter, stage = run.stage_start_at, walls = run.wall_version,
				exit = run.backstage_since, path = c.engine, index = 1, tail = tail}
		elseif run.encounter == "combat_1_bubble_frogs" and (goal - pos):Length2D() > 650 then
			r = {goal = goal, room = run.encounter, stage = run.stage_start_at, walls = run.wall_version,
				exit = run.backstage_since, native_order = true, mark = pos, last = t}
		else
			return
		end
		owner.bend = r
	end
	r.seen, r.pos = t, pos
	if r.native_order then
		local d = (goal - pos):Length2D()
		if d <= (owner == run.hold and 440 or 650) then owner.bend = nil return end
		if (pos - r.mark):Length2D() > 60 then r.last, r.mark = t, pos end
		if t - r.last > 1.05 then
			owner.bend, owner.retry_bend = nil, t + 1.4
			run.path, run.last_move = nil, nil
			return
		end
		return goal, d * 1.65
	end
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

function plates.exit_plan(hero, goal, t)
	local pos = Entity.GetAbsOrigin(hero)
	local r = run.exit_route
	if not r or (goal - r.goal):Length2D() > 180 or (run.arrow and not r.arrow) then
		local origin = run.stage_start_pos or run.safe or pos
		if (origin - goal):Length2D() < 260 then origin = pos end
		local dx, dy = goal.x - origin.x, goal.y - origin.y
		local len = math.sqrt(dx * dx + dy * dy)
		if len < 1 then dx, dy, len = 1, 0, 1 end
		r = {goal = goal, ux = dx / len, uy = dy / len, arrow = run.arrow ~= nil, step = 0, progress = t, phase = "approach"}
		run.exit_route = r
		run.path, run.nav_stick, run.walk_detour, run.walk_direct, run.progress = nil, nil, nil, nil, nil
		run.last_move, run.exit_push, run.exit_push_ban, run.in_vestibule = nil, nil, nil, nil
	end
	local x, y = pos.x - r.goal.x, pos.y - r.goal.y
	local dist = math.sqrt(x * x + y * y)
	local depth = x * r.ux + y * r.uy
	local lateral = math.abs(x * r.uy - y * r.ux)
	local entered = depth >= 95 and lateral < 180 and dist < 600
	local pending = run.objectives.GetBackstage == false
	local confirmed = run.objectives.GetBackstage == true or NPC.HasModifier(hero, PLATE)
	local inside = (entered and confirmed)
		or (r.phase == "inside" and depth >= 32 and dist < 1250 and (not pending or confirmed))
		or (entered and depth >= 260 and not pending)
	local crossing = dist <= (r.phase == "cross" and 450 or 330) or (depth > 0 and lateral < 240 and dist < 650)
	local phase = inside and "inside" or (crossing and "cross" or "approach")
	r.wait_inside = phase == "cross" and pending and depth >= (r.wait_inside and 400 or 465) and lateral < 200 and not run.arrow
	local score = phase == "cross" and (-depth + 0.35 * lateral) or dist
	if r.wait_inside or phase ~= r.phase or not r.best or score < r.best - 24 or NPC.IsStunned(hero) then
		r.progress, r.best = t, score
	elseif phase ~= "inside" and t - r.progress > (phase == "cross" and 0.60 or 1.25) then
		r.step = (r.step + 1) % 4
		r.nudge = nil
		r.progress, r.best = t, score
		run.path, run.nav_stick, run.walk_detour, run.walk_direct, run.last_move = nil, nil, nil, nil, nil
		run.walk_osc, run.exit_push = nil, nil
		if phase == "approach" then run.exit_push_ban = t + 1.0 end
	end
	if phase ~= r.phase then
		r.nudge, r.step, r.progress, r.best = nil, 0, t, score
		run.last_move, run.path, run.nav_stick, run.walk_direct, run.walk_detour = nil, nil, nil, nil, nil
	end
	r.phase, r.depth, r.pending = phase, depth, pending
	run.in_vestibule = inside
	return r
end

function plates.door_side_step(route, pos)
	if not route.nudge then
		local sign = route.step == 2 and -1 or 1
		for _, side in ipairs({sign, -sign}) do
			local p = Vector(pos.x - route.uy * side * 118, pos.y + route.ux * side * 118, pos.z)
			local offset = math.abs((p.x - route.goal.x) * route.uy - (p.y - route.goal.y) * route.ux)
			if offset < 195 and GridNav.IsTraversable(p) and plates.clear_line_wide(pos, p, 22) then
				route.nudge = p
				break
			end
		end
	end
	if route.nudge and (route.nudge - pos):Length2D() > 35 and plates.clear_line_wide(pos, route.nudge, 22) then return route.nudge end
end

local function next_exit_turn(b, p, t)
	if not (b and b.path and b.index and b.seen and t >= b.seen and t - b.seen <= 4) then return end
	local i = b.index
	while i <= #b.path and (b.path[i] - p):Length2D() <= 78 do i = i + 1 end
	if i > #b.path then return end
	local step = b.path[i]
	if i == b.index and b.pos and (p - b.pos):Length2D() > 110 then
		local dx, dy = step.x - b.pos.x, step.y - b.pos.y
		if dx * (p.x - step.x) + dy * (p.y - step.y) > 0 and b.path[i + 1] then step = b.path[i + 1] end
	end
	return step
end

function plates.exit_approach(t)
	local lane = run.gate_lane
	if lane and lane.room == run.encounter and t >= lane.t and t <= (lane.until_t or lane.t + 1.5) then return lane end
end

function plates.exit_dodge_ctx(ctx, hero, door, route, t)
	ctx.rush_door, ctx.exit_x, ctx.exit_y, ctx.exit_run, ctx.exit_roshan = false, nil, nil, false, false
	ctx.exit_lane, ctx.exit_swarm, ctx.exit_flow, ctx.exit_stalled = false, false, false, false
	if not door or (route and (route.phase == "inside" or route.wait_inside)) then return end
	local p = Entity.GetAbsOrigin(hero)
	if not p then return end
	local dist = (door - p):Length2D()
	local hp = hp_frac(hero)
	local approach = plates.exit_approach(t)
	if approach and (approach.door - door):Length2D() >= 180 then approach = nil end
	local recent_lane = approach ~= nil and approach.final ~= false and t - approach.t <= 1.5
	local on_route = run.backstage_since ~= nil and route ~= nil and route.goal ~= nil and (door - route.goal):Length2D() < 180
	local bend = on_route and route.phase == "approach" and route.bend or (not run.backstage_since and approach and approach.path)
	local target = next_exit_turn(bend, p, t) or (approach and not run.backstage_since and not bend and approach.via) or door
	ctx.exit_x, ctx.exit_y = target.x, target.y
	ctx.exit_flow = dist > 110 and (on_route or approach ~= nil)
	ctx.exit_lane = dist <= 2300 and (run.backstage_since ~= nil or recent_lane)
	ctx.exit_swarm = ctx.exit_lane and ((recent_lane and approach.swarm == true) or (run.backstage_since ~= nil and hp < 0.54))
	ctx.rush_door = run.backstage_since ~= nil and dist <= 540 and hp > 0.25
	if not on_route then return end
	local trail = route.dodge_progress
	local left = (target - p):Length2D()
	if not trail or t < trail.start or t - trail.last > 0.85 or trail.phase ~= route.phase
		or (target.x - trail.x) ^ 2 + (target.y - trail.y) ^ 2 > 180 ^ 2 or left < trail.left - 76 then
		route.dodge_progress = {start = t, last = t, phase = route.phase, x = target.x, y = target.y, left = left}
	else
		trail.last = t
		ctx.exit_stalled = ctx.exit_flow and ctx.exit_lane and left > 190 and t - trail.start >= 0.42
	end
	local recent = route.roshan_at ~= nil and t >= route.roshan_at and t - route.roshan_at <= 0.32
	ctx.exit_roshan = recent
	ctx.exit_run = recent or dist <= 540 or (dist <= 2300 and hp > 0.38)
end

function plates.follow_exit_bend(bend, task, t)
	run.progress, run.walk_detour, run.walk_direct, run.walk_osc, run.nav_stick = nil, nil, nil, nil, nil
	run.exit_push = nil
	set_task(task, "bend")
	shared.goal = {x = bend.x, y = bend.y, until_t = t + 0.6}
	move_to(bend, false)
	return true
end

function plates.exit_weak(hero, pos, hold, units, dist, slack, hp, t)
	if hp >= 0.44 or dist <= 490 or not ui.fight:Get() or fight.brawl or run.swing or NPC.IsStunned(hero) or NPC.IsChannellingAbility(hero)
		or shared.dc_dodger_pending or shared.dc_spotlight_active or t < (shared.dodge_until or 0) then return false end
	local close, bite = {}, 0
	for _, u in ipairs(units) do
		if u.visible ~= false and not (u.decoy or u.attack_only) and (u.hp or 1) > 0 then
			local d = fight.dist(pos.x, pos.y, u.x, u.y)
			if d <= 450 then close[#close + 1] = u end
			if d <= 290 then bite = bite + 1 end
		end
	end
	local refused = run.refused_at and t >= run.refused_at and t - run.refused_at < 0.3
	local via = waypoint(pos, hold) or hold
	if #close == 0 or not (plates.crowded_route(pos, units, via, hp) or refused and bite > 0) then return false end
	if plates.exit_lane_step(hero, pos, units, via, t, hp, math.max(0.7, slack)) or plates.breakout_step(hero, pos, close, t, via, bite) then
		shared.goal = {x = via.x, y = via.y, until_t = t + 0.65}
		return true
	end
	return false
end

function plates.exit_late(hero, pos, hold, units, dist, left, travel, hp, cw, t)
	local h = run.hold
	if not h or not hold then return false end
	local ap = h.crowd_approach
	if ap and (t < ap or t - ap > 1.3 or left > 14 or dist <= 490) then h.crowd_approach = nil end
	if plates.exit_pressure(pos, units, dist, left, travel) then h.crowd_approach = t end
	local late = plates.exit_deadline(left, travel, dist, hp, cw)
	if not late and not (h.crowd_approach and not stalled(pos, hold, 1.1)) then return false end
	local via = waypoint(pos, hold) or hold
	shared.goal = {x = via.x, y = via.y, until_t = t + 0.65}
	if late and ui.fight:Get() and cw >= 2 and plates.exit_unjam(hero, pos, units, via, t) then return true end
	set_task("to_exit", late and "deadline" or "pack")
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
		if u.visible ~= false and not (u.decoy or u.prio_destroy or u.caster_boss) then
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

