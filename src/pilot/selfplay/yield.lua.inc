	if t < (shared.dodge_until or 0) then
		local broke_stuck = false
		if xr then
			local door = run.arrow or exit_spot(hero)
			if door then
				local dd = (door - Entity.GetAbsOrigin(hero)):Length2D()
				ext.xr_last = t
				if not ext.xr_t or dd <= ext.xr_d - 150 or hero_restricted(hero) then
					ext.xr_t, ext.xr_d = t, dd
				elseif t - ext.xr_t >= (run.arrow and 1.0 or 3.0) then
					log("exit yield breaker", string.format("%.0f -> %.0f in %.1fs", ext.xr_d, dd, t - ext.xr_t))
					ext.xr_t, ext.xr_d = nil, nil
					ext.clear_dodge()
					ext.ignore_until = t + 1.5
					broke_stuck = true
				end
			end
		end
		if not broke_stuck and Entity.IsAlive(hero) and ext.reason ~= "manual" and not hero_restricted(hero) then
			local hpos = Entity.GetAbsOrigin(hero)
			if not ext.stuck_pos or (hpos - ext.stuck_pos):Length2D() > 45 then
				ext.stuck_pos = hpos
				ext.stuck_since = t
			elseif t - (ext.stuck_since or t) >= (((run.encounter or ""):find("cogliacci", 1, true)
				and (not shared.danger_at or (shared.danger_at(hpos.x, hpos.y, true) or 0) <= 0)
				and (type(DODGER_SLEEPS) ~= "table" or (tonumber(DODGER_SLEEPS.ALL) or 0) <= t)) and 1.5 or 4.0) then
				ext.break_n = t - (ext.break_last or -100) <= 30 and (ext.break_n or 0) + 1 or 1
				ext.break_last = t
				local ign = (run.encounter or ""):find("cogliacci", 1, true) and 1.0 or (ext.break_n >= 2 and 6.0 or 2.0)
				Log.Write(string.format("[SelfPlay] Сброс зависшей уступки доджеру Umbrella (герой стоял >4с), пауза %.0fс.", ign))
				ext.clear_dodge()
				ext.ignore_until = t + ign
				broke_stuck = true
			end
		else
			ext.stuck_pos = nil
		end
		if not broke_stuck then
			local dtask = ext.enabled() and (ext.reason == "manual" and "dodge_manual" or "dodge_ext") or "dodge"
			if run.task ~= dtask then log("yield to dodger", dtask) end
			run.last_move = nil
			set_task(dtask)
			if ext.reason ~= "manual" and ui.fight:Get() and not PILOT.cog_hit(hero, t) and t >= (run.next_dodge_cast or 0) then
				run.next_dodge_cast = t + 0.22
				dodge_cast(hero)
			end
			return
		end
	else
		ext.stuck_pos = nil
	end
	if run._is_bex and ui.fight:Get() and t >= (run.bex_mobile_next or 0)
		and not (run.in_airlock or run.minigame or run.dialog or run.interaction or run.swing
			or spot.active or shared.dc_spotlight_active or shared.dc_dodger_pending)
		and Entity.IsAlive(hero) and not hero_restricted(hero) then
		run.bex_mobile_next = t + 0.09
		local rush = run.task == "to_exit" or run.task == "backstage" or backstage_open()
		local left = rush and phase_left()
		if (not left or left > 1.3) and fight.bex_mass_active(hero) and not fight.busy(hero) then
			local units = fight.enemies(hero, Entity.GetAbsOrigin(hero), 1180 + (NPC.GetCastRangeBonus(hero) or 0))
			local ctx = fight.context(hero, units, units[1], TAG, false)
			ctx.exit_rush, ctx.breakout, ctx.kiting = rush, run.task == "breakout", run.task == "kite"
			ctx.pressure = run.pressure and run.pressure.room == run.encounter and t < (run.pressure.until_t or 0)
			ctx.danger_fn = shared.danger_at
			if rush or ctx.breakout then ctx.max_cast_point = 0.36 end
			local sent, cp = fight.bex_step(hero, ctx)
			if sent == "cast" then
				ext.pt_on_cast(hero, cp or 0)
				run.next_order, run.last_move = t + math.max(0.10, (cp or 0.2) + 0.08), nil
				log("bex mobile", ctx.cast_name or "", tostring(run.task))
				return
			end
		end
	end
	local c0 = os.clock()
	if t >= (run.next_ground or 0) then
		run.next_ground = t + 0.3
		mark_ground(hero)
	end
	think(hero)
	if ext.leave_countdown_at then
		set_task("leaving", math.max(1, math.ceil(ext.leave_countdown_at - t)))
	end
	local enc_now = (run.encounter or ""):lower()
	if Entity.IsAlive(hero) and not hero_restricted(hero) and not run.dialog
		and not sready.has_ready_mod(hero) and not ext.busy_at_rest(hero, t)
		and not NPC.HasModifier(hero, "modifier_dark_carnival_mystery_box_in_box")
		and not __hero_channel_like(hero)
		and not (run.task == "sideshow" and (run.detail == "mystery shuffle" or run.detail == "mystery opening" or run.detail == "mystery done"))
		and not enc_now:find("tight_rope", 1, true) and not enc_now:find("rope", 1, true)
		and not NPC.HasModifier(hero, ROPE_WALKING) and not NPC.HasModifier(hero, ROPE_READY)
		and run.task ~= "hold" and run.task ~= "spotlight_in" and run.task ~= "dodge_manual" then
		local hpos = Entity.GetAbsOrigin(hero)
		local moving = NPC.IsAttacking(hero) or fight.busy(hero)
		local wd = run.wd
		if moving or not wd or t < wd.since or wd.stage ~= run.stage_start_at or (hpos - wd.pos):Length2D() > 55 then
			run.wd = {pos = hpos, since = t, nudged = 0, stage = run.stage_start_at}
		elseif t - wd.since > 6.5 and t - (wd.last_reset or 0) > 6.0 then
			wd.last_reset = t
			run.nav_stick, run.path_estimate, run.walk_detour = nil, nil, nil
			wd.nudged = (wd.nudged or 0) + 1
			ext.clear_dodge()
			run.last_move, run.path, run.mv, run.progress = nil, nil, nil, nil
			run.plate_spot, run.plate_arrived = nil, nil
			run.plate_direct_until = t + 4.5
			run.walk_direct = nil
			run.explore_pt, run.explore_next, run.explore_steps, run.plate_settled, run.plate_recheck, run.plate_ready_cnt = nil, nil, 0, nil, nil, 0
			sready.cur, sready.arrived = nil, nil
			if side.globe then
				side.globe.tgt, side.globe.explore_pt, side.globe.mount_id, side.globe.mount_since = nil, nil, nil, nil
			end
			run.next_order = 0
			if ui.debug:Get() or wd.nudged == 1 then
				Log.Write(string.format("[SelfPlay] Watchdog: сброс застревания (task=%s, airlock=%s, enc=%s)",
					tostring(run.task), tostring(run.in_airlock), tostring(run.encounter)))
			end
			if run.task == "idle" or ((run.task == "plate" or run.task == "plate_go") and wd.nudged >= 2) then
				local _, rpeers, team_c = plates.ally_info(hero)
				local dest = (rpeers[1] and rpeers[1].pos) or team_c or run.arrow
				if dest and (dest - hpos):Length2D() > 260 then
					move_to(dest, false)
				end
			end
		end
	else
		run.wd = nil
	end
	local spent = (os.clock() - c0) * 1000
	if spent > (run.think_ms or 0) then run.think_ms = spent end
end

function ext.release_manual()
	if not run._manual_dctx then return end
	if run._dodger and run._dodger.running then run._dodger.reset() end
	ext.custom_live = false
	ext.chg_dodger(false)
	run._manual_dctx, run._obj_hud_next = nil, nil
	shared.in_airlock, shared.run_stage = false, nil
end

function ext.manual_dodge()
	if not run._manual_dctx and run._dodger and run._dodger.running then
		run._dodger.reset()
		run._was_dc_dodge = false
	end
	if not in_mode() or combo_held() then ext.release_manual() return end
	local hero = Heroes.GetLocal()
	if not hero or not Entity.IsAlive(hero) then ext.release_manual() return end
	local t = os.clock()
	local ctx = run._manual_dctx
	if not ctx then ctx = {} run._manual_dctx = ctx end
	if t >= (ctx.poll or 0) then
		ctx.poll = t + 0.25
		local ok, state = pcall(GameRules.GetGameState)
		local active = Enum.GameState and Enum.GameState.DOTA_GAMERULES_STATE_GAME_IN_PROGRESS or 5
		local hud = ok and state == active and hud_panel("DarkCarnivalGameHUD")
		ctx.encounter = ""
		ctx.in_airlock = not hud or hud:HasClass("Airlock")
		for _, name in ipairs(hud and hud:GetClassList() or {}) do
			if name:find("^combat_") or name:find("^bonus_") or name:find("^minigame_") or name:find("^sideshow_") then
				ctx.encounter = name
				break
			end
		end
		shared.in_airlock, shared.run_stage = ctx.in_airlock, ctx.encounter
		ctx.diff = math.min(5, math.max(1, tonumber(STATS.read_difficulty()) or 1))
	end
	if ctx.in_airlock or (not ctx.encounter:find("^combat_") and ctx.encounter ~= "bonus_player_battle") then
		if run._dodger and run._dodger.running then run._dodger.reset() end
		ext.custom_live = false
		ext.chg_dodger(false)
		return
	end
	ctx.manual_play = true
	ctx.items = ui.manual_saves:Get()
	ctx.attack_range = (NPC.GetAttackRange(hero) or 180) + (NPC.GetAttackRangeBonus(hero) or 0)
	run._dodger = run._dodger or __require("assets.dc_dodger")
	ext.custom_live = true
	run._dodger.tick(hero, ctx)
	ext.chg_dodger(true)
end

function plates.cm_cycle(hero, t)
	local cyc = run.cm_cycle
	local field = NPC.HasModifier(hero, "modifier_crystal_maiden_freezing_field") or NPC.HasModifier(hero, "modifier_crystal_maiden_freezing_field_dc")
	local riding = NPC.HasModifier(hero, "modifier_item_dark_carnival_relic_unicycle_ride")
	local enc = run.encounter or ""
	local mg = enc:find("^bonus_") or enc:find("^sideshow_") or enc:find("^minigame_")
	if not field or mg or run.in_airlock or run.backstage_since then
		run.cm_cycle = nil
		if cyc and cyc.auto and riding and not mg and (cyc.seen or t - cyc.start < 0.7) and t - cyc.start < 13 and not shared.dc_dodger_pending then
			return order(ORDER.DOTA_UNIT_ORDER_STOP) ~= false
		end
		return false
	end
	local scep = NPC.HasModifier(hero, "modifier_item_ultimate_scepter_consumed") or NPC.HasModifier(hero, "modifier_item_ultimate_scepter")
		or (NPC.HasScepter and NPC.HasScepter(hero))
	if not scep or plates.relic_on(hero, "arctic_coat") or run.dialog then return false end
	if not riding and not cyc and not (ui.items:Get() and plates.relic_on(hero, "unicycle")) then return false end
	if not cyc or t < cyc.start or t - cyc.start > 13 then
		cyc = {start = t, auto = false}
		run.cm_cycle = cyc
	end
	if not riding and (cyc.auto or cyc.seen) then
		if cyc.seen or t - (cyc.mount or cyc.start) > 0.7 then cyc.auto, cyc.seen = false, true end
		return false
	end
	if cyc.next and t < cyc.next then return false end
	cyc.next = t + 0.16
	if riding then cyc.seen = true end
	if hp_frac(hero) < 0.40 or shared.dc_dodger_pending or shared.dc_spotlight_active or t < (shared.dodge_until or 0) or backstage_open() then return false end
	local p = Entity.GetAbsOrigin(hero)
	local last = cyc.last
	local pick = fight.cm_course(hero, p, fight.enemies(hero, p, 1550), t, last, function(x, y)
		local dest = Vector(x, y, p.z)
		if not GridNav.IsTraversable(dest) or not clear_line(p, dest) then return false end
		if shared.danger_at then
			for k = 1, 3 do
				if (shared.danger_at(p.x + (x - p.x) * k / 3, p.y + (y - p.y) * k / 3) or 0) > 0 then return false end
			end
		end
		return true
	end)
	if not pick then return false end
	if not riding then
		if not ui.items:Get() or not fight.cm_mount(hero, TAG, ext.enabled()) then return false end
		cyc.auto, cyc.next, cyc.mount = true, t + 0.055, t
		run.next_order, run.last_move = t + 0.1, nil
		set_task("fight", "unicycle")
		log("cm_cycle mount")
		return true
	end
	if last and t - last.t < 0.30 and last.ux * pick.ux + last.uy * pick.uy > 0.95 then return false end
	if order(ORDER.DOTA_UNIT_ORDER_MOVE_TO_POSITION, nil, Vector(pick.x, pick.y, p.z)) then
		cyc.last = pick
		fight.cm_driven(pick)
		run.last_move = nil
		set_task("fight", "unicycle")
		run.jl("j_cm_cycle", 0.65, "hits", pick.hits)
		return true
	end
	return false
end

function plates.cm_field_step(hero, t)
	if run.in_airlock or run.dialog or run.interaction or run.minigame or run.backstage_since
		or shared.dc_spotlight_active or shared.dc_dodger_pending or t < (shared.dodge_until or 0)
		or ext.control_locked(hero) or not fight.cm_field_actions(hero, t) then return false end
	local fixed, riding = fight.cm_field_steers(hero), fight.cm_riding(hero)
	local mount = ui.items:Get() and ui.exp_tactics:Get() and plates.relic_on(hero, "unicycle")
	if not (fixed or riding or run.cm_cycle or mount or NPC.IsChannellingAbility(hero)) then return false end
	if t < (run.next_order or 0) or (run.cm_action_at and t < run.cm_action_at and t >= run.cm_action_at - 0.09) then return true end
	run.cm_action_at = t + 0.055
	local p = Entity.GetAbsOrigin(hero)
	if shared.danger_at and (shared.danger_at(p.x, p.y) or 0) > 0 then return false end
	local reach = (NPC.GetAttackRange(hero) or 150) + (NPC.GetAttackRangeBonus(hero) or 0)
	local anim, swing, point = run.anim, run.swing, attack_point(hero)
	if anim and t < anim.t + anim.point + 0.03 then return true end
	if swing and (not anim or anim.t < swing.t) and t < swing.release and (t < swing.release - point or NPC.IsAttacking(hero))
		and Entity.IsEntity(swing.target) and Entity.IsAlive(swing.target) then return true end
	run.swing = nil
	if ui.exp_tactics:Get() and plates.cm_cycle(hero, t) then return true end
	if not (fixed or riding or NPC.IsChannellingAbility(hero)) then return false end
	local all, valid, focus = fight.enemies(hero, p, math.max(1300, reach + 90)), {}, nil
	local near, best = fight.engage_radius.crystal_maiden or 700, -math.huge
	for _, u in ipairs(all) do
		if u.visible ~= false and not u.decoy and not u.attack_only and (u.hp or 1) > 0 then
			valid[#valid + 1] = u
			local d = fight.dist(p.x, p.y, u.x, u.y)
			local close = d <= near and fight.dist(p.x, p.y, u.x + (u.vx or 0) * 0.25, u.y + (u.vy or 0) * 0.25) <= near + 60
			local score = (u.weight or 1) + (u.hero and 2 or 0) + (close and 3 or 0) + (u.npc == run.focus and 0.65 or 0) - d / near
			if score > best then best, focus = score, u end
		end
	end
	local ctx = fight.context(hero, valid, focus, TAG, ext.enabled(), all)
	ctx.caster, ctx.no_dash, ctx.danger_fn = true, fixed or riding, shared.danger_at
	ctx.allow_spell, ctx.allow_item, ctx.enabled = spell_user_enabled, PILOT.brain_item_ok, spell_user_enabled
	local fired, cp = false, nil
	if not NPC.HasState(hero, Enum.ModifierState.MODIFIER_STATE_SILENCED) then
		if #valid > 0 then fired, cp = fight.hero_brain_step(hero, ctx, PILOT.combat_spell_ok)
		else
			fired, cp = fight.cm_rescue(hero, ctx, PILOT.combat_spell_ok)
			if not fired then fired, cp = fight.cm_mana(hero, ctx, PILOT.combat_spell_ok) end
		end
	end
	if fired then
		run.last_move, run.next_order = nil, t + (cp or 0) + 0.085
		fight.cm_hold_steer(run.next_order)
		ext.pt_on_cast(hero, cp or 0)
		log("brain", "cm_field", fight.last_cast_nm or "cm")
		return true
	end
	if (not anim or t >= anim.t + attack_interval(hero) - 0.05) and not NPC.HasState(hero, Enum.ModifierState.MODIFIER_STATE_DISARMED) then
		local target = ext.elite_finish(hero, all, p, reach) or target_in_range(hero, all, p.x, p.y, reach, p.z)
		if target and target.npc and Entity.IsAlive(target.npc) and (target.hp or 1) > 0
			and fight.dist(p.x, p.y, target.x, target.y) <= reach + (target.hull or 0) then
			local issued, _, redirected = order(ORDER.DOTA_UNIT_ORDER_ATTACK_TARGET, target.npc)
			if issued == true and not redirected then
				run.swing = {target = target.npc, t = t, in_range = true, release = t + 0.12 + face_time(hero, target.npc) + point + 0.05}
				run.last_shot, run.last_move = t, nil
				ext.swing_note(hero, target.npc, t)
				fight.cm_hold_steer(run.swing.release)
			end
			if issued then return true end
		end
	end
	return fixed or riding
end
