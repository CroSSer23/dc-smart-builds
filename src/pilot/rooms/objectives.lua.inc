	if not hold and not exit_priority and ui.optional:Get() and wants("Survive") and optional_step(hero) then return true end
	local is_brawl = (run.encounter == "bonus_player_battle") and not open
		and not run.brawl_done and not side.brawl_done
		and (run.brawl_state ~= nil and run.brawl_state.started == true and not run.brawl_state.done)
	local push_goal = corridor_goal
	if not is_brawl and not push_goal and ui.objectives:Get() and not wants("Survive") and not wants("DefeatBoss") then
		push_goal = (open and run.arrow) or hint_spot(hero) or (not run.timed_stage and exit_spot(hero)) or nil
	end
	local enc_l = (run.encounter or ""):lower()
	local is_boss_enc = enc_l:find("boss", 1, true) ~= nil or enc_l:find("cogliacci", 1, true) ~= nil
		or enc_l:find("automaton", 1, true) ~= nil or enc_l:find("puppet", 1, true) ~= nil
		or enc_l:find("finale", 1, true) ~= nil or enc_l:find("ringmaster", 1, true) ~= nil
		or enc_l:find("king", 1, true) ~= nil
	local live_boss, live_boss_pos, live_boss_inv = nil, nil, false
	if not open and not run.boss_killed then
		live_boss, live_boss_pos, live_boss_inv = spot.find_any_boss(hero, pos)
	end
	local is_boss_stage = (not open and not run.boss_killed)
		and (wants("DefeatBoss") or run.had_boss_obj or spot.boss ~= nil or live_boss ~= nil or is_boss_enc)
	if is_boss_stage then
		local hp_low = hp_frac(hero)
		if (not exit_priority or run.survive_boss) and hp_low < 0.46 then
			local hdrop, hinfo = nearest_pickup(hero, 2400, {fast = true, safe_only = true, heal_priority = true, heal_only = true, hp_thresh = 0.62, include_physical = true})
			if hdrop and hinfo then
				local in_spot_ok = (not spot.active) or spot.point_inside(hinfo.pos.x, hinfo.pos.y, 44)
				local hugs = fight.enemies(hero, pos, 280)
				if in_spot_ok and #hugs == 0 then
					if ui.fight:Get() then
						local poke_h = fight.enemies(hero, pos, 1100)
						if #poke_h > 0 then fight_step(hero, poke_h, true, true, {kiting = true, max_cp = 0.16}) end
					end
					if plates.approach_pickup(hero, hdrop, hinfo, 3.2) then return true end
				end
			end
		end
	end
	if ui.fight:Get() and not spot.active and not exit_priority and not is_brawl and plates.mana_frac(hero) < 0.25 and #fight.enemies(hero, pos, 600) == 0 then
		local mdrop, minfo = nearest_pickup(hero, 600, {fast = true, safe_only = true, include_physical = true, mp_thresh = 0.9})
		if mdrop and minfo and (minfo.kind == "mana" or (minfo.kind == "other" and not minfo.phys)) and plates.approach_pickup(hero, mdrop, minfo, 3.6) then return true end
		local mcrate = nearest_npc(hero, function(name, n)
			return (name == "npc_dota_crate" or name == "npc_dota_vase") and not (run.loot_crate_skip and run.loot_crate_skip[n])
		end, 450)
		if mcrate then return plates.hit_crate(hero, mcrate) end
	end
	if ui.fight:Get() then
		local radius = (is_boss_stage or is_brawl) and 3400 or 1400
		local raw_units = fight.enemies(hero, pos, radius)
		if is_boss_stage and live_boss and not is_brawl and not run.survive_boss
			and ui.exp_tactics:Get() and spot.follow_cog(hero, live_boss, live_boss_inv, raw_units, pos, now()) then return true end
		local units, has_reach = spot.filter_reachable(pos, raw_units, now(), hero)
		if (ui.ported_extra == nil or ui.ported_extra:Get()) then units = spot.phase_targets(units, now()) end
		if run.axe_boxes and free_wave and not (push_goal or retreat_hint or is_boss_stage or open
			or is_brawl or carrying_crystal(hero)) then
			local left = hold_left or phase_left()
			if ((left and left > 8) or (not left and run.stage_start_at and now() - run.stage_start_at < 4))
				and ext.axe_wave_box(hero, pos, raw_units, now()) then return true end
		end
		if #units > 0 and (has_reach or not is_boss_stage) then
			run.combat_since = run.combat_since or now()
			if not is_boss_stage and not is_brawl and not exit_priority and not spot.active
				and plates.mana_frac(hero) < 0.25 and hp_frac(hero) >= 0.45 and not PILOT.yielding(now())
				and #fight.enemies(hero, pos, 450) == 0 and plates.loot_low(hero, 420, 330) then
				return true
			end
			if push_goal and (push_goal - pos):Length2D() > 280 then
				local p_pull = corridor_goal and 1.15 or 1.45
				if combat_step(hero, units, waypoint(pos, push_goal), p_pull, nil, push_goal, false) then return true end
			else
				local anchor_ok = (not free_wave or greedy_stay == true) and (not is_boss_stage or run.survive_boss)
				local eff_hold = anchor_ok and hold or nil
				local eff_pull = anchor_ok and anchor_pull or nil
				if run.survive_boss and eff_hold and (eff_hold - pos):Length2D() > 515 then
					if combat_step(hero, units, waypoint(pos, eff_hold), eff_pull, eff_hold, eff_hold) then return true end
				elseif combat_step(hero, units, nil, eff_pull, eff_hold, nil, false, nil, retreat_hint) then return true end
			end
		else
			run.combat_since = nil
		end
	end
	if exit_priority and not spot.active and (hold or run.survive_boss) then
		if sustain(hero) then return true end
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
	if ui.objectives:Get() and wants("OpenEliteChest") then
		local chest = nearest_npc(hero, function(name, n)
			return name == "npc_dota_dark_carnival_elite_chest"
				and not NPC.HasModifier(n, "modifier_dark_carnival_teleport_then_delete")
		end)
		if chest then
			set_task("chest")
			if __hero_channel_like(hero) then return true end
			local cd = (Entity.GetAbsOrigin(chest) - pos):Length2D()
			local cs = NPC.GetAbility(hero, "ability_dark_carnival_open_chest")
				or NPC.GetAbility(hero, "ability_dark_carnival_channel_chest")
				or NPC.GetAbility(hero, "ability_dark_carnival_channel_outpost")
				or NPC.GetAbility(hero, "ability_capture")
			if cd <= 360 and cs and Ability.IsCastable(cs, NPC.GetMana(hero)) then
				if now() >= (run.stage_chest_at or 0) then
					run.stage_chest_at = now() + 0.8
					Ability.CastTarget(cs, chest, false, ext.enabled(), true, TAG)
				end
			else
				talk_to(chest)
			end
			return true
		end
	end
	local quiet_no_enemies = #fight.enemies(hero, pos, 3200) == 0
	local enc_low = (run.encounter or ""):lower()
	local bonus_done = run.brawl_done or side.brawl_done or side.mbox_done or side.cannon_done or side.globe_done or side.uni_done or side.rope_done
	local pads_allowed = wants("StandOnPressurePlate") or not wants("DefeatBoss")
	local may_have_start_pads = pads_allowed and (not bonus_done) and (not is_brawl) and (is_boss_stage or wants("StandOnPressurePlate")
		or enc_low:find("^bonus_") ~= nil or enc_low:find("finale", 1, true) ~= nil
		or enc_low:find("stage_3", 1, true) ~= nil or enc_low:find("act2_3", 1, true) ~= nil)
	if pads_allowed and (not is_boss_stage or open or quiet_no_enemies) and ui.objectives:Get() and (not wants("Survive") or (hold_left and hold_left <= 4)) then
		local _, rpeers, team_c = plates.ally_info(hero)
		if #rpeers > 0 and (open or (not bonus_done and not is_brawl)) then
			if open then
				local rp_d = (rpeers[1].pos - pos):Length2D()
				if rp_d > 520 then
					set_task("backstage")
					walk_to(rpeers[1].pos, false)
					return true
				end
				if stand_on_plate(hero, rpeers[1].pos, 520) then return true end
			else
				if stand_on_plate(hero) then return true end
				if sready.step(hero, "plate", rpeers[1].pos, {rect_ok = true, quad_ok = true}) then return true end
			end
		elseif quiet_no_enemies and not open and not bonus_done and not is_brawl then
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
