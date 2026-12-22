function spot.cog_room()
	return run.encounter == "combat_15_cogliacci" or run.encounter == "combat_16_cogliacci_transformed"
		or (run.encounter or ""):find("ringmaster", 1, true) ~= nil
end

function spot.publish_boss(t)
	local boss = spot.boss
	shared.boss_active_at = os.clock()
	if not (run.in_airlock or run.boss_killed or run.backstage_open) and boss
		and Entity.IsEntity(boss) and Entities.Contains(boss) and Entity.IsAlive(boss) and not Entity.IsDormant(boss) then
		local ok, name = pcall(NPC.GetUnitName, boss)
		if ok and type(name) == "string" and name ~= "" and spot.is_stage_boss(boss, name) then
			shared.stage_boss, shared.boss_active_name = boss, name
			if spot.cog_room() and (name == "npc_dota_boss_cogliacci" or name == "npc_dota_practice_cogliacci") then
				local id = run.cog_identity or {}
				if id.room ~= run.encounter or id.npc ~= boss or t < id.at then id.light = nil end
				id.room, id.name, id.at, id.npc = run.encounter, name, t, boss
				local hp, cap = Entity.GetHealth(boss), Entity.GetMaxHealth(boss)
				id.low = hp and cap and cap > 0 and hp > 0 and hp <= cap * 0.05
				run.cog_identity = id
			else run.cog_identity = nil end
			return
		end
	end
	shared.stage_boss = nil
	local id = run.cog_identity
	if id and id.room == run.encounter and t >= id.at and t - id.at <= 9
		and not (run.in_airlock or run.boss_killed or run.backstage_open or run.final_transition) then
		if spot.active or shared.dc_spotlight_active then
			id.light = t
			shared.boss_active_name = id.name
			return
		end
		if id.light and t >= id.light and t - id.light <= 0.85 then
			shared.boss_active_name = id.name
			return
		end
	else run.cog_identity = nil end
	shared.boss_active_name = nil
end

function spot.final_quiet(hero, t)
	local id = run.cog_identity
	if not id or not id.low or id.room ~= "combat_16_cogliacci_transformed" or id.room ~= run.encounter
		or t < id.at or t - id.at > 9 or run.in_airlock or run.backstage_open or run.in_vestibule
		or run.boss_killed or run.minigame or run.dialog or spot.active or shared.dc_spotlight_active
		or shared.dc_dodger_pending or not ui.fight:Get() or backstage_open() then return false end
	if id.npc and Entity.IsEntity(id.npc) and Entity.IsAlive(id.npc) and not Entity.IsDormant(id.npc) then return false end
	local p = Entity.GetAbsOrigin(hero)
	if not p or #fight.enemies(hero, p, 3400) > 0 or spot.find_any_boss(hero, p) then return false end
	return true
end

function spot.scan(hero, t)
	for k, h in pairs(spot.hooks) do
		if t < h.t0 or t > h.ends then spot.hooks[k] = nil end
	end
	for k, p in pairs(spot.particles) do
		if p.created and t < p.created then
			spot.particles[k] = nil
		elseif p.kind == "light" and t - (p.seen or p.created or t) > 6.0 then
			spot.particles[k] = nil
		elseif p.kind == "hook" and t - (p.created or t) > 4.0 then
			spot.particles[k] = nil
		end
	end

	local boss = spot.boss
	if boss and not (Entity.IsEntity(boss) and Entity.IsAlive(boss) and not Entity.IsDormant(boss) and not Entity.IsSameTeam(hero, boss)
		and fight.room_boss(NPC.GetUnitName(boss), run.encounter)) then
		spot.boss, spot.boss_next = nil, 0
	end
	if not spot.boss then
		if t >= spot.boss_next or t < spot.boss_next - 0.8 then
			spot.boss_next = t + 0.8
			for _, npc in ipairs(fight.world()) do
				if Entity.IsAlive(npc) and not Entity.IsDormant(npc) and not Entity.IsSameTeam(hero, npc)
					and fight.room_boss(NPC.GetUnitName(npc), run.encounter) and spot.is_boss_unit(NPC.GetUnitName(npc), npc) then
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
	local zones = __require("assets.dc_hazard").safe_zones()
	for i, light in ipairs(zones) do lights[i] = light end
	local want_scan = #lights == 0 and (spot.boss ~= nil or wants("DefeatBoss") or next(spot.particles) ~= nil or spot.active)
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
		if #zones == 0 and spot.in_hook(l, t, 10) then sc = sc + 160 end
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

function spot.landing_imminent(h, tti)
	return h.sh ~= "tracking" and tti <= 0.60
end

function spot.landing_safe(hero, x, y, eta, escape, blink)
	local t, pos = now(), Entity.GetAbsOrigin(hero)
	if not pos or not x or not y or not plates.grid_ok(x, y, pos.z)
		or (shared.blocked_at and shared.blocked_at(x, y, t)) then return false end
	if not escape and (shared.dc_dodger_pending or shared.dc_spotlight_active
		or t < (shared.dodge_until or 0) or t < (run.hazard_hold or 0)
		or (run.flee_lock and t < run.flee_lock.t)) then return false end
	if spot.active and not spot.point_inside(x, y, 65) then return false end
	local haz = __require("assets.dc_hazard")
	eta = math.max(0, eta or 0.30)
	if not haz.landing_in_light(x, y, eta) then return false end
	if #haz.active_list() == 0 then return not shared.danger_at or (shared.danger_at(x, y) or 0) <= 0.25 end
	local function safe(px, py, dt)
		local q = haz.query(px, py, t + dt, spot.landing_imminent, 36)
		return not q.outside_safe and q.danger <= 0
	end
	if not (blink or escape) and not safe((x + pos.x) / 2, (y + pos.y) / 2, eta * 0.5) then return false end
	return safe(x, y, eta) and safe(x, y, eta + math.max(0.10, eta * 0.4))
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
			local far = u.prio_destroy or u.big and spot.is_boss_unit(u.name, u.npc)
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
			elseif far or spot.is_reachable(pos, u) then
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

