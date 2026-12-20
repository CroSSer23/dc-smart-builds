local spot = {
	boss = nil, boss_next = 0, radius = 230,
	lights = {}, tracks = {}, particles = {}, hooks = {},
	active = false, aim = nil, best = nil, logged_far = 0, last_phase = 0,
}

function spot.reset()
	spot.boss, spot.boss_next, spot.radius = nil, 0, 230
	spot.lights, spot.tracks, spot.particles, spot.hooks = {}, {}, {}, {}
	spot.active, spot.aim, spot.best, spot.logged_far, spot.last_phase = false, nil, nil, 0, 0
	spot._any_boss = nil
	run.cog_wheels_next, run.cog_wheels_until = nil, nil
	run.cog_owner, run.boss_orbit, shared.cog_until = nil, nil, 0
end

function spot.is_boss_unit(name, npc)
	if name and name ~= "" then
		local ln = name:lower()
		if ln:find("dagger", 1, true) or ln:find("bounce_ball", 1, true) or ln:find("thinker", 1, true)
			or ln:find("box_clown", 1, true) or ln:find("summon_box", 1, true)
			or ln:find("crate", 1, true) or ln:find("vase", 1, true) or ln:find("chest", 1, true)
			or ln:find("crowd", 1, true) or ln:find("minion", 1, true) then
			return false
		end
		if ln == "npc_dota_boss_cogliacci" or ln == "npc_dota_practice_cogliacci"
			or ln:find("cogliacci", 1, true)
			or ln:find("_automaton$")
			or ln:find("^npc_dota_boss_")
			or ln:find("dark_carnival_boss", 1, true)
			or ln:find("puppet_king", 1, true)
			or ln:find("showstopper", 1, true) then
			return true
		end
	end
	if npc and Entity.IsEntity(npc) and not NPC.IsHero(npc) then
		if NPC.IsBoss and NPC.IsBoss(npc) then return true end
	end
	return false
end

function spot.find_any_boss(hero, pos)
	if not hero then return nil, nil, false end
	local t_now = now()
	local inv_s = Enum.ModifierState and Enum.ModifierState.MODIFIER_STATE_INVULNERABLE or 8
	local c = spot._any_boss
	if c then
		local cb = c.npc
		if cb and Entities.Contains(cb) and Entity.IsAlive(cb) and not Entity.IsDormant(cb) then
			local o = Entity.GetAbsOrigin(cb)
			if o and math.abs((o.z or pos.z) - pos.z) <= 520 and (o - pos):Length2D() <= 16000 then
				local inv = NPC.HasState(cb, inv_s) or (NPC.IsVisible and not NPC.IsVisible(cb))
				run.last_boss_pos = Vector(o.x, o.y, o.z)
				run.last_boss_seen = t_now
				return cb, o, inv
			end
		elseif not cb and t_now < c.next_scan then
			return nil, nil, false
		end
	end
	local my_team = Entity.GetTeamNum(hero)
	local want_boss = wants("DefeatBoss") or run.had_boss_obj
	local best, best_pos, best_inv, best_d = nil, nil, false, math.huge
	for _, npc in ipairs(fight.world()) do
		if npc ~= hero and Entities.Contains(npc) and Entity.IsAlive(npc) and not Entity.IsDormant(npc)
			and not NPC.IsHero(npc) and Entity.GetTeamNum(npc) ~= my_team then
			local un = NPC.GetUnitName(npc) or ""
			local is_b = spot.is_boss_unit(un, npc)
			if not is_b and want_boss then
				local mh = Entity.GetMaxHealth(npc) or 0
				if mh >= 18000 and un ~= "npc_dota_thinker" and not un:find("rescue_prison", 1, true) then
					is_b = true
				end
			end
			if is_b then
				local o = Entity.GetAbsOrigin(npc)
				if o and math.abs((o.z or pos.z) - pos.z) <= 520 then
					local d = (o - pos):Length2D()
					if d <= 16000 and d < best_d then
						best, best_pos, best_d = npc, o, d
						best_inv = NPC.HasState(npc, inv_s) or (NPC.IsVisible and not NPC.IsVisible(npc))
					end
				end
			end
		end
	end
	spot._any_boss = {npc = best, next_scan = t_now + (want_boss and 0.25 or 0.50)}
	if best_pos then
		run.last_boss_pos = Vector(best_pos.x, best_pos.y, best_pos.z)
		run.last_boss_seen = t_now
	end
	return best, best_pos, best_inv
end

function spot.on_particle_create(data)
	if not data or not data.fullName then return end
	local fn = data.fullName:lower()
	if fn:find("cogliacci_spotlight_hook", 1, true) then
		spot.particles[data.index] = {kind = "hook", created = now()}
	elseif fn:find("cogliacci_spotlight_lightshaft", 1, true)
		or (fn:find("cogliacci_spotlight", 1, true)
			and not fn:find("hook", 1, true) and not fn:find("damage", 1, true)
			and not fn:find("hit", 1, true) and not fn:find("burn", 1, true)
			and not fn:find("impact", 1, true) and not fn:find("death", 1, true)
			and not fn:find("spark", 1, true) and not fn:find("dust", 1, true)
			and not fn:find("debuff", 1, true) and not fn:find("chain", 1, true)) then
		spot.particles[data.index] = {kind = "light", created = now(), seen = now()}
	end
end

function spot.on_particle_update(data)
	local p = data and spot.particles[data.index]
	if not p or not data.position then return end
	local cp, pos = data.controlPoint, data.position
	if p.kind == "light" then
		if cp == 0 then
			p.pos = Vector(pos.x, pos.y, pos.z)
			p.seen = now()
		elseif cp == 1 and pos.x and pos.x >= 90 and pos.x <= 650 then
			p.radius = pos.x
		end
	elseif p.kind == "hook" then
		if cp == 0 then
			p.from = Vector(pos.x, pos.y, pos.z)
		elseif cp == 1 then
			p.aim = Vector(pos.x, pos.y, pos.z)
		elseif cp == 2 then
			p.speed, p.range, p.radius = pos.x, pos.y, pos.z
		end
		if not p.added and p.from and p.aim and p.speed and p.speed > 0 then
			local dx, dy = p.aim.x - p.from.x, p.aim.y - p.from.y
			local d = math.sqrt(dx * dx + dy * dy)
			local reach = math.min(d, (p.range and p.range > 0) and p.range or d)
			if d > 1 and reach > 1 then
				p.added = true
				local ux, uy = dx / d, dy / d
				local t0 = p.created or now()
				spot.hooks[data.index] = {
					fx = p.from.x, fy = p.from.y,
					ux = ux, uy = uy, reach = reach,
					half = math.max(90, p.radius or 145),
					speed = p.speed, t0 = t0,
					ends = t0 + reach / p.speed + 0.35,
				}
			end
		end
	end
end

function spot.on_particle_destroy(data)
	if not data or data.index == nil then return end
	spot.particles[data.index] = nil
	spot.hooks[data.index] = nil
end

function spot.is_spotlight_thinker(npc)
	if NPC.HasModifier(npc, "modifier_dark_carnival_cogliacci_spotlight_thinker") then return true end
	for _, m in ipairs(NPC.GetModifiers(npc) or {}) do
		local mn = (Modifier.GetName(m) or ""):lower()
		if mn:find("spotlight_thinker", 1, true) or mn:find("safe_zone_thinker", 1, true) or mn:find("safe_circle_thinker", 1, true)
			or (mn:find("cogliacci", 1, true) and mn:find("spotlight", 1, true)
				and not mn:find("hook", 1, true) and not mn:find("damage", 1, true)
				and not mn:find("burn", 1, true) and not mn:find("debuff", 1, true)) then
			return true
		end
	end
	return false
end

local function cog_wheel_signal(hero)
	local pos = Entity.GetAbsOrigin(hero)
	if not pos then return false end
	for _, npc in ipairs(fight.world()) do
		if npc and Entities.Contains(npc) and Entity.IsEntity(npc) and not Entity.IsDormant(npc) then
			local name = NPC.GetUnitName(npc) or ""
			if name == "npc_dota_thinker" and NPC.HasModifier(npc, "modifier_dark_carnival_cogliacci_wheel_of_wonder_thinker") then
				local p = Entity.GetAbsOrigin(npc)
				if p and (p - pos):Length2D() < 700 then return true end
			elseif name:find("cogliacci", 1, true) and spot.is_boss_unit(name, npc) and Entity.IsAlive(npc)
				and Entity.GetTeamNum(npc) ~= Entity.GetTeamNum(hero) then
				local p = Entity.GetAbsOrigin(npc)
				if p and (p - pos):Length2D() <= 3400 then
					if (p - pos):Length2D() <= 900 and NPC.HasModifier(npc, "modifier_dark_carnival_cogliacci_unicycle_move") then return true end
					local wheel = NPC.GetAbility(npc, "dark_carnival_cogliacci_wheel_of_wonder")
					local move = NPC.GetAbility(npc, "dark_carnival_cogliacci_unicycle_move")
					if (wheel and Entities.Contains(wheel) and Ability.IsInAbilityPhase(wheel)) or (move and Entities.Contains(move) and Ability.IsInAbilityPhase(move)) then return true end
				end
			end
		end
	end
	return false
end

function shared.cog_wheels(hero, t)
	if not Engine.IsInGame() or Engine.GetLevelNameShort() ~= "camp" or not hero or not Entities.Contains(hero)
		or not Entity.IsEntity(hero) or Entity.IsDormant(hero) or not Entity.IsAlive(hero) then
		return false
	end
	if ext.custom_live then shared.cog_until = 0 return false end
	if run.cog_owner ~= hero or (run.cog_wheels_next or 0) > t + 0.23 then
		run.cog_owner, run.cog_wheels_next, run.cog_wheels_until, shared.cog_until = hero, nil, nil, 0
	end
	if not run.cog_wheels_next or t >= run.cog_wheels_next then
		run.cog_wheels_next = t + ((run.encounter or ""):find("cogliacci", 1, true) and 0.1 or 0.2)
		if cog_wheel_signal(hero) then run.cog_wheels_until = t + 0.45 end
	end
	if t >= (run.cog_wheels_until or 0) then
		if run.cog_wheels_until then
			run.cog_wheels_until, run.boss_orbit, run.boss_block_until = nil, nil, nil
			run.path, run.progress, run.walk_detour, run.spot_mv = nil, nil, nil, nil
			run.focus, spot._any_boss = nil, nil
		end
		run.cog_since, run.cog_pos = nil, nil
		shared.cog_until = 0
		return false
	end
	ext.probe_umbrella()
	local function disabled(sw)
		if not sw then return false end
		local ok, on = pcall(sw.Get, sw)
		return ok and on == false
	end
	if (disabled(ext.umb_dodge) and not ext.chg_off) or (not ext.umb_dodge and (disabled(ext.umb_main) or ext.running_dodger(t) == false)) then
		shared.cog_until = 0
		return false
	end
	if t < (run.cog_release_until or 0) and run.cog_release_until - t <= 1.6 then
		shared.cog_until = 0
		return false
	end
	local cpos = Entity.GetAbsOrigin(hero)
	local ds_all = type(DODGER_SLEEPS) == "table" and tonumber(DODGER_SLEEPS.ALL) or 0
	if not run.cog_since or not run.cog_pos or t < run.cog_since or (cpos - run.cog_pos):Length2D() > 60 then
		run.cog_since, run.cog_pos = t, cpos
	elseif t - run.cog_since >= 1.5 and ds_all <= t then
		local near = false
		for _, npc in ipairs(fight.world()) do
			if npc and Entities.Contains(npc) and Entity.IsEntity(npc) and not Entity.IsDormant(npc)
				and NPC.GetUnitName(npc) == "npc_dota_thinker" and NPC.HasModifier(npc, "modifier_dark_carnival_cogliacci_wheel_of_wonder_thinker") then
				local p = Entity.GetAbsOrigin(npc)
				if p and (p - cpos):Length2D() < 500 then
					near = true
					break
				end
			end
		end
		if near then
			run.cog_since = t - 1.2
		else
			run.cog_since, run.cog_pos = nil, nil
			run.cog_release_until = t + 1.5
			log("cog wheels: idle 1.5s without dodger activity, resuming for 1.5s")
			shared.cog_until = 0
			return false
		end
	end
	if ds_all <= t and t - (ext.last_trigger or -10) >= 0.3 and t >= (shared.dodge_until or 0) then
		shared.cog_until = 0
		return false
	end
	shared.cog_until = run.cog_wheels_until
	ext.last_cmd, shared.goal = nil, nil
	run.last_move, run.mv, run.spot, run.flee_lock, run.swing = nil, nil, nil, nil, nil
	return true
end

function spot.hook_dist(h, x, y, t)
	local rx, ry = x - h.fx, y - h.fy
	local along = rx * h.ux + ry * h.uy
	local head = (t - h.t0) * h.speed
	if along < head - 180 or along > h.reach + 80 then return math.huge, 0 end
	local side = rx * -h.uy + ry * h.ux
	return math.abs(side), side
end

function spot.in_hook(pos, t, pad)
	local margin = pad or 32
	for _, h in pairs(spot.hooks) do
		if t <= h.ends then
			local ad, side = spot.hook_dist(h, pos.x, pos.y, t)
			if ad <= h.half + margin then return h, side end
		end
	end
	return nil, 0
end

function spot.update_track(key, pos, t)
	local tr = spot.tracks[key]
	if tr and t > tr.t and t - tr.t < 0.8 then
		local dt = t - tr.t
		local vx, vy = (pos.x - tr.x) / dt, (pos.y - tr.y) / dt
		local spd = math.sqrt(vx * vx + vy * vy)
		if spd <= 900 then
			tr.vx = tr.vx * 0.45 + vx * 0.55
			tr.vy = tr.vy * 0.45 + vy * 0.55
		else
			tr.vx, tr.vy = 0, 0
		end
		tr.x, tr.y, tr.z, tr.t = pos.x, pos.y, pos.z, t
	else
		tr = {x = pos.x, y = pos.y, z = pos.z, vx = 0, vy = 0, t = t}
		spot.tracks[key] = tr
	end
	return tr.vx, tr.vy
end

function spot.scan(hero, t)
	for k, h in pairs(spot.hooks) do
		if t > h.ends then spot.hooks[k] = nil end
	end
	for k, p in pairs(spot.particles) do
		if p.kind == "light" and t - (p.seen or p.created or t) > 6.0 then
			spot.particles[k] = nil
		elseif p.kind == "hook" and t - (p.created or t) > 4.0 then
			spot.particles[k] = nil
		end
	end

	local boss = spot.boss
	if not (boss and Entity.IsEntity(boss) and Entity.IsAlive(boss)) then
		spot.boss = nil
		if t >= spot.boss_next then
			spot.boss_next = t + 0.8
			for _, npc in ipairs(fight.world()) do
				if Entity.IsAlive(npc) and not Entity.IsDormant(npc) and not Entity.IsSameTeam(hero, npc)
					and spot.is_boss_unit(NPC.GetUnitName(npc), npc) then
					spot.boss = npc
					local ab = NPC.GetAbility(npc, "dark_carnival_cogliacci_spotlight")
					local rv = ab and Ability.GetLevelSpecialValueFor(ab, "radius") or 0
					if rv and rv >= 100 and rv <= 700 then spot.radius = rv end
					break
				end
			end
		end
	end

	if not (ui.spotlight and ui.spotlight:Get()) then
		spot.lights, spot.active, spot.best, spot.aim = {}, false, nil, nil
		return
	end

	local lights, live_keys = {}, {}
	local want_scan = spot.boss ~= nil or wants("DefeatBoss") or next(spot.particles) ~= nil or spot.active
	if want_scan then
		local hpos_sp = Entity.GetAbsOrigin(hero)
		for _, npc in ipairs(fight.world()) do
			if not Entity.IsDormant(npc) and NPC.GetUnitName(npc) == "npc_dota_thinker" and spot.is_spotlight_thinker(npc) then
				local p = Entity.GetAbsOrigin(npc)
				if p and (p - hpos_sp):Length2D() < 4500 then
					local key = "e:" .. tostring(Entity.GetIndex(npc))
					local vx, vy = spot.update_track(key, p, t)
					live_keys[key] = true
					lights[#lights + 1] = {x = p.x, y = p.y, z = p.z, vx = vx, vy = vy, r = spot.radius}
				end
			end
		end
	end
	if #lights == 0 then
		for idx, p in pairs(spot.particles) do
			if p.kind == "light" and p.pos then
				local key = "p:" .. tostring(idx)
				local vx, vy = spot.update_track(key, p.pos, t)
				live_keys[key] = true
				lights[#lights + 1] = {x = p.pos.x, y = p.pos.y, z = p.pos.z, vx = vx, vy = vy, r = p.radius or spot.radius}
			end
		end
	end
	for k in pairs(spot.tracks) do
		if not live_keys[k] then spot.tracks[k] = nil end
	end

	spot.lights = lights
	if #lights == 0 then
		spot.active, spot.best, spot.aim = false, nil, nil
		return
	end
	if not spot.active then spot.last_phase = t end
	spot.active = true

	local pos = Entity.GetAbsOrigin(hero)
	local best, best_score
	for _, l in ipairs(lights) do
		local d = fight.dist(pos.x, pos.y, l.x, l.y)
		local sc = d
		if spot.in_hook(l, t, 10) then sc = sc + 160 end
		if not best or sc < best_score then best, best_score = l, sc end
	end
	spot.best = best
end

function spot.safe_point_in(l, pref_x, pref_y, z, t)
	local max_r = math.max(25, l.r - 40)
	local dx, dy = pref_x - l.x, pref_y - l.y
	local dl = math.sqrt(dx * dx + dy * dy)
	if dl > max_r and dl > 1 then
		pref_x, pref_y = l.x + dx / dl * max_r, l.y + dy / dl * max_r
	end
	local cand = Vector(pref_x, pref_y, z)
	if GridNav.IsTraversable(cand) and not spot.in_hook(cand, t, 28) then return cand end
	local best_p, best_s
	local rings = {0, max_r * 0.48, max_r * 0.85}
	for _, rr in ipairs(rings) do
		local cnt = rr == 0 and 1 or 8
		for i = 0, cnt - 1 do
			local a = i * (math.pi * 2 / cnt)
			local px, py = l.x + math.cos(a) * rr, l.y + math.sin(a) * rr
			local v = Vector(px, py, z)
			if GridNav.IsTraversable(v) then
				local h = spot.in_hook(v, t, 26)
				local sc = (h and 2000 or 0) + fight.dist(px, py, pref_x, pref_y)
				if not best_p or sc < best_s then best_p, best_s = v, sc end
			end
		end
	end
	return best_p or Vector(l.x, l.y, z)
end

function spot.outside_penalty(x, y)
	if not (spot.active and #spot.lights > 0) then return 0 end
	local best_over = math.huge
	for _, l in ipairs(spot.lights) do
		local safe_r = math.max(35, l.r - 42)
		local over = fight.dist(x, y, l.x, l.y) - safe_r
		if over <= 0 then return 0 end
		if over < best_over then best_over = over end
	end
	return 65 + best_over / 20
end

function spot.point_inside(x, y, pad)
	if not (spot.active and #spot.lights > 0) then return true end
	local p = pad or 42
	for _, l in ipairs(spot.lights) do
		if fight.dist(x, y, l.x, l.y) <= math.max(35, l.r - p) then return true end
	end
	return false
end

function spot.draw(hero)
	if not (spot.active and #spot.lights > 0 and hero and Entity.IsAlive(hero)) then return end
	local col = Color(90, 225, 255, 220)
	local steps = 36
	for _, l in ipairs(spot.lights) do
		local pts = {}
		local z = l.z or Entity.GetAbsOrigin(hero).z or 128
		for i = 0, steps do
			local a = i * (math.pi * 2 / steps)
			local s, vis = Render.WorldToScreen(Vector(l.x + math.cos(a) * l.r, l.y + math.sin(a) * l.r, z))
			if vis and s then
				pts[#pts + 1] = s
			elseif #pts > 1 then
				Render.PolyLine(pts, col, 2.5)
				pts = {}
			end
		end
		if #pts > 1 then Render.PolyLine(pts, col, 2.5) end
	end
	if spot.aim then
		local p = Entity.GetAbsOrigin(hero)
		if (spot.aim - p):Length2D() > 60 then
			local sa, va = Render.WorldToScreen(p)
			local sb, vb = Render.WorldToScreen(spot.aim)
			if va and vb and sa and sb then Render.Line(sa, sb, Color(90, 225, 255, 165), 2) end
		end
	end
end

function spot.is_bad_target(npc, t)
	local bt = run.bad_targets
	return bt ~= nil and bt[npc] ~= nil and t < bt[npc]
end

function spot.mark_bad_target(npc, t, dur)
	run.bad_targets = run.bad_targets or {}
	run.bad_targets[npc] = math.max(run.bad_targets[npc] or 0, t + (dur or 8))
end

spot._dir8, spot._dir12 = {}, {}
for k = 0, 7 do
	local a = k * (math.pi / 4)
	spot._dir8[k + 1] = {math.cos(a), math.sin(a)}
end
for k = 0, 11 do
	local a = k * (math.pi / 6)
	spot._dir12[k + 1] = {math.cos(a), math.sin(a)}
end

function spot.is_reachable(pos, u)
	local uz = u.z or pos.z
	local max_dz = u.big and 290 or 155
	if math.abs(uz - pos.z) > max_dz then return false end
	if plates.grid_ok(u.x, u.y, pos.z) then return true end
	local rr = u.big and math.min(420, (u.hull or 24) + 210) or math.min(220, (u.hull or 24) + 115)
	local dirs = u.big and spot._dir12 or spot._dir8
	for i = 1, #dirs do
		local d = dirs[i]
		if plates.grid_ok(u.x + d[1] * rr, u.y + d[2] * rr, pos.z) then
			return true
		end
	end
	if u.big and rr > 180 then
		local r2 = rr * 0.55
		local dirs8 = spot._dir8
		for i = 1, 8 do
			local d = dirs8[i]
			if plates.grid_ok(u.x + d[1] * r2, u.y + d[2] * r2, pos.z) then
				return true
			end
		end
	end
	return false
end

function spot.filter_reachable(pos, units, t, hero)
	local good, rest, reach = {}, {}, nil
	for _, u in ipairs(units) do
		if u.npc and Entities.Contains(u.npc) then
			local bad = spot.is_bad_target(u.npc, t)
			if bad then
				local hit = false
				if hero and u.visible ~= false and Entities.Contains(hero) then
					reach = reach or (NPC.GetAttackRange(hero) or 150) + (NPC.GetAttackRangeBonus(hero) or 0) + (NPC.GetHullRadius(hero) or 24)
					hit = fight.dist(pos.x, pos.y, u.x, u.y) <= reach + (u.hull or 24)
				end
				if hit then
					good[#good + 1] = u
				elseif run.bad_targets[u.npc] - t <= 1.25 then
					rest[#rest + 1] = u
				end
			elseif (u.big and spot.is_boss_unit(u.name, u.npc)) or spot.is_reachable(pos, u) then
				good[#good + 1] = u
			else
				spot.mark_bad_target(u.npc, t, 1.2)
				rest[#rest + 1] = u
			end
		end
	end
	if #good > 0 then return good, true, good end
	return good, false, rest
end

function spot.snap_walkable(pt, max_r)
	if not pt then return nil end
	if GridNav.IsTraversable(pt) then return pt end
	for r = 64, (max_r or 384), 64 do
		for k = 0, 11 do
			local a = k * (math.pi / 6)
			local c = Vector(pt.x + math.cos(a) * r, pt.y + math.sin(a) * r, pt.z)
			if GridNav.IsTraversable(c) then return c end
		end
	end
	return nil
end

function spot.arena_center(hero, pos)
	local start_p = run.stage_start_pos
	if run.last_boss_pos and (now() - (run.last_boss_seen or 0)) < 18
		and (run.last_boss_pos - pos):Length2D() < 5500 then
		local snapped = spot.snap_walkable(run.last_boss_pos, 320)
		if snapped then return snapped end
	end
	local sx, sy, n = 0, 0, 0
	for _, u in ipairs(fight.world()) do
		if u ~= hero and Entity.IsAlive(u) and NPC.IsHero(u) and not NPC.IsIllusion(u) and Entity.IsSameTeam(hero, u) then
			local p = Entity.GetAbsOrigin(u)
			local deep = (not start_p) or (p - start_p):Length2D() > 320
			if deep and (p - pos):Length2D() < 4800 and GridNav.IsTraversable(p) then
				sx, sy, n = sx + p.x, sy + p.y, n + 1
			end
		end
	end
	if n > 0 then
		local v = spot.snap_walkable(Vector(sx / n, sy / n, pos.z), 256)
		if v then return v end
	end
	if run.hints then
		for _, h in pairs(run.hints) do
			if h.pos and (math.abs(h.pos.x) > 1 or math.abs(h.pos.y) > 1) then
				local d_start = start_p and (h.pos - start_p):Length2D() or 999
				if d_start > 280 and (h.pos - pos):Length2D() < 5500 then
					local v = spot.snap_walkable(h.pos, 320)
					if v then return v end
				end
			end
		end
	end
	if run.boss_center_pt and (run.boss_center_pt - pos):Length2D() < 5000 then
		return run.boss_center_pt
	end
	local ex = exit_spot and exit_spot(hero) or nil
	if start_p and ex then
		local span = (ex - start_p):Length2D()
		if span >= 550 and span <= 6500 then
			local mid = Vector((start_p.x + ex.x) * 0.5, (start_p.y + ex.y) * 0.5, pos.z)
			local snapped = spot.snap_walkable(mid, 384)
			if snapped then
				run.boss_center_pt = snapped
				return snapped
			end
		end
	end
	local origin_p = start_p or pos
	local prev_p = run.prev_room_pos
	local best_pt, best_sc = nil, 0
	for k = 0, 15 do
		local a = k * (math.pi / 8)
		local ux, uy = math.cos(a), math.sin(a)
		local clear_d = 0
		for dist_s = 120, 2200, 100 do
			local tp = Vector(origin_p.x + ux * dist_s, origin_p.y + uy * dist_s, pos.z)
			if GridNav.IsTraversable(tp) then
				clear_d = dist_s
			else
				break
			end
		end
		if clear_d >= 420 then
			local sc = clear_d
			if prev_p then
				local px, py = origin_p.x - prev_p.x, origin_p.y - prev_p.y
				local pl = math.sqrt(px * px + py * py)
				if pl > 50 then
					local dot = (ux * px + uy * py) / pl
					sc = sc + dot * 420
				end
			end
			if sc > best_sc then
				best_sc = sc
				local target_d = math.max(420, math.min(1050, clear_d * 0.55))
				best_pt = Vector(origin_p.x + ux * target_d, origin_p.y + uy * target_d, pos.z)
			end
		end
	end
	if best_pt then
		local snapped = spot.snap_walkable(best_pt, 256)
		if snapped then
			run.boss_center_pt = snapped
			return snapped
		end
	end
	if run.safe and (run.safe - pos):Length2D() < 3200 and GridNav.IsTraversable(run.safe) then
		return run.safe
	end
	if start_p and prev_p then
		local ax, ay = start_p.x - prev_p.x, start_p.y - prev_p.y
		local al = math.sqrt(ax * ax + ay * ay)
		if al > 1 then
			return Vector(start_p.x + ax / al * 750, start_p.y + ay / al * 750, start_p.z)
		end
	end
	if start_p then
		return Vector(start_p.x, start_p.y, start_p.z)
	end
	log("arena_center: no reference point available (nav missing & no entry history)")
	return nil
end

local function spot_cost(x, y, units, margin, focus, range, want)
	local c = (shared.danger_at and shared.danger_at(x, y) * 6 or 0) + spot.outside_penalty(x, y)
	local stand = run and run.standoff
	local m = margin or 0
	for i = 1, #units do
		local u = units[i]
		local dx, dy = x - u.x, y - u.y
		local d2 = dx * dx + dy * dy
		local rm = u.reach + m
		local need_d = d2 < 810000 or d2 < rm * rm
		if need_d then
			local d = math.sqrt(d2)
			local depth = rm - d
			if depth > 0 then c = c + u.threat * depth / 100 end
			if d < 900 then c = c + u.threat * 0.08 * (900 - d) / 900 end
			if stand and not u.ranged and d > rm + 140 then
				local extra = (d - rm - 140) / 420
				if extra > 1.6 then extra = 1.6 end
				c = c - u.threat * 0.05 * extra
			end
		elseif stand and not u.ranged then
			local cap_d = rm + 812
			if d2 >= cap_d * cap_d then
				c = c - u.threat * 0.08
			else
				local d = math.sqrt(d2)
				if d > rm + 140 then
					c = c - u.threat * 0.05 * ((d - rm - 140) / 420)
				end
			end
		end
	end
	if focus then
		local gap = fight.dist(x, y, focus.x, focus.y) - range
		if gap > 0 then c = c + want * gap / 150 end
	end
	return c
end

local CELL = 128
local function cell_key(x, y) return math.floor(x / CELL) * 65536 + math.floor(y / CELL) end
local function known_ground(x, y)
	local g = run.ground
	return g ~= nil and g[cell_key(x, y)] == true
end
local function mark_ground(hero)
	local g = run.ground
	if not g then g = {} run.ground = g end
	local p = Entity.GetAbsOrigin(hero)
	g[cell_key(p.x, p.y)] = true
	local nearby = fight.enemies(hero, p, 2000)
	local sample, farthest = {}, nil
	for _, u in ipairs(nearby) do
		if u.npc and Entities.Contains(u.npc) then
			g[cell_key(u.x, u.y)] = true
			local d2 = (u.x - p.x) ^ 2 + (u.y - p.y) ^ 2
			if math.abs((u.z or p.z) - p.z) <= 290 and (#sample < 20 or d2 < sample[farthest].d2) then
				local i = #sample < 20 and #sample + 1 or farthest
				sample[i] = {npc = u.npc, name = u.name, x = u.x, y = u.y, vx = u.vx, vy = u.vy,
					hero = u.hero, big = u.big, hp = u.hp, hull = u.hull, d2 = d2}
				if #sample == 20 then
					farthest = 1
					for j = 2, #sample do
						if sample[j].d2 > sample[farthest].d2 then farthest = j end
					end
				end
			end
		end
	end
	run.route_grid = nil
	if #sample == 0 or run.in_airlock then return end
	size_up(sample, hero)
	local grid = {}
	local function paint(x, y, radius, weight)
		local cx, cy = math.floor(x / CELL), math.floor(y / CELL)
		local n = math.ceil(radius / CELL)
		for i = cx - n, cx + n do
			local dx = (i + 0.5) * CELL - x
			for j = cy - n, cy + n do
				local dy = (j + 0.5) * CELL - y
				local f = 1 - (dx * dx + dy * dy) / (radius * radius)
				if f > 0 then
					local k = i * 65536 + j
					if weight > 0 then
						grid[k] = math.min(1, (grid[k] or 0) + f * weight)
					elseif grid[k] then
						grid[k] = grid[k] * (1 + f * weight)
					end
				end
			end
		end
	end
	for _, u in ipairs(sample) do
		local vx, vy = u.vx or 0, u.vy or 0
		local lead = math.min(0.38, 240 / math.max(1, math.sqrt(vx * vx + vy * vy)))
		local r = math.max(260, math.min(960, u.reach + 135))
		local w = math.min(0.85, 0.19 + 0.14 * u.threat)
		paint(u.x, u.y, r, w * 0.55)
		paint(u.x + vx * lead, u.y + vy * lead, r, w * 0.45)
	end
	if not fight.brawl then
		local team = Entity.GetTeamNum(hero)
		for _, ally in ipairs(fight.heroes()) do
			if ally ~= hero and Entities.Contains(ally) and Entity.IsAlive(ally) and Entity.GetTeamNum(ally) == team
				and not NPC.IsIllusion(ally) then
				local q = Entity.GetAbsOrigin(ally)
				if (q - p):Length2D() < 2100 then paint(q.x, q.y, 580, -0.18) end
			end
		end
	end
	run.route_grid, run.route_until = grid, now() + 0.75
end

function run.route_risk(x, y)
	return run.route_grid and run.route_grid[cell_key(x, y)] or 0
end

local function learned_wall(x, y, now_t)
	local walls = run.walls
	if not walls then return false end
	local t = now_t or now()
	for _, w in ipairs(walls) do
		local dx, dy = w.x - x, w.y - y
		if dx * dx + dy * dy < 4900 and t < w.until_t then return true end
	end
	return false
end

local function blocked(x, y, z, now_t)
	return not plates.grid_ok(x, y, z) or learned_wall(x, y, now_t)
end

local function lane_cost(hx, hy, z, angle, units, pushing, dx_in, dy_in, now_t)
	local dx = dx_in or math.cos(angle)
	local dy = dy_in or math.sin(angle)
	local c = 0
	for d = 64, 900, 64 do
		if blocked(hx + dx * d, hy + dy * d, z, now_t) then
			c = c + (d < 300 and 8 or d < 550 and 4 or 2)
			break
		end
	end
	if not known_ground(hx + dx * 250, hy + dy * 250) then
		c = c + (pushing and 0.25 or 2)
	end
	if not known_ground(hx + dx * 500, hy + dy * 500) then
		c = c + (pushing and 0.15 or 1)
	end
	local ax, ay = hx + dx * 500, hy + dy * 500
	local bx, by = hx + dx * 900, hy + dy * 900
	for i = 1, #units do
		local u = units[i]
		local adx, ady = ax - u.x, ay - u.y
		if adx * adx + ady * ady < 122500 then c = c + u.threat end
		local bdx, bdy = bx - u.x, by - u.y
		if bdx * bdx + bdy * bdy < 160000 then c = c + u.threat * 0.5 end
	end
	return c
end

local OPEN_DIRS = {}
for i = 0, 7 do OPEN_DIRS[#OPEN_DIRS + 1] = {math.cos(i * math.pi / 4), math.sin(i * math.pi / 4)} end
local function closed_cost(x, y, z, pushing, now_t)
	local c = 0
	local u_near = pushing and 0.05 or 0.3
	local u_far = pushing and 0.02 or 0.1
	for _, d in ipairs(OPEN_DIRS) do
		local ax, ay, bx, by = x + d[1] * 350, y + d[2] * 350, x + d[1] * 700, y + d[2] * 700
		if blocked(ax, ay, z, now_t) then c = c + 0.6
		elseif not known_ground(ax, ay) then c = c + u_near
		elseif blocked(bx, by, z, now_t) then c = c + 0.25
		elseif not known_ground(bx, by) then c = c + u_far end
	end
	return c
end

local function hug_cost(x, y, z, now_t)
	local c = 0
	for _, d in ipairs(OPEN_DIRS) do
		if blocked(x + d[1] * 160, y + d[2] * 160, z, now_t) then c = c + 0.55
		elseif blocked(x + d[1] * 300, y + d[2] * 300, z, now_t) then c = c + 0.2 end
	end
	return c
end

local function near_wall(x, y, fx, fy, now_t)
	local walls = run.walls
	if not walls then return false end
	local t = now_t or now()
	local sx, sy = x - fx, y - fy
	local len2 = math.max(1, sx * sx + sy * sy)
	for _, w in ipairs(walls) do
		if t < w.until_t then
			local k = math.max(0, math.min(1, ((w.x - fx) * sx + (w.y - fy) * sy) / len2))
			local ddx, ddy = (fx + sx * k) - w.x, (fy + sy * k) - w.y
			if k > 0 and ddx * ddx + ddy * ddy < 5184 then return true end
		end
	end
	return false
end

local function walkable(x, y, z, fx, fy, now_t)
	local ddx, ddy = x - fx, y - fy
	local d = math.sqrt(ddx * ddx + ddy * ddy)
	local steps = math.max(1, math.ceil(d / 40))
	local inv = 1 / steps
	for i = 1, steps do
		local k = i * inv
		local px, py = fx + ddx * k, fy + ddy * k
		if not plates.traversable_xyz(px, py, z, 62) then return false end
	end
	return not near_wall(x, y, fx, fy, now_t)
end

local AOE_ATTACK_BUFFS = {"flak"}
local function attack_buff_up(hero)
	local t = now()
	if run.buff_check and t < run.buff_check.until_t then return run.buff_check.up end
	local up = false
	for _, m in ipairs(NPC.GetModifiers(hero) or {}) do
		local name = Modifier.GetName(m) or ""
		for _, part in ipairs(AOE_ATTACK_BUFFS) do
			if name:find(part, 1, true) then up = true break end
		end
		if up then break end
	end
	run.buff_check = {up = up, until_t = t + 0.25}
	return up
end

local function attack_interval(hero)
	local v = NPC.GetSecondsPerAttack(hero, false)
	if v > 0.2 then return v end
	local aps = NPC.GetAttacksPerSecond(hero, false)
	if aps > 0 then return 1 / aps end
	return 1.6
end

local function attack_point(hero)
	local v = NPC.GetAttackAnimPoint(hero)
	if v > 0 and v < 1.5 then return v end
	return 0.35
end

local function face_time(hero, target)
	local v = NPC.GetTimeToFace(hero, target)
	if v >= 0 and v < 2 then return v end
	return 0.15
end

local PILOT

function ext.elite_finish(hero, units, pos, range)
	local best, rank, dmg
	local st = Enum.ModifierState
	local t = now()
	for _, u in ipairs(units) do
		local n = u.npc
		if u.prio_destroy and not u.decoy and u.visible ~= false and (u.hp or 0) > 0 then return end
		if n and u.visible ~= false and not (u.decoy or u.attack_only)
			and (pos.x - u.x) ^ 2 + (pos.y - u.y) ^ 2 <= math.max(0, range + (u.hull or 24) - 16) ^ 2
			and Entity.IsEntity(n) and Entity.IsAlive(n) and not Entity.IsDormant(n) and PILOT.unit_stat(n, t).elite then
			dmg = dmg or math.max(1, (NPC.GetMinDamage(hero) or 0) + (NPC.GetBonusDamage(hero) or 0))
			local hp = Entity.GetHealth(n)
			local frac = hp / math.max(1, Entity.GetMaxHealth(n))
			if hp > 0 and (hp <= dmg * 1.6 or (frac <= 0.16 and hp <= dmg * 4))
				and not NPC.HasState(n, st.MODIFIER_STATE_INVULNERABLE)
				and not (st.MODIFIER_STATE_ATTACK_IMMUNE and NPC.HasState(n, st.MODIFIER_STATE_ATTACK_IMMUNE))
				and not NPC.HasState(n, st.MODIFIER_STATE_OUT_OF_GAME)
				and clear_line(pos, Vector(u.x, u.y, u.z or pos.z)) then
				local cost = hp / dmg + frac
				if not rank or cost < rank then best, rank = u, cost end
			end
		end
	end
	return best
end

local function target_in_range(hero, units, hx, hy, range, z, no_box)
	if not PILOT.loaded(hero) then return end
	local t = now()
	local tm = PILOT.team(hero, hx, hy, t)
	local preferred = not fight.brawl and #tm.list > 0 and TEAM.priority_target(units)
	local ranged = NPC.IsRanged(hero)
	local origin = z and Vector(hx, hy, z) or nil
	local boss_on, has_real = wants("DefeatBoss"), false
	for _, u in ipairs(units) do
		if not u.decoy and PILOT.visible(u) then
			has_real = true
			if u.big and spot.is_boss_unit(u.name, u.npc) then boss_on = true break end
		end
	end
	local box_ok, box = false, nil
	if has_real and not fight.brawl and not no_box and not run.survive_boss then
		for _, u in ipairs(units) do
			if u.decoy and (u.name or ""):find("summon_box", 1, true) and (not box or (run.coffin_tgt and u.npc == run.coffin_tgt.npc)) then box = u end
		end
		if box then
			local hpf = Entity.GetHealth(hero) / math.max(1, Entity.GetMaxHealth(hero))
			local clowns, close = 0, false
			for _, u in ipairs(units) do
				if (u.name or ""):find("box_clown", 1, true) then clowns = clowns + 1 end
				if not u.decoy and not u.ranged and fight.dist(hx, hy, u.x, u.y) < (u.reach or 150) + 95 then close = true end
			end
			box_ok = not close and hpf >= 0.45 and not PILOT.yielding(t)
				and t >= (run.boss_block_until or 0) and not spot.is_bad_target(box.npc, t)
				and PILOT.coffin_ok(hero, hx, hy, box, units, t)
			run.jl("j_box", 2, string.format("hp %.0f d %.0f clowns %d me %.2f ok %s", box.hp or 0, fight.dist(hx, hy, box.x, box.y), clowns, hpf, tostring(box_ok)))
		end
	end
	local best, best_score
	for _, u in ipairs(units) do
		local dx, dy = hx - u.x, hy - u.y
		local lim = range + (u.hull or 24)
		local d2 = dx * dx + dy * dy
		if d2 <= lim * lim and not (has_real and u.decoy and not (box_ok and u == box)) and PILOT.visible(u) then
			local d = math.sqrt(d2)
			local dps, reach, support = PILOT.pressure(tm, u, d, t)
			local score = PILOT.rank(tm, u, d, dps, reach, support, t, boss_on)
			if preferred == u then score = score + 0.18 end
			if box_ok and u == box then score = 1e9 end
			if u.name == "npc_dota_creature_bonus_chicken" and ui.chicken and ui.chicken:Get() and not (fight.brawl or boss_on or run.survive_boss)
				and Entity.GetHealth(hero) >= 0.55 * Entity.GetMaxHealth(hero) then score = 1e8 end
			if not best or score > best_score then
				local los = not origin or d <= 185 or clear_line(origin, Vector(u.x, u.y, u.z or z))
				if not los then score = score * 0.65 end
				if (ranged or los) and (not best or score > best_score) then best, best_score = u, score end
			end
		end
	end
	return best
end

local function stuck_cost(hx, hy, x, y, now_t)
	local dirs = run.stuck_dirs
	if not dirs then return 0 end
	local a, t, c = math.atan(y - hy, x - hx), now_t or now(), 0
	for _, d in ipairs(dirs) do
		if t < d.until_t and math.abs(math.atan(math.sin(a - d.a), math.cos(a - d.a))) < math.rad(45) then c = c + (d.penalty or 4) end
	end
	return c
end

local function best_spot(hx, hy, z, units, margin, goal, pull, ally, recovering)
	local t = now()
	local pushing = goal ~= nil and (pull or 0) >= 0.8
	local unknown_pen = pushing and 0.08 or 0.6
	local has_goal = goal ~= nil
	local gx, gy = has_goal and goal.x or 0, has_goal and goal.y or 0
	local gscale = has_goal and ((pull or 0) / 150) or 0
	local near_u = units
	if #units > 16 then
		near_u = {}
		local lim2 = 1650 * 1650
		for i = 1, #units do
			local u = units[i]
			local ux, uy = u.x - hx, u.y - hy
			if ux * ux + uy * uy <= lim2 then near_u[#near_u + 1] = u end
		end
	end
	local cx, cy, cw = 0, 0, 0
	for i = 1, #near_u do
		local u = near_u[i]
		local th = u.threat or 0
		local ux, uy = u.x - hx, u.y - hy
		if th > 0 and ux * ux + uy * uy < 810000 then
			cx, cy, cw = cx + u.x * th, cy + u.y * th, cw + th
		end
	end
	if cw > 0 then cx, cy = cx / cw, cy / cw end
	local hug_k = cw > 0 and (pushing and 0.7 or 1.2) or 0.3
	local here_ad = ally and fight.dist(hx, hy, ally.x, ally.y) or 0
	local use_ally = ally ~= nil and here_ad > 500
	local here_td = cw > 0 and fight.dist(hx, hy, cx, cy) or 0
	local n_ring = #RING
	local rcos, rsin = RING.cos, RING.sin
	local lanes, lane_sum = {}, 0
	for i = 1, n_ring do
		lanes[i] = lane_cost(hx, hy, z, RING[i], near_u, pushing, rcos[i], rsin[i], t)
		lane_sum = lane_sum + lanes[i]
	end
	local shape = run.party_t == t and not recovering and not pushing and run.party_shape or nil
	if shape and cw > 0 and shape.my_role == "TANK_AURA" then shape = nil end
	local LANE = 0.25
	local here_gc = has_goal and (gscale * fight.dist(hx, hy, gx, gy)) or 0
	local here = spot_cost(hx, hy, near_u, margin, nil, 0, 0) + LANE * lane_sum / n_ring + here_gc + closed_cost(hx, hy, z, pushing, t)
		+ hug_k * hug_cost(hx, hy, z, t) + (shape and TEAM.formation_cost(shape, hx, hy) * 0.6 or 0)
	local best_x, best_y, best_c = hx, hy, here
	local move_x, move_y, move_c
	local mv_prev = run.mv
	local mv_a = (mv_prev and (t - (mv_prev.t or 0)) < 1.6) and mv_prev.a or nil
	local alt_x, alt_y, alt_c
	local radii = {170, 340, 520}
	for i = 1, n_ring do
		local ca, sa = rcos[i], rsin[i]
		local lcost = LANE * lanes[i]
		local ray_a = RING[i]
		local mom_pen = 0
		if mv_a then
			local da = math.abs(math.atan(math.sin(ray_a - mv_a), math.cos(ray_a - mv_a)))
			if da < 1.05 then mom_pen = -0.55 elseif da > 2.15 then mom_pen = 0.70 end
		end
		local px, py = hx, hy
		for ri = 1, 3 do
			local r = radii[ri]
			local x, y = hx + ca * r, hy + sa * r
			if not walkable(x, y, z, px, py, t) then break end
			px, py = x, y
			local gc = has_goal and (gscale * fight.dist(x, y, gx, gy)) or 0
			local stuck = stuck_cost(hx, hy, x, y, t)
			local dir_bias = (not pushing) and (mom_pen * 0.45) or 0
			local c = spot_cost(x, y, near_u, margin, nil, 0, 0) + r / 600 + lcost + gc + stuck
				+ closed_cost(x, y, z, pushing, t) + (known_ground(x, y) and 0 or unknown_pen)
				+ hug_k * hug_cost(x, y, z, t) + (shape and TEAM.formation_cost(shape, x, y) * 0.6 or 0) + dir_bias
			if use_ally then
				local ab = 0.9 * math.min(0, fight.dist(x, y, ally.x, ally.y) - here_ad) / 520
				if ab < 0 and not (cw > 0 and fight.dist(x, y, cx, cy) < here_td - 15) then c = c + ab end
			end
			if c < best_c then best_x, best_y, best_c = x, y, c end
			local mc = c - dir_bias + mom_pen - (ri >= 2 and 0.22 or 0)
			if not move_c or mc < move_c then move_x, move_y, move_c = x, y, mc end
			if recovering and stuck == 0 and (not alt_c or c < alt_c) then alt_x, alt_y, alt_c = x, y, c end
		end
	end
	if alt_c and alt_c <= here + 3 then return alt_x, alt_y, here, alt_c, alt_x, alt_y end
	local spot = run.spot
	if spot and t < spot.until_t and fight.dist(hx, hy, spot.x, spot.y) > 60 and walkable(spot.x, spot.y, z, hx, hy, t) then
		local pulls_back = has_goal and (pull or 0) >= 2.2
			and fight.dist(spot.x, spot.y, gx, gy) > fight.dist(hx, hy, gx, gy) + 40
		if not pulls_back then
			local a = math.atan(spot.y - hy, spot.x - hx)
			local gc = has_goal and (gscale * fight.dist(spot.x, spot.y, gx, gy)) or 0
			local c = spot_cost(spot.x, spot.y, near_u, margin, nil, 0, 0) + LANE * lane_cost(hx, hy, z, a, near_u, pushing, nil, nil, t) + gc
				+ stuck_cost(hx, hy, spot.x, spot.y, t) + closed_cost(spot.x, spot.y, z, pushing, t)
				+ hug_k * hug_cost(spot.x, spot.y, z, t) + (shape and TEAM.formation_cost(shape, spot.x, spot.y) * 0.6 or 0)
			if use_ally then
				local ab = 0.9 * math.min(0, fight.dist(spot.x, spot.y, ally.x, ally.y) - here_ad) / 520
				if ab < 0 and not (cw > 0 and fight.dist(spot.x, spot.y, cx, cy) < here_td - 15) then c = c + ab end
			end
			if c <= best_c + 0.25 then best_x, best_y, best_c = spot.x, spot.y, c end
		end
	end
	return best_x, best_y, here, best_c, move_x, move_y
end

local function boss_dump(hero)
	local t = now()
	local kind = run.encounter or "boss"
	local key = tostring(kind)
	if run.bdump_enc == key and not (ui.debug and ui.debug:Get()) then return end
	if run.bdump_enc == key and t < (run.bdump_next or 0) then return end
	run.bdump_enc = key
	run.bdump_next = t + 5
	local pos = Entity.GetAbsOrigin(hero)
	Log.Write(string.format("[bdump] %s pos=(%.0f,%.0f,%.0f)", tostring(kind), pos.x, pos.y, pos.z or 0))
	local n_ent = 0
	for _, e in ipairs(fight.entities()) do
		if e ~= hero then
			local ok_o, o = pcall(Entity.GetAbsOrigin, e)
			if ok_o and o then
				local d = (o - pos):Length2D()
				if d <= 2600 then
					local cn = "?"
					local ok_cn, cnv = pcall(Entity.GetClassName, e)
					if ok_cn and cnv then cn = cnv end
					local un = ""
					local ok_n, unv = pcall(NPC.GetUnitName, e)
					if ok_n and unv then un = unv end
					local mods = {}
					local ok_ms, ms = pcall(NPC.GetModifiers, e)
					if ok_ms and ms then
						for _, m in ipairs(ms) do
							local ok_mn, mn = pcall(Modifier.GetName, m)
							if ok_mn and mn and mn ~= "" then mods[#mods + 1] = mn end
						end
					end
					Log.Write(string.format("[bdump] %s d=%.0f pos=(%.0f,%.0f) unit=%s mods=%s",
						tostring(cn), d, o.x, o.y, tostring(un), table.concat(mods, ",")))
					n_ent = n_ent + 1
					if n_ent >= 70 then break end
				end
			end
		end
	end
	Log.Write(string.format("[bdump] end of %s survey (%d entities)", tostring(kind), n_ent))
end

local function ally_anchor(hero, hx, hy)
	local t = now()
	local c = run.ally_c
	if c and t >= c.t and t - c.t < 0.25 then return c.p, c.near end
	local sx, sy, n, near = 0, 0, 0, math.huge
	for _, u in ipairs(fight.heroes()) do
		if u ~= hero and Entity.IsAlive(u) and NPC.IsHero(u) and not NPC.IsIllusion(u) and Entity.IsSameTeam(hero, u) then
			local p = Entity.GetAbsOrigin(u)
			local du = fight.dist(hx, hy, p.x, p.y)
			if du < 2500 then sx, sy, n = sx + p.x, sy + p.y, n + 1 end
			if du < near then near = du end
		end
	end
	local p = n > 0 and {x = sx / n, y = sy / n} or nil
	run.ally_c = {t = t, p = p, near = near}
	return p, near
end

PILOT = {
	stat = {}, stat_n = 0, ELITE = "modifier_dark_carnival_elite_",
	BLINK_ITEMS = {item_blink = true, item_arcane_blink = true, item_swift_blink = true, item_overwhelming_blink = true},
	BLINK_SPELLS = {antimage_blink = true, queenofpain_blink = true, faceless_void_time_walk = true, void_spirit_astral_step = true, morphling_waveform = true},
	spell_ok = function() return true end,
}

function PILOT.unit_stat(npc, t)
	local key = Entity.GetIndex(npc)
	local s = PILOT.stat[key]
	if s and s.npc == npc and t >= s.at and t < s.until_t then return s end
	if PILOT.stat_n > 400 then PILOT.stat, PILOT.stat_n = {}, 0 end
	local lo = NPC.GetTrueDamage(npc) or 0
	local hi = NPC.GetTrueMaximumDamage(npc) or lo
	local ok_a, aps = pcall(NPC.GetAttacksPerSecond, npc)
	aps = (ok_a and type(aps) == "number" and aps > 0) and aps or 0.6
	local ok_p, ap = pcall(NPC.GetAttackAnimPoint, npc)
	local elite = false
	for _, m in ipairs(NPC.GetModifiers(npc) or {}) do
		local nm = Modifier.GetName(m) or ""
		if nm:sub(1, #PILOT.ELITE) == PILOT.ELITE then elite = true break end
	end
	if not PILOT.stat[key] then PILOT.stat_n = PILOT.stat_n + 1 end
	s = {
		npc = npc, dmg = (lo + hi) * 0.5, aps = aps, ap = (ok_p and type(ap) == "number") and ap or 0.4,
		rng = (NPC.GetAttackRange(npc) or 150) + (NPC.GetAttackRangeBonus(npc) or 0),
		ms = math.max(150, NPC.GetMoveSpeed(npc) or 300), elite = elite, at = t, until_t = t + 0.75,
	}
	PILOT.stat[key] = s
	return s
end

function PILOT.loaded(hero)
	return Engine.IsInGame() and Engine.GetLevelNameShort() == "camp" and hero and Entities.Contains(hero)
end

function PILOT.visible(u)
	return u.visible ~= false and u.npc and Entities.Contains(u.npc) and Entity.IsAlive(u.npc)
end

function PILOT.attack_target(npc)
	if not NPC.GetAttackTarget then return end
	local ok, target = pcall(NPC.GetAttackTarget, npc)
	if ok and target and Entities.Contains(target) and Entity.IsEntity(target) then return target end
end

function PILOT.team(hero, hx, hy, t)
	if not PILOT.loaded(hero) then return {list = {}, dps = 0} end
	local tm = PILOT.team_c
	if tm and not fight.brawl and tm.hero == hero and t >= tm.at and t < tm.until_t then
		local valid = true
		for _, a in ipairs(tm.list) do
			if not Entities.Contains(a.npc) or not Entity.IsAlive(a.npc) or not NPC.IsAttacking(a.npc)
				or a.target ~= PILOT.attack_target(a.npc) then valid = false break end
		end
		if valid then
			return tm
		end
	end
	local me = PILOT.unit_stat(hero, t)
	tm = {hero = hero, list = {}, dps = 0, at = t, until_t = t + 0.25,
		hull = NPC.GetHullRadius(hero) or 24, arm = NPC.GetArmorDamageMultiplier(hero) or 1,
		hit = math.max(1, me.dmg), aps = me.aps, rng = me.rng, ms = me.ms, cap = (Entity.GetMaxHealth(hero) or 4000) * 0.25}
	if fight.brawl then return tm end
	local ok_r, allies = pcall(Heroes.InRadius, Vector(hx, hy, 0), 1200, Entity.GetTeamNum(hero), Enum.TeamType.TEAM_FRIEND, true, true)
	if ok_r and type(allies) == "table" then
		for _, a in ipairs(allies) do
			if a ~= hero and Entities.Contains(a) and Entity.IsAlive(a) and not Entity.IsDormant(a)
				and not NPC.IsIllusion(a) and NPC.IsAttacking(a) then
				local pos, s = Entity.GetAbsOrigin(a), PILOT.unit_stat(a, t)
				local dps = math.max(0, s.dmg * s.aps)
				tm.list[#tm.list + 1] = {npc = a, target = PILOT.attack_target(a), x = pos.x, y = pos.y,
					hull = NPC.GetHullRadius(a) or 24, rng = s.rng, dps = dps}
				tm.dps = tm.dps + dps
			end
		end
	end
	PILOT.team_c = tm
	return tm
end

function PILOT.share(tm, u, s, my_gap)
	if #tm.list == 0 then return 1, 0 end
	local target = PILOT.attack_target(u.npc)
	local share, support = 1, 0
	local mine = 1 / (1 + math.max(0, my_gap) / 150)
	local sum = mine
	for _, a in ipairs(tm.list) do
		local gap = fight.dist(a.x, a.y, u.x, u.y) - (u.hull or 24) - a.hull
		local helping = gap <= a.rng and (not a.target or a.target == u.npc)
		if helping then support = support + a.dps * (a.target and 0.65 or 0.3) end
		if gap <= s.rng then
			if target == a.npc then
				share = 0.55
			elseif not target then
				sum = sum + 1
			end
		end
	end
	if not target then
		share = math.max(0.3, mine / sum)
	end
	return share, support
end

function PILOT.pressure(tm, u, d, t)
	local s = PILOT.unit_stat(u.npc, t)
	local gap = d - s.rng - (u.hull or 24) - tm.hull
	local reach = math.max(0, gap) / s.ms
	local share, support = PILOT.share(tm, u, s, gap)
	local dps = math.min(s.dmg * s.aps * tm.arm * (s.elite and 1.35 or 1) * share, (tm.cap or 1000))
	if reach + math.min(s.ap, 1) > 1.5 then dps = 0 end
	return dps, reach, support
end

function PILOT.egg_guard(hero, t)
	local g = run.egg_g
	if g and g.t == t then return g.on end
	local on = false
	if hp_frac(hero) < 0.39 then
		local p = Entity.GetAbsOrigin(hero)
		for _, e in ipairs(fight.enemies(hero, p, 770)) do
			if not (e.decoy or e.prio_destroy) and e.visible ~= false and not (e.name or ""):find("broodmother_egg", 1, true)
				and (e.x - p.x) ^ 2 + (e.y - p.y) ^ 2 < (e.big and 770 or 585) ^ 2 then on = true break end
		end
	end
	run.egg_g = {t = t, on = on}
	return on
end

function PILOT.room_prio(tm, u, d, t, priority)
	local nm = u.name or ""
	local hero = tm.hero
	local sw = run.swing
	local cur = (sw and sw.target == u.npc) or run.focus == u.npc
	local inside = d <= (tm.rng or 150) + (u.hull or 24) + (tm.hull or 24) - 8
	if nm == "npc_dota_pugna_nether_ward" or nm:find("warcry_orbit_shield", 1, true) then
		return priority + (inside and 0.4 or 0) + (cur and 0.3 or 0) - math.min(8, u.hp or 0) * 0.02
	end
	if nm:find("ice_spire", 1, true) then
		local mx = math.max(1, Entity.GetMaxHealth(u.npc) or 1)
		return priority + (1 - math.min(mx, u.hp or mx) / mx) * 0.6 + (cur and 0.3 or 0)
	end
	if not hero then return priority end
	if nm:find("broodmother_egg", 1, true) and ui.ported_extra:Get() and PILOT.egg_guard(hero, t) then
		if run.focus == u.npc then run.focus = nil end
		return -1
	end
	if priority < 3.5 and not u.prio_destroy and not u.decoy and NPC.HasModifier(hero, "modifier_item_dark_carnival_relic_mark")
		and NPC.HasModifier(u.npc, "modifier_item_dark_carnival_relic_mark_debuff") and d - (tm.rng or 150) - (u.hull or 24) <= 240 then
		return 3.5
	end
	return priority
end

function PILOT.rank(tm, u, d, dps, reach, support, t, boss_on)
	local mult = math.max(0.1, NPC.GetArmorDamageMultiplier(u.npc) or 1)
	local hp = u.hp or Entity.GetHealth(u.npc) or 0
	local own = tm.hit * tm.aps
	local extra = math.min(support, own * 0.15)
	local ttk = math.max(tm.hit, hp / mult) / (own + extra)
	local value = (1 + dps / (1 + reach)) / (ttk * (1 + d / 3000))
	if dps > 0 and reach == 0 and NPC.IsAttacking(u.npc) then
		local target = PILOT.attack_target(u.npc)
		if not target or target == tm.hero then value = value * (target and 1.4 or 1.25) end
	end
	if u.caster or u.ranged then value = value * 1.12 end
	if u.npc == run.focus then value = value * 1.18 end
	local priority = u.prio_destroy and 4 or u.hero and 3 or u.big and spot.is_boss_unit(u.name, u.npc) and 2 or u.big and boss_on and 1 or (u.name or ""):find("pie_catapult", 1, true) and 2 or (u.name or ""):find("death_prophet", 1, true) and 2 or 0
	priority = PILOT.room_prio(tm, u, d, t, priority)
	return priority + value / (1 + value), ttk
end

function PILOT.coffin_ok(hero, hx, hy, box, units, t)
	if not box or not ui.save_coffins or not ui.save_coffins:Get() then return false end
	if not box.npc or not Entities.Contains(box.npc) or not Entity.IsAlive(box.npc) then return false end
	local d = fight.dist(hx, hy, box.x, box.y)
	if d > 1200 then return false end
	local bn = spot.boss
	for _, u in ipairs(units or {}) do
		if u.big and u.npc and spot.is_boss_unit(u.name, u.npc) then bn = u.npc break end
	end
	local bf = 1
	if bn and Entities.Contains(bn) and Entity.IsAlive(bn) then
		bf = (Entity.GetHealth(bn) or 0) / math.max(1, Entity.GetMaxHealth(bn) or 1)
		if bf <= 0.5 then return false end
	end
	local hp = Entity.GetHealth(box.npc) or box.hp or 0
	local me = PILOT.unit_stat(hero, t)
	local rate = me.dmg * me.aps * math.max(0.1, NPC.GetArmorDamageMultiplier(box.npc) or 1) * 0.85
	local ch = run.coffin_hp
	if not ch or ch.npc ~= box.npc or t - ch.t > 4 or t < ch.t then
		run.coffin_hp = {npc = box.npc, hp = hp, t = t}
	elseif t - ch.t >= 0.5 then
		ch.rate = ch.hp > hp and (ch.hp - hp) / (t - ch.t) or nil
		ch.hp, ch.t = hp, t
	end
	if run.coffin_hp.rate then rate = math.max(rate, run.coffin_hp.rate) end
	local walk = math.max(0, d - 250) / math.max(150, NPC.GetMoveSpeed(hero) or 300)
	local secs = hp / math.max(1, rate) + walk
	local ok = secs <= 8
	run.jl("j_coffin", 2, string.format("hp %.0f d %.0f boss %.2f rate %.0f t %.1f ok %s", hp, d, bf, rate, secs, tostring(ok)))
	return ok
end

function PILOT.yielding(t)
	return t < (shared.dodge_until or 0) or t < (shared.cog_until or 0)
end

function spot.boss_orbit_spot(b, hx, hy, z, units, buffer, range, ranged, t, ready)
	if not Engine.IsInGame() or Engine.GetLevelNameShort() ~= "camp" or not b or not b.npc
		or not Entities.Contains(b.npc) or not Entity.IsEntity(b.npc) or not fight.hittable(b.npc) then return end
	local cog = (b.name or ""):find("cogliacci", 1, true) ~= nil
	local state = run.boss_orbit
	if state and state.npc == b.npc and t >= state.t and t - state.t < (ready and 0.45 or 0.16) then
		return nil, nil, not ready
	end
	local dir = state and state.npc == b.npc and state.dir or 1
	local reach = range + (b.hull or 24)
	local radius = math.min(reach - 12, ranged and range * 0.94 or range + 10)
	if radius < 60 then return end
	local dx, dy = hx - b.x, hy - b.y
	local dist = math.sqrt(dx * dx + dy * dy)
	if not ranged then radius = math.max(radius, math.min(dist, reach)) end
	local fx, fy = 0, 0
	local ok, rot = pcall(Entity.GetRotation, b.npc)
	if ok and rot then
		local valid, v = pcall(rot.GetForward, rot)
		if valid and v then
			local len = math.sqrt(v.x * v.x + v.y * v.y)
			if len > 0.001 then fx, fy = v.x / len, v.y / len end
		end
	end
	local bx, by = b.x, b.y
	if ranged and not b.ranged and fight.motion then
		local _, _, vx, vy = fight.motion(b.npc, nil, t)
		bx, by = bx + (vx or 0) * 0.45, by + (vy or 0) * 0.45
	end
	local close = ranged and (cog or not b.ranged) and math.min(dist, fight.dist(hx, hy, bx, by))
		< (cog and radius * 0.72 or math.min(radius - 35, math.max(330, b.reach or 0)))
	local front = dx * fx + dy * fy > 0.57 * dist
	if ready and not close and (ranged or not front or cog) then return end
	if ready and close and ranged and not cog then
		local me = Heroes.GetLocal()
		local mh = me and Entity.GetMaxHealth(me) or 0
		if mh > 0 and (Entity.GetHealth(me) or 0) / mh >= 0.5 then return end
	end
	local ring = spot.active and spot.best and ui.spotlight and ui.spotlight:Get()
	if ranged and not close and not front and dist <= reach and not (ring and not spot.point_inside(hx, hy, 35))
		and not (cog and spot.in_hook({x = hx, y = hy}, t, 40)) and not (shared.danger_at and (shared.danger_at(hx, hy) or 0) > 0) then
		return nil, nil, not ready
	end
	local function score(x, y)
		local d = fight.dist(x, y, b.x, b.y)
		local dot = ((x - b.x) * fx + (y - b.y) * fy) / math.max(1, d)
		local gap = math.min(d, fight.dist(x, y, bx, by))
		return spot_cost(x, y, units, (buffer or 0) * 0.65, nil, 0, 0)
			+ math.abs(radius - d) / 180 + math.max(0, radius - gap - 35) / 65
			+ (ranged and 1.8 or 3.4) * math.max(0, dot - 0.57) / 0.43
			- (dot < -0.34 and 0.6 or 0)
	end
	local angle = math.atan(dy, dx)
	local best, ox, oy, side = score(hx, hy)
	for _, turn in ipairs({0.55, -0.55, 0.95, -0.95, 0.30, -0.30, 1.35, -1.35, 0}) do
		local a = angle + turn * dir
		local sx, sy = radius * math.cos(a) - dx, radius * math.sin(a) - dy
		local step = math.sqrt(sx * sx + sy * sy)
		if step >= 70 then
			local k = math.min(1, (close and 380 or 280) / step)
			local x, y = hx + sx * k, hy + sy * k
			local safe = not cog or (not spot.in_hook({x = x, y = y}, t, 40)
				and fight.dist(x, y, b.x, b.y) >= math.min(dist, radius) * 0.84)
			if safe and (not ring or spot.point_inside(x, y, 35)) and walkable(x, y, z, hx, hy, t) then
				local cost = score(x, y) + stuck_cost(hx, hy, x, y, t)
				if cog then
					cost = cost + 0.32 + step / 1800
				elseif turn > 0 then cost = cost - 0.2 end
				if cost < best then
					best, ox, oy, side = cost, x, y, turn < 0 and -dir or dir
				end
			end
		end
	end
	if ox then run.boss_orbit = {npc = b.npc, dir = side, t = t} end
	return ox, oy
end

local function combat_step(hero, units, goal, pull, anchor, goal_final, exit_rush, door_left, retreat_hint)
	if not PILOT.loaded(hero) or not Entity.IsAlive(hero) then return true end
	local t = now()
	if PILOT.yielding(t) or t < (run.next_order or 0) then return true end
	local after_dodge = run.task == "dodge_ext" or run.task == "dodge_manual" or run.task == "dodge"
	local valid
	for i, u in ipairs(units) do
		local ok, present = false, false
		if u.npc then ok, present = pcall(Entities.Contains, u.npc) end
		if not ok or not present then
			valid = valid or {table.unpack(units, 1, i - 1)}
		elseif valid then
			valid[#valid + 1] = u
		end
	end
	units = valid or units
	if #units == 0 then return false end
	local pos = Entity.GetAbsOrigin(hero)
	local enc_b = (run.encounter or ""):lower()
	if (ui.debug and ui.debug:Get()) then
		if enc_b:find("boss", 1, true) or enc_b:find("king", 1, true) or enc_b:find("ringmaster", 1, true)
			or enc_b:find("cogliacci", 1, true) or enc_b:find("puppet", 1, true)
			or wants("DefeatBoss") or (spot.boss ~= nil) then
			boss_dump(hero)
		end
	end
	local hx, hy = pos.x, pos.y
	if not exit_rush and spot.active and spot.best and ui.spotlight and ui.spotlight:Get()
		and not spot.point_inside(hx, hy, 40) then
		local sl = spot.best
		local sm = run.spot_mv
		local px, py = hx, hy
		if sm and t < (sm.rot_until or 0) then
			local ra = math.atan(hy - sl.y, hx - sl.x) + sm.rot * math.pi / 2
			px, py = sl.x + math.cos(ra) * sl.r * 0.5, sl.y + math.sin(ra) * sl.r * 0.5
		end
		local dest = spot.safe_point_in(sl, px, py, pos.z, t)
		if sm and t - sm.t > 2 then
			sm.x, sm.y, sm.t = hx, hy, t
		elseif sm and t - sm.t >= 0.8 then
			if fight.dist(hx, hy, sm.x, sm.y) < 60 and t >= (sm.rot_until or 0) then
				sm.rot = (sm.rot or 0) % 3 + 1
				sm.rot_until = t + 2
				log("spotlight stuck, rotating", tostring(sm.rot), string.format("me %.0f,%.0f d %.0f r %.0f", hx, hy, fight.dist(hx, hy, sl.x, sl.y), sl.r or 0))
			end
			sm.x, sm.y, sm.t = hx, hy, t
		elseif not sm then
			run.spot_mv = {x = hx, y = hy, t = t, rot = 0}
		end
		if dest and (dest - pos):Length2D() > 55 then
			run.jl("j_spot", 1.0, string.format("me %.0f,%.0f d %.0f r %.0f", hx, hy, fight.dist(hx, hy, sl.x, sl.y), sl.r or 0))
			set_task("spotlight_in")
			run.swing = nil
			run.spot = nil
			local dv = Vector(dest.x, dest.y, pos.z)
			order(ORDER.DOTA_UNIT_ORDER_MOVE_TO_POSITION, nil, dv)
			run.last_move = {pos = dv, attack = false, until_t = t + 1}
			return true
		end
	end
	local hp = hp_frac(hero)
	local ranged = NPC.IsRanged(hero)
	local careful = DC_COMBAT.careful() == true
	run.standoff = ranged
	local range = (NPC.GetAttackRange(hero) or 150) + (NPC.GetAttackRangeBonus(hero) or 0) + (NPC.GetHullRadius(hero) or 24)
	size_up(units, hero)
	local ally = ally_anchor(hero, hx, hy)
	run.party_shape, run.party_t = nil, t
	if ally and not fight.brawl and not exit_rush and not spot.active and hp > 0.4 then
		run.party_shape = TEAM.formation(hero, units)
	end
	local ally_a = ally and fight.dist(hx, hy, ally.x, ally.y) > 500 and math.atan(ally.y - hy, ally.x - hx) or nil
	local cur_tk = run.task
	if exit_rush then
		set_task("backstage")
	elseif goal then
		if cur_tk ~= "evade" and cur_tk ~= "breakout" and cur_tk ~= "kite" and cur_tk ~= "cornered" then
			set_task("to_exit")
		end
	elseif (cur_tk ~= "boss" and cur_tk ~= "breakout" and cur_tk ~= "evade" and cur_tk ~= "kite" and cur_tk ~= "retreat" and cur_tk ~= "cornered" and cur_tk ~= "approach" and cur_tk ~= "hold" and cur_tk ~= "pickup" and cur_tk ~= "reposition")
		or ((cur_tk == "kite" or cur_tk == "evade" or cur_tk == "retreat" or cur_tk == "breakout") and NPC.IsAttacking(hero)) then
		set_task("fight")
	end
	local steer_goal = goal or (anchor and (pull or 0) >= 0.75 and anchor) or nil
	if steer_goal then shared.goal = {x = steer_goal.x, y = steer_goal.y, until_t = t + 2} end
	if not goal then run.goal_stuck = nil end

	local mv = run.mv
	if after_dodge then run.mv, mv = nil, nil elseif plates.recheck_escape(hero, hx, hy, t) then mv = nil end
	if mv and t - mv.t > 0.65 then
		if fight.dist(hx, hy, mv.x, mv.y) < 45 and (ext.foreign_t or -99) < mv.t and not hero_restricted(hero) and not NPC.HasModifier(hero, "modifier_axe_berserkers_call") and not NPC.HasModifier(hero, "modifier_legion_commander_duel") and not (run.last_cast_t and run.last_cast_t > mv.t and run.last_cast_t <= t) then
			local cx, cy = hx + math.cos(mv.a) * 90, hy + math.sin(mv.a) * 90
			local bodies = false
			for _, u in ipairs(units) do
				if fight.dist(cx, cy, u.x, u.y) < 160 then bodies = true break end
			end
			local dirs = {}
			for _, d in ipairs(run.stuck_dirs or {}) do
				if t < d.until_t then dirs[#dirs + 1] = d end
			end
			dirs[#dirs + 1] = {a = mv.a, until_t = t + (bodies and 2.5 or 6)}
			run.stuck_dirs = dirs
			local walls = {}
			for _, w in ipairs(run.walls or {}) do
				if t < w.until_t and #walls < 80 then walls[#walls + 1] = w end
			end
			local keep = t + (bodies and 10 or 45)
			walls[#walls + 1] = {x = cx, y = cy, until_t = keep}
			if not bodies then
				learn_wall_cell(cx, cy, 35)
				learn_wall_cell(hx + math.cos(mv.a + 0.52) * 85, hy + math.sin(mv.a + 0.52) * 85, 30)
				learn_wall_cell(hx + math.cos(mv.a - 0.52) * 85, hy + math.sin(mv.a - 0.52) * 85, 30)
			else
				run.body_trapped_until = t + 2.0
				run.body_trapped_pos = {x = hx, y = hy}
			end
			run.walls = walls
			run.spot = nil
			log("stuck going", string.format("%.0f%s", math.deg(mv.a), bodies and " (bodies)" or " (wall)"))
		end
		run.mv = nil
	end

	local target = (not (goal or exit_rush or fight.brawl or wants("DefeatBoss") or spot.active) and ui.ported_extra:Get() and ext.elite_finish(hero, units, pos, range))
		or target_in_range(hero, units, hx, hy, range, pos.z, goal or exit_rush)
	local boss_tgt, boss_chase, target_ir = nil, nil, target
	for _, u in ipairs(units) do
		if u.big and PILOT.visible(u) and spot.is_boss_unit(u.name, u.npc) then boss_tgt = u; break end
	end
	local cog_add
	run.coffin_tgt = nil
	for _, u in ipairs(units) do
		if u.decoy and (u.name or ""):find("summon_box", 1, true) and PILOT.visible(u) and t >= (run.boss_block_until or 0) and not spot.is_bad_target(u.npc, t) then
			local touch = false
			for _, m in ipairs(units) do
				if not m.decoy and not m.ranged and fight.dist(hx, hy, m.x, m.y) < (m.reach or 150) + 95 then touch = true break end
			end
			if not goal and not exit_rush and not run.survive_boss and hp >= 0.45 and not touch and not fight.brawl and not PILOT.yielding(t) and PILOT.coffin_ok(hero, hx, hy, u, units, t) then
				run.coffin_tgt = u
				if fight.dist(hx, hy, u.x, u.y) <= range + (u.hull or 24) then target, target_ir = u, u
				else target, boss_chase = nil, u end
				break
			end
		end
	end
	local cog = boss_tgt and (boss_tgt.name or ""):find("cogliacci", 1, true)
	if cog and not goal and not exit_rush and not run.survive_boss and t >= (run.cog_wheels_until or 0)
		and not run.coffin_tgt and not (target and target.prio_destroy) then
		local best = 0
		for _, u in ipairs(units) do
			if u ~= boss_tgt and not u.big and not u.decoy and PILOT.visible(u) and fight.hittable(u.npc) then
				local d = fight.dist(hx, hy, u.x, u.y)
				local hits = u.hits_to_kill or math.huge
				if d <= range + (u.hull or 24) and (hits <= 2 or (d < 300 and d <= (u.reach or 150) + 55))
					and (d <= 185 or clear_line(pos, Vector(u.x, u.y, u.z or pos.z))) then
					local score = (hits <= 2 and 2 or 0) + (u.threat or 0) + 1 / (1 + d)
					if score > best then target, target_ir, best, cog_add = u, u, score, true end
				end
			end
		end
		if best == 0 and hp >= 0.45 and fight.dist(hx, hy, boss_tgt.x, boss_tgt.y) <= range + (boss_tgt.hull or 24)
			and fight.hittable(boss_tgt.npc) and (ranged or clear_line(pos, Vector(boss_tgt.x, boss_tgt.y, boss_tgt.z or pos.z))) then
			target, target_ir = boss_tgt, boss_tgt
		end
	end
	if boss_tgt and target ~= boss_tgt and not run.coffin_tgt then
		local adds_in = 0
		if target and fight.dist(hx, hy, boss_tgt.x, boss_tgt.y) > range + (boss_tgt.hull or 24) + 400 then
			for _, u in ipairs(units) do
				if u ~= boss_tgt and not u.big and not u.decoy and PILOT.visible(u) and fight.dist(hx, hy, u.x, u.y) <= range + (u.hull or 24) then adds_in = adds_in + 1 end
			end
		end
		local why = (target and target.prio_destroy) and "prio" or cog_add and "add" or adds_in >= 3 and "adds" or goal and "goal" or exit_rush and "rush" or run.survive_boss and "survive"
			or hp < 0.45 and "hp" or not spot.is_reachable(pos, boss_tgt) and "unreach"
			or t < (run.boss_block_until or 0) and "block" or not PILOT.visible(boss_tgt) and "vis"
			or spot.is_bad_target(boss_tgt.npc, t) and "bad" or fight.dist(hx, hy, boss_tgt.x, boss_tgt.y) > 2400 and "far" or nil
		if not why then
			boss_chase = boss_tgt
			if target then
				run.jl("j_boss_pri", 2, string.format("%s over %s hp %.2f n %d", (NPC.GetUnitName(boss_tgt.npc) or "?"):gsub("^npc_dota_", ""),
					(NPC.GetUnitName(target.npc) or "?"):gsub("^npc_dota_", ""), hp, #units))
			end
			target = nil
		else
			run.jl("j_boss_gate", 2, why, string.format("hp %.2f n %d", hp, #units))
		end
	end
	local nearest = fight.nearest(hx, hy, units)
	if nearest and nearest.decoy and nearest ~= run.coffin_tgt then
		local real = {}
		for _, u in ipairs(units) do
			if not u.decoy or u == run.coffin_tgt then real[#real + 1] = u end
		end
		nearest = fight.nearest(hx, hy, real) or (fight.dist(hx, hy, nearest.x, nearest.y) <= 1200 and nearest or nil)
	end
	if not boss_chase and not boss_tgt and not ranged and not goal and not exit_rush and hp >= 0.45 and t >= (run.boss_block_until or 0)
		and not (target and (target.hero or (target.name or ""):find("pie_catapult", 1, true))) then
		for _, u in ipairs(units) do
			if (u.name or ""):find("pie_catapult", 1, true) and PILOT.visible(u) and spot.is_reachable(pos, u)
				and not spot.is_bad_target(u.npc, t) and fight.dist(hx, hy, u.x, u.y) <= 1400 then
				boss_chase, target = u, nil
				break
			end
		end
	end
	local focus = target or boss_chase or nearest
	local pf = not goal and not boss_chase and ext.formation_focus(hero, units, pos, hp, t, exit_rush, range)
	if pf then
		focus = pf
		if fight.dist(hx, hy, pf.x, pf.y) <= range + (pf.hull or 24) + 20 then target = pf elseif not target then nearest = pf end
	end
	run.focus = focus and focus.npc
	if focus and focus.npc ~= run.j_focus then
		run.j_focus = focus.npc
		run.j_focus_nm = (NPC.GetUnitName(focus.npc) or "?"):gsub("^npc_dota_", "")
		run.jl("j_target", 0.3, run.j_focus_nm, string.format("hp %.0f d %.0f n %d", Entity.GetHealth(focus.npc) or 0, fight.dist(hx, hy, focus.x, focus.y), #units),
			target and "in_range" or "nearest", exit_rush and "rush" or (goal and "to_exit" or "fight"))
	end
	if focus then run.last_move = run.last_move or {} run.last_move.attack_target = focus.npc end
	if sustain(hero) then return true end
	local close_melee = 0
	for _, u in ipairs(units) do
		if not u.ranged and fight.dist(hx, hy, u.x, u.y) < u.reach + 95 then close_melee = close_melee + u.threat end
	end
	if run.body_trapped_pos and fight.dist(hx, hy, run.body_trapped_pos.x, run.body_trapped_pos.y) > 80 then
		run.body_trapped_until, run.body_trapped_pos = nil, nil
	end
	local stuck_bodies = run.body_trapped_until ~= nil and t < run.body_trapped_until and close_melee >= 1.8
	local is_rooted = NPC.HasState(hero, Enum.ModifierState.MODIFIER_STATE_ROOTED) == true
	local trapped = false
	local kiting_now = exit_rush or (hp < (careful and 0.72 or 0.64) and close_melee > 0) or close_melee > engage_limit(hero, hp) * (careful and 0.65 or 0.78) or t < (shared.kiting_until or 0)
	if kiting_now and not exit_rush and hp >= 0.35 and fight.aw_hold and fight.aw_hold(hero, units) and not (shared.danger_at and (shared.danger_at(hx, hy) or 0) > 0) then kiting_now = false end
	local cast_max_cp = exit_rush and 0.22 or ((kiting_now and close_melee >= 2.5 and hp < 0.50) and 0.28 or nil)
	local function attack_cast(cap)
		local mv = kiting_now or cap ~= nil
		return fight_step(hero, units, mv, true, {kiting = mv, max_cp = cap and math.min(cap, cast_max_cp or cap) or cast_max_cp, exit_rush = exit_rush, trapped = trapped, no_dash = trapped})
	end

	local spa, point = attack_interval(hero), attack_point(hero)
	local anim, swing = run.anim, run.swing
	local swinging = anim and t < anim.t + anim.point + 0.03
	if not swinging and type(ZHelpers) == "table" and type(ZHelpers.get_attack_phase_left_time) == "function" then
		local ok_zh, left = pcall(ZHelpers.get_attack_phase_left_time, hero)
		if ok_zh and type(left) == "number" and left > 0 and left < 1.5 then
			swinging = true
		end
	end
	local pending = swing and swing.in_range and (not anim or anim.t < swing.t) and t < swing.release
	local pending_attack = (swinging or pending) and hp > 0.2
	local ready = not anim or t >= anim.t + spa - 0.05

	local left = phase_left()
	local limit = engage_limit(hero, hp)
	local hlvl = NPC.GetCurrentLevel(hero) or 1
	local bold = careful and 0.98 or 1.24
	local has_sustain = (NPC.GetItem(hero, "item_bloodstone", true) ~= nil)
		or (NPC.GetItem(hero, "item_satanic", true) ~= nil)
		or (NPC.GetItem(hero, "item_voodoo_mask", true) ~= nil)
		or (NPC.GetItem(hero, "item_morbid_mask", true) ~= nil)
		or (NPC.GetItem(hero, "item_vladmir", true) ~= nil)
		or (NPC.GetItem(hero, "item_eternal_shroud", true) ~= nil)
		or (NPC.GetItem(hero, "item_crimson_guard", true) ~= nil)
	local boss_fight_mode = (wants("DefeatBoss") or spot.boss ~= nil or boss_tgt ~= nil) and not run.survive_boss and not exit_rush
	if boss_fight_mode then run.party_shape = nil end
	if boss_fight_mode and boss_tgt and not steer_goal then
		shared.goal = {x = boss_tgt.x, y = boss_tgt.y, until_t = t + 1.5}
	end
	local corridor_push = (not boss_fight_mode) and (left == nil) and (goal ~= nil) and hp >= (careful and 0.62 or 0)
	local melee_near, htk_sum, htk_n, close_big, creep_n = 0, 0, 0, 0, 0
	for _, u in ipairs(units) do
		local ud = fight.dist(hx, hy, u.x, u.y)
		if ud < 720 then
			if not u.ranged and ud < 640 then
				melee_near = melee_near + u.threat * (ud > 360 and 0.45 or 1.0)
			end
			if (u.big or u.hero) and ud < 460 then close_big = close_big + 1 end
			if not u.big and not u.hero then
				if ud < 560 then creep_n = creep_n + 1 end
				if u.hits_to_kill then
					htk_sum = htk_sum + math.min(u.hits_to_kill, 20)
					htk_n = htk_n + 1
				end
			end
		end
	end
	local avg_htk = htk_n > 0 and (htk_sum / htk_n) or 9
	local round_n = shared.round_num
	local early_stage = (round_n == nil) or (round_n <= 4)
	local pack_over = melee_near > limit * 2.05
		or (creep_n >= 9 and melee_near > limit * 1.35 and hp < 0.85)
	local easy_pack = (not boss_fight_mode) and close_big == 0 and hp >= (careful and 0.64 or 0.56) and not pack_over
		and (avg_htk <= (careful and 3.4 or 4.5) or (hlvl <= 10 and hp >= 0.62) or (corridor_push and hp >= 0.64 and avg_htk <= 6.5)
			or (early_stage and avg_htk <= 6.0 and creep_n >= 2))

	local buffer
	if ranged then
		if easy_pack then
			buffer = 22 + 95 * (1 - hp)
		elseif hp >= 0.72 then
			buffer = 38 + 160 * (1 - hp)
		else
			buffer = 60 + 220 * (1 - hp)
		end
	elseif hp < 0.3 then
		buffer = 140
	end
	if careful and buffer then buffer = buffer + 45 end
	if buffer and not fight.brawl and ui.exp_tactics and ui.exp_tactics:Get() then buffer = buffer * ext.diff_cfg().buffer end
	local adjacent = 0
	for _, u in ipairs(units) do
		if not u.ranged and fight.dist(hx, hy, u.x, u.y) < u.reach + 30 then adjacent = adjacent + u.threat end
	end
	local tank = not ranged and Entity.GetMaxHealth(hero) >= 1400
	local runs = not tank or hp < 0.35
	if not ranged and not tank and hp < 0.52 and not easy_pack and melee_near > limit * 1.8 * bold then
		buffer = math.max(buffer or 0, 85)
	end
	local late_crowd = (not boss_fight_mode) and (not easy_pack) and left ~= nil and left < 16
		and hp < (careful and 0.78 or 0.68) and melee_near > limit * (careful and 2.0 or 2.4) * bold
	local overwhelm = melee_near > limit * ((boss_fight_mode and (careful and 5.2 or 6.8)) or (careful and 3.6 or 4.6)) * bold
		and (hp < (careful and 0.78 or 0.72) or adjacent >= limit * 0.85)
	local evade = (runs and (overwhelm or late_crowd)) or run.survive_boss
	if evade then buffer = math.max(buffer or 0, 180 + 150 * (1 - hp)) end
	local pinched = (adjacent >= (careful and 1.4 or 1.6) and hp < (careful and 0.58 or 0.52)) or (adjacent >= (careful and 2.1 or 2.3) and hp < (careful and 0.78 or 0.72)) or (close_melee > limit * 1.05 and hp < 0.30)
	if pinched then
		buffer = math.max(buffer or 0, 235 + 165 * (1 - hp))
		shared.kiting_until = t + 0.5
	end
	if exit_rush and buffer then
		if hp < 0.30 then
			buffer = buffer * 1.15
		else
			buffer = buffer * (hp > 0.45 and 0.48 or 0.68)
		end
	elseif boss_fight_mode and buffer then
		buffer = buffer * ((hp < 0.45) and (careful and 0.85 or 0.75) or (careful and 0.78 or 0.55))
	elseif corridor_push and buffer and hp >= 0.58 then
		buffer = buffer * 0.65
	end
	local threatened = 0
	if buffer then
		for _, u in ipairs(units) do
			local d = fight.dist(hx, hy, u.x, u.y)
			local big_pad = (u.big and (boss_fight_mode and hp >= 0.40 and 20 or 80) or 0)
			if not u.ranged and d < u.reach + buffer + big_pad then
				threatened = threatened + u.threat
			elseif ranged and (u.caster or u.threat >= 2) and d < u.reach then
				threatened = threatened + u.threat * 0.5
			end
		end
	end
	local pump = (fight.brawl and hp >= 0.55)
		or (boss_fight_mode and hp >= (careful and 0.45 or 0.28)
			and (Entity.GetHealth(hero) or 0) > 1.6 * ((t - (run.burst_t or -99) < 10) and (run.burst_v or 0) or 0))
	local pump_target = target
	if pump_target and pump_target.decoy and boss_tgt and pump_target ~= run.coffin_tgt then pump_target = boss_tgt end
	local boss_near = false
	if ranged then
		for _, u in ipairs(units) do
			if u.big and not u.ranged and fight.dist(hx, hy, u.x, u.y) < u.reach + 20 then boss_near = true break end
		end
	end
	run.dbg = string.format("n %d tgt %s near %.0f threat %.1f %s pack %d htk %.1f %s", #units,
		target and NPC.GetUnitName(target.npc):gsub("^npc_dota_", "") or "-",
		nearest and fight.dist(hx, hy, nearest.x, nearest.y) or 0, threatened, ready and "R" or "-",
		creep_n, avg_htk, pack_over and "OVER" or (early_stage and "early" or "late"))

	local function move(x, y, label)
		set_task(label)
		run.swing = nil
		if NPC.IsStunned(hero) then return true end
		local a = math.atan(y - hy, x - hx)
		local mv = run.mv
		if not (mv and mv.a and math.abs(math.atan(math.sin(a - mv.a), math.cos(a - mv.a))) < math.rad(40)) then
			run.mv = {x = hx, y = hy, t = t, a = a}
		end
		run.mv.escape = (label == "retreat" or label == "evade" or label == "breakout") and hp <= 0.34 and (x - hx) ^ 2 + (y - hy) ^ 2 > 95 ^ 2
		run.spot = {x = x, y = y, until_t = t + 0.6}
		local dest = Vector(x, y, pos.z)
		if not plates.combat_move_active(hero, run.last_move, dest, t) then
			if order(ORDER.DOTA_UNIT_ORDER_MOVE_TO_POSITION, nil, dest) ~= false then
				run.last_move = {pos = dest, attack = false, stamped = true, task = run.task, room = run.encounter, sent_t = t, until_t = t + 1, attack_target = focus and focus.npc}
			end
		end
		return true
	end

	local allow_mul = easy_pack and (careful and 1.25 or 1.55)
		or (boss_fight_mode and (careful and 2.0 or 3.0))
		or (hp >= (careful and 0.82 or 0.78) and (careful and 1.15 or 1.30))
		or (hp >= 0.45 and (careful and 0.92 or 1.04))
		or (careful and 0.78 or 0.92)
	if has_sustain and hp >= 0.42 then allow_mul = allow_mul + 0.22 end
	local allowance = limit * allow_mul * bold
	if t - (run.revived or -99) < 3 or evade then allowance = 0 end
	local blocked, ring_walls = 0, 0
	local close_u = {}
	for i = 1, #units do
		local u = units[i]
		local ux, uy = u.x - hx, u.y - hy
		local lim = 240 + (u.hull or 24)
		if ux * ux + uy * uy < lim * lim then close_u[#close_u + 1] = u end
	end
	local rcos, rsin = RING.cos, RING.sin
	for i = 1, #RING do
		local px, py = hx + rcos[i] * 150, hy + rsin[i] * 150
		local shut = not plates.grid_ok(px, py, pos.z) or plates.tree_blocked_pt(px, py, 62)
		if shut then
			ring_walls = ring_walls + 1
		else
			for j = 1, #close_u do
				local u = close_u[j]
				local dx, dy = px - u.x, py - u.y
				local lim = 90 + (u.hull or 24)
				if dx * dx + dy * dy < lim * lim then shut = true break end
			end
		end
		if shut then blocked = blocked + 1 end
	end
	local close_n, press = plates.pressure_ring(pos, units)
	local boxed = press >= 2 and (stuck_bodies or (ring_walls >= 3 and blocked >= 6)
		or (press >= 3 and blocked >= 8 and (ranged or hp < 0.75 or press >= 4)))
	trapped = is_rooted or (not exit_rush and not fight.brawl and boxed)
	if trapped then kiting_now, cast_max_cp = false, nil end
	run.dbg = (run.dbg or "") .. string.format(" allow %.1f shut %d%s%s", allowance, blocked, evade and " EVADE" or "", trapped and " TRAP" or "")

	local function shoot()
		set_task(goal and "to_exit" or "fight")
		if order(ORDER.DOTA_UNIT_ORDER_ATTACK_TARGET, target.npc) == false then return true end
		run.swing = {target = target.npc, t = t, in_range = true, release = t + 0.12 + face_time(hero, target.npc) + point + 0.05}
		run.last_shot = t
		run.spot = nil
		run.mv = nil
		ext.satanic_step(hero, t, target)
		return true
	end

	if not (exit_rush or is_rooted or fight.brawl or NPC.IsStunned(hero))
		and (boxed or (run.breakout and run.breakout.dest and t < run.breakout.until_t and press > 0)) then
		local moving, pinned = plates.breakout_step(hero, pos, close_n, t, retreat_hint or goal or anchor or goal_final, press)
		if moving then return true end
		if pinned and plates.make_gap(hero, pos, close_n, t, range, ready, swinging) then return true end
	else
		run.breakout, run.body_jam = nil, nil
	end
	if attack_cast() or pending_attack then return true end
	if boss_fight_mode and boss_tgt and target == boss_tgt and not evade and not pinched
		and hp >= 0.25 and blocked < 9 and allowance > 0 and not goal
		and threatened <= allowance * 1.35 + (boss_tgt.threat or 0) then
		local ox, oy, hold = spot.boss_orbit_spot(boss_tgt, hx, hy, pos.z, units, buffer, range, ranged, t, ready)
		if ox then return move(ox, oy, "boss") end
		if hold then return true end
	end
	if pump and pump_target and not evade and not pinched and not boss_near and (not ui.ported_extra:Get() or ext.boss_attack_safe(hero, pump_target, pos, hp, ranged)) then
		set_task(fight.brawl and "arena" or "boss")
		order(ORDER.DOTA_UNIT_ORDER_ATTACK_TARGET, pump_target.npc)
		run.swing = {target = pump_target.npc, t = t, in_range = true, release = t + 0.12 + face_time(hero, pump_target.npc) + point + 0.05}
		run.last_shot = t
		run.spot, run.mv = nil, nil
		return true
	end

	if hp < 0.35 and goal and (not evade or exit_rush) and blocked < 8
		and (threatened > allowance * 0.62 or blocked >= 5 or adjacent >= 2.3) then
		local bd = fight.dist(hx, hy, goal.x, goal.y)
		if bd > 140 then
			local gvec = Vector(goal.x, goal.y, pos.z)
			local ga = math.atan(goal.y - hy, goal.x - hx)
			if plates.clear_line_wide(pos, gvec, 22) and lane_cost(hx, hy, pos.z, ga, units, exit_rush) < 3.5 then
				run.spot = nil
				set_task(exit_rush and "backstage" or "to_exit")
				move_to(gvec, false)
				shared.kiting_until = t + 0.6
				return true
			end
		end
	end

	local here_haz = (shared.dc_dodger_native_active == true) and 0 or spot.point_hazard(hx, hy, t)
	if trapped then run.flee_lock = nil end
	local lk = run.flee_lock
	if lk then
		local lk_boss_safe = true
		if boss_tgt then
			local d_lk_b = fight.dist(lk.x, lk.y, boss_tgt.x, boss_tgt.y)
			if d_lk_b < 380 and d_lk_b < fight.dist(hx, hy, boss_tgt.x, boss_tgt.y) - 40 then
				lk_boss_safe = false
			end
		end
		if lk_boss_safe and t < lk.t and not exit_rush and hp > lk.hp - 0.08 and fight.dist(hx, hy, lk.x, lk.y) > (lk.stop_d or 140)
			and walkable(lk.x, lk.y, pos.z, hx, hy) then
			if ranged and ready and target and here_haz < 0.8 and (
				(adjacent == 0 and hp >= 0.36)
				or (hp >= 0.52 and (t - (run.last_shot or 0)) >= 0.55)
			) then
				return shoot()
			end
			shared.kiting_until = t + 0.4
			run.dbg = (run.dbg or "") .. " commit"
			return move(lk.x, lk.y, lk.tag)
		end
		run.flee_lock = nil
	end
	if type(door_left) == "number" and anchor and not (exit_rush or goal or run.survive_boss
		or spot.active or shared.dc_spotlight_active or shared.dc_dodger_pending
		or evade or pinched or NPC.IsStunned(hero)) and t >= (shared.dodge_until or 0)
		and hp >= 0.40 and here_haz < 0.8 then
		if ready and target and door_left > point + face_time(hero, target.npc) + 0.25 then return shoot() end
		if not target and not ranged and not trapped and hp >= 0.48 and door_left > 2
			and t >= (shared.kiting_until or 0)
			and plates.door_intercept(hero, pos, anchor, units, door_left, t) then return true end
	end

	if is_rooted and ready and target then return shoot() end
	local angles, pack = {}, 0
	for _, u in ipairs(units) do
		if not u.ranged and fight.dist(hx, hy, u.x, u.y) < 650 then
			angles[#angles + 1] = math.atan(u.y - hy, u.x - hx)
			pack = pack + u.threat
		end
	end
	if not is_rooted and not (trapped and ready and target) and runs and pack > math.max(4, allowance * 2) and #angles >= 3 then
		table.sort(angles)
		local gap, mid = 0, 0
		for i, a in ipairs(angles) do
			local g = (angles[i % #angles + 1] - a) % (2 * math.pi)
			if g > gap then gap, mid = g, a + g / 2 end
		end
		if gap < math.rad(200) then
			local steer = goal or (anchor and (pull or 0) >= 0.45 and anchor) or nil
			local want = steer and math.atan(steer.y - hy, steer.x - hx)
			local dest_ref = goal_final or goal or anchor
			local d_now = dest_ref and fight.dist(hx, hy, dest_ref.x, dest_ref.y) or 0
			if exit_rush and want and dest_ref then
				local best, best_c
				local offs = hp > 0.30 and {0, -0.26, 0.26, -0.54, 0.54, -0.84, 0.84}
					or {0, -0.28, 0.28, -0.58, 0.58, -0.90, 0.90, -1.18, 1.18}
				for _, off in ipairs(offs) do
					local a = want + off
					local x, y = hx + math.cos(a) * 420, hy + math.sin(a) * 420
					local d_new = fight.dist(x, y, dest_ref.x, dest_ref.y)
					if walkable(x, y, pos.z, hx, hy) and (d_new < d_now - 30 or (hp <= 0.30 and d_new <= d_now + 60)) then
						local c = lane_cost(hx, hy, pos.z, a, units, true) + math.abs(off) * 1.9
							+ stuck_cost(hx, hy, x, y) + closed_cost(x, y, pos.z, true)
						if not best_c or c < best_c then best, best_c = {x = x, y = y}, c end
					end
				end
				if best then
					shared.kiting_until = t + 0.35
					run.dbg = run.dbg .. " exit-break"
					return move(best.x, best.y, "backstage")
				end
			else
				local want_w = goal and 1.15 or math.min(2.0, (pull or 0.4) * 0.95)
				local pre_gate_hold = (left ~= nil and left <= 14 and anchor ~= nil and d_now <= 950)
				local best, best_c
				for _, off in ipairs({0, -0.25, 0.25, -0.5, 0.5}) do
					if math.abs(off) < gap / 2 - 0.15 or off == 0 then
						local a = mid + off
						local x, y = hx + math.cos(a) * 450, hy + math.sin(a) * 450
						if walkable(x, y, pos.z, hx, hy) then
							local c = lane_cost(hx, hy, pos.z, a, units) + math.abs(off) + stuck_cost(hx, hy, x, y) + closed_cost(x, y, pos.z)
							if want then c = c + want_w * math.abs(math.atan(math.sin(a - want), math.cos(a - want))) end
							if ally_a then c = c + 0.6 * math.abs(math.atan(math.sin(a - ally_a), math.cos(a - ally_a))) end
							if pre_gate_hold then
								local d_new = fight.dist(x, y, dest_ref.x, dest_ref.y)
								if d_new > 820 then c = c + (d_new - 820) / 140 end
							end
							if not best_c or c < best_c then best, best_c = {x = x, y = y}, c end
						end
					end
				end
				if best then
					shared.kiting_until = t + 0.4
					run.dbg = run.dbg .. string.format(" gap %.0f", math.deg(gap))
					run.flee_lock = {x = best.x, y = best.y, tag = "breakout", t = t + 0.9, hp = hp}
					return move(best.x, best.y, "breakout")
				end
			end
		end
	end

	local hug = boss_near
	if ranged then
		local reach_cap = range - (NPC.GetHullRadius(hero) or 24) - 150
		for _, u in ipairs(units) do
			if not u.ranged and fight.dist(hx, hy, u.x, u.y) < reach_cap then hug = true break end
		end
	end
	local one_hit = target and (target.hp or math.huge) <= (NPC.GetMinDamage(hero) or 0) + (NPC.GetBonusDamage(hero) or 0)
	local orb = ranged and hug and not boss_near
	local hold_fire = t < (run.no_shoot_until or 0) and t > (run.no_shoot_until or 0) - 0.8 and not one_hit
	if not exit_rush and trapped and ready and target then return shoot() end
	if not exit_rush then
		if evade then
			if ready and target and adjacent == 0 and threatened <= math.max(1.5, limit * 0.25) then return shoot() end
		elseif ready and target and blocked < 9 and not hold_fire and (orb and (adjacent == 0 or threatened <= allowance * 0.6 or one_hit) or not orb and (threatened <= allowance or (adjacent <= 2.2 and hp >= 0.4)
			or easy_pack
			or (hp >= 0.56 and adjacent < limit * 0.65)
			or (hp >= 0.4 and attack_buff_up(hero)))) then return shoot() end
	end

	if hug and buffer then buffer = buffer + 80 end
	if #units == 1 and not units[1].big and not units[1].hero then allowance = allowance * 1.5 end
	if threatened > allowance then
		shared.kiting_until = t + 0.4
	end
	local near_d_ret = nearest and fight.dist(hx, hy, nearest.x, nearest.y) or math.huge
	local safe_far_low = (not evade) and (not pinched) and (not exit_rush) and adjacent == 0 and here_haz < 0.8 and hp < 0.35 and near_d_ret > 520
	if not is_rooted and (not safe_far_low) and (threatened > allowance or (ranged and blocked >= 7 and threatened > 0) or (hug and threatened >= 1.2 and not exit_rush) or (not exit_rush and here_haz >= 0.8)) then
		local boss_anchor = (boss_fight_mode and boss_tgt and hp >= 0.35 and not goal and not anchor) and Vector(boss_tgt.x, boss_tgt.y, pos.z) or nil
		local eff_pull = goal and pull or (anchor and pull or (boss_anchor and (hp >= 0.45 and 0.65 or 0.30) or 0.04))
		local x, y, here_c, best_c, mx, my = best_spot(hx, hy, pos.z, units, buffer, goal or anchor or boss_anchor, eff_pull, ally)
		local hug_need = (here_haz >= 0.8 and 0.20) or ((hug and not evade) and 0.18 or nil)
		local base_need = evade and 0.25 or (pinched and 0.24 or (easy_pack and 0.85 or ((hp < 0.35 and adjacent == 0) and 0.70 or 0.45)))
		if here_c - best_c > (hug_need or base_need) then
			local retreat_from_exit = false
			local dest = exit_rush and (goal_final or goal) or (goal or goal_final or anchor)
			local pinned_low = (not exit_rush) and (blocked >= 6 or hp < 0.32)
			local guard_exit = (not pinned_low) and dest ~= nil and (
				(goal ~= nil and (exit_rush or (left ~= nil and left <= 18 and hp >= 0.20) or (corridor_push and easy_pack and hp >= 0.62)))
				or (goal == nil and left ~= nil and left <= 12 and hp >= 0.30)
			)
			if guard_exit then
				local d_now = fight.dist(hx, hy, dest.x, dest.y)
				local d_new = fight.dist(x, y, dest.x, dest.y)
				local pad_d = exit_rush and -25 or 65
				if d_new > d_now + pad_d and (hp > 0.08 or d_now < 2200) then
					retreat_from_exit = true
				end
			end
			if not retreat_from_exit and boss_anchor and hp >= 0.25 then
				local max_boss_r = math.max(range + 420, 860)
				local d_b_now = fight.dist(hx, hy, boss_anchor.x, boss_anchor.y)
				local d_b_new = fight.dist(x, y, boss_anchor.x, boss_anchor.y)
				if d_b_new > max_boss_r and d_b_new > d_b_now + 60 then
					retreat_from_exit = true
				end
			end
			if not retreat_from_exit and not ranged and not evade and not exit_rush and hp >= 0.36 and here_haz < 0.8 and (not pinched or adjacent == 0) then
				local ref_u = target or nearest
				if ref_u then
					local melee_leash = range + (ref_u.hull or 24) + 85
					local d_u_now = fight.dist(hx, hy, ref_u.x, ref_u.y)
					local d_u_new = fight.dist(x, y, ref_u.x, ref_u.y)
					if (d_u_new > melee_leash and d_u_new > d_u_now + 45) or (adjacent == 0 and d_u_new > d_u_now + 40) then
						retreat_from_exit = true
					end
				end
			end
			if not retreat_from_exit then
				if hp < 0.4 then run.no_shoot_until = t + 0.7 end
				if evade and not trapped then run.flee_lock = {x = x, y = y, tag = "evade", t = t + 0.9, hp = hp}
				elseif hp <= 0.22 and not (trapped or exit_rush) then
					run.flee_lock = {x = x, y = y, tag = "retreat", t = t + 0.44, hp = 0, stop_d = 105}
				end
				return move(x, y, evade and "evade" or hp < 0.4 and "retreat" or "kite")
			end
		end
		if (not trapped or not ready or not target) and (evade or (ranged and threatened > allowance)) and mx and not exit_rush
			and (blocked >= 6 or hp < 0.36 or (ranged and not ready) or not (goal and left ~= nil and left <= 18 and hp >= 0.20)) then
			if evade and not trapped then run.flee_lock = {x = mx, y = my, tag = "evade", t = t + 0.55, hp = hp} end
			return move(mx, my, evade and "evade" or "kite")
		end
	end
	if not exit_rush and ready and target and not hold_fire then return shoot() end
	if hold_fire and not goal and not exit_rush then return true end

	local dest_commit = goal_final or goal
	local d_commit = dest_commit and fight.dist(hx, hy, dest_commit.x, dest_commit.y) or math.huge
	if goal and hp >= 0.30 and not evade and (exit_rush or d_commit <= 950) then
		walk_to(goal_final or goal, false)
		return true
	end
	if goal then
		local dest_goal = goal_final or goal
		if not evade and run.walk_detour and t < run.walk_detour.until_t and (dest_goal - pos):Length2D() > 140 then
			set_task("to_exit")
			walk_to(dest_goal, false)
			return true
		end
		local gs = run.goal_stuck
		if not gs or fight.dist(hx, hy, gs.x, gs.y) > 85 or t < (shared.dodge_until or 0) + 0.5 then
			run.goal_stuck = {x = hx, y = hy, t = t, tries = 0}
			gs = run.goal_stuck
		elseif t - gs.t > 2.2 and not NPC.IsStunned(hero) and (dest_goal - pos):Length2D() > 260 then
			gs.x, gs.y, gs.t, gs.tries = hx, hy, t, (gs.tries or 0) + 1
			run.path, run.last_move, run.spot = nil, nil, nil
			local blocker, bd
			for _, u in ipairs(units) do
				local ud = fight.dist(hx, hy, u.x, u.y)
				if ud < 200 and u.visible ~= false and clear_line(pos, Vector(u.x, u.y, pos.z)) and (not bd or ud < bd) then
					blocker, bd = u, ud
				end
			end
			if blocker and ready then
				set_task("to_exit")
				order(ORDER.DOTA_UNIT_ORDER_ATTACK_TARGET, blocker.npc)
				run.swing = {target = blocker.npc, t = t, in_range = true, release = t + 0.12 + face_time(hero, blocker.npc) + point + 0.05}
				return true
			end
			if gs.tries >= 2 then
				local base_a = math.atan(goal.y - hy, goal.x - hx)
				local sign = (gs.tries % 2 == 0) and 1 or -1
				local detour_pt = nil
				for _, off in ipairs({sign * 1.2, -sign * 1.2, sign * 1.8}) do
					local sx, sy = hx + math.cos(base_a + off) * 260, hy + math.sin(base_a + off) * 260
					if walkable(sx, sy, pos.z, hx, hy) then
						detour_pt = plates.nudge_center(Vector(sx, sy, pos.z))
						break
					end
				end
				detour_pt = detour_pt or pick_skirt_detour(pos, dest_goal, sign)
				if detour_pt then
					detour_pt = plates.nudge_center(detour_pt)
					run.walk_detour = {goal = dest_goal, pt = detour_pt, side = sign, until_t = t + 1.9, chk_x = pos.x, chk_y = pos.y, chk_t = t}
					log("corridor unstuck sidestep", gs.tries)
					return move(detour_pt.x, detour_pt.y, "to_exit")
				end
			end
			set_task("to_exit")
			walk_to(dest_goal, true)
			return true
		end
		if not evade and threatened <= allowance * 0.90 and (hp > 0.25 or (pull or 0) >= 1.5) and (dest_goal - pos):Length2D() > 140 then
			set_task("to_exit")
			walk_to(dest_goal, target == nil and #units > 0 and #units < 8 and (pull or 0) < 1.8)
			return true
		end
		local x, y, here_c, best_c, mx, my = best_spot(hx, hy, pos.z, units, buffer or 0, goal, pull)
		local dest_keep = goal or goal_final
		local d_keep_now = fight.dist(hx, hy, dest_keep.x, dest_keep.y)
		local d_keep_new = fight.dist(x, y, dest_keep.x, dest_keep.y)
		if here_c - best_c > 0.30 and d_keep_new <= d_keep_now + 65 then return move(x, y, evade and "evade" or "to_exit") end
		if not evade and (hp > 0.25 or (pull or 0) >= 1.5) and (dest_goal - pos):Length2D() > 140 then
			set_task("to_exit")
			walk_to(dest_goal, target == nil and #units > 0 and #units < 8 and (pull or 0) < 1.8)
			return true
		end
		if evade and mx then return move(mx, my, "evade") end
		return true
	end

	local is_boss_stage = wants("DefeatBoss") or spot.boss ~= nil
	local _, any_good, chase_pool = spot.filter_reachable(pos, units, t, hero)
	local cands = {}
	if target or evade then chase_pool = {} end
	for _, u in ipairs(chase_pool) do
		local ud = fight.dist(hx, hy, u.x, u.y)
		local same_lane = ud <= 160 or clear_line(pos, Vector(u.x, u.y, pos.z))
		local sc = 0
		if run.progress and fight.dist(run.progress.goal.x, run.progress.goal.y, u.x, u.y) < 125 then sc = sc - 100 end
		if u.decoy then sc = sc + (u == run.coffin_tgt and -1800 or 2600) end
		if is_boss_stage and u.big and spot.is_boss_unit(u.name, u.npc) then sc = sc - (same_lane and 1600 or 900)
		elseif is_boss_stage and u.big and same_lane then sc = sc - 550 end
		if u.ranged and ud < 1000 and same_lane then sc = sc - 250 end
		if anchor and not u.ranged then
			sc = sc + 0.8 * math.max(0, fight.dist(anchor.x, anchor.y, u.x, u.y) - 900)
		end
		if not u.decoy or u == run.coffin_tgt then
			cands[#cands + 1] = {u = u, sc = sc, ud = ud, lane = same_lane, rough = sc + ud + (same_lane and 0 or 900)}
		end
	end
	table.sort(cands, function(a, b) return a.rough < b.rough end)
	local keep = run.chase_keep
	if keep and (t >= keep.until_t or t < keep.until_t - 30) then keep, run.chase_keep = nil, nil end
	local probes = 0
	local function eff_score(c)
		if c.eff then return c.eff end
		local d_eff = c.ud
		if not c.lane then
			if any_good and probes < 2 and c.ud < 2200 then
				probes = probes + 1
				local ok_p, plen = plates.path_ok(pos, Vector(c.u.x, c.u.y, pos.z))
				d_eff = ok_p and math.max(c.ud, plen) + 150 or c.ud + 1800
			else
				d_eff = c.ud + 1800
			end
		end
		c.eff = c.sc + d_eff
		return c.eff
	end
	local best_u, best_score, keep_c
	for i = 1, #cands do
		local c = cands[i]
		if keep and c.u.npc == keep.npc then keep_c = c end
		if i <= 6 then
			local s = eff_score(c)
			if not best_u or s < best_score then best_u, best_score = c.u, s end
		end
	end
	if best_u and keep_c and keep_c.u ~= best_u and eff_score(keep_c) <= best_score + math.max(120, math.abs(best_score) * 0.2) then
		best_u, best_score = keep_c.u, keep_c.eff
	end
	if best_u then
		if not keep or keep.npc ~= best_u.npc then run.chase_keep = {npc = best_u.npc, until_t = t + 2.5}
		else keep.until_t = t + 2.5 end
	end
	nearest = best_u or nearest
	if boss_chase then
		local in_pool = false
		for _, u in ipairs(chase_pool) do if u.npc == boss_chase.npc then in_pool = true break end end
		if in_pool then
			nearest = boss_chase
		else
			target, boss_chase = target_ir, nil
			run.boss_block_until = t + 3
		end
	end
	local function step_into_spotlight()
		if spot.best then
			local edge = spot.safe_point_in(spot.best, nearest.x, nearest.y, pos.z, t)
			if edge and (edge - pos):Length2D() > 52 then
				return move(edge.x, edge.y, "spotlight_in")
			end
		end
		set_task("spotlight_in")
		return true
	end
	local min_chase_hp = (threatened == 0 and (ranged or is_boss_stage)) and (ranged and 0.18 or 0.24)
		or (is_boss_stage and not run.survive_boss and 0.32 or 0.42)
	if not target and nearest and hp >= min_chase_hp and not evade then
		if spot.active and not spot.point_inside(nearest.x, nearest.y, 44) then
			return step_into_spotlight()
		end
		local d = fight.dist(hx, hy, nearest.x, nearest.y)
		local margin = (nearest.name or ""):find("cogliacci", 1, true) and (ranged and 45 or 28) or 85
		local stop = math.max(0, range + (nearest.hull or 24) - margin)
		local nvec = Vector(nearest.x, nearest.y, nearest.z or pos.z)
		if d > stop + 30 then
			local f = (d - stop) / d
			local tx, ty = hx + (nearest.x - hx) * f, hy + (nearest.y - hy) * f
			if anchor and (pull or 0) >= 0.9 then
				local cur_ad = fight.dist(hx, hy, anchor.x, anchor.y)
				local dst_ad = fight.dist(tx, ty, anchor.x, anchor.y)
				if door_left or (dst_ad > cur_ad + 45 and ((pull or 0) >= 1.15 or dst_ad > 420)) then
					if cur_ad > 220 then
						set_task("to_exit")
						walk_to(anchor, false)
					else
						set_task("hold")
					end
					return true
				end
			end
			local dest = Vector(tx, ty, nearest.z or pos.z)
			if spot.active and not spot.point_inside(tx, ty, 44) then
				return step_into_spotlight()
			end
			local a = run.combat_approach
			local yielded = math.max(shared.dodge_until or 0, shared.cog_until or 0, ext.wr_released or 0)
			local resumed = after_dodge or yielded > 0 and (not a or a.seen < yielded)
			if resumed or not a or a.npc ~= nearest.npc or t < a.seen or t - a.seen > 1.2 then
				a = {npc = nearest.npc, x = hx, y = hy, since = t}
				run.combat_approach = a
				run.progress, run.last_move = nil, nil
				if resumed then
					run.walk, run.walk_direct, run.walk_detour = nil, nil, nil
					run.path, run.nav_stick, run.mv, run.spot = nil, nil, nil, nil
				end
			end
			a.seen = t
			local ok, restricted = pcall(hero_restricted, hero)
			if not ok or restricted or t < (run.hazard_hold or 0) then
				a.since, run.progress = t, nil
				return true
			end
			if fight.dist(hx, hy, a.x, a.y) >= 40 or (run.last_cast_t or 0) > a.since then
				a.x, a.y, a.since = hx, hy, t
			elseif t - a.since >= 0.85 then
				run.jl("j_approach_retry", 0.8, string.format("stall %.2f distance %.0f", t-a.since, fight.dist(hx, hy, tx, ty)))
				a.since, a.route_until = t, t + 1.6
				run.path, run.nav_stick, run.last_move, run.mv = nil, nil, nil, nil
			end
			if not is_boss_stage and not spot.active and (pull or 0) < 0.9 and d > range + 100 and ui.ported_extra:Get() then
				local lane = plates.approach_lane(hero, pos, nvec, anchor, t)
				if lane then
					set_task("approach", "detour")
					move_to(lane, false)
					return true
				end
			else
				run.lane_watch = nil
			end
			local dir_blocked = false
			if run.stuck_dirs then
				local ga = math.atan(ty - hy, tx - hx)
				for _, sd in ipairs(run.stuck_dirs) do
					if t < sd.until_t and math.abs(math.atan(math.sin(ga - sd.a), math.cos(ga - sd.a))) < 0.72 then
						dir_blocked = true
						break
					end
				end
			end
			if stalled(pos, nvec, 3.0, not is_boss_stage and "fight") then
				if boss_chase and nearest == boss_chase and #units > 1 then
					if nearest == run.coffin_tgt then spot.mark_bad_target(nearest.npc, t, 6) end
					run.boss_block_until = t + 2.5
					run.progress, run.walk_direct = nil, nil
					return true
				end
				if #units > 1 or not (nearest.big and spot.is_boss_unit(nearest.name, nearest.npc)) then
					spot.mark_bad_target(nearest.npc, t, 8)
					run.progress, run.walk_direct = nil, nil
					return true
				end
				if dir_blocked or plates.path_hits_walls({nvec}, t, pos) then
					set_task("approach")
					walk_to(nvec, false)
					return true
				end
				run.walk_direct = {goal = nvec, until_t = t + 4.0, chk_x = pos.x, chk_y = pos.y, chk_t = t}
				run.progress = nil
				set_task("approach")
				move_to(nvec, true)
				return true
			end
			if (run.walk_detour and t < run.walk_detour.until_t) or t < (a.route_until or 0)
				or dir_blocked or run.walk_direct or not plates.clear_line_wide(pos, dest, 22)
				or plates.hot_segment(pos, dest, nvec, plates.route_scale(t)) then
				if anchor and not is_boss_stage and not clear_line(pos, nvec)
					and fight.dist(nearest.x, nearest.y, anchor.x, anchor.y) > fight.dist(hx, hy, anchor.x, anchor.y) + 120 then
					set_task("to_exit")
					walk_to(anchor, false)
					return true
				end
				set_task("approach")
				walk_to(nvec, false)
				return true
			end
			return move(tx, ty, "approach")
		elseif d <= range + (nearest.hull or 24) + 55 and nearest.visible ~= false and ready then
			set_task("fight")
			order(ORDER.DOTA_UNIT_ORDER_ATTACK_TARGET, nearest.npc)
			run.swing = {target = nearest.npc, t = t, in_range = true, release = t + 0.12 + face_time(hero, nearest.npc) + point + 0.05}
			return true
		end
	elseif not target and nearest and threatened == 0 and hp < min_chase_hp and not evade then
		local hdrop, hinfo = nearest_pickup(hero, 2600, {fast = true, safe_only = true, heal_priority = true, heal_only = true, hp_thresh = 0.62, include_physical = true})
		if hdrop and hinfo and ((not spot.active) or spot.point_inside(hinfo.pos.x, hinfo.pos.y, 44)) then
			if plates.approach_pickup(hero, hdrop, hinfo, 3.2) then
				return true
			end
		end
		if is_boss_stage then
			local d = fight.dist(hx, hy, nearest.x, nearest.y)
			local orbit = ranged and math.min(920, range + 220) or 560
			if d > orbit + 140 then
				local f = (d - orbit) / d
				local tx, ty = hx + (nearest.x - hx) * f, hy + (nearest.y - hy) * f
				if ally_a then
					local bx, by = (hx + ally.x) * 0.5 - nearest.x, (hy + ally.y) * 0.5 - nearest.y
					local bl = math.sqrt(bx * bx + by * by)
					if bl > 1 and bx * (hx - nearest.x) + by * (hy - nearest.y) > 0 then
						local sx, sy = nearest.x + bx / bl * orbit, nearest.y + by / bl * orbit
						if walkable(sx, sy, pos.z, hx, hy) then tx, ty = sx, sy end
					end
				end
				if spot.active and not spot.point_inside(tx, ty, 44) then
					return step_into_spotlight()
				end
				if clear_line(pos, Vector(tx, ty, pos.z)) then
					return move(tx, ty, "reposition")
				end
				set_task("reposition")
				walk_to(Vector(tx, ty, nearest.z or pos.z), false)
				return true
			end
		end
	end
	return true
end

local IMMEDIATE, NO_TARGET = 2048, 4
local function has_flag(flags, bit) return math.floor(flags / bit) % 2 == 1 end

spot.boss_blocked_spells = {
	crystal_maiden_freezing_field = true, keeper_of_the_light_illuminate = true,
	keeper_of_the_light_spirit_form_illuminate = true, sniper_assassinate = true,
	windrunner_powershot = true, windranger_powershot = true,
	sniper_take_aim = true, snapfire_mortimer_kisses = true, spirit_breaker_nether_strike = true,
	oracle_fortunes_end = true,
	kunkka_x_marks_the_spot = true, mars_arena_of_blood = true, hoodwink_sharpshooter = true,
}

function spot.block_boss_spell(name)
	return spot.boss_blocked_spells[(name:gsub("_dc$", ""))] == true and not fight.brawl and not run.in_airlock
		and (wants("DefeatBoss") or (spot.boss ~= nil and Entity.IsEntity(spot.boss) and Entity.IsAlive(spot.boss)
			and spot.is_boss_unit(NPC.GetUnitName(spot.boss) or "", nil)))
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

function fight_step(hero, units, on_the_move, no_attack, opts)
	local hx, hy = fight.origin(hero)
	local plan_entry = HERO_PLAN[hero_key(hero)]
	local is_caster = not (plan_entry and plan_entry.attacker)
	opts = opts or {}
	local focus
	for _, u in ipairs(units) do
		if u.hero and (not focus or fight.dist(hx, hy, u.x, u.y) < fight.dist(hx, hy, focus.x, focus.y)) then focus = u end
	end
	if not focus and run.last_move and run.last_move.attack_target then
		for _, u in ipairs(units) do
			if u.npc == run.last_move.attack_target then focus = u end
		end
	end
	focus = focus or fight.nearest(hx, hy, units)
	local ctx = fight.context(hero, units, focus, TAG, ext.enabled())
	ctx.diff = STATS.read_difficulty()
	ctx.caster = is_caster
	ctx.kiting = opts.kiting == true or on_the_move == true
	ctx.wave_left, ctx.exit_goal = phase_left(), run.arrow
	if ctx.wave_left and ctx.wave_left <= 0 then ctx.wave_left = nil end
	ctx.strict_unit_range = true
	ctx.max_cast_point = opts.max_cp
	ctx.trapped = opts.trapped == true
	ctx.no_dash = opts.no_dash == true
	ctx.exit_rush = opts.exit_rush == true
	ctx.allow_spell, ctx.allow_item = spell_user_enabled, PILOT.brain_item_ok
	fight.micro_summons(hero, ctx)
	local largo_state, largo_cp
	if hero_key(hero):lower():find("largo", 1, true) ~= nil and fight.largo_step then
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
	local largo_in_song = (largo_state == "songmode")
	local hkl = hero_key(hero):lower()
	local is_invoker = hkl:find("invoker", 1, true) ~= nil
	local is_bex = hkl:find("bex", 1, true) ~= nil
	if is_invoker and fight.invoker_step then
		local inv_state, inv_cp = fight.invoker_step(hero, ctx)
		if inv_state == "cast" then
			run.next_order = now() + math.max(0.05, (inv_cp or 0.05) + 0.03)
			run.last_move = nil
			return true
		end
	end
	if ui.items:Get() then
		for _, item in ipairs(fight.items_in_order(hero, allowed_item)) do
			local spec, iname = fight.item_spec(item)
			local role = spec and spec.role
			local early = role == "heal" or role == "blink" or role == "toggle" or role == "buff" or role == "self" or role == "disable"
			local move_ok = role == "heal" or role == "buff" or role == "self"
				or iname == "item_shivas_guard" or iname == "item_phase_boots" or iname == "item_blade_mail"
				or iname == "item_crimson_guard" or iname == "item_pipe"
			if role and early and (not on_the_move or move_ok) and fight.use_item(item, ctx) then
				log("item", iname)
				if on_the_move and move_ok then
					break
				end
				run.next_order = now() + 0.08
				return true
			end
		end
	end
	if is_bex and fight.bex_step then
		local bex_state, bex_cp = fight.bex_step(hero, ctx)
		if bex_state == "cast" then
			run.next_order = now() + math.max(0.10, (bex_cp or 0.2) + 0.08)
			run.last_move = nil
			return true
		end
	end
	if not largo_in_song and not is_invoker and not is_bex and now() >= (shared.dodge_until or 0) + 0.3 then
	local hb_fired, hb_cp, hb_inst = fight.hero_brain_step(hero, ctx, spell_user_enabled)
	if hb_fired then
		log("brain", hkl, fight.last_cast_nm or "-", "units", #units, opts.kiting and "(kite)" or "")
		if hb_inst and (on_the_move or opts.kiting) then return false end
		run.next_order = now() + ((on_the_move or opts.kiting) and (hb_cp + 0.25) or (hb_cp + 0.10))
		run.last_move = nil
		run.mv = nil
		run.last_cast_t = now()
		return true
	end
	for _, ab in ipairs(fight.combo_order(hero)) do
		if spell_user_enabled(ab) and not (fight.hb_owned and fight.hb_owned[Ability.GetName(ab) or ""]) and fight.cast_spell(ab, ctx) then
			local cp = fight.cast_delay(ab, 0)
			local flags = Ability.GetBehavior(ab, false) or Ability.GetBehavior(ab, true) or 0
			local instant_nt = cp <= 0.03 and has_flag(flags, NO_TARGET)
			log("cast", Ability.GetName(ab), "units", #units, opts.kiting and "(kite)" or "", "focus", run.j_focus_nm or "-")
			if instant_nt and (on_the_move or opts.kiting) then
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
				or iname == "item_shivas_guard" or iname == "item_blade_mail"
				or iname == "item_crimson_guard" or iname == "item_pipe" or iname == "item_guardian_greaves"
				or iname == "item_veil_of_discord" or iname == "item_crellas_crozier"
			if role and (not on_the_move or is_instant_aoe) and fight.use_item(item, ctx) then
				log("item", iname)
				if on_the_move and is_instant_aoe then return false end
				run.next_order = now() + 0.08
				return true
			end
		end
	end
	if not largo_in_song and focus and not on_the_move and not no_attack then
		local last = run.last_move
		local idle = not NPC.IsAttacking(hero) and not NPC.IsRunning(hero)
		if not (last and last.attack_target == focus.npc and last.until_t and (now() < last.until_t or not idle)) then
			order(ORDER.DOTA_UNIT_ORDER_ATTACK_TARGET, focus.npc)
			run.last_move = {attack_target = focus.npc, pos = Entity.GetAbsOrigin(focus.npc), until_t = now() + 3}
		end
		return true
	end
	return false
end

function fight.defensive_pass(hero, ctx)
	if ui.items:Get() then
		for _, item in ipairs(fight.items_in_order(hero, allowed_item)) do
			local spec, iname = fight.item_spec(item)
			local role = spec and spec.role
			local dodge_ok = role == "heal" or role == "buff" or role == "self"
				or iname == "item_shivas_guard" or iname == "item_veil_of_discord" or iname == "item_crellas_crozier"
			if dodge_ok and fight.use_item(item, ctx) then
				log("item", iname, "while dodging")
				return true
			end
		end
	end

	for _, ab in ipairs(fight.hero_spells(hero)) do
		if not spell_user_enabled(ab) then goto continue end
		local flags = Ability.GetBehavior(ab, false) or Ability.GetBehavior(ab, true) or 0
		local info = fight.spell_info(ab)
		local cp = fight.cast_delay(ab, 0)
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
	local clown, cd, boss = nil, math.huge, nil
	for _, u in ipairs(fight.enemies(hero, pos, 3400)) do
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
	if not tgt or not Entities.Contains(tgt.npc) then return false end
	run.cog_hit_next = t + attack_interval(hero)
	order(ORDER.DOTA_UNIT_ORDER_ATTACK_TARGET, tgt.npc)
	ext.last_cmd, ext.sent_pending = nil, false
	if t >= (run.cog_hit_log or 0) or t < (run.cog_hit_log or 0) - 2 then
		run.cog_hit_log = t + 2
		log("cog hit-in-place", tgt.name or "")
	end
	return true
end

local function dodge_cast(hero)
	if not Entity.IsAlive(hero) then return end
	if NPC.IsChannellingAbility(hero) then
		local pos_c = Entity.GetAbsOrigin(hero)
		if fight.kotl_check_release and fight.kotl_check_release(hero, fight.enemies(hero, pos_c, 500), TAG, ext.enabled(), shared.danger_at) then
			return
		end
		if fight.bex_check_shriek_stop and fight.bex_check_shriek_stop(hero, fight.enemies(hero, pos_c, 1050), TAG, ext.enabled(), shared.danger_at) then
			return
		end
		if ui.fight:Get() and fight.check_channel_stop(hero, TAG, ext.enabled(), shared.danger_at, spell_user_enabled) then return end
	end
	if fight.busy(hero) then return end
	if run.finale_commit_until and now() < run.finale_commit_until then return end
	local _, rpos_dc, rdist_dc = plates.find_roshan(hero)
	if rpos_dc and rdist_dc < 1200 then return end
	local pos = Entity.GetAbsOrigin(hero)
	local units = fight.enemies(hero, pos, 1200)
	if #units == 0 then return end
	size_up(units, hero)
	local t = now()
	local hx, hy = pos.x, pos.y
	local hp = hp_frac(hero)
	local plan_entry = HERO_PLAN[hero_key(hero)]
	local is_caster = not (plan_entry and plan_entry.attacker)
	local ctx = fight.context(hero, units, fight.nearest(hx, hy, units), TAG, ext.enabled())
	ctx.diff = STATS.read_difficulty()
	ctx.caster = is_caster
	ctx.kiting = true
	ctx.strict_unit_range = true
	ctx.dodge_only = true

	if hero_key(hero):lower():find("largo", 1, true) ~= nil and fight.largo_step then
		local ls = fight.largo_step(hero, ctx)
		if ls == "song" then return end
	end
	if hero_key(hero):lower():find("invoker", 1, true) ~= nil and fight.invoker_step then
		local inv_s = fight.invoker_step(hero, ctx)
		if inv_s then return end
	end

	if fight.defensive_pass(hero, ctx) then return end

	if not ext.enabled() and hp > 0.30 and t >= (run.next_fast_dodge_cast or 0) then
		local standing_danger = shared.danger_at and (shared.danger_at(hx, hy) or 0) or 0
		if standing_danger <= 0.1 then
			local adj = 0
			for _, u in ipairs(units) do
				if not u.ranged and fight.dist(hx, hy, u.x, u.y) < u.reach + 45 then adj = adj + u.threat end
			end
			if adj <= (is_caster and 3.0 or 1.8) then
				ctx.max_cast_point = is_caster and 0.30 or 0.20
				for _, ab in ipairs(fight.hero_spells(hero)) do
					if spell_user_enabled(ab) and fight.cast_spell(ab, ctx) then
						run.next_fast_dodge_cast = t + 0.55
						log("cast", Ability.GetName(ab), "on the run")
						return
					end
				end
			end
		end
	end
end

function sustain(hero)
	local hkl = hero_key(hero):lower()
	if hkl:find("largo", 1, true) ~= nil and fight.largo_idle then
		if fight.largo_idle(hero, TAG, ext.enabled()) then
			run.next_order = now() + 0.08
			return true
		end
	elseif hkl:find("invoker", 1, true) ~= nil and fight.invoker_auto_orbs then
		fight.invoker_auto_orbs(hero, TAG, ext.enabled())
	end
	local t_sup = now()
	local sup_next = run.support_next or 0
	if fight.support_idle and (t_sup >= sup_next or sup_next - t_sup > 0.3) and ui.fight:Get() and (ui.ported_extra == nil or ui.ported_extra:Get()) and not ext.safe_no_dodge(t_sup)
		and run.task ~= "to_exit" and run.task ~= "backstage" and not backstage_open() and t_sup >= (shared.dodge_until or 0)
		and not hero_restricted(hero) and not fight.busy(hero) then
		run.support_next = t_sup + 0.22
		local sctx = fight.context(hero, {}, nil, TAG, ext.enabled())
		sctx.diff = STATS.read_difficulty()
		sctx.allow_spell, sctx.allow_item = spell_user_enabled, PILOT.brain_item_ok
		local ok_sup, cp_sup = fight.support_idle(hero, sctx, spell_user_enabled)
		if ok_sup then
			log("brain", "support_idle", fight.last_cast_nm or "")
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

