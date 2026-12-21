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
		and not sready.has_ready_mod(hero)
		and not NPC.HasModifier(hero, "modifier_dark_carnival_mystery_box_in_box")
		and not __hero_channel_like(hero)
		and not (run.task == "sideshow" and tostring(run.detail):sub(1, 7) == "mystery")
		and not enc_now:find("tight_rope", 1, true) and not enc_now:find("rope", 1, true)
		and run.task ~= "hold" and run.task ~= "spotlight_in" and run.task ~= "dodge_manual" and run.task ~= "dodge_ext" then
		local hpos = Entity.GetAbsOrigin(hero)
		local moving = NPC.IsRunning(hero) or fight.busy(hero) or ext.busy_at_rest(hero, t)
			or ((run.task == "fight" or run.task == "optional" or run.task == "kite" or run.task == "evade" or run.task == "breakout" or run.task == "retreat") and ((run.anim and t >= run.anim.t and t - run.anim.t < 1) or NPC.IsAttacking(hero)))
		local wd = run.wd
		if moving or not wd or (hpos - wd.pos):Length2D() > 55 then
			run.wd = {pos = hpos, since = t, nudged = 0}
		elseif t - wd.since > 6.5 and t - (wd.last_reset or 0) > 6.0 then
			wd.last_reset = t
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
	local bodies, best_a, nearest = {}, nil, nil
	for _, u in ipairs(fight.enemies(hero, p, 1550)) do
		if u.npc and u.visible ~= false and not (u.attack_only or u.decoy) and (u.hp or 1) > 0 then
			local dx, dy = u.x - p.x + (u.vx or 0) * 0.32, u.y - p.y + (u.vy or 0) * 0.32
			local d2 = dx * dx + dy * dy
			if d2 < 1550 * 1550 then
				local w = (u.big or u.hero) and 4 or (u.elite and 2.2 or 1)
				bodies[#bodies + 1] = {dx = dx, dy = dy, w = w}
				if not nearest or d2 / w < nearest then nearest, best_a = d2 / w, math.atan(dy, dx) end
				if #bodies >= 36 then break end
			end
		end
	end
	if not best_a then return false end
	local len, rad, hp, last = 410, 745, hp_frac(hero), cyc.last
	local frac = math.min(1, 750 * 0.52 / len)
	local cands = {}
	for i = 0, 15 do
		local ang = best_a + math.pi * i / 8
		local ux, uy = math.cos(ang), math.sin(ang)
		local nx, ny = ux * len * frac, uy * len * frac
		local score, hits, body = 0, 0, 0
		for _, b in ipairs(bodies) do
			local d2 = (b.dx - nx) ^ 2 + (b.dy - ny) ^ 2
			if d2 < rad * rad then
				hits = hits + 1
				score = score + b.w * (1.15 - math.abs(d2 - 425 * 425) / (rad * rad) * 0.36)
			end
			local along = b.dx * ux + b.dy * uy
			if along >= 70 and along <= len + 85 and math.abs(b.dx * uy - b.dy * ux) < 100 and b.w < 3 then
				score = score + (hp >= 0.65 and 1.24 or -0.75)
			end
			if (b.dx - ux * len) ^ 2 + (b.dy - uy * len) ^ 2 < 175 * 175 then body = body + b.w end
		end
		if hits > 0 then
			score = score - body * (hp >= 0.65 and 0.30 or 1.05)
			if last and t - last.t < 0.7 then score = score + 0.78 * (last.ux * ux + last.uy * uy) end
			cands[#cands + 1] = {x = p.x + ux * len, y = p.y + uy * len, ux = ux, uy = uy, score = score, hits = hits, t = t}
		end
	end
	table.sort(cands, function(a, b) return a.score > b.score end)
	local pick
	for _, c in ipairs(cands) do
		local dest = Vector(c.x, c.y, p.z)
		local ok = GridNav.IsTraversable(dest) and clear_line(p, dest)
		if ok and shared.danger_at then
			for k = 1, 3 do
				if (shared.danger_at(p.x + (c.x - p.x) * k / 3, p.y + (c.y - p.y) * k / 3) or 0) > 0 then ok = false break end
			end
		end
		if ok then pick = c break end
	end
	if not pick then return false end
	if not riding then
		if not ui.items:Get() or (Enum.ModifierState.MODIFIER_STATE_MUTED and NPC.HasState(hero, Enum.ModifierState.MODIFIER_STATE_MUTED)) then return false end
		local an = "item_dark_carnival_souvenir_activator"
		local it = NPC.GetItemByIndex(hero, 16)
		if not it or Ability.GetName(it) ~= an then it = NPC.GetItem(hero, an, false) end
		if not it or Ability.GetName(it) ~= an or not Ability.IsCastable(it, NPC.GetMana(hero)) then return false end
		local mod = NPC.GetModifier and NPC.GetModifier(hero, "modifier_item_dark_carnival_relic_unicycle")
		local relic = mod and Modifier.GetAbility and Modifier.GetAbility(mod)
		if relic and Entity.IsAbility(relic) and (Ability.GetCooldown(relic) or 0) > 0 then return false end
		if Ability.CastNoTarget(it, false, ext.enabled(), true, TAG) == false then return false end
		cyc.auto, cyc.next, cyc.mount = true, t + 0.055, t
		run.next_order, run.last_move = t + 0.1, nil
		set_task("fight", "unicycle")
		log("cm_cycle mount")
		return true
	end
	if last and t - last.t < 0.30 and last.ux * pick.ux + last.uy * pick.uy > 0.95 then return false end
	if order(ORDER.DOTA_UNIT_ORDER_MOVE_TO_POSITION, nil, Vector(pick.x, pick.y, p.z)) then
		cyc.last = pick
		run.last_move = nil
		set_task("fight", "unicycle")
		run.jl("j_cm_cycle", 0.65, "hits", pick.hits)
		return true
	end
	return false
end

