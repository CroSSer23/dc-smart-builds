function run.exit_redirect(pos, goal)
	local step = waypoint(pos, goal)
	if (step - goal):Length2D() >= 48 and (step - pos):Length2D() >= 40 then return step end
	return pick_skirt_detour(pos, goal, run.detour_side or 1)
end

walk_to = function(goal, attack_move)
	local hero = Heroes.GetLocal()
	local pos = Entity.GetAbsOrigin(hero)
	local t = now()
	local banned = t < (run.exit_push_ban or 0)
	local function direct_ok(pt)
		return not banned and not plates.path_hits_walls({pt}, t, pos)
	end
	local dt = run.walk_detour
	if dt then
		if t >= dt.until_t or (dt.goal - goal):Length2D() > 340 or (dt.pt - pos):Length2D() < 115
			or plates.path_hits_walls({dt.pt}, t, pos) then
			run.walk_detour = nil
			run.path = nil
		else
			if t - dt.chk_t > 1.25 then
				local dm = math.sqrt((pos.x - dt.chk_x) ^ 2 + (pos.y - dt.chk_y) ^ 2)
				if dm < 38 and not NPC.IsStunned(hero) then
					run.walk_detour = nil
					run.detour_side = -(dt.side or 1)
					run.path = nil
				else
					dt.chk_x, dt.chk_y, dt.chk_t = pos.x, pos.y, t
				end
			end
			if run.walk_detour then
				move_to(dt.pt, attack_move)
				return
			end
		end
	end

	local wd = run.walk_direct
	if wd and t < wd.until_t and (wd.goal - goal):Length2D() < 260 and direct_ok(wd.pt or goal) then
		if not (wd.chk_t and wd.chk_x and wd.chk_y) then wd.chk_x, wd.chk_y, wd.chk_t = pos.x, pos.y, t end
		if t - wd.chk_t > 1.45 then
			local dm = math.sqrt((pos.x - wd.chk_x) ^ 2 + (pos.y - wd.chk_y) ^ 2)
			if dm < 38 and not NPC.IsStunned(hero) then
				run.walk_direct = nil
				local dside = -(run.detour_side or 1)
				run.detour_side = dside
				local sk = pick_skirt_detour(pos, goal, dside)
				if sk then
					run.walk_detour = {goal = goal, pt = sk, side = dside, until_t = t + 3.2, chk_x = pos.x, chk_y = pos.y, chk_t = t}
					move_to(sk, attack_move)
					return
				end
			else
				wd.chk_x, wd.chk_y, wd.chk_t = pos.x, pos.y, t
			end
		end
		if run.walk_direct and wd.pt and (wd.pt - pos):Length2D() < 110 then
			run.walk_direct = nil
		end
		if run.walk_direct then
			move_to(wd.pt or goal, attack_move)
			return
		end
	else
		run.walk_direct = nil
	end

	local d_goal_now = (goal - pos):Length2D()
	if not banned and d_goal_now > 450 and not attack_move and not NPC.IsStunned(hero) and t >= (shared.dodge_until or 0) + 0.6
		and not run.in_airlock and #fight.enemies(hero, pos, 700) == 0 then
		local osc = run.walk_osc
		if not osc or (osc.goal - goal):Length2D() > 260 or d_goal_now < (osc.best_d - 220) or t - (osc.seen or osc.t) > 0.6 then
			run.walk_osc = {goal = goal, x = pos.x, y = pos.y, best_d = d_goal_now, t = t, seen = t}
		elseif t - osc.t >= 3.6 and math.sqrt((pos.x - osc.x) ^ 2 + (pos.y - osc.y) ^ 2) < 520 then
			run.walk_osc = {goal = goal, x = pos.x, y = pos.y, best_d = d_goal_now, t = t + 1.0}
			run.nav_stick, run.walk_detour, run.path = nil, nil, nil
			local snapped_g = snap_goal_traversable(pos, goal, 480)
			local bp = GridNav.BuildPath(pos, snapped_g, false)
			local engine_pt = snapped_g
			if bp and #bp >= 2 and not plates.path_hits_walls(bp, t, pos) then
				local far
				for _, bpt in ipairs(bp) do
					local bd = (bpt - pos):Length2D()
					if bd > 950 then break end
					if bd >= 120 then far = bpt end
				end
				engine_pt = far or bp[3] or bp[2]
			end
			if direct_ok(engine_pt) then
				run.walk_direct = {goal = goal, pt = engine_pt, until_t = t + 2.5, chk_x = pos.x, chk_y = pos.y, chk_t = t}
				log("walk: anti-oscillation -> native bridge route", string.format("%.0f,%.0f", engine_pt.x, engine_pt.y))
				move_to(engine_pt, attack_move)
				return
			end
		else
			osc.seen = t
		end
	else
		run.walk_osc = nil
	end

	local w = run.walk
	if not w or (w.goal - goal):Length2D() > 160 or t - w.t > 3.2 then
		w = {goal = goal, x = pos.x, y = pos.y, t = t, stalls = 0}
		run.walk = w
	elseif t - w.t > 1.05 then
		local moved = math.sqrt((pos.x - w.x) ^ 2 + (pos.y - w.y) ^ 2)
		local holding = t < (run.hazard_hold or 0) + 1 or t < (shared.dodge_until or 0) + 1
		local slide = false
		if run.task == "to_exit" and not run.backstage_since and w.next and moved >= 26 and moved < 165 then
			local remaining = (w.next - pos):Length2D()
			local gained = math.sqrt((w.next.x - w.x) ^ 2 + (w.next.y - w.y) ^ 2) - remaining
			slide = remaining > 180 and gained < math.min(40, moved * 0.35)
		end
		if (moved < 26 or slide) and not holding and not NPC.IsStunned(hero) and (goal - pos):Length2D() > 140 then
			w.stalls = (w.stalls or 0) + 1
			run.nav_stick = nil
			local ahead = w.next or goal
			local dx, dy = ahead.x - pos.x, ahead.y - pos.y
			local len = math.max(1, math.sqrt(dx * dx + dy * dy))
			local ux, uy = dx / len, dy / len
			local x, y = pos.x + ux * 78, pos.y + uy * 78
			local mobs_ahead = #fight.enemies(hero, Vector(x, y, pos.z), 230)
			local open_n = 0
			for _, s in ipairs(STEPS) do
				if GridNav.IsTraversable(Vector(pos.x + s[1] * GRID, pos.y + s[2] * GRID, pos.z)) then
					open_n = open_n + 1
				end
			end
			local ally_near = false
			local team = Entity.GetTeamNum(hero)
			for _, u in ipairs(fight.heroes()) do
				if u ~= hero and Entities.Contains(u) and Entity.IsAlive(u) and Entity.GetTeamNum(u) == team and NPC.IsHero(u)
					and (Entity.GetAbsOrigin(u) - Vector(x, y, pos.z)):Length2D() < 135 then
					ally_near = true
					break
				end
			end
			local function next_skirt_side()
				local sk = run.skirt
				local dist_now = (goal - pos):Length2D()
				if sk and dist_now < (sk.best or dist_now) - 40 then
					sk.best, sk.until_t = dist_now, t + 3.5
				elseif not sk or t >= sk.until_t then
					local side = -((sk and sk.side) or run.detour_side or 1)
					sk = {side = side, until_t = t + 3.5, best = dist_now}
					run.skirt = sk
				end
				local dside = sk.side
				run.detour_side = dside
				return dside
			end
			if mobs_ahead > 0 then
				attack_move = true
			elseif run.backstage_since or run.task == "sideshow" then
				local dist_g = (goal - pos):Length2D()
				if dist_g <= 460 and direct_ok(goal) then
					local ok_g = goal
					if run.backstage_since then
						local dx, dy = goal.x - pos.x, goal.y - pos.y
						local dl = math.sqrt(dx * dx + dy * dy)
						if dl > 1 then ok_g = Vector(goal.x + dx / dl * 150, goal.y + dy / dl * 150, goal.z) end
					end
					run.walk_direct = {goal = ok_g, until_t = t + 2.2, chk_x = pos.x, chk_y = pos.y, chk_t = t}
					run.path = nil
					log(run.backstage_since and "exit rush: direct engine route through the arch" or "sideshow: direct engine route")
					w.x, w.y, w.t = pos.x, pos.y, t
					move_to(ok_g, attack_move)
					return
				end
				local dside = next_skirt_side()
				local detour_pt = nil
				local bp = GridNav.BuildPath(pos, goal, false)
				if bp and #bp >= 2 then
					for _, bpt in ipairs(bp) do
						local bd = (bpt - pos):Length2D()
						if bd >= 180 and bd <= 620 and clear_line(pos, bpt) then
							detour_pt = plates.nudge_center(bpt)
							break
						end
					end
					if not detour_pt then
						for _, bpt in ipairs(bp) do
							local bd = (bpt - pos):Length2D()
							if bd >= 180 and bd <= 620 and direct_ok(bpt) then
								detour_pt = plates.nudge_center(bpt)
								break
							end
						end
					end
				end
				if not detour_pt or (detour_pt - pos):Length2D() < 120 then
					detour_pt = pick_skirt_detour(pos, goal, dside)
					if detour_pt then detour_pt = plates.nudge_center(detour_pt) end
				end
				run.path = nil
				w.x, w.y, w.t = pos.x, pos.y, t
				if detour_pt then
					run.walk_detour = {goal = goal, pt = detour_pt, side = dside, until_t = t + 2.4, chk_x = pos.x, chk_y = pos.y, chk_t = t}
					log("exit rush: wall skirt ->", string.format("%.0f,%.0f", detour_pt.x, detour_pt.y))
					move_to(detour_pt, attack_move)
					return
				end
				if direct_ok(goal) then
					run.walk_direct = {goal = goal, until_t = t + 1.6, chk_x = pos.x, chk_y = pos.y, chk_t = t}
					move_to(goal, attack_move)
					return
				end
			elseif (open_n <= 2 or ally_near) and direct_ok(goal) then
				run.walk_direct = {goal = goal, until_t = t + 2.4, chk_x = pos.x, chk_y = pos.y, chk_t = t}
				run.path = nil
				log("walk: narrow bridge, brief engine route")
				w.x, w.y, w.t = pos.x, pos.y, t
				move_to(goal, attack_move)
				return
			elseif w.stalls == 1 and open_n >= 4 then
				local ba = math.atan(uy, ux)
				local wttl = run.timed_stage and 8 or 40
				learn_wall_cell(pos.x + ux * 68, pos.y + uy * 68, wttl)
				learn_wall_cell(pos.x + ux * 108, pos.y + uy * 108, wttl)
				learn_wall_cell(pos.x + math.cos(ba + 0.65) * 76, pos.y + math.sin(ba + 0.65) * 76, math.min(wttl, 32))
				learn_wall_cell(pos.x + math.cos(ba - 0.65) * 76, pos.y + math.sin(ba - 0.65) * 76, math.min(wttl, 32))
				run.path = nil
				log("walk blocked at", string.format("%.0f,%.0f", x, y), "- marking arc & rerouting")
			else
				learn_wall_cell(x, y, run.timed_stage and 8 or 40)
				run.path = nil
				local dside = next_skirt_side()
				local detour_pt = nil
				local bp = GridNav.BuildPath(pos, goal, false)
				if bp and #bp >= 2 then
					local ga = math.atan(goal.y - pos.y, goal.x - pos.x)
					for _, bpt in ipairs(bp) do
						local bd = (bpt - pos):Length2D()
						if bd >= 160 and bd <= 560 and clear_line(pos, bpt) then
							local da = math.abs(math.atan(math.sin(math.atan(bpt.y - pos.y, bpt.x - pos.x) - ga),
								math.cos(math.atan(bpt.y - pos.y, bpt.x - pos.x) - ga)))
							if da > 0.42 then detour_pt = plates.nudge_center(bpt) break end
						end
					end
				end
				detour_pt = detour_pt or pick_skirt_detour(pos, goal, dside)
				if detour_pt then
					detour_pt = plates.nudge_center(detour_pt)
					run.walk_detour = {goal = goal, pt = detour_pt, side = dside, until_t = t + 3.0, chk_x = pos.x, chk_y = pos.y, chk_t = t}
					log("walk: cliff/wall skirt ->", string.format("%.0f,%.0f", detour_pt.x, detour_pt.y))
					w.x, w.y, w.t = pos.x, pos.y, t
					move_to(detour_pt, attack_move)
					return
				end
				if direct_ok(goal) then
					run.walk_direct = {goal = goal, until_t = t + 2.0, chk_x = pos.x, chk_y = pos.y, chk_t = t}
					w.x, w.y, w.t = pos.x, pos.y, t
					move_to(goal, attack_move)
					return
				end
			end
		elseif moved >= 70 then
			w.stalls = 0
		end
		w.x, w.y, w.t = pos.x, pos.y, t
	end
	local step = waypoint(pos, goal)
	if (step - pos):Length2D() < 40 and (goal - pos):Length2D() > 140 then
		run.path, run.nav_stick = nil, nil
		if run.backstage_since or run.task == "sideshow" then
			local bp = GridNav.BuildPath(pos, goal, false)
			local pick_bp = nil
			if bp and #bp >= 2 then
				for _, bpt in ipairs(bp) do
					local bd = (bpt - pos):Length2D()
					if bd >= 140 and bd <= 620 and clear_line(pos, bpt) then pick_bp = plates.nudge_center(bpt) break end
				end
				if not pick_bp then
					for _, bpt in ipairs(bp) do
						if (bpt - pos):Length2D() >= 110 and direct_ok(bpt) then pick_bp = plates.nudge_center(bpt) break end
					end
				end
			end
			if not pick_bp then
				local sk = pick_skirt_detour(pos, goal, run.detour_side or 1)
				if sk then pick_bp = plates.nudge_center(sk) end
			end
			step = pick_bp or (((goal - pos):Length2D() <= 520 and direct_ok(goal)) and goal or step)
		elseif not run.in_airlock then
			local dside = run.detour_side or 1
			local sk = pick_skirt_detour(pos, goal, dside)
			if sk then
				sk = plates.nudge_center(sk)
				run.walk_detour = {goal = goal, pt = sk, side = dside, until_t = t + 2.6, chk_x = pos.x, chk_y = pos.y, chk_t = t}
				step = sk
			end
		end
	end
	w.next = step
	move_to(step, attack_move)
end

