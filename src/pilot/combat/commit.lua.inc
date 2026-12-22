	local dest_commit = goal_final or goal
	local d_commit = dest_commit and fight.dist(hx, hy, dest_commit.x, dest_commit.y) or math.huge
	if goal and hp >= 0.30 and not evade and (exit_rush or d_commit <= 950) then
		walk_to(goal_final or goal, false)
		return true
	end
	if goal then
		local dest_goal = goal_final or goal
		if not evade and run.walk_detour and t < run.walk_detour.until_t and (dest_goal - pos):Length2D() > 140 then
			set_task("to_exit")
			walk_to(dest_goal, false)
			return true
		end
		local gs = run.goal_stuck
		if not gs or fight.dist(hx, hy, gs.x, gs.y) > 85 or t < (shared.dodge_until or 0) + 0.5 then
			run.goal_stuck = {x = hx, y = hy, t = t, tries = 0}
			gs = run.goal_stuck
		elseif t - gs.t > 2.2 and not NPC.IsStunned(hero) and (dest_goal - pos):Length2D() > 260 then
			gs.x, gs.y, gs.t, gs.tries = hx, hy, t, (gs.tries or 0) + 1
			run.path, run.last_move, run.spot = nil, nil, nil
			local blocker, bd
			for _, u in ipairs(units) do
				local ud = fight.dist(hx, hy, u.x, u.y)
				if ud < 200 and u.visible ~= false and clear_line(pos, Vector(u.x, u.y, pos.z)) and (not bd or ud < bd) then
					blocker, bd = u, ud
				end
			end
			if blocker and ready and not fight.largo_active(hero) then
				set_task("to_exit")
				local issued, _, redirected = ext.swing_order(hero, blocker.npc, t, point, units)
				if issued ~= true or redirected then return true end
				return true
			end
			if gs.tries >= 2 then
				local base_a = math.atan(goal.y - hy, goal.x - hx)
				local sign = (gs.tries % 2 == 0) and 1 or -1
				local detour_pt = nil
				for _, off in ipairs({sign * 1.2, -sign * 1.2, sign * 1.8}) do
					local sx, sy = hx + math.cos(base_a + off) * 260, hy + math.sin(base_a + off) * 260
					if walkable(sx, sy, pos.z, hx, hy) then
						detour_pt = plates.nudge_center(Vector(sx, sy, pos.z))
						break
					end
				end
				detour_pt = detour_pt or pick_skirt_detour(pos, dest_goal, sign)
				if detour_pt then
					detour_pt = plates.nudge_center(detour_pt)
					run.walk_detour = {goal = dest_goal, pt = detour_pt, side = sign, until_t = t + 1.9, chk_x = pos.x, chk_y = pos.y, chk_t = t}
					log("corridor unstuck sidestep", gs.tries)
					return move(detour_pt.x, detour_pt.y, "to_exit")
				end
			end
			set_task("to_exit")
			walk_to(dest_goal, true)
			return true
		end
		if not evade and threatened <= allowance * 0.90 and (hp > 0.25 or (pull or 0) >= 1.5) and (dest_goal - pos):Length2D() > 140 then
			set_task("to_exit")
			walk_to(dest_goal, target == nil and #units > 0 and #units < 8 and (pull or 0) < 1.8)
			return true
		end
		local x, y, here_c, best_c, mx, my = best_spot(hx, hy, pos.z, units, buffer or 0, goal, pull)
		local dest_keep = goal or goal_final
		local d_keep_now = fight.dist(hx, hy, dest_keep.x, dest_keep.y)
		local d_keep_new = fight.dist(x, y, dest_keep.x, dest_keep.y)
		if here_c - best_c > 0.30 and d_keep_new <= d_keep_now + 65 then return move(x, y, evade and "evade" or "to_exit") end
		if not evade and (hp > 0.25 or (pull or 0) >= 1.5) and (dest_goal - pos):Length2D() > 140 then
			set_task("to_exit")
			walk_to(dest_goal, target == nil and #units > 0 and #units < 8 and (pull or 0) < 1.8)
			return true
		end
		if evade and mx then return move(mx, my, "evade") end
		return true
	end

	local is_boss_stage = wants("DefeatBoss") or spot.boss ~= nil
	local _, any_good, chase_pool = spot.filter_reachable(pos, units, t, hero)
	local cands = {}
	if target and not prio_chase or evade then chase_pool = {} end
	for _, u in ipairs(chase_pool) do
		local ud = fight.dist(hx, hy, u.x, u.y)
		local same_lane = ud <= 160 or clear_line(pos, Vector(u.x, u.y, pos.z))
		local sc = 0
		if run.progress and fight.dist(run.progress.goal.x, run.progress.goal.y, u.x, u.y) < 125 then sc = sc - 100 end
		if u.decoy then sc = sc + (u == run.coffin_tgt and -1800 or 2600) end
		if u.prio_destroy and ud <= 2100 then sc = sc - 2800 - math.max(0, u.prio_destroy - 1100)
		elseif is_boss_stage and u.big and spot.is_boss_unit(u.name, u.npc) then sc = sc - (same_lane and 1600 or 900)
		elseif is_boss_stage and u.big and same_lane then sc = sc - 550 end
		if u.ranged and not u.prio_destroy and ud < 1000 and same_lane then sc = sc - 250 end
		if anchor and not u.ranged then
			sc = sc + 0.8 * math.max(0, fight.dist(anchor.x, anchor.y, u.x, u.y) - 900)
		end
		if not u.decoy or u == run.coffin_tgt then
			cands[#cands + 1] = {u = u, sc = sc, ud = ud, lane = same_lane, rough = sc + ud + (same_lane and 0 or 900)}
		end
	end
	table.sort(cands, function(a, b) return a.rough < b.rough end)
	local keep = run.chase_keep
	if keep and (t >= keep.until_t or t < keep.until_t - 30) then keep, run.chase_keep = nil, nil end
	local probes = 0
	local function eff_score(c)
		if c.eff then return c.eff end
		local d_eff = c.ud
		if not c.lane then
			if any_good and probes < 2 and c.ud < 2200 then
				probes = probes + 1
				local ok_p, plen = plates.path_ok(pos, Vector(c.u.x, c.u.y, pos.z))
				d_eff = ok_p and math.max(c.ud, plen) + 150 or c.ud + 1800
			else
				d_eff = c.ud + 1800
			end
		end
		c.eff = c.sc + d_eff
		return c.eff
	end
	local best_u, best_score, keep_c
	for i = 1, #cands do
		local c = cands[i]
		if keep and c.u.npc == keep.npc then keep_c = c end
		if i <= 6 then
			local s = eff_score(c)
			if not best_u or s < best_score then best_u, best_score = c.u, s end
		end
	end
	if best_u and keep_c and keep_c.u ~= best_u and eff_score(keep_c) <= best_score + math.max(120, math.abs(best_score) * 0.2) then
		best_u, best_score = keep_c.u, keep_c.eff
	end
	if best_u then
		if not keep or keep.npc ~= best_u.npc then run.chase_keep = {npc = best_u.npc, until_t = t + 2.5}
		else keep.until_t = t + 2.5 end
	end
	nearest = front or best_u or nearest
	if boss_chase then
		local in_pool = false
		for _, u in ipairs(chase_pool) do if u.npc == boss_chase.npc then in_pool = true break end end
		if in_pool then
			nearest = boss_chase
		else
			target, boss_chase = target_ir, nil
			run.boss_block_until = t + 3
		end
	end
	local function step_into_spotlight()
		if spot.best then
			local edge = spot.safe_point_in(spot.best, nearest.x, nearest.y, pos.z, t)
			if edge and (edge - pos):Length2D() > 52 then
				return move(edge.x, edge.y, "spotlight_in")
			end
		end
		set_task("spotlight_in")
		return true
	end
	if not target and nearest and hp < 0.28 and threatened == 0 and not evade and is_boss_stage then
		local drop, info = nearest_pickup(hero, 1800, {fast = true, safe_only = true, heal_priority = true, heal_only = true, hp_thresh = 0.62, include_physical = true})
		if drop and info and (not spot.active or spot.point_inside(info.pos.x, info.pos.y, 44)) and plates.approach_pickup(hero, drop, info, 3.2) then return true end
	end
	local min_chase_hp = nearest and nearest.caster_boss and threatened == 0 and here_haz < 0.8 and 0
		or is_boss_stage and ranged and adjacent == 0 and boss_tgt and not (boss_tgt.on_me or boss_tgt.closing or (boss_tgt.boss_state and boss_tgt.boss_state.enraged)) and 0.12
		or (threatened == 0 and (ranged or is_boss_stage)) and ((ranged or has_sustain) and 0.14 or 0.20)
		or (is_boss_stage and not run.survive_boss and 0.28 or 0.40)
	if (not target or prio_chase) and nearest and hp >= min_chase_hp and not evade then
		if spot.active and not spot.point_inside(nearest.x, nearest.y, 44) then
			return step_into_spotlight()
		end
		local d = fight.dist(hx, hy, nearest.x, nearest.y)
		local margin = (nearest.name or ""):find("cogliacci", 1, true) and (ranged and 45 or 28) or 85
		local stop = math.max(0, range + (nearest.hull or 24) - margin)
		if ranged and boss_fight_mode and nearest.boss_prof and nearest.boss_prof.style == "melee" then
			local st = nearest.boss_state
			stop = range + (nearest.hull or 48) - 32
			if nearest.rage_flank then stop = math.max(stop, 402) end
			if st and st.enraged and not nearest.rage_flank and (st.extra_r or 0) > stop then
				stop = st.extra_r + 15
				if d <= stop + 30 and d >= st.extra_r then return spot.hold_in_range(hero, t) end
			end
		end
		local nvec = Vector(nearest.x, nearest.y, nearest.z or pos.z)
		if d > stop + 30 or (ranged and not target and d > stop and d > range + (nearest.hull or 24)) then
			local f = (d - stop) / d
			local tx, ty = hx + (nearest.x - hx) * f, hy + (nearest.y - hy) * f
			if anchor and (pull or 0) >= 0.9 then
				local cur_ad = fight.dist(hx, hy, anchor.x, anchor.y)
				local dst_ad = fight.dist(tx, ty, anchor.x, anchor.y)
				if door_left or (dst_ad > cur_ad + 45 and ((pull or 0) >= 1.15 or dst_ad > 420)) then
					if cur_ad > 220 then
						set_task("to_exit")
						walk_to(anchor, false)
					else
						set_task("hold")
					end
					return true
				end
			end
			local dest = Vector(tx, ty, nearest.z or pos.z)
			if spot.active and not spot.point_inside(tx, ty, 44) then
				return step_into_spotlight()
			end
			local a = run.combat_approach
			local yielded = math.max(shared.dodge_until or 0, shared.cog_until or 0, ext.wr_released or 0)
			local resumed = after_dodge or yielded > 0 and (not a or a.seen < yielded)
			if resumed or not a or a.npc ~= nearest.npc or t < a.seen or t - a.seen > 1.2 then
				a = {npc = nearest.npc, x = hx, y = hy, since = t}
				run.combat_approach = a
				run.progress, run.last_move = nil, nil
				if resumed then
					run.walk, run.walk_direct, run.walk_detour = nil, nil, nil
					run.path, run.nav_stick, run.mv, run.spot = nil, nil, nil, nil
				end
			end
			a.seen = t
			local ok, restricted = pcall(hero_restricted, hero)
			if not ok or restricted or t < (run.hazard_hold or 0) then
				a.since, run.progress = t, nil
				return true
			end
			if fight.dist(hx, hy, a.x, a.y) >= 40 or (run.last_cast_t or 0) > a.since then
				a.x, a.y, a.since = hx, hy, t
			elseif t - a.since >= 0.85 then
				run.jl("j_approach_retry", 0.8, string.format("stall %.2f distance %.0f", t-a.since, fight.dist(hx, hy, tx, ty)))
				a.since, a.route_until = t, t + 1.6
				run.path, run.nav_stick, run.last_move, run.mv = nil, nil, nil, nil
			end
			if not is_boss_stage and not prio_chase and not spot.active and (pull or 0) < 0.9 and d > range + 100 and ui.ported_extra:Get() then
				local lane = plates.approach_lane(hero, pos, nvec, anchor, t)
				if lane then
					set_task("approach", "detour")
					move_to(lane, false)
					return true
				end
			else
				run.lane_watch = nil
			end
			local dir_blocked = false
			if run.stuck_dirs then
				local ga = math.atan(ty - hy, tx - hx)
				for _, sd in ipairs(run.stuck_dirs) do
					if t < sd.until_t and math.abs(math.atan(math.sin(ga - sd.a), math.cos(ga - sd.a))) < 0.72 then
						dir_blocked = true
						break
					end
				end
			end
			if stalled(pos, nvec, 3.0, not is_boss_stage and "fight") then
				if boss_chase and nearest == boss_chase and #units > 1 then
					if nearest == run.coffin_tgt then spot.mark_bad_target(nearest.npc, t, 6) end
					run.boss_block_until = t + 2.5
					run.progress, run.walk_direct = nil, nil
					return true
				end
				if #units > 1 or not (nearest.big and spot.is_boss_unit(nearest.name, nearest.npc)) then
					spot.mark_bad_target(nearest.npc, t, 8)
					run.progress, run.walk_direct = nil, nil
					return true
				end
				if dir_blocked or plates.path_hits_walls({nvec}, t, pos) then
					set_task("approach")
					walk_to(nvec, false)
					return true
				end
				run.walk_direct = {goal = nvec, until_t = t + 4.0, chk_x = pos.x, chk_y = pos.y, chk_t = t}
				run.progress = nil
				set_task("approach")
				move_to(nvec, true)
				return true
			end
			if (run.walk_detour and t < run.walk_detour.until_t) or t < (a.route_until or 0)
				or dir_blocked or run.walk_direct or not plates.clear_line_wide(pos, dest, 22)
				or plates.hot_segment(pos, dest, nvec, plates.route_scale(t)) then
				if anchor and not is_boss_stage and not prio_chase and not clear_line(pos, nvec)
					and fight.dist(nearest.x, nearest.y, anchor.x, anchor.y) > fight.dist(hx, hy, anchor.x, anchor.y) + 120 then
					set_task("to_exit")
					walk_to(anchor, false)
					return true
				end
				set_task("approach")
				walk_to(nvec, false)
				return true
			end
			return move(tx, ty, "approach")
		elseif d <= range + (nearest.hull or 24) + 55 and nearest.visible ~= false and ready and not fight.largo_active(hero) then
			set_task("fight")
			local issued, _, redirected = ext.swing_order(hero, nearest.npc, t, point, units)
			if issued ~= true or redirected then return true end
			return true
		end
	elseif not target and nearest and threatened == 0 and hp < min_chase_hp and not evade then
		local hdrop, hinfo = nearest_pickup(hero, 2600, {fast = true, safe_only = true, heal_priority = true, heal_only = true, hp_thresh = 0.62, include_physical = true})
		if hdrop and hinfo and ((not spot.active) or spot.point_inside(hinfo.pos.x, hinfo.pos.y, 44)) then
			if plates.approach_pickup(hero, hdrop, hinfo, 3.2) then
				return true
			end
		end
		if is_boss_stage then
			local d = fight.dist(hx, hy, nearest.x, nearest.y)
			local orbit = ranged and math.min(920, range + 220) or 560
			if d > orbit + 140 then
				local f = (d - orbit) / d
				local tx, ty = hx + (nearest.x - hx) * f, hy + (nearest.y - hy) * f
				if ally_a then
					local bx, by = (hx + ally.x) * 0.5 - nearest.x, (hy + ally.y) * 0.5 - nearest.y
					local bl = math.sqrt(bx * bx + by * by)
					if bl > 1 and bx * (hx - nearest.x) + by * (hy - nearest.y) > 0 then
						local sx, sy = nearest.x + bx / bl * orbit, nearest.y + by / bl * orbit
						if walkable(sx, sy, pos.z, hx, hy) then tx, ty = sx, sy end
					end
				end
				if spot.active and not spot.point_inside(tx, ty, 44) then
					return step_into_spotlight()
				end
				if clear_line(pos, Vector(tx, ty, pos.z)) then
					return move(tx, ty, "reposition")
				end
				set_task("reposition")
				walk_to(Vector(tx, ty, nearest.z or pos.z), false)
				return true
			end
		end
	end
	return true
end

