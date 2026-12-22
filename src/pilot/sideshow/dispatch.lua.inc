function shared.globe_active(hero)
	if not hero or not Entities.Contains(hero) then return false end
	if NPC.HasModifier(hero, "modifier_dark_carnival_rolling_globe_on_ball") then return true end
	if side.globe_done or run.backstage_open then return false end
	local dash = NPC.GetAbility(hero, "dark_carnival_rolling_globe_mad_dash")
	return dash and Entities.Contains(dash) and not Ability.IsHidden(dash) and Ability.IsActivated(dash) or false
end

local function sideshow_step(hero, forced_kind)
	scan_field(hero)
	local t = now()
	local name = run.encounter or ""
	local kind = forced_kind or side.detect_kind(hero)
	if not kind then return false end
	if ui.debug and ui.debug:Get() then sideshow_dump(hero, kind) end

	if kind == "cannon" then
		local pos = Entity.GetAbsOrigin(hero)
		if side.cannon_done then
			if backstage_open() and sready.post_round_loot(hero, pos) then return true end
			return false
		end
		local spell = NPC.GetAbility(hero, "dark_carnival_hero_cannonball_fire")
			or side.find_ability_matching(hero, {"cannonball_fire", "cannon_fire"})
		local spell_active = spell ~= nil and not Ability.IsHidden(spell) and Ability.IsActivated(spell)
		local in_cannon_mod = false
		for _, m in ipairs(NPC.GetModifiers(hero) or {}) do
			local mn = (Modifier.GetName(m) or ""):lower()
			if (mn:find("cannonball", 1, true) or mn:find("in_cannon", 1, true))
				and not mn:find("cooldown", 1, true) then
				in_cannon_mod = true
				break
			end
		end

		if backstage_open() and not spell_active and not in_cannon_mod then
			if sready.post_round_loot(hero, pos) then return true end
			side.cannon_done = true
			side.cannon_ready_since = nil
			return false
		end

		if spell_active or in_cannon_mod then
			if not side.cannon_open then
				side.cannon_open = true
				plates.clear_nav_cache()
			end
			side.cannon_mounted = true
			side.cannon_ready_since = nil
			set_task("sideshow", "cannonball")
			return true
		end
		side.cannon_ready_since = nil

		if sready.cannon_mount(hero) then return true end
		if sready.cannon_hill_fallback(hero, pos) then return true end
		if sready.advance_into_room(hero, "cannonball", {cannon = true, fallback_pos = sready.find_room_origin(hero, "cannon")}) then return true end
		set_task("sideshow", "cannonball: to cannons")
		return true

	elseif kind == "unicycle" then
		local pos = Entity.GetAbsOrigin(hero)
		local function active_uni_ab(ab_name)
			local ab = NPC.GetAbility(hero, ab_name)
			if ab and not Ability.IsHidden(ab) and Ability.IsActivated(ab) then return ab end
			return nil
		end
		local riding = (active_uni_ab("unicycle_race_speed_boost") ~= nil)
			or (active_uni_ab("unicycle_race_slow_down") ~= nil)
			or (active_uni_ab("unicycle_race_bananas") ~= nil)
			or (active_uni_ab("unicycle_race_summon_unicycle") ~= nil)
			or (side.find_ability_matching(hero, {"unicycle_race_speed", "unicycle_race_slow", "unicycle_jump", "motorcycle_boost", "race_boost", "race_jump"}) ~= nil)
		if not riding and side.has_unicycle_race_mod(hero, true) then
			riding = true
		end
		if backstage_open() and not riding then
			if sready.post_round_loot(hero, pos) then return true end
			side.uni_done = true
			return false
		end
		if riding then
			if not side.uni_open then
				side.uni_open = true
				plates.clear_nav_cache()
			end
			if backstage_open() then
				side.uni_exit_open_t = side.uni_exit_open_t or t
				if not side.uni_exit_pos or (pos - side.uni_exit_pos):Length2D() > 45 then
					side.uni_exit_pos = pos
					side.uni_exit_still_t = t
				elseif (t - (side.uni_exit_still_t or t)) > 3.5 then
					side.uni_done = true
					return false
				end
			else
				side.uni_exit_open_t, side.uni_exit_pos, side.uni_exit_still_t = nil, nil, nil
			end
			set_task("sideshow", "unicycle")
			return true
		end
		if sready.unicycle_mount(hero) then return true end
		if sready.advance_into_room(hero, "unicycle", {}) then return true end
		set_task("sideshow", "unicycle")
		return true

	elseif kind == "globe" then
		local pos = Entity.GetAbsOrigin(hero)
		local g = side.globe
		local open_g = backstage_open()
		if side.globe_done then
			if open_g and sready.post_round_loot(hero, pos) then return true end
			return false
		end
		local dash_ab = NPC.GetAbility(hero, "dark_carnival_rolling_globe_mad_dash")
		local dash_live = dash_ab ~= nil and Entities.Contains(dash_ab) and not Ability.IsHidden(dash_ab) and Ability.IsActivated(dash_ab)
		local has_mount_mod = dash_live or NPC.HasModifier(hero, "modifier_dark_carnival_rolling_globe_on_ball")
		if not has_mount_mod then
			for _, m in ipairs(NPC.GetModifiers(hero) or {}) do
				local mn = (Modifier.GetName(m) or ""):lower()
				if mn ~= "" and not mn:find("cooldown", 1, true) and not mn:find("ready", 1, true)
					and not mn:find("souvenir", 1, true) and not mn:find("affix", 1, true)
					and not mn:find("relic", 1, true) and not mn:find("ambient", 1, true)
					and not mn:find("watcher", 1, true) and not mn:find("reward", 1, true)
					and not mn:find("complete", 1, true) and not mn:find("finished", 1, true)
					and not mn:find("snowball", 1, true) and not mn:find("gyroshell", 1, true)
					and not mn:find("rolling_thunder", 1, true) then
					if mn:find("globe", 1, true) or mn:find("rolling", 1, true) or mn:find("balloon", 1, true)
						or mn:find("balance", 1, true) or mn:find("mount", 1, true) or mn:find("vehicle", 1, true) then
						has_mount_mod = true
						break
					end
				end
			end
		end
		local cur_left = phase_left()
		if not (g.center or g.mounted_ever or has_mount_mod or open_g) then g.center = sready.find_room_origin(hero, "globe") end
		if has_mount_mod and cur_left ~= nil and cur_left > 0 then
			g.min_left = g.min_left and math.min(g.min_left, cur_left) or cur_left
		end
		local dismounted_end = g.mounted_ever and not has_mount_mod
			and (open_g or (cur_left == 0 and g.min_left ~= nil and g.min_left <= 3))
		if (open_g and not has_mount_mod) or dismounted_end then
			if open_g and sready.post_round_loot(hero, pos) then return true end
			side.globe_done = true
			plates.clear_nav_cache()
			return false
		end
		if has_mount_mod then
			if not g.open then
				g.open = true
				plates.clear_nav_cache()
			end
			g.mounted_ever = true
			if open_g then
				if not g.exit_pos or (pos - g.exit_pos):Length2D() > 45 then
					g.exit_pos = pos
					g.exit_still_t = t
				elseif (t - (g.exit_still_t or t)) > (dash_live and 3.5 or 1.8) then
					side.globe_done = true
					plates.clear_nav_cache()
					return false
				end
			else
				g.exit_pos, g.exit_still_t = nil, nil
				shared.goal = nil
				if not ui.native_games:Get() then side.drive_globe(hero, t, dash_live and dash_ab or nil) end
			end
			set_task("sideshow", "globe")
			return true
		end
		if not g.open then
			local ally_mounted = false
			for _, pe in ipairs(plates.ally_info(hero)) do
				if sready.has_ready_mod(pe.unit, {globe = true}) then
					ally_mounted = true
					break
				end
			end
			if ally_mounted or #plates.get_globe_balls() > 0 then
				g.open = true
				plates.clear_nav_cache()
				log("globe: arena balls live -> mounting free globe")
			end
		end
		if sready.globe_mount(hero, true) then return true end
		if sready.globe_mount(hero, false) then return true end
		if sready.advance_into_room(hero, "globe", {globe = true, fallback_pos = sready.find_room_origin(hero, "globe")}) then return true end
		set_task("sideshow", "globe")
		return true

	elseif kind == "rope" then
		local pos = Entity.GetAbsOrigin(hero)
		if run.rope_fresh then
			run.rope_fresh = false
			rope.logic, rope.derived_origin, rope.logic_scan_t, rope.surveyed, rope.ready_logged, rope.start_seen = nil, nil, 0, false, false, nil
			rope.curtain_open, rope.was_ready, rope.was_plate_only, rope.ready_pos, rope.pre_curtain_pos, rope.ready_last_t = false, false, false, nil, nil, nil
			rope.prev_scan_pos, rope.finished, rope.bad_ents, rope.tgt = nil, false, {}, nil
			rope.mount_id, rope.mount_since, rope.mount_flip, rope.mount_step_t, rope.fwd_next = nil, nil, 0, 0, 0
			rope.dir, rope.dir_confirmed, rope.cliff_x, rope.entry_airlock, rope.entry_door_x = nil, false, nil, nil, nil
			rope.block, rope.detour, rope.detour_after, rope.stall_cleared, run.wall_cells = nil, nil, nil, nil, nil
			rope.last_nav_clear, rope.ally_ready_cleared, rope.open_t = 0, false, nil
			plates.clear_nav_cache()
		end
		local jump_ab = NPC.GetAbility(hero, "dark_carnival_tight_rope_jump")
		local shield_ab = NPC.GetAbility(hero, "dark_carnival_tight_rope_shield")
		local on_rope = NPC.HasModifier(hero, ROPE_WALKING) or NPC.HasModifier(hero, "modifier_dark_carnival_tight_rope_walking")
			or (jump_ab ~= nil and not Ability.IsHidden(jump_ab))
			or (shield_ab ~= nil and not Ability.IsHidden(shield_ab))
		local is_ready = NPC.HasModifier(hero, ROPE_READY)
		if backstage_open() and not on_rope then
			if sready.post_round_loot(hero, pos) then return true end
			side.rope_done = true
			return false
		end
		if on_rope then
			rope.block, rope.detour = nil, nil
			if not rope.curtain_open then
				rope.curtain_open = true
				plates.clear_nav_cache()
			end
			rope.start_seen = rope.start_seen or pos
			set_task("sideshow", "balance act")
			return true
		end
		if t < (run.rope_skip_until or 0) then
			set_task("sideshow", "balance act: wait after death")
			return true
		end
		if rope.finished or (rope.start_seen and math.abs(pos.x - rope.start_seen.x) > 4500) then
			if not rope.finished then log("rope: crossed", string.format("dx=%.0f", pos.x - rope.start_seen.x)) end
			rope.finished = true
			set_task("sideshow", "balance act: done")
			return true
		end
		if rope.start_seen and math.abs(pos.x - rope.start_seen.x) < 400 then
			rope.start_seen = nil
			rope.bad_ents = {}
			rope.tgt, rope.mount_id, rope.mount_since = nil, nil, nil
			log("rope: back at start -> remount")
		end
		if not rope.logic and t >= (rope.logic_scan_t or 0) then
			rope.logic_scan_t = t + 1.0
			local npc = nearest_npc(hero, function(name) return name == "npc_dota_dark_carnival_tight_rope" end)
			if npc then rope.logic = Entity.GetAbsOrigin(npc) end
		end
		if not rope.curtain_open then
			local ally_walking, ally_ready = false, false
			for _, pe in ipairs(plates.ally_info(hero)) do
				if NPC.HasModifier(pe.unit, ROPE_WALKING) then ally_walking = true break end
				if NPC.HasModifier(pe.unit, ROPE_READY) then ally_ready = true end
			end
			if ally_ready and not rope.ally_ready_cleared then
				rope.ally_ready_cleared = true
				plates.clear_nav_cache()
			end
			local has_pad = is_ready or (NPC.HasModifier(hero, PLATE) and not plates.is_old_point(pos, 560)
				and not (run.stage_start_pos and (pos - run.stage_start_pos):Length2D() < 560))
			if has_pad then
				local stale_tp = run.stage_start_pos and (pos - run.stage_start_pos):Length2D() < 180
					and (t - (run.stage_start_at or 0)) < 2.0
				if not stale_tp then
					rope.was_ready = true
					rope.was_plate_only = (not is_ready) and NPC.HasModifier(hero, PLATE)
					rope.ready_pos = pos
					rope.ready_last_t = t
				end
			end
			local jumped_out = rope.prev_scan_pos and (pos - rope.prev_scan_pos):Length2D() > 160
			rope.prev_scan_pos = pos
			local lost_ready = rope.was_ready and not has_pad and rope.ready_pos
				and (pos - rope.ready_pos):Length2D() <= 110
				and rope.ready_last_t and (t - rope.ready_last_t) <= 2.5
			if ally_walking or jumped_out or lost_ready then
				rope.curtain_open = true
				if rope.was_plate_only and rope.ready_pos and run.stage_start_pos
					and (rope.ready_pos - run.stage_start_pos):Length2D() <= 650 then
					rope.pre_curtain_pos = rope.ready_pos
				end
				plates.clear_nav_cache()
				log("rope: curtain open -> stepping onto rope")
			end
		end
		if rope.curtain_open then
			rope.open_t = rope.open_t or t
			local lane_ref = ((not rope.was_plate_only) and rope.ready_pos) or (is_ready and pos) or nil
			local rdir = sready.rope_dir(hero, pos)
			if lane_ref and t - rope.open_t > 2.0 and t - rope.open_t < 14.0
				and math.abs(pos.y - lane_ref.y) < 140 and (pos.x - lane_ref.x) * rdir < 280 then
				if sready.rope_mount(hero) then return true end
				set_task("sideshow", "balance act: onto rope")
				if t >= (rope.fwd_next or 0) then
					rope.fwd_next = t + 0.5
					move_to(Vector(lane_ref.x + rdir * 320, lane_ref.y, pos.z), false)
				end
				return true
			end
			if is_ready and sready.rope_hold(hero, pos) then
				set_task("sideshow", "balance act: ready")
				return true
			end
			if sready.rope_mount(hero) then return true end
			if sready.step(hero, "balance act", nil, {rope = true, strict = true}) then return true end
			local ro_c = sready.find_room_origin(hero, "rope")
			rdir = sready.rope_dir(hero, pos)
			local al_c = rope.dir_confirmed and rope.entry_airlock
			if al_c and (pos.x - al_c.x) * rdir < 260 then
				local door_x = rope.entry_door_x or (al_c.x + rdir * 238)
				local front = Vector(door_x - rdir * 90, al_c.y, pos.z)
				if not GridNav.IsTraversable(front) then front = spot.snap_walkable(front, 200) or Vector(al_c.x, al_c.y, pos.z) end
				set_task("sideshow", "balance act: into room")
				if (front - pos):Length2D() > 220 then
					walk_to(front, false)
				else
					move_to(Vector(door_x + rdir * 260, al_c.y, pos.z), false)
				end
				return true
			end
			local anc_c = ro_c and sready.rope_pt(ro_c, {-3520, 0, 0}, pos.z) or nil
			if anc_c and (anc_c - pos):Length2D() > 260 and plates.near_path_ok(pos, anc_c, 160) then
				set_task("sideshow", "balance act: into room")
				walk_to(anc_c, false)
				return true
			end
			if (rope.idle_reset_t or 0) > t then rope.idle_reset_t = nil end
			if t - math.max(run.last_order_t or 0, rope.idle_reset_t or 0) > 3.0 then
				rope.idle_reset_t = t
				rope.curtain_open, rope.open_t, rope.prev_scan_pos = false, nil, nil
				rope.tgt, rope.mount_id, rope.mount_since, rope.bad_ents = nil, nil, nil, {}
				plates.clear_nav_cache()
				log("rope: idle reset")
				local back = anc_c or rope.logic
				if back and (back - pos):Length2D() > 260 then walk_to(back, false) end
			end
			set_task("sideshow", "balance act")
			return true
		end
		return rope_setup(hero, pos, is_ready)

