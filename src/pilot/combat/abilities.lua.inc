local IMMEDIATE, NO_TARGET = 2048, 4
local function has_flag(flags, bit) return math.floor(flags / bit) % 2 == 1 end

spot.boss_blocked_spells = {
	crystal_maiden_freezing_field = true, keeper_of_the_light_illuminate = true,
	keeper_of_the_light_spirit_form_illuminate = true,
	snapfire_mortimer_kisses = true,
	oracle_fortunes_end = true,
	kunkka_x_marks_the_spot = true, mars_arena_of_blood = true, hoodwink_sharpshooter = true,
}

function spot.block_boss_spell(name)
	local hero = name:find("crystal_maiden_freezing_field", 1, true) and Heroes.GetLocal()
	if hero and fight.has_scepter(hero) and fight.has_relic(hero, "arctic_coat")
		and Entity.GetHealth(hero) >= 0.7 * Entity.GetMaxHealth(hero) then return false end
	return spot.boss_blocked_spells[(name:gsub("_dc$", ""))] == true and not fight.brawl and not run.in_airlock
		and (wants("DefeatBoss") or (spot.boss ~= nil and Entity.IsEntity(spot.boss) and Entity.IsAlive(spot.boss)
			and spot.is_stage_boss(spot.boss)))
end

local function spell_user_enabled(ab)
	local name = Ability.GetName(ab)
	if not name then return true end
	if spot.block_boss_spell(name) then return false end
	local sc, tc = PILOT.spell_cfg, os.clock()
	if not sc or tc >= sc[1] then sc = {tc + 1} PILOT.spell_cfg = sc end
	local v = sc[name]
	if v == nil then
		local ok, r = pcall(Config.ReadInt, "dc_combo", "spell:" .. name, 1)
		v = not ok or r ~= 0
		sc[name] = v
	end
	return v
end
PILOT.spell_ok = spell_user_enabled
function PILOT.brain_item_ok(item)
	if not item or not Entities.Contains(item) or not ui.items:Get() then return false end
	local spec, name = fight.item_spec(item)
	return name and allowed_item(name, spec) and (not fight.brain_item_enabled or fight.brain_item_enabled(name))
end

function spot.refresh_boss(ctx, ult)
	local hero = ctx.hero
	local here = Entity.GetAbsOrigin(hero)
	local range = Ability.GetCastRange(ult) or 0
	if range > 0 then range = range + (NPC.GetCastRangeBonus(hero) or 0)
	else range = (NPC.GetAttackRange(hero) or 0) + (NPC.GetAttackRangeBonus(hero) or 0) end
	for _, u in ipairs(ctx.units) do
		if fight.room_boss(u.name, run.encounter) and fight.stage_name(u.name) and not u.immune
			and fight.boss_available(u) and fight.live_target(hero, u.npc) then
			local p = Entity.GetAbsOrigin(u.npc)
			if p and here and (p.x - here.x) ^ 2 + (p.y - here.y) ^ 2 <= range ^ 2 then return true end
		end
	end
	return false
end

function spot.boss_context(ctx, uptime, remaining)
	ctx.landing_safe = spot.landing_safe
	if fight.brawl or run.minigame or run.in_airlock or run.survive_boss or wants("Survive")
		or run.backstage_event or ctx.exit_rush then return end
	local room = run.encounter
	if room == "" and (run.last_combat_room == "combat_15_cogliacci"
		or run.last_combat_room == "combat_16_cogliacci_transformed") then room = run.last_combat_room end
	fight.set_combo_boss(ctx, spot.boss, wants("DefeatBoss"), room)
	if not ctx.boss_fight then return end
	ctx.refresh_boss = spot.refresh_boss
	ctx.boss_uptime = uptime == true and not ctx.ward_response and ctx.boss_u ~= nil
	ctx.next_attack_in = ctx.boss_uptime and (remaining or 0) or nil
end

function fight.pick_focus(hero, units, hx, hy, intended)
	local reach = fight.engage_radius[(NPC.GetUnitName(hero) or ""):lower():gsub("^npc_dota_hero_", ""):gsub("_dc$", "")] or 700
	local focus, best, valid = nil, -math.huge, {}
	for _, u in ipairs(units) do
		if u.visible ~= false and not u.decoy and not u.attack_only and (u.hp or 1) > 0 then
			valid[#valid + 1] = u
			local d = fight.dist(hx, hy, u.x, u.y)
			local close = d <= reach and fight.dist(hx, hy, u.x + (u.vx or 0) * 0.25, u.y + (u.vy or 0) * 0.25) <= reach + 60
			local score = (u.weight or 1) + (u.hero and 2 or 0) + (close and 3 or 0) + (intended and u.npc == intended and 0.65 or 0) - d / reach
			if score > best then best, focus = score, u end
		end
	end
	return focus, valid
end

function fight_step(hero, units, on_the_move, no_attack, opts)
	if fight.nothl_recent(hero) and fight.nothl.logged ~= fight.nothl.at and GameRules.GetGameTime() - fight.nothl.at >= 1 then
		fight.nothl.logged = fight.nothl.at
		local p = Entity.GetAbsOrigin(hero)
		local pid = Player.GetPlayerID(Players.GetLocal())
		local mods, near = {}, {}
		for _, m in ipairs(NPC.GetModifiers(hero) or {}) do mods[#mods + 1] = Modifier.GetName(m) end
		for _, u in ipairs(fight.world()) do
			if u ~= hero and Entity.GetTeamNum(u) == Entity.GetTeamNum(hero) and (Entity.GetAbsOrigin(u) - p):Length2D() < 1500 then
				near[#near + 1] = (NPC.GetUnitName(u) or "?") .. (NPC.IsControllableByPlayer(u, pid) and "*" or "") .. (NPC.IsIllusion(u) and "i" or "")
			end
		end
		local e = NPC.GetAbility(hero, "dazzle_nothl_projection_end_dc") or NPC.GetAbility(hero, "dazzle_nothl_projection_end")
		log("nothl", string.format("@%.0f,%.0f stun=%s end=%s on=%s", p.x, p.y, tostring(NPC.IsStunned(hero)), e and tostring(not Ability.IsHidden(e)) or "nil", tostring(fight.nothl_on(hero))), table.concat(mods, ","), table.concat(near, ","))
	end
	if fight.nothl_on(hero) then
		run.next_order = now() + 0.15
		return true
	end
	local hx, hy = fight.origin(hero)
	local plan_entry = HERO_PLAN[hero_key(hero)]
	local is_caster = not (plan_entry and plan_entry.attacker)
	opts = opts or {}
	local intended = run.focus or (run.last_move and run.last_move.attack_target)
	local focus, valid = fight.pick_focus(hero, units, hx, hy, intended)
	local ctx = fight.context(hero, valid, focus, TAG, ext.enabled(), units)
	focus = focus or fight.nearest(hx, hy, units)
	ctx.diff = STATS.read_difficulty()
	ctx.caster = is_caster
	ctx.kiting = opts.kiting == true or on_the_move == true
	ctx.landing_safe = spot.landing_safe
	ctx.spotlight = spot.active or shared.dc_spotlight_active
	ctx.items_enabled = ui.items:Get() and not (run.minigame or run.in_airlock or run.in_vestibule)
	ctx.minigame = run.minigame and true or false
	ctx.skip_solar = (opts.exit_rush or opts.breakout or opts.local_defense) and true or false
	ctx.wave_age = run.stage_start_at and math.max(0, now() - run.stage_start_at)
	ctx.strict_unit_range = true
	ctx.max_cast_point = opts.max_cp
	local dpend = shared.dc_dodger_pending
	if dpend then
		ctx.free_window = type(dpend) == "table" and dpend.free_window or 0
		local lim = math.max(0, ctx.free_window - 0.06)
		ctx.max_cast_point = ctx.max_cast_point and math.min(ctx.max_cast_point, lim) or lim
	end
	ctx.snap_in_range, ctx.snap_shot, ctx.snap_volley = opts.snap_in_range, opts.snap_shot, opts.snap_volley
	ctx.trapped = opts.trapped == true
	ctx.no_dash = opts.no_dash == true
	ctx.local_defense = opts.local_defense == true
	ctx.exit_rush = opts.exit_rush == true
	spot.boss_context(ctx, opts.boss_uptime, opts.next_attack_in)
	ctx.dodge_pending = shared.dc_dodger_pending and true or false
	if run._dodger and run._dodger.primal_close and run._dodger.primal_close(hero, now()) then ctx.max_cast_point, ctx.no_dash, ctx.kiting = math.min(ctx.max_cast_point or 0.12, 0.12), true, true end
	ctx.chain_escape = opts.chain_escape == true and not ctx.no_dash and not ctx.dodge_pending
	local hkl = hero_key(hero):lower()
	ctx.formation = ui.arena_tactics ~= nil and ui.arena_tactics:Get() and not fight.brawl
	ctx.door_open = backstage_open()
	local survive_only = wants("Survive") and not wants("DefeatBoss")
	if survive_only and (hkl:find("arc_warden", 1, true) or hkl:find("kunkka", 1, true) or hkl:find("legion_commander", 1, true)) then
		ctx.wave_left = phase_left()
		if ctx.wave_left and ctx.wave_left <= 55 and hkl:find("legion_commander", 1, true) then
			ctx.leave_time = ext.leave_time(hero, Entity.GetAbsOrigin(hero))
		end
	end
	if hkl:find("spirit_breaker", 1, true) then ctx.hold_ground = ext.hold_ground(hero) end
	if survive_only and hkl:find("spirit_breaker", 1, true) then
		ctx.wave_left = phase_left()
		if ctx.wave_left and ctx.wave_left <= 55 then ctx.exit_goal = exit_spot(hero) end
	end
	if hkl:find("techies", 1, true) then
		ctx.exit_rush = ctx.exit_rush or run.task == "to_exit" or run.task == "backstage"
		ctx.reserve_jump = wants("Survive") and (phase_left() or 90) <= 7
	end
	ctx.auto_cycle = run._is_cm and ui.items:Get() and not ctx.skip_solar and not run.minigame
	if run._is_cm then
		local gate, haz = run.cm_gate, __require("assets.dc_hazard")
		if gate and gate.room == run.encounter and now() >= gate.at and now() - gate.at < 0.7 then ctx.cm_gate_left = gate.left end
		if not run.minigame then
			ctx.finale_volley = haz.finale_channel_unsafe(hero, now())
			if not fight.has_scepter(hero) then ctx.hold_field = haz.lich_channel_unsafe(hero, now()) end
		end
	end
	if hkl:find("mirana", 1, true) then
		local tm = now()
		ctx.leap_hold = opts.breakout or opts.local_defense or run.team_goal or run.task == "to_exit" or run.task == "backstage" or run.task == "evade" or run.task == "regroup" or run.task == "breakout"
			or tm < (shared.dodge_until or 0) + 0.4 or (shared.dodge_resume_at ~= nil and tm - shared.dodge_resume_at < 0.65)
			or (wants("Survive") and (phase_left() or 90) <= 7)
	end
	if hkl:find("gyrocopter", 1, true) or hkl:find("sniper", 1, true) then
		if ctx.spotlight and run._dodger and run._dodger.recentering then return false end
		ctx.stage_test = function(npc, name)
			local nm = name
			if (not nm or nm == "") and npc and Entity.IsEntity(npc) then nm = NPC.GetUnitName(npc) end
			return fight.stage_name(nm) and spot.is_boss_unit(name, npc)
		end
		if survive_only then ctx.wave_left = phase_left() end
	end
	ctx.allow_spell, ctx.allow_item, ctx.enabled = spell_user_enabled, PILOT.brain_item_ok, spell_user_enabled
	ctx.golem_run = run
	if not (opts.breakout or opts.local_defense) then fight.micro_summons(hero, ctx) end
	ctx.breakout = opts.breakout == true or nil
	if hkl:find("largo", 1, true) or hkl:find("venomancer", 1, true) then
		ctx.wheels = shared.dc_dodger_native_active and run._dodger and run._dodger.wheel_pressure and run._dodger.wheel_pressure(Entity.GetAbsOrigin(hero), now()) or nil
	end
	local largo_state, largo_cp
	if hkl:find("largo", 1, true) ~= nil and not fight.largo_between_rounds(run) then
		largo_state, largo_cp = fight.largo_step(hero, ctx)
		if largo_state == "basic" then
			run.next_order = now() + math.max(0.28, (largo_cp or 0.25) + 0.14)
			run.last_move = nil
			log("brain", "largo", fight.last_cast_nm or largo_state, "units", #units)
			return true
		elseif largo_state == "song" then
			log("brain", "largo", fight.last_cast_nm or largo_state, "units", #units)
			run.next_order = now() + 0.06
			return true
		end
	end
	if opts.breakout then
		if hkl:find("crystal_maiden", 1, true) and not ctx.dodge_pending then
			local cast, cp = fight.hero_brain_step(hero, ctx, spell_user_enabled)
			if cast then
				log("brain", "cm_unpin", fight.last_cast_nm or "cm")
				ext.pt_on_cast(hero, cp or 0)
				run.next_order = now() + math.max(0.06, (cp or 0) + 0.05)
				run.last_move = nil
				return true
			end
		end
		return false
	end
	local largo_in_song = (largo_state == "songmode")
	local is_invoker = hkl:find("invoker", 1, true) ~= nil
	local is_bex = hkl:find("bex", 1, true) ~= nil
	local is_arc = hkl:find("arc_warden", 1, true) ~= nil
	local is_lc = hkl:find("legion_commander", 1, true) ~= nil
	local ship = fight.kk_ship_pending(hero, TAG)
	if is_invoker and fight.invoker_step then
		local inv_state, inv_cp = fight.invoker_step(hero, ctx)
		if inv_state == "cast" then
			run.next_order = now() + math.max(0.05, (inv_cp or 0.05) + 0.03)
			run.last_move = nil
			return true
		end
	end
	if ui.items:Get() and hkl:find("legion_commander", 1, true) then
		fight.legion_items(hero, ctx, spell_user_enabled)
	end
	if is_arc and ui.items:Get() then
		fight.i3_ctx(ctx)
		fight.arc_warden_burst_items(hero, ctx)
	end
	if ui.items:Get() then
		for _, item in ipairs(fight.items_in_order(hero, allowed_item)) do
			local spec, iname = fight.item_spec(item)
			local role = spec and spec.role
			if spec and spec.meteor then
				local left = phase_left()
				ctx.meteor_block = on_the_move or run.in_airlock or run.minigame or shared.dc_spotlight_active
					or spot.active or run.guard_zone or opts.snap_volley or (left and left <= 4)
					or run.backstage_since ~= nil or now() < (shared.dodge_until or 0)
			end
			local early = spec and spec.meteor or is_arc and (role == "heal" or role == "blink")
				or (not is_arc and (role == "heal" or role == "blink" or role == "toggle" or role == "buff" or role == "self" or role == "disable"
					or iname == "item_veil_of_discord" or iname == "item_shivas_guard" or iname == "item_crellas_crozier"))
			local move_ok = role == "heal" or role == "buff" or role == "self"
				or iname == "item_shivas_guard" or iname == "item_veil_of_discord" or iname == "item_crellas_crozier"
				or iname == "item_phase_boots" or iname == "item_blade_mail"
			local aw_skip = (is_arc and fight.aw_item_managed(iname)) or (is_lc and fight.lc_item_managed(item, ctx))
			if role and early and not aw_skip and (role == "heal" or not ship) and (not on_the_move or move_ok) and fight.use_item(item, ctx) then
				log("item", iname)
				if spec.when == "necronomicon" then ext.book_order(iname) return true end
				if spec.meteor then
					run.next_order, run.swing, run.last_move = now() + 0.22, nil, nil
					return true
				end
				if (on_the_move or shared.dc_dodger_native_active) and move_ok then break end
				run.next_order = now() + 0.08
				return true
			end
		end
	end
	if is_bex and fight.bex_step then
		ctx.pressure = run.pressure and run.pressure.room == run.encounter and now() < (run.pressure.until_t or 0)
		ctx.exit_rush = opts.exit_rush or run.task == "backstage" or run.task == "to_exit"
		if ctx.spotlight and run._dodger and run._dodger.recentering then return false end
		local bex_state, bex_cp = fight.bex_step(hero, ctx)
		if bex_state == "cast" then
			ext.pt_on_cast(hero, bex_cp or 0)
			run.next_order = now() + math.max(0.10, (bex_cp or 0.2) + 0.08)
			run.last_move = nil
			return true
		end
	end
	if ui.model_casts and ui.model_casts:Get() then
		local mind = PILOT.model_mind(hero, units, now())
		if mind and mind.want then ctx.mind = {want = mind.want, held = mind, slot = mind.brain.slot, names = mind.brain.names, odds = mind.odds, own = mind.brain.key == "ursa", t = now()} end
	end
	if opts.tide and not fight.kk_ship_pending(hero, TAG) and ext.tide_swing(hero, opts.tide, now(), attack_point(hero), units) then return true end
	if not largo_in_song and not is_invoker and not is_bex then
	local hb_fired, hb_cp, hb_inst = fight.hero_brain_step(hero, ctx, PILOT.combat_spell_ok)
	if not hb_fired and run._is_axe and ctx.axe_gather and not opts.kiting and not run.swing
		and not ctx.dodge_pending and not ctx.exit_rush and not ctx.spotlight and not shared.dc_dodger_pending then
		local p = Entity.GetAbsOrigin(hero)
		local dest = Vector(ctx.axe_gather.x, ctx.axe_gather.y, p.z)
		if clear_line(p, dest) and plates.clear_line_wide(p, dest, 20) and move_to(dest, false) ~= false then
			run.next_order = now() + 0.12
			return true
		end
	end
	if ctx.charge_gate and not hb_fired then
		local g = ctx.charge_gate
		run.jl("j_charge", 10, g[1], string.format("d %.0f hits %d units %d hp %.2f", g[2] or 0, g[3] or 0, #units, ctx.hp))
	end
	if hb_fired then
		log("brain", hkl, fight.last_cast_nm or "-", "units", #units, opts.kiting and "(kite)" or "", ctx.aim_log or "")
		if ctx.mind then
			ctx.mind.held.wait = nil
			if ctx.mind.pick then
				run.model_cast = {t = now(), name = ctx.mind.pick}
				local tally = ctx.mind.held.tally
				if tally then tally.casts = tally.casts + 1 end
				log("model", "casts", ctx.mind.pick)
			end
		end
		local cnm = fight.last_cast_nm or ""
		if cnm:find("snapfire_mortimer_kisses", 1, true) then run.kisses_at = now() end
		if cnm:find("snapfire_lil_shredder", 1, true) then run.snap_shred_t = now() end

		ext.pt_on_cast(hero, hb_cp or 0)
		if hb_inst and (on_the_move or opts.kiting or opts.boss_uptime) then return false end
		run.next_order = now() + math.max(0.04, hb_cp + (is_arc and 0.03 or (on_the_move and 0.06 or 0.10)))
		run.last_move = nil
		run.mv = nil
		run.last_cast_t = now()
		return true
	end
	for _, ab in ipairs(ctx.mind and PILOT.model_first(hero, ctx, fight.combo_order(hero)) or fight.combo_order(hero)) do
		if ctx.snap_in_range then break end
		local anm = Ability.GetName(ab) or ""
		local lead = ab == ctx.lead
		if not lead and is_arc and anm:lower():find("arc_warden_", 1, true) then ab = nil end
		if ab and ctx.formation and fight.tactical_spells[(anm:gsub("_dc$", ""))] then ab = nil end
		if ab and PILOT.combat_spell_ok(ab) and (lead or not (fight.hb_owned and fight.hb_owned[anm])) and fight.cast_spell(ab, ctx) then
			if lead then
				run.model_cast = {t = now(), name = (anm:gsub("_dc$", ""))}
				ctx.mind.held.since = nil
				if ctx.mind.held.tally then ctx.mind.held.tally.casts = ctx.mind.held.tally.casts + 1 end
				log("model", "starts", anm)
			end
			if anm:find("snapfire_mortimer_kisses", 1, true) then run.kisses_at = now() end
			if anm:find("snapfire_lil_shredder", 1, true) then run.snap_shred_t = now() end
			local cp = fight.cast_delay(ab, 0)
			ext.pt_on_cast(hero, cp)
			local flags = Ability.GetBehavior(ab, false) or Ability.GetBehavior(ab, true) or 0
			local instant_nt = cp <= 0.03 and has_flag(flags, NO_TARGET) and not has_flag(flags, 128)
			log("cast", Ability.GetName(ab), "units", #units, opts.kiting and "(kite)" or "", "focus", run.j_focus_nm or "-")
			if instant_nt and (on_the_move or opts.kiting or opts.boss_uptime) then
				return false
			end
			run.next_order = now() + (on_the_move and math.max(0.05, cp + 0.06) or (cp + 0.12))
			run.last_move = nil
			run.mv = nil
			run.last_cast_t = now()
			return true
		end
	end
	end

	if ui.items:Get() then
		for _, item in ipairs(fight.items_in_order(hero, allowed_item)) do
			local spec, iname = fight.item_spec(item)
			local role = spec and spec.role
			local is_instant_aoe = role == "heal" or role == "buff" or role == "self"
				or iname == "item_shivas_guard" or iname == "item_blade_mail" or iname == "item_guardian_greaves"
				or iname == "item_veil_of_discord" or iname == "item_crellas_crozier"
			local aw_skip = (is_arc and fight.aw_item_managed(iname)) or (is_lc and fight.lc_item_managed(item, ctx))
			if role and not spec.meteor and not aw_skip and (role == "heal" or not ship) and (not on_the_move or is_instant_aoe) and fight.use_item(item, ctx) then
				log("item", iname)
				if spec.when == "necronomicon" then ext.book_order(iname) return true end
				if (on_the_move or shared.dc_dodger_native_active) and is_instant_aoe then break end
				run.next_order = now() + 0.08
				return true
			end
		end
	end
	if not largo_in_song and focus and not on_the_move and not no_attack then
		local last = run.last_move
		local idle = not NPC.IsAttacking(hero) and not NPC.IsRunning(hero)
		if not (last and last.attack_target == focus.npc and last.until_t and (now() < last.until_t or not idle)) then
			local issued, _, redirected = order(ORDER.DOTA_UNIT_ORDER_ATTACK_TARGET, focus.npc)
			if issued ~= true or redirected then return true end
			run.last_move = {attack_target = focus.npc, pos = Entity.GetAbsOrigin(focus.npc), until_t = now() + 3}
		end
		return true
	end
	return false
end

function ext.swing_order(hero, npc, t, point, units)
	if fight.largo_active(hero) or fight.kk_ship_pending(hero, TAG) then return false end
	local pending = shared.dc_dodger_pending
	if pending and (type(pending) ~= "table" or (pending.free_window or 0) < face_time(hero, npc) + point + 0.05) then return false end
	if units and run.cleave and not pending and t >= (shared.dodge_until or 0)
		and fight.cast_tide(hero, npc, units, TAG, spell_user_enabled, point, false) then
		if run.jl then run.jl("j_tide", 0.3, NPC.GetUnitName(npc) or "?", run.task or "") end
		ext.swing_set(hero, npc, t, point)
		return true, nil, false
	end
	local issued, at, redirected, reason = order(ORDER.DOTA_UNIT_ORDER_ATTACK_TARGET, npc)
	if reason == "blocked" and units then
		local pos = Entity.GetAbsOrigin(hero)
		local reach = math.max(1, (NPC.GetAttackRange(hero) or 150) + (NPC.GetAttackRangeBonus(hero) or 0) - 8)
		local alt
		for _, u in ipairs(units) do
			if u.npc and u.npc ~= npc and u.visible ~= false and not u.decoy then
				local d = fight.dist(pos.x, pos.y, u.x, u.y)
				if d <= reach and clear_line(pos, Vector(u.x, u.y, pos.z)) then alt, reach = u.npc, d end
			end
		end
		if alt then
			npc = alt
			issued, at, redirected = order(ORDER.DOTA_UNIT_ORDER_ATTACK_TARGET, npc)
		end
	end
	if issued == "kept" then return true, at, false end
	if issued == true and not redirected then ext.swing_set(hero, npc, t, point) else run.swing = nil end
	return issued, at, redirected
end

function ext.swing_set(hero, npc, t, point)
	local guarded = NPC.GetUnitName(npc) == "npc_dota_lich_ice_spire" or NPC.IsBoss(npc)
	local ack = t + face_time(hero, npc) + (guarded and math.min(0.34, point + 0.07) or 0.18)
	run.swing = {target = npc, t = t, in_range = true, ack = ack, release = ack + point}
	run.last_shot, run.last_move = t, nil
	ext.swing_note(hero, npc, t)
	if run.snap_physical then run.snap_target = npc end
end

function ext.attack_clock(hero, t, hx, hy, range, spa)
	local anim, swing = run.anim, run.swing
	local swinging = anim and t < anim.t + anim.point + 0.03
	if not swinging and type(ZHelpers) == "table" and type(ZHelpers.get_attack_phase_left_time) == "function" then
		local ok, left = pcall(ZHelpers.get_attack_phase_left_time, hero)
		swinging = ok and type(left) == "number" and left > 0 and left < 1.5
	end
	if swing then
		local st = swing.target
		if (not anim or anim.t < swing.t) and t < swing.release and (t < (swing.ack or swing.release - attack_point(hero)) or NPC.IsAttacking(hero))
			and st and Entity.IsEntity(st) and Entity.IsAlive(st) and not Entity.IsDormant(st) then
			local p = Entity.GetAbsOrigin(st)
			if p and fight.dist(hx, hy, p.x, p.y) <= range + (NPC.GetHullRadius(st) or 24) + 95 then return true, false end
		end
		run.swing = nil
	end
	return swinging, not anim or t >= anim.t + spa - 0.05
end

function ext.swing_note(hero, npc, t)
	fight.spear_order(hero, npc, t, attack_interval(hero))
end

function ext.tide_swing(hero, npc, t, point, units)
	if fight.largo_active(hero) or fight.kk_ship_pending(hero, TAG) then return false end
	local pending = shared.dc_dodger_pending
	if pending and (type(pending) ~= "table" or (pending.free_window or 0) < face_time(hero, npc) + point + 0.05) then return false end
	if not (run.cleave and not pending and t >= (shared.dodge_until or 0)
		and fight.cast_tide(hero, npc, units, TAG, spell_user_enabled, point, true)) then return false end
	if run.jl then run.jl("j_tide", 0.3, NPC.GetUnitName(npc) or "?", "early") end
	ext.swing_set(hero, npc, t, point)
	return true
end

function ext.book_order(name)
	local hero = Heroes.GetLocal()
	local t = now()
	run.book_order = {name = name, at = t}
	if hero and not run.book_watch then
		run.book_watch = {before = fight.book_units(hero), at = t, name = name}
	end
end

function ext.book_probe(hero, t)
	local watch = run.book_watch
	if not watch then return end
	local age = t - watch.at
	if age < 0 or age > 2 or not Entity.IsAlive(hero) then run.book_watch = nil return end
	if age < 0.55 then return end
	local _, count = fight.book_units(hero, watch.before)
	if count == 0 and age < 1 then return end
	log("book units observed", watch.name, count)
	run.book_watch = nil
end

function ext.book_pending(hero, t)
	local job = run.book_order
	if not job then return false end
	local age = t - job.at
	local item = NPC.GetItem(hero, job.name, false)
	if age < 0 or not item then run.book_order = nil return false end
	if (Ability.GetCooldown(item) or 0) > 0 then
		run.book_order = nil
		return false
	end
	if age >= 0.45 then run.book_order = nil end
	return age < 0.16
end

function fight.defensive_pass(hero, ctx)
	if ui.items:Get() then
		for _, item in ipairs(fight.items_in_order(hero, allowed_item)) do
			local spec, iname = fight.item_spec(item)
			local role = spec and spec.role
			if (role == "heal" or role == "buff") and fight.use_item(item, ctx) then
				log("item", iname, "while dodging")
				return true
			end
		end
	end

	for _, ab in ipairs(fight.hero_spells(hero)) do
		if not spell_user_enabled(ab) then goto continue end
		local flags = Ability.GetBehavior(ab, false) or Ability.GetBehavior(ab, true) or 0
		if has_flag(flags, 128) then goto continue end
		local info = fight.spell_info(ab)
		local cp = Ability.GetCastPoint(ab, false) or Ability.GetCastPoint(ab, true) or 0
		local no_turn = has_flag(flags, NO_TARGET) and (has_flag(flags, IMMEDIATE) or cp <= 0.05)
		local self_quick = info and (info.kind == "save" or info.kind == "self") and cp <= 0.22
		if info and ((no_turn and (info.kind == "around" or info.kind == "buff" or info.kind == "toggle")) or self_quick) then
			if fight.cast_spell(ab, ctx) then
				log("cast", Ability.GetName(ab), "while dodging")
				return true
			end
		end
		::continue::
	end
	return false
end

function PILOT.cog_hit(hero, t)
	if not ui.fight:Get() or not (run.encounter or ""):find("cogliacci", 1, true) or t < (run.cog_hit_next or 0) then return false end
	if not Entity.IsAlive(hero) or hero_restricted(hero) or fight.busy(hero) or NPC.IsAttacking(hero) or NPC.IsRunning(hero) then return false end
	if type(DODGER_SLEEPS) == "table" and (tonumber(DODGER_SLEEPS.ALL) or 0) > t then return false end
	local pos = Entity.GetAbsOrigin(hero)
	if not pos or (shared.danger_at and (shared.danger_at(pos.x, pos.y) or 0) > 0) then return false end
	local ar = (NPC.GetAttackRange(hero) or 150) + (NPC.GetHullRadius(hero) or 24)
	local foes = fight.enemies(hero, pos, 3400)
	local hp = hp_frac(hero)
	if hp < 0.5 or PILOT.clown_swarm(foes, pos.x, pos.y, hp) then return false end
	local clown, cd, boss = nil, math.huge, nil
	for _, u in ipairs(foes) do
		local nm = u.name or ""
		local d = fight.dist(pos.x, pos.y, u.x, u.y)
		if nm:find("box_clown", 1, true) then
			if u.visible ~= false and d <= ar + (u.hull or 24) and d < cd then clown, cd = u, d end
		elseif not boss and u.big and nm:find("cogliacci", 1, true) and spot.is_boss_unit(nm, u.npc) then
			boss = u
		end
	end
	if boss and Entities.Contains(boss.npc) then
		for i = 0, 15 do
			local ab = NPC.GetAbilityByIndex(boss.npc, i)
			if ab and Entities.Contains(ab) and Ability.IsInAbilityPhase(ab) then
				local an = Ability.GetName(ab) or ""
				if an:find("wheel", 1, true) or an:find("spotlight", 1, true) or an:find("bounce", 1, true)
					or an:find("whip", 1, true) or an:find("unicycle", 1, true) then return false end
			end
		end
	end
	local tgt = clown
	if not tgt and boss and boss.visible ~= false and Entities.Contains(boss.npc) and fight.hittable(boss.npc)
		and not NPC.HasModifier(boss.npc, "modifier_dark_carnival_cogliacci_unicycle_move") and not NPC.IsRunning(boss.npc)
		and fight.dist(pos.x, pos.y, boss.x, boss.y) <= ar + (boss.hull or 24) then
		tgt = boss
	end
	if not tgt or not Entities.Contains(tgt.npc) or fight.largo_active(hero) then return false end
	local issued, _, redirected = order(ORDER.DOTA_UNIT_ORDER_ATTACK_TARGET, tgt.npc)
	if issued ~= true or redirected then return issued ~= false end
	run.cog_hit_next = t + attack_interval(hero)
	ext.last_cmd, ext.sent_pending = nil, false
	if t >= (run.cog_hit_log or 0) or t < (run.cog_hit_log or 0) - 2 then
		run.cog_hit_log = t + 2
		log("cog hit-in-place", tgt.name or "")
	end
	return true
end

local function dodge_cast(hero)
	if not Entity.IsAlive(hero) then return end
	if fight.bex_shrieking(hero, shared.dc_spotlight_active) and fight.bex_check_shriek_stop(hero, fight.enemies(hero, Entity.GetAbsOrigin(hero), 1190 + (NPC.GetCastRangeBonus(hero) or 0)), TAG, ext.enabled(), shared.danger_at) then
		return
	end
	if NPC.IsChannellingAbility(hero) or fight.cm_field_active(hero) then
		local pos_c = Entity.GetAbsOrigin(hero)
		if fight.kotl_check_release and fight.kotl_check_release(hero, fight.enemies(hero, pos_c, 500), TAG, ext.enabled(), shared.danger_at) then
			return
		end
		if fight.check_channel_stop(hero, TAG, ext.enabled(), shared.danger_at, spell_user_enabled) then return end
	end
	if fight.busy(hero) then return end
	if run.finale_commit_until and now() < run.finale_commit_until then return end
	local _, rpos_dc, rdist_dc = plates.find_roshan(hero)
	if rpos_dc and rdist_dc < 1200 then return end
	local pos = Entity.GetAbsOrigin(hero)
	if fight.recall_chakram(hero, TAG, ext.enabled(), true) then return end
	local units = fight.enemies(hero, pos, 1200)
	if #units == 0 then return end
	size_up(units, hero)
	local hx, hy = pos.x, pos.y
	local plan_entry = HERO_PLAN[hero_key(hero)]
	local is_caster = not (plan_entry and plan_entry.attacker)
	local focus, valid = fight.pick_focus(hero, units, hx, hy)
	local ctx = fight.context(hero, valid, focus, TAG, ext.enabled(), units)
	ctx.diff = STATS.read_difficulty()
	ctx.caster = is_caster
	ctx.kiting = true
	ctx.strict_unit_range = true
	ctx.dodge_only = true
	spot.boss_context(ctx)
	if hero_key(hero):lower():find("axe", 1, true) then
		ctx.max_cast_point = 0.03
		if fight.axe_spin(hero, ctx, spell_user_enabled, true) then return end
	end
	if hero_key(hero):gsub("_dc$", "") == "dark_seer" then
		ctx.max_cast_point = 0.03
		if fight.hero_brain_step(hero, ctx, spell_user_enabled) then return end
	end

	if hero_key(hero):lower():find("largo", 1, true) ~= nil and fight.largo_step and not fight.largo_between_rounds(run) then
		ctx.allow_spell, ctx.max_cast_point = spell_user_enabled, 0.03
		local ls = fight.largo_step(hero, ctx)
		if ls == "song" then return end
	end
	if hero_key(hero):lower():find("invoker", 1, true) ~= nil and fight.invoker_step then
		local inv_s = fight.invoker_step(hero, ctx)
		if inv_s then return end
	end

	fight.defensive_pass(hero, ctx)
end

function sustain(hero)
	local hkl = hero_key(hero):lower()
	if hkl:find("largo", 1, true) ~= nil then
		if ui.fight:Get() and not fight.largo_between_rounds(run) and not run.dialog and (not run.minigame or run.encounter == "bonus_player_battle")
			and not fight.busy(hero) and not NPC.IsStunned(hero)
			and not fight.largo_active(hero) and fight.largo_idle(hero, TAG, ext.enabled(), true, spell_user_enabled) then
			run.next_order = now() + 0.08
			return true
		end
	elseif hkl:find("arc_warden", 1, true) and ui.fight:Get() and not (run.dialog or run.in_airlock or run.minigame
		or shared.dc_dodger_pending or shared.dc_spotlight_active or spot.active) and now() >= (shared.dodge_until or 0)
		and not fight.busy(hero) and not hero_restricted(hero) then
		local actx = fight.context(hero, {}, nil, TAG, false)
		actx.danger_fn = shared.danger_at
		local ok, cp = fight.aw_heal(hero, actx, PILOT.combat_spell_ok)
		if ok then run.next_order = now() + (cp or 0) + 0.10 return true end
	elseif hkl:find("invoker", 1, true) ~= nil and fight.invoker_auto_orbs then

		fight.invoker_auto_orbs(hero, TAG, ext.enabled())
	end
	local t_sup = now()
	local sup_next = run.support_next or 0
	local in_combat_tick = not run.in_airlock and Entity.IsAlive(hero)
		and (spot.boss ~= nil or wants("DefeatBoss") or #fight.enemies(hero, Entity.GetAbsOrigin(hero), 1200) > 0)
	if fight.support_idle and not in_combat_tick and (t_sup >= sup_next or sup_next - t_sup > 0.3) and ui.fight:Get() and not ext.safe_no_dodge(t_sup)
		and run.task ~= "to_exit" and run.task ~= "backstage" and not backstage_open() and t_sup >= (shared.dodge_until or 0)
		and not hero_restricted(hero) and not fight.busy(hero) then
		run.support_next = t_sup + 0.22
		local sctx = fight.context(hero, {}, nil, TAG, ext.enabled())
		sctx.diff = STATS.read_difficulty()
		sctx.allow_spell, sctx.allow_item = spell_user_enabled, PILOT.brain_item_ok
		sctx.dodge_pending = shared.dc_dodger_pending and true or false
		local ok_sup, cp_sup = fight.support_idle(hero, sctx, spell_user_enabled)
		if ok_sup then
			log("brain", "support_idle", fight.last_cast_nm or "")
			ext.pt_on_cast(hero, cp_sup or 0)
			run.next_order = t_sup + (cp_sup or 0.2) + 0.1
			return true
		end
	end
	if not ui.items:Get() then return false end
	local ctx = fight.context(hero, {}, nil, TAG, ext.enabled())
	for _, item in ipairs(fight.items_in_order(hero, allowed_item)) do
		local spec, iname = fight.item_spec(item)
		if spec and spec.role == "heal" and fight.use_item(item, ctx) then
			log("sustain", iname)
			run.next_order = now() + 0.15
			return true
		end
	end
	return false
end

local OPT = "npc_dota_dark_carnival_"

