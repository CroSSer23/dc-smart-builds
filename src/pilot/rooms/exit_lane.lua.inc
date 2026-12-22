		local lane_threat = 0
		local wp_dist = (exit_wp - pos):Length2D()
		if wp_dist > 1 and #units > 0 then
			local dx, dy = (exit_wp.x - pos.x) / wp_dist, (exit_wp.y - pos.y) / wp_dist
			local check_len = math.min(wp_dist, 720)
			for _, u in ipairs(units) do
				local ux, uy = u.x - pos.x, u.y - pos.y
				local proj = ux * dx + uy * dy
				if proj > -40 and proj < check_len then
					local perp = math.abs(ux * (-dy) + uy * dx)
					if perp < 195 + (u.hull or 24) then
						lane_threat = lane_threat + (u.threat or u.weight or 1)
					end
				end
			end
		end
		local lane_clear = lane_threat <= 3.5
		local clump_threat = 0
		for _, u in ipairs(units) do
			if fight.dist(pos.x, pos.y, u.x, u.y) < 330 then
				clump_threat = clump_threat + (u.threat or u.weight or 1)
			end
		end
		local door_camped = clump_threat >= 5.0 and hp < 0.55
		local boss_done = run.boss_killed or run.objectives.DefeatBoss == true
		local direct_commit = roshan_live or (not door_camped and (
			(boss_done and hp > 0.34 and (#units == 0 or lane_clear or rush_s > 2.5))
			or (lane_clear and eff_exit <= 4200 and hp > 0.32)
			or (eff_exit <= 860 and hp > 0.28)
			or (eff_exit <= 2200 and hp > 0.36)
			or (rush_s > 2.5 and eff_exit <= 4200 and hp > 0.32)))
		if finale_phase == 3 or (finale_phase == 2 and eff_exit <= 1600 and hp > 0.20) then direct_commit = true end
		if direct_commit then
			run.rush_commit_until = t_now + 1.4
		elseif not door_camped and hp > 0.32 and (t_now < (run.rush_commit_until or 0) or (run.walk_detour and t_now < run.walk_detour.until_t)) then
			direct_commit = true
		end
		do
			local path = (direct_commit and "commit") or ((ui.fight:Get() and #units > 0) and "pull") or "walk"
			if path ~= run.j_exit_path and os.clock() >= (run.jgate.j_exit or 0) then
				run.j_exit_path = path
				run.jl("j_exit", 0.2, string.format("path %s rosh %s camped %s commit %s eff %.0f hp %.2f", path,
					roshan_live and roshan_dist and string.format("%.0f", roshan_dist) or "-", tostring(door_camped), tostring(direct_commit and true or false), eff_exit, hp))
			end
		end
		if direct_commit then
			set_task("backstage")
			sustain(hero)
			local sprint_only = finale_phase >= 3
			if ui.fight:Get() and #units > 0 and not sprint_only then
				local rosh_near = roshan_live and roshan_dist < 1400
				local rush_cp = eff_exit > 480 and 0.22 or 0.05
				if not rosh_near and fight_step(hero, units, true, true, {kiting = true, max_cp = rush_cp, exit_rush = true}) then
					set_task("backstage")
					return true
				end
				if not (roshan_live and roshan_dist < 900) and #units >= 2
					and plates.exit_unjam(hero, pos, units, exit_wp, t_now) then return true end
				if not rosh_near and finale_phase < 3 and stalled(pos, exit_goal, 1.8) and t_now >= (run.rush_blk_at or 0) and not NPC.IsStunned(hero) then
					local fdx, fdy = exit_wp.x - pos.x, exit_wp.y - pos.y
					local flen = math.sqrt(fdx * fdx + fdy * fdy)
					if flen > 1 then fdx, fdy = fdx / flen, fdy / flen end
					local blk, bd
					for _, u in ipairs(units) do
						local ux, uy = u.x - pos.x, u.y - pos.y
						local ud = math.sqrt(ux * ux + uy * uy)
						if ud < 155 and ud > 1 and (flen <= 1 or (ux * fdx + uy * fdy) / ud > 0.35)
							and clear_line(pos, Vector(u.x, u.y, pos.z)) and (not bd or ud < bd) then
							blk, bd = u, ud
						end
					end
					if blk then
						run.rush_blk_at = t_now + 1.4
						set_task("backstage")
						order(ORDER.DOTA_UNIT_ORDER_ATTACK_TARGET, blk.npc)
						return true
					end
				end
			end
			set_task("backstage")
			if finale_phase >= 2 and direct_safe then move_to(through_pt, false, skip_door_clip) else walk_to(through_pt, false) end
			return true
		end
		if ui.fight:Get() and #units > 0 then
			local rush_pull = math.min(10.0, 5.2 + (eff_exit < 1400 and 2.2 or 0) + math.min(2.6, rush_s * 0.30))
			combat_step(hero, units, exit_wp, rush_pull, nil, through_pt, true)
			set_task("backstage")
			return true
		end
		set_task("backstage")
		walk_to(through_pt, false)
		return true
	elseif roshan_live and roshan_dist < 760 then
		if PILOT.yielding(now()) then return true end
		local esc_pt = plates.roshan_escape_pt(pos, nil, roshan_pos)
		if esc_pt then
			set_task("backstage")
			sustain(hero)
			move_to(esc_pt, false)
			return true
		end
	else
		run.backstage_since = nil
		run.rush_commit_until, run.rush_blk_at = nil, nil
		run.in_vestibule, run.barrier_locked, run.door_hyst = nil, nil, nil
		run.exit_route, run.finale_commit_until, run.last_exit_goal = nil, nil, nil
		run.exit_push, run.exit_push_ban, run.roshan_steer = nil, nil, nil
		run.gate_open_at = nil
	end
