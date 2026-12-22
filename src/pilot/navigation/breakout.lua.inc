function plates.breakout_step(hero, pos, near, t, goal, press, can_hold)
	local ms = Enum.ModifierState
	local phased = (ms.MODIFIER_STATE_NO_UNIT_COLLISION and NPC.HasState(hero, ms.MODIFIER_STATE_NO_UNIT_COLLISION))
		or NPC.HasModifier(hero, "modifier_item_phase_boots_active") or NPC.HasModifier(hero, "modifier_item_spider_legs_active")
		or (fight.has_relic and fight.has_relic(hero, "spectral_prowlers"))
	local hull = NPC.GetHullRadius(hero) or 24
	local jam = run.body_jam
	if jam and (jam.room ~= run.encounter or t < jam.at or t > jam.expires or phased
		or (pos - jam.pos):Length2D() >= 38 or (press and press < 2)) then
		run.body_jam, jam = nil, nil
	end
	local pinned = jam ~= nil and t - jam.at >= 0.32 and t < jam.at + 0.97
	if jam and t >= jam.at + 0.97 then
		jam.avoid = jam.dir
		jam.at, jam.pos = t, pos
	end
	local old = run.breakout
	local tr = run.breakout_try
	if phased or not can_hold then run.breakout_try, tr = nil, nil end
	if tr and (tr.room ~= run.encounter or t < tr.last or t - tr.last > 2 or fight.dist(pos.x, pos.y, tr.pos.x, tr.pos.y) >= math.min(220, 0.84 * (NPC.GetMoveSpeed(hero) or 300))) then
		run.breakout_try, tr = nil, nil
	end
	if tr and tr.hold and t >= tr.hold then run.breakout_try, tr = nil, nil end
	if tr and not tr.hold and not (old and old.wait) and (t - tr.t >= 1.2 or (tr.stuck or 0) >= 2) then
		tr.hold = t + 1.6
		run.breakout, old = nil, nil
	end
	if old and (t >= old.until_t or (old.t and t < old.t) or old.room ~= run.encounter) then
		run.breakout, old = nil, nil
	end
	local peel = run.peel
	if not pinned and not old and peel and peel.pos and peel.room == run.encounter and t >= peel.at and t < peel.until_t
		and run.last_move and run.last_move.pos == peel.dest and (peel.dest - pos):Length2D() > 78
		and (t - peel.at < 0.24 or (NPC.IsRunning(hero) and (peel.pos - pos):Length2D() > 24))
		and plates.breakout_lane(pos, peel.dest, near, hull, phased) and plates.breakout_safe(hero, pos, peel.dest, hull, t) then
		set_task("evade")
		shared.kiting_until = t + 0.28
		return true
	end
	if old and old.wait and not phased and t < old.wait then return true end
	local function send(dest)
		set_task("breakout")
		local issued, _, redirected = order(ORDER.DOTA_UNIT_ORDER_MOVE_TO_POSITION, nil, dest)
		if issued ~= true or redirected then return issued ~= false end
		if not phased and press and press >= 2 then
			jam = jam or {pos = pos, at = t, room = run.encounter}
			jam.dir, jam.expires = math.atan(dest.y - pos.y, dest.x - pos.x), t + 1.25
			run.body_jam = jam
		end
		run.breakout = {pos = pos, dest = dest, t = t, until_t = t + 0.65, room = run.encounter}
		if can_hold and not phased then
			tr = tr or {pos = pos, t = t, room = run.encounter}
			tr.last, tr.a = t, math.atan(dest.y - pos.y, dest.x - pos.x)
			run.breakout_try = tr
		end
		run.peel = nil
		run.flee_lock, run.mv, run.spot, run.swing = nil, nil, nil, nil
		if run.anim and t < run.anim.t + run.anim.point then run.anim, run.last_shot = nil, nil end
		run.last_move = {pos = dest, attack = false, sent_t = t, until_t = t + 0.65}
		shared.kiting_until = t + 0.35
		return true
	end
	local avoid = (old and old.avoid) or (jam and jam.avoid)
	if old and old.dest then
		local stuck = t - old.t > 0.26 and fight.dist(pos.x, pos.y, old.pos.x, old.pos.y) < 26
		if not pinned and not stuck and plates.breakout_lane(pos, old.dest, near, hull, phased)
			and plates.breakout_safe(hero, pos, old.dest, hull, t) then
			set_task("breakout")
			if t - old.t < 0.26 or NPC.IsRunning(hero) then return true end
			return send(old.dest)
		end
		if stuck then
			if tr then tr.stuck = (tr.stuck or 0) + 1 end
			avoid = math.atan(old.dest.y - pos.y, old.dest.x - pos.x)
			old = {avoid = avoid, until_t = t + 0.40, room = run.encounter}
		end
	end
	run.breakout = avoid and old or nil
	local try_phase = not phased and ui.items:Get() and t >= (run.phase_retry_at or 0)
		and not (ms.MODIFIER_STATE_MUTED and NPC.HasState(hero, ms.MODIFIER_STATE_MUTED))
		and (NPC.GetItem(hero, "item_phase_boots", false) or NPC.GetItem(hero, "item_spider_legs", false)) ~= nil
	if pinned and not try_phase then return false, true end
	local candidates = {}
	local goal_d = goal and fight.dist(goal.x, goal.y, pos.x, pos.y) or 0
	local heading = peel and peel.pos and peel.room == run.encounter and t >= peel.at and t < peel.until_t
		and math.atan(peel.dest.y - peel.pos.y, peel.dest.x - peel.pos.x) or (tr and not tr.hold and tr.a)
	for j = 0, 23 do
		local a = j * math.pi / 12
		local ux, uy = math.cos(a), math.sin(a)
		if not avoid or math.cos(a - avoid) < 0.87 then
			for dist = 275, 155, -120 do
				local dest = Vector(pos.x + ux * dist, pos.y + uy * dist, pos.z)
				local gap, needs_phase = plates.breakout_lane(pos, dest, near, hull, phased or try_phase)
				if gap and (gap >= 120 or needs_phase or not (tr and tr.hold)) and plates.grid_ok(dest.x, dest.y, pos.z) then
					local score = gap + dist * 0.16
					if goal_d > 160 then score = score + (goal_d - fight.dist(goal.x, goal.y, dest.x, dest.y)) * 0.68 end
					if heading then score = score + math.cos(a - heading) * 86 end
					if not plates.grid_ok(dest.x + ux * 100, dest.y + uy * 100, pos.z) then score = score - 100 end
					candidates[#candidates + 1] = {dest = dest, score = score, requires_item = needs_phase and not phased}
				end
			end
		end
	end
	table.sort(candidates, function(a, b) return a.score > b.score end)
	for _, c in ipairs(candidates) do
		if not pinned and not c.requires_item and plates.breakout_safe(hero, pos, c.dest, hull, t) then return send(c.dest) end
	end
	if try_phase then
		for _, name in ipairs({"item_phase_boots", "item_spider_legs"}) do
			local item = NPC.GetItem(hero, name, false)
			if item and ext.in_main_slots(hero, item) and Ability.IsCastable(item, NPC.GetMana(hero) or 0)
				and not fight.item_buff_active(hero, item) then
				local opens = false
				for _, c in ipairs(candidates) do
					if c.requires_item and plates.breakout_safe(hero, pos, c.dest, hull, t) then opens = true break end
				end
				if not opens then return false, pinned end
				local accepted = Ability.CastNoTarget(item, false, ext.enabled(), true, TAG)
				run.phase_retry_at = t + 0.65
				if accepted ~= false then
					run.body_jam = nil
					run.breakout = {wait = t + 0.15, until_t = t + 0.2, room = run.encounter}
					run.last_move, run.flee_lock, run.breakout_try = nil, nil, nil
					set_task("breakout")
					return true
				end
			end
		end
	end
	return false, pinned or (tr ~= nil and tr.hold ~= nil)
end

function plates.make_gap(hero, pos, near, t, range, ready, swinging)
	if shared.dc_dodger_pending or t < (shared.dodge_until or 0) or NPC.IsStunned(hero)
		or fight.largo_active(hero) or spot.point_hazard(pos.x, pos.y) >= 0.8
		or (shared.danger_at and (shared.danger_at(pos.x, pos.y) or 0) >= 0.8) then return false end
	if fight.busy(hero) or swinging then return true end
	if fight_step(hero, near, true, true, {trapped = true, no_dash = true, local_defense = true, max_cp = 0.35}) then
		run.breakout = nil
		set_task("fight", "breakout_cast")
		return true
	end
	if not ready or NPC.HasState(hero, Enum.ModifierState.MODIFIER_STATE_DISARMED) then return false end
	local victim
	local reach = math.min(240, range - 6)
	for _, u in ipairs(near) do
		if u.npc and u.visible ~= false and not u.decoy and not u.prio_destroy and not u.attack_only
			and (u.hp or 0) > 0 and Entity.IsAlive(u.npc) and (u.x - pos.x) ^ 2 + (u.y - pos.y) ^ 2 <= reach ^ 2
			and clear_line(pos, Vector(u.x, u.y, pos.z)) and (not victim or u.hp < victim.hp) then victim = u end
	end
	if not victim then return false end
	local issued, _, redirected = ext.swing_order(hero, victim.npc, t, attack_point(hero))
	if issued ~= true or redirected then return issued ~= false end
	run.breakout = nil
	set_task("fight", "breakout_hit")
	return true
end

