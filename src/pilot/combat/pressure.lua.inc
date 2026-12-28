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
	if nm:find("broodmother_egg", 1, true) and PILOT.egg_guard(hero, t) then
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

function PILOT.rescue_time(hero, u, d, hit, t)
	local n = u.npc
	local hp = Entity.GetHealth(n)
	if not hp or hp <= 0 then return end
	local cap = math.max(1, Entity.GetMaxHealth(n) or hp)
	local cache = run.rescue_samples
	if not cache or cache.room ~= run.encounter or cache.owner ~= hero or t < cache.t or t - cache.t > 2 then
		cache = {room = run.encounter, owner = hero}
		run.rescue_samples = cache
	end
	cache.t = t
	local id = Entity.GetIndex(n)
	local row = cache[id]
	if not row or row.npc ~= n or row.cap ~= cap or t - row.seen > 1.2 or hp > row.last then
		row = {npc = n, cap = cap, hp = hp, at = t, rate = 0}
		cache[id] = row
	elseif t - row.at >= 0.5 then
		row.rate = math.max(0, row.hp - hp) / (t - row.at)
		row.at, row.hp = t, hp
	end
	row.seen, row.last = t, hp
	local range = (NPC.GetAttackRange(hero) or 150) + (NPC.GetAttackRangeBonus(hero) or 0)
		+ (NPC.GetHullRadius(hero) or 24) + (u.hull or 24) - 8
	local walk = math.max(0, d - range) / math.max(100, NPC.GetMoveSpeed(hero) or 300)
	local spa = NPC.GetSecondsPerAttack(hero, false) or 0.65
	if spa < 0.15 or spa > 3 then spa = 0.65 end
	local damage = cap <= 30 and 1 or hit * math.max(0.1, NPC.GetArmorDamageMultiplier(n) or 1) * 0.85
	local rate = math.max(row.rate, damage / spa)
	if row.rate > 0 and hp <= row.rate * walk then return end
	return walk + math.max(0, hp - row.rate * walk) / rate, walk
end

function PILOT.boss_race(hero, units, t)
	local b
	for _, u in ipairs(units or {}) do
		if u.big and u.npc and not u.decoy and u.visible ~= false and (u.hp or 0) > 0
			and (u.name or ""):find("cogliacci", 1, true) and spot.is_boss_unit(u.name, u.npc)
			and Entities.Contains(u.npc) and Entity.IsAlive(u.npc) and not Entity.IsDormant(u.npc)
			and not NPC.HasState(u.npc, Enum.ModifierState.MODIFIER_STATE_INVULNERABLE)
			and not fight.transforming(u.npc, u.name, u.hp) then b = u break end
	end
	if not b then return false, math.huge end
	local allies, team = 0, Entity.GetTeamNum(hero)
	for _, a in ipairs(fight.heroes()) do
		if a ~= hero and Entity.IsEntity(a) and Entity.IsAlive(a) and not Entity.IsDormant(a)
			and Entity.GetTeamNum(a) == team and not NPC.IsIllusion(a) and not fight.is_double(a) then allies = allies + 1 end
	end
	local b_hp = b.hp
	local b_max = math.max(1, Entity.GetMaxHealth(b.npc) or b_hp)
	local spa = NPC.GetSecondsPerAttack(hero, false) or 0.65
	if spa < 0.15 or spa > 3 then spa = 0.65 end
	local plan = HERO_PLAN[hero_key(hero)]
	local hit = math.max(45, (NPC.GetMinDamage(hero) or 0) + (NPC.GetBonusDamage(hero) or 0))
	local self_dps = hit / spa * ((plan and plan.attacker) and 1.15 or 1.6)
	local bt = run.boss_dps_t
	if not bt or bt.npc ~= b.npc or bt.room ~= run.encounter or t < bt.seen or t - bt.seen > 3
		or b_max ~= bt.cap or b_hp - bt.last_hp > b_max * 0.25 then
		bt = {npc = b.npc, room = run.encounter, cap = b_max, last_hp = b_hp, last_t = t,
			dps = math.max(350, self_dps * (1 + allies * 0.75))}
		run.boss_dps_t = bt
	else
		local dt = t - bt.last_t
		if dt >= 1.2 then
			local keep = 0.55 ^ (dt / 1.2)
			bt.dps = bt.dps * keep + math.max(0, bt.last_hp - b_hp) / dt * (1 - keep)
			bt.last_hp, bt.last_t = b_hp, t
		end
		if allies == 0 and bt.dps > self_dps * 2.2 then bt.dps = self_dps * 1.4 end
	end
	bt.seen = t
	local ttk = b_hp / math.max(1, bt.dps)
	return (b_hp / b_max <= 0.14 and ttk <= 6.5) or (b_hp <= 12000 and ttk <= 5), ttk, b
end

function PILOT.coffin_ok(hero, hx, hy, box, units, t)
	if not box or not ui.save_coffins or not ui.save_coffins:Get() then return false end
	local n = box.npc
	if not n or not Entities.Contains(n) or not Entity.IsAlive(n) or Entity.IsDormant(n)
		or (box.name or NPC.GetUnitName(n) or ""):lower() ~= "npc_dota_cogliacci_summon_box"
		or not NPC.HasModifier(n, "modifier_dark_carnival_cogliacci_respawn_box")
		or NPC.HasState(n, Enum.ModifierState.MODIFIER_STATE_INVULNERABLE) then return false end
	local d = fight.dist(hx, hy, box.x, box.y)
	if d > 1200 then return false end
	local race, ttk, b = PILOT.boss_race(hero, units, t)
	if race then return false end
	local hit = math.max(45, (NPC.GetMinDamage(hero) or 0) + (NPC.GetBonusDamage(hero) or 0))
	local eta, walk = PILOT.rescue_time(hero, box, d, hit, t)
	local fallback = walk == 0 and (not b or (ttk > 12 and fight.dist(hx, hy, b.x, b.y)
		> (NPC.GetAttackRange(hero) or 150) + (NPC.GetAttackRangeBonus(hero) or 0) + 120))
	local calm = true
	for _, u in ipairs(units or {}) do
		if u.prio_destroy and u.visible ~= false and not u.decoy and fight.dist(hx, hy, u.x, u.y) <= 2100 and not spot.is_bad_target(u.npc, t) then calm = false end
	end
	local ok = eta ~= nil and ((eta <= 8 and eta < ttk) or (calm and eta <= (run.focus == n and 40 or 30) and eta * 2 < ttk) or fallback)
	run.jl("j_coffin", 2, string.format("hp %.0f d %.0f eta %.1f ttk %.1f ok %s", Entity.GetHealth(n) or 0, d, eta or -1, math.min(ttk, 999), tostring(ok)))
	return ok, ok and eta - (run.focus == n and math.max(0.45, eta * 0.5) or 0) or nil
end

function PILOT.yielding(t)
	return t < (shared.dodge_until or 0) or t < (shared.cog_until or 0)
end

function PILOT.wave_exit(units, pos, cap, t, goal, left)
	local pack, weight, near = {}, 0, math.huge
	for _, u in ipairs(units) do
		if not (u.ranged or u.big or u.hero or u.decoy) and u.visible ~= false and (u.hp or 1) > 0 then
			local d = fight.dist(pos.x, pos.y, u.x, u.y)
			if d < 900 then pack[#pack + 1], weight, near = u, weight + (u.threat or 1), math.min(near, d) end
		end
	end
	if #pack < 14 or (weight <= cap and #pack < 28) then return end
	local held = run.wave_run
	if held and (t < held.t or t - held.t >= 1) then held = nil end
	if held and t - held.t < 0.12 then return pos.x + math.cos(held.a) * 300, pos.y + math.sin(held.a) * 300, near end
	local best, way
	local pull = 1 + math.max(0, math.min(1, (45 - (left or 45)) / 33))
	local gone = goal and fight.dist(pos.x, pos.y, goal.x, goal.y)
	for i = 0, 15 do
		local a = i * math.pi / 8
		local ux, uy, reach = math.cos(a), math.sin(a), 0
		for step = 150, 750, 150 do
			if not walkable(pos.x + ux * step, pos.y + uy * step, pos.z, pos.x, pos.y, t) then break end
			reach = step
		end
		if reach >= 300 and clear_line(pos, Vector(pos.x + ux * 300, pos.y + uy * 300, pos.z)) then
			local score = -reach / 150 + (spot.point_hazard(pos.x + ux * 250, pos.y + uy * 250) >= 0.8 and 50 or 0)
			if held then score = score - 2.5 * math.cos(a - held.a) end
			score = score + closed_cost(pos.x + ux * reach, pos.y + uy * reach, pos.z)
			if goal then score = score + pull * (fight.dist(pos.x + ux * 300, pos.y + uy * 300, goal.x, goal.y) - gone) / 300 end
			for _, u in ipairs(pack) do
				local rx, ry = u.x - pos.x, u.y - pos.y
				local along, side = rx * ux + ry * uy, math.abs(rx * uy - ry * ux)
				if along > -60 then
					score = score + (side < 260 and 1 or side < 500 and 0.4 or 0.1) * 72 / #pack / math.max(1, along / 200)
				end
			end
			if not best or score < best then best, way = score, a end
		end
	end
	run.wave_run = way and {t = t, a = way} or nil
	if way then return pos.x + math.cos(way) * 300, pos.y + math.sin(way) * 300, near end
end

function PILOT.clown_swarm(units, x, y, hp)
	if hp >= 0.6 then return false end
	local n = 0
	for _, u in ipairs(units) do
		if u.name == "npc_dota_cogliacci_box_clown" and u.visible ~= false and not u.decoy and (u.hp or 1) > 0
			and fight.dist(x, y, u.x + (u.vx or 0) * 0.18, u.y + (u.vy or 0) * 0.18) < 450 then
			n = n + 1
			if n >= 4 or (hp < 0.45 and n >= 3) then return true end
		end
	end
	return false
end

function PILOT.pack_contact(hero, units, pos, target, t, hp)
	if hp < 0.44 or not target or target.prio_destroy then return false end
	local key = hero_key(hero):gsub("_dc$", "")
	if (key ~= "axe" and key ~= "legion_commander") or not fight.can_strike(hero, target, 0.12) then return false end
	if not clear_line(pos, Vector(target.x, target.y, pos.z)) then return false end
	local p = run.pressure
	if hp <= 0.82 and p and p.room == run.encounter and p.until_t and t >= p.start and t < p.until_t
		and (hp < 0.58 or (p.hits or 0) < 2 or run.pressure_time(hero, p, t) < 2.6) then return false end
	local hits = 0
	for _, u in ipairs(units) do
		if u.prio_destroy or u.hero or u.caster_boss or (u.big and spot.is_stage_boss(u.npc, u.name)) then return false end
		if u.visible ~= false and not u.decoy and (u.hp or 0) > 0 and (u.x - pos.x) ^ 2 + (u.y - pos.y) ^ 2 <= 360 ^ 2 then
			if fight.elite(u) or u.caster then return false end
			if not u.ranged then hits = hits + 1 end
		end
	end
	if hits < 1 then return false end
	local function has(name)
		local a = NPC.GetAbility(hero, name)
		return a ~= nil and (Ability.GetLevel(a) or 0) > 0
	end
	local passive, protected
	if key == "axe" then
		passive = has("axe_counter_helix_dc") or has("axe_counter_helix")
		protected = NPC.HasModifier(hero, "modifier_axe_berserkers_call_armor")
			or NPC.HasModifier(hero, "modifier_item_dark_carnival_relic_red_mist_war_drum_call")
			or NPC.HasModifier(hero, "modifier_item_dark_carnival_relic_raging_rotor_frenzy")
			or NPC.HasModifier(hero, "modifier_axe_battle_hunger_dc")
	else
		passive = has("legion_commander_moment_of_courage_dc") or has("legion_commander_moment_of_courage")
		protected = NPC.HasModifier(hero, "modifier_legion_commander_press_the_attack")
			or NPC.HasModifier(hero, "modifier_legion_commander_press_the_attack_dc")
	end
	if protected then return hits <= 10 or (hits <= 14 and hp >= 0.70) end
	if passive then return hp >= 0.54 and (hits <= 6 or (hits <= 9 and hp >= 0.72)) end
	return hp >= 0.72 and hits <= 4
end

function PILOT.veil_stand(hero, units, target, t, hp)
	if hp < 0.40 or not target or target.prio_destroy or not hero_key(hero):find("muerta", 1, true) then return false end
	local m = NPC.GetModifier(hero, "modifier_muerta_pierce_the_veil_buff")
	if not m or (Modifier.GetDieTime(m) or 0) - t < 0.8 then return false end
	for _, u in ipairs(units) do
		if u.hero or u.caster_boss or (u.caster and u.on_me) or (u.big and spot.is_stage_boss(u.npc, u.name)) then return false end
	end
	return fight.can_strike(hero, target, 0.12)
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
	local dx, dy = hx - b.x, hy - b.y
	local dist = math.sqrt(dx * dx + dy * dy)
	local radius, leave, hp = spot.boss_standoff(b, dist, range, ranged)
	if radius < 60 then return end
	leave = leave ~= nil and dist < leave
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
		or leave
	local cone = not (b.boss_prof and b.boss_prof.no_front_pen)
	local front = cone and dx * fx + dy * fy > 0.57 * dist
	if ready and not close and (ranged or not front or cog) then return end
	if ready and close and ranged and not cog and not leave and Heroes.GetLocal() and hp >= 0.5 then return end
	local ring = spot.active and spot.best and ui.spotlight and ui.spotlight:Get()
	if ranged and not close and not front and dist <= reach and not (ring and not spot.point_inside(hx, hy, 35))
		and not (cog and spot.in_hook({x = hx, y = hy}, t, 40)) and not (shared.danger_at and (shared.danger_at(hx, hy) or 0) > 0) then
		return nil, nil, not ready
	end
	local function score(x, y)
		local d = fight.dist(x, y, b.x, b.y)
		local dot = ((x - b.x) * fx + (y - b.y) * fy) / math.max(1, d)
		local gap = math.min(d, fight.dist(x, y, bx, by))
		return spot_cost(x, y, units, (buffer or 0) * 0.65)
			+ math.abs(radius - d) / 180 + math.max(0, radius - gap - 35) / 65
			+ (cone and (ranged and 1.8 or 3.4) * math.max(0, dot - 0.57) / 0.43 or 0)
			- (cone and dot < -0.34 and 0.6 or 0)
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

function spot.boss_standoff(b, dist, range, ranged)
	local me = Heroes.GetLocal()
	local mh = me and Entity.GetMaxHealth(me) or 0
	local hp = mh > 0 and (Entity.GetHealth(me) or 0) / mh or 1
	local body = me and NPC.GetHullRadius(me) or 24
	local st, prof, hull = b.boss_state or {}, b.boss_prof or {}, b.hull or 48
	local aura = st.aura_r or 0
	if ranged and prof.smash_reach then return math.min(range - 20, prof.smash_reach + body + 30), nil, hp end
	if b.caster_boss then
		if ranged then
			local r = math.max(320, math.min(range - 25, prof.pref_r or 500))
			if aura <= 0 then return r, nil, hp end
			return math.max(r, math.min(range - 10, aura + hull + 35)), math.min(range - 30, aura + hull + 20), hp
		elseif aura > 0 and hp < 0.42 then
			return aura + hull + 45, aura + 30, hp
		end
	elseif b.boss_style == "hybrid" then
		if ranged then return math.max(380, math.min(range - 20, math.max(prof.ranged_min or 470, range * 0.86))), nil, hp end
	elseif ranged then
		local pmin = math.max(prof.ranged_min or 0, st.enraged and st.extra_r or 0)
		local aoe = not b.ranged and (b.aoe_r or 0) > 0 and b.aoe_r + hull + 55 or 0
		if st.enraged and prof.flank_heavy then
			return math.max(330, math.min(range - 20, range * 0.9), pmin, st.extra_r or 650), nil, hp
		elseif st.enraged or hp < 0.45 then
			return math.max(330, range + (st.enraged and 55 or 30), pmin, math.min(aoe, range + 80)), nil, hp
		elseif not (b.on_me or b.closing or (st.cast_r or 0) > 0 or aura > 0) then
			return math.max(310, math.min(range - 25, range * 0.85)), nil, hp
		end
		return math.min(range - 12, math.max(330, range * 0.9, pmin, aoe)), nil, hp
	elseif prof.cull_hp and hp < prof.cull_hp then
		return prof.cull_r or 450, prof.cull_r or 450, hp
	elseif aura > 0 and hp < 0.48 then
		return aura + hull + 45, aura + 30, hp
	elseif st.enraged and prof.flank_heavy then
		return 560, 540, hp
	end
	local reach = range + (b.hull or 24)
	return math.max(math.min(reach - 12, range + 10), math.min(dist, reach)), nil, hp
end

function spot.box_chaser(hero, units, pos, range)
	local pick, score, count, urgent, boss = nil, nil, 0, false, nil
	local hull = NPC.GetHullRadius(hero) or 24
	local reach = math.max(1, range - hull - 8)
	for _, u in ipairs(units) do
		if u.prio_destroy and u.visible ~= false and not u.decoy then return end
		if spot.cog_first(u) then boss = u end
		if u.name == "npc_dota_cogliacci_box_clown" and not u.ally_engaged and u.los_me ~= false
			and u.npc and u.visible ~= false and not u.decoy then
			local dx, dy = u.x - pos.x, u.y - pos.y
			local d2 = dx * dx + dy * dy
			if d2 <= math.min(520, reach) ^ 2 and fight.volley_target(u, true) and not NPC.IsStunned(u.npc) then
				local r = math.max(150, NPC.GetAttackRange(u.npc) or 0) + hull + (u.hull or 24)
				local px, py = dx + (u.vx or 0) * 0.46, dy + (u.vy or 0) * 0.46
				local next_d2 = px * px + py * py
				if next_d2 <= (r + 56) ^ 2 and (u.on_me or u.closing or d2 <= r * r or next_d2 < d2 * 0.80)
					and (d2 <= 185 ^ 2 or clear_line(pos, Vector(u.x, u.y, pos.z))) then
					count = count + 1
					local attack = NPC.IsAttacking(u.npc) and d2 <= (r + 36) ^ 2
					local dmg = math.max(1, (NPC.GetMinDamage(u.npc) or 0) + (NPC.GetBonusDamage(u.npc) or 0))
					local armor = NPC.GetArmorDamageMultiplier and NPC.GetArmorDamageMultiplier(hero) or 1
					local danger = dmg * armor >= Entity.GetHealth(hero) * 0.22
					if attack or danger then urgent = true end
					local rank = (attack and 4 or 0) + (danger and 2 or 0) - math.min(8, u.hits_to_kill or 8) * 0.45
						- math.sqrt(next_d2) / 420 + (run.focus == u.npc and 0.6 or 0)
					if not score or rank > score then pick, score = u, rank end
				end
			end
		end
	end
	if not pick or (count < 2 and not urgent) then return end
	local hit = math.max(1, (NPC.GetMinDamage(hero) or 0) + (NPC.GetBonusDamage(hero) or 0))
	if boss and (boss.hp or 0) > 1 and boss.hp <= hit
		and (boss.x - pos.x) ^ 2 + (boss.y - pos.y) ^ 2 <= reach ^ 2 and fight.boss_available(boss)
		and fight.volley_target(boss, true) and clear_line(pos, Vector(boss.x, boss.y, pos.z)) then
		local armor = NPC.GetArmorDamageMultiplier and NPC.GetArmorDamageMultiplier(boss.npc) or 1
		if Entity.GetHealth(boss.npc) <= hit * math.min(1, armor)
			and Entity.GetHealth(hero) > Entity.GetMaxHealth(hero) * 0.60 then return end
	end
	return pick
end

function spot.resume_window(hero, t)
	local at = shared.dodge_resume_at
	return at and t >= at and t - at <= 2 and t - at <= attack_interval(hero) + 0.20
		and (not shared.last_attack_t or shared.last_attack_t < at)
		and t >= (run.next_order or 0) and t >= (run.hazard_hold or 0) and t >= (shared.dodge_until or 0)
		and t >= (run.manual_until or 0)
		and not (shared.dc_dodger_pending or run.in_airlock or run.dialog or run.minigame
			or fight.lc_duel_live(hero, t) or spot.active or shared.dc_spotlight_active or fight.busy(hero))
		and run.on and ui.fight:Get()
end

function spot.hold_in_range(hero, t, frontline)
	if frontline then set_task("fight", "frontline") else set_task("boss") end
	run.spot, run.mv, run.flee_lock = nil, nil, nil
	if NPC.IsRunning(hero) and not NPC.IsAttacking(hero) and t >= (run.boss_stop_at or 0) then
		run.boss_stop_at = t + 0.20
		order(ORDER.DOTA_UNIT_ORDER_HOLD_POSITION)
		run.last_move = nil
	end
	return true
end

function spot.boss_swing(hero, u, t, point)
	local issued, _, redirected = ext.swing_order(hero, u.npc, t, point)
	if issued ~= true or redirected then return false end
	run.spot, run.mv = nil, nil
	return true
end

function spot.resume_boss(hero, units, pos, target, t, hp, ranged, kiting_now, point, blocked)
	if blocked or hp < 0.40 or (target and target.prio_destroy) or not spot.resume_window(hero, t)
		or spot.point_hazard(pos.x, pos.y) >= 0.25 or (shared.danger_at and (shared.danger_at(pos.x, pos.y) or 0) > 0.25) then return false end
	local solo = #units == 1 and ext.boss_attack_safe(hero, target, pos, hp, ranged)
	local hit
	for _, u in ipairs(units) do
		if u.prio_destroy then return false end
		if u.big and (solo or (not ranged and spot.cog_first(u)) or (not kiting_now and (ranged or hp >= 0.55)))
			and (u.hp or 0) > 1 and fight.boss_available(u) and ext.boss_attack_safe(hero, u, pos, hp, ranged)
			and fight.can_strike(hero, u, 0.12) and clear_line(pos, Vector(u.x, u.y, pos.z))
			and (not hit or u == target or spot.cog_first(u)) then hit = u end
	end
	if not hit or not spot.boss_swing(hero, hit, t, point) then return false end
	set_task("boss")
	run.focus = hit.npc
	return true
end

function spot.ward_in_reach(hero, units, pos, range, t)
	local best, score
	local prev = run.last_move
	for _, u in ipairs(units) do
		if u.name == "npc_dota_pugna_nether_ward" and u.attack_only and u.visible ~= false
			and not u.decoy and (u.hp or 0) > 0 and u.npc and Entity.IsEntity(u.npc)
			and Entity.IsAlive(u.npc) and not Entity.IsDormant(u.npc) and (Entity.GetHealth(u.npc) or 0) > 0
			and not Entity.IsSameTeam(hero, u.npc) and (not NPC.IsVisible or NPC.IsVisible(u.npc))
			and not NPC.HasState(u.npc, Enum.ModifierState.MODIFIER_STATE_INVULNERABLE)
			and not (Enum.ModifierState.MODIFIER_STATE_ATTACK_IMMUNE and NPC.HasState(u.npc, Enum.ModifierState.MODIFIER_STATE_ATTACK_IMMUNE)) then
			local q = Entity.GetAbsOrigin(u.npc)
			local d = q and fight.dist(pos.x, pos.y, q.x, q.y) or math.huge
			if d <= math.min(fight.ward_radius(), range + (u.hull or 24) - 8) and (d <= 165 or clear_line(pos, q)) then
				local keep = prev and prev.issued_attack and prev.attack_target == u.npc and t < (prev.until_t or 0)
				local cost = d + 55 * math.min(8, u.hp) - (keep and 160 or 0)
				if not best or cost < score then best, score = u, cost end
			end
		end
	end
	return best
end

function spot.ward_shot(hero, units, pos, range, t, ready, point)
	if spot.active or shared.dc_spotlight_active or shared.dc_dodger_pending or t < (shared.dodge_until or 0)
		or spot.point_hazard(pos.x, pos.y) >= 0.25 then return false end
	local ward = spot.ward_in_reach(hero, units, pos, range, t)
	if not ward then return false end
	set_task("boss")
	run.focus = ward.npc
	if ready then spot.boss_swing(hero, ward, t, point) end
	return true
end

function run.pressure_time(hero, p, t)
	if not p.first or t - p.first < 0.24 or (p.hits or 0) < 2 then return math.huge end
	local age = math.max(0.6, math.min(1.2, t - p.first))
	local damage = (p.now + p.last) / age
	local regen = NPC.GetHealthRegen and NPC.GetHealthRegen(hero) or 0
	if damage <= regen then return math.huge end
	local hp = Entity.GetHealth(hero)
	if NPC.GetBarriers then
		local ok, b = pcall(NPC.GetBarriers, hero)
		if ok and type(b) == "table" and type(b.all) == "table" then hp = hp + math.max(0, tonumber(b.all.current) or 0) end
	end
	return hp / (damage - regen)
end

function spot.wave_recover(hero, units, pos, target, t, hp, press, standing, swinging, ready)
	if not shared.dodge_resume_at then return false end
	local p = run.pressure
	local burst = hp <= 0.82 and p and p.room == run.encounter and p.until_t and t >= p.start and t < p.until_t
	if not standing and (hp < 0.45 or burst or press >= 3 or (press > 0 and (NPC.IsRanged(hero) or hp < 0.58))) then return false end
	if swinging then return true end
	if not ready or fight.busy(hero) then return false end
	local hit
	for _, u in ipairs(units) do
		if u.prio_destroy or u.caster_boss or (u.big and spot.is_stage_boss(u.npc, u.name)) then return false end
		if (not hit or u == target) and fight.can_strike(hero, u, 0.12) and clear_line(pos, Vector(u.x, u.y, pos.z)) then hit = u end
	end
	if not hit then return false end
	local issued, _, redirected = ext.swing_order(hero, hit.npc, t, attack_point(hero))
	if issued ~= true or redirected then return false end
	run.spot, run.mv, run.focus = nil, nil, hit.npc
	set_task("fight", "resume")
	return true
end


function spot.boss_ranged_gap(boss_tgt, hx, hy, hp, reach)
	local d = fight.dist(hx, hy, boss_tgt.x, boss_tgt.y)
	local bst = boss_tgt.boss_state or {}
	local prof = boss_tgt.boss_prof or {}
	local hazard = math.max(bst.aura_r or 0, bst.cast_r or 0)
	local avoid = not boss_tgt.ranged and not boss_tgt.caster_boss and (boss_tgt.on_me or boss_tgt.closing)
	local near = avoid and ((NPC.GetAttackRange(boss_tgt.npc) or 150) + (boss_tgt.hull or 48) + 122) or 0
	if prof.life_stealer and spot.boss_front_dot(boss_tgt.npc, hx, hy) > 0.62 then near = math.max(near, (prof.aoe_r or 460) + 95) end
	local walk = d > reach and reach - 35 >= near and (hazard <= 0 or reach > hazard + 110)
		and not (prof.cull_hp and hp < prof.cull_hp and reach - 35 < (prof.cull_r or 450))
	return d, near, walk
end

function spot.boss_ranged_close(boss_tgt, hx, hy, hp, range, hero)
	local reach = math.max(1, range - (NPC.GetHullRadius(hero) or 24) - 8)
	local d, near = spot.boss_ranged_gap(boss_tgt, hx, hy, hp, reach)
	return d <= reach and d < near
end

