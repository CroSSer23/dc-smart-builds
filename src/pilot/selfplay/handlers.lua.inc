function selfplay.OnUpdate()
	side.retry_globe()
	local ok, err = pcall(selfplay_on_update_body)
	if side.globe.pilot then
		local hero = Heroes.GetLocal()
		if not ok or not run.on or not run.minigame or not ui.sideshows:Get() or ui.native_games:Get() or run.in_airlock
			or not hero or not Entity.IsAlive(hero) or now() - side.globe.pilot.t > 0.65 then
			side.release_globe()
		end
	end
	if ok then
		if run.err_since and os.clock() - (run.err_last or 0) > 1.0 then run.err_since, run.err_umb = nil, nil end
		return
	end
	local key = tostring(err)
	if ext.chg_off and run.err_since then
		local called, back = pcall(ext.chg_dodger, false)
		run.err_umb = called and back or nil
	end
	local rt = os.clock()
	run.err_last = rt
	run.err_since = run.err_since or rt
	if rt - run.err_since >= 3 then
		run.err_since = rt
		Log.Write("[SelfPlay] OnUpdate падает каждый тик, сброс навигации: " .. key)
		pcall(function()
			ext.clear_dodge()
			run.last_move, run.path, run.mv, run.spot, run.progress, run.wd = nil, nil, nil, nil, nil, nil
			run.plate_spot, run.plate_arrived, run.walk_direct = nil, nil, nil
			run.explore_pt, run.explore_next, run.explore_steps = nil, nil, 0
			sready.cur, sready.arrived = nil, nil
			run.next_order = 0
		end)
	end
	error(err, 0)
end

function selfplay.OnPrepareUnitOrders(data)
	if in_mode() and side.block_dash(data) then return false end
	if side.uni_block(data) then return false end
	if data and data.order == ORDER.DOTA_UNIT_ORDER_CAST_POSITION and data.position and data.npc and data.ability
		and in_mode()
		and Entity.IsEntity(data.npc) and Entities.Contains(data.npc) and data.npc == Heroes.GetLocal()
		and Entity.IsAlive(data.npc) and Entity.IsEntity(data.ability) and Entities.Contains(data.ability)
		and Entity.IsAbility(data.ability) and Ability.GetOwner(data.ability) == data.npc then
		local name = (Ability.GetName(data.ability) or ""):gsub("_dc$", "")
		if PILOT.BLINK_ITEMS[name] or PILOT.BLINK_SPELLS[name] then
			fight.note_blink(data.npc, data.position.x, data.position.y)
		end
	end
	if data and data.npc and data.npc == Heroes.GetLocal() then
		if data.order == ORDER.DOTA_UNIT_ORDER_CAST_TARGET and data.ability then
			local ok_n, an = pcall(Ability.GetName, data.ability)
			if ok_n and type(an) == "string" and an:find("^spirit_breaker_charge_of_darkness") then ext.chg_t = now() end
		elseif ext.chg_stop[data.order] and type(data.identifier) == "string" and data.identifier ~= ""
			and ext.charging(data.npc, now())
			and not Input.IsKeyDown(Enum.ButtonCode.KEY_MOUSE1) and not Input.IsKeyDown(Enum.ButtonCode.KEY_MOUSE2) then
			ext.sent_pending = false
			return false
		end
	end
	if data and data.order == ORDER.DOTA_UNIT_ORDER_CAST_TOGGLE and data.ability and data.npc == Heroes.GetLocal()
		and data.identifier ~= TAG and data.identifier ~= "dc_dodger" and data.identifier ~= "dc_combo"
		and not (data.player and data.player ~= Players.GetLocal()) then
		local ok_t, tn = pcall(Ability.GetName, data.ability)
		if ok_t and (tn == "item_armlet" or tn == "item_berserkers_sabatons") then
			shared.ext_toggle_at = shared.ext_toggle_at or {}
			shared.ext_toggle_at[tn], shared.ext_armlet_t = now(), now()
		end
	end
	ext.on_order("prep", data)
	return true
end

function selfplay.OnUnitOrderAdded(data)
	side.uni_note(data)
	ext.on_order("added", data)
end

function selfplay.OnParticleCreate(data)
	if not run._ui_en or not run._in_mode_v then return end
	if run.axe_boxes then ext.axe_box_release(data) end
	if run._is_largo and fight.largo_on_particle then fight.largo_on_particle(data) end
	local raw_nm = data and (data.fullName or data.name)
	if not raw_nm or raw_nm == "" then return end
	if run.on and data.index and (raw_nm == "particles/gameplay/summoning_box_target.vpcf"
		or raw_nm == "summoning_box_target" or raw_nm == "summoning_box_target.vpcf")
		and not (run.in_airlock or run.minigame or run.survive_boss or fight.brawl)
		and (run.encounter or ""):find("^combat_") and not run.encounter:find("cogliacci", 1, true) then
		local t = now()
		run.axe_boxes = run.axe_boxes or {}
		run.axe_boxes[data.index] = {room = run.encounter, stage = run.stage_start_at, at = t, expires = t + 2}
	end
	if run._ui_side_or_obj then
		local enc = run.encounter or ""
		if run.in_airlock or enc:find("^bonus_") or raw_nm:find("globe", 1, true) or raw_nm:find("Globe", 1, true) then
			side.on_particle_create(data)
		end
	end
	if run.on and run._ui_spot then
		local fn = data.fullName
		if fn and (fn:find("cogliacci_spotlight", 1, true) or fn:find("Cogliacci", 1, true)) then
			spot.on_particle_create(data)
		end
	end
end

function selfplay.OnParticleUpdate(data)
	if not run._ui_en or not run._in_mode_v then return end
	if run.axe_boxes then ext.axe_box_update(data) end
	if next(side.hazards) or next(side.rewards) or next(side.pads)
		or (side.globe and side.globe.fx_spots and next(side.globe.fx_spots)) then
		side.on_particle_update(data)
	end
	if run._ui_spot and next(spot.particles) then
		spot.on_particle_update(data)
	end
end

selfplay.OnParticleUpdateFallback = selfplay.OnParticleUpdate

function selfplay.OnParticleUpdateEntity(data)
	if not run._ui_en or not run._in_mode_v then return end
	if run.axe_boxes then ext.axe_box_update(data) end
	if next(side.rewards) or next(side.hazards)
		or (side.globe and side.globe.fx_spots and next(side.globe.fx_spots)) then
		side.on_particle_update_ent(data)
	end
end

function selfplay.OnProjectile(data)
	if data and data.isAttack and run.on and run._ui_en and run._in_mode_v
		and not (run.in_airlock or run.minigame or fight.brawl) then
		TEAM.ally_shot(Heroes.GetLocal(), data, now())
	end
end

function selfplay.OnEntityCreate(entity)
	if fight.invalidate_world then fight.invalidate_world(entity) end
end

function selfplay.OnEntityDestroy(entity)
	if fight.invalidate_world then fight.invalidate_world(entity) end
	if next(side.rewards) or next(side.hazards)
		or (side.globe and side.globe.fx_spots and next(side.globe.fx_spots)) then
		side.on_entity_destroy(entity)
	end
end

function selfplay.OnParticleDestroy(data)
	if not run._ui_en or not run._in_mode_v then return end
	if run.axe_boxes then ext.axe_box_release(data) end
	if next(side.hazards) or next(side.rewards) or next(side.pads)
		or (side.globe and side.globe.fx_spots and next(side.globe.fx_spots)) then
		side.on_particle_destroy(data)
	end
	if run._ui_spot and next(spot.particles) then
		spot.on_particle_destroy(data)
	end
end

local route_colors = {
	safe = Color(80, 224, 150, 230), caution = Color(255, 200, 68, 235),
	danger = Color(255, 84, 88, 245), unknown = Color(184, 198, 208, 190),
	goal = Color(69, 176, 255, 255), kite = Color(202, 127, 255, 255),
	outline = Color(10, 13, 22, 185),
}

local function draw_route(hero)
	local cmd = ext.last_cmd
	if not cmd or cmd.id ~= TAG or cmd.hero ~= hero or not cmd.pos then return end
	if cmd.kind ~= ORDER.DOTA_UNIT_ORDER_MOVE_TO_POSITION and cmd.kind ~= ORDER.DOTA_UNIT_ORDER_ATTACK_MOVE then return end
	local t = now()
	if t < cmd.t or t - cmd.t > 2 or cmd.t <= (ext.last_trigger or -10) then return end
	if t < math.max(shared.cog_until or 0, shared.dodge_until or 0) then return end
	if shared.globe_active(hero) then return end
	if run.task == "paused" or run.task == "dodge_ext" or run.task == "dodge_manual" then return end
	if not hero or not Entities.Contains(hero) or not Entity.IsAlive(hero) then return end
	local start = Entity.GetAbsOrigin(hero)
	local dest = cmd.pos
	local path = run.path
	local kite = run.task == "kite" or run.task == "evade" or run.task == "retreat" or run.task == "breakout"
	local index = path and path.idx
	local follow = not kite and index and path.points and path.points[index] and t < path.until_t
		and (path.points[index] - dest):Length2D() < 100
	local function marker(point, color)
		local at, visible = Render.WorldToScreen(point)
		if visible and at then
			Render.Circle(at, 7, route_colors.outline, 5)
			Render.Circle(at, 7, color, 2.5)
		end
	end
	local remaining = 22
	local function segment(a, b)
		local distance = (b - a):Length2D()
		if distance < 5 then return end
		local steps = math.max(1, math.ceil(distance / 145))
		local prev, visible = Render.WorldToScreen(a)
		for i = 1, math.min(steps, remaining) do
			local ratio = i / steps
			local x, y = a.x + (b.x - a.x) * ratio, a.y + (b.y - a.y) * ratio
			local point = Vector(x, y, a.z + (b.z - a.z) * ratio)
			local next_pt, shown = Render.WorldToScreen(point)
			if prev and visible and next_pt and shown then
				local risk = run.route_grid and t < (run.route_until or 0) and run.route_risk(x, y)
				local color = not risk and route_colors.unknown or risk >= 0.65 and route_colors.danger
					or risk >= 0.3 and route_colors.caution or route_colors.safe
				Render.Line(prev, next_pt, route_colors.outline, 4.5)
				Render.Line(prev, next_pt, color, 2.3)
			end
			prev, visible = next_pt, shown
			remaining = remaining - 1
		end
	end
	segment(start, dest)
	if follow then
		local previous = dest
		for i = index + 1, math.min(#path.points, index + 12) do
			if remaining <= 0 then break end
			segment(previous, path.points[i])
			previous = path.points[i]
		end
	end
	marker(follow and path.goal or dest, kite and route_colors.kite or route_colors.goal)
end

function selfplay.OnDraw()
	local in_m = in_mode()
	if in_m and run.on and ui.route:Get() then
		draw_route(Heroes.GetLocal())
	end
	local tc = os.clock()
	if tc >= (ext._cam_next or 0) then
		ext._cam_next = tc + 0.10
		ext.update_camera(in_m and Heroes.GetLocal() or nil)
	end
	if run._ui_debug and run._dodger and ext.custom() then run._dodger.draw_preview() end
	if ext.umb_note then ext.draw_umb_note() end
end

function shared.autoplay_state()
	return ui.enable:Get() and (not run.armed or run.on)
end

function selfplay.OnGameEnd()
	fight.void_phase = nil
	fight.largo_results(true)
	TEAM.reset()
	run.party_shape, run.party_t, run.door_boost_at = nil, nil, nil
	run.guard_zone, run.frontline, run.manual_until, run.hand = nil, false, nil, nil
	run.cm_unpin_after, run.team_goal, run.last_combat_room, run.interaction, run.interact_retry = nil, nil, nil, nil, nil
	shared.cyclone_until, shared.ally_cyclone_until = nil, nil
	if run.jr_room then pcall(run.jr_room, run.encounter or "", "") end
	if shared.dbg_ring then shared.dbg_ring.flush_at = 0 pcall(log, "trace flush: game end") end
	run._in_mode_t, run._is_largo_idx, run._is_largo, run._is_invoker, run._is_bex, run._draw_c = nil, nil, nil, nil, nil, nil
	fight.last_blink, run.last_hero_pos = nil, nil
	__require("assets.dc_grapple").cancel()
	run.grapple_next, run.minigame = nil, false
	run.axe_boxes, run.native_kind, run.hud_polled = nil, nil, nil
	run._hero_idx, run._ui_en, run._ui_debug, run._ui_side_or_obj, run._ui_spot = nil, nil, nil, nil, nil
	run._map_tree_chunks, run.tree_cache, run.gnav_fast, run.pickup_meta = nil, nil, nil, nil
	run._unit_stat_c, run._obj_hud_next = nil, nil
	run.ally_c, run.attacks = nil, 0
	PILOT.stat, PILOT.stat_n = {}, 0
	__reset_pchan()
	run.on, run.armed = false, false
	run.arrow, run.hints, run.dialog, run.talked, run.visits, run.talk_retries, run.talk_watch, run.airlock = nil, {}, nil, {}, {}, {}, nil, nil
	run.shop_finishes, run.shop_closed, run.talk_direct_until, run.walk_direct = {}, nil, nil, nil
	run.airlock_at, run.last_dialog_end, run.backstage_since, run.plate_direct_until = nil, nil, nil, nil
	run.backstage_open, run.timed_stage, run.ten_left, run.stage_start_at, run.stage_start_pos = false, nil, nil, nil, nil
	run.airlock_entry, run.entry_airlocks, run.old_npcs, run.old_airlocks, run.bad_airlocks = nil, {}, {}, {}, {}
	run.old_npc_pts, run.old_al_pts, run.old_plate_pts, run.bad_airlock_npcs, run.cur_airlock_seen = {}, {}, {}, {}, {npcs = {}, als = {}}
	run.nav_cache, run.nav_cache_n, run.path_ok_cache, run.ent_cache, run.walk_detour, run.walk_osc = nil, 0, nil, nil, nil, nil
	run.had_boss_obj, run.had_survive_obj, run.boss_killed, run.backstage_event = false, false, false, false
	run.escort_vip, run.escort_since, run.escort_rocks, run.escort_watch, run.escort_roam = nil, nil, nil, nil, nil
	run.approach_watch, run.explore_pt, run.explore_next, run.last_al_pos, run.next_al_track = nil, nil, nil, nil, nil
	run.barrier_cache, run.barrier_locked, run.barrier_tgt, run.in_vestibule, run.exit_commit_until, run.cap_peel_until = nil, nil, nil, nil, nil, nil
	run.to_exit_lock, run.flee_lock, run.breakout, run.body_jam, run.body_trapped_until, run.body_trapped_pos, run.exit_jam = nil, nil, nil, nil, nil, nil, nil
	run.plate_unmet_since, run.shop_click_at = nil, nil
	run.stage_chest_at, run.pickup_skip, run.spot_mv, run.len_path, run.roshan_steer, run.died_at = nil, nil, nil, nil, nil, nil
	run.rune_watch, run.rune_busy_since, run.rune_fail, run.pickup_skip_temp = nil, nil, nil, nil
	run.aw_scan_at, run.aw_runes, fight.aw_rune_spawn_t = nil, nil, nil
	run.pt_cycle, run.pt_next, run.pt_press, run.pt_scan, run.cog_identity = nil, 0, nil, nil, nil
	rope_pad_offset = nil
	run.marci_throw_at, rope.block, rope.detour, rope.detour_after = nil, nil, nil, nil
	run.explore_steps, run.plate_settled, run.plate_recheck, run.plate_ready_cnt = 0, nil, nil, 0
	run.revive_cast, run.revive_step, run.revive_at, run.revive_done_at, run.next_fast_dodge_cast = nil, 0, nil, nil, nil
	run.next_think, run.next_order, run.revived, run.outpost_abort_at, run.anim, run.swing, run.last_order_t = 0, 0, nil, nil, nil, nil, nil
	run.spot, run.mv, run.stuck_dirs, run.ground, run.last_move, run.buff_check = nil, nil, nil, nil, nil, nil
	run.next_beat, run.next_ground, run.next_dodge_cast, run.next_pickup_scan, run.boss_walk_next = nil, nil, nil, nil, nil
	run.rush_commit_until, run.rush_blk_at, run.door_hyst, run.last_boss_pos, run.last_boss_seen, run.boss_killed_at = nil, nil, nil, nil, nil, nil
	run.next_gm_scan, run.gamemode, run.roshan_cache, run.hazard_hold, run.hazard_slide, run.chest_stick = nil, nil, nil, nil, nil, nil
	run.last_train, run.train_fails, run.train_blocked, run.walk, run.nav_stick, run.pickup_watch, run.boss_samples, run.boss_hopeless = nil, nil, {}, nil, nil, nil, nil, nil
	run.survive_boss, run.rope_skip_until, run.boss_block_until, run.no_shoot_until = nil, nil, nil, nil
	run.boss_appr, run.rescue_samples, run.coffin_tgt, run.boss_dps_t = nil, nil, nil, nil
	run.boss_stop_at, run.light_stop_at, run.ring_stop, run.phase_retry_at, run.last_orbit_t, run.last_cast_t = nil, nil, nil, nil, nil, nil
	run.curtain_hold_t, run.greedy_until = nil, nil
	run.cog_hit_next, run.cog_hit_log, run.cog_since, run.cog_pos, run.cog_release_until = nil, nil, nil, nil, nil
	run.crystal_click_t, run.crystal_yield_until, run.had_crystal_at = nil, nil, nil
	run.channel_wait, run.nav_far_log, run.skirt, run.exit_min_dist, run.finale_commit_until = nil, nil, nil, nil, nil
	run.route_grid, run.exit_blocked_goal, run.route_deadline = nil, nil, nil
	run.exit_push, run.exit_push_ban, run.combat_since = nil, nil, nil
	run.globe_was, run.globe_from, run.globe_at, run.j_exit_path = nil, nil, nil, nil
	run.final_transition, run.cog_chase, run.supernova, run.supernova_gate, run.crystal_wait, run.crystal_budget = nil, nil, nil, nil, nil, nil
	run.support_next, run.cm_cycle, run.lane_watch, run.exit_side, run.peel, run.revive_target = nil, nil, nil, nil, nil, nil
	run.shop_premature, run.shop_retry_used, run.chest_detour, run.chest_loot_until, side.uni_watch = nil, nil, nil, nil, nil
	run.boss_pickup_cd, run.opt_open_since, run.curtain_opened_at, run.chest_site, run.chest_opened, run.bex_check_at = nil, nil, nil, nil, nil, nil
	run.airlock_clock_seen, run.airlock_open_at, run.shop_timeout_at, run.talk_retries, run.opt_yield_until = nil, nil, nil, nil, nil
	run.outposts_cleared, run.outpost_room, run.obj_done = nil, nil, nil
	ext.abyss_until, ext.abyss_probe, ext.kisses_stop_until, ext.kisses_next, ext.kisses_aim = nil, nil, nil, nil, nil
	run.kisses_at, run.snap_shred_t, run.book_watch, fight.summon_focus = nil, nil, nil, nil
	shared.dodge_until, shared.kiting_until, shared.goal, shared.cog_until, shared.ext_armlet_t, shared.ext_toggle_at = 0, 0, nil, 0, nil, nil
	Config.WriteString("dc_shared", "shop_done", "")
	run.wall_cells, run.walls, run.path, run.progress, run.hold_override, run.goal_stuck, run.safe, run.hold = nil, nil, nil, nil, nil, nil, nil, nil
	run.exit_cache, run.exit_last, run.wall_reset_at, run.bad_targets, run.wd = nil, nil, nil, nil, nil
	run.last_exit_goal, run.exit_route, run.door_side_t = nil, nil, nil
	run.plate_avoid, run.plate_entered_at, run.plate_overlap_since, run.plate_peer_t, run.plate_stop_at, run.skill_prize = nil, nil, nil, nil, nil, nil
	ext.last_ds_all, ext.cb_dodger_next, ext.sess_reconn_tries, ext._cam_next = 0, 0, 0, nil
	shared.in_airlock = nil
	if STATS and STATS.check_version then STATS.check_version(false) end
	shared.shop_entindex = nil
	side.reset_fx()
	spot.reset()
	sready.reset("")
	ext.release_manual()
	ext.release_dodge()
	ext.reset()
	ext.release_camera()
	fight.forget()
end

function selfplay.OnPreReload()
	pcall(ext.release_manual)
	pcall(ext.release_dodge)
	pcall(ext.chg_dodger, false)
	pcall(side.release_globe)
	if shared.dbg_ring then shared.dbg_ring.flush_at = 0 pcall(log, "trace flush: reload") end
	ext.release_camera()
end

return selfplay
end)()}

