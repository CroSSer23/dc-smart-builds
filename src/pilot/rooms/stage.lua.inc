local function stage_step(hero)
	local pos = Entity.GetAbsOrigin(hero)
	if not run.safe then run.safe = pos end
	local unsafe_loot = ext.loot_unsafe(hero, fight.enemies(hero, pos, 650))
	if __hero_channel_like(hero) and not spot.active and not backstage_open() and hp_frac(hero) >= 0.24
		and (not ui.fight:Get() or #fight.enemies(hero, pos, 520) < 6) then
		set_task("optional", "channel")
		return true
	end
	if ui.fight:Get() and wants("DefeatBoss") then
		run.survive_boss = boss_out_of_reach(hero)
	else
		run.boss_samples, run.boss_hopeless, run.survive_boss = nil, nil, false
	end
	if ui.sideshows:Get() then
		local skind = side.detect_kind(hero)
		if skind then
			local ok_ss, res_ss = pcall(sideshow_step, hero, skind)
			if not ok_ss then
				log("sideshow error", skind, tostring(res_ss))
			elseif res_ss then
				return true
			end
		end
	end
	local bonus_done_early = run.brawl_done or side.brawl_done or side.mbox_done or side.cannon_done or side.globe_done or side.uni_done or side.rope_done
	local holdout_wait = NPC.HasModifier(hero, "modifier_dark_carnival_holdout_waiting")
	local plate_hold = run.objectives.StandOnPressurePlate == true and NPC.HasModifier(hero, PLATE)
		and run.encounter == "combat_13_holdout_stadium" and now() - (run.stage_start_at or now()) < 20
		and not (run.holdout_go_at and run.holdout_go_at >= (run.stage_start_at or now()) and run.holdout_go_at <= now())
		and #fight.enemies(hero, pos, 900) == 0
	local holdout_wave_live = (not plate_hold) and (run.objectives.StandOnPressurePlate == true)
		and (wants("Survive") or (phase_left() ~= nil) or (#fight.enemies(hero, pos, 2800) > 0))
	local on_stage_plate = (not holdout_wave_live)
		and (plate_hold or wants("StandOnPressurePlate") or (holdout_wait and NPC.HasModifier(hero, PLATE))
			or (run.objectives.StandOnPressurePlate == true and NPC.HasModifier(hero, PLATE) and not wants("Survive") and phase_left() == nil))
	if ui.objectives:Get() and on_stage_plate and not backstage_open() and not bonus_done_early then
		local near_e = ui.fight:Get() and fight.enemies(hero, pos, 600) or {}
		if #near_e == 0 then
			if sready.holdout_plate_step(hero) then return true end
			if wants("StandOnPressurePlate") then
				if stand_on_plate(hero) then return true end
				local _, rp_st, tc_st = plates.ally_info(hero)
				local anc_st = (rp_st[1] and rp_st[1].pos) or tc_st
				if sready.step(hero, "plate", anc_st, {rect_ok = true, quad_ok = true}) then return true end
				local fwd = hint_spot(hero) or run.arrow or exit_spot(hero, true) or spot.arena_center(hero, pos)
				if fwd and (fwd - pos):Length2D() > 260 then
					set_task("plate_go")
					walk_to(fwd, false)
					return true
				end
			elseif NPC.HasModifier(hero, PLATE) then
				if NPC.IsRunning(hero) then order(ORDER.DOTA_UNIT_ORDER_STOP) end
				set_task("plate", "holdout")
				return true
			end
		end
	end
	if wants("DefeatBoss") and not run.backstage_event and not run.arrow and (run.backstage_open or run.boss_killed) then
		run.backstage_open, run.boss_killed, run.backstage_since = false, false, nil
	end
	local open = backstage_open()
	run.stage_start_at = run.stage_start_at or now()
	if not open and run.had_boss_obj and run.objectives.DefeatBoss ~= false
		and (now() - run.stage_start_at) >= 15 then
		local _, rpeers = plates.ally_info(hero)
		local far_ready = false
		for _, rp in ipairs(rpeers) do
			if not run.stage_start_pos or (rp.pos - run.stage_start_pos):Length2D() > 1200 then
				far_ready = true
				break
			end
		end
		if far_ready then
			local boss_alive = false
			for _, u in ipairs(fight.enemies(hero, pos, 4500)) do
				local un = NPC.GetUnitName(u.npc) or ""
				if un:find("_automaton$") or (spot.is_boss_unit and spot.is_boss_unit(un)) then
					boss_alive = true
					break
				end
			end
			if not boss_alive then
				if not run.boss_killed then run.boss_killed_at = now() end
				run.boss_killed = true
				shared.boss_killed = true
				local enc_g = (run.encounter or ""):lower()
				if enc_g:find("cogliacci_transformed", 1, true) or enc_g:find("ringmaster", 1, true) or enc_g:find("final", 1, true) then shared.final_boss_killed = true end
				run.backstage_open = true
				open = true
				log("gate OPEN (ally on ready plate after boss)")
			end
		end
	end
	local roshan, roshan_pos, roshan_dist = plates.find_roshan(hero)
	local roshan_live = roshan_pos ~= nil
	local arena_held = ext.arena_held(hero)
	if not open then run.opt_open_since = nil end
	if open and not roshan_live and not run.in_vestibule and not run.backstage_since
		and (not run.opt_open_since or now() - run.opt_open_since < 6)
		and (not phase_left() or phase_left() <= 0 or phase_left() > 8) and ui.optional:Get()
		and (carrying_crystal(hero) or spot.escort_active(hero) ~= nil)
		and optional_safe(hero) and optional_step(hero) then
		if not run.opt_open_since then run.opt_open_since = now() end
		return true
	end
	local want_exit = ui.objectives:Get() and (open or roshan_live)
		and (roshan_live or wants("GetBackstage") or run.backstage_open or run.boss_killed
			or run.objectives.Survive == true or run.objectives.DefeatBoss == true or run.arrow ~= nil)
	local exit_goal = want_exit and (run.arrow or (run.exit_route and run.exit_route.arrow and run.exit_route.goal)
		or exit_spot(hero, true) or hint_spot(hero) or run.last_exit_goal) or nil
	if want_exit and exit_goal then
		local t_now = now()
		local fleft = phase_left()
		if fleft and fleft < 1 and run.arrow then fleft = run.ten_left and math.max(0, 10 - (t_now - run.ten_left)) or nil end
		if fleft and fleft <= 0 and not roshan_live then fleft = nil end
		local finale_phase = (fleft and fleft > 0) and (fleft > 20 and 1 or (fleft > 8 and 2 or 3)) or (roshan_live and 2 or 1)
		if finale_phase == 3 and fight.dist(pos.x, pos.y, exit_goal.x, exit_goal.y) <= 360 then run.finale_commit_until = t_now + 1.3 end
		local enc_c = (run.encounter or ""):lower()
		local is_boss_room_now = run.boss_killed or run.objectives.DefeatBoss == true or run.had_boss_obj
			or enc_c:find("automaton", 1, true) ~= nil or enc_c:find("boss", 1, true) ~= nil
			or enc_c:find("cogliacci", 1, true) ~= nil or enc_c:find("ringmaster", 1, true) ~= nil
			or enc_c:find("puppet", 1, true) ~= nil
		local boss_just_died = (not roshan_live) and is_boss_room_now
			and (ui.boss_coins and ui.boss_coins:Get())
		if boss_just_died and not run.boss_killed_at then run.boss_killed_at = t_now end
		local greedy = run.greedy_until ~= 0 and ui.fight:Get() and (ui.fight_style and ui.fight_style:Get() == 2 and "bold"
			or open and not run.in_vestibule and ui.exit_farm:Get() and "careful")
		if not greedy and run.greedy_until ~= 0 then run.greedy_until = nil end
		local bold = greedy == "bold"
		local exit_time = (greedy or boss_just_died) and plates.travel_time(hero, pos, exit_goal) or math.huge
		local g_left = fleft and fleft > 0 and (not bold or hp_frac(hero) < 0.6) and fleft or nil
		if boss_just_died and not run.backstage_since and run.objectives.GetBackstage ~= true
			and (exit_goal - pos):Length2D() > 420 and finale_phase ~= 3 and (t_now - (run.boss_killed_at or t_now)) < 10 and hp_frac(hero) > 0.25 then
			local sweep_r = (fleft == nil or fleft > 14) and 3000 or 1400
			local b_coin, b_info = nearest_pickup(hero, sweep_r, {fast = true, coins_only = true, boss_sweep = true, check_path = true, safe_only = true, include_physical = true})
			local in_spot_ok = (not spot.active) or (b_info and spot.point_inside(b_info.pos.x, b_info.pos.y, 44))
			if b_coin and b_info and in_spot_ok then
				local near_threat = fight.enemies(hero, pos, 420)
				if #near_threat == 0 or hp_frac(hero) > 0.50 then
					if plates.approach_pickup(hero, b_coin, b_info, 3.6) then
						return true
					end
				end
			elseif (t_now - (run.boss_killed_at or t_now)) < 1.35 and run.last_boss_pos
				and (run.last_boss_pos - pos):Length2D() < 1400 and #fight.enemies(hero, pos, 500) == 0 then
				run.next_pickup_scan = 0
				set_task("pickup")
				return true
			end
		end
		local enc_side = run.encounter or ""
		if run.greedy_until ~= 0 and (enc_side:find("^bonus_") or enc_side:find("^sideshow_") or enc_side:find("^minigame_")) then
			run.greedy_until = 0
			log("sideshow done -> exit")
		end
		local g_rs = roshan_live and math.max(450, NPC.GetMoveSpeed(roshan) or 0)
		local g_eta = greedy and g_rs and fight.dist(roshan_pos.x, roshan_pos.y, exit_goal.x, exit_goal.y) / g_rs or math.huge
		local g_margin = g_eta < math.huge and g_eta - plates.travel_time(hero, pos, exit_goal, true) or math.huge
		local g_out = greedy and run.greedy_until and run.greedy_out
		if g_out and roshan_live then g_out.rosh, g_out.seen_at = true, t_now end
		if g_out and g_out.away then
			if run.in_vestibule or (run.exit_route and (run.exit_route.phase or "approach") ~= "approach") then
				run.greedy_until = 0
			elseif g_out.n < 4 and t_now - g_out.at >= 3 and hp_frac(hero) >= 0.6
				and ((not roshan_live and not g_out.rosh) or (roshan_live and (roshan_dist or 0) >= 2700 and g_eta - exit_time >= 8)) then
				g_out.away = nil
				run.backstage_since, run.exit_route, run.last_move, run.greedy_hp, run.greedy_hold, run.greedy_seen = nil, nil, nil, nil, nil, t_now
				log("greedy: back to the fight", string.format("roshan %.0f", roshan_live and roshan_dist or -1))
			end
		end
		if greedy and run.greedy_until ~= 0 and not (g_out and g_out.away)
			and (run.had_survive_obj or not (run.had_boss_obj or run.boss_killed or wants("DefeatBoss"))) then
			if not run.greedy_until then run.greedy_until, run.greedy_logged, run.greedy_hp, run.greedy_hold, run.greedy_seen, run.greedy_out = t_now + 150, nil, nil, nil, t_now, {n = 0, rosh = roshan_live} end
			local g_hp = hp_frac(hero)
			local g_gh = run.greedy_hp
			local g_ed = (exit_goal - pos):Length2D()
			local g_why, g_stay = nil, nil
			local g_seen = run.greedy_out.rosh
			local g_fit = bold and g_hp >= 0.6
			local g_lead = bold and 0 or 1.25 * (shared.memory_level and shared.memory_level("exit") or 0)
			local g_crowd = not g_fit or (g_hp < 0.8 and g_eta - exit_time or g_margin) < 6
			local g_ms = math.max(100, NPC.GetMoveSpeed(hero) or 300)
			local g_team, g_near = ally_anchor(hero, pos.x, pos.y)
			local g_with_team = bold and g_team and fight.dist(pos.x, pos.y, g_team.x, g_team.y) < 1200 and (g_near or math.huge) < 1200 and g_hp > 0.55
			local function g_worth(u, d)
				local back = fight.dist(u.x, u.y, exit_goal.x, exit_goal.y)
				if g_left then return d <= 700 or back <= math.min(3000, (g_left - exit_time - 6) * 120) end
				if not g_rs then return not g_seen or d <= 700 or back <= 2600 end
				local gap = math.min(fight.dist(roshan_pos.x, roshan_pos.y, u.x, u.y), fight.dist(roshan_pos.x, roshan_pos.y, exit_goal.x, exit_goal.y))
				return gap > 1500 and (d <= 350 or back <= 3000 and gap / g_rs > (d + 1.2 * back) / g_ms + 1.5)
			end
			if t_now >= run.greedy_until then
				g_why = "time cap"
			elseif g_hp < (bold and 0.40 or 0.6) then
				g_why, g_stay = "low hp", true
			elseif g_gh and t_now - g_gh.t < 2 and g_hp < 0.6 and g_gh.hp - g_hp > 0.12 then
				g_why, g_stay = "taking damage", true
			elseif roshan_live and ((roshan_dist or math.huge) < 2200 or g_margin < 3.5
				or (not bold or g_hp < 0.8) and g_eta - exit_time < 4 + g_lead) then
				g_why, g_stay = "roshan near", true
			elseif g_left and g_left <= exit_time + 8 + g_lead then
				g_why, g_stay = "phase timer", true
			elseif not g_left and not roshan_live and g_seen and t_now - (run.greedy_out.seen_at or 0) > 3 and g_ed > 3200 then
				g_why, g_stay = "far from exit", true
			end
			if not g_gh or t_now - g_gh.t > 1.5 then run.greedy_hp = {t = t_now, hp = g_hp} end
			local g_pack, g_far, g_fd = {}, nil, (g_seen or not bold) and 3000 or 9000
			if not g_why then
				local g_all = fight.enemies(hero, pos, g_fd)
				size_up(g_all, hero)
				local g_reach = spot.filter_reachable(pos, g_all, t_now, hero)
				local g_close = 0
				for _, u in ipairs(g_all) do
					local d = fight.dist(pos.x, pos.y, u.x, u.y)
					if g_crowd and ((u.big and not (g_with_team and g_hp >= 0.6)) or u.hero or (u.name or ""):lower():find("roshan", 1, true)) and d <= 700 then
						g_why, g_stay = "big enemy", true
						break
					end
					if d <= 260 then g_close = g_close + 1 end
				end
				for _, u in ipairs(g_reach) do
					local d = fight.dist(pos.x, pos.y, u.x, u.y)
					if d <= 700 and not u.decoy then run.greedy_seen = t_now end
					if not u.hero and not u.decoy and (g_with_team or not g_crowd or not u.big) and (d <= 1400 or (d < g_fd and g_hp >= 0.55)) and g_worth(u, d) then
						if d <= 1400 then g_pack[#g_pack + 1] = u else g_far, g_fd = u, d end
					end
				end
				if not g_why and g_crowd and g_close >= (NPC.IsRanged(hero) and 2 or 3) * (g_fit and (g_with_team or not NPC.IsRanged(hero)) and 2 or 1) then g_why, g_stay = "surrounded", true end
				if #g_pack > 0 or g_far then run.greedy_seen = t_now end
				if not g_why and t_now - (run.greedy_seen or t_now) > (bold and (g_left and 30 or #g_reach > 0 and 12) or 4) then g_why = "no mobs" end
				if g_crowd and not g_with_team and crowd_weight(hero, g_all, 700) > engage_limit(hero, g_hp) * (g_fit and 2.25 or 1.25) then g_why, g_stay = "heavy pack", true end
			end
			if not g_why then
				if #g_pack > 0 then
					if not run.greedy_logged then
						run.greedy_logged = true
						log("greedy: hunting near exit", #g_pack, string.format("hp %.2f exit_d %.0f fleft %s", g_hp, g_ed, fleft and string.format("%.1f", fleft) or "-"))
					end
					local g_prev = DC_COMBAT.careful
					DC_COMBAT.careful = function() return true end
					local g_pc, g_r = pcall(combat_step, hero, g_pack, nil, 0.5, g_rs and exit_goal or nil)
					DC_COMBAT.careful = g_prev
					if not g_pc then log("greedy: combat error", tostring(g_r)) end
					if g_pc and g_r then
						run.greedy_hold, run.progress = nil, nil
						return true
					end
				end
				set_task("hunt", "greedy")
				local g_to = g_far and #g_pack == 0 and Vector(g_far.x, g_far.y, pos.z)
				if g_to and stalled(pos, g_to, 4) then
					spot.mark_bad_target(g_far.npc, t_now, 9)
					run.progress, g_to = nil, nil
				end
				if g_to then
					run.greedy_hold = nil
					walk_to(g_to, false)
				elseif g_ed > 600 then
					run.greedy_hold = nil
					walk_to(exit_goal + (pos - exit_goal):Normalized() * 450, false)
				elseif not run.greedy_hold then
					run.greedy_hold = true
					order(ORDER.DOTA_UNIT_ORDER_HOLD_POSITION)
				end
				return true
			end
			run.greedy_logged, run.greedy_hp, run.greedy_hold, run.greedy_seen = nil, nil, nil, nil
			if g_stay and bold then
				local o = run.greedy_out or {n = 0}
				run.greedy_out, o.away, o.at, o.n = o, true, t_now, o.n + 1
			else
				run.greedy_until = 0
			end
			log("greedy: done (" .. g_why .. "), " .. (g_stay and bold and "to the gate" or "entering exit"),
				g_rs and string.format("roshan %.0f speed %.0f margin %.1f", roshan_dist or -1, NPC.GetMoveSpeed(roshan) or 0, g_margin) or "")
		end
		if not run.backstage_since and open then
			run.backstage_since = t_now
			run.bend, run.retry_bend, run.nav_stick, run.len_path, run.exit_jam = nil, nil, nil, nil, nil
			run.barrier_cache, run.barrier_locked, run.barrier_tgt, run.in_vestibule, run.curtain_hold_t = nil, nil, nil, nil, nil
			run.spot, run.mv, run.last_move, run.stuck_dirs = nil, nil, nil, nil
			run.exit_push, run.exit_push_ban, run.skirt = nil, nil, nil
			run.exit_route, run.progress, run.door_side_t = nil, nil, nil
			run.rush_commit_until, run.rush_blk_at = nil, nil
			run.finale_commit_until = nil
			run.opt_open_since = nil
			plates.clear_nav_cache()
			shared.kiting_until = 0
			log("gate OPEN -> rushing exit", string.format("%.0f,%.0f (d=%.0f)", exit_goal.x, exit_goal.y, (exit_goal - pos):Length2D()))
		end
