	local function move(x, y, label, model)
		if (label == "kite" or label == "retreat" or label == "evade") and not (run.survive_boss or run.guard_zone
			or run.minigame or fight.brawl or exit_rush or door_left) and spot.point_hazard(hx, hy) < 0.25
			and plates.arc_cover(hero, units, t, math.huge, hp, false, true) then return true end
		set_task(label)
		run.swing = nil
		if NPC.IsStunned(hero) then return true end
		local a = math.atan(y - hy, x - hx)
		local mv = run.mv
		if not (mv and mv.a and math.abs(math.atan(math.sin(a - mv.a), math.cos(a - mv.a))) < math.rad(40)) then
			run.mv = {x = hx, y = hy, t = t, a = a}
		end
		run.mv.escape = (label == "retreat" or label == "evade" or label == "breakout") and hp <= 0.34 and (x - hx) ^ 2 + (y - hy) ^ 2 > 95 ^ 2
		run.spot = {x = x, y = y, until_t = t + 0.6}
		local dest = Vector(x, y, pos.z)
		if not plates.combat_move_active(hero, run.last_move, dest, t) then
			local issued, _, redirected, refusal = order(ORDER.DOTA_UNIT_ORDER_MOVE_TO_POSITION, nil, dest)
			if issued == true and not redirected then
				run.last_move = {pos = dest, attack = false, stamped = true, task = run.task, room = run.encounter, sent_t = t,
					stage = run.stage_start_at, revive = run.revived, until_t = t + 1, attack_target = focus and focus.npc}
				if model then return true, "sent" end
			elseif model then
				if redirected then return true, "redirect" end
				if issued == "kept" then return true, "active" end
				run.spot, run.mv = nil, nil
				return true, refusal or "order"
			end
		elseif model then
			return true, "active"
		end
		return true
	end

	local allow_mul = easy_pack and (careful and 1.25 or 1.55)
		or (boss_fight_mode and hp >= 0.45 + 0.03 * (shared.memory_level and shared.memory_level("boss") or 0) and (careful and 2.0 or 3.0))
		or (hp >= (careful and 0.82 or 0.78) and (careful and 1.15 or 1.30))
		or (hp >= 0.45 and (careful and 0.92 or 1.04))
		or (careful and 0.78 or (ranged or hp < 0.40) and 0.58 or 0.92)
	if has_sustain and hp >= 0.42 then allow_mul = allow_mul + (steady and 0.38 or 0.22) end
	local allowance = limit * allow_mul * bold
	run.care = (shared.memory_level and shared.memory_level("crowd") or 0)
	if run.care > 0 and (goal or exit_rush or door_left or run.guard_zone or run.minigame or run.survive_boss or fight.brawl
		or is_rooted or run.pack_stand == t or NPC.IsStunned(hero) or wants("StandOnPressurePlate")) then run.care = 0 end
	if not boss_fight_mode then allowance = allowance * (1 - 0.06 * run.care) end
	if t - (run.revived or -99) < 3 or evade then allowance = 0 end
	local blocked, ring_walls = 0, 0
	local close_u = {}
	for i = 1, #units do
		local u = units[i]
		local ux, uy = u.x - hx, u.y - hy
		local lim = 240 + (u.hull or 24)
		if ux * ux + uy * uy < lim * lim then close_u[#close_u + 1] = u end
	end
	local rcos, rsin = RING.cos, RING.sin
	for i = 1, #RING do
		local px, py = hx + rcos[i] * 150, hy + rsin[i] * 150
		local shut = not plates.grid_ok(px, py, pos.z) or plates.tree_blocked_pt(px, py, 62)
		if shut then
			ring_walls = ring_walls + 1
		else
			for j = 1, #close_u do
				local u = close_u[j]
				local dx, dy = px - u.x, py - u.y
				local lim = 90 + (u.hull or 24)
				if dx * dx + dy * dy < lim * lim then shut = true break end
			end
		end
		if shut then blocked = blocked + 1 end
	end
	local close_n, press = plates.pressure_ring(pos, units)
	if not ((goal and not (run.team_goal and goal_final == run.team_goal)) or exit_rush or door_left or retreat_hint or box_chaser or run.guard_zone or run.minigame or fight.brawl or wants("DefeatBoss")
		or spot.active or shared.dc_spotlight_active or shared.dc_dodger_pending or is_rooted or run.in_airlock or run.dialog
		or run.survive_boss or fight.lc_duel_live(hero, t) or (run.encounter or ""):find("^bonus_") or NPC.IsStunned(hero))
		and t >= (run.hazard_hold or 0) and t - (run.revived or -99) >= 3 and spot.resume_window(hero, t)
		and spot.point_hazard(hx, hy, t) < 0.25 and not (shared.danger_at and (shared.danger_at(hx, hy) or 0) > 0.25)
		and spot.wave_recover(hero, units, pos, target, t, hp, press, run.pack_stand == t, swinging, ready) then return true end
	local boxed = press >= 2 and (stuck_bodies or (ring_walls >= 3 and blocked >= 6)
		or (press >= 3 and blocked >= 8 and (ranged or hp < 0.75 or press >= 4)))
	trapped = is_rooted or (run.pack_stand ~= t and not field and not exit_rush and not is_tethered and not fight.brawl and boxed)
	if trapped then kiting_now, cast_max_cp = false, nil end
	run.dbg = (run.dbg or "") .. string.format(" allow %.1f shut %d%s%s", allowance, blocked, evade and " EVADE" or "", trapped and " TRAP" or "")

	local function shoot()
		set_task(goal and "to_exit" or "fight")
		local issued, _, redirected = ext.swing_order(hero, target.npc, t, point, units)
		if issued ~= true or redirected then return true end
		run.spot = nil
		run.mv = nil
		ext.satanic_step(hero, t, target)
		return true
	end

	if hp < 0.85 and not (is_rooted or exit_rush or fight.brawl or run.in_airlock or run.backstage_since
		or run.survive_boss or spot.active or shared.dc_spotlight_active or type(door_left) == "number" or pending_attack)
		and (left == nil or left > 12) and not NPC.HasModifier(hero, PLATE)
		and not (hp >= 0.45 and ((run.hw_arc and run.hw_arc.hero == hero and t >= run.hw_arc.last and t - run.hw_arc.last < 0.3)
		or (run._is_hoodwink and NPC.HasModifier(hero, "modifier_hoodwink_scurry_active") and fight.has_relic(hero, "conifer_caltrops")))) then
		local tight = trapped or evade or pinched or (run.flee_lock and t < run.flee_lock.t)
		if plates.grab_nearby_rune(hero, tight and 95 or 185, {regen = true, near = close_u}) then return true end
	end
	if run._is_troll and not (exit_rush or door_left or (goal and (pull or 0) >= 1.4) or retreat_hint or run.minigame or run.guard_zone or is_tethered
		or fight.brawl or spot.active or shared.dc_spotlight_active or shared.dc_dodger_pending or box_chaser or run.survive_boss)
		and t >= (shared.dodge_until or 0) and spot.troll_contact(hero, units, target, pos, range, t, hp, ranged, boxed) then return true end
	if not (exit_rush or is_rooted or fight.brawl or NPC.IsStunned(hero)) and run.pack_stand ~= t and not (field or is_tethered)
		and (boxed or (run.breakout and run.breakout.dest and t < run.breakout.until_t and press > 0)) then
		if boxed and spot.point_hazard(hx, hy) < 0.5 and plates.arc_cover(hero, units, t, math.huge, hp, true) then return true end
		if boxed and (NPC.GetUnitName(hero) or ""):find("gyrocopter", 1, true) and not (shared.dc_dodger_pending
			or spot.active or shared.dc_spotlight_active or fight.busy(hero)) and t >= (shared.dodge_until or 0)
			and spot.point_hazard(hx, hy) < 0.8 then
			if swinging then return true end
			local victim
			if ready and not NPC.HasState(hero, Enum.ModifierState.MODIFIER_STATE_DISARMED) then
				for _, u in ipairs(close_u) do
					if not u.prio_destroy and not u.attack_only and u.npc and Entity.IsAlive(u.npc)
						and fight.dist(hx, hy, u.x, u.y) <= range - 12 and clear_line(pos, Vector(u.x, u.y, pos.z))
						and (not victim or u.hp < victim.hp) then victim = u end
				end
			end
			local gcast = fight.gyro_breakout(hero, close_u, TAG, PILOT.spell_ok, victim ~= nil)
			if gcast then
				log("gyro breakout", gcast, "near", press)
				run.next_order = t + 0.05
				return true
			end
			if victim and (NPC.HasModifier(hero, "modifier_gyrocopter_flak_cannon") or blocked >= 10 or stuck_bodies or hp < 0.44) then
				local issued, _, redirected = ext.swing_order(hero, victim.npc, t, point, close_u)
				if issued == true and not redirected then
					run.breakout = nil
					set_task("fight")
					return true
				end
			end
		end
		if boxed and (NPC.GetUnitName(hero) or ""):find("crystal_maiden", 1, true)
			and (t >= (run.cm_unpin_after or 0) or t < (run.cm_unpin_after or 0) - 1)
			and t >= (shared.dodge_until or 0) and t >= (run.next_order or 0) and spot.point_hazard(hx, hy) < 0.8
			and not (shared.dc_dodger_pending or spot.active or shared.dc_spotlight_active or fight.busy(hero)) then
			run.cm_unpin_after = t + 0.18
			if fight_step(hero, close_u, true, true, {breakout = true, trapped = true, kiting = true, max_cp = 0.36}) then
				run.cm_unpin_after = t + 0.76
				run.breakout, run.body_jam = nil, nil
				return true
			end
		end
		if boxed and (NPC.GetUnitName(hero) or ""):find("largo", 1, true) and not shared.dc_dodger_pending and not fight.busy(hero)
			and not fight.largo_active(hero) and spot.point_hazard(hx, hy) < 0.8
			and fight_step(hero, units, true, true, {breakout = true, trapped = true, no_dash = true, max_cp = 0.35}) then
			run.breakout = nil
			return true
		end
		if trapped and run._is_sb and not is_rooted and plates.sb_flee(hero, pos, t) then return true end
		local moving, pinned = plates.breakout_step(hero, pos, close_n, t, retreat_hint or goal or anchor or goal_final, press,
			not (run._is_largo or NPC.HasState(hero, Enum.ModifierState.MODIFIER_STATE_DISARMED)))
		if moving then return true end
		if pinned and not (NPC.GetUnitName(hero) or ""):find("largo", 1, true)
			and plates.make_gap(hero, pos, close_n, t, range, ready, swinging) then return true end
	else
		run.breakout, run.body_jam = nil, nil
	end
	if pending_attack then return true end
	if ready and not (exit_rush or goal or door_left or trapped or is_tethered or run.guard_zone or fight.brawl or spot.active
		or shared.dc_spotlight_active or shared.dc_dodger_pending or NPC.IsStunned(hero) or fight.busy(hero))
		and t >= (shared.dodge_until or 0) and hp > 0.20 and (close_melee < 2 or hp >= 0.58) and spot.point_hazard(hx, hy, t) < 0.8
		and ((run.encounter or ""):find("lich_automaton", 1, true) or (target and target.name == "npc_dota_lich_ice_spire")) then
		local spire = spot.spire_shot(hero, pos, units, t, point)
		if spire and spot.boss_swing(hero, spire, t, point) then
			run.focus = spire.npc
			set_task("boss", "ice_spire")
			return true
		end
	end
	if ready and spot.resume_boss(hero, units, pos, target, t, hp, ranged, kiting_now, point,
		exit_rush or goal or trapped or is_tethered or run.guard_zone or fight.brawl or door_left or box_chaser or retreat_hint or run.survive_boss) then return true end
	local shield = not (drain or exit_rush or goal or fight.brawl or door_left or run.guard_zone or trapped or run.survive_boss
		or is_tethered or spot.active or shared.dc_spotlight_active or shared.dc_dodger_pending
		or (run.flee_lock and t < run.flee_lock.t) or (target and (target.prio_destroy or 0) > 1380))
		and hp >= 0.40 and t >= (shared.dodge_until or 0) and (wants("DefeatBoss") or run.encounter == "combat_4_pugna_automaton")
		and spot.point_hazard(hx, hy) < 0.25 and spot.ward_in_reach(hero, units, pos, range, t)
	if shield then
		target, run.focus = shield, shield.npc
		if not (evade or pinched) and spot.ward_shot(hero, units, pos, range, t, ready, point) then return true end
	end
	if not (shield or exit_rush or goal or fight.brawl or is_tethered or run.survive_boss or spot.active or shared.dc_spotlight_active
		or (run.flee_lock and t < run.flee_lock.t) or (target and (target.prio_destroy or 0) > 1180)) and hp >= 0.38
		and (wants("DefeatBoss") or (run.encounter or ""):lower():find("sven_automaton", 1, true)) then
		local orb, inside = spot.sven_shield(units, pos, range, t, is_rooted)
		if orb and (inside or not (boxed or stuck_bodies)) then
			shield, target, run.focus = orb, inside and orb or nil, orb.npc
			if not (evade or pinched) and spot.point_hazard(hx, hy, t) < 0.8 then
				return spot.shield_hit(hero, pos, orb, inside, range, t, ready, point, move)
			end
		end
	end
	if run._is_hoodwink and hp >= 0.45 and not (swinging or exit_rush or door_left or goal or run.guard_zone or run.minigame
		or fight.brawl or trapped or is_rooted or shield or (target and target.prio_destroy)
		or is_tethered or spot.active or shared.dc_spotlight_active or shared.dc_dodger_pending or run.survive_boss)
		and t >= (shared.dodge_until or 0) and not NPC.IsStunned(hero) then
		local dest = spot.caltrops_step(hero, units, pos, t)
		if dest then
			run.swing = nil
			set_task("kite")
			local last = run.last_move
			if not (last and last.pos and last.attack == false and (last.pos - dest):Length2D() < 55
				and t < (last.sent_t or 0) + 0.16) then move_to(dest, false) end
			if not run.hw_log or t >= run.hw_log or t < run.hw_log - 1 then
				run.hw_log = t + 0.65
				log(string.format("HW Scurry path=%.0f near=%.0f", run.hw_arc.path, nearest and fight.dist(hx, hy, nearest.x, nearest.y) or -1))
			end
			return true
		end
	end
	if not (trapped or is_rooted or exit_rush or shield) and hp > 0.42 and fight.aw_rune_spawn_t and t >= fight.aw_rune_spawn_t and t - fight.aw_rune_spawn_t < 7
		and plates.grab_nearby_rune(hero, field and 98 or kiting_now and 240 or 560, {in_spot = spot.active, avoid_mobs = true}) then return true end
	local tide = run.cleave and ready and target and not (kiting_now or goal or run.guard_zone or is_tethered
		or spot.active or run.survive_boss or shared.dc_spotlight_active or (run.flee_lock and t < run.flee_lock.t))
		and hp >= 0.40 and spot.point_hazard(hx, hy, t) < 0.8 and target.npc
	if not (shield or exit_rush or door_left or run.guard_zone or run.survive_boss or fight.brawl or trapped or shared.dc_spotlight_active
		or spot.active or shared.dc_dodger_pending or run.minigame or (target and target.prio_destroy))
		and t >= (shared.dodge_until or 0) and ext.light_satanic(hero, pos, t) then return true end
	if not (exit_rush or door_left or shield or kiting_now) and hp >= 0.42
		and spot.hit_shodo(hero, pos, units, target, range, ready, point, t, not (goal or is_rooted or is_tethered or trapped) and close_melee == 0) then return true end
	local volley = run.snap_physical and ext.snap_volley(hero, t)
	if volley and target and hp >= 0.48 and not (exit_rush or shield or run.survive_boss or run.minigame
		or shared.dc_dodger_pending or shared.dc_spotlight_active or spot.active or NPC.IsStunned(hero))
		and (not door_left or door_left > 1.5) and t >= (shared.dodge_until or 0)
		and spot.point_hazard(hx, hy, t) < 0.5 and (not kiting_now or hp >= 0.75)
		and (not goal or (pull or 0) < 1.4) then
		run.mv, run.spot, run.flee_lock = nil, nil, nil
		set_task("fight")
		if ready then ext.swing_order(hero, target.npc, t, point) end
		return true
	end
	if (not shield and attack_cast(nil, tide, volley, ready)) or pending_attack then return true end
	if run.pack_stand == t and not ranged and target and not shield and not fight.busy(hero) and not NPC.IsStunned(hero) and fight.can_strike(hero, target, 0.10) then
		run.focus = target.npc
		if not ready then return spot.hold_in_range(hero, t, true) end
		if ext.swing_order(hero, target.npc, t, point) == true then
			run.spot, run.mv = nil, nil
			set_task("fight", "frontline")
			return true
		end
	end
	if field and not shield and fight.volley_target(field, true) then
		run.mv, run.spot, run.flee_lock = nil, nil, nil
		set_task("fight", "magnetic_field")
		if ready or NPC.IsRunning(hero) then
			local issued, _, redirected = ext.swing_order(hero, field.npc, t, point, units)
			return issued == true and not redirected
		end
		return true
	end
	if not (exit_rush or is_rooted or NPC.HasState(hero, Enum.ModifierState.MODIFIER_STATE_TETHERED) or NPC.HasModifier(hero, "modifier_tidehunter_dead_in_the_water")
		or shield or (target and target.prio_destroy))
		and (spot.burst_pressure(t, hp) or (not trapped and not (ranged and run.pack_stand == t) and (hp < 0.49 + 0.02 * run.care or run.peel or box_chaser)))
		and spot.peel(hero, pos, units, close_u, t, hp, goal or anchor or goal_final or retreat_hint, retreat_hint ~= nil, nil,
			not trapped and box_chaser or nil) then return true end
	if run._is_largo and not (shield or exit_rush or door_left or trapped or run.guard_zone or fight.brawl or shared.dc_dodger_pending
		or is_tethered or NPC.IsStunned(hero) or (target and target.prio_destroy))
		and close_melee > 0 and (hp < 0.50 or (close_melee >= 2.5 and hp < 0.80) or (not ready and close_melee >= 2))
		and (hp < 0.50 or not ready or not target or fight.dist(hx, hy, target.x, target.y) > range + (target.hull or 24))
		and spot.largo_position(hero, units, pos, nil, anchor, t, hp, true) then return true end
	if shared.dc_dodger_native_active and shared.dc_spotlight_active and run._dodger then
		local dd = run._dodger
		local focus_sp = (not (target and target.prio_destroy) and boss_tgt and fight.volley_target(boss_tgt, true) and boss_tgt) or target or boss_tgt or nearest
		local hit
		if focus_sp and focus_sp.visible ~= false and focus_sp.npc then
			local action, dest = dd.spotlight_action(hero, focus_sp.x, focus_sp.y, focus_sp.npc)
			if action == "move" and dest and not is_rooted and not is_tethered then return move(dest.x, dest.y, "approach") end
			if action == "attack" then
				if not ready then
					set_task("fight")
					return true
				end
				hit = focus_sp
			end
		end
		if not hit and ready then
			for _, u in ipairs(units) do
				if u ~= focus_sp and fight.volley_target(u, true) and fight.dist(hx, hy, u.x, u.y) <= range + (u.hull or 24) - 8
					and dd.spotlight_action(hero, u.x, u.y, u.npc) == "attack" then
					hit = u
					break
				end
			end
		end
		if hit then
			set_task("fight")
			local issued, _, redirected = ext.swing_order(hero, hit.npc, t, point, units)
			if issued == true and not redirected then
				run.spot, run.mv = nil, nil
				ext.satanic_step(hero, t, hit)
			end
			return true
		end
		if dd.recentering then
			set_task("dc_dodge", "spotlight_entry")
			return true
		end
		if not dd.moving_light and NPC.IsRunning(hero) and t >= (run.light_stop_at or 0) then
			run.light_stop_at = t + 0.20
			order(ORDER.DOTA_UNIT_ORDER_HOLD_POSITION)
			run.last_move = nil
		end
		set_task("spotlight_in")
		return true
	end
	if not (ranged or exit_rush or door_left or goal or run.guard_zone or run.minigame or fight.brawl or evade or pinched or kiting_now
		or trapped or is_tethered or is_rooted or shield or prio_chase or (target and target.prio_destroy) or spot.active or shared.dc_spotlight_active
		or shared.dc_dodger_pending or boss_tgt or boss_fight_mode) and hp >= 0.55 and hero_key(hero):find("dark_seer", 1, true) then
		local dest = spot.seer_step(hero, units, pos, target, t, range, ready, spa)
		if dest then return move(dest.x, dest.y, "approach") end
	end
	if boss_fight_mode and boss_tgt and target ~= boss_tgt and not ranged and not spot.active and not shared.dc_spotlight_active
		and (spot.cog_first(boss_tgt) or (spot.resume_window(hero, t) and hp >= 0.55 and (boss_tgt.name or ""):find("_automaton$") and not kiting_now
			and close_melee <= 2.5 and (run.frontline or hero_key(hero):find("dark_seer", 1, true))
			and not (boss_tgt.boss_state and (boss_tgt.boss_state.enraged or (boss_tgt.boss_state.aura_r or 0) > 0 or (boss_tgt.boss_state.cast_r or 0) > 0))))
		and not (evade or pinched or is_tethered or is_rooted or prio_chase or (target and target.prio_destroy) or trapped or goal or run.guard_zone or run.coffin_tgt)
		and hp >= 0.35 and spot.point_hazard(hx, hy, t) < 0.8 and not shared.dc_dodger_pending and fight.boss_available(boss_tgt)
		and ext.boss_attack_safe(hero, boss_tgt, pos, hp, false) then
		local done = spot.melee_boss_step(hero, boss_tgt, target, pos, range, t, ready, point, units, move)
		if done ~= nil then return done end
	end
	if run.guard_zone and run.guard_zone == fight.lc_arena and not (evade or pinched or is_tethered or shared.dc_spotlight_active or (target and target.prio_destroy))
		and spot.point_hazard(hx, hy, t) < 0.8 then
		local done = spot.ring_step(hero, run.guard_zone, ring_focus or target, pos, range, t, hp, ranged, ready, point, units, is_rooted, move)
		if done ~= nil then return done end
	end
	if boss_tgt and not (exit_rush or evade or is_rooted or is_tethered or shared.dc_spotlight_active or (target and target.prio_destroy)
		or (run.flee_lock and t < run.flee_lock.t)) and hp >= 0.30 then
		local gx, gy = spot.finale_gap(hero, boss_tgt, units, pos, range, ranged, buffer, t)
		if gy then return move(gx, gy, "boss") elseif gx then return true end
	end
	if ready and target and target.prio_destroy and not exit_rush and (shared.dc_dodger_native_active or spot.point_hazard(hx, hy, t) < 1.1)
		and (is_tethered or not (evade or pinched) and hp >= 0.28 and not (hp < 0.55 and threatened > limit * 1.4)) then
		set_task("boss")
		run.spot, run.mv = nil, nil
		ext.swing_order(hero, target.npc, t, point, units)
		return true
	end
	local front, contact
	if boss_fight_mode and boss_tgt and not (fight.brawl or ranged or goal or evade or pinched or is_tethered or is_rooted or prio_chase or run.coffin_tgt
			or (target and target.prio_destroy) or spot.active or shared.dc_spotlight_active or (run.flee_lock and t < run.flee_lock.t))
		and ext.is_melee_brawler(hero) and hp >= 0.55 and t - (run.revived or -99) >= 3 and spot.point_hazard(hx, hy, t) < 0.8 then
		front, contact = spot.frontline_boss(units, hx, hy, range, t)
		if front and (contact or not trapped) then
			run.front_boss, run.front_until, run.focus = front.npc, t + 0.85, front.npc
			if contact then
				set_task("boss")
				if ready and ext.boss_attack_safe(hero, front, pos, hp, false) then spot.boss_swing(hero, front, t, point) end
				return true
			end
		else
			front = nil
		end
	end
	if boss_fight_mode and boss_tgt and target == boss_tgt and not prio_chase and not is_tethered and not evade and not pinched
		and spot.point_hazard(hx, hy) < 0.8 and add_threat <= limit * 0.75
		and ext.boss_attack_safe(hero, target, pos, hp, ranged)
		and not (ranged and spot.boss_ranged_close(boss_tgt, hx, hy, hp, range, hero)) then
		local native = shared.dc_dodger_native_active and run._dodger and run._dodger.boss_approach and not shared.dc_dodger_pending
		if ranged then
			local reach = math.max(1, range - (NPC.GetHullRadius(hero) or 24) - 8)
			local _, _, walk = spot.boss_ranged_gap(boss_tgt, hx, hy, hp, reach)
			if native and walk then
				local dest, turn = run._dodger.boss_approach(hero, boss_tgt, reach, run.boss_path)
				if dest and clear_line(pos, dest) and walkable(dest.x, dest.y, pos.z, hx, hy, t)
					and spot.point_hazard(dest.x, dest.y, t) < 0.8 then
					run.focus, run.boss_path = boss_tgt.npc, turn
					return move(dest.x, dest.y, "approach")
				end
			end
		else
			local dx, dy = boss_tgt.x - hx, boss_tgt.y - hy
			local d = math.sqrt(dx * dx + dy * dy)
			local reach = range + (boss_tgt.hull or 24) - 8
			if d > reach then
				local dest
				if native then
					local turn
					dest, turn = run._dodger.boss_approach(hero, boss_tgt, reach, run.boss_path)
					if turn then run.boss_path = turn end
				else
					local step = math.min(280, d - reach + 35)
					dest = Vector(hx + dx * step / d, hy + dy * step / d, pos.z)
				end
				if dest and clear_line(pos, dest) and walkable(dest.x, dest.y, pos.z, hx, hy, t)
					and spot.point_hazard(dest.x, dest.y, t) < 0.8 then
					run.focus = boss_tgt.npc
					return move(dest.x, dest.y, "approach")
				end
			end
		end
		if ready then
			run.boss_path = nil
			set_task("boss")
			run.spot, run.mv, run.flee_lock = nil, nil, nil
			spot.boss_swing(hero, target, t, point)
			return true
		end
		return spot.hold_in_range(hero, t)
	end
	if boss_fight_mode and boss_tgt and target == boss_tgt and not prio_chase and not is_tethered and not evade and not pinched
		and hp >= 0.25 and blocked < 9 and allowance > 0 and not goal
		and threatened <= allowance * 1.35 + (boss_tgt.threat or 0) then
		local ox, oy, hold = spot.boss_orbit_spot(boss_tgt, hx, hy, pos.z, units, buffer, range, ranged, t, ready)
		if ox then return move(ox, oy, "boss") end
		if hold then return true end
	end
	if pump and pump_target and not prio_chase and not evade and not pinched and not boss_near and (not (pump_target.big and spot.is_stage_boss(pump_target.npc, pump_target.name)) or ext.boss_attack_safe(hero, pump_target, pos, hp, ranged)) and not fight.largo_active(hero) then
		set_task(fight.brawl and "arena" or "boss")
		local issued, _, redirected = ext.swing_order(hero, pump_target.npc, t, point, units)
		if issued ~= true or redirected then return true end
		run.spot, run.mv = nil, nil
		return true
	end

	if trapped and not is_rooted and not fight.brawl and not NPC.IsStunned(hero) and not (target and target.prio_destroy) then
		local blk, cost
		local dmg = math.max(1, (NPC.GetMinDamage(hero) or 0) + (NPC.GetBonusDamage(hero) or 0))
		for _, u in ipairs(close_n) do
			local d = fight.dist(hx, hy, u.x, u.y)
			if not u.big and d <= math.min(185, range) + (u.hull or 24) and clear_line(pos, Vector(u.x, u.y, pos.z)) then
				local c = math.ceil((u.hp or 1000) / dmg) * 40 + d
				if not cost or c < cost then blk, cost = u, c end
			end
		end
		if blk then
			set_task("cornered")
			run.spot, run.mv, run.flee_lock = nil, nil, nil
			if ready then ext.swing_order(hero, blk.npc, t, point, units) end
			return true
		end
	end
	if hp < 0.35 and goal and (not evade or exit_rush) and blocked < 8
		and (threatened > allowance * 0.62 or blocked >= 5 or adjacent >= 2.3) then
		local bd = fight.dist(hx, hy, goal.x, goal.y)
		if bd > 140 then
			local gvec = Vector(goal.x, goal.y, pos.z)
			local ga = math.atan(goal.y - hy, goal.x - hx)
			if plates.clear_line_wide(pos, gvec, 22) and lane_cost(hx, hy, pos.z, ga, units, exit_rush) < 3.5 then
				run.spot = nil
				set_task(exit_rush and "backstage" or "to_exit")
				move_to(gvec, false)
				shared.kiting_until = t + 0.6
				return true
			end
		end
	end

	local here_haz = (shared.dc_dodger_native_active == true) and 0 or spot.point_hazard(hx, hy, t)
	if ready and target and hp >= 0.45 and here_haz < 0.45 and adjacent < 1 and (evade or kiting_now)
		and not (exit_rush or door_left or trapped or shield or shared.dc_dodger_pending or spot.active or shared.dc_spotlight_active
			or run.minigame or boss_tgt or fight.brawl)
		and t >= (shared.dodge_until or 0) and hero_key(hero):find("arc_warden", 1, true)
		and not NPC.HasState(hero, Enum.ModifierState.MODIFIER_STATE_DISARMED)
		and fight.dist(hx, hy, target.x, target.y) <= range - 15 and fight.volley_target(target, true)
		and clear_line(pos, Vector(target.x, target.y, pos.z)) and point + face_time(hero, target.npc) <= 0.50 then return shoot() end
	if target and ranged and hp >= 0.48 and adjacent == 0 and threatened <= allowance
		and not (goal or door_left or run.guard_zone or prio_chase or evade or pinched or trapped or is_tethered
			or run.minigame or run.flee_lock or boss_tgt or spot.active
			or shared.dc_dodger_pending or shared.dc_spotlight_active or target.closing)
		and (NPC.HasModifier(hero, "modifier_gyrocopter_flak_cannon")
			or NPC.HasModifier(hero, "modifier_gyrocopter_flak_cannon_dc")
			or fight.has_relic(hero, "gatling_core"))
		and not NPC.HasState(hero, Enum.ModifierState.MODIFIER_STATE_DISARMED)
		and fight.dist(hx, hy, target.x + (target.vx or 0) * 0.28, target.y + (target.vy or 0) * 0.28) <= range + (target.hull or 0)
		and spot.point_hazard(hx, hy, t) < 0.25 then
		if ready then return shoot() end
		if not NPC.IsRunning(hero) and run.last_shot and t >= run.last_shot and t - run.last_shot <= spa + 0.18 then
			set_task("fight")
			run.mv, run.spot = nil, nil
			return true
		end
	end
	if run.snap_physical and target and hp >= 0.58 and adjacent == 0 and threatened <= allowance and here_haz < 0.7
		and not (goal or door_left or run.guard_zone or prio_chase or evade or pinched or trapped or is_tethered or run.minigame or exit_rush or kiting_now
			or shared.dc_dodger_pending or shared.dc_spotlight_active or spot.active or run.survive_boss)
		and t >= (shared.dodge_until or 0) and spot.point_hazard(hx, hy, t) < 0.7 then
		if ready then return shoot() end
		if run.snap_target == target.npc and not NPC.IsRunning(hero) and not run.flee_lock then
			set_task("fight")
			run.mv, run.spot = nil, nil
			return true
		end
	end
	if ready and target and not evade and hp >= 0.50 and spot.point_hazard(hx, hy, t) < 0.45 and adjacent < limit * 1.55 and not target.decoy
		and not (exit_rush or door_left or shield or is_tethered or boss_tgt or spot.active or run.survive_boss or run.minigame or fight.brawl
			or run.guard_zone or shared.dc_dodger_pending or shared.dc_spotlight_active or NPC.IsStunned(hero))
		and t >= (shared.dodge_until or 0) and not NPC.HasState(hero, Enum.ModifierState.MODIFIER_STATE_DISARMED)
		and fight.dist(hx, hy, target.x, target.y) <= range + (target.hull or 24) - 10
		and point + face_time(hero, target.npc) <= 0.45 and clear_line(pos, Vector(target.x, target.y, pos.z))
		and ext.dodger_allows(hero, ORDER.DOTA_UNIT_ORDER_ATTACK_TARGET, target.npc) ~= false then
		local hit = run.cleave and hp >= 0.55 and fight.cleave_score(fight.tide_cone(hero, point), units, target, hx, hy) >= 14
			and ext.tide_swing(hero, target.npc, t, point, units)
		if not hit and (target.hits_to_kill or 9) <= 1 then hit = ext.swing_order(hero, target.npc, t, point, units) == true end
		if hit then
			set_task(goal and "to_exit" or "fight")
			run.spot, run.mv = nil, nil
			return true
		end
	end
	if trapped then run.flee_lock = nil end
	local lk = run.flee_lock
	if lk then
		local lk_boss_safe = true
		if boss_tgt then
			local d_lk_b = fight.dist(lk.x, lk.y, boss_tgt.x, boss_tgt.y)
			if d_lk_b < 380 and d_lk_b < fight.dist(hx, hy, boss_tgt.x, boss_tgt.y) - 40 then
				lk_boss_safe = false
			end
		end
		if lk_boss_safe and t < lk.t and not exit_rush and hp > lk.hp - 0.08 and fight.dist(hx, hy, lk.x, lk.y) > (lk.stop_d or 140)
			and walkable(lk.x, lk.y, pos.z, hx, hy) then
			if ranged and ready and target and here_haz < 0.8 and (
				(adjacent == 0 and hp >= 0.36)
				or (hp >= 0.52 and (t - (run.last_shot or 0)) >= 0.55)
			) then
				return shoot()
			end
			shared.kiting_until = t + 0.4
			run.dbg = (run.dbg or "") .. " commit"
			return move(lk.x, lk.y, lk.tag)
		end
		run.flee_lock = nil
	end
	if type(door_left) == "number" and anchor and not (exit_rush or goal or run.survive_boss
		or spot.active or shared.dc_spotlight_active or shared.dc_dodger_pending
		or evade or pinched or NPC.IsStunned(hero)) and t >= (shared.dodge_until or 0)
		and hp >= 0.40 and here_haz < 0.8 then
		if ready and target and door_left > point + face_time(hero, target.npc) + 0.25 then return shoot() end
		if not target and not ranged and not trapped and hp >= 0.48 and door_left > 2
			and t >= (shared.kiting_until or 0)
			and plates.door_intercept(hero, pos, anchor, units, door_left, t) then return true end
	end

	if not (trapped or exit_rush or is_rooted or (type(door_left) == "number") or NPC.HasModifier(hero, PLATE)) and hp > 0.30 and here_haz < 0.8
		and (left == nil or left > 12)
		and plates.grab_nearby_rune(hero, kiting_now and 180 or 420, {in_spot = spot.active and spot.best and ui.spotlight and ui.spotlight:Get(), avoid_mobs = kiting_now or close_melee > 0}) then return true end
	if is_rooted and ready and target then return shoot() end
	if ranged and run.pack_stand ~= t and not (trapped or boss_fight_mode or goal or exit_rush or is_rooted or is_tethered or door_left or run.guard_zone or run.minigame
		or run.survive_boss or spot.active or shared.dc_spotlight_active or shared.dc_dodger_pending or fight.brawl or prio_chase
		or target and target.prio_destroy or NPC.IsStunned(hero)) and t >= (shared.dodge_until or 0) and (left == nil or left > 12) then
		local wx, wy, gap = PILOT.wave_exit(units, pos, limit * bold * 2.5, t, exit_spot(hero), left)
		if wx and gap < 650 then
			if ready and target and gap > 330 then return shoot() end
			shared.kiting_until = t + 0.3
			return move(wx, wy, "kite")
		end
	end
	local angles, pack = {}, 0
	for _, u in ipairs(units) do
		if not u.ranged and fight.dist(hx, hy, u.x, u.y) < 650 then
			angles[#angles + 1] = math.atan(u.y - hy, u.x - hx)
			pack = pack + u.threat
		end
	end
	if not is_rooted and run.pack_stand ~= t and not (trapped and ready and target) and runs and pack > math.max(4, allowance * 2) and #angles >= 3 then
		table.sort(angles)
		local gap, mid = 0, 0
		for i, a in ipairs(angles) do
			local g = (angles[i % #angles + 1] - a) % (2 * math.pi)
			if g > gap then gap, mid = g, a + g / 2 end
		end
		if gap < math.rad(200) then
			local steer = goal or (anchor and (pull or 0) >= 0.45 and anchor) or nil
			local want = steer and math.atan(steer.y - hy, steer.x - hx)
			local dest_ref = goal_final or goal or anchor
			local d_now = dest_ref and fight.dist(hx, hy, dest_ref.x, dest_ref.y) or 0
			if exit_rush and want and dest_ref then
				local best, best_c
				local offs = hp > 0.30 and {0, -0.26, 0.26, -0.54, 0.54, -0.84, 0.84}
					or {0, -0.28, 0.28, -0.58, 0.58, -0.90, 0.90, -1.18, 1.18}
				for _, off in ipairs(offs) do
					local a = want + off
					local x, y = hx + math.cos(a) * 420, hy + math.sin(a) * 420
					local d_new = fight.dist(x, y, dest_ref.x, dest_ref.y)
					if walkable(x, y, pos.z, hx, hy) and (d_new < d_now - 30 or (hp <= 0.30 and d_new <= d_now + 60)) then
						local c = lane_cost(hx, hy, pos.z, a, units, true) + math.abs(off) * 1.9
							+ stuck_cost(hx, hy, x, y) + closed_cost(x, y, pos.z, true)
						if not best_c or c < best_c then best, best_c = {x = x, y = y}, c end
					end
				end
				if best then
					shared.kiting_until = t + 0.35
					run.dbg = run.dbg .. " exit-break"
					return move(best.x, best.y, "backstage")
				end
			else
				local want_w = goal and 1.15 or math.min(2.0, (pull or 0.4) * 0.95)
				local pre_gate_hold = (left ~= nil and left <= 14 and anchor ~= nil and d_now <= 950)
				local best, best_c
				for _, off in ipairs({0, -0.25, 0.25, -0.5, 0.5}) do
					if math.abs(off) < gap / 2 - 0.15 or off == 0 then
						local a = mid + off
						local x, y = hx + math.cos(a) * 450, hy + math.sin(a) * 450
						if walkable(x, y, pos.z, hx, hy) then
							local c = lane_cost(hx, hy, pos.z, a, units) + math.abs(off) + stuck_cost(hx, hy, x, y) + closed_cost(x, y, pos.z)
							if want then c = c + want_w * math.abs(math.atan(math.sin(a - want), math.cos(a - want))) end
							if ally_a then c = c + 0.6 * math.abs(math.atan(math.sin(a - ally_a), math.cos(a - ally_a))) end
							if pre_gate_hold then
								local d_new = fight.dist(x, y, dest_ref.x, dest_ref.y)
								if d_new > 820 then c = c + (d_new - 820) / 140 end
							end
							if not best_c or c < best_c then best, best_c = {x = x, y = y}, c end
						end
					end
				end
				if best then
					shared.kiting_until = t + 0.4
					run.dbg = run.dbg .. string.format(" gap %.0f", math.deg(gap))
					run.flee_lock = {x = best.x, y = best.y, tag = "breakout", t = t + 0.9, hp = hp}
					return move(best.x, best.y, "breakout")
				end
			end
		end
	end

	if ui.model_walks and ui.model_walks:Get() then
		local lx, ly
		local flees = (left == nil or left > 12) and PILOT.model_flees(hero, units, target or nearest, pos, t)
		local why = (exit_rush or door_left or run.in_airlock) and "exit" or goal and not flees and "goal"
			or ((evade and not flees) or shared.dc_dodger_pending or t < (shared.dodge_until or 0)) and "dodge"
			or (run.guard_zone or run.minigame or run.survive_boss or run.dialog or fight.brawl or spot.active or shared.dc_spotlight_active) and "room"
			or (trapped or is_rooted or is_tethered or NPC.IsStunned(hero)) and "stuck"
			or (shield or prio_chase or box_chaser or target and target.prio_destroy) and "focus"
			or (anchor and (pull or 0) >= 0.9) and "hold"
			or (hp < 0.2 or retreat_hint or t - (run.revived or -99) < 3) and "low"
			or t < (run.hazard_hold or 0) and "hazard" or nil
		if not why then lx, ly, why = PILOT.model_lead(hero, units, target or nearest, range, ready, pos, t, hp, careful) end
		if lx then
			local _, result = move(lx, ly, "reposition", true)
			if result == "sent" then
				run.model_walked = t
			else
				if result ~= "active" then run.model_walked = nil end
				why = result or "order"
			end
		end
		PILOT.model_tell(target or nearest, why, pos, t)
		if lx then return true end
	end
	local hug = boss_near
	if ranged then
		local reach_cap = range - (NPC.GetHullRadius(hero) or 24) - 150
		for _, u in ipairs(units) do
			if not u.ranged and fight.dist(hx, hy, u.x, u.y) < reach_cap then hug = true break end
		end
	end
	local one_hit = target and (target.hp or math.huge) <= (NPC.GetMinDamage(hero) or 0) + (NPC.GetBonusDamage(hero) or 0)
	local orb = ranged and hug and not boss_near
	local hold_fire = t < (run.no_shoot_until or 0) and t > (run.no_shoot_until or 0) - 0.8 and not one_hit
	if not exit_rush and trapped and ready and target then return shoot() end
	if not exit_rush then
		if evade then
			if ready and target and adjacent == 0 and threatened <= math.max(1.5, limit * 0.25) then return shoot() end
		elseif ready and target and blocked < 9 and not hold_fire and (orb and (adjacent == 0 or threatened <= allowance * 0.6 or one_hit) or not orb and (threatened <= allowance or (adjacent <= 2.2 and hp >= 0.4)
			or easy_pack
			or (steady and hp >= 0.36 and adjacent < limit * (brawler and 1.55 or 1.15))
			or (steady and brawler and has_sustain and hp >= 0.48 and adjacent < limit * 2.15)
			or (hp >= (careful and 0.56 or 0.45) and adjacent < limit * 0.65)
			or (hp >= 0.4 and adjacent < limit * (ext.is_melee_brawler(hero) and 1.85 or 0.85) and attack_buff_up(hero)))) then return shoot() end
	end

	if hug and buffer then buffer = buffer + 80 end
	if #units == 1 and not units[1].big and not units[1].hero then allowance = allowance * 1.5 end
	if threatened > allowance then
		shared.kiting_until = t + 0.4
	end
	local near_d_ret = nearest and fight.dist(hx, hy, nearest.x, nearest.y) or math.huge
	local safe_far_low = (not evade) and (not pinched) and (not exit_rush) and adjacent == 0 and here_haz < 0.8 and hp < 0.35 and near_d_ret > 520
	if not is_rooted and (not safe_far_low) and (threatened > allowance or (ranged and blocked >= 7 and threatened > 0) or (hug and threatened >= 1.2 and not exit_rush) or (not exit_rush and here_haz >= 0.8)) then
		local boss_anchor = (boss_fight_mode and boss_tgt and hp >= 0.35 and not goal and not anchor) and Vector(boss_tgt.x, boss_tgt.y, pos.z) or nil
		local eff_pull = goal and pull or (anchor and pull or (boss_anchor and (hp >= 0.45 and 0.65 or 0.30) or 0.04))
		local x, y, here_c, best_c, mx, my = best_spot(hx, hy, pos.z, units, buffer, goal or anchor or boss_anchor, eff_pull, ally)
		local hug_need = (here_haz >= 0.8 and 0.20) or ((hug and not evade) and 0.18 or nil)
		local base_need = evade and 0.25 or (pinched and 0.24 or (easy_pack and 0.85 or ((hp < 0.35 and adjacent == 0) and 0.70 or 0.45)))
		if here_c - best_c > (hug_need or base_need) then
			local retreat_from_exit = false
			local dest = exit_rush and (goal_final or goal) or (goal or goal_final or anchor)
			local pinned_low = (not exit_rush) and (blocked >= 6 or hp < 0.32)
			local guard_exit = (not pinned_low) and dest ~= nil and (
				(goal ~= nil and (exit_rush or (left ~= nil and left <= 18 and hp >= 0.20) or (corridor_push and easy_pack and hp >= 0.62)))
				or (goal == nil and left ~= nil and left <= 12 and hp >= 0.30)
			)
			if guard_exit then
				local d_now = fight.dist(hx, hy, dest.x, dest.y)
				local d_new = fight.dist(x, y, dest.x, dest.y)
				local pad_d = exit_rush and -25 or 65
				if d_new > d_now + pad_d and (hp > 0.08 or d_now < 2200) then
					retreat_from_exit = true
				end
			end
			if not retreat_from_exit and boss_anchor and hp >= 0.25 then
				local max_boss_r = math.max(range + 420, 860)
				local d_b_now = fight.dist(hx, hy, boss_anchor.x, boss_anchor.y)
				local d_b_new = fight.dist(x, y, boss_anchor.x, boss_anchor.y)
				if d_b_new > max_boss_r and d_b_new > d_b_now + 60 then
					retreat_from_exit = true
				end
			end
			if not retreat_from_exit and not ranged and not evade and not exit_rush and hp >= 0.36 and here_haz < 0.8 and (not pinched or adjacent == 0) then
				local ref_u = target or nearest
				if ref_u then
					local melee_leash = range + (ref_u.hull or 24) + 85
					local d_u_now = fight.dist(hx, hy, ref_u.x, ref_u.y)
					local d_u_new = fight.dist(x, y, ref_u.x, ref_u.y)
					if (d_u_new > melee_leash and d_u_new > d_u_now + 45) or (adjacent == 0 and d_u_new > d_u_now + 40) then
						retreat_from_exit = true
					end
				end
			end
			if not retreat_from_exit then
				if hp < 0.4 then run.no_shoot_until = t + 0.7 end
				if evade and not trapped then run.flee_lock = {x = x, y = y, tag = "evade", t = t + 0.9, hp = hp}
				elseif hp <= 0.22 and not (trapped or exit_rush) then
					run.flee_lock = {x = x, y = y, tag = "retreat", t = t + 0.44, hp = 0, stop_d = 105}
				end
				return move(x, y, evade and "evade" or hp < 0.4 and "retreat" or "kite")
			end
		end
		if (not trapped or not ready or not target) and (evade or (ranged and threatened > allowance)) and mx and not exit_rush
			and (blocked >= 6 or hp < 0.36 or (ranged and not ready) or not (goal and left ~= nil and left <= 18 and hp >= 0.20)) then
			if evade and not trapped then run.flee_lock = {x = mx, y = my, tag = "evade", t = t + 0.55, hp = hp} end
			return move(mx, my, evade and "evade" or "kite")
		end
	end
	if not exit_rush and ready and target and not hold_fire then return shoot() end
	if hold_fire and not goal and not exit_rush then return true end

