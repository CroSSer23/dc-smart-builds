		local route = plates.exit_plan(hero, exit_goal, t_now)
		exit_goal = route.goal
		run.last_exit_goal = exit_goal
		local rush_s = t_now - (run.backstage_since or t_now)
		local dist_exit = (exit_goal - pos):Length2D()
		route.roshan_at = roshan_live and t_now or nil
		if not route.farm_done and (route.farm_at or (dist_exit <= 700 and roshan_live)) then
			local enc_c = (run.encounter or ""):lower()
			local boss_room = run.boss_killed or run.objectives.DefeatBoss == true or run.had_boss_obj
				or enc_c:find("automaton", 1, true) or enc_c:find("boss", 1, true) or enc_c:find("cogliacci", 1, true)
				or enc_c:find("ringmaster", 1, true) or enc_c:find("puppet", 1, true)
			if open and not boss_room and not enc_c:find("^bonus_") and not enc_c:find("^sideshow_") and not enc_c:find("^minigame_")
				and plates.exit_farm(hero, route, roshan, roshan_pos, t_now, fleft) then return true end
			route.farm_done = true
			if route.farm_at then
				log("exit farm ended", string.format("%.1fs", t_now - route.farm_at))
				run.swing, run.last_move = nil, nil
			end
		end
		if run._dctx then plates.exit_dodge_ctx(run._dctx, hero, exit_goal, route, t_now) end
		local hp = hp_frac(hero)
		if PILOT.yielding(t_now) then return true end
		local past_threshold = route.phase == "cross" and route.pending and route.depth >= 260
		if route.phase == "inside" or past_threshold then
			shared.goal = nil
			run.finale_commit_until = route.phase == "inside" and t_now + 0.25 or nil
			if run.objectives.StandOnPressurePlate == false and stand_on_plate(hero, exit_goal, 550) then return true end
			if not route.wait_inside and run.objectives.GetBackstage ~= true and run.objectives.StandOnPressurePlate ~= true
				and #fight.enemies(hero, pos, 360) == 0 then
				local _, rpeers, team_c = plates.ally_info(hero)
				local inner_tgt = nil
				for _, peer in ipairs(rpeers) do
					if peer.pos and not plates.is_old_point(peer.pos, 160)
						and (peer.pos.x - exit_goal.x) * route.ux + (peer.pos.y - exit_goal.y) * route.uy > 0
						and (peer.pos - pos):Length2D() > 140 and plates.path_ok(pos, peer.pos) then
						inner_tgt = peer.pos
						break
					end
				end
				if not inner_tgt and team_c and (team_c - pos):Length2D() > 360
					and (team_c.x - exit_goal.x) * route.ux + (team_c.y - exit_goal.y) * route.uy > 0
					and (not run.safe or (team_c - run.safe):Length2D() > (exit_goal - run.safe):Length2D() + 100)
					and plates.path_ok(pos, team_c) then
					inner_tgt = team_c
				end
				if not inner_tgt then
					local rn = nearest_npc(hero, function(name, n)
						if plates.is_old_npc(n) or plates.is_bad_npc(n) then return false end
						local np = Entity.GetAbsOrigin(n)
						if (np.x - exit_goal.x) * route.ux + (np.y - exit_goal.y) * route.uy < 0 then return false end
						return name:find(NPC_PREFIX, 1, true) == 1 or name == SHOPKEEPER
							or name == "npc_dota_dark_carnival_elite_chest" or name:find("door_prize", 1, true) ~= nil
					end, 1600)
					if rn then
						local ro = Entity.GetAbsOrigin(rn)
						if (ro - pos):Length2D() > 180 and plates.point_visible(ro) ~= false and plates.path_ok(pos, ro) then
							inner_tgt = ro
						end
					end
				end
				if inner_tgt then
					set_task("backstage")
					walk_to(inner_tgt, false)
					return true
				end
			end
			if route.phase == "inside" or route.wait_inside then
				run.barrier_cache, run.barrier_locked, run.barrier_tgt, run.explore_pt = nil, nil, nil, nil
				if NPC.IsRunning(hero) and t_now >= (run.curtain_hold_t or 0) then
					run.curtain_hold_t = t_now + 0.60
					run.last_move, run.path = nil, nil
					order(ORDER.DOTA_UNIT_ORDER_HOLD_POSITION)
				end
				set_task("backstage", "wait")
				return true
			end
		end
		local cm_rush = finale_phase == 3 or (roshan_live and roshan_dist < 1550) or rush_s > 5.5
			or run.boss_killed or run.objectives.DefeatBoss == true or run.had_boss_obj
		if route.phase == "approach" and not (roshan_live and roshan_dist < 900) then
			local bend, remaining = plates.exit_bend(route, pos, exit_goal, t_now)
			if bend then
				route.progress = t_now
				run.walk_direct, run.walk_detour, run.exit_push, run.walk_osc = nil, nil, nil, nil
				set_task("backstage")
				shared.goal = {x = bend.x, y = bend.y, until_t = t_now + 0.6}
				if not carrying_crystal(hero) and ((run._is_techies and plates.techies_depart(hero, bend, t_now, roshan_pos))
					or plates.grapple_exit(hero, pos, bend, t_now, roshan_pos)) then return true end
				if run._is_cm and not carrying_crystal(hero) then
					local slack = (fleft and fleft > 0 and fleft or 18) - math.max(dist_exit, remaining or 0) / math.max(200, NPC.GetMoveSpeed(hero))
					if plates.cm_depart(hero, bend, t_now, dist_exit, slack, cm_rush, false, roshan_pos) then return true end
				elseif run._is_axe and not carrying_crystal(hero) and dist_exit > 480
					and plates.axe_exit_cover(hero, bend, t_now, 0, hp) then
					return true
				end
				move_to(bend, false)
				return true
			end
		end
		local eff_exit = path_length(pos, exit_goal)
		local through_pt = plates.door_through_pt(hero, exit_goal, route.step)
		local skip_door_clip = finale_phase == 3 and dist_exit <= 360
		run.finale_commit_until = skip_door_clip and (t_now + 0.25) or nil
		if route.phase == "cross" then
			if roshan_live and roshan_dist < 920 then
				local esc_pt = plates.roshan_escape_pt(pos, through_pt, roshan_pos)
				if esc_pt then
					route.roshan_at = t_now
					sustain(hero)
					set_task("backstage")
					move_to(esc_pt, false)
					return true
				end
			end
			set_task("backstage", "cross")
			shared.goal = {x = through_pt.x, y = through_pt.y, until_t = t_now + 0.5}
			local direct = plates.clear_line_wide(pos, through_pt, 22)
			if route.step ~= 0 and (not direct or route.step == 1 or route.step == 2) then
				local nudge = plates.door_side_step(route, pos)
				if nudge then
					move_to(nudge, false)
					return true
				end
			end
			if direct then
				if run._is_cm and (route.depth or 0) < 0 and not carrying_crystal(hero)
					and plates.cm_depart(hero, through_pt, t_now, dist_exit, 0, true, true, roshan_pos) then return true end
				move_to(through_pt, false, skip_door_clip)
			else
				walk_to(through_pt, false)
			end
			return true
		end
		local exit_wp = waypoint(pos, through_pt)
		shared.goal = {x = exit_wp.x, y = exit_wp.y, until_t = t_now + 2.5}
		if not carrying_crystal(hero) and ((run._is_techies and plates.techies_depart(hero, exit_wp, t_now, roshan_pos))
			or plates.grapple_exit(hero, pos, exit_wp, t_now, roshan_pos)) then
			set_task("backstage")
			return true
		end
		if run._is_cm and not carrying_crystal(hero) then
			local slack = (fleft and fleft > 0 and fleft or 18) - math.max(dist_exit, eff_exit) / math.max(200, NPC.GetMoveSpeed(hero))
			if plates.cm_depart(hero, exit_wp, t_now, dist_exit, slack, cm_rush, false, roshan_pos) then
				set_task("backstage")
				return true
			end
		end
		if run._is_axe and dist_exit > 480 and not carrying_crystal(hero)
			and plates.axe_exit_cover(hero, exit_wp, t_now, 0, hp) then
			set_task("backstage")
			return true
		end
		if t_now >= (route.mobility_at or 0) and plates.door_boost(hero, pos, exit_goal, dist_exit, t_now) then
			route.mobility_at = t_now + 0.5
			set_task("backstage")
			return true
		end
		if roshan_live and roshan_dist < 920 then
			local esc_pt = plates.roshan_escape_pt(pos, exit_wp, roshan_pos)
			if esc_pt then
				route.roshan_at = t_now
				sustain(hero)
				set_task("backstage")
				move_to(esc_pt, false)
				return true
			end
		end
		local ep = run.exit_push
		if ep and (t_now >= ep.until_t or (ep.goal - exit_goal):Length2D() > 200) then
			run.exit_push, ep = nil, nil
		end
		local direct_safe = dist_exit <= 1100 and t_now >= (run.exit_push_ban or 0) and plates.clear_line_wide(pos, through_pt, 22)
		local wp_off = false
		if not ep and direct_safe and dist_exit <= 900 and dist_exit > 1 then
			local wdx, wdy = exit_wp.x - pos.x, exit_wp.y - pos.y
			local wl = math.sqrt(wdx * wdx + wdy * wdy)
			local cos_w = wl > 25 and ((wdx * (exit_goal.x - pos.x) + wdy * (exit_goal.y - pos.y)) / (wl * dist_exit)) or 1
			wp_off = cos_w < 0.5 or eff_exit > dist_exit * 1.6 + 120
		end
		if direct_safe and not NPC.IsStunned(hero) and not (roshan_live and roshan_dist < 760)
			and (ep or wp_off or dist_exit <= 520
				or (stalled(pos, exit_goal, 1.1) and (dist_exit <= 680 or hp > 0.34))) then
			if not ep then
				ep = {goal = exit_goal, until_t = t_now + 3.0, best = dist_exit, chk_t = t_now}
				run.exit_push = ep
				log("exit: pushing through the open gate directly", string.format("dist=%.0f", dist_exit))
			end
			if dist_exit < ep.best - 28 then
				ep.best, ep.chk_t = dist_exit, t_now
				ep.until_t = math.max(ep.until_t, t_now + 1.5)
			end
			if t_now - ep.chk_t <= 1.2 then
				set_task("backstage")
				move_to(through_pt, false, skip_door_clip)
				return true
			end
			if t_now >= (run.door_side_t or 0) then
				run.door_side_t = t_now + 1.8
				local ddx, ddy = through_pt.x - pos.x, through_pt.y - pos.y
				local dl = math.max(1, math.sqrt(ddx * ddx + ddy * ddy))
				local side_s = math.floor(t_now) % 2 == 0 and 1 or -1
				local sp = Vector(pos.x - (ddy / dl) * 140 * side_s + (ddx / dl) * 80, pos.y + (ddx / dl) * 140 * side_s + (ddy / dl) * 80, pos.z)
				if plates.clear_line_wide(pos, sp, 22) then
					set_task("backstage")
					run.exit_push, run.exit_push_ban = nil, t_now + 1.5
					run.path, run.nav_stick, run.walk_direct = nil, nil, nil
					move_to(sp, false)
					return true
				end
			end
			run.exit_push, run.exit_push_ban = nil, t_now + 2.2
			log("exit: direct push stalled, back to A*", string.format("dist=%.0f", dist_exit))
		end
		local units = ui.fight:Get() and fight.enemies(hero, pos, 950) or {}
		do
			local j_key = finale_phase * 16 + (#units > 0 and 1 or 0)
			if j_key ~= run.j_rush then
				run.j_rush = j_key
				run.jl("j_rush", 0.5, string.format("phase %d fleft %s d %.0f eff %.0f n %d hp %.2f slack %.1f",
					finale_phase, fleft and string.format("%.1f", fleft) or "-", dist_exit, eff_exit, #units, hp,
					(fleft or 60) - eff_exit / math.max(150, NPC.GetMoveSpeed(hero) or 300)))
			end
		end
