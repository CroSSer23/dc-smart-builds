function plates.door_intercept(hero, pos, anchor, units, left, t)
	if NPC.IsRanged(hero) or left <= 2 or hero_restricted(hero) or NPC.IsStunned(hero) or spot.active
		or shared.dc_spotlight_active or shared.dc_dodger_pending or t < (shared.dodge_until or 0)
		or t < (shared.kiting_until or 0) then return false end
	local speed = math.max(100, NPC.GetMoveSpeed(hero) or 300)
	local reach = NPC.GetAttackRange(hero) or 150
	local hull = NPC.GetHullRadius(hero) or 24
	local best, cost
	for _, u in ipairs(units) do
		if u.npc and u.visible ~= false and not u.decoy and (u.hp or 0) > 0 then
			local dx, dy = u.x - pos.x, u.y - pos.y
			local d = math.max(1, math.sqrt(dx * dx + dy * dy))
			local walk = d - math.max(60, reach + (u.hull or 24) - 16)
			if walk <= 0 then return false end
			if walk <= 300 and Entities.Contains(u.npc) and Entity.IsAlive(u.npc) and not Entity.IsDormant(u.npc) then
				local p = Vector(pos.x + dx * walk / d, pos.y + dy * walk / d, pos.z)
				local back = (p - anchor):Length2D()
				local score = walk + 0.25 * back
				if back <= 320 and (not cost or score < cost) and left > 1.8 + (walk + 1.25 * back) / speed
					and clear_line(p, anchor) and clear_line(pos, Vector(u.x, u.y, pos.z)) and plates.step_safe(pos, p, hull) then
					best, cost = p, score
				end
			end
		end
	end
	if not best then return false end
	set_task("approach", "door")
	move_to(best, false)
	return true
end

function ext.axe_box_release(data)
	if not data or not run.axe_boxes[data.index] then return end
	run.axe_boxes[data.index] = nil
	if not next(run.axe_boxes) then run.axe_boxes = nil end
end

function ext.axe_box_update(data)
	local b = data and run.axe_boxes[data.index]
	local p = data and data.position
	if b and data.controlPoint == 0 and p and (p.x ~= 0 or p.y ~= 0) then b.x, b.y = p.x, p.y end
end

function ext.axe_wave_box(hero, pos, units, t)
	local boxes = run.axe_boxes
	if not boxes then return false end
	local ranged = NPC.IsRanged(hero)
	local range = (NPC.GetAttackRange(hero) or 150) + (NPC.GetAttackRangeBonus(hero) or 0)
	local stand = ranged and math.max(150, math.min(850, range - 65))
		or (run._is_axe and 205 or math.max(110, math.min(205, range - 20)))
	local contact = math.max(440, range + 65)
	local space = ranged and math.min(320, stand * 0.70) or 0
	local best, d
	for index, b in pairs(boxes) do
		b.stage = b.stage or run.stage_start_at
		if b.room ~= run.encounter or b.stage ~= run.stage_start_at or t < b.at or t >= b.expires then
			boxes[index] = nil
		elseif b.x then
			local gap = fight.dist(pos.x, pos.y, b.x, b.y)
			if gap <= math.max(560, stand + 355) and (not best or gap < d) then best, d = b, gap end
		end
	end
	if not next(boxes) then run.axe_boxes = nil end
	if not best or not run.on or not ui.fight:Get() or not wants("Survive")
		or (run.anim and t < run.anim.t + run.anim.point) or fight.lc_duel_live(hero, t)
		or wants("DefeatBoss") or run.in_airlock or run.minigame or run.dialog or run.team_goal
		or run.guard_zone or run.survive_boss or run.interaction or fight.brawl or spot.active
		or (run.swing and t < (run.swing.release or 0)) or t < (shared.kiting_until or 0)
		or shared.dc_spotlight_active or shared.dc_dodger_pending or PILOT.yielding(t) or t < (shared.dodge_until or 0)
		or t < (run.manual_until or 0) or t < (run.hazard_hold or 0)
		or t < (run.next_order or 0) or fight.busy(hero) or NPC.IsStunned(hero)
		or hp_frac(hero) < 0.65 or (run.pressure and t < (run.pressure.until_t or 0)) or spot.point_hazard(pos.x, pos.y) >= 0.25 then return false end
	for _, u in ipairs(units) do
		if u.prio_destroy or u.big or fight.elite(u) or u.hero or u.caster_boss
			or fight.dist(pos.x, pos.y, u.x, u.y) <= math.max(contact, (u.reach or 0) + 120)
			or fight.dist(best.x, best.y, u.x, u.y) <= 300 then return false end
	end
	if spot.point_hazard(best.x, best.y) >= 0.25 then return false end
	if d > stand + 40 or d < space then
		local field = fight.aw_field
		if field and t < field.until_t and fight.dist(pos.x, pos.y, field.x, field.y) <= field.r
			and hero_key(hero):gsub("_dc$", "") == "arc_warden" then return false end
		local dx, dy = pos.x - best.x, pos.y - best.y
		if d > 0 then dx, dy = dx / d, dy / d else dx, dy = 1, 0 end
		local offset = d < space and math.min(stand, d + 330) or stand
		local x, y = best.x + dx * offset, best.y + dy * offset
		if not walkable(x, y, pos.z, pos.x, pos.y, t) then return false end
		for i = 1, 4 do
			local px, py = pos.x + (x - pos.x) * i / 4, pos.y + (y - pos.y) * i / 4
			if spot.point_hazard(px, py) >= 0.25 then return false end
			if ranged then
				for _, other in pairs(boxes) do
					if other ~= best and other.x and fight.dist(px, py, other.x, other.y) < space then return false end
				end
			end
		end
		set_task("approach", "wave box")
		best.stopped = nil
		move_to(Vector(x, y, pos.z), false)
	else
		set_task("hold", "wave box")
		if NPC.IsRunning(hero) and not best.stopped then
			best.stopped = order(ORDER.DOTA_UNIT_ORDER_HOLD_POSITION) ~= false
			if best.stopped then run.last_move = nil end
		end
	end
	if not best.logged then
		best.logged = true
		log("wave box", math.floor(best.x), math.floor(best.y), "gap", math.floor(d), "range", range, "stand", math.floor(stand))
	end
	return true
end

function plates.wave_search(hero, pos, exit)
	local start = run.stage_start_pos or run.safe
	local dest
	if start and exit and (exit - start):Length2D() > 900 then
		dest = spot.snap_walkable(Vector((start.x + exit.x) * 0.5, (start.y + exit.y) * 0.5, pos.z), 360)
	end
	if not dest then dest = spot.arena_center(hero, pos) end
	if dest and (not exit or (dest - exit):Length2D() > 450) and (dest - pos):Length2D() > 220 then
		set_task("hunt")
		walk_to(dest, false)
	else
		set_task("hunt", "wave")
	end
	return true
end

function plates.recheck_escape(hero, hx, hy, t)
	local mv = run.mv
	if not (mv and mv.escape and t >= mv.t + 0.27 and t < mv.t + 0.85) or NPC.IsStunned(hero) or hero_restricted(hero) or fight.busy(hero) then return false end
	if (hx - mv.x) ^ 2 + (hy - mv.y) ^ 2 >= 23 ^ 2 then return false end
	local dirs = {}
	for _, d in ipairs(run.stuck_dirs or {}) do
		if t < d.until_t and #dirs < 6 then dirs[#dirs + 1] = d end
	end
	dirs[#dirs + 1] = {a = mv.a, until_t = t + 1.05, penalty = 18}
	run.stuck_dirs = dirs
	run.flee_lock, run.mv, run.last_move, run.spot = nil, nil, nil, nil
	return true
end

function spot.cog_first(u)
	return u ~= nil and (u.name == "npc_dota_boss_cogliacci" or u.name == "npc_dota_practice_cogliacci")
end

function spot.cog_locked(w, npc, t)
	if not npc or not Entities.Contains(npc) then return true end
	local inv_s = Enum.ModifierState and Enum.ModifierState.MODIFIER_STATE_INVULNERABLE or 8
	if NPC.HasState(npc, inv_s) or NPC.HasModifier(npc, "modifier_dark_carnival_cogliacci_borrowed_time_fx")
		or NPC.HasModifier(npc, "modifier_dark_carnival_boss_cinematic_actor") then return true end
	return w ~= nil and t >= w.at and t - w.at < 1.5
end

function spot.transition_wait(hero, t, boss)
	local inv_s = Enum.ModifierState and Enum.ModifierState.MODIFIER_STATE_INVULNERABLE or 8
	local w = run.final_transition
	if not w and boss and Entities.Contains(boss) and run.encounter == "combat_15_cogliacci"
		and spot.cog_first({name = NPC.GetUnitName(boss)})
		and (Entity.GetHealth(boss) == 1 or (NPC.HasState(boss, inv_s)
			and NPC.HasModifier(boss, "modifier_dark_carnival_cogliacci_borrowed_time_fx"))) then
		w = {room = run.encounter, at = t, npc = boss, pos = Entity.GetAbsOrigin(boss)}
		run.final_transition = w
	end
	if not w then return false end
	if w.room ~= run.encounter or t < w.at or t - w.at > 36 or run.in_airlock or run.backstage_open then
		run.final_transition = nil
		return false
	end
	if w.npc and Entities.Contains(w.npc) and Entity.IsAlive(w.npc) and not Entity.IsDormant(w.npc)
		and Entity.GetHealth(w.npc) > 1 and not NPC.HasState(w.npc, inv_s) then
		run.final_transition = nil
		return false
	end
	if w.npc and Entities.Contains(w.npc) and Entity.IsAlive(w.npc) and not Entity.IsDormant(w.npc)
		and Entity.GetHealth(w.npc) == 1 and not spot.cog_locked(w, w.npc, t) then
		return false
	end
	return w.pos ~= nil and (Entity.GetAbsOrigin(hero) - w.pos):Length2D() < 1400
end

function spot.phase_targets(units, t)
	if run.encounter ~= "combat_15_cogliacci" then return units end
	local rest
	for i, u in ipairs(units) do
		if spot.cog_first(u) and not u.decoy and u.visible ~= false
			and (u.hp == 1 or (u.npc and Entities.Contains(u.npc) and Entity.GetHealth(u.npc) == 1)) then
			if not run.final_transition or run.final_transition.npc ~= u.npc then
				run.final_transition = {at = t, room = run.encounter, npc = u.npc, pos = Vector(u.x, u.y, u.z or 0)}
			end
			if spot.cog_locked(run.final_transition, u.npc, t) then
				if not rest then
					rest = {}
					for j = 1, i - 1 do rest[j] = units[j] end
				end
			elseif rest then
				rest[#rest + 1] = u
			end
		else
			if spot.cog_first(u) and not u.decoy and u.visible ~= false and (u.hp or 0) > 1 then run.final_transition = nil end
			if rest then rest[#rest + 1] = u end
		end
	end
	return rest or units
end

function spot.follow_cog(hero, boss, inv, units, pos, t)
	if not boss or not Entities.Contains(boss) or not Entity.IsAlive(boss) or Entity.IsDormant(boss)
		or not spot.cog_first({name = NPC.GetUnitName(boss)}) or Entity.GetHealth(boss) <= 1
		or run.in_airlock or run.backstage_open or spot.active or shared.dc_spotlight_active or shared.dc_dodger_pending
		or t < (shared.dodge_until or 0) or t < (shared.cog_until or 0) or hp_frac(hero) < 0.42 or hero_restricted(hero)
		or NPC.HasModifier(boss, "modifier_dark_carnival_boss_intro")
		or NPC.HasModifier(boss, "modifier_dark_carnival_boss_cinematic_actor")
		or NPC.HasModifier(boss, "modifier_dark_carnival_cogliacci_borrowed_time_fx") then
		run.cog_chase = nil
		return false
	end
	local riding = NPC.HasModifier(boss, "modifier_dark_carnival_cogliacci_unicycle_move")
	local p = Entity.GetAbsOrigin(boss)
	local d = p and (p - pos):Length2D() or 0
	local range = NPC.GetAttackRange(hero) or 150
	if not (inv or riding) or not p or d > 3300 or d < math.max(440, range) then
		run.cog_chase = nil
		return false
	end
	local nearby = 0
	for _, u in ipairs(units) do
		if u.npc ~= boss and u.visible ~= false and (u.hp or 0) > 0 then
			local nm = u.name or ""
			local d2 = (u.x - pos.x) ^ 2 + (u.y - pos.y) ^ 2
			if u.prio_destroy or (nm == "npc_dota_cogliacci_box_clown" and NPC.IsRanged(hero) and d2 <= 520 ^ 2)
				or (ui.save_coffins:Get() and nm == "npc_dota_cogliacci_summon_box" and d2 <= 1200 ^ 2 and u.npc and Entities.Contains(u.npc)
					and NPC.HasModifier(u.npc, "modifier_dark_carnival_cogliacci_respawn_box")) then
				run.cog_chase = nil
				return false
			end
			if not u.decoy and d2 < 345 ^ 2 then nearby = nearby + 1 end
		end
	end
	if nearby >= 2 or (nearby > 0 and hp_frac(hero) < 0.64) then return false end
	local w = run.cog_chase
	if not w or w.npc ~= boss or w.room ~= run.encounter or t < w.at or t - w.at > 0.62 then
		w = {npc = boss, room = run.encounter, at = t, sx = p.x, sy = p.y, vx = 0, vy = 0}
		run.cog_chase = w
	end
	if t - w.at >= 0.075 then
		local dt = t - w.at
		local vx, vy = (p.x - w.sx) / dt, (p.y - w.sy) / dt
		if vx * vx + vy * vy > 2000 ^ 2 then vx, vy = 0, 0 end
		w.at, w.sx, w.sy, w.vx, w.vy = t, p.x, p.y, vx, vy
	end
	local stop = math.max(370, range - 65)
	local lead = math.min(0.28, math.max(0, d - stop) / 1350)
	local ux, uy = (p.x - pos.x) / d, (p.y - pos.y) / d
	local fwd = math.max(65, d - stop + (ux * w.vx + uy * w.vy) * lead)
	local dest = Vector(pos.x + ux * fwd, pos.y + uy * fwd, pos.z)
	if shared.danger_at then
		for i = 1, 6 do
			if (shared.danger_at(pos.x + (dest.x - pos.x) * i / 6, pos.y + (dest.y - pos.y) * i / 6) or 0) > 0 then
				run.cog_chase = nil
				return false
			end
		end
	end
	set_task("approach", "cogliacci")
	if clear_line(pos, dest) and plates.clear_line_wide(pos, dest, 20) then move_to(dest, false) else walk_to(dest, false) end
	return true
end

