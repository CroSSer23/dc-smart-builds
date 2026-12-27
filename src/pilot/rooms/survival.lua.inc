	local hold, hold_exit, hold_left, hunt_reach, corridor_goal, anchor_pull, free_wave, retreat_hint, greedy_stay, early_exit, gate_filter
	local exit_priority = want_exit or roshan_live
	run.exit_pole = nil
	local is_bonus_closed = (not open) and (run.encounter or ""):lower():find("^bonus_") ~= nil
	local wave_exit
	if ui.objectives:Get() and wants("Survive") and not wants("DefeatBoss") and not is_bonus_closed then
		local left = phase_left()
		local greedy = ui.fight:Get() and ui.fight_style and ui.fight_style:Get() == 2
		local exit = exit_spot(hero)
		wave_exit = exit
		free_wave = not left or not exit
		if not free_wave then
			hold_exit, hold_left = exit, left
			hold = hold_spot(exit, pos)
			if run.hold_override and now() >= run.hold_override.until_t then run.hold_override = nil end
			local d = (hold - pos):Length2D()
			local bend, remaining
			if left <= 35 and not open and not carrying_crystal(hero) and not run.survive_boss then
				bend, remaining = plates.exit_bend(run.hold, pos, hold, now())
			end
			local plen = remaining or path_length(pos, hold)
			local allies_ahead = 0
			local ok_a, near_a = pcall(Heroes.InRadius, hold, 2400, Entity.GetTeamNum(hero), Enum.TeamType.TEAM_FRIEND, true, true)
			if ok_a and near_a then
				for _, ah in ipairs(near_a) do
					if ah ~= hero and Entity.IsAlive(ah) and not NPC.IsIllusion(ah) and (Entity.GetAbsOrigin(ah) - hold):Length2D() + 850 < d then
						allies_ahead = allies_ahead + 1
					end
				end
			end
			local corridor = (plen > d * 1.22 and plen > 1100) or (d > 2600 and left < 45) or (allies_ahead >= 2 and d > 1500)
			local eff_d = math.max(d, plen)
			local speed = math.max(100, NPC.GetMoveSpeed(hero) or 300)
			local travel = math.max(1.22 * plen, 1.45 * d, 1.35 * (exit - pos):Length2D()) / speed
			local hp_now = fight.combat_health(hero, hp_frac(hero))
			local units = fight.enemies(hero, pos, 1050)
			size_up(units, hero)
			local cw = crowd_weight(hero, units, 650)
			local lim_s = engage_limit(hero, hp_now)
			local overwhelmed = (hp_now < 0.72 and cw > lim_s * 1.45) or cw > lim_s * 2.25
			local in_danger = hp_now < 0.44 or overwhelmed
			local buf = in_danger and 10 or (corridor and 8 or 5)
			local lead = (shared.memory_level and shared.memory_level("exit") or 0)
			if lead > 0 and not (run.guard_zone or run.interaction or run.dialog or run.minigame or wants("StandOnPressurePlate")
				or carrying_crystal(hero) or spot.escort_active(hero)) then buf = buf + 1.25 * lead else lead = 0 end
			local calm = plates.exit_calm(hero, hp_now)
			greedy_stay = greedy and not in_danger
			early_exit = lead > 0 and not exit_priority and left >= travel + buf - 1.25 * lead
			local committed = run.exit_commit_until and now() < run.exit_commit_until
			local in_win = plates.exit_window(left + (greedy_stay and not committed and math.max(0, 10 - travel) or 0), travel, buf)
			free_wave = not exit_priority and (calm or not in_win)
			if free_wave and hp_now < 0.49 and overwhelmed and left <= 42 and eff_d > 460 then
				retreat_hint = bend or (corridor and waypoint(pos, hold)) or hold
			end
			if free_wave then
				run.exit_commit_until, run.to_exit_lock, run.hold_override, run.gate_lane = nil, nil, nil, nil
			end
			local flood_raw = exit_priority or (not free_wave and not greedy_stay and left < travel + buf)
			local t_fl = now()
			if run._is_cm then
				run.cm_gate = left <= 14 and d <= 2300 and {at = t_fl, room = run.encounter, left = left} or nil
			end
			if flood_raw then
				run.exit_commit_until = t_fl + 4.0
				run.gate_lane = not greedy_stay and left < travel + buf and not (run.guard_zone or run.minigame or run.dialog
					or run.interaction or run.in_airlock or fight.brawl or run.survive_boss or carrying_crystal(hero))
					and {room = run.encounter, t = t_fl, door = exit, via = bend or exit, path = bend and run.hold and run.hold.bend or nil,
						until_t = t_fl + math.min(4, math.max(1.5, left + 0.6)), final = left <= 7,
						swarm = overwhelmed or cw >= lim_s * 1.6} or nil
			elseif run.exit_commit_until and ((t_fl >= run.exit_commit_until and left > travel + buf + 5) or (eff_d <= 600 and left > (in_danger and 9 or 6))) then
				run.exit_commit_until = nil
			end
			local flood = flood_raw or run.exit_commit_until ~= nil
			if flood_raw and not free_wave and eff_d > 400
				and not (run.dialog or run.in_airlock or run.guard_zone or run.minigame or run.interaction or fight.brawl or run.survive_boss or carrying_crystal(hero)) then
				local via = bend or waypoint(pos, hold) or hold
				if (run._is_techies and plates.techies_depart(hero, via, t_fl, roshan_pos)) or plates.grapple_exit(hero, pos, via, t_fl, roshan_pos) then
					shared.goal = {x = via.x, y = via.y, until_t = t_fl + 0.65}
					set_task("to_exit")
					return true
				end
			end
			if run._is_cm and not free_wave and eff_d > 460 and not run.survive_boss and not carrying_crystal(hero)
				and (flood or left <= travel + buf + 1) and not run.swing then
				local via = bend or waypoint(pos, hold) or hold
				if plates.cm_depart(hero, via, t_fl, eff_d, left - travel, left <= travel + 1.35, false, nil, units, true) then
					shared.goal = {x = via.x, y = via.y, until_t = t_fl + 0.65}
					set_task("to_exit")
					return true
				end
			end
			if run._is_axe and eff_d > 410 and not run.survive_boss and not carrying_crystal(hero)
				and ((not free_wave and (flood or left <= travel + buf + 4)) or retreat_hint or (hp_now < 0.44 and cw >= 2)) then
				local via = bend or waypoint(pos, hold) or hold
				if plates.axe_exit_cover(hero, via, t_fl, left - travel, hp_now, units) then
					shared.goal = {x = via.x, y = via.y, until_t = t_fl + 0.65}
					set_task("to_exit", "axe")
					return true
				end
			end
			if run._is_sb and ui.fight:Get() and eff_d > 600 and not carrying_crystal(hero)
				and ((not free_wave and (flood or left <= travel + buf + 4)) or (in_danger and (hp_now < 0.38 or overwhelmed)))
				and (cw >= 3 or (cw > 0 and hp_now < 0.48))
				and plates.sb_exit_cover(hero, pos, bend or hold, t_fl) then
				set_task("to_exit")
				return true
			end
			local leaving = run.hold and run.hold.leaving
			local follow_bend = bend and not free_wave and eff_d > (leaving and 430 or 600) and left <= travel + buf + (leaving and 10 or 4)
			if run.hold then run.hold.leaving = follow_bend or nil end
			if bend and not follow_bend then run.hold.bend = nil end
			if ui.fight:Get() and cw >= 4 and eff_d > 600
				and ((not free_wave and (flood or left <= travel + buf + 4)) or (retreat_hint and hp_now < 0.43))
				and not (run.guard_zone or run.minigame or run.dialog or run.interaction or run.in_airlock
					or fight.brawl or run.survive_boss or carrying_crystal(hero) or run.swing)
				and t_fl >= (run.next_order or 0) then
				local via = bend or waypoint(pos, hold) or hold
				if plates.arc_cover(hero, units, t_fl, left - travel, hp_now, false) or plates.bex_exit_cover(hero, units, via, t_fl, left - travel, hp_now)
					or plates.exit_lane_step(hero, pos, units, via, t_fl, hp_now, left - travel) then
					shared.goal = {x = via.x, y = via.y, until_t = t_fl + 0.65}
					set_task("to_exit", "pack")
					return true
				end
			end
			if follow_bend then
				return plates.follow_exit_bend(bend, "to_exit", t_fl)
			end
			if not free_wave and not carrying_crystal(hero) and plates.exit_late(hero, pos, hold, units, eff_d, left, travel, hp_now, cw, t_fl) then return true end
			if calm and free_wave then
				gate_filter, run.exit_pole = plates.exit_lead(pos, hold, left, speed, eff_d), hold
				if gate_filter.push and not stalled(pos, hold, 4) then
					local via = waypoint(pos, hold) or hold
					shared.goal = {x = via.x, y = via.y, until_t = t_fl + 0.65}
					if ui.fight:Get() and cw >= 2 and plates.exit_unjam(hero, pos, units, via, t_fl) then return true end
					if ui.fight:Get() and #units > 0 then fight_step(hero, units, true, true, {kiting = true, max_cp = 0.32}) end
					set_task("to_exit")
					walk_to(hold, false)
					return true
				end
			elseif run.exit_hurt and not free_wave and not open then
				gate_filter = {x = pos.x, y = pos.y, hold = hold, close = 260, reach = 560}
			end
			units = plates.exit_targets(units, gate_filter)
			local escort_live = spot.escort_active(hero) ~= nil
			if ui.optional:Get() and (carrying_crystal(hero) or escort_live) and optional_safe(hero) and optional_step(hero) then return true end
			local opt_time_ok = not flood and left > travel + buf - 1.25 * lead + 8
			if not unsafe_loot and opt_time_ok and ui.optional:Get() and optional_safe(hero) and optional_step(hero) then return true end
			exit_priority = flood
			local safe_roam = math.max(240, (left - (in_danger and 8 or 5)) * speed * 0.65)
			local leash = left <= 4.5 and 220 or (flood and math.max(in_danger and 360 or 520, math.min(1400, safe_roam)) or 2600)
			local pull_win = in_danger and 28 or 22
			if greedy_stay and not flood then
				anchor_pull = 0.25
			elseif left <= math.max(7, buf + 2) then
				anchor_pull = 1.25 + (1 - left / math.max(7, buf + 2)) * 1.15
			elseif left <= pull_win then
				anchor_pull = 0.28 + (pull_win - left) / math.max(8, pull_win) * 0.72
			else
				anchor_pull = (in_danger and 0.22) or 0.08
			end
			local hurt = not flood and hp_now < 0.42
			local shrink_t = in_danger and 12 or 6
			local reach = math.max(leash, (left - shrink_t) * speed * 0.72)
			local eff_lim = flood and leash or reach
			if free_wave then
				run.to_exit_lock = nil
			elseif eff_d > eff_lim then
				run.to_exit_lock = true
			elseif eff_d <= math.max(200, eff_lim - 220) then
				run.to_exit_lock = nil
			end
			local far = not free_wave and (eff_d > eff_lim or (run.to_exit_lock == true and flood))
			local fighting = (not flood or (left > 5.5 and eff_d <= eff_lim and not in_danger and not run.to_exit_lock)) and ui.fight:Get() and #units > 0 and eff_d <= reach
			local raw_hunt = (left > 20 and not in_danger) and 5800
				or (left > 10 and math.max(1400, safe_roam) or (left > 5.5 and math.max(600, safe_roam) or 280))
			if greedy_stay then raw_hunt = math.max(raw_hunt, 2600) end
			hunt_reach = (left <= 20) and math.min(raw_hunt, math.max(260, eff_lim - 120)) or raw_hunt
			if fighting then run.progress = nil end
			if flood and not free_wave and fighting and eff_d > math.min(leash, corridor and 1100 or leash) then corridor_goal = hold end
			local stuck, closest, slow = false, nil, 0
			if far and not hurt and not fighting then stuck, closest, slow = stalled(pos, hold, 10) end
			if stuck and closest and #units == 0 and not run.hold_override then
				run.hold_override = {pos = closest, until_t = now() + 12}
				run.progress = nil
				log("exit hold out of reach, waiting at", string.format("%.0f,%.0f", closest.x, closest.y))
				hold, d, eff_d = closest, (closest - pos):Length2D(), (closest - pos):Length2D()
				far = eff_d > eff_lim
			end
			if not free_wave and not open and ui.fight:Get() and plates.evade_at_gate(hero, pos, units, hold, left, eff_d, speed, hp_now, t_fl) then return true end
			if not free_wave and ui.fight:Get() and plates.defend_exit(hero, units, hold, left, eff_d, speed, anchor_pull, open) then return true end
			if far and not hurt and not fighting then
				local urgency = flood and math.min(3.5, math.max(1.5, (travel + buf - left) / 4.2)) or (corridor and 1.35 or 1.15)
				if flood then urgency = math.min(4.0, urgency + math.min(1.6, slow / 5.5)) end
				if left <= (in_danger and 8 or 5) and eff_d <= 600 then
					set_task("to_exit")
					if ui.fight:Get() and #units > 0 then
						fight_step(hero, units, true, true, {kiting = true, max_cp = 0.12})
					end
					walk_to(hold, false)
					return true
				end
				local close_for_exit = false
				if ui.fight:Get() and #units > 0 then
					for _, u in ipairs(units) do
						if fight.dist(pos.x, pos.y, u.x, u.y) <= 520 then close_for_exit = true break end
					end
				end
				if close_for_exit then
					if not combat_step(hero, units, waypoint(pos, hold), urgency, hold, hold, false) then walk_to(hold, false) end
					return true
				end
				set_task("to_exit")
				if ui.fight:Get() then
					local poke = #units > 0 and units or fight.enemies(hero, pos, 1300)
					if #poke > 0 then
						local poke_cp = (left > 5 and hp_now > 0.35) and 0.32 or 0.18
						fight_step(hero, poke, true, true, {kiting = true, max_cp = poke_cp})
					end
				end
				walk_to(hold, false)
				return true
			end
			if not free_wave and not hurt and left <= (in_danger and 8 or 5) then
				if eff_d > 170 then
					local close_for_exit = false
					if ui.fight:Get() and #units > 0 then
						for _, u in ipairs(units) do
							if fight.dist(pos.x, pos.y, u.x, u.y) <= 460 then close_for_exit = true break end
						end
					end
					if close_for_exit then
						if not combat_step(hero, units, waypoint(pos, hold), math.max(anchor_pull or 2.0, 2.2), hold, hold, false) then walk_to(hold, false) end
						return true
					end
					set_task("to_exit")
					if ui.fight:Get() and #units > 0 then
						fight_step(hero, units, true, true, {kiting = true, max_cp = 0.12})
					end
					walk_to(hold, false)
					return true
				elseif ui.fight:Get() and #units > 0 then
					if not combat_step(hero, units, nil, math.max(anchor_pull or 2.0, 2.2), hold) then set_task("hold") end
					return true
				else
					set_task("hold")
					return true
				end
			end
		end
	elseif run.survive_boss then
		local left = phase_left()
		local exit = left and exit_spot(hero)
		exit_priority = true
		if exit then
			hold, hold_exit, hold_left = hold_spot(exit, pos), exit, left
			anchor_pull = left <= math.max(14, math.min(32, plates.travel_time(hero, pos, exit) + 7)) and (left <= 7 and 1.75 or 0.75) or 0.35
		end
	end
