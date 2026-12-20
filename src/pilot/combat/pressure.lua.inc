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

