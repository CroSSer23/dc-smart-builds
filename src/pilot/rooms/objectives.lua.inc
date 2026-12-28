	if not unsafe_loot and not hold and not exit_priority and ui.optional:Get() and wants("Survive") and optional_safe(hero) and optional_step(hero) then return true end
	local is_brawl = (run.encounter == "bonus_player_battle") and not open
		and not run.brawl_done and not side.brawl_done
		and (run.brawl_state ~= nil and run.brawl_state.started == true and not run.brawl_state.done)
	local push_goal = corridor_goal
	if not is_brawl and not is_bonus_closed and not push_goal and not arena_held and ui.objectives:Get() and not wants("Survive") and not wants("DefeatBoss") then
		push_goal = (open and run.arrow) or hint_spot(hero) or (not run.timed_stage and exit_spot(hero)) or nil
	end
	local enc_l = (run.encounter or ""):lower()
	local is_boss_enc = enc_l:find("boss", 1, true) ~= nil or enc_l:find("cogliacci", 1, true) ~= nil
		or enc_l:find("automaton", 1, true) ~= nil or enc_l:find("puppet", 1, true) ~= nil
		or enc_l:find("finale", 1, true) ~= nil or enc_l:find("ringmaster", 1, true) ~= nil
		or enc_l:find("king", 1, true) ~= nil
		or enc_l:find("combat_14", 1, true) ~= nil or enc_l:find("combat_15", 1, true) ~= nil or enc_l:find("combat_16", 1, true) ~= nil
		or ((shared.round_num or 0) >= 14)
	local live_boss, live_boss_pos, live_boss_inv = nil, nil, false
	if not open and not run.boss_killed then
		live_boss, live_boss_pos, live_boss_inv = spot.find_any_boss(hero, pos)
	end
	local is_survive_wave = wants("Survive") and not wants("DefeatBoss")
	local is_boss_stage = (not open and not run.boss_killed and not is_survive_wave)
		and (wants("DefeatBoss") or run.had_boss_obj
			or (spot.boss ~= nil and spot.is_stage_boss(spot.boss))
			or (live_boss ~= nil and spot.is_stage_boss(live_boss))
			or is_boss_enc)
	if is_boss_stage then
		local t_bp = now()
		local hp_low = hp_frac(hero)
		if hp_low < 0.46 and t_bp >= (run.boss_pickup_cd or 0) then
			local near_foes = fight.enemies(hero, pos, 580)
			local close_danger = false
			local already_orb = run.pickup_watch ~= nil and hp_low < 0.30
			local mob_cut = already_orb and 205 or 340
			local boss_cut = already_orb and 440 or 560
			for _, u in ipairs(near_foes) do
				local ud = fight.dist(pos.x, pos.y, u.x, u.y)
				if (u.big and ud < boss_cut) or ud < mob_cut then
					close_danger = true
					break
				end
			end
			if close_danger then
				run.boss_pickup_cd = t_bp + 2.2
			else
				local pick_r = (hp_low < 0.30 and #near_foes == 0) and 1700 or 1250
				local hdrop, hinfo = nearest_pickup(hero, pick_r, {fast = true, safe_only = true, heal_priority = true, heal_only = true, hp_thresh = 0.62, include_physical = true})
				if hdrop and hinfo then
					local in_spot_ok = (not spot.active) or spot.point_inside(hinfo.pos.x, hinfo.pos.y, 44)
					local path_clear = true
					local sx, sy = hinfo.pos.x - pos.x, hinfo.pos.y - pos.y
					local slen2 = sx * sx + sy * sy
					if slen2 > 100 then
						for _, u in ipairs(fight.enemies(hero, pos, pick_r + 300)) do
							if u.big then
								local proj = ((u.x - pos.x) * sx + (u.y - pos.y) * sy) / slen2
								if proj > 0.05 and proj < 0.95 then
									local cx, cy = pos.x + sx * proj, pos.y + sy * proj
									if fight.dist(u.x, u.y, cx, cy) < 460 then
										path_clear = false
										break
									end
								end
							end
						end
					end
					if in_spot_ok and path_clear then
						if ui.fight:Get() then
							local poke_h = fight.enemies(hero, pos, 1100)
							if #poke_h > 0 then fight_step(hero, poke_h, true, true, {kiting = true, max_cp = 0.16}) end
						end
						if plates.approach_pickup(hero, hdrop, hinfo, 3.2) then return true end
					end
				end
			end
		end
	end
	if ui.fight:Get() and not arena_held and not spot.active and not exit_priority and not is_brawl and plates.mana_frac(hero) < 0.25 and #fight.enemies(hero, pos, 600) == 0 then
		local mdrop, minfo = nearest_pickup(hero, 600, {fast = true, safe_only = true, include_physical = true, mp_thresh = 0.9})
		if mdrop and minfo and (minfo.kind == "mana" or (minfo.kind == "other" and not minfo.phys)) and plates.approach_pickup(hero, mdrop, minfo, 3.6) then return true end
		local mcrate = nearest_npc(hero, function(name, n)
			return plates.interact.resource_crate(hero, n, name) and not (run.loot_crate_skip and run.loot_crate_skip[n])
		end, 450)
		if mcrate and ext.can_break_crate(hero, is_boss_stage) then return plates.hit_crate(hero, mcrate) end
	end
	if ui.fight:Get() then
		local radius = (is_boss_stage or is_brawl) and 3400 or 1400
		local raw_units = fight.enemies(hero, pos, radius)
		if is_boss_stage and not is_brawl and #raw_units > 0 then
			local fresh_bs = now() - (run.stage_start_at or 0) < 12.0
			local prev_bs, exit_bs, team_bs = nil, nil, nil
			if fresh_bs then
				prev_bs, exit_bs = run.prev_room_pos, exit_spot(hero)
				team_bs = select(3, plates.ally_info(hero))
			end
			local my_ex_d = exit_bs and fight.dist(pos.x, pos.y, exit_bs.x, exit_bs.y) or nil
			local my_pr_d = prev_bs and fight.dist(pos.x, pos.y, prev_bs.x, prev_bs.y) or nil
			local my_tm_d = team_bs and fight.dist(pos.x, pos.y, team_bs.x, team_bs.y) or nil
			local filtered = {}
			for _, u in ipairs(raw_units) do
				local is_b = u.big or (u.prio_destroy ~= nil) or spot.is_boss_unit(u.name, u.npc)
				local du = fight.dist(pos.x, pos.y, u.x, u.y)
				local keep = is_b or (du <= 1400)
				if keep and not is_b and fresh_bs and du > 550 then
					if prev_bs and my_pr_d and fight.dist(u.x, u.y, prev_bs.x, prev_bs.y) + 450 < my_pr_d then
						keep = false
					elseif exit_bs and my_ex_d and fight.dist(u.x, u.y, exit_bs.x, exit_bs.y) > my_ex_d + 650 then
						keep = false
					elseif team_bs and my_tm_d and my_tm_d > 750 and fight.dist(u.x, u.y, team_bs.x, team_bs.y) > my_tm_d + 650 then
						keep = false
					end
				end
				if keep then filtered[#filtered + 1] = u end
			end
			raw_units = filtered
		end
		if is_boss_stage and live_boss and not is_brawl and not run.survive_boss and not arena_held
			and ui.exp_tactics:Get() and spot.follow_cog(hero, live_boss, live_boss_inv, raw_units, pos, now()) then return true end
		raw_units = plates.exit_targets(raw_units, gate_filter)
		local units, has_reach = spot.filter_reachable(pos, raw_units, now(), hero)
		units = spot.phase_targets(units, now())
		run.team_goal = nil
		if free_wave and not (push_goal or is_boss_stage or is_brawl or open or run.minigame
			or run.in_airlock or arena_held or run.guard_zone or run.survive_boss or fight.lc_duel_live(hero, now()) or carrying_crystal(hero))
			and wave_exit and wants("Survive") and not (run.exit_pole and (hold_left or 99) <= 40) then
			run.team_goal = TEAM.regroup(hero, pos, wave_exit, hold_left, run.encounter, now())
			if run.team_goal then
				set_task("regroup")
				if #units == 0 then
					walk_to(run.team_goal, false)
					return true
				end
				if combat_step(hero, units, waypoint(pos, run.team_goal), 2.15, nil, run.team_goal) then return true end
			end
		end
		if run.axe_boxes and free_wave and not (push_goal or retreat_hint or is_boss_stage or open
			or is_brawl or carrying_crystal(hero)) then
			local left = hold_left or phase_left()
			if ((left and left > 8) or (not left and run.stage_start_at and now() - run.stage_start_at < 4))
				and ext.axe_wave_box(hero, pos, raw_units, now()) then return true end
		end
		if #units > 0 and (has_reach or not is_boss_stage) then
			run.combat_since = run.combat_since or now()
			if not is_boss_stage and not is_brawl and not exit_priority and not arena_held and not spot.active
				and plates.mana_frac(hero) < 0.25 and hp_frac(hero) >= 0.45 and not PILOT.yielding(now())
				and #fight.enemies(hero, pos, 450) == 0 and plates.loot_low(hero, 420, 330) then
				return true
			end
			if is_boss_stage and not run.survive_boss and not is_brawl
				and (wants("DefeatBoss") or (live_boss and spot.is_stage_boss(live_boss))) then
				if combat_step(hero, units) then return true end
			elseif push_goal and (push_goal - pos):Length2D() > 280 then
				local p_pull = corridor_goal and 1.15 or 1.45
				if combat_step(hero, units, waypoint(pos, push_goal), p_pull, nil, push_goal, false) then return true end
			else
				local anchor_ok = not free_wave and (not is_boss_stage or run.survive_boss)
				local eff_hold = anchor_ok and hold or nil
				local eff_pull = anchor_ok and anchor_pull or nil
				if run.survive_boss and eff_hold and (eff_hold - pos):Length2D() > 515 then
					if combat_step(hero, units, waypoint(pos, eff_hold), eff_pull, eff_hold, eff_hold) then return true end
				elseif combat_step(hero, units, nil, eff_pull, eff_hold, nil, false, nil, retreat_hint) then return true end
			end
		else
			run.combat_since = nil
		end
		if arena_held and ext.arena_wait(hero, arena_held) then return true end
	end
	if exit_priority and not spot.active and (hold or run.survive_boss) then
		if sustain(hero) then return true end
		if early_exit and ui.fight:Get() and not unsafe_loot then
			local drop, dinfo = nearest_pickup(hero, 460, {safe_only = true, include_physical = true,
				coins_only = hp_frac(hero) >= 0.72 and plates.mana_frac(hero) >= 0.50, exit_pos = hold, exit_left = math.min(hold_left, 14)})
			if drop and plates.approach_pickup(hero, drop, dinfo, 3.0) then return true end
		end
		local dest = (open and hold_left and hold_left <= 6 and hold_exit) or hold
		if dest and (dest - pos):Length2D() > 160 then
			set_task("to_exit")
			walk_to(dest, false)
		else
			if run.task ~= "hold" and NPC.IsRunning(hero) then order(ORDER.DOTA_UNIT_ORDER_HOLD_POSITION) end
			set_task("hold")
		end
		return true
	end
	if run.survive_boss and hold and not open then
		local aim = hold_left and hold_left <= 6 and hold_exit or hold
		set_task("to_exit")
		if (aim - pos):Length2D() > 145 then walk_to(aim, false) end
		return true
	end
	local quiet_no_enemies = #fight.enemies(hero, pos, 3200) == 0
	local enc_low = (run.encounter or ""):lower()
	local pads_allowed = open or wants("StandOnPressurePlate") or (not wants("DefeatBoss") and not is_boss_stage and not is_boss_enc)
	local may_have_start_pads = pads_allowed and (not open) and (not bonus_done_early) and (not is_brawl) and (wants("StandOnPressurePlate")
		or enc_low:find("^bonus_") ~= nil
		or enc_low:find("stage_3", 1, true) ~= nil or enc_low:find("act2_3", 1, true) ~= nil
		or enc_low:find("holdout", 1, true) ~= nil)
	if pads_allowed and ui.objectives:Get() and (not wants("Survive") or (hold_left and hold_left <= 4)) then
		local _, rpeers, team_c = plates.ally_info(hero)
		local valid_rpeers = rpeers
		if not open and not wants("StandOnPressurePlate") and #rpeers > 0 then
			local stage_age = now() - (run.stage_start_at or 0)
			if stage_age < 8.0 and run.stage_start_pos then
				valid_rpeers = {}
				for _, rp in ipairs(rpeers) do
					if (rp.pos - run.stage_start_pos):Length2D() > 850 then
						valid_rpeers[#valid_rpeers + 1] = rp
					end
				end
			end
		end
		if #valid_rpeers > 0 and (open or (not bonus_done_early and not is_brawl)) then
			if open then
				local rp_d = (valid_rpeers[1].pos - pos):Length2D()
				if rp_d > 520 then
					set_task("backstage")
					walk_to(valid_rpeers[1].pos, false)
					return true
				end
				if stand_on_plate(hero, valid_rpeers[1].pos, 520) then return true end
			else
				if stand_on_plate(hero) then return true end
				if sready.step(hero, "plate", valid_rpeers[1].pos, {rect_ok = true, quad_ok = true}) then return true end
			end
		elseif quiet_no_enemies and not open and not bonus_done_early and not is_brawl then
			local team_ahead = team_c and (team_c - pos):Length2D() > 500
			if may_have_start_pads or team_ahead then
				local cl_anchor = team_ahead and team_c or (hint_spot(hero) or run.arrow or pos)
				local cl = plates.find_cluster(hero, cl_anchor, 4200, run.stage_start_pos, 680)
				if #cl >= 3 and (may_have_start_pads or (team_c and (cl[1] - team_c):Length2D() <= 750)) then
					if stand_on_plate(hero) then return true end
					if sready.step(hero, "plate", cl[1], {rect_ok = true, quad_ok = true}) then return true end
				end
			end
			if sready.step(hero, "plate", team_c, {strict = true, rect_ok = true, quad_ok = may_have_start_pads}) then return true end
		end
	end
	if ui.objectives:Get() and wants("OpenEliteChest") then
		local chest = nearest_npc(hero, function(name, n)
			return name == "npc_dota_dark_carnival_elite_chest" and plates.interact.chest_available(n, name)
		end)
		if chest and plates.interact.chest(hero, chest) then return true end
	end
	if ui.fight:Get() and not is_boss_stage and not is_brawl and not hold and not spot.active and quiet_no_enemies
		and (hp_frac(hero) < 0.45 or plates.mana_frac(hero) < 0.25) and plates.loot_low(hero, 950, 900) then
		return true
	end
	if ui.objectives:Get() and open and (wants("GetBackstage") or (run.arrow and not wants("Survive") and not wants("DefeatBoss"))) then
		if run.arrow then
			if (run.arrow - pos):Length2D() > 250 then
				set_task("backstage")
				walk_to(run.arrow)
				return true
			end
			return stand_on_plate(hero)
		end
	end
