		local rush_s = t_now - (run.backstage_since or t_now)
		local dist_exit = (exit_goal - pos):Length2D()
		local eff_exit = path_length(pos, exit_goal)
		run.exit_min_dist = run.exit_min_dist and math.min(run.exit_min_dist, dist_exit) or dist_exit
		local past_arch = not run.stage_start_pos or (pos - run.stage_start_pos):Length2D() > (exit_goal - run.stage_start_pos):Length2D() + 60
		if not run.in_vestibule and past_arch and run.exit_min_dist and run.exit_min_dist <= 450 and dist_exit > run.exit_min_dist + 150 and rush_s > 1.4 then
			run.in_vestibule = true
			log("exit: past the arch, handing over to the backstage room logic")
		end
		local hp = hp_frac(hero)
		local exit_wp = waypoint(pos, exit_goal)
		shared.goal = {x = exit_wp.x, y = exit_wp.y, until_t = t_now + 2.5}
		local roshan_close = roshan_live and roshan_dist < 900
		local door_hyst = (not roshan_close) and run.door_hyst and t_now < run.door_hyst
		local at_door = (run.in_vestibule and dist_exit <= 1250)
			or (not roshan_close and dist_exit <= (door_hyst and 330 or 240) and (door_hyst or eff_exit <= 380 or clear_line(pos, exit_goal)))
			or (roshan_close and (dist_exit <= 145 or (dist_exit <= 380 and roshan_dist > dist_exit and clear_line(pos, exit_goal))))
		if PILOT.yielding(t_now) then return true end
		if not at_door and roshan_live and roshan_dist < 760 then
			local esc_pt = plates.roshan_escape_pt(pos, exit_wp, roshan_pos)
			if esc_pt then
				set_task("backstage")
				sustain(hero)
				move_to(esc_pt, false)
				return true
			end
		end
		if ui.items:Get() and not at_door and dist_exit > 140 and t_now >= (run.door_boost_at or 0) then
			local mana_now = NPC.GetMana(hero) or 0
			for _, spd_name in ipairs({"item_phase_boots", "item_dc_boots_of_bearing", "item_boots_of_bearing", "item_ancient_janggo", "item_dc_mistwoods_striders", "item_spider_legs"}) do
				local sb = NPC.GetItem(hero, spd_name, true)
				if sb and Entities.Contains(sb) and not Ability.IsPassive(sb) and Ability.IsCastable(sb, mana_now) then
					Ability.CastNoTarget(sb, false, ext.enabled(), true, TAG)
					run.door_boost_at = t_now + 1
					break
				end
			end
		end
		local units = not at_door and ui.fight:Get() and fight.enemies(hero, pos, 950) or {}
		if t_now < (run.exit_push_ban or 0) then run.exit_blocked_goal = exit_goal end
		do
			local j_key = finale_phase * 16 + (#units > 0 and 1 or 0)
			if j_key ~= run.j_rush then
				run.j_rush = j_key
				run.jl("j_rush", 0.5, string.format("phase %d fleft %s d %.0f eff %.0f n %d hp %.2f slack %.1f",
					finale_phase, fleft and string.format("%.1f", fleft) or "-", dist_exit, eff_exit, #units, hp,
					(fleft or 60) - eff_exit / math.max(150, NPC.GetMoveSpeed(hero) or 300)))
			end
		end
		if open and not at_door and not roshan_live
			and t_now >= (run.exit_push_ban or 0)
			and plates.door_boost(hero, pos, exit_goal, dist_exit, t_now) then return true end
		if open and not at_door and not run.in_vestibule and not roshan_close and not carrying_crystal(hero) then
			local bend, remaining = plates.exit_bend(run, pos, exit_goal, t_now)
			local cm_rush = finale_phase == 3 or (roshan_live and roshan_dist < 1550) or rush_s > 5.5
				or run.boss_killed or run.objectives.DefeatBoss == true or run.had_boss_obj
			if bend then
				if sustain(hero) then return true end
				if (run._is_techies and plates.techies_depart(hero, bend, t_now, roshan_pos))
					or plates.grapple_exit(hero, pos, bend, t_now, roshan_pos)
					or (run._is_cm and plates.cm_depart(hero, bend, t_now, dist_exit,
						(fleft and fleft > 0 and fleft or 18) - math.max(dist_exit, remaining or 0) / math.max(200, NPC.GetMoveSpeed(hero)),
						cm_rush, false, roshan_pos))
					or (run._is_axe and dist_exit > 480 and plates.axe_exit_cover(hero, bend, t_now, 0, hp)) then
					set_task("backstage")
					return true
				end
				return plates.follow_exit_bend(bend, "backstage", t_now)
			end
			if (run._is_techies and plates.techies_depart(hero, exit_wp, t_now, roshan_pos))
				or plates.grapple_exit(hero, pos, exit_wp, t_now, roshan_pos)
				or (run._is_cm and plates.cm_depart(hero, exit_wp, t_now, dist_exit,
					(fleft and fleft > 0 and fleft or 18) - math.max(dist_exit, eff_exit) / math.max(200, NPC.GetMoveSpeed(hero)),
					cm_rush, false, roshan_pos))
				or (run._is_axe and dist_exit > 480 and plates.axe_exit_cover(hero, exit_wp, t_now, 0, hp)) then
				set_task("backstage")
				return true
			end
		end
		local direct_safe = not at_door and t_now >= (run.exit_push_ban or 0) and dist_exit <= 1100
			and plates.clear_line_wide(pos, exit_goal, 22)
		local ep = run.exit_push
		if ep and (t_now < (run.exit_push_ban or 0) or (not at_door and not direct_safe)
			or t_now >= ep.until_t or (ep.goal - exit_goal):Length2D() > 200) then
			run.exit_push, ep = nil, nil
		end
		local wp_off = false
		if direct_safe and not ep and dist_exit <= 900 and dist_exit > 1 then
			local wdx, wdy = exit_wp.x - pos.x, exit_wp.y - pos.y
			local wl = math.sqrt(wdx * wdx + wdy * wdy)
			local cos_w = wl > 25 and ((wdx * (exit_goal.x - pos.x) + wdy * (exit_goal.y - pos.y)) / (wl * dist_exit)) or 1
			wp_off = cos_w < 0.5 or eff_exit > dist_exit * 1.6 + 120
		end
		if direct_safe and not NPC.IsStunned(hero) and not (roshan_live and roshan_dist < 760)
			and (ep or wp_off
				or (stalled(pos, exit_goal, 1.1) and (dist_exit <= 680 or hp > 0.34))
				or (run.backstage_since and (t_now - run.backstage_since) <= 12)) then
			if plates.try_exit_push(pos, exit_goal, dist_exit, t_now) then return true end
			direct_safe = false
			exit_wp = waypoint(pos, exit_goal)
			shared.goal = {x = exit_wp.x, y = exit_wp.y, until_t = t_now + 2.5}
		end
		if at_door then
			run.door_hyst = t_now + 1.5
			if dist_exit <= 145 or (not roshan_close and run.objectives and run.objectives.GetBackstage == true and dist_exit <= 240) then run.in_vestibule = true end
			if dist_exit > 1250 then run.in_vestibule = nil end
			if run.in_vestibule and not past_arch then
				run.in_vestibule = nil
				set_task("backstage")
				walk_to(dist_exit <= 300 and plates.door_through_pt(hero, exit_goal, 0) or exit_goal, false)
				return true
			end
			if roshan_close and dist_exit > 145 and not run.in_vestibule then
				set_task("backstage")
				walk_to(exit_goal, false)
				return true
			end
			if #fight.enemies(hero, pos, 360) == 0 then
				local _, rpeers, team_c = plates.ally_info(hero)
				local inner_tgt = (rpeers[1] and rpeers[1].pos) or nil
				if not inner_tgt and team_c and (team_c - pos):Length2D() > 360
					and (team_c - exit_goal):Length2D() > 950
					and (not run.safe or (team_c - run.safe):Length2D() > (exit_goal - run.safe):Length2D() + 100)
					and plates.path_ok(pos, team_c) then
					inner_tgt = team_c
				end
				if not inner_tgt then
					local rn = nearest_npc(hero, function(name, n)
						if plates.is_old_npc(n) or plates.is_bad_npc(n) then return false end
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
			local plate_done = run.objectives and (
				run.objectives.StandOnPressurePlate == true
				or (run.objectives.GetBackstage == true and run.objectives.StandOnPressurePlate == nil)
			)
			local al = find_airlock(hero)
			if not plate_done and al and (Entity.GetAbsOrigin(al) - exit_goal):Length2D() < 650 then
				if stand_on_plate(hero, exit_goal, 550) then return true end
			end
			if not plate_done and run.plate_spot and (run.plate_spot - exit_goal):Length2D() <= 480 and dist_exit <= 520 then
				if stand_on_plate(hero, exit_goal, 480) then return true end
			end
			if dist_exit <= 145 or (not roshan_close and run.objectives and run.objectives.GetBackstage == true and dist_exit <= 240) then run.in_vestibule = true end
			if dist_exit > 1250 then run.in_vestibule = nil end
			if dist_exit > 110 and not run.in_vestibule then
				set_task("backstage")
				if dist_exit <= 1500 and not NPC.IsStunned(hero) and plates.try_exit_push(pos, exit_goal, dist_exit, t_now) then return true end
				local through = dist_exit <= 300 and plates.door_through_pt(hero, exit_goal, 0)
				if through and run._is_cm and not carrying_crystal(hero) and plates.clear_line_wide(pos, through, 22)
					and plates.cm_depart(hero, through, t_now, dist_exit, 0, true, true, roshan_pos) then return true end
				walk_to(through or exit_goal, false)
				return true
			end
			if not plate_done and stand_on_plate(hero, exit_goal, 480) then return true end
			run.in_vestibule = true
			run.barrier_cache, run.barrier_locked, run.barrier_tgt, run.explore_pt = nil, nil, nil, nil
			if NPC.IsRunning(hero) and t_now >= (run.curtain_hold_t or 0) and #fight.enemies(hero, pos, 380) == 0 then
				run.curtain_hold_t = t_now + 0.60
				run.last_move, run.path = nil, nil
				order(ORDER.DOTA_UNIT_ORDER_HOLD_POSITION)
			end
			set_task("backstage", "wait")
			return true
		end
