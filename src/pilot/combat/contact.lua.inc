
function plates.tethered(hero)
	local st = Enum.ModifierState.MODIFIER_STATE_TETHERED
	return st ~= nil and NPC.HasState(hero, st) == true or NPC.HasModifier(hero, "modifier_tidehunter_dead_in_the_water") == true
end

function spot.prio_out(units, target, hx, hy, range, t)
	if target and target.prio_destroy then return end
	local lit = spot.active and spot.best and ui.spotlight and ui.spotlight:Get()
	local best, score
	for _, u in ipairs(units) do
		if u.prio_destroy and u.visible ~= false and not u.decoy and not spot.is_bad_target(u.npc, t) then
			local d = fight.dist(hx, hy, u.x, u.y)
			local s = u.prio_destroy - d * 0.12
			if d <= 2100 and d > range and (not score or s > score) and (not lit or spot.point_inside(u.x, u.y, 44)) then best, score = u, s end
		end
	end
	return best
end

function spot.sven_shield(units, pos, range, t, rooted)
	local best, score, contact
	local lock = run.sven_lock
	for _, u in ipairs(units) do
		if u.attack_only and u.prio_destroy and u.visible ~= false and not u.decoy
			and (u.name or ""):find("warcry_orbit_shield", 1, true) and (u.hp or 0) > 0
			and u.npc and Entity.IsAlive(u.npc) and not Entity.IsDormant(u.npc) then
			local d = fight.dist(pos.x, pos.y, u.x, u.y)
			local inside = d <= range + (u.hull or 24) - 8
			if (inside or (not rooted and d <= 2100 and not spot.is_bad_target(u.npc, t)))
				and (d <= 165 or clear_line(pos, Vector(u.x, u.y, u.z or pos.z))) then
				local locked = lock and lock.npc == u.npc and t >= lock.at and t - lock.at < 1.1
				local future = fight.dist(pos.x, pos.y, u.x + (u.vx or 0) * 0.45, u.y + (u.vy or 0) * 0.45)
				local cost = math.min(8, u.hp) * (inside and 45 or 24)
					+ (inside and d * 0.25 or 0.4 * d + 0.6 * future) - (locked and (inside and 85 or 260) or 0)
				if not best or (inside and not contact) or (inside == contact and cost < score) then best, score, contact = u, cost, inside end
			end
		end
	end
	run.sven_lock = best and {npc = best.npc, at = t} or nil
	return best, contact
end

function spot.shield_step(hero, pos, u, range, t)
	local reach = range + (u.hull or 24) - 32
	local d = fight.dist(pos.x, pos.y, u.x, u.y)
	if d <= reach + 95 then return end
	local dt = math.min(0.65, (d - reach) / math.max(1, NPC.GetMoveSpeed(hero)))
	local dx, dy = (u.vx or 0) * dt, (u.vy or 0) * dt
	local scale = math.min(1, 270 / math.max(1, math.sqrt(dx * dx + dy * dy)))
	for _, lead in ipairs({scale, 0}) do
		local x, y = u.x + dx * lead - pos.x, u.y + dy * lead - pos.y
		local len = math.max(1, math.sqrt(x * x + y * y))
		local step = math.min(320, math.max(0, len - reach))
		local p = Vector(pos.x + x * step / len, pos.y + y * step / len, pos.z)
		if step > 30 and plates.breakout_safe(hero, pos, p, NPC.GetHullRadius(hero) or 24, t) then return p end
	end
end

function spot.shield_hit(hero, pos, u, inside, range, t, ready, point, move)
	set_task("boss")
	run.focus = u.npc
	if inside then
		if ready then ext.swing_order(hero, u.npc, t, point) end
		return true
	end
	if not shared.dc_dodger_pending then
		local p = spot.shield_step(hero, pos, u, range, t)
		if p then return move(p.x, p.y, "approach") end
	end
	local last = run.last_move
	if last and last.issued_attack and last.attack_target == u.npc and t < (last.until_t or 0) then return true end
	run.mv, run.spot, run.last_move, run.swing = nil, nil, nil, nil
	local issued, _, redirected = order(ORDER.DOTA_UNIT_ORDER_ATTACK_TARGET, u.npc)
	if issued == true and not redirected then
		run.last_move = {attack_target = u.npc, issued_attack = true, sent_t = t, pos = Vector(u.x, u.y, pos.z), until_t = t + 0.30}
	end
	return true
end

function spot.hammer_charges(hero)
	if not fight.has_relic(hero, "healing_hammer") then return 0 end
	local n = 0
	for _, m in ipairs(NPC.GetModifiers(hero) or {}) do
		if (Modifier.GetName(m) or ""):find("healing_hammer", 1, true) then n = math.max(n, Modifier.GetStackCount(m) or 0) end
	end
	return n
end

function spot.hammer_ally(hero, pos, range, t)
	local n = spot.hammer_charges(hero)
	local st = run.hammer
	if not st or n < st.n or t < st.t then
		st = {n = n, t = t, shots = 0}
		run.hammer = st
	end
	st.n = n
	if n <= 0 or (st.pause and t < st.pause) then return nil end
	if st.shots >= 5 then
		st.shots, st.pause = 0, t + 20
		log("hammer: hits on allies spend no charges, pausing")
		return nil
	end
	local ms = Enum.ModifierState
	local best, low = nil, 0.6
	for _, a in ipairs(fight.heroes()) do
		if a ~= hero and Entity.IsEntity(a) and Entity.IsAlive(a) and not Entity.IsDormant(a) and Entity.GetTeamNum(a) == Entity.GetTeamNum(hero)
			and not NPC.IsIllusion(a) and not NPC.HasState(a, ms.MODIFIER_STATE_INVULNERABLE) and not NPC.HasState(a, ms.MODIFIER_STATE_OUT_OF_GAME)
			and not NPC.HasState(a, ms.MODIFIER_STATE_ATTACK_IMMUNE) then
			local p = Entity.GetAbsOrigin(a)
			local h = (Entity.GetHealth(a) or 0) / math.max(1, Entity.GetMaxHealth(a) or 1)
			local d = p and fight.dist(pos.x, pos.y, p.x, p.y) or math.huge
			if h > 0 and h < low and d <= range + (NPC.GetHullRadius(a) or 24) and (d <= 185 or clear_line(pos, p)) then best, low = a, h end
		end
	end
	return best, low
end

function spot.spire_shot(hero, pos, units, t, point)
	local best, score
	for _, u in ipairs(units) do
		local n = u.npc
		if u.name == "npc_dota_lich_ice_spire" and u.visible ~= false and n and Entity.IsEntity(n) and Entity.IsAlive(n)
			and not Entity.IsDormant(n) and NPC.IsVisible(n) and not NPC.HasState(n, Enum.ModifierState.MODIFIER_STATE_INVULNERABLE) then
			local p, hp = Entity.GetAbsOrigin(n), Entity.GetHealth(n)
			local reach = (NPC.GetAttackRange(hero) or 0) + (NPC.GetAttackRangeBonus(hero) or 0) + (NPC.GetHullRadius(hero) or 24)
				+ math.min(32, NPC.GetHullRadius(n) or 24) - 9
			if p and hp > 0 and (p - pos):Length2D() <= reach and not fight.spire_blocked(hero, n, t, point + face_time(hero, n) + 0.13)
				and clear_line(pos, p) then
				local hits = math.ceil(4 * hp / math.max(1, Entity.GetMaxHealth(n)))
				local s = hits * 1000 + (run.focus == n and -500 or 0) + (p - pos):Length2D() * 0.1
				if not score or s < score then best, score = u, s end
			end
		end
	end
	return best
end

function spot.shodo_target(pos, units, range)
	local st = Enum.ModifierState
	local best, cost
	for _, u in ipairs(units) do
		local n = u.npc
		if n and u.visible ~= false and not (u.decoy or u.attack_only) and (u.hp or 0) > 0
			and Entity.IsEntity(n) and Entity.IsAlive(n) and not Entity.IsDormant(n)
			and NPC.HasModifier(n, "modifier_item_dark_carnival_relic_mark_debuff")
			and not NPC.HasState(n, st.MODIFIER_STATE_INVULNERABLE)
			and not (st.MODIFIER_STATE_ATTACK_IMMUNE and NPC.HasState(n, st.MODIFIER_STATE_ATTACK_IMMUNE)) then
			local d = fight.dist(pos.x, pos.y, u.x, u.y)
			local gap = d - range - (u.hull or 24)
			local s = gap > 0 and gap + 1000 or d * 0.1
			if gap <= 240 and (not cost or s < cost) and clear_line(pos, Vector(u.x, u.y, pos.z)) then best, cost = u, s end
		end
	end
	return best, cost and cost < 1000
end

function spot.hit_shodo(hero, pos, units, target, range, ready, point, t, can_step)
	if not NPC.HasModifier(hero, "modifier_item_dark_carnival_relic_mark") or (target and target.prio_destroy) or fight.brawl
		or run.minigame or run.survive_boss or run.guard_zone or shared.dc_dodger_pending or shared.dc_spotlight_active or spot.active
		or t < (shared.dodge_until or 0) or fight.kk_ship_pending(hero, TAG) or NPC.IsStunned(hero)
		or spot.point_hazard(pos.x, pos.y, t) >= 0.5 then return false end
	for _, u in ipairs(units) do if u.prio_destroy then return false end end
	local u, contact = spot.shodo_target(pos, units, range)
	if not u or not ready then return false end
	if contact then
		local issued, _, redirected = ext.swing_order(hero, u.npc, t, point)
		if issued ~= true or redirected then return false end
		run.focus = u.npc
		set_task("fight", "marked")
		return true
	end
	if not can_step or hp_frac(hero) < 0.65 or (run.snap_physical and ext.snap_volley(hero, t)) then return false end
	local d = fight.dist(pos.x, pos.y, u.x, u.y)
	local f = (d - range + 12) / d
	local p = Vector(pos.x + (u.x - pos.x) * f, pos.y + (u.y - pos.y) * f, pos.z)
	if not GridNav.IsTraversable(p) or spot.point_hazard(p.x, p.y, t) >= 0.25
		or spot.point_hazard((pos.x + p.x) / 2, (pos.y + p.y) / 2, t) >= 0.25 then return false end
	run.focus = u.npc
	set_task("approach", "marked")
	move_to(p, false)
	return true
end

function spot.seer_step(hero, units, pos, target, t, range, ready, spa)
	local boots = NPC.HasModifier(hero, "modifier_item_dark_carnival_relic_proximity_mine")
	local light = NPC.HasModifier(hero, "modifier_item_dark_carnival_relic_wisp_spirits")
	if not (boots or light) or (ready and target) or spot.point_hazard(pos.x, pos.y, t) >= 0.6 then return end
	local function safe(x, y) return spot.point_hazard(x, y, t) < 0.6 and walkable(x, y, pos.z, pos.x, pos.y, t) end
	local function step(x, y)
		local dest = Vector(x, y, pos.z)
		if not (clear_line(pos, dest) and safe(x, y) and safe((x + pos.x) / 2, (y + pos.y) / 2)) then return end
		for _, u in ipairs(units) do
			if (u.name or ""):find("flamethrower", 1, true) and fight.dist(x, y, u.x, u.y) < 850
				and spot.boss_front_dot(u.npc, x, y) > 0.75 then return end
		end
		return dest
	end
	local function valid(u)
		return u.npc and u.visible ~= false and not (u.decoy or u.attack_only or u.prio_destroy or u.immune)
			and Entity.IsAlive(u.npc) and not NPC.HasState(u.npc, Enum.ModifierState.MODIFIER_STATE_INVULNERABLE)
	end
	if target then
		local anim, arc = run.anim, run.seer_arc
		local reach = range + (target.hull or 24)
		if not boots or not anim or t < anim.t + anim.point + 0.03 or not valid(target) then return end
		if arc and arc.t == anim.t and arc.hero == hero and arc.target == target.npc then
			if fight.dist(pos.x, pos.y, arc.x, arc.y) > 35 and fight.dist(arc.x, arc.y, target.x, target.y) < reach - 8 then return step(arc.x, arc.y) end
			return
		end
		local budget = math.min(145, (anim.t + spa - t - 0.18) * (NPC.GetMoveSpeed(hero) or 300))
		local d = fight.dist(pos.x, pos.y, target.x, target.y)
		if budget < 60 or d < 70 or d > reach - 8 then return end
		local r = math.min(d, reach - 22)
		local a, turn = math.atan(pos.y - target.y, pos.x - target.x), math.min(1.05, budget / d)
		for side = 1, -1, -2 do
			local p = step(target.x + r * math.cos(a + turn * side), target.y + r * math.sin(a + turn * side))
			if p then
				run.seer_arc = {t = anim.t, hero = hero, target = target.npc, x = p.x, y = p.y}
				return p
			end
		end
		return
	end
	local best, rank
	for _, u in ipairs(units) do
		local d = fight.dist(pos.x, pos.y, u.x, u.y)
		if d <= 680 and valid(u) then
			if d <= range + (u.hull or 24) - 8 then return end
			local elite = light and fight.elite(u)
			local cost = d - (elite and 220 or 0)
			if (boots or elite) and (not rank or cost < rank) then best, rank = u, cost end
		end
	end
	if not best then return end
	local x, y = best.x + (best.vx or 0) * 0.18, best.y + (best.vy or 0) * 0.18
	local d = fight.dist(pos.x, pos.y, x, y)
	local len = math.min(225, d - range - (best.hull or 24) + 36)
	if len > 40 then return step(pos.x + (x - pos.x) * len / d, pos.y + (y - pos.y) * len / d) end
end

function spot.troll_contact(hero, units, target, pos, range, t, hp, ranged, boxed)
	if not target or target.prio_destroy or NPC.IsStunned(hero) or fight.busy(hero) or spot.point_hazard(pos.x, pos.y, t) >= 0.25
		or (shared.danger_at and (shared.danger_at(pos.x, pos.y) or 0) > 0.25)
		or not fight.can_strike(hero, target, 0.12) or not clear_line(pos, Vector(target.x, target.y, pos.z)) then return false end
	local active, room = fight.troll_trance(hero), spot.cog_room()
	local finale = room and spot.cog_first(target) and fight.boss_available(target)
		and ext.boss_attack_safe(hero, target, pos, active and 1 or hp, ranged)
	if not (active or boxed or finale) or (room and not finale) then return false end
	local spa = attack_interval(hero)
	local swinging, ready = ext.attack_clock(hero, t, pos.x, pos.y, range, spa)
	if swinging then return true end
	if not active and ui.fight:Get() then
		local ctx = fight.context(hero, units, target, TAG, ext.enabled(), units)
		ctx.focus, ctx.trapped, ctx.danger_fn = target, boxed, shared.danger_at
		spot.boss_context(ctx, false)
		local fired, cp = fight.troll_commit(hero, ctx, PILOT.combat_spell_ok)
		if fired then
			run.next_order, run.last_move = t + (cp or 0) + 0.08, nil
			log("brain", "troll_warlord", "battle_trance", target.name)
			return true
		end
	end
	if not (active or finale) then return false end
	run.focus, run.breakout, run.flee_lock, run.mv, run.spot = target.npc, nil, nil, nil, nil
	set_task(finale and "boss" or "fight", "trance")
	if ready then
		local issued = ext.swing_order(hero, target.npc, t, attack_point(hero), units)
		return issued == true
	end
	if not active and run.anim then
		local left = math.max(0, run.anim.t + spa - t)
		fight_step(hero, units, false, true, {boss_uptime = true, next_attack_in = left, no_dash = true, max_cp = math.max(0, left - 0.15)})
	end
	return true
end

function spot.field_target(hero, units, target, pos, range, shot_time, t)
	if NPC.IsStunned(hero) or NPC.HasState(hero, Enum.ModifierState.MODIFIER_STATE_DISARMED) or t < (shared.dodge_until or 0)
		or spot.point_hazard(pos.x, pos.y, t) >= 0.25 or (shared.danger_at and (shared.danger_at(pos.x, pos.y) or 0) > 0.25)
		or not fight.aw_hold(hero, units, t) then return end
	local function open(u) return fight.aw_shot(hero, u, pos.x, pos.y) and clear_line(pos, Vector(u.x, u.y, pos.z)) end
	if target and open(target) then return target end
	if target and target.prio_destroy then return end
	local near = target_in_range(hero, units, pos.x, pos.y, range, pos.z, true, shot_time)
	if near and open(near) then return near end
	for _, u in ipairs(units) do
		if not u.decoy and open(u) then return u end
	end
end

function spot.frontline_boss(units, hx, hy, range, t)
	local best, score, contact
	for _, u in ipairs(units) do
		if u.big and not u.decoy and not u.prio_destroy and spot.is_boss_unit(u.name, u.npc) then
			local d, st = fight.dist(hx, hy, u.x, u.y), u.boss_state
			if st and ((st.cast_r or 0) > 0 or (st.aura_r or 0) > 0)
				and d <= math.max(950, st.cast_r or 0, st.aura_r or 0) + (u.hull or 48) then return nil end
			if u.visible ~= false and u.los_me and d <= 950 and not spot.is_bad_target(u.npc, t)
				and (u.boss_style == "melee" or u.boss_style == "hybrid") then
				local inside = d <= range + (u.hull or 24)
				local cost = d - (run.front_boss == u.npc and t < (run.front_until or 0) and 180 or 0)
				if not best or (inside and not contact) or (inside == contact and cost < score) then best, score, contact = u, cost, inside end
			end
		end
	end
	return best, contact
end

function spot.finale_gap(hero, boss, units, pos, range, ranged, buffer, t)
	local hx, hy = pos.x, pos.y
	local d = fight.dist(hx, hy, boss.x, boss.y)
	local body = (boss.hull or 48) + (NPC.GetHullRadius(hero) or 24)
	local trigger = body + 18
	if shared.dc_dodger_native_active ~= true then
		if ranged then trigger = boss.caster_boss and math.max(175, body + 95) or math.max(245, body + 155)
		elseif not boss.caster_boss then trigger = body + 22 end
	end
	local mass = fight.bex_mass_active and fight.bex_mass_active(hero)
	local away
	if spot.cog_first(boss) and not spot.active and not shared.dc_dodger_pending and (ranged or mass) then
		away = mass and 420 or math.min(420, math.max(130, range - 50))
		local near, gap = math.min(315, away - 55), run.finale_gap
		if d < near then
			run.finale_gap = {at = t, npc = boss.npc}
		elseif gap and gap.npc == boss.npc and t >= gap.at and t - gap.at < 1.10 and d < away - 25 then
			near = away - 25
		else
			run.finale_gap = nil
		end
		trigger = math.max(trigger, near)
	end
	if d >= trigger or (not away and t - (run.last_orbit_t or 0) < 0.25) then return end
	if away and t - (run.last_orbit_t or 0) < 0.24 and run.last_move and run.last_move.attack == false and NPC.IsRunning(hero) then return true end
	local side = run.orbit_dir or 1
	local base = d >= 18 and math.atan(hy - boss.y, hx - boss.x) or side * math.pi / 2
	local r = away or ranged and math.min(range * 0.80, trigger + 170) or math.max(trigger + 32, math.min(range + (boss.hull or 48) - 20, 165))
	local lit = spot.active and spot.best and ui.spotlight and ui.spotlight:Get()
	local best, bx, by, dir
	for _, off in ipairs({side * 0.65, -side * 0.65, side * 1.15, -side * 1.15, 0, side * 1.65, -side * 1.65, math.pi}) do
		local x, y = boss.x + math.cos(base + off) * r, boss.y + math.sin(base + off) * r
		local k = math.min(1, 290 / math.max(1, fight.dist(hx, hy, x, y)))
		x, y = hx + (x - hx) * k, hy + (y - hy) * k
		if fight.dist(x, y, boss.x, boss.y) > d + 25 and walkable(x, y, pos.z, hx, hy, t) and (not lit or spot.point_inside(x, y, 35)) then
			local cost = spot_cost(x, y, units, (buffer or 0) * 0.5) + stuck_cost(hx, hy, x, y, t)
				+ (away and math.abs(off) * 0.45 or (off * side > 0 and -0.25 or 0.10))
			if not best or cost < best then best, bx, by, dir = cost, x, y, off >= 0 and 1 or -1 end
		end
	end
	if not bx then return end
	run.orbit_dir, run.last_orbit_t = dir, t
	return bx, by
end

function spot.melee_boss_step(hero, boss, target, pos, range, t, ready, point, units, move)
	local dx, dy = boss.x - pos.x, boss.y - pos.y
	local d = math.sqrt(dx * dx + dy * dy)
	local reach = range + (boss.hull or 24) - 8
	if d <= reach then
		if not clear_line(pos, Vector(boss.x, boss.y, pos.z)) then return nil end
		run.focus, run.boss_path = boss.npc, nil
		if not ready then return spot.hold_in_range(hero, t) end
		if not spot.boss_swing(hero, boss, t, point) then return nil end
		set_task("boss")
		return true
	end
	local dest
	if shared.dc_dodger_native_active and run._dodger and run._dodger.boss_approach then
		local turn
		dest, turn = run._dodger.boss_approach(hero, boss, reach, run.boss_path)
		if turn then run.boss_path = turn end
	else
		local step = math.min(280, d - reach + 35)
		dest = Vector(pos.x + dx * step / d, pos.y + dy * step / d, pos.z)
	end
	if dest and clear_line(pos, dest) and walkable(dest.x, dest.y, pos.z, pos.x, pos.y, t) and spot.point_hazard(dest.x, dest.y, t) < 0.8 then
		run.focus = boss.npc
		return move(dest.x, dest.y, "approach")
	end
	if ready and target and not target.decoy and fight.dist(pos.x, pos.y, target.x, target.y) <= range + (target.hull or 24) - 8
		and ext.swing_order(hero, target.npc, t, point, units) == true then return true end
end

function spot.legion_guard(hero, victim, pos, t, hp, range, rooted)
	local ring = run.guard_zone
	if ring ~= fight.lc_arena or ring.owner ~= hero or not victim or spot.active or shared.dc_spotlight_active or shared.dc_dodger_pending
		or t < (shared.dodge_until or 0) or run.survive_boss or hp <= 0.3 or (hp < 0.49 and spot.burst_pressure(t, hp))
		or spot.point_hazard(pos.x, pos.y, t) >= 0.8 or (shared.danger_at and (shared.danger_at(pos.x, pos.y) or 0) >= 0.8) then return false end
	local inside = ring.targets or {victim}
	local function hittable(u)
		return fight.dist(pos.x, pos.y, u.x, u.y) <= range + (u.hull or 24) - 5
			and (not spot.is_stage_boss(u.npc, u.name) or ext.boss_attack_safe(hero, u, pos, hp, false))
			and clear_line(pos, Vector(u.x, u.y, pos.z))
	end
	local can_hit = false
	if fight.dist(pos.x, pos.y, ring.x, ring.y) < ring.r - 25 then
		can_hit = hittable(victim)
		if not can_hit then
			for _, u in ipairs(inside) do
				if hittable(u) then victim, can_hit = u, true break end
			end
		end
	end
	run.focus, ring.victim = victim.npc, victim.npc
	run.breakout, run.peel, run.flee_lock, run.body_jam = nil, nil, nil, nil
	shared.goal = {x = ring.x, y = ring.y, until_t = t + 0.2}
	local point = attack_point(hero)
	local swinging, ready = ext.attack_clock(hero, t, pos.x, pos.y, range, attack_interval(hero))
	if swinging or NPC.IsStunned(hero) or fight.busy(hero) then return true end
	sustain(hero)
	if can_hit and ready and hp >= 0.55 and not spot.burst_pressure(t, hp) and spot.resume_window(hero, t)
		and fight.can_strike(hero, victim, 0.12) and spot.point_hazard(pos.x, pos.y, t) < 0.25
		and (not shared.danger_at or (shared.danger_at(pos.x, pos.y) or 0) <= 0.25)
		and ext.swing_order(hero, victim.npc, t, point) == true then
		set_task("fight", "legion_arena")
		return true
	end
	if fight_step(hero, inside, false, true, {no_dash = true, trapped = rooted, kiting = false}) then return true end
	if can_hit then
		set_task("fight", "legion_arena")
		if ready then ext.swing_order(hero, victim.npc, t, point, inside) end
		return true
	end
	if rooted then return true end
	local dx, dy = victim.x - ring.x, victim.y - ring.y
	local f = math.min(1, (ring.r - 92) / math.max(1, math.sqrt(dx * dx + dy * dy)))
	for i = 0, 2 do
		local dest = Vector(ring.x + dx * f * (1 - i * 0.5), ring.y + dy * f * (1 - i * 0.5), pos.z)
		if (dest - pos):Length2D() > 32 and spot.point_hazard(dest.x, dest.y, t) < 0.6
			and (not shared.danger_at or (shared.danger_at(dest.x, dest.y) or 0) < 0.6) and clear_line(pos, dest) then
			set_task("approach", "legion_arena")
			move_to(dest, false)
			return true
		end
	end
	return false
end

function spot.ring_step(hero, ring, victim, pos, range, t, hp, ranged, ready, point, units, rooted, move)
	local d = fight.dist(pos.x, pos.y, ring.x, ring.y)
	if d <= ring.r - 40 and victim and fight.dist(pos.x, pos.y, victim.x, victim.y) <= range + (victim.hull or 0)
		and (not spot.is_stage_boss(victim.npc, victim.name) or ext.boss_attack_safe(hero, victim, pos, hp, ranged))
		and clear_line(pos, Vector(victim.x, victim.y, pos.z)) then
		set_task("fight")
		run.focus = victim.npc
		if ready then ext.swing_order(hero, victim.npc, t, point, units) end
		return true
	end
	if rooted then return nil end
	if victim and fight.dist(ring.x, ring.y, victim.x, victim.y) > ring.r - 8 then victim = nil end
	local x, y = ring.x, ring.y
	if victim and d < ring.r - 40 then
		local dx, dy = victim.x - x, victim.y - y
		local f = math.min(1, (ring.r - 95) / math.max(1, math.sqrt(dx * dx + dy * dy)))
		x, y = x + dx * f, y + dy * f
	end
	if fight.dist(pos.x, pos.y, x, y) > 45 and spot.point_hazard(x, y, t) < 0.8 and clear_line(pos, Vector(x, y, pos.z)) then return move(x, y, "approach") end
	if not victim and d < ring.r - 80 then
		if NPC.IsRunning(hero) and t >= (run.ring_stop or 0) then
			order(ORDER.DOTA_UNIT_ORDER_HOLD_POSITION)
			run.ring_stop = t + 0.3
		end
		set_task("hold")
		return true
	end
end

function spot.melee_leech(hero)
	if not ext.is_melee_brawler(hero) then return false end
	for _, name in ipairs({"legion_commander_moment_of_courage_dc", "legion_commander_moment_of_courage", "dawnbreaker_luminosity_dc", "axe_battle_hunger_dc"}) do
		local ab = NPC.GetAbility(hero, name)
		if ab and (Ability.GetLevel(ab) or 0) > 0 then return true end
	end
	return false
end

