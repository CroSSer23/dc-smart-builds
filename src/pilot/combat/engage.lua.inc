local function combat_step(hero, units, goal, pull, anchor, goal_final, exit_rush, door_left, retreat_hint)
	if not PILOT.loaded(hero) or not Entity.IsAlive(hero) then return true end
	local t = now()
	if PILOT.yielding(t) or t < (run.next_order or 0) then return true end
	local after_dodge = run.task == "dodge_ext" or run.task == "dodge_manual" or run.task == "dodge"
	local valid
	for i, u in ipairs(units) do
		local ok, present = false, false
		if u.npc then ok, present = pcall(Entities.Contains, u.npc) end
		if not ok or not present then
			valid = valid or {table.unpack(units, 1, i - 1)}
		elseif valid then
			valid[#valid + 1] = u
		end
	end
	units = valid or units
	run.guard_zone = nil
	if #units == 0 then return false end
	local pos = Entity.GetAbsOrigin(hero)
	local enc_b = (run.encounter or ""):lower()
	if (ui.debug and ui.debug:Get()) then
		if enc_b:find("boss", 1, true) or enc_b:find("king", 1, true) or enc_b:find("ringmaster", 1, true)
			or enc_b:find("cogliacci", 1, true) or enc_b:find("puppet", 1, true)
			or wants("DefeatBoss") or (spot.boss ~= nil) then
			boss_dump(hero)
		end
	end
	local hx, hy = pos.x, pos.y
	if not exit_rush and not (shared.dc_dodger_native_active and shared.dc_spotlight_active)
		and spot.active and spot.best and ui.spotlight and ui.spotlight:Get()
		and not spot.point_inside(hx, hy, 40) then
		if run._is_snapfire and ext.kisses_stop(hero, t) then return true end
		local sl = spot.best
		local sm = run.spot_mv
		local px, py = hx, hy
		if sm and t < (sm.rot_until or 0) then
			local ra = math.atan(hy - sl.y, hx - sl.x) + sm.rot * math.pi / 2
			px, py = sl.x + math.cos(ra) * sl.r * 0.5, sl.y + math.sin(ra) * sl.r * 0.5
		end
		local dest = spot.safe_point_in(sl, px, py, pos.z, t)
		if sm and t - sm.t > 2 then
			sm.x, sm.y, sm.t = hx, hy, t
		elseif sm and t - sm.t >= 0.8 then
			if fight.dist(hx, hy, sm.x, sm.y) < 60 and t >= (sm.rot_until or 0) then
				sm.rot = (sm.rot or 0) % 3 + 1
				sm.rot_until = t + 2
				log("spotlight stuck, rotating", tostring(sm.rot), string.format("me %.0f,%.0f d %.0f r %.0f", hx, hy, fight.dist(hx, hy, sl.x, sl.y), sl.r or 0))
			end
			sm.x, sm.y, sm.t = hx, hy, t
		elseif not sm then
			run.spot_mv = {x = hx, y = hy, t = t, rot = 0}
		end
		if dest and (dest - pos):Length2D() > 55 then
			run.jl("j_spot", 1.0, string.format("me %.0f,%.0f d %.0f r %.0f", hx, hy, fight.dist(hx, hy, sl.x, sl.y), sl.r or 0))
			set_task("spotlight_in")
			run.swing = nil
			run.spot = nil
			local dv = Vector(dest.x, dest.y, pos.z)
			local issued, _, redirected = order(ORDER.DOTA_UNIT_ORDER_MOVE_TO_POSITION, nil, dv)
			if issued ~= true or redirected then return true end
			run.last_move = {pos = dv, attack = false, until_t = t + 1}
			return true
		end
	end
	local hp = fight.combat_health(hero, hp_frac(hero))
	local ranged = NPC.IsRanged(hero)
	if hp < 0.39 and not fight.brawl then units = spot.guard_eggs(units, pos, hp) end
	local careful = DC_COMBAT.careful() == true
	run.standoff = ranged
	run.snap_physical = ranged and not fight.brawl and hero_key(hero):gsub("_dc$", "") == "snapfire"
	run.cleave = hero_key(hero):find("kunkka", 1, true) ~= nil and not exit_rush and not fight.brawl
	local range = (NPC.GetAttackRange(hero) or 150) + (NPC.GetAttackRangeBonus(hero) or 0) + (NPC.GetHullRadius(hero) or 24)
	size_up(units, hero)
	local ally = ally_anchor(hero, hx, hy)
	run.party_shape, run.party_t = nil, t
	if ally and not fight.brawl and not exit_rush and not spot.active and hp > 0.4 then
		run.party_shape = TEAM.formation(hero, units)
	end
	local ally_a = ally and fight.dist(hx, hy, ally.x, ally.y) > 500 and math.atan(ally.y - hy, ally.x - hx) or nil
	local cur_tk = run.task
	if exit_rush then
		set_task("backstage")
	elseif goal and goal_final and goal_final == run.team_goal then
		set_task("regroup")
	elseif goal then
		if cur_tk ~= "evade" and cur_tk ~= "breakout" and cur_tk ~= "kite" and cur_tk ~= "cornered" then
			set_task("to_exit")
		end
	elseif (cur_tk ~= "boss" and cur_tk ~= "breakout" and cur_tk ~= "evade" and cur_tk ~= "kite" and cur_tk ~= "retreat" and cur_tk ~= "cornered" and cur_tk ~= "approach" and cur_tk ~= "hold" and cur_tk ~= "pickup" and cur_tk ~= "reposition")
		or ((cur_tk == "kite" or cur_tk == "evade" or cur_tk == "retreat" or cur_tk == "breakout") and NPC.IsAttacking(hero)) then
		set_task("fight")
	end
	local steer_goal = goal or (anchor and (pull or 0) >= 0.75 and anchor) or nil
	if steer_goal then shared.goal = {x = steer_goal.x, y = steer_goal.y, until_t = t + 2} end
	if not goal then run.goal_stuck = nil end

	local mv = run.mv
	local is_rooted = NPC.HasState(hero, Enum.ModifierState.MODIFIER_STATE_ROOTED) == true
	local is_tethered = plates.tethered(hero)
	if after_dodge or is_tethered or is_rooted then run.mv, mv = nil, nil elseif plates.recheck_escape(hero, hx, hy, t) then mv = nil end
	if mv and t - mv.t > 0.65 then
		if fight.dist(hx, hy, mv.x, mv.y) < 45 and (ext.foreign_t or -99) < mv.t and not hero_restricted(hero) and not NPC.HasModifier(hero, "modifier_axe_berserkers_call") and not NPC.HasModifier(hero, "modifier_legion_commander_duel") and not (run.last_cast_t and run.last_cast_t > mv.t and run.last_cast_t <= t) then
			local cx, cy = hx + math.cos(mv.a) * 90, hy + math.sin(mv.a) * 90
			local bodies = false
			for _, u in ipairs(units) do
				if fight.dist(cx, cy, u.x, u.y) < 160 then bodies = true break end
			end
			local dirs = {}
			for _, d in ipairs(run.stuck_dirs or {}) do
				if t < d.until_t then dirs[#dirs + 1] = d end
			end
			dirs[#dirs + 1] = {a = mv.a, until_t = t + (bodies and 2.5 or 6)}
			run.stuck_dirs = dirs
			local walls = {}
			for _, w in ipairs(run.walls or {}) do
				if t < w.until_t and #walls < 80 then walls[#walls + 1] = w end
			end
			local keep = t + (bodies and 10 or 45)
			walls[#walls + 1] = {x = cx, y = cy, until_t = keep}
			if not bodies then
				learn_wall_cell(cx, cy, 35)
				learn_wall_cell(hx + math.cos(mv.a + 0.52) * 85, hy + math.sin(mv.a + 0.52) * 85, 30)
				learn_wall_cell(hx + math.cos(mv.a - 0.52) * 85, hy + math.sin(mv.a - 0.52) * 85, 30)
			else
				run.body_trapped_until = t + 2.0
				run.body_trapped_pos = {x = hx, y = hy}
			end
			run.walls = walls
			run.spot = nil
			log("stuck going", string.format("%.0f%s", math.deg(mv.a), bodies and " (bodies)" or " (wall)"))
		end
		run.mv = nil
	end
	if fight.lc_duel_live(hero, t) and not (exit_rush or shared.dc_dodger_pending or spot.active or shared.dc_spotlight_active) then
		run.focus = fight.lc_duel.npc
		set_task("fight", "duel")
		return true
	end

	local ring_focus = ext.formation_focus(hero, units, pos, hp, t, exit_rush or (goal and (pull or 0) >= 1.4), range)
	if run.guard_zone and not (is_tethered or exit_rush or (type(door_left) == "number" and door_left < 3))
		and spot.legion_guard(hero, ring_focus, pos, t, hp, range, is_rooted) then return true end
	if run.guard_zone and not goal and fight.dist(hx, hy, run.guard_zone.x, run.guard_zone.y) > run.guard_zone.r - 115 then
		goal, pull = Vector(run.guard_zone.x, run.guard_zone.y, pos.z), 1.3
	end
	local finish = not (goal and (pull or 0) >= 1.4 or exit_rush or door_left or run.guard_zone or run.minigame or fight.brawl or wants("DefeatBoss")
		or spot.active or shared.dc_spotlight_active or shared.dc_dodger_pending) and ext.elite_finish(hero, units, pos, range)
	local drain = (wants("DefeatBoss") or run.encounter == "combat_4_pugna_automaton")
		and not (exit_rush or door_left or goal or run.guard_zone or fight.brawl or shared.dc_dodger_pending)
		and spot.drain_target(hero, units, t)
	if drain then finish = drain end
	local shot_time = not (exit_rush or door_left or run.guard_zone or run.minigame or fight.brawl or wants("DefeatBoss")
		or spot.active or shared.dc_spotlight_active or shared.dc_dodger_pending or (goal and (pull or 0) >= 1.4)
		or run.swing or run._is_bex or run.cleave or run.snap_physical or run._is_sniper or run.survive_boss) and t or nil
	local target = finish or target_in_range(hero, units, hx, hy, range, pos.z, goal or exit_rush, shot_time)
	local boss_tgt, boss_chase, target_ir = nil, nil, target
	do
		local boss_sc = math.huge
		for _, u in ipairs(units) do
			local st, bd = u.boss_state, fight.dist(hx, hy, u.x, u.y)
			u.rage_flank = ranged and u.boss_prof and u.boss_prof.life_stealer and st and st.enraged
				and (st.cast_r or 0) == 0 and (st.aura_r or 0) == 0 and range + (u.hull or 48) >= 410
				and __require("assets.dc_hazard").ls_flank(bd, u.fdot_me, u.closing, hp)
			if u.big and PILOT.visible(u) and spot.is_boss_unit(u.name, u.npc) then
				local sc = bd + ((st and st.enraged and not u.rage_flank and bd <= (st.extra_r or 0)) and -240 or 0)
				if sc < boss_sc then boss_tgt, boss_sc = u, sc end
			end
		end
	end
	local cog_add
	run.coffin_tgt = nil
	if not goal and not exit_rush and not drain and not run.survive_boss and hp >= 0.45 and not fight.brawl and not PILOT.yielding(t) then
		local touch, rescue_score = false, nil
		for _, m in ipairs(units) do
			if not m.decoy and not m.ranged and fight.dist(hx, hy, m.x, m.y) < (m.reach or 150) + 95 then touch = true break end
		end
		if not touch then
			for _, u in ipairs(units) do
				if u.decoy and (u.name or ""):find("summon_box", 1, true) and PILOT.visible(u) and t >= (run.boss_block_until or 0) and not spot.is_bad_target(u.npc, t) then
					local ok, score = PILOT.coffin_ok(hero, hx, hy, u, units, t)
					if ok and (not rescue_score or score < rescue_score) then run.coffin_tgt, rescue_score = u, score end
				end
			end
		end
		local box = run.coffin_tgt
		if box then
			if fight.dist(hx, hy, box.x, box.y) <= range + (box.hull or 24) then target, target_ir = box, box
			else target, boss_chase = nil, box end
		end
	end
	local cog = boss_tgt and (boss_tgt.name or ""):find("cogliacci", 1, true)
	if cog and not goal and not exit_rush and not run.survive_boss and t >= (run.cog_wheels_until or 0)
		and not run.coffin_tgt and not (target and target.prio_destroy) then
		local best = 0
		for _, u in ipairs(units) do
			if u ~= boss_tgt and not u.big and not u.decoy and PILOT.visible(u) and fight.hittable(u.npc) then
				local d = fight.dist(hx, hy, u.x, u.y)
				local hits = u.hits_to_kill or math.huge
				if d <= range + (u.hull or 24) and (hits <= 2 or (d < 300 and d <= (u.reach or 150) + 55))
					and (d <= 185 or clear_line(pos, Vector(u.x, u.y, u.z or pos.z))) then
					local score = (hits <= 2 and 2 or 0) + (u.threat or 0) + 1 / (1 + d)
					if score > best then target, target_ir, best, cog_add = u, u, score, true end
				end
			end
		end
		if best == 0 and hp >= 0.45 and fight.dist(hx, hy, boss_tgt.x, boss_tgt.y) <= range + (boss_tgt.hull or 24)
			and fight.hittable(boss_tgt.npc) and (ranged or clear_line(pos, Vector(boss_tgt.x, boss_tgt.y, boss_tgt.z or pos.z))) then
			target, target_ir = boss_tgt, boss_tgt
		end
	end
	local prio_chase = not (goal or exit_rush or drain or run.survive_boss or run.coffin_tgt or fight.brawl) and hp >= 0.28
		and spot.prio_out(units, target, hx, hy, range, t) or nil
	if prio_chase and prio_chase.name == "npc_dota_pugna_nether_ward" and target and target == boss_tgt and (target.name or ""):find("pugna", 1, true) then target, target_ir = nil, nil end
	if boss_tgt and target ~= boss_tgt and not run.coffin_tgt and not drain then
		local adds_in = 0
		if target and fight.dist(hx, hy, boss_tgt.x, boss_tgt.y) > range + (boss_tgt.hull or 24) + 400 then
			for _, u in ipairs(units) do
				if u ~= boss_tgt and not u.big and not u.decoy and PILOT.visible(u) and fight.dist(hx, hy, u.x, u.y) <= range + (u.hull or 24) then adds_in = adds_in + 1 end
			end
		end
		local why = (prio_chase or target and target.prio_destroy) and "prio" or cog_add and "add" or adds_in >= 3 and "adds" or goal and "goal" or exit_rush and "rush" or run.survive_boss and "survive"
			or hp < 0.45 and "hp" or not spot.is_reachable(pos, boss_tgt) and "unreach"
			or t < (run.boss_block_until or 0) and "block" or not PILOT.visible(boss_tgt) and "vis"
			or spot.is_bad_target(boss_tgt.npc, t) and "bad" or fight.dist(hx, hy, boss_tgt.x, boss_tgt.y) > 2400 and "far" or nil
		if not why then
			boss_chase = boss_tgt
			if target then
				run.jl("j_boss_pri", 2, string.format("%s over %s hp %.2f n %d", (NPC.GetUnitName(boss_tgt.npc) or "?"):gsub("^npc_dota_", ""),
					(NPC.GetUnitName(target.npc) or "?"):gsub("^npc_dota_", ""), hp, #units))
			end
			target = nil
		else
			run.jl("j_boss_gate", 2, why, string.format("hp %.2f n %d", hp, #units))
		end
	end
	local nearest = fight.nearest(hx, hy, units)
	if nearest and nearest.decoy and nearest ~= run.coffin_tgt then
		local real = {}
		for _, u in ipairs(units) do
			if not u.decoy or u == run.coffin_tgt then real[#real + 1] = u end
		end
		nearest = fight.nearest(hx, hy, real) or (fight.dist(hx, hy, nearest.x, nearest.y) <= 1200 and nearest or nil)
	end
	if not boss_chase and not boss_tgt and not prio_chase and not ranged and not goal and not exit_rush and hp >= 0.45 and t >= (run.boss_block_until or 0)
		and not (target and (target.hero or (target.name or ""):find("pie_catapult", 1, true))) then
		for _, u in ipairs(units) do
			if (u.name or ""):find("pie_catapult", 1, true) and PILOT.visible(u) and spot.is_reachable(pos, u)
				and not spot.is_bad_target(u.npc, t) and fight.dist(hx, hy, u.x, u.y) <= 1400 then
				boss_chase, target = u, nil
				break
			end
		end
	end
	local focus = target or boss_chase or prio_chase or nearest
	local pf = not goal and not boss_chase and not prio_chase and not drain and ext.formation_focus(hero, units, pos, hp, t, exit_rush, range)
	if pf then
		focus = pf
		if fight.dist(hx, hy, pf.x, pf.y) <= range + (pf.hull or 24) + 20 then target = pf elseif not target then nearest = pf end
	end
	local pick = run.hand_target
	if pick and (t < pick.t or t - pick.t > 3) then run.hand_target, pick = nil, nil end
	if pick and not (goal or exit_rush or drain or run.survive_boss or fight.brawl or prio_chase or finish or (target and target.prio_destroy)) and hp >= 0.45 then
		for _, u in ipairs(units) do
			if u.npc == pick.npc and not u.decoy and PILOT.visible(u) and fight.hittable(u.npc)
				and fight.dist(hx, hy, u.x, u.y) <= range + (u.hull or 24) and clear_line(pos, Vector(u.x, u.y, u.z or pos.z)) then
				target, focus, boss_chase = u, u, nil
				break
			end
		end
	end
	local enc_t = run.encounter or ""
	local cog_t = enc_t == "combat_15_cogliacci" or enc_t == "combat_16_cogliacci_transformed" or enc_t:find("ringmaster", 1, true) ~= nil
	local box_chaser = ranged and cog_t and not (fight.brawl or run.minigame or run.guard_zone or goal or exit_rush
		or door_left or spot.active or shared.dc_spotlight_active or shared.dc_dodger_pending or run.survive_boss)
		and t >= (shared.dodge_until or 0) and spot.box_chaser(hero, units, pos, range) or nil
	if box_chaser then target, focus, boss_chase = box_chaser, box_chaser, nil end
	if run._is_troll and not (goal or exit_rush or door_left or run.guard_zone or run.minigame or fight.brawl or boss_chase or box_chaser
		or finish or (pf and not cog_t) or (target and target.prio_destroy)) then
		local sticky = fight.troll_focus(hero, units, run.focus, cog_t)
		if sticky then
			if fight.can_strike(hero, sticky, 0.10) and clear_line(pos, Vector(sticky.x, sticky.y, pos.z)) then
				target = sticky
			elseif cog_t then
				target, boss_chase = nil, sticky
			end
			focus = target or sticky
		end
	end
	run.focus = focus and focus.npc
	if focus and focus.npc ~= run.j_focus then
		run.j_focus = focus.npc
		run.j_focus_nm = (NPC.GetUnitName(focus.npc) or "?"):gsub("^npc_dota_", "")
		run.jl("j_target", 0.3, run.j_focus_nm, string.format("hp %.0f d %.0f n %d", Entity.GetHealth(focus.npc) or 0, fight.dist(hx, hy, focus.x, focus.y), #units),
			target and "in_range" or "nearest", exit_rush and "rush" or (goal and "to_exit" or "fight"))
	end
	if focus then run.last_move = run.last_move or {} run.last_move.attack_target = focus.npc end
	if sustain(hero) then return true end
	local close_melee = 0
	for _, u in ipairs(units) do
		local d = fight.dist(hx, hy, u.x, u.y)
		if not u.rage_flank and not u.ranged and not u.prio_destroy and not u.caster_boss and d < u.reach + 95 then close_melee = close_melee + u.threat end
	end
	if run.body_trapped_pos and fight.dist(hx, hy, run.body_trapped_pos.x, run.body_trapped_pos.y) > 80 then
		run.body_trapped_until, run.body_trapped_pos = nil, nil
	end
	local stuck_bodies = run.body_trapped_until ~= nil and t < run.body_trapped_until and close_melee >= 1.8
	local trapped = false
	local kiting_now = box_chaser ~= nil or exit_rush or (hp < (careful and 0.72 or 0.64) and close_melee > 0) or close_melee > engage_limit(hero, hp) * (careful and 0.65 or 0.78) or t < (shared.kiting_until or 0)
	if kiting_now and not exit_rush and not box_chaser and hp >= 0.35 and fight.aw_hold and fight.aw_hold(hero, units) and not (shared.danger_at and (shared.danger_at(hx, hy) or 0) > 0) then kiting_now = false end
	local field = hero_key(hero):find("arc_warden", 1, true) and not (exit_rush or door_left or is_tethered or run.guard_zone or run.minigame
		or run.survive_boss or fight.brawl or (goal and (pull or 0) >= 1.4) or shared.dc_dodger_pending or spot.active
		or shared.dc_spotlight_active or box_chaser or finish) and spot.field_target(hero, units, target, pos, range, shot_time, t) or nil
	if field then target, kiting_now = field, false end
	local cast_max_cp = exit_rush and 0.22 or ((kiting_now and close_melee >= 2.5 and hp < 0.50) and 0.28 or nil)
	local snap_physical = run.snap_physical
	local function attack_cast(cap, tide, volley, ready_now)
		local mv = kiting_now or cap ~= nil
		local mcp = cap and math.min(cap, cast_max_cp or cap) or cast_max_cp
		local snap = snap_physical and target ~= nil and hp >= 0.58 and not (exit_rush or kiting_now or shared.dc_dodger_pending
			or shared.dc_spotlight_active or spot.active or run.survive_boss) and now() >= (shared.dodge_until or 0) and spot.point_hazard(hx, hy) < 0.7
		if snap and not ready_now and run.anim then
			mcp = math.min(mcp or 2, math.max(0, run.anim.t + attack_interval(hero) - t - 0.15))
		end
		local solo = not (exit_rush or trapped or spot.active or is_tethered) and #units == 1
			and ext.boss_attack_safe(hero, target, pos, hp, ranged) and spot.point_hazard(hx, hy) < 0.8
		return fight_step(hero, units, mv, true, {kiting = mv, max_cp = mcp, exit_rush = exit_rush, trapped = trapped, no_dash = is_rooted or is_tethered or exit_rush, chain_escape = mv and not spot.active,
			boss_uptime = solo, next_attack_in = solo and run.anim and math.max(0, run.anim.t + attack_interval(hero) - t) or 0,
			snap_in_range = snap or nil, snap_shot = (snap and (ready_now or volley or (mcp or 2) < 0.10)) or nil,
			snap_volley = volley or nil, tide = tide or nil})
	end

	if run._is_largo and fight.largo_active(hero) then
		run.swing, run.anim, run.last_shot = nil, nil, nil
		if run.last_move and run.last_move.attack_target then run.last_move = nil end
		if fight_step(hero, units, false, true, {kiting = exit_rush or close_melee > 0, no_dash = true, exit_rush = exit_rush}) then return true end
		if is_rooted or is_tethered or NPC.IsStunned(hero) then return true end
		if exit_rush and goal then set_task("to_exit") walk_to(goal) return true end
		return spot.largo_position(hero, units, pos, goal, anchor, t, hp)
	end
	local spa, point = attack_interval(hero), attack_point(hero)
	local swinging, ready = ext.attack_clock(hero, t, hx, hy, range, spa)
	local pending_attack = swinging and hp > 0.2
	if finish and t >= (shared.dodge_until or 0) and hp >= 0.35 and not NPC.IsStunned(hero)
		and not NPC.HasState(hero, Enum.ModifierState.MODIFIER_STATE_DISARMED)
		and not is_tethered
		and not fight.busy(hero) and not fight.largo_active(hero)
		and spot.point_hazard(hx, hy, t) < 0.8 and (not shared.danger_at or (shared.danger_at(hx, hy) or 0) < 0.8) then
		if swinging then return true end
		if ready then
			local issued, _, redirected = ext.swing_order(hero, finish.npc, t, point)
			if issued == true and not redirected then
				run.breakout = nil
				set_task("fight", drain and "interrupt_drain" or "finish_elite")
				log(drain and "interrupt drain" or "elite finish", finish.name, "hp", Entity.GetHealth(finish.npc), "d", math.floor(fight.dist(hx, hy, finish.x, finish.y)))
				return true
			end
		end
	end

	local left = phase_left()
	local limit = engage_limit(hero, hp)
	if not (exit_rush or drain or is_tethered or shared.dc_dodger_pending or spot.active or shared.dc_spotlight_active or door_left
		or (goal and (pull or 0) >= 1.4) or run.guard_zone or run.minigame or run.survive_boss or fight.brawl)
		and hp >= (close_melee > 0 and 0.5 or 0.35) and t >= (shared.dodge_until or 0)
		and not NPC.IsStunned(hero) and not NPC.HasState(hero, Enum.ModifierState.MODIFIER_STATE_DISARMED) and not fight.busy(hero)
		and spot.point_hazard(hx, hy, t) < 0.8 and (not shared.danger_at or (shared.danger_at(hx, hy) or 0) < 0.8) then
		local ally, ally_hp = spot.hammer_ally(hero, pos, range, t)
		if ally and swinging and run.swing and run.swing.target == ally then return true end
		if ally and ready and not swinging then
			local summons = fight.summon_focus
			local issued, _, redirected = ext.swing_order(hero, ally, t, point)
			fight.summon_focus = summons
			if issued == true and not redirected then
				fight.spear_order(hero, nil, t, 0)
				run.hammer.shots = run.hammer.shots + 1
				run.breakout = nil
				set_task("fight", "hammer_heal")
				log("hammer heal", NPC.GetUnitName(ally), string.format("hp %.2f charges %d", ally_hp, run.hammer.n))
				return true
			end
		end
	end
	local hlvl = NPC.GetCurrentLevel(hero) or 1
	local bold = careful and 0.98 or 1.24
	local has_sustain = (NPC.GetItem(hero, "item_bloodstone", true) ~= nil)
		or (NPC.GetItem(hero, "item_satanic", true) ~= nil)
		or (NPC.GetItem(hero, "item_voodoo_mask", true) ~= nil)
		or (NPC.GetItem(hero, "item_morbid_mask", true) ~= nil)
		or (NPC.GetItem(hero, "item_vladmir", true) ~= nil)
		or (NPC.GetItem(hero, "item_eternal_shroud", true) ~= nil)
		or (NPC.GetItem(hero, "item_crimson_guard", true) ~= nil)
		or (NPC.GetItem(hero, "item_dc_vermillion_robe", true) ~= nil)
		or (NPC.GetItem(hero, "item_ristuls_devotion", true) ~= nil)
		or (NPC.GetItem(hero, "item_berserkers_sabatons", true) ~= nil)
		or spot.melee_leech(hero)
	local boss_fight_mode = (wants("DefeatBoss") or (not wants("Survive") and ((spot.boss ~= nil and spot.is_stage_boss(spot.boss))
		or (boss_tgt ~= nil and spot.is_stage_boss(boss_tgt.npc, boss_tgt.name))))) and not run.survive_boss and not exit_rush
	if boss_fight_mode then run.party_shape = nil end
	if boss_fight_mode and boss_tgt and not steer_goal then
		shared.goal = {x = boss_tgt.x, y = boss_tgt.y, until_t = t + 1.5}
	end
	local corridor_push = (not boss_fight_mode) and (left == nil) and (goal ~= nil) and hp >= (careful and 0.62 or 0)
	for _, u in ipairs(units) do
		local ud = fight.dist(hx, hy, u.x, u.y)
		if ud <= 165 then
			u.los_me = true
		elseif ud <= 1150 then
			u.los_me = clear_line(pos, Vector(u.x, u.y, pos.z))
		else
			u.los_me = false
		end
	end
	local melee_near, htk_sum, htk_n, close_big, creep_n = 0, 0, 0, 0, 0
	for _, u in ipairs(units) do
		local ud = fight.dist(hx, hy, u.x, u.y)
		if ud < 720 then
			if not u.ranged and ud < 640 then
				melee_near = melee_near + u.threat * (ud > 360 and 0.45 or 1.0) * ((u.los_me or ud <= 185) and 1 or 0.18)
			end
			if (u.big or u.hero) and ud < 460 and (u.los_me or ud <= 220) then close_big = close_big + 1 end
			if not u.big and not u.hero then
				if ud < 560 and (u.los_me or ud <= 200) then creep_n = creep_n + 1 end
				if u.hits_to_kill then
					htk_sum = htk_sum + math.min(u.hits_to_kill, 20)
					htk_n = htk_n + 1
				end
			end
		end
	end
	local avg_htk = htk_n > 0 and (htk_sum / htk_n) or 9
	local round_n = shared.round_num
	local early_stage = (round_n == nil) or (round_n <= 4)
	local pack_over = melee_near > limit * 2.05
		or (creep_n >= 9 and melee_near > limit * 1.35 and hp < 0.85)
	local easy_pack = (not boss_fight_mode) and close_big == 0 and hp >= (careful and 0.64 or 0.56) and not pack_over
		and (avg_htk <= (careful and 3.4 or 4.5) or (hlvl <= 10 and hp >= 0.62) or (corridor_push and hp >= 0.64 and avg_htk <= 6.5)
			or (early_stage and avg_htk <= 6.0 and creep_n >= 2))

	local buffer
	if ranged then
		if easy_pack then
			buffer = 22 + 95 * (1 - hp)
		elseif hp >= 0.72 then
			buffer = 38 + 160 * (1 - hp)
		else
			buffer = 60 + 220 * (1 - hp)
		end
	elseif hp < 0.3 then
		buffer = 140
	end
	if careful and buffer then buffer = buffer + 45 end
	if buffer and not fight.brawl and ui.exp_tactics and ui.exp_tactics:Get() then buffer = buffer * ext.diff_cfg().buffer end
	local adjacent = 0
	for _, u in ipairs(units) do
		local adj_r, st = u.big and (u.reach + 30) or math.min(u.reach + 30, 320), u.boss_state
		if ranged and boss_fight_mode and st and (not st.enraged or u.rage_flank) and (st.cast_r or 0) == 0 and (st.aura_r or 0) == 0
			and not u.ranged and u.boss_prof and u.boss_prof.style == "melee" then
			adj_r = math.min(adj_r, (NPC.GetAttackRange(u.npc) or 150) + (u.hull or 48) + (NPC.GetHullRadius(hero) or 24) + 65)
		end
		if not u.ranged and fight.dist(hx, hy, u.x, u.y) < adj_r then adjacent = adjacent + u.threat end
	end
	local tank = not ranged and Entity.GetMaxHealth(hero) >= 1400
	local runs = not tank or hp < 0.35
	local steady, brawler = not ranged and not careful, false
	if steady then
		local cfg = ui.exp_tactics and ui.exp_tactics:Get() and ext.diff_cfg() or ext.DIFF_TABLE[1]
		brawler = ext.is_melee_brawler(hero)
		tank = ext.is_true_tank(hero, cfg)
		runs = not tank or hp < cfg.tank_run
		if not tank and hp < (cfg.tank_ehp > 1800 and not brawler and 0.44 or 0.36) and not easy_pack and melee_near > limit * 2.6 * bold then
			buffer = math.max(buffer or 0, 55)
		end
	elseif not ranged and not tank and hp < 0.52 and not easy_pack and melee_near > limit * 1.8 * bold then
		buffer = math.max(buffer or 0, 85)
	end
	local outlook = ui.smart_fight and ui.smart_fight:Get() and not (goal or exit_rush or retreat_hint or fight.brawl or run.guard_zone or run.minigame or is_tethered)
		and PILOT.outlook(hero, units, target or nearest, pos, t, hp, avg_htk, boss_fight_mode) or nil
	local late_crowd = (not boss_fight_mode) and (not easy_pack) and left ~= nil and left < 16
		and hp < (careful and 0.78 or 0.76) and melee_near > limit * (careful and 2.0 or 2.1) * bold
	local overwhelm = melee_near > limit * (careful and (boss_fight_mode and 5.2 or 3.6) or 3.8) * bold
		and (hp < (careful and 0.78 or attack_buff_up(hero) and adjacent == 0 and 0.48 or 0.76) or adjacent >= limit * 0.85)
	if boss_fight_mode and not careful then
		overwhelm = melee_near > limit * 5.4 * bold and ((creep_n >= 4 and hp < (brawler and 0.52 or 0.65)) or hp < 0.34
			or (adjacent >= limit * (brawler and 1.85 or 1.45) and hp < (brawler and 0.48 or 0.60)))
	end
	if steady then
		late_crowd = not boss_fight_mode and not easy_pack and left ~= nil and left < 16
			and hp < (brawler and 0.44 or 0.54) and melee_near > limit * (brawler and 3.4 or 2.8) * bold
		if brawler and not boss_fight_mode then
			overwhelm = melee_near > limit * 5.4 * bold and (hp < (has_sustain and 0.42 or 0.48)
				or (adjacent >= limit * (has_sustain and 1.95 or 1.65) and hp < (has_sustain and 0.54 or 0.62)))
		elseif not boss_fight_mode then
			overwhelm = melee_near > limit * 4.6 * bold and (hp < 0.52 or (adjacent >= limit * 1.45 and hp < 0.72))
		end
	end
	local evade = (runs and (overwhelm or late_crowd)) or run.survive_boss or (outlook ~= nil and outlook.leave and not is_rooted)
		or (not (exit_rush or is_rooted or is_tethered or run.guard_zone or prio_chase or target and target.prio_destroy or fight.brawl) and PILOT.clown_swarm(units, hx, hy, hp))
	prio_chase = not evade and prio_chase
	if evade then buffer = math.max(buffer or 0, (steady and 120 or 180) + 150 * (1 - hp)) end
	local pinched = (adjacent >= 1.4 and hp < 0.58) or (adjacent >= 2.1 and hp < (careful and 0.78 or 0.76)) or (close_melee > limit * 1.05 and hp < 0.30)
	if steady then
		pinched = (adjacent >= (brawler and 4.2 or 3.2) and hp < (brawler and 0.36 or 0.42)) or (adjacent >= (brawler and 6 or 4.6) and hp < (brawler and 0.46 or 0.54))
			or (close_melee > limit * (brawler and 1.65 or 1.35) and hp < 0.28)
	end
	if pinched then
		buffer = math.max(buffer or 0, steady and 130 + 110 * (1 - hp) or 235 + 165 * (1 - hp))
		shared.kiting_until = t + 0.5
	end
	prio_chase = not pinched and prio_chase
	run.pack_stand = nil
	if not goal and not exit_rush and not retreat_hint and not fight.brawl and not run.survive_boss
		and not is_rooted and not run.in_airlock and not run.dialog and not NPC.IsStunned(hero)
		and not (run.encounter or ""):find("^bonus_") and t >= (run.hazard_hold or 0)
		and t - (run.revived or -99) >= 3 and spot.point_hazard(hx, hy) < 0.25
		and not (door_left or run.guard_zone or run.minigame or (wants("DefeatBoss") and not (outlook and outlook.stand)) or spot.active or shared.dc_spotlight_active or shared.dc_dodger_pending)
		and not fight.lc_duel_live(hero, t)
		and t >= (shared.dodge_until or 0) and t >= (run.manual_until or 0)
		and (not shared.danger_at or (shared.danger_at(hx, hy) or 0) <= 0.25)
		and ((outlook and outlook.stand) or (not ranged and PILOT.pack_contact(hero, units, pos, target, t, hp)) or PILOT.veil_stand(hero, units, target, t, hp)) then
		evade, pinched, buffer, kiting_now = false, false, nil, false
		shared.kiting_until = t
		run.breakout, run.body_jam, run.pack_stand = nil, nil, t
	end
	if exit_rush and buffer then
		if hp < 0.30 then
			buffer = buffer * 1.15
		else
			buffer = buffer * (hp > 0.45 and 0.48 or 0.68)
		end
	elseif boss_fight_mode and buffer then
		buffer = buffer * ((hp < 0.45) and (careful and 0.85 or 0.75) or (careful and 0.78 or 0.55))
	elseif corridor_push and buffer and hp >= 0.58 then
		buffer = buffer * 0.65
	end
	local threatened, add_threat = 0, 0
	if buffer then
		if boss_fight_mode then fight.i3_unit_intent({hero = hero, units = units}) end
		for _, u in ipairs(units) do
			local d = fight.dist(hx, hy, u.x, u.y)
			if not u.ranged then
				local eff_lim
				local st = u.boss_state
				if u.big and boss_fight_mode and not u.on_me and not u.closing and not (st and st.enraged) then
					eff_lim = math.max(u.aoe_r or 0, (u.hull or 48) + 220) + math.min(buffer, 140)
				else
					eff_lim = u.reach + buffer + (u.big and (boss_fight_mode and hp >= 0.40 and 20 or 80) or 0)
				end
				if ranged and boss_fight_mode and u.boss_prof and u.boss_prof.style == "melee"
					and st and (st.cast_r or 0) == 0 and (st.aura_r or 0) == 0 then
					if st.enraged and not u.rage_flank then
						if (st.extra_r or 0) > 0 then eff_lim = math.min(eff_lim, st.extra_r) end
					elseif not u.closing and hp >= 0.30 then
						eff_lim = math.min(eff_lim, range + (u.hull or 48) - 15)
					end
				end
				if d < eff_lim then
					local mw = (u.los_me or d <= 185) and 1.0 or 0.15
					threatened = threatened + u.threat * mw
					if not u.big then add_threat = add_threat + u.threat * mw end
				end
			elseif ranged and (u.caster or u.threat >= 2) and u.los_me and d < math.min(u.reach, 740) then
				threatened = threatened + u.threat * 0.5
				if not u.big then add_threat = add_threat + u.threat * 0.5 end
			end
		end
	end
	local pump = (fight.brawl and hp >= 0.55)
		or (boss_fight_mode and hp >= 0.45 + 0.03 * (shared.memory_level and shared.memory_level("boss") or 0)
			and (Entity.GetHealth(hero) or 0) > 1.6 * ((t - (run.burst_t or -99) < 10) and (run.burst_v or 0) or 0))
	local pump_target = target
	if pump_target and pump_target.decoy and boss_tgt and pump_target ~= run.coffin_tgt then pump_target = boss_tgt end
	local boss_near = false
	if ranged then
		for _, u in ipairs(units) do
			if u.big and not u.ranged and fight.dist(hx, hy, u.x, u.y) < u.reach + 20 then boss_near = true break end
		end
	end
	run.dbg = string.format("n %d tgt %s near %.0f threat %.1f %s pack %d htk %.1f %s", #units,
		target and NPC.GetUnitName(target.npc):gsub("^npc_dota_", "") or "-",
		nearest and fight.dist(hx, hy, nearest.x, nearest.y) or 0, threatened, ready and "R" or "-",
		creep_n, avg_htk, pack_over and "OVER" or (early_stage and "early" or "late"))

