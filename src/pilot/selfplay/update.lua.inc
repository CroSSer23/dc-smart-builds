local function connection_banner()
	local ok, hud = pcall(Panorama.GetPanelByName, "DotaHud", false)
	if not ok or not hud then return false end
	local ach = __require("assets.dc_ach")
	local function get(fn, ...)
		local got, r = pcall(fn, ...)
		if got then return r end
	end
	local seen, nodes = {}, 0
	local function walk(p, depth)
		if not p or depth > 9 or seen[p] or nodes > 260 then return false end
		seen[p], nodes = true, nodes + 1
		if not get(p.IsValid, p) or get(p.IsVisible, p) == false then return false end
		local id, hit = (get(p.GetID, p) or ""):lower(), false
		for _, part in ipairs({"connectionproblem", "disconnectwarning", "autodisconnect", "netdisconnect"}) do
			hit = hit or id:find(part, 1, true) ~= nil
		end
		if not hit and get(p.GetPanelType, p) == "Label" then
			local text = get(p.GetText, p)
			if type(text) == "string" and #text >= 8 and #text <= 140 then
				text = ach.utf8_lower(text)
				local function has(s) return text:find(s, 1, true) ~= nil end
				hit = has("auto-disconnect") or has("connection problem") or has("автоотключ")
					or (has("проблем") and has("соедин")) or (has("отключ") and has("сек"))
			end
		end
		if hit then
			local b = get(p.GetBounds, p)
			if not b or ((b.w or 0) >= 10 and (b.h or 0) >= 10) then return true end
		end
		for i = 0, (get(p.GetChildCount, p) or 0) - 1 do
			if walk(get(p.GetChild, p, i), depth + 1) then return true end
		end
		return false
	end
	return walk(hud, 0)
end

function ext.check_connection(rt)
	local f = ext.freeze
	if not (ui.auto_reconnect:Get() and ui.enable:Get() and run.on and in_mode())
		or GameRules.GetGameState() ~= Enum.GameState.DOTA_GAMERULES_STATE_GAME_IN_PROGRESS or GameRules.IsPaused() then
		ext.freeze = nil
		return false
	end
	if not f or rt < f.last or rt - f.last > 3 then f = {} ext.freeze = f end
	f.last = rt
	if rt < (ext.freeze_retry or 0) then return false end
	local gt = GameRules.GetGameTime()
	if gt <= 10 then ext.freeze = nil return false end
	if not f.gt or math.abs(gt - f.gt) > 0.02 then f.gt, f.gt_at = gt, rt end
	if rt >= (f.scan_at or 0) then
		f.scan_at = rt + 2
		f.banner = connection_banner()
	end
	local hero = Heroes.GetLocal()
	if f.banner and hero and Entity.IsEntity(hero) and Entity.IsAlive(hero) and not run.in_airlock and not run.dialog and not run.minigame
		and not sready.has_ready_mod(hero) and not hero_restricted(hero) and not NPC.IsAttacking(hero)
		and run.task ~= "plate" and run.task ~= "hold" and run.task ~= "backstage" then
		local pos = Entity.GetAbsOrigin(hero)
		if not f.pos or (pos - f.pos):Length2D() > 32 then f.pos, f.pos_at = pos, rt end
	else
		f.pos = nil
	end
	local why = rt - f.gt_at >= 10 and "game time" or f.pos and rt - f.pos_at >= 10 and "hero" or nil
	if not why then return false end
	ext.freeze, ext.freeze_retry = nil, rt + 45
	ext.sess_was_dc, ext.sess_next_reconn = true, 0
	ext.leave_countdown_at, ext.sess_want_leave = nil, false
	Log.Write("[SelfPlay session] Связь зависла (" .. why .. ") — переподключаемся.")
	pcall(Engine.ExecuteCommand, "disconnect")
	ext.set_session_status(S.sess.reconnecting)
	return true
end

function selfplay.OnUpdateEx()
	ext.tick_session()
end

function ext.void_phase_tick(hero, t)
	local plan = fight.void_phase
	if not plan then return false end
	if plan.hero ~= hero or t < plan.cast or t > plan.cast + plan.phase + 0.55
		or not run.on or not ui.fight:Get() or not Entities.Contains(hero) or not Entity.IsAlive(hero)
		or run.in_airlock or run.backstage_since or run.arrow or run.survive_boss or fight.brawl
		or (run.encounter or ""):find("bonus_", 1, true) or wants("DefeatBoss") or shared.stage_boss
		or shared.dc_dodger_pending or shared.dc_spotlight_active or spot.active or PILOT.yielding(t)
		or (ext.foreign_t and ext.foreign_t >= plan.cast and ext.foreign_t <= t)
		or (ext.reason == "manual" and ext.last_trigger and ext.last_trigger >= plan.cast and ext.last_trigger <= t)
		then
		log("void portal", "dropped")
		fight.void_phase = nil
		return false
	end
	if not NPC.HasModifier(hero, "modifier_void_spirit_dissimilate_phase")
		and not NPC.HasModifier(hero, "modifier_void_spirit_dissimilate_phase_dc") then
		if plan.start or t - plan.cast > 0.55 then fight.void_phase = nil end
		return false
	end
	if not plan.start and t - plan.cast > 0.55 then fight.void_phase = nil return false end
	plan.start = plan.start or t
	plan.flee = plan.flee or hp_frac(hero) < 0.72
	local waiting = t < (run.next_order or 0)
	if plan.flee and not plan.sample and plan.phase - (t - plan.start) <= 0.45 then
		plan.mobs = {}
		for _, u in ipairs(fight.enemies(hero, plan.pos, plan.ring + plan.radius + 650)) do
			if u.npc and not (u.decoy or u.attack_only) then plan.mobs[#plan.mobs + 1] = {npc = u.npc} end
		end
	end
	local x, y = fight.void_portal(plan, t, function(px, py, z)
		local dest = Vector(px, py, z)
		return not plates.tree_blocked_pt(px, py, 60) and spot.point_hazard(px, py) <= 0
			and plates.blink_safe(dest, t) and clear_line(plan.pos, dest)
	end, waiting)
	if x then
		if not waiting then
			plan.attempts = (plan.attempts or 0) + 1
			local issued, _, redirected = order(ORDER.DOTA_UNIT_ORDER_MOVE_TO_POSITION, nil, Vector(x, y, plan.pos.z))
			if redirected then plan.stopped = true
			elseif issued == true then plan.done = true
			elseif plan.attempts >= 2 then plan.stopped = true end
			log("void portal", plan.done and "sent" or "refused", plan.flee and "flee" or "hit", string.format("ring %.0f", plan.ring))
		end
		local retry = waiting and run.next_order or math.max(t + 0.05, run.next_order or 0)
		if not plan.done and not plan.stopped and retry <= plan.start + plan.phase - 0.12 then
			run.next_think = math.min(run.next_think or retry, retry)
		end
	elseif plan.stopped and not plan.told then
		plan.told = true
		log("void portal", "none", plan.flee and "flee" or "hit", string.format("ring %.0f mobs %d", plan.ring, #plan.mobs))
	end
	return true
end

local function selfplay_on_update_body()
	fight.largo_results(false)
	local manual = not ui.enable:Get() and not shared.halted and ext.custom() and ui.manual_dodge:Get()
	if not manual then ext.release_manual() end
	if not ui.enable:Get() then
		fight.void_phase = nil
		plates.interact.cancel()
		if not manual then
			ext.release_dodge()
			ext.chg_dodger(false)
		end
		run._ui_en = false
		run.route_grid = nil
		run.on, run.armed = false, false
		shared.sp_on = false
		ext.leave_countdown_at, ext.sess_want_leave = nil, false
		set_task("off")
		if manual then ext.manual_dodge() end
		return
	end
	run._ui_en = true
	shared.halted = nil
	if not run.armed then run.on, run.armed = true, true end
	if ui.key:IsPressed() and (run.on or not ((Input.IsInputCaptured and Input.IsInputCaptured()) or (Input.IsPopupOpen and Input.IsPopupOpen()))) then
		run.on = not run.on
		if not run.on and (ext.leave_countdown_at or ext.sess_safe or ext.sess_want_leave) then
			ext.leave_countdown_at = nil
			ext.sess_safe = false
			ext.sess_want_leave = false
			Log.Write("[SelfPlay] Авто-выход отменён пользователем (пауза).")
		end
	end
	shared.sp_on = run.on
	if not run.on or not in_mode() then
		fight.void_phase = nil
		plates.interact.cancel()
		ext.release_dodge()
		ext.chg_dodger(false)
		ext.wr_post, run.combat_approach = nil, nil
		run.route_grid = nil
		set_task("off")
		return
	end
	local hero = Heroes.GetLocal()
	if not hero or not Entities.Contains(hero) then return end
	local t = now()
	if run.route_grid and t >= run.route_until then run.route_grid = nil end
	local hidx = Entity.GetIndex(hero)
	if run._hero_idx and (run._hero_idx ~= hidx or t < (run._hero_gt or t) - 5) then
		log("new match or hero detected, resetting run state")
		selfplay.OnGameEnd()
		run._hero_idx, run._hero_gt = hidx, t
		return
	end
	run._hero_idx, run._hero_gt = hidx, t
	if run._is_largo_idx ~= hidx then
		run._is_largo_idx = hidx
		local hkl = hero_key(hero):lower()
		run._is_largo = hkl:find("largo", 1, true) ~= nil
		run._is_invoker = hkl:find("invoker", 1, true) ~= nil
		run._is_bex = hkl:find("bex", 1, true) ~= nil
		run._is_axe = hkl:find("axe", 1, true) ~= nil
		run._is_sb = hkl:find("spirit_breaker", 1, true) ~= nil
		run._is_techies = hkl:find("techies", 1, true) ~= nil
		run._is_troll = hkl:find("troll_warlord", 1, true) ~= nil
		run._is_cm = hkl:gsub("_dc$", "") == "crystal_maiden"
		run._is_mirana = hkl:find("mirana", 1, true) ~= nil
		run._is_sniper = hkl:find("sniper", 1, true) ~= nil
		run._is_hoodwink = hkl:find("hoodwink", 1, true) ~= nil
		run._is_snapfire = hkl:find("snapfire", 1, true) ~= nil
	end
	if fight.meteor_watch then fight.observe_meteor(hero, t, function(_, _, msg) log("meteor_result", msg) end) end
	if t < (run.manual_until or 0) or shared.player_driving(hero, t) then
		fight.void_phase = nil
		if run._dodger and run._dodger.running then run._dodger.reset() run._was_dc_dodge = false end
		plates.interact.cancel()
		__require("assets.dc_grapple").cancel()
		set_task("dodge_manual")
		return
	end
	ext.book_probe(hero, t)
	if t >= (run.next_think or 0) and (not run._was_dc_dodge or os.clock() >= (run._obj_hud_next or 0)) then
		run.hud_polled = t
		read_hud()
		local side_on = not run.in_airlock and ui.sideshows:Get()
		local kind = side_on and side.detect_kind(hero)
		run.minigame = side_on and (kind ~= nil or (run.encounter or ""):find("^bonus_") ~= nil)
		run.native_kind = kind and kind ~= "brawl" and kind ~= "other" and kind or nil
	end
	if combo_held() or (ext.reason == "manual" and t < (shared.dodge_until or 0)) then
		__require("assets.dc_grapple").cancel()
		plates.interact.cancel()
	elseif __require("assets.dc_grapple").busy(hero, t) then return
	elseif run.interaction then
		if plates.interact.wait(hero, t) then return end
	end
	local alive = Entity.IsAlive(hero)
	if alive and not run.dialog and shared.native_minigame() then
		run.wd, side.uni_watch = nil, nil
		if t < (run.next_think or 0) then return end
		if sideshow_step(hero, run.native_kind) then
			run.next_think = t + 0.10
			return
		end
	end
	local globe = alive and shared.globe_active(hero)
	local wheels = alive and not globe and shared.cog_wheels(hero, t)
	if not ui.native_games:Get() then side.sample_drift(hero, t) end
	if wheels or globe or not alive then fight.void_phase = nil end
	if (globe and true or false) ~= (run.globe_was == true) then
		local gp = Entity.GetAbsOrigin(hero)
		if globe then
			run.globe_was, run.globe_from, run.globe_at = true, gp, t
			log("globe", "mount", NPC.HasModifier(hero, "modifier_dark_carnival_rolling_globe_on_ball") and "ball" or "dash")
		else
			log("globe", "dismount", string.format("%.1fs moved %.0f", t - (run.globe_at or t), run.globe_from and (gp - run.globe_from):Length2D() or 0))
			run.globe_was, run.globe_from, run.globe_at = nil, nil, nil
			run.path, run.progress, run.walk_detour = nil, nil, nil
		end
	end
	if shared.cyclone_until and shared.cyclone_until - t > 0.16 then shared.cyclone_until = nil end
	if shared.ally_cyclone_until and shared.ally_cyclone_until - t > 0.72 then shared.ally_cyclone_until = nil end
	if t < (shared.cyclone_until or 0) or t < (shared.ally_cyclone_until or 0) then return end
	if alive and not globe and not combo_held() and ui.fight:Get() and (wheels or PILOT.yielding(t)) and ext.reason ~= "manual"
		and (type(DODGER_SLEEPS) ~= "table" or (tonumber(DODGER_SLEEPS.ALL) or 0) <= t)
		and (Entity.GetHealth(hero) or 0) < 0.35 * math.max(1, Entity.GetMaxHealth(hero) or 1) then
		local ro = run._rd_opts or {}
		run._rd_opts = ro
		ro.items = ui.items:Get()
		ro.allow_spell = spell_user_enabled
		ro.in_airlock = run.in_airlock
		ro.burst_guard = false
		ro.self_only = true
		local used = fight.reactive_defense_tick(hero, TAG, ext.enabled(), ro)
		ro.self_only = nil
		if used then return end
	end
	ext.custom_live = ext.custom() and alive and not globe and not combo_held() and not run.in_airlock and not ext.charging(hero, t)
		and not (ext.reason == "manual" and t < (shared.dodge_until or 0)) and (t >= (ext.dc_mg_until or 0) or ext.dc_mg_until - t > 1)
	if not ext.custom_live then ext.release_dodge() end
	if ext.custom_live and not run.minigame and not GameRules.IsPaused() then
		local dd = run._dodger or __require("assets.dc_dodger")
		run._dodger = dd
		if dd.lift or dd.air or NPC.HasModifier(hero, "modifier_eul_cyclone") or NPC.HasModifier(hero, "modifier_wind_waker_cyclone") then
			local lifted, why = dd.air_tick(hero, t)
			if lifted then
				run.anim, run.swing, run.last_move, run.cog_chase = nil, nil, nil, nil
				run.next_think, run.next_order = t, t
				set_task("dodge", why)
				return
			end
		end
	end
	if alive and not globe and fight.box_self_save(hero, t, ui.box_eul:Get() and shared.box_items_allowed(t), TAG, ext.enabled()) then
		run.anim, run.swing, run.last_move, run.cog_chase = nil, nil, nil, nil
		run.next_think, run.next_order = t, t
		set_task("dodge", "box_cyclone")
		return
	end
	if not combo_held() and ui.fight:Get() and not run.in_airlock then
		fight.micro_summons_tick(hero, TAG, false, shared.danger_at, ui.items:Get() and not run.minigame and not run.in_vestibule, run,
			PILOT.spell_ok, PILOT.brain_item_ok)
	end
	ext.pt_tick(hero)
	if alive and not globe and not wheels and not combo_held() then
		local yld = PILOT.yielding(t)
		if run._is_axe then fight.axe_observe(hero, t) end
		if run._is_techies and ui.fight:Get() and not run.in_airlock and not run.minigame and not shared.dc_dodger_pending
			and fight.techies_traveling(hero, t, TAG, spell_user_enabled) then return end
		local cog_after = ext.custom_live and not run.minigame and spot.cog_room()
		if not cog_after and ext.reactive_tick(hero, t, yld, ui.ally_wind:Get()) then return end
		if ext.custom_live then
			local dd = run._dodger
			if not dd then dd = __require("assets.dc_dodger") run._dodger = dd end
			local dctx = run._dctx
			if not dctx then dctx = {} run._dctx = dctx end
			local sb = shared.stage_boss
			dctx.is_boss = sb ~= nil and Entity.IsEntity(sb) and Entity.IsAlive(sb)
			dctx.items = ui.items:Get()
			dctx.stop_field = run._is_cm and fight.cm_cancel or nil
			dctx.cm_mode = run._is_cm and fight.cm_field_mode or nil
			dctx.cm_enabled = run._is_cm and ui.fight:Get() and not backstage_open() and spell_user_enabled or nil
			dctx.cm_escape = dctx.cm_enabled and fight.cm_escape or nil
			dctx.encounter = run.encounter
			dctx.in_airlock = run.in_airlock
			dctx.in_vestibule = run.in_vestibule == true
			dctx.finale_commit = t < (run.finale_commit_until or 0)
			dctx.dialog = run.dialog
			dctx.diff = math.min(5, math.max(1, tonumber(STATS.read_difficulty()) or 1))
			dctx.attack_range = (NPC.GetAttackRange(hero) or 180) + (NPC.GetAttackRangeBonus(hero) or 0)
			dctx.save_until = fight.reactive_cast_until and fight.reactive_cast_until(hero, t) or 0
			dctx.exit_shot = run._is_sniper and fight.sniper_evade or run._is_hoodwink and fight.hw_evade or run._is_bex and fight.bex_evade or nil
			dctx.exit_reason = run._is_sniper and "stop_assassinate" or run._is_bex and "stop_shriek" or nil
			dctx.stop_kisses = run._is_snapfire and ext.kisses_stop or nil
			dctx.lifesteal = ui.fight:Get() and not backstage_open() and ext.light_satanic or nil
			dctx.shukuchi = ui.fight:Get() and not backstage_open() and dctx.items and fight.shukuchi or nil
			dctx.cookie_enabled = run._is_snapfire and ui.fight:Get() and not backstage_open() and spell_user_enabled or nil
			dctx.mirana_enabled = run._is_mirana and ui.fight:Get() and not backstage_open() and spell_user_enabled or nil
			local door = (run.backstage_since or run.backstage_event) and backstage_open() and ui.objectives:Get()
				and (run.arrow or run.last_exit_goal or run.exit_last) or nil
			if not door and run.gate_lane and ui.objectives:Get() and wants("Survive") and not (run.guard_zone or run.minigame
				or run.dialog or run.interaction or run.in_airlock or run.survive_boss or carrying_crystal(hero)) then
				local approach = plates.exit_approach(t)
				door = approach and approach.door
			end
			plates.exit_dodge_ctx(dctx, hero, door, run.exit_route, t)
			local an, sw = run.anim, run.swing
			if an and t < an.t + an.point then
				dctx.swing_rem = an.t + an.point - t
			elseif sw and sw.in_range and t < (sw.release or 0) then
				dctx.swing_rem = sw.release - t
			else
				dctx.swing_rem = 0
			end
			local kiting = run.task == "kite" or t < (shared.kiting_until or 0)
			dctx.kiting, dctx.kite_x, dctx.kite_y = kiting, nil, nil
			if kiting then
				local kp = (run.last_move and run.last_move.pos) or run.spot
				if kp and kp.x and kp.y then dctx.kite_x, dctx.kite_y = kp.x, kp.y end
			end
			local te = spot.boss
			if not (te and Entity.IsEntity(te) and Entity.IsAlive(te)) then
				te = not kiting and sw and sw.target or nil
				if te and not (Entity.IsEntity(te) and Entity.IsAlive(te)) then te = nil end
			end
			dctx.target_x, dctx.target_y = nil, nil
			if te then
				local ok_bp, bp = pcall(Entity.GetAbsOrigin, te)
				if ok_bp and bp then dctx.target_x, dctx.target_y = bp.x, bp.y end
			end
			local took = dd.tick(hero, dctx)
			if dd.last_reason == "minigame" or dd.last_reason == "minigame_mod" then
				ext.dc_mg_until = t + 1
				ext.release_dodge()
			else
				ext.chg_dodger(true)
				local defended = cog_after and not (took and dd.cyclone_until and t < dd.cyclone_until)
					and ext.reactive_tick(hero, t, yld, not took and ui.ally_wind:Get() and shared.box_items_allowed(t) and not spot.active)
				if defended and not took then return end
				if took then
					fight.void_phase = nil
					if dd.cyclone_until and t < dd.cyclone_until then
						run.anim, run.swing, run.last_move, run.cog_chase = nil, nil, nil, nil
						run.next_think, run.next_order = t, t
						run._was_dc_dodge = true
						set_task("dodge", dd.last_reason)
						return
					end
					if dd.state == "lifesteal" then return end
					if dd.last_reason == "stop_mirana" then
						run.next_order, run.next_think, run.swing, run.last_move = t, t, nil, nil
						run.next_dodge_cast = t + 0.25
					end
					if run._is_cm and dd.issued_step and not fight.cm_field_active(hero) then fight.cm_clear_field(t, true) end
					local shot_out = run._is_snapfire and run.kisses_at and dd.issued_step and ext.kisses_stop(hero, t)
					if shot_out and dd.step_dest then
						order(dd.step_order or ORDER.DOTA_UNIT_ORDER_MOVE_TO_POSITION, nil, dd.step_dest, nil, true)
					end
					ext.dodge_step(t, dd.issued_step)
					if (dd.issued_step or NPC.IsRunning(hero)) then ext.abyss_step(hero, t, dd.issued_step) end
					if not run._was_dc_dodge then run.next_dodge_cast = math.max(run.next_dodge_cast or 0, t + 0.12) end
					run._was_dc_dodge = true
					set_task("dodge", dd.last_reason)
					if not defended and not yld and not dd.issued_step and t >= (run.next_dodge_cast or 0) and NPC.IsRunning(hero)
						and ui.fight:Get() and ui.items:Get() and not run.minigame and not (run.in_vestibule or run.dialog or run.interaction or fight.brawl
						or run.backstage_since or run.final_transition or backstage_open() or t < (run.manual_until or 0)
						or ext.control_locked(hero) or fight.kk_ship_pending(hero, TAG)) and fight.guard_step(hero, t, TAG, ext.enabled()) then
						run.next_dodge_cast = t + 0.16
						return
					end
					if run._is_largo and ui.fight:Get() and not dd.issued_step and not fight.busy(hero) and not fight.largo_between_rounds(run)
						and fight.largo_beat_tick(hero, TAG, false, true, run.task == "backstage", spell_user_enabled) then return end
					if dd.last_reason == "stop_mirana" or (dd.cm_until and t < dd.cm_until) or dd.last_reason == "stop_freezing_field"
						or dd.last_reason == "stop_assassinate" or dd.last_reason == "release_sharpshooter" or dd.last_reason == "stop_shriek"
						or dd.last_reason == "spotlight_stop_kisses" or (dd.cookie_until and t < dd.cookie_until) or shared.dc_spotlight_active then return end
					if ui.fight:Get() and t >= (run.next_dodge_cast or 0) and NPC.IsRunning(hero) then
						run.next_dodge_cast = t + 0.16
						dodge_cast(hero)
					end
					return
				elseif dd.last_reason == "disabled" and ext.control_locked(hero) then
					run.swing, run.last_move, run.cog_chase = nil, nil, nil
					run.next_think = t
					set_task("dodge", "control")
					return
				elseif run._was_dc_dodge then
					ext.resume_after_dodge(t)
				end
			end
		end
		ext.port_clock(t)
		if not yld and ui.fight:Get() and not run.in_airlock and not run.dialog then
			ext.abyss_step(hero, t, false)
		end
		if run._is_snapfire and ext.kisses_watch(hero, t) then return end
		if run._is_snapfire and run.kisses_at and ext.kisses_step(hero, t, run.in_airlock or backstage_open() or not ui.fight:Get()) then return end
		if not yld and ui.fight:Get() and not run.in_airlock and not run.dialog then
			if fight.hw_charge(hero, t, TAG, spell_user_enabled, shared.danger_at) then return end
			if fight.sniper_recheck(hero, t, TAG) then
				run.next_order, run.next_think, run.swing = t, t, nil
				return
			end
		end
		if run._is_largo then
			if not yld and ui.fight:Get() and not fight.largo_between_rounds(run) and not run.dialog then
				if not fight.busy(hero) then fight.largo_beat_tick(hero, TAG, ext.enabled(), false, run.task == "backstage", spell_user_enabled) end
				if fight.largo_hold(hero, t) then return end
			elseif ui.fight:Get() and fight.largo_between_rounds(run) then
				fight.largo_rest(hero, TAG)
			end
		elseif run._is_invoker and fight.invoker_fast_tick then
			if not yld then fight.invoker_fast_tick(hero, TAG, ext.enabled()) end
		elseif run._is_bex and fight.bex_shrieking(hero, shared.dc_spotlight_active) then
			local pos_b = Entity.GetAbsOrigin(hero)
			if run.in_airlock or backstage_open() or spot.active or run.task == "to_exit" or run.task == "backstage" or shared.dc_spotlight_active then
				fight.bex_evade(hero, t, TAG, shared.dc_spotlight_active)
			else
				fight.bex_check_shriek_stop(hero, fight.enemies(hero, pos_b, 1190 + (NPC.GetCastRangeBonus(hero) or 0)), TAG, ext.enabled(), shared.danger_at)
			end
			return
		elseif ui.fight:Get() and (NPC.IsChannellingAbility(hero) or fight.cm_field_active(hero)) then
			local stopped = fight.check_channel_stop(hero, TAG, ext.enabled(), shared.danger_at, spell_user_enabled)
			if run._is_cm and (stopped or (not yld and plates.cm_field_step(hero, t)) or fight.cm_field_locks(hero)) then return end
		elseif run._is_cm then
			if fight.cm_field_pending(t) then return end
			fight.cm_clear_field(t)
		end
	end
	if alive and not globe and not wheels and not combo_held() and ui.fight:Get() and t >= (run.next_order or 0) and not PILOT.yielding(t)
		and NPC.GetUnitName(hero):find("crystal_maiden", 1, true) and ui.exp_tactics:Get() and plates.cm_cycle(hero, t) then return end
	if fight.meteor_wait(hero, t) and not (run.in_airlock or backstage_open()) then shared.boss_active_at = os.clock() return end
	if t < run.next_think then return end
	run.next_think = t + (alive and not run.in_airlock and (spot.boss ~= nil or wants("DefeatBoss")
		or #fight.enemies(hero, Entity.GetAbsOrigin(hero), 1200) > 0) and 0.05 or 0.1)
	run._ui_debug = ui.debug:Get()
	if t < (run.burst_at or 0) or t - (run.burst_at or -99) > 0.095 then
		run.burst_at = t
		local bh = Entity.GetHealth(hero) or 0
		if Entity.IsAlive(hero) and run.burst_hp and bh < run.burst_hp then
			local blost = run.burst_hp - bh
			if blost > (run.burst_v or 0) or t - (run.burst_t or -99) > 10 then run.burst_v, run.burst_t = blost, t end
			run.hit_at = t
		end
		run.burst_hp = Entity.IsAlive(hero) and bh or nil
	end
	if run.jr then
		local jr, jp = run.jr, Entity.GetAbsOrigin(hero)
		local jdt = t - (jr.tick_at or t)
		jr.tick_at = t
		if jdt > 0 and jdt < 1 and alive and (run.task == "fight" or run.task == "boss" or run.task == "kite" or run.task == "strafe") then
			jr.combat = (jr.combat or 0) + jdt
			local age = t - (fight.last_cast_at or -99)
			if age >= 0 and age < 0.5 then jr.casting = (jr.casting or 0) + jdt
			elseif not NPC.IsAttacking(hero) and not NPC.IsChannellingAbility(hero) then jr.quiet = (jr.quiet or 0) + jdt end
		end
		if jdt > 0 and jdt < 1 and jr.px and (jp.x - jr.px) ^ 2 + (jp.y - jr.py) ^ 2 < 100 and not NPC.IsAttacking(hero) then
			jr.idle = jr.idle + jdt
			jr.it = jr.it or {}
			local itk = run.task or "?"
			jr.it[itk] = (jr.it[itk] or 0) + jdt
		end
		jr.px, jr.py = jp.x, jp.y
		local jalive = Entity.IsAlive(hero)
		local jhp = Entity.GetHealth(hero) or 0
		if jalive and jr.hp and jhp < jr.hp then
			local lost = jr.hp - jhp
			if not jr.ev then
				jr.dmg = jr.dmg + lost
				local jt = run.task or "?"
				jr.src[jt] = (jr.src[jt] or 0) + lost
			end
		end
		local hp_before = jr.hp
		jr.hp = jalive and jhp or nil
		if jr.alive and not jalive then
			jr.deaths = jr.deaths + 1
			log("j_death", run.encounter or "", "task", run.task, run.detail or "", "focus", run.j_focus_nm or "-",
				string.format("room_dmg %.0f", jr.dmg),
				string.format("hp_before %.2f", (hp_before or 0) / math.max(1, Entity.GetMaxHealth(hero) or 1)),
				run.arrow_hide_at and t - run.arrow_hide_at <= 0.3 and "gate" or "")
			if (run.encounter or ""):lower():find("tight_?rope") then run.rope_skip_until = now() + 20 end
		end
		jr.alive = jalive
	end
	run._ui_side_or_obj = ui.sideshows:Get() or ui.objectives:Get()
	run._ui_spot = (ui.spotlight and ui.spotlight:Get()) == true
	if combo_held() then
		fight.void_phase = nil
		ext.release_dodge()
		ext.chg_dodger(false)
		ext.wr_post = nil
		ext.leave_countdown_at = nil
		run.next_order = math.max(run.next_order or 0, t + 0.35)
		set_task("paused")
		return
	end
	ext.check_hopeless_solo(hero, t, spot.boss)
	if ext.check_auto_leave(hero, t) then return end
	if run.hud_polled ~= t then read_hud() end
	survey_optional(hero)
	if ext.supernova_wait(hero, t) then return end
	if side.uni_unstick(hero, t) then return end
	if Entity.IsAlive(hero) then spot.scan(hero, t) else spot.active, spot.aim, spot.best = false, nil, nil end
	spot.publish_boss(t)
	ext.tick(hero, t)
	if globe or not alive then ext.wr_post = nil
	else ext.post_dodge(hero, t, wheels or t < (shared.dodge_until or 0)) end
	if ui.debug:Get() and t >= (run.next_beat or 0) and Entity.IsAlive(hero) then
		run.next_beat = t + 1
		local hp = Entity.GetHealth(hero) / math.max(1, Entity.GetMaxHealth(hero))
		local near = fight.enemies(hero, Entity.GetAbsOrigin(hero), 650)
		local exit = exit_spot(hero)
		log("beat", string.format("hp %.0f%% (%d) crowd %.1f limit %.1f lvl %d left %s exit %s", hp * 100, math.floor(Entity.GetHealth(hero) or 0),
			crowd_weight(hero, near, 650), engage_limit(hero, hp), math.floor(NPC.GetCurrentLevel(hero) or 0), tostring(phase_left()),
			exit and string.format("%.0f at %.0f,%.0f me %.0f,%.0f", (exit - Entity.GetAbsOrigin(hero)):Length2D(), exit.x, exit.y,
				Entity.GetAbsOrigin(hero).x, Entity.GetAbsOrigin(hero).y) or "-"))
		log("combat", string.format("think %.1fms swings %d xp %.0f ", run.think_ms or 0, run.attacks or 0, Hero.GetCurrentXP(hero)) .. (run.dbg or ""))
		run.think_ms, run.dbg, run.attacks = 0, nil, 0
		if run.hurt then
			local rows = {}
			for k, v in pairs(run.hurt) do rows[#rows + 1] = {k, v} end
			table.sort(rows, function(a, b) return a[2] > b[2] end)
			local parts = {}
			for i = 1, math.min(4, #rows) do parts[i] = string.format("%s %.0f", rows[i][1], rows[i][2]) end
			log("hurt", table.concat(parts, ", "))
			run.hurt = nil
		end
	end
	if ui.debug:Get() then
		local seen = {}
		for kind, done in pairs(run.objectives) do seen[#seen + 1] = kind .. (done and "+" or "-") end
		table.sort(seen)
		local key = table.concat(seen, " ") .. (run.in_airlock and " [airlock]" or "")
		if key ~= run.last_objectives then
			run.last_objectives = key
			log("objectives", key)
		end
	end
	if globe then
		shared.goal = nil
		run.last_move, run.mv, run.spot, run.flee_lock, run.swing = nil, nil, nil, nil, nil
		run.wd, run.walk_osc = nil, nil
		if side.globe then
			if not side.globe.open then plates.clear_nav_cache() end
			side.globe.open, side.globe.mounted_ever = true, true
			local left = phase_left()
			if left and left > 0 then side.globe.min_left = math.min(side.globe.min_left or left, left) end
		end
		if ui.sideshows:Get() and not ui.native_games:Get() and not run.in_airlock then
			local ok_g, res_g = pcall(sideshow_step, hero, "globe")
			if not ok_g then log("sideshow error", "globe", tostring(res_g)) end
		end
		set_task("sideshow", "globe")
		return
	end
	if fight.void_phase and ext.void_phase_tick(hero, t) then return end
	if wheels then
		shared.goal = nil
		run.last_move, run.mv, run.spot, run.flee_lock, run.swing = nil, nil, nil, nil, nil
		if run.task ~= "dodge_ext" then set_task("dodge_ext") end
		PILOT.cog_hit(hero, t)
		return
	end
	if fight.reactive_cast_until then
		local defensive_until = fight.reactive_cast_until(hero, t)
		if defensive_until and defensive_until > t then
			run.next_order = math.max(run.next_order or 0, defensive_until)
		end
	end
	if ext.book_pending(hero, t) or t < run.next_order then return end
	local xr = Entity.IsAlive(hero) and ext.reason ~= "manual" and t >= (shared.cog_until or 0)
		and (t >= (run.greedy_until or 0) or (run.greedy_out ~= nil and run.greedy_out.away == true))
		and (run.backstage_since ~= nil or run.backstage_open or run.arrow ~= nil) and backstage_open()
		and hp_frac(hero) > 0.34
	if xr then
		local enc_l = (run.encounter or ""):lower()
		if enc_l:find("boss", 1, true) or enc_l:find("cogliacci", 1, true) then xr = false end
	end
	if not xr or t - (ext.xr_last or -100) > 1.5 or t < (ext.xr_last or -100) or t < (ext.xr_t or -100) then
		ext.xr_t, ext.xr_d, ext.xr_last = nil, nil, nil
	end
	local ycap = xr and 0.8 or 2.5
	if (shared.dodge_until or 0) > t + ycap then shared.dodge_until = t + ycap end
	if t < (shared.dodge_until or 0) and ext.reason ~= "manual" and ext.safe_no_dodge(t) then
		ext.clear_dodge()
	end
	if t < (shared.dodge_until or 0) and ext.reason ~= "manual" and t < (run.finale_commit_until or 0)
		and Entity.IsAlive(hero) and hp_frac(hero) > 0.34 then
		local door = run.arrow or exit_spot(hero)
		if door and (door - Entity.GetAbsOrigin(hero)):Length2D() <= 440 then ext.clear_dodge() end
	end
