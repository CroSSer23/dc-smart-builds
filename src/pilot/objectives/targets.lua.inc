local function alive_named(name)
	local out = {}
	for _, npc in ipairs(fight.world()) do
		if Entities.Contains(npc) and Entity.IsAlive(npc) and not Entity.IsDormant(npc) and NPC.GetUnitName(npc) == name then out[#out + 1] = npc end
	end
	return out
end

local function closest(hero, list, skip)
	local pos = Entity.GetAbsOrigin(hero)
	local best, pick = math.huge, nil
	for _, npc in ipairs(list) do
		if not (skip and skip(npc)) then
			local d = (Entity.GetAbsOrigin(npc) - pos):Length2D()
			if d < best then best, pick = d, npc end
		end
	end
	return pick, best
end

local function held(npc, radius, me, need)
	me = me or Heroes.GetLocal()
	if not me then return false end
	need = need or 1
	local allies = Heroes.InRadius(Entity.GetAbsOrigin(npc), radius, Entity.GetTeamNum(me), Enum.TeamType.TEAM_FRIEND, true, true) or {}
	for _, a in ipairs(allies) do
		if a ~= me and Entity.IsAlive(a) and not NPC.IsIllusion(a) then
			need = need - 1
			if need == 0 then return true end
		end
	end
	return false
end

local function attack(npc)
	local last, t, hero = run.last_move, now(), Heroes.GetLocal()
	if last and last.issued_attack and last.attack_target == npc and t >= last.sent_t and t < last.until_t
		and (NPC.IsRunning(hero) or NPC.IsAttacking(hero) or t < last.sent_t + 0.18) then return true end
	local issued, _, redirected = order(ORDER.DOTA_UNIT_ORDER_ATTACK_TARGET, npc)
	if issued ~= true or redirected or not Entities.Contains(npc) then return false end
	run.last_move = {issued_attack = true, attack_target = npc, pos = Entity.GetAbsOrigin(npc), sent_t = t, until_t = t + 1}
	return true
end

local function objective_walk(hero, obj_pt, close_enough, opts)
	local pos = Entity.GetAbsOrigin(hero)
	local d = (obj_pt - pos):Length2D()
	local hp = hp_frac(hero)
	if opts and opts.circle_hold then
		local hold_r = opts.hold_r or close_enough or 165
		local center_r = opts.center_r or math.min(85, hold_r * 0.55)
		local units = ui.fight:Get() and fight.enemies(hero, pos, 1100) or {}
		if d > hold_r then
			if #units > 0 then
				if hp < 0.34 then
					combat_step(hero, units, waypoint(pos, obj_pt), 2.2, nil, obj_pt)
					return
				end
				if fight_step(hero, units, true, true, {kiting = true, max_cp = 0.22}) then return end
				if stalled(pos, obj_pt, 1.8) and not NPC.IsStunned(hero) then
					local blk = fight.nearest(pos.x, pos.y, units)
					if blk and fight.dist(pos.x, pos.y, blk.x, blk.y) < 240 then
						order(ORDER.DOTA_UNIT_ORDER_ATTACK_TARGET, blk.npc)
						return
					end
				end
			end
			if d <= 165 then move_to(obj_pt, false) else walk_to(obj_pt, false) end
			return
		end
		if #units > 0 and hp < 0.25 then
			combat_step(hero, units, obj_pt, 1.6)
			return
		end
		if d > hold_r - 22 and not opts.exact_pad then
			if #units > 0 and fight_step(hero, units, true, true, {kiting = true, max_cp = 0.20}) then return end
			move_to(obj_pt, false)
			return
		end
		if #units > 0 then
			if fight_step(hero, units, false, true, {kiting = false}) then return end
			local ar = math.max(150, NPC.GetAttackRange(hero) or 150)
			local best_u, best_sc = nil, math.huge
			for _, u in ipairs(units) do
				if u.visible ~= false then
					local ud = fight.dist(pos.x, pos.y, u.x, u.y)
					local cd = fight.dist(obj_pt.x, obj_pt.y, u.x, u.y)
					local reach = ar + (u.hull or 24)
					if ud <= reach + 35 then
						local sc = ud - (cd <= hold_r and 200 or 0)
						if sc < best_sc then best_u, best_sc = u, sc end
					elseif not opts.exact_pad and cd <= hold_r + reach - 20 then
						local sc = ud + 180
						if sc < best_sc then best_u, best_sc = u, sc end
					end
				end
			end
			if best_u then
				local ud = fight.dist(pos.x, pos.y, best_u.x, best_u.y)
				local reach = ar + (best_u.hull or 24)
				if ud <= reach + 35 then
					attack(best_u.npc)
					return
				end
				local rx, ry = best_u.x - obj_pt.x, best_u.y - obj_pt.y
				local rlen = math.max(1, math.sqrt(rx * rx + ry * ry))
				local max_off = math.max(24, hold_r - 28)
				local clamp_d = math.min(max_off, math.max(0, rlen - math.max(90, ar - 35)))
				local dest = Vector(obj_pt.x + rx / rlen * clamp_d, obj_pt.y + ry / rlen * clamp_d, pos.z)
				if GridNav.IsTraversable(dest) and (dest - pos):Length2D() > 35 then
					move_to(dest, false)
					return
				end
			end
		end
		if d > center_r then
			move_to(obj_pt, false)
		end
		return
	end

	if ui.fight:Get() then
		local scan_r = (opts and opts.fight_r) or 900
		local units = fight.enemies(hero, pos, scan_r)
		if #units > 0 then
			local min_sm_hp = (opts and opts.min_smooth_hp) or 0.42
			if opts and opts.smooth_walk and d > close_enough and hp >= min_sm_hp and not (run.flee_lock and now() < run.flee_lock.t)
				and crowd_weight(hero, units, 540) <= engage_limit(hero, hp) * 0.95 then
				if fight_step(hero, units, true, true, {kiting = true, max_cp = (opts and opts.max_cp) or 0.18}) then return end
				local blk = fight.nearest(pos.x, pos.y, units)
				if blk and fight.dist(pos.x, pos.y, blk.x, blk.y) < 175 and stalled(pos, obj_pt, 1.5) then
					order(ORDER.DOTA_UNIT_ORDER_ATTACK_TARGET, blk.npc)
					return
				end
				walk_to(obj_pt, false)
				return
			end
			if d > close_enough then
				combat_step(hero, units, waypoint(pos, obj_pt), (opts and opts.pull) or 1.6, nil, obj_pt)
			else
				combat_step(hero, units, nil, 1.8, obj_pt)
			end
			return
		end
	end
	if d > close_enough then
		if d <= 145 then move_to(obj_pt, false) else walk_to(obj_pt, false) end
	end
end

local function first_modifier(npc)
	local m = NPC.GetModifierByIndex(npc, 0)
	return m and Modifier.GetName(m) or ""
end

local function outpost_done(npc)
	if run.outposts_cleared then return true end
	if run.objectives then
		for k, v in pairs(run.objectives) do
			if v == true and type(k) == "string" and k:lower():find("outpost", 1, true) then
				run.obj_done = run.obj_done or {}
				run.obj_done[npc] = true
				return true
			end
		end
	end
	if NPC.HasModifier(npc, "modifier_dark_carnival_channel_outpost_complete")
		or NPC.HasModifier(npc, "modifier_dark_carnival_teleport_then_delete") then
		run.obj_done = run.obj_done or {}
		run.obj_done[npc] = true
		return true
	end
	if run.obj_done and run.obj_done[npc] then return true end
	local st_e = Enum.ModifierState
	if (st_e and st_e.MODIFIER_STATE_UNSELECTABLE and NPC.HasState(npc, st_e.MODIFIER_STATE_UNSELECTABLE))
		or (st_e and st_e.MODIFIER_STATE_OUT_OF_GAME and NPC.HasState(npc, st_e.MODIFIER_STATE_OUT_OF_GAME)) then
		run.obj_done = run.obj_done or {}
		run.obj_done[npc] = true
		return true
	end
	for _, m in ipairs(NPC.GetModifiers(npc) or {}) do
		local mn = (Modifier.GetName(m) or ""):lower()
		if mn:find("complete", 1, true) or mn:find("captured", 1, true) or mn:find("finished", 1, true)
			or mn:find("claimed", 1, true) or mn:find("disabled", 1, true) then
			run.obj_done = run.obj_done or {}
			run.obj_done[npc] = true
			return true
		end
	end
	return false
end

local function carrying_crystal(hero)
	return hero ~= nil and NPC.HasModifier(hero, "modifier_dark_carnival_retrieval_carrier")
end

function ext.hold_ground(hero)
	return run.pack_stand == now() or run.guard_zone or run.minigame or run.survive_boss or run.dialog or run.interaction or run.in_airlock or fight.brawl
		or wants("StandOnPressurePlate") or carrying_crystal(hero) or false
end

local function crystal_vip(hero)
	local vip = closest(hero, alive_named(OPT .. "escort_vip"))
		or closest(hero, alive_named(OPT .. "retrieval_vip"))
		or closest(hero, alive_named(OPT .. "defend_vip"))
	if vip then return vip end
	local hpos = Entity.GetAbsOrigin(hero)
	local best, best_d = nil, math.huge
	for _, npc in ipairs(fight.world()) do
		if Entities.Contains(npc) and Entity.IsAlive(npc) and not Entity.IsDormant(npc) and not NPC.IsHero(npc) then
			local nm = (NPC.GetUnitName(npc) or ""):lower()
			if nm:find("dark_carnival", 1, true) and (nm:find("retrieval_vip", 1, true) or nm:find("escort_vip", 1, true) or nm:find("defend_vip", 1, true)) then
				local d = (Entity.GetAbsOrigin(npc) - hpos):Length2D()
				if d < best_d then best, best_d = npc, d end
			end
		end
	end
	return best
end

function spot.escort_active(hero)
	if not hero then return nil end
	if run.objectives then
		for k, v in pairs(run.objectives) do
			if v == true and type(k) == "string" and k:lower():find("escort", 1, true) then
				return nil
			end
		end
	end
	local vip = closest(hero, alive_named(OPT .. "escort_vip"), function(npc)
		return NPC.HasModifier(npc, "modifier_dark_carnival_teleport_then_delete")
			or NPC.HasModifier(npc, "modifier_dark_carnival_retrieval_vip")
	end)
	if not vip then return nil end
	local pos = Entity.GetAbsOrigin(hero)
	local vpos = Entity.GetAbsOrigin(vip)
	local d = (vpos - pos):Length2D()
	local t_now = now()
	local linked = (run.escort_vip == vip) and ((t_now - (run.escort_since or 0)) < 90) and d <= 1200
	if not linked then
		if d > 620 then return nil end
		local has_follow = false
		for mi = 0, 12 do
			local m = NPC.GetModifierByIndex(vip, mi)
			if not m then break end
			local mn = (Modifier.GetName(m) or ""):lower()
			if mn:find("follow", 1, true) or mn:find("lead", 1, true) or mn:find("tether", 1, true) or mn:find("escort_active", 1, true) then
				has_follow = true
				break
			end
		end
		if not (has_follow or NPC.IsRunning(vip) or NPC.IsAttacking(vip)) then return nil end
		for _, u in ipairs(Heroes.InRadius(vpos, 260, Entity.GetTeamNum(hero), Enum.TeamType.TEAM_FRIEND, true, true) or {}) do
			if u ~= hero and Entity.IsAlive(u) and not NPC.IsIllusion(u) and (Entity.GetAbsOrigin(u) - vpos):Length2D() + 60 < d then
				return nil
			end
		end
	end
	local rock_pos, rock_d = nil, math.huge
	if run.escort_rocks then
		for _, rec in pairs(run.escort_rocks) do
			local ent = rec.npc
			if ent and Entity.IsEntity(ent) and Entity.IsAlive(ent)
				and not NPC.HasModifier(ent, "modifier_dark_carnival_teleport_then_delete") then
				local rp = Entity.IsDormant(ent) and rec.pos or Entity.GetAbsOrigin(ent)
				if rp then
					local rd = (rp - vpos):Length2D()
					if rd < rock_d then rock_pos, rock_d = rp, rd end
				end
			end
		end
	end
	if not rock_pos then
		for _, npc in ipairs(fight.world()) do
			if npc ~= vip and Entity.IsAlive(npc) and not Entity.IsDormant(npc)
				and not NPC.HasModifier(npc, "modifier_dark_carnival_teleport_then_delete") then
				local nm = (NPC.GetUnitName(npc) or ""):lower()
				if nm == (OPT .. "escort_crystal") or nm == (OPT .. "retrieval_object")
					or (nm:find("dark_carnival", 1, true) and (
						(nm:find("escort", 1, true) and not nm:find("vip", 1, true))
						or nm:find("crystal", 1, true) or nm:find("escort_gem", 1, true)
						or nm:find("gem_node", 1, true) or nm:find("mineral", 1, true) or nm:find("ore_node", 1, true)
					)) then
					local rp = Entity.GetAbsOrigin(npc)
					local rd = (rp - vpos):Length2D()
					if rd < rock_d then rock_pos, rock_d = rp, rd end
				end
			end
		end
	end
	return vip, vpos, rock_pos, rock_d
end

function ext.crystal_route(pos, crystal, vip, exit, left, speed, hp, units, limit, reserve)
	local target = crystal or vip
	if not target then return false, "no destination" end
	local distance = (target - pos):Length2D()
	local route = distance
	if crystal and vip then route = route + (vip - crystal):Length2D() end
	if exit then route = route + (exit - (vip or target)):Length2D() end
	local slack = (crystal and (5 + (reserve or 0)) or 2.5) + (hp < 0.5 and 3 or 0)
	if left and left < 1.32 * route / math.max(200, speed or 300) + slack then return false, "clock" end
	if not crystal and distance < 195 and hp >= 0.26 then return true end
	local dx = (target.x - pos.x) / math.max(1, distance)
	local dy = (target.y - pos.y) / math.max(1, distance)
	local path, close = 0, 0
	for _, u in ipairs(units) do
		if u.visible ~= false and not (u.decoy or u.prio_destroy or u.caster_boss) then
			local x, y = u.x - pos.x, u.y - pos.y
			local weight = math.max(u.big and 2 or 0.62, u.weight or 1)
			if x * x + y * y < 225625 then close = close + weight end
			x, y = x + (u.vx or 0) * 0.45, y + (u.vy or 0) * 0.45
			local fwd = x * dx + y * dy
			if fwd > 0 and fwd < math.min(940, distance + 150) and math.abs(x * dy - y * dx) < 235 then
				path = path + weight
			end
		end
	end
	if close > limit * (hp < 0.62 and 1.18 or 1.68) then return false, "crowd" end
	if path > limit * (hp < 0.62 and 0.93 or 1.37) then return false, "blocked" end
	return true
end

function ext.crystal_budget(hero, t, left, speed)
	local p = run.crystal_budget
	if not p or p.hero ~= hero or p.room ~= run.encounter or (p.t and t < p.t) or (left and p.left and left > p.left + 4) then
		p = {hero = hero, room = run.encounter, oyo = fight.has_relic(hero, "oyo_malt_draught")}
		run.crystal_budget = p
	end
	local s = math.max(200, speed or 300)
	if p.oyo and p.last and p.last ~= s then
		local ratio = math.max(p.last, s) / math.min(p.last, s)
		if ratio >= 1.23 and ratio <= 1.49 and t - p.t <= 4 then
			p.average, p.until_t = (s + p.last) * 0.5, t + 4
		end
	end
	p.t, p.left, p.last = t, left, s
	if p.average and t <= p.until_t and s >= p.average * 0.78 then s = p.average end
	if p.cap then s = math.min(s, p.cap) end
	return s, p.cap and 3.5 or 0
end

local function crystal_wait(t, carrying)
	local p = run.crystal_wait
	return p and p.room == run.encounter and t >= p.at and t < p.until_t and not (carrying and p.pickup)
end

function ext.pause_crystal(t, why, speed)
	local b = speed and run.crystal_budget
	if not crystal_wait(t, not speed) then
		run.crystal_wait = {at = t, until_t = t + 2.25, room = run.encounter, pickup = speed ~= nil}
		if not (b and b.cap and why == "clock") then log("crystal: pause", why) end
		if b and why == "clock" then b.cap = b.cap or speed end
	end
	return false
end

local function ally_crystal_carriers(hero)
	local out = {}
	local team = Entity.GetTeamNum(hero)
	for _, h in ipairs(fight.heroes()) do
		if h and h ~= hero and Entity.IsEntity(h) and Entity.IsAlive(h) and not Entity.IsDormant(h)
			and Entity.GetTeamNum(h) == team and not NPC.IsIllusion(h) then
			local has_c = NPC.HasModifier(h, "modifier_dark_carnival_retrieval_carrier")
			if not has_c then
				for _, m in ipairs(NPC.GetModifiers(h) or {}) do
					local mn = (Modifier.GetName(m) or ""):lower()
					if mn:find("retrieval_carrier", 1, true) or mn:find("crystal_carrier", 1, true) then
						has_c = true
						break
					end
				end
			end
			if has_c then out[#out + 1] = h end
		end
	end
	return out
end

local function optional_safe(hero)
	if ext.arena_held(hero) then return false end
	local hp = hp_frac(hero)
	local pos = Entity.GetAbsOrigin(hero)
	if carrying_crystal(hero) then
		local t = now()
		if hp < 0.24 or crystal_wait(t, true) then return false end
		local vip = crystal_vip(hero)
		if not vip then return false end
		local speed = math.max(200, NPC.GetMoveSpeed(hero) or 300)
		local to_vip = 1.25 * (Entity.GetAbsOrigin(vip) - pos):Length2D() / speed
		local left = phase_left()
		if backstage_open() then
			local _, rpos = plates.find_roshan(hero)
			if rpos then return false end
			return to_vip <= 2.4 and hp >= 0.36
		end
		local dest = Entity.GetAbsOrigin(vip)
		local ready, why = ext.crystal_route(pos, nil, dest, exit_spot(hero), left, speed, hp,
			fight.enemies(hero, pos, 1020), engage_limit(hero, hp))
		if not ready then return ext.pause_crystal(t, why) end
		return true
	end
	local esc_vip, _, esc_rock, esc_rock_d = spot.escort_active(hero)
	if esc_vip then
		if hp < 0.28 then return false end
		local near_e = fight.enemies(hero, pos, 520)
		if #near_e > 0 and crowd_weight(hero, near_e, 460) > engage_limit(hero, hp) * 2.35 then
			return false
		end
		if backstage_open() then
			local _, rpos = plates.find_roshan(hero)
			if rpos then return false end
			local open_age = run.opt_open_since and (now() - run.opt_open_since) or 0
			return open_age < 7.0 and esc_rock ~= nil and (esc_rock_d or 9999) <= 450 and hp >= 0.40
		end
		local left = phase_left()
		if not left then return true end
		return left > 1.5
	end
	local near_hold = false
	for _, nm in ipairs({OPT .. "capture_point", OPT .. "defend_vip", OPT .. "channel_outpost"}) do
		local is_outpost = (nm == OPT .. "channel_outpost")
		local c = closest(hero, alive_named(nm), function(u)
			if is_outpost then return outpost_done(u) end
			return NPC.HasModifier(u, "modifier_dark_carnival_teleport_then_delete")
				or NPC.HasModifier(u, "modifier_dark_carnival_capture_point_complete")
			end)
		if c and (Entity.GetAbsOrigin(c) - pos):Length2D() <= 580 then near_hold = true; break end
	end
	if not near_hold then
		for _, npc in ipairs(fight.world()) do
			if Entities.Contains(npc) and Entity.IsAlive(npc) and not Entity.IsDormant(npc) and not NPC.IsHero(npc) then
				local o = Entity.GetAbsOrigin(npc)
				if (o - pos):Length2D() <= 580 then
					local nm = (NPC.GetUnitName(npc) or ""):lower()
					if nm:find("dark_carnival", 1, true) and (nm:find("capture", 1, true) or nm:find("control_point", 1, true) or nm:find("defend", 1, true)) then
						near_hold = true; break
					elseif nm == "npc_dota_thinker" then
						local fm = first_modifier(npc):lower()
						if (fm:find("capture_point", 1, true) or fm:find("defend_vip", 1, true)) and not fm:find("complete", 1, true) then
							near_hold = true; break
						end
					end
				end
			end
		end
	end
	local t_os = now()
	if run.flee_lock and t_os < run.flee_lock.t then
		run.opt_yield_until = math.max(run.opt_yield_until or 0, t_os + 2.8)
		return false
	end
	if not near_hold and t_os < (run.opt_yield_until or 0) then return false end
	if hp < (near_hold and 0.28 or 0.42) then
		run.opt_yield_until = t_os + 3.0
		return false
	end
	if not TEAM.optional_group_ok(hero, pos) then
		run.opt_yield_until = t_os + 3.0
		return false
	end
	local lim_os = engage_limit(hero, hp)
	local near = fight.enemies(hero, pos, near_hold and 520 or 680)
	local cw_mul = near_hold and 2.25 or 1.15
	if #near > 0 and (crowd_weight(hero, near, 460) > lim_os * cw_mul
		or (not near_hold and crowd_weight(hero, near, 680) > lim_os * 1.85)) then
		run.opt_yield_until = t_os + 3.0
		return false
	end
	local left = phase_left()
	if not left then return true end
	local exit = exit_spot(hero)
	local travel = exit and 1.3 * (exit - pos):Length2D() / math.max(200, NPC.GetMoveSpeed(hero)) or 0
	local near_active = near_hold
	if not near_active then
		local cb = closest(hero, alive_named(OPT .. "press_button"))
		if cb and (Entity.GetAbsOrigin(cb) - pos):Length2D() <= 320 then near_active = true end
	end
	return left > travel + (near_active and 16 or 26)
end

