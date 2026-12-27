	if quiet_no_enemies and run._is_bex and ui.fight:Get() and not open and not hold and not unsafe_loot
		and not run.minigame and not run.in_airlock and not spot.active and not roshan_live and wants("Survive")
		and now() >= (run.bex_check_at or 0) and (phase_left() or 0) > 12 and fight.has_relic(hero, "curse_whistle") then
		run.bex_check_at = now() + 0.20
		if not fight.busy(hero) then
			local ctx = {hero = hero, tag = TAG, hp = hp_frac(hero), units = {}}
			local status, delay = fight.bex_step(hero, ctx)
			if status == "cast" then
				log("bex", ctx.cast_name, ctx.aim_log or "")
				run.next_order = now() + (delay or 0.3) + 0.08
				run.last_move = nil
				return true
			end
		end
	end
	if not unsafe_loot and not hold and ui.optional:Get() and wants("Survive") and optional_step(hero) then return true end
	if sustain(hero) then return true end
	if ui.fight:Get() then
		local need_res = hp_frac(hero) < 0.72 or plates.mana_frac(hero) < 0.50
		if not spot.active and not unsafe_loot then
			local drop, dinfo = nearest_pickup(hero, need_res and 850 or 460, {safe_only = true, include_physical = true, coins_only = not need_res, exit_pos = not free_wave and (hold or hold_exit) or nil, exit_left = hold_left})
			if drop and plates.approach_pickup(hero, drop, dinfo, 3.0) then
				return true
			end
			local crate = need_res and nearest_npc(hero, function(name, n) return plates.interact.resource_crate(hero, n, name) and not (run.loot_crate_skip and run.loot_crate_skip[n]) end, 620)
			if crate and ext.can_break_crate(hero, is_boss_stage, hold_left) then return plates.hit_crate(hero, crate) end
		end
		local t_now = now()
		local fresh_stage = (t_now - (run.stage_start_at or 0)) < (is_boss_stage and 12.0 or 7.0)
		local hunt_r = is_boss_stage and 16000 or (fresh_stage and 2400 or 9000)
		local raw_far = fight.enemies(hero, pos, hunt_r)
		local far, far_reach = spot.filter_reachable(pos, raw_far, t_now, hero)
		if gate_filter and #far > 0 then
			local ahead = plates.exit_targets(far, gate_filter)
			if #ahead == 0 and plates.exit_trip(gate_filter, far) then ahead = plates.exit_targets(far, gate_filter) end
			far = ahead
		end
		local hp = Entity.GetHealth(hero) / math.max(1, Entity.GetMaxHealth(hero))
		local prev_rm = fresh_stage and run.prev_room_pos or nil
		local cur_exit = fresh_stage and exit_spot(hero) or nil
		local team_hm = nil
		if fresh_stage and is_boss_stage then
			local _, _, tc_hm = plates.ally_info(hero)
			team_hm = tc_hm
		end
		local my_exit_d = cur_exit and fight.dist(pos.x, pos.y, cur_exit.x, cur_exit.y) or nil
		local my_prev_d = prev_rm and fight.dist(pos.x, pos.y, prev_rm.x, prev_rm.y) or nil
		local my_team_d = team_hm and fight.dist(pos.x, pos.y, team_hm.x, team_hm.y) or nil
		local target, target_pack, best = nil, 0, math.huge
		if not spot.active and (far_reach or not is_boss_stage) then
			local pack_buckets
			if not is_boss_stage and #far > 16 then
				pack_buckets = {}
				for i = 1, #far do
					local o = far[i]
					local bk = math.floor(o.x / 700) * 65536 + math.floor(o.y / 700)
					local bl = pack_buckets[bk]
					if not bl then bl = {}; pack_buckets[bk] = bl end
					bl[#bl + 1] = o
				end
			end
			for _, u in ipairs(far) do
				local du = fight.dist(pos.x, pos.y, u.x, u.y)
				local is_b_far = u.big or spot.is_boss_unit(u.name, u.npc)
				local behind_prev = false
				if is_boss_stage and not is_b_far and du > 1400 and (fresh_stage or not live_boss) then
					behind_prev = true
				elseif fresh_stage and not is_b_far and du > (is_boss_stage and 550 or 1050) then
					if cur_exit and my_exit_d and fight.dist(u.x, u.y, cur_exit.x, cur_exit.y) > my_exit_d + (is_boss_stage and 650 or 950) then
						behind_prev = true
					elseif prev_rm and my_prev_d and fight.dist(u.x, u.y, prev_rm.x, prev_rm.y) + (is_boss_stage and 450 or 600) < my_prev_d then
						behind_prev = true
					elseif is_boss_stage and team_hm and my_team_d and my_team_d > 750 and fight.dist(u.x, u.y, team_hm.x, team_hm.y) > my_team_d + 650 then
						behind_prev = true
					end
				end
				if not behind_prev and (free_wave or not hold or fight.dist(hold.x, hold.y, u.x, u.y) <= (hunt_reach or 1800)) then
					local pack = 0
					if not is_boss_stage then
						local ux, uy = u.x, u.y
						if pack_buckets then
							local bx0, by0 = math.floor(ux / 700), math.floor(uy / 700)
							for bdx = -1, 1 do
								for bdy = -1, 1 do
									local bl = pack_buckets[(bx0 + bdx) * 65536 + (by0 + bdy)]
									if bl then
										for bi = 1, #bl do
											local o = bl[bi]
											local odx, ody = ux - o.x, uy - o.y
											if odx * odx + ody * ody < 490000 then pack = pack + o.weight end
										end
									end
								end
							end
						else
							for _, o in ipairs(far) do
								local odx, ody = ux - o.x, uy - o.y
								if odx * odx + ody * ody < 490000 then pack = pack + o.weight end
							end
						end
					end
					local score = du + 500 * pack - ((is_boss_stage and u.big) and 550 or 0)
						+ (run.exit_pole and 0.5 * fight.dist(run.exit_pole.x, run.exit_pole.y, u.x, u.y) or 0)
					if score < best then target, target_pack, best = u, pack, score end
				end
			end
		end
		if target then
			local tvec = Vector(target.x, target.y, pos.z)
			if stalled(pos, tvec, 2.8, not is_boss_stage and "hunt") then
				spot.mark_bad_target(target.npc, t_now, 9)
				run.progress, run.walk_direct = nil, nil
				log("unreachable hunt target skipped", target.name or "?")
			else
				local label = (is_boss_stage and target.big) and "approach" or (target_pack > engage_limit(hero, hp) and "pull" or "hunt")
				set_task(label)
				walk_to(tvec)
				return true
			end
		end
		if is_boss_stage and not spot.active then
			if spot.transition_wait(hero, now(), live_boss) and not (live_boss and not live_boss_inv and Entity.GetHealth(live_boss) > 1) then
				if run._is_largo and not shared.dc_dodger_pending and not (Enum.ModifierState.MODIFIER_STATE_ROOTED and NPC.HasState(hero, Enum.ModifierState.MODIFIER_STATE_ROOTED))
					and not NPC.IsStunned(hero) and not fight.largo_hold(hero, t_now)
					and spot.largo_position(hero, {}, pos, nil, nil, t_now, hp) then return true end
				set_task("hold", "boss transition")
				return true
			end
			if live_boss_pos then
				local db = (live_boss_pos - pos):Length2D()
				local stand_off = live_boss_inv and 420 or math.max(180, (NPC.GetAttackRange(hero) or 150) - 40)
				if db > stand_off + 70 then
					local dest_b = nil
					if db > 1400 then
						local mid_b = spot.arena_center(hero, pos)
						if mid_b then
							local ok, snapped = pcall(spot.snap_walkable, mid_b, 320)
							local via = ok and snapped or mid_b
							if (via - pos):Length2D() > 180 and (via - live_boss_pos):Length2D() < db then dest_b = via end
						end
					end
					if not dest_b then
						local ok, snapped = pcall(spot.snap_walkable, live_boss_pos, 320)
						dest_b = ok and snapped or live_boss_pos
					end
					local tn, ba = now() or 0, run.boss_appr
					if ba and ba.alt_until and tn >= ba.alt_until then ba, run.boss_appr = nil, nil end
					if ba and tn < (ba.alt_until or 0) then
						if ba.hold then
							if NPC.IsRunning(hero) then order(ORDER.DOTA_UNIT_ORDER_HOLD_POSITION) end
							set_task("hold")
							return true
						end
						dest_b = ba.alt
					elseif not ba or tn < ba.t or (dest_b - ba.dest):Length2D() > 150 then
						run.boss_appr = {x = pos.x, y = pos.y, t = tn, dest = dest_b}
					elseif tn - ba.t >= 1.5 then
						if fight.dist(pos.x, pos.y, ba.x, ba.y) < 40 and not hero_restricted(hero) then
							local alt
							if db > stand_off + 70 then
								local a0 = math.atan(pos.y - live_boss_pos.y, pos.x - live_boss_pos.x)
								for _, off in ipairs({0.6, -0.6, 1.2, -1.2, 1.8, -1.8}) do
									local c = Vector(live_boss_pos.x + math.cos(a0 + off) * (stand_off + 40), live_boss_pos.y + math.sin(a0 + off) * (stand_off + 40), pos.z)
									local ok, snapped = pcall(spot.snap_walkable, c, 192)
									if ok and snapped and (snapped - dest_b):Length2D() > 150 and (snapped - pos):Length2D() > 120 then alt = snapped break end
								end
							end
							log("boss approach stuck", alt and "ring" or "hold", string.format("db %.0f", db))
							ba.alt, ba.hold, ba.alt_until = alt, alt == nil, tn + (alt and 2.5 or 1.5)
							if not alt then
								if NPC.IsRunning(hero) then order(ORDER.DOTA_UNIT_ORDER_HOLD_POSITION) end
								set_task("hold")
								return true
							end
							dest_b = alt
						end
						ba.x, ba.y, ba.t = pos.x, pos.y, tn
					end
					set_task("approach")
					walk_to(dest_b)
					return true
				end
			end
			local mid = spot.arena_center(hero, pos)
			if mid and (mid - pos):Length2D() > 240 and live_boss_inv and live_boss_pos and (live_boss_pos - pos):Length2D() <= 1400 then
				set_task("hold")
				return true
			end
			if mid and (mid - pos):Length2D() > 240 then
				set_task("approach")
				if (now() or 0) >= (run.boss_walk_next or 0) then
					run.boss_walk_next = now() + 1.3
					walk_to(mid)
				end
				return true
			end
			local base_p = run.airlock_entry or run.prev_room_pos or run.stage_start_pos
			local base_a = nil
			if base_p then
				local ax, ay = pos.x - base_p.x, pos.y - base_p.y
				local al = math.sqrt(ax * ax + ay * ay)
				if al > 1 then base_a = math.atan(ay / al, ax / al) end
			end
			local angles = base_a
				and {base_a, base_a + 0.55, base_a - 0.55, base_a + 1.1, base_a - 1.1, base_a + 1.65, base_a - 1.65, base_a + 2.2, base_a - 2.2}
				or {0, 0.7, -0.7, 1.4, -1.4, 2.1, -2.1, 3.0, -3.0}
			for _, a in ipairs(angles) do
				local step_pt = Vector(pos.x + math.cos(a) * 750, pos.y + math.sin(a) * 750, pos.z)
				if (not GridNav.IsTraversable) or GridNav.IsTraversable(step_pt) then
					set_task("approach")
					walk_to(step_pt)
					return true
				end
			end
			log("boss: no walkable entry direction found — pushing straight in")
			local fwd = base_a and Vector(pos.x + math.cos(base_a) * 650, pos.y + math.sin(base_a) * 650, pos.z) or nil
			if fwd then
				set_task("approach")
				walk_to(fwd)
				return true
			end
			set_task("reposition")
			return true
		end
		if spot.active then
			if spot.best and not spot.point_inside(pos.x, pos.y, 40) then
				local dest = spot.safe_point_in(spot.best, spot.best.x, spot.best.y, pos.z, now())
				if dest and (dest - pos):Length2D() > 60 then
					set_task("spotlight_in")
					walk_to(dest)
					return true
				end
			end
			set_task("spotlight_in")
			return true
		end
		if hold then
			local greedy_hold = ui.fight:Get() and ui.fight_style and ui.fight_style:Get() == 2 and hp >= 0.44
			local min_roam_t = greedy_hold and 1 or 10
			if (is_boss_enc or wants("DefeatBoss")) and #fight.enemies(hero, pos, 3400) == 0 then
				local bmid2 = spot.arena_center(hero, pos)
				if bmid2 and (bmid2 - pos):Length2D() > 300 then
					set_task("approach")
					walk_to(bmid2)
					return true
				end
			end
			if ui.optional:Get() and (carrying_crystal(hero) or spot.escort_active(hero) ~= nil) and optional_safe(hero) and optional_step(hero) then
				return true
			end
			if hp >= 0.48 and hold_left and hold_left > min_roam_t then
				if not unsafe_loot and hold_left > min_roam_t + 3 and ui.optional:Get() and optional_safe(hero) and optional_step(hero) then
					return true
				end
				if not spot.active and not unsafe_loot then
					local need_r2 = hp < 0.72 or plates.mana_frac(hero) < 0.50
					local far_drop, fdinfo = nearest_pickup(hero, need_r2 and 1200 or 720, {safe_only = true, include_physical = true, coins_only = not need_r2, exit_pos = not free_wave and hold or nil, exit_left = hold_left})
					if far_drop and fdinfo and (fdinfo.pos - hold):Length2D() <= (hunt_reach or 2200) then
						if plates.approach_pickup(hero, far_drop, fdinfo, 4.0) then return true end
					end
					if hold_left > min_roam_t + 3 then
						local peers, _, team_c = plates.ally_info(hero)
						local roam = team_c or (peers[1] and peers[1].pos)
						local mspd = math.max(220, NPC.GetMoveSpeed(hero) or 320)
						local max_back = greedy_hold and 3000 or (hold_left - 9) * mspd * 0.62
						if roam and plates.exit_ahead(gate_filter, roam.x, roam.y) and (roam - pos):Length2D() > 520 and (roam - hold):Length2D() <= max_back then
							set_task("hunt")
							walk_to(roam)
							return true
						end
					end
					if hold_left > min_roam_t + 3 and hp >= 0.6 and ui.fight:Get() then
						local t_h = now()
						local hc = run.hold_hunt
						if not hc or t_h >= hc.until_t then
							local prey, prey_d = nil, math.huge
							local reach_h = math.min(hunt_reach or 2200, 2600)
							for _, u in ipairs(fight.enemies(hero, pos, 2600)) do
								local du = fight.dist(pos.x, pos.y, u.x, u.y)
								if du < prey_d and plates.exit_ahead(gate_filter, u.x, u.y) and fight.dist(u.x, u.y, hold.x, hold.y) <= reach_h then
									local up = Vector(u.x, u.y, pos.z)
									if plates.path_ok(pos, up) then prey, prey_d = up, du end
								end
							end
							hc = {pos = prey, until_t = t_h + 0.6}
							run.hold_hunt = hc
						end
						if hc.pos and (hc.pos - pos):Length2D() > 200 then
							set_task("hunt")
							walk_to(hc.pos)
							return true
						end
					end
					local far_crate = nearest_npc(hero, function(name, n) return plates.interact.resource_crate(hero, n, name) and not (run.loot_crate_skip and run.loot_crate_skip[n]) end, need_r2 and 900 or 360)
					if far_crate and ext.can_break_crate(hero, is_boss_stage) and (Entity.GetAbsOrigin(far_crate) - hold):Length2D() <= (hunt_reach or 2200) then
						return plates.hit_crate(hero, far_crate)
					end
				end
			end
			if free_wave and not gate_filter then return plates.wave_search(hero, pos, wave_exit) end
			local wait_pt = (open and hold_left and hold_left <= 6 and hold_exit) or hold
			local tol = (hold_left and hold_left <= 8) and 130 or 200
			if (hp >= 0.45 or (hold_left and hold_left <= 12)) and (wait_pt - pos):Length2D() > tol then
				set_task("to_exit")
				walk_to(wait_pt)
			else
				set_task("hold")
			end
			return true
		end
		if free_wave then return plates.wave_search(hero, pos, wave_exit) end
		local ally_lead = nil
		if open then
			local _, rpeers_g = plates.ally_info(hero)
			ally_lead = rpeers_g and rpeers_g[1] and rpeers_g[1].pos or nil
		end
		local nav_goal = (open and (run.arrow or exit_spot(hero, true) or ally_lead))
			or ((not is_brawl) and (not is_bonus_closed) and ui.objectives:Get() and (open or not wants("DefeatBoss")) and (exit_spot(hero, true) or hint_spot(hero)))
			or (open and ally_lead)
			or ((not is_brawl) and (not is_bonus_closed) and hint_spot(hero))
			or nil
		if is_brawl and not nav_goal then
			local bmid = sready.find_room_origin(hero, "brawl") or spot.arena_center(hero, pos)
			if bmid and (bmid - pos):Length2D() > 260 then
				set_task("sideshow", "brawl roam")
				walk_to(bmid)
				return true
			end
		end
		if nav_goal and (nav_goal - pos):Length2D() > 260 then
			set_task("to_exit")
			walk_to(nav_goal, true)
			return true
		end
		if ui.sideshows:Get() and not open and not is_brawl and not bonus_done_early and not is_boss_stage and not is_boss_enc
			and sready.step(hero, "start", nil, {strict = true, rect_ok = true, quad_ok = true}) then
			return true
		end
		if not open and not is_brawl and quiet_no_enemies and (wants("DefeatBoss") or wants("StandOnPressurePlate") or is_boss_enc) then
			local amid = hint_spot(hero) or spot.arena_center(hero, pos)
			if amid and (amid - pos):Length2D() > 280 then
				set_task(wants("StandOnPressurePlate") and "plate_go" or "approach")
				walk_to(amid, false)
				log("boss: anti-afk -> stepping into the room", string.format("%.0f,%.0f", amid.x, amid.y))
				return true
			end
		end
	end
	local curtain_quiet = (not open) and (not is_brawl) and quiet_no_enemies
		and (wants("DefeatBoss") or is_boss_stage or (next(run.objectives or {}) == nil)
			or ((shared.round_num or 0) >= 13)
			or (run.curtain_opened_at ~= nil and (now() - run.curtain_opened_at) <= 30.0))
	if curtain_quiet then
		local peers_c = plates.ally_info(hero)
		local best_ally_pt, best_ally_d = nil, 0
		for _, pr in ipairs(peers_c or {}) do
			local dp = (pr.pos - pos):Length2D()
			local ds = run.stage_start_pos and (pr.pos - run.stage_start_pos):Length2D() or dp
			if dp > 240 and dp < 4800 and ds > 200 and ds > best_ally_d then
				best_ally_pt, best_ally_d = pr.pos, ds
			end
		end
		if best_ally_pt then
			set_task("approach")
			walk_to(best_ally_pt, false)
			return true
		end
		local push = hint_spot(hero) or spot.arena_center(hero, pos)
		if push and (push - pos):Length2D() > 120 then
			set_task("approach")
			walk_to(push, false)
			return true
		end
		local best_ray_pt, best_ray_d = nil, 0
		for k = 0, 15 do
			local a = k * (math.pi / 8)
			local ux, uy = math.cos(a), math.sin(a)
			local clear_d = 0
			for dd = 120, 1800, 100 do
				local tp = Vector(pos.x + ux * dd, pos.y + uy * dd, pos.z)
				if (not GridNav.IsTraversable) or GridNav.IsTraversable(tp) then
					clear_d = dd
				else
					break
				end
			end
			if clear_d > best_ray_d then
				best_ray_d = clear_d
				local step_len = math.max(380, math.min(920, clear_d * 0.65))
				best_ray_pt = Vector(pos.x + ux * step_len, pos.y + uy * step_len, pos.z)
			end
		end
		if best_ray_pt and best_ray_d >= 360 then
			set_task("approach")
			walk_to(best_ray_pt, false)
			return true
		end
	end
	if wants("DefeatBoss") and #fight.enemies(hero, pos, 3200) == 0 and not backstage_open() then
		local push = spot.arena_center(hero, pos) or hint_spot(hero)
		if push and (push - pos):Length2D() > 80 then
			set_task("approach")
			walk_to(push, false)
			log("anti-afk failsafe: no branch matched, forcing entry step")
			return true
		end
	end
	set_task("idle")
	return false
end

