local bex_mem = {last_seen = 0}

do
	local function bex_is_boss(u)
		if not u then return false end
		if u.hero then return true end
		if NPC.IsBoss and NPC.IsBoss(u.npc) then return true end
		local un = u.name
		if un and (un:find("_automaton$") or un:find("cogliacci", 1, true) or un:find("_boss_", 1, true)) then
			return true
		end
		return false
	end

	local function bex_get_ab(hero, base)
		local ab = NPC.GetAbility(hero, base)
		if ab and not Ability.IsHidden(ab) and (Ability.GetLevel(ab) or 0) > 0 then return ab end
		return NPC.GetAbility(hero, base .. "_dc") or ab
	end

	local function bex_in_mass(hero)
		local eng = bex_get_ab(hero, "bex_engorge")
		if eng and (Ability.GetLevel(eng) or 0) > 0 and not Ability.IsHidden(eng) then
			return true
		end
		for _, m in ipairs(NPC.GetModifiers(hero) or {}) do
			local mn = (Modifier.GetName(m) or ""):lower()
			if mn:find("bex_howling_mass", 1, true) then return true end
		end
		return false
	end

	function fight.bex_mass_active(hero)
		return (NPC.GetUnitName(hero) or ""):find("bex", 1, true) ~= nil and bex_in_mass(hero)
	end

	local function bex_is_mad(npc)
		return NPC.HasModifier(npc, "modifier_bex_madness_mad")
			or NPC.HasModifier(npc, "modifier_bex_mad")
			or NPC.HasModifier(npc, "modifier_bex_mouth_of_madness_mad")
	end

	local function bex_allowed(ab, base, allow_fn)
		local nm = ab and Ability.GetName(ab) or base
		if allow_fn then
			if allow_fn(nm) == false or allow_fn(base) == false then return false end
			return true
		end
		return fight.spell_on(nm) and (nm == base or fight.spell_on(base))
	end

	local function wipe(hero)
		for k in pairs(bex_mem) do bex_mem[k] = nil end
		bex_mem.hero = hero
	end

	local function value(ab, key, fallback)
		local n = ab and special(ab, {key}) or 0
		return n > 0 and n or fallback
	end

	local function reach(ab, bonus, fallback)
		local r = Ability.GetCastRange(ab) or 0
		return (r > 0 and r or fallback) + bonus
	end

	local function real(u)
		return not u.immune and not u.decoy and not u.attack_only and u.visible ~= false
			and (u.hp or 1) > 0 and u.npc and Entity.IsEntity(u.npc) and Entity.IsAlive(u.npc)
	end

	local function ally(hero, a)
		return a and a ~= hero and Entity.IsEntity(a) and Entity.IsAlive(a) and not Entity.IsDormant(a)
			and Entity.IsSameTeam(hero, a) and not NPC.IsIllusion(a)
	end

	local function issued(ctx, ab, reason, extra)
		mark(ab)
		ctx.cast_name = Ability.GetName(ab)
		ctx.aim_log = reason
		return "cast", (Ability.GetCastPoint(ab, true) or 0.2) + (extra or 0)
	end

	local function forecast(u, t)
		if disabled(u.npc) then return u.x, u.y end
		return u.x + (u.vx or 0) * t, u.y + (u.vy or 0) * t
	end

	local function in_beam(rx, ry, dx, dy, range, start_w, end_w, pad)
		local along = rx * dx + ry * dy
		if along < 0 or along > range + pad then return false end
		local half = start_w + (end_w - start_w) * math.min(1, along / range) + pad
		return math.abs(rx * dy - ry * dx) <= half
	end

	local function blood_pact(hero)
		local item = NPC.GetItem(hero, "item_bloodstone", false)
		return item and fight.item_buff_active(hero, item) or false
	end

	local function htk(ctx, u)
		return u.hits_to_kill or math.max(1, (u.hp or 0) / (ctx.hit or 1))
	end

	local function shooter(u)
		local r = u.reach or ((NPC.GetAttackRange(u.npc) or 0) + (u.hull or 24))
		local ranged = u.ranged or (NPC.IsRanged and NPC.IsRanged(u.npc)) or (u.name or ""):find("ranged_clown", 1, true) ~= nil
		return ranged, r
	end

	local function shriek_cast(hero, ctx, ab, mass, t)
		if ctx.dodge_pending or ctx.spotlight then return false end
		local leech = ctx.leech == true
		local behavior = Ability.GetBehavior(ab, false) or 0
		local radial = mass or (has(behavior, B_NO_TARGET) and not has(behavior, B_POINT))
			or value(ab, "permanent_radial_shriek", 0) > 0
		if not radial then
			if ctx.exit_rush or ctx.breakout or ctx.pressure
				or (not leech and ((ctx.hp or 1) <= 0.26 or (ctx.kiting and (ctx.hp or 1) < 0.40))) then return false end
			local hx, hy = origin(hero)
			local close, ring, shooters = 0, 0, 0
			for _, u in ipairs(ctx.units) do
				if not disabled(u.npc) and not bex_is_mad(u.npc) then
					local px, py = forecast(u, 0.35)
					local d = math.min(dist(hx, hy, u.x, u.y), dist(hx, hy, px, py))
					if d < 265 then close = close + 1 end
					if d < 370 then ring = ring + 1 end
					local ranged, r = shooter(u)
					if ranged and d <= math.max(760, r + 65) then shooters = shooters + 1 end
					if close >= 3 or ring >= 5 then return false end
					if not leech and (ctx.kiting or (ctx.hp or 1) < 0.67)
						and (shooters >= 2 or (shooters >= 1 and ring >= 2) or (close >= 1 and ring >= 3)) then return false end
				end
			end
		end
		local range = radial and value(ab, "radial_blast_radius", 550) or reach(ab, NPC.GetCastRangeBonus(hero) or 0, 1100)
		local start_w, end_w = value(ab, "projectile_width_start", 80), value(ab, "projectile_width_end", 300)
		local speed = value(ab, radial and "radial_blast_speed" or "projectile_speed", radial and 750 or 1500)
		local cp = Ability.GetCastPoint(ab, false) or 0.3
		local x, y = origin(hero)
		local whistle = fight.has_relic(hero, "curse_whistle")
		local frost = fight.has_relic(hero, "frostbite_skull")
		local targets = {}
		local function add(rx, ry, pad, score, kind, solid, save)
			if rx * rx + ry * ry <= (range + pad + 20) ^ 2 then
				targets[#targets + 1] = {x = rx, y = ry, pad = pad, weight = score, kind = kind, solid = solid, save = save}
				return targets[#targets]
			end
		end
		for _, u in ipairs(ctx.units or {}) do
			if real(u) then
				local px, py = forecast(u, math.min(1, cp + dist(x, y, u.x, u.y) / speed + 0.07))
				local hp = u.hp or Entity.GetHealth(u.npc)
				local frac = hp / math.max(1, Entity.GetMaxHealth(u.npc))
				local boss = bex_is_boss(u) and (hp >= 350 or frac >= 0.15)
				local elite = u.big and (hp >= 450 or frac >= 0.25)
				local solid = boss or hp >= 220 or frac >= 0.35
				local w = boss and 7 or elite and 4 or solid and 2 or 0.4
				if disabled(u.npc) or bex_is_mad(u.npc) then w = w + 0.6 end
				local v = add(px - x, py - y, (u.hull or 24) * 0.45, w, boss and "boss" or elite and "elite" or "mob", solid)
				if v and (frost or leech) and hp >= 320 then
					local fx, fy = forecast(u, math.min(1.65, cp + dist(x, y, u.x, u.y) / speed + 0.78))
					v.fx, v.fy = fx - x, fy - y
				end
			end
		end
		if whistle then
			for _, a in ipairs(fight.heroes()) do
				if ally(hero, a) then
					local hp, max = Entity.GetHealth(a), math.max(1, Entity.GetMaxHealth(a))
					if hp < max * 0.86 and max - hp >= 65 then
						local p = Entity.GetAbsOrigin(a)
						local critical = hp <= max * 0.50
						add(p.x - x, p.y - y, 0, (critical and 9 or 2) + (1 - hp / max) * 4, "ally", false, critical)
					end
				end
			end
		end
		local best, dx, dy, detail
		local function evaluate(ax, ay)
			local score, hits, solid, elite, boss, saves, critical, sustained = 0, 0, 0, 0, 0, 0, 0, 0
			for _, v in ipairs(targets) do
				if (radial and v.x * v.x + v.y * v.y <= (range + v.pad) ^ 2)
					or (not radial and in_beam(v.x, v.y, ax, ay, range, start_w, end_w, v.pad)) then
					score = score + v.weight
					if not radial then score = score - math.abs(v.x * ay - v.y * ax) * 0.001 end
					if v.kind == "ally" then
						saves = saves + 1
						if v.save then critical = critical + 1 end
					else
						hits = hits + 1
						if v.solid then solid = solid + 1 end
						if v.fx and ((radial and v.fx ^ 2 + v.fy ^ 2 <= range ^ 2)
							or (not radial and in_beam(v.fx, v.fy, ax, ay, range, start_w, end_w, 0))) then
							sustained = sustained + 1
							score = score + 1.25
						end
						if v.kind == "boss" then boss = boss + 1 elseif v.kind == "elite" then elite = elite + 1 end
					end
				end
			end
			local enough = (leech and solid >= 2 and sustained >= 1) or boss > 0 or critical > 0 or saves >= 2 or (saves > 0 and solid >= 1)
				or (solid >= 2 and (hits >= 4 or radial and hits >= 3 or elite >= 1))
				or solid >= 3 or (radial and elite > 0 and score >= 4.5)
				or (sustained >= 2 and not ctx.kiting and (ctx.hp or 1) >= 0.6 and (ctx.mana or 1) >= 0.35)
			if enough and (not best or score > best) then
				best, dx, dy = score, ax, ay
				detail = string.format(" %s hits=%d heal=%d", radial and "mass" or "beam", hits, saves) .. (leech and " bloodpact" or "")
					.. (frost and " frost=" .. sustained or "")
			end
		end
		if radial then
			evaluate(0, 0)
		else
			local seen = {}
			local function direction(ax, ay)
				local d = math.sqrt(ax * ax + ay * ay)
				if d < 1 then return end
				local bin = math.floor(math.atan(ay, ax) * 44)
				if not seen[bin] then
					seen[bin] = true
					evaluate(ax / d, ay / d)
				end
			end
			local sx, sy = 0, 0
			for i, v in ipairs(targets) do
				direction(v.x, v.y)
				sx, sy = sx + v.x, sy + v.y
				if #targets <= 10 then
					for j = i + 1, #targets do direction(v.x + targets[j].x, v.y + targets[j].y) end
				end
			end
			direction(sx, sy)
		end
		if not best then return false end
		local accepted
		if radial then
			accepted = Ability.CastNoTarget(ab, false, ctx.push == true, true, ctx.tag)
		else
			local d = math.min(540, range)
			local p = Vector(x + dx * d, y + dy * d, Entity.GetAbsOrigin(hero).z)
			if not fight.cast_route_ok(ctx.tag, ab, p) then return false end
			accepted = Ability.CastPosition(ab, p, false, ctx.push == true, true, ctx.tag)
		end
		if accepted == false then return false end
		bex_mem.shriek_t, bex_mem.shriek_mass, bex_mem.shriek_dx, bex_mem.shriek_dy = t, radial, dx, dy
		bex_mem.beam = {hero = hero, tag = ctx.tag, ability = ab, hp = Entity.GetHealth(hero), windup = math.max(cp, 0.30) + 0.14,
			range = range, start_w = start_w, end_w = end_w, whistle = whistle,
			until_age = 0.85 + math.min(10, value(ab, "AbilityDuration", 4))}
		return issued(ctx, ab, detail)
	end

	local function active_stop(hero, spotlight)
		local stop = bex_get_ab(hero, "bex_shriek_stop")
		if not stop or Ability.IsHidden(stop) or (Ability.GetLevel(stop) or 0) <= 0 then return end
		if not NPC.IsChannellingAbility(hero) and bex_in_mass(hero) then
			if not spotlight then return end
			local cur = bex_get_ab(hero, "bex_shriek")
			if not (NPC.HasModifier(hero, "modifier_bex_shriek") or (cur and Ability.IsHidden(cur))) then return end
		end
		local beam = bex_mem.beam
		if beam and beam.hero == hero then
			local age = GameRules.GetGameTime() - (bex_mem.shriek_t or 0)
			if age >= 0 and age <= beam.until_age then return stop end
		end
		if NPC.IsChannellingAbility(hero) or NPC.HasModifier(hero, "modifier_bex_shriek") then return stop end
		local ab = bex_get_ab(hero, "bex_shriek")
		if ab and Ability.IsHidden(ab) then return stop end
	end

	function fight.bex_shrieking(hero, spotlight)
		return hero ~= nil and Entity.IsAlive(hero) and (NPC.GetUnitName(hero) or ""):find("bex", 1, true) ~= nil
			and active_stop(hero, spotlight) ~= nil
	end

	local function end_beam(hero, stop, tag, push, reason)
		if not stop or not ready(hero, stop) then return false end
		if Ability.CastNoTarget(stop, false, push == true, true, tag or "dc_bex") == false then return false end
		mark(stop)
		bex_mem.beam = nil
		log("bex: shriek_stop", reason, string.format("hp=%.0f%%", Entity.GetHealth(hero) * 100 / math.max(1, Entity.GetMaxHealth(hero))))
		return true
	end

	function fight.bex_evade(hero, t, tag, spotlight)
		if not hero or not Entity.IsAlive(hero) or not (NPC.GetUnitName(hero) or ""):find("bex", 1, true) then return false end
		local stop = active_stop(hero, spotlight)
		if end_beam(hero, stop, tag, false, "escape") then return true end
		local beam = bex_mem.beam
		if not beam or beam.hero ~= hero or beam.tag ~= tag or bex_mem.shriek_mass or bex_in_mass(hero) then return false end
		local age = t - (bex_mem.shriek_t or 0)
		if age < 0 or age > beam.until_age or NPC.IsStunned(hero) then return false end
		local ab = beam.ability
		local winding = age <= beam.windup and ab and Entity.IsAbility(ab) and Ability.IsInAbilityPhase(ab)
		if not winding and not ((stop or NPC.HasModifier(hero, "modifier_bex_shriek"))
			and NPC.IsChannellingAbility(hero)) then return false end
		local player = Players.GetLocal()
		if not player or Player.PrepareUnitOrders(player, Enum.UnitOrder.DOTA_UNIT_ORDER_STOP, nil, Vector(0, 0, 0), nil,
			Enum.PlayerOrderIssuer.DOTA_ORDER_ISSUER_PASSED_UNIT_ONLY, hero, false, false, false, true, tag) == false then return false end
		bex_mem.beam = nil
		log("bex: cancel", winding and "windup" or "channel", string.format("%.2fs", age))
		return true
	end

	function fight.bex_check_shriek_stop(hero, units, tag, push, danger_fn)
		if not hero or not Entity.IsAlive(hero) or not (NPC.GetUnitName(hero) or ""):find("bex", 1, true) then return false end
		local stop = active_stop(hero)
		if not stop then return false end
		local x, y = origin(hero)
		local hp = Entity.GetHealth(hero) / math.max(1, Entity.GetMaxHealth(hero))
		local t = GameRules.GetGameTime()
		local reason
		local beam = bex_mem.beam
		if beam and beam.hero == hero and not bex_mem.shriek_mass and beam.hp
			and t >= (bex_mem.shriek_t or t) and t - bex_mem.shriek_t <= beam.until_age
			and beam.hp - Entity.GetHealth(hero) >= Entity.GetMaxHealth(hero) * 0.18 then
			reason = "losing_hp"
		elseif (hp <= 0.26 and not blood_pact(hero)) or (danger_fn and (danger_fn(x, y) or 0) > 0) then
			reason = "danger"
		else
			local age = t - (bex_mem.shriek_t or 0)
			if age >= 0 and age < 0.37 then return false end
			local b = bex_mem.beam
			if not b or b.hero ~= hero or age > b.until_age or age < 0 then return false end
			local dx, dy = bex_mem.shriek_dx, bex_mem.shriek_dy
			local radial = bex_mem.shriek_mass
			local function covers(px, py, pad)
				if radial then return dist(x, y, px, py) <= b.range + pad end
				return in_beam(px - x, py - y, dx, dy, b.range, b.start_w, b.end_w, pad)
			end
			local useful = false
			for _, u in ipairs(units or {}) do
				if real(u) and covers(u.x, u.y, (u.hull or 24) * 0.5 + 22) then
					useful = true
					break
				end
			end
			if not useful and b.whistle then
				for _, a in ipairs(fight.heroes()) do
					if ally(hero, a) and Entity.GetHealth(a) < Entity.GetMaxHealth(a) * 0.97 then
						local p = Entity.GetAbsOrigin(a)
						if covers(p.x, p.y, 16) then
							useful = true
							break
						end
					end
				end
			end
			if useful then
				b.empty = nil
				return false
			end
			b.empty = b.empty or t
			if t - b.empty < 0.17 then return false end
			reason = "empty"
		end
		return end_beam(hero, stop, tag, push, reason)
	end

	local function can_use(hero, ctx, name, allow)
		local ab = bex_get_ab(hero, name)
		if ab and ready(hero, ab) and bex_allowed(ab, name, allow) and fight.cast_window(ab, ctx) then return ab end
	end

	local function grasp_cast(hero, ctx, grasp, horrors, t)
		local range = reach(grasp, NPC.GetCastRangeBonus(hero) or 0, 700)
		local lvl = math.max(1, math.min(4, Ability.GetLevel(grasp) or 1))
		local radius = value(grasp, "tentacle_range", 375 + lvl * 50)
		local duration = value(grasp, "duration", 3)
		local delay = Ability.GetCastPoint(grasp, false) or 0
		local bonds = fight.has_relic(hero, "fatal_bonds")
		local fertile = horrors and (Ability.GetLevel(horrors) or 0) > 0 and fight.has_relic(hero, "fertile_wraps")
		local dot = value(grasp, "damage_per_second", 5 + 5 * lvl)
		local pull = value(grasp, "pull_damage", 30 + 30 * lvl)
		local x, y = origin(hero)
		local best, score, hits, spawns
		local function consider(a)
			local p = Entity.GetAbsOrigin(a)
			if dist(x, y, p.x, p.y) > range then return end
			local n, s, k, valuable = 0, 0, 0, false
			for _, u in ipairs(ctx.units) do
				local px, py = forecast(u, delay)
				if dist(px, py, p.x, p.y) <= radius then
					n, s = n + 1, s + (u.weight or 1)
					if u.big or bex_is_boss(u) then valuable = true end
					if fertile and (u.hp or math.huge) <= 0.75 * (dot * duration + pull) then
						k, s = k + 1, s + 1.6
					end
				end
			end
			if n == 0 or (n < 2 and not valuable and s < 2.5 and k == 0) then return end
			local hp = Entity.GetHealth(a) / math.max(1, Entity.GetMaxHealth(a))
			if a == hero then hp = math.min(hp, ctx.hp or 1) end
			if (a ~= hero or not ctx.mass) and (hp < 0.35 or (a == hero and (ctx.kiting or ctx.exit_rush))) then return end
			if bonds and n >= 2 then s = s + 0.15 * n * (n - 1) end
			if hp < 0.56 then s = s * 0.56 end
			if not score or s > score then best, score, hits, spawns = a, s, n, k end
		end
		consider(hero)
		for _, a in ipairs(fight.heroes()) do
			if ally(hero, a) then consider(a) end
		end
		if not best or not fight.cast_route_ok(ctx.tag, grasp, Entity.GetAbsOrigin(best)) then return false end
		if fight.target_order(ctx, grasp, best) == false then return false end
		local captured, p = {}, Entity.GetAbsOrigin(best)
		for _, u in ipairs(ctx.units) do
			if dist(u.x, u.y, p.x, p.y) <= radius then captured[u.npc] = true end
		end
		bex_mem.grasp = {anchor = best, at = t + duration + delay, latch = value(grasp, "latch_range", 600 + lvl * 50), targets = captured}
		return issued(ctx, grasp, string.format(" anchor=%s hits=%d fragile=%d%s", best == hero and "self" or "ally", hits, spawns, bonds and " bonds" or ""))
	end

	local function horrors_cast(hero, ctx, ab, t)
		local range = reach(ab, NPC.GetCastRangeBonus(hero) or 0, 900)
		local radius = value(ab, "impact_radius", 275)
		local flight = value(ab, "projectile_travel_time", 0.75) + (Ability.GetCastPoint(ab, false) or 0.3)
		local min_d = value(ab, "min_range", 200)
		local blast = fight.has_relic(hero, "bloated_bilesac")
		local x, y = origin(hero)
		local cx, cy, score, hits = fight.best_circle(x, y, ctx.units, radius, range, flight, ctx.focus, blast)
		local why = blast and "burst" or "cluster"
		local pull = bex_mem.grasp
		if pull and (t > pull.at + 0.35 or not Entity.IsEntity(pull.anchor) or not Entity.IsAlive(pull.anchor)) then
			bex_mem.grasp, pull = nil, nil
		end
		if pull then
			local p = Entity.GetAbsOrigin(pull.anchor)
			local n = 0
			for _, u in ipairs(ctx.units) do
				if pull.targets[u.npc] and dist(u.x, u.y, p.x, p.y) <= pull.latch then n = n + 1 end
			end
			if n >= 2 and n > (hits or 0) and dist(x, y, p.x, p.y) <= range then
				if t + flight < pull.at + 0.05 then
					if (hits or 0) < 2 and (score or 0) < 2.5 then return false end
				elseif t + flight <= pull.at + 0.48 then
					cx, cy, hits, why = p.x, p.y, n, "pull"
				end
			end
		end
		if not cx then return false end
		local dx, dy = cx - x, cy - y
		local len = math.sqrt(dx * dx + dy * dy)
		if len < min_d and min_d <= range then
			if len < 1 then dx, dy, len = 1, 0, 1 end
			cx, cy = x + dx / len * min_d, y + dy / len * min_d
		end
		local solid, major = 0, false
		if why ~= "pull" then
			hits = 0
			for _, u in ipairs(ctx.units) do
				local px, py = forecast(u, flight)
				if dist(px, py, cx, cy) <= radius + (u.hull or 24) * 0.5 then
					hits = hits + 1
					if u.big or bex_is_boss(u) then major = true end
					if htk(ctx, u) > 1.2 then solid = solid + 1 end
				end
			end
		end
		if hits < 1 or (hits == 1 and not major and (solid == 0 or (ctx.mana or 1) < 0.40)) then return false end
		local p = Vector(cx, cy, Entity.GetAbsOrigin(hero).z)
		if dist(x, y, cx, cy) > range + 1 or not fight.cast_route_ok(ctx.tag, ab, p) then return false end
		if Ability.CastPosition(ab, p, false, ctx.push == true, true, ctx.tag) == false then return false end
		bex_mem.impact = {x = cx, y = cy, at = t + flight, r = radius}
		return issued(ctx, ab, string.format(" %s hits=%d eta=%.2f", why, hits, flight))
	end

	local function tendril_cast(hero, ctx, ab)
		local x, y = origin(hero)
		local range = reach(ab, NPC.GetCastRangeBonus(hero) or 0, 900)
		local r = value(ab, "attack_range", 800)
		local cp = Ability.GetCastPoint(ab, false) or 0.3
		local speed = value(ab, "spawn_projectile_speed", 2000)
		local pool, focus = ctx.units, ctx.focus
		if ctx.boss_fight and not ctx.bex_retreat and fight.boss_available(ctx.boss_u)
			and not ctx.boss_u.immune and dist(x, y, ctx.boss_u.x, ctx.boss_u.y) <= range + r * 0.68 then
			for _, v in ipairs(ctx.units) do
				if v.npc == ctx.boss_u.npc then
					pool, focus = {v}, v
					break
				end
			end
		end
		local u = fight.best_unit(x, y, pool, range + r * 0.68, 0, focus, true)
		if not u then return false end
		local delay = cp + math.min(range, dist(x, y, u.x, u.y)) / speed
		local px, py, _, hits = fight.best_circle(x, y, pool, r * 0.68, range, delay, focus, true)
		if not px or hits < 1 then return false end
		local worth = 0
		for _, v in ipairs(ctx.units) do
			local ax, ay = forecast(v, delay)
			if dist(px, py, ax, ay) <= r then
				if v.big or bex_is_boss(v) then
					worth = worth + 3
				elseif htk(ctx, v) > 1.8 then
					worth = worth + 1
				end
			end
		end
		if worth < 3 then return false end
		local flags = Ability.GetBehavior(ab, false) or 0
		local accepted
		if has(flags, B_POINT) and not has(flags, B_NO_TARGET) then
			local p = Vector(px, py, Entity.GetAbsOrigin(hero).z)
			if not fight.cast_route_ok(ctx.tag, ab, p) then return false end
			accepted = Ability.CastPosition(ab, p, false, ctx.push == true, true, ctx.tag)
		elseif has(flags, B_UNIT) and not has(flags, B_NO_TARGET) then
			if dist(x, y, u.x, u.y) > range or not fight.cast_route_ok(ctx.tag, ab, Entity.GetAbsOrigin(u.npc)) then return false end
			accepted = fight.target_order(ctx, ab, u.npc)
		else
			if dist(x, y, u.x, u.y) > r then return false end
			accepted = Ability.CastNoTarget(ab, false, ctx.push == true, true, ctx.tag)
		end
		if accepted == false then return false end
		return issued(ctx, ab, " coverage=" .. hits)
	end

	local function engorge(hero, ctx, t, orb, allow)
		local ab = can_use(hero, ctx, "bex_engorge", allow)
		if not ab or bex_mem.eaten or not bex_allowed(bex_get_ab(hero, "bex_howling_mass"), "bex_howling_mass", allow) then return end
		local radius = value(ab, "radius", 350)
		local cp = Ability.GetCastPoint(ab, false) or 0.3
		local hx, hy = origin(hero)
		local victims, n, important = {}, 0, false
		for _, u in ipairs(ctx.units) do
			local px, py = forecast(u, cp)
			if dist(hx, hy, px, py) <= radius then
				n = n + 1
				victims[u.npc] = true
				if (u.big or bex_is_boss(u)) and (orb or (u.hp or 0) > 0.22 * math.max(1, Entity.GetMaxHealth(u.npc))) then important = true end
			end
		end
		if n == 0 then return end
		if n == 1 and not important and not (ctx.breakout or ctx.pressure or (ctx.hp or 1) <= 0.45) then
			local expiring = false
			for _, m in ipairs(NPC.GetModifiers(hero) or {}) do
				if (Modifier.GetName(m) or ""):find("bex_howling_mass", 1, true) then
					local left = (Modifier.GetDieTime(m) or 0) - t
					if left > cp and left <= 1.35 + cp then
						expiring = true
						break
					end
				end
			end
			if not expiring then return end
		end
		if Ability.CastNoTarget(ab, false, ctx.push == true, true, ctx.tag) == false then return end
		bex_mem.eaten = {ab = ab, victims = victims, check = t + cp + 0.25, release = t + cp + value(ab, "engorge_duration", 2)}
		return issued(ctx, ab, " targets=" .. n .. (ctx.exit_rush and " travel" or ""))
	end

	function fight.bex_step(hero, ctx, allow_fn)
		if not (NPC.GetUnitName(hero) or ""):find("bex", 1, true) or ctx.dodge_only or ctx.dodge_pending
			or NPC.HasState(hero, SILENCED) or NPC.IsStunned(hero) or NPC.HasState(hero, HEXED)
			or NPC.IsChannellingAbility(hero) then return false end
		fight.i3_ctx(ctx)
		local t = GameRules.GetGameTime()
		if bex_mem.hero ~= hero or t < (bex_mem.last_seen or 0) or (bex_mem.last_seen or 0) <= 0 then wipe(hero) end
		bex_mem.last_seen = t
		local mass = bex_in_mass(hero)
		local eaten = bex_mem.eaten
		if eaten and (not mass or t >= eaten.release or (t >= eaten.check and Entity.IsAbility(eaten.ab)
			and not Ability.IsHidden(eaten.ab) and (Ability.GetCooldown(eaten.ab) or 0) <= 0 and not Ability.IsInAbilityPhase(eaten.ab))) then
			bex_mem.eaten, eaten = nil, nil
		end
		local units = {}
		for _, u in ipairs(ctx.units or {}) do
			if real(u) and not (eaten and eaten.victims[u.npc]) then units[#units + 1] = u end
		end
		local n = #units
		local whistle = fight.has_relic(hero, "curse_whistle")
		if n == 0 and not whistle then return false end
		local c = setmetatable({units = units, mass = mass, hit = math.max(1, attack_damage(hero))}, {__index = ctx})
		local function forward(state, cp)
			ctx.cast_name, ctx.aim_log = c.cast_name, c.aim_log
			return state, cp
		end
		local x, y = origin(hero)
		local orb = fight.has_relic(hero, "engorgers_orb")
		local shriek = can_use(hero, c, "bex_shriek", allow_fn)
		local done, delay
		if mass and n > 0 then
			done, delay = engorge(hero, c, t, orb, allow_fn)
			if done then return forward(done, delay) end
		end
		if shriek and n > 0 and (mass or not (c.exit_rush or c.breakout))
			and (c.hp or 1) <= 0.60 and blood_pact(hero)
			and not (c.danger_fn and (c.danger_fn(x, y) or 0) > 0) then
			c.leech = true
			done, delay = shriek_cast(hero, c, shriek, mass, t)
			if done then return forward(done, delay) end
			shriek = nil
		end
		if shriek and whistle and (c.hp or 1) > 0.26 then
			local urgent = false
			local cover = mass and value(shriek, "radial_blast_radius", 550) or reach(shriek, NPC.GetCastRangeBonus(hero) or 0, 1100)
			for _, a in ipairs(fight.heroes()) do
				if ally(hero, a) and Entity.GetHealth(a) < Entity.GetMaxHealth(a) * 0.45 then
					local p = Entity.GetAbsOrigin(a)
					if dist(x, y, p.x, p.y) <= cover then
						urgent = true
						break
					end
				end
			end
			if urgent or n == 0 then
				done, delay = shriek_cast(hero, c, shriek, mass, t)
				if done then return forward(done, delay) end
				shriek = nil
			end
		end
		if n == 0 then return false end
		local horrors = bex_get_ab(hero, "bex_cosmic_horrors")
		local grasp = can_use(hero, c, "bex_eldritch_grasp", allow_fn)
		local last = bex_mem.grasp
		if last and t > last.at + 0.4 then bex_mem.grasp, last = nil, nil end
		if grasp and not last then
			done, delay = grasp_cast(hero, c, grasp, horrors, t)
			if done then return forward(done, delay) end
		end
		if not mass then
			local ult = can_use(hero, c, "bex_howling_mass", allow_fn)
			if ult then
				local near, strong, kills, major, finale = 0, 0, 0, false, false
				for _, u in ipairs(units) do
					local px, py = forecast(u, Ability.GetCastPoint(ult, false) or 0.3)
					if dist(x, y, px, py) <= (orb and 600 or 570) then
						near = near + 1
						if u.big or bex_is_boss(u) then major = true end
						if u.name == "npc_dota_boss_cogliacci" or u.name == "npc_dota_practice_cogliacci" then finale = true end
						if htk(c, u) > 2 then strong = strong + 1 else kills = kills + 1 end
					end
				end
				local worthwhile = major or (near >= 3 and strong >= 2 and precious_ok(c))
					or (orb and near >= 3 and (kills >= 2 or strong >= 3))
				if finale and near < 3 and not orb then worthwhile = false end
				if worthwhile and (c.hp or 1) > 0.32 and Ability.CastNoTarget(ult, false, c.push == true, true, c.tag) ~= false then
					return forward(issued(c, ult, (orb and " orb" or " mass") .. " nearby=" .. near, 0.28))
				end
			end
		end
		if mass and shriek then
			done, delay = shriek_cast(hero, c, shriek, true, t)
			if done then return forward(done, delay) end
			shriek = nil
		end
		local pending = bex_mem.impact
		if pending and t >= pending.at + 0.08 then bex_mem.impact, pending = nil, nil end
		if not pending and horrors and ready(hero, horrors) and bex_allowed(horrors, "bex_cosmic_horrors", allow_fn)
			and fight.cast_window(horrors, c) then
			done, delay = horrors_cast(hero, c, horrors, t)
			if done then return forward(done, delay) end
		end
		local tendril = can_use(hero, c, "bex_tendril", allow_fn)
		if tendril then
			done, delay = tendril_cast(hero, c, tendril)
			if done then return forward(done, delay) end
		end
		if shriek then
			done, delay = shriek_cast(hero, c, shriek, mass, t)
			if done then return forward(done, delay) end
		end
		return false
	end

	function fight.bex_cover(hero, ctx, goal, allow)
		if not goal or ctx.dodge_pending or ctx.spotlight or bex_in_mass(hero)
			or NPC.HasState(hero, SILENCED) or NPC.HasState(hero, HEXED)
			or NPC.IsStunned(hero) or NPC.IsChannellingAbility(hero) then return false end
		local ab = can_use(hero, ctx, "bex_cosmic_horrors", allow)
		if not ab then return false end
		local t = GameRules.GetGameTime()
		if bex_mem.hero ~= hero or t < (bex_mem.last_seen or 0) then wipe(hero) end
		if bex_mem.impact and t < bex_mem.impact.at + 0.12 then return false end
		bex_mem.last_seen = t
		local x, y = origin(hero)
		local dx, dy = goal.x - x, goal.y - y
		local d = math.sqrt(dx * dx + dy * dy)
		if d < 90 then return false end
		local ux, uy = dx / d, dy / d
		local radius = value(ab, "impact_radius", 275)
		local flight = value(ab, "projectile_travel_time", 0.75) + (Ability.GetCastPoint(ab, false) or 0.3)
		local reach_d = reach(ab, NPC.GetCastRangeBonus(hero) or 0, 900)
		local min_d = value(ab, "min_range", 200)
		if min_d > reach_d then return false end
		local ahead = math.min(reach_d, d + 130, math.max(min_d, NPC.GetMoveSpeed(hero) * flight + 120))
		local predicted = {}
		for _, u in ipairs(ctx.units) do
			if real(u) and not u.prio_destroy and not disabled(u.npc) and not bex_is_mad(u.npc) then
				local px, py = forecast(u, flight)
				local rx, ry = px - x, py - y
				local along = rx * ux + ry * uy
				if along >= -radius * 0.55 and along <= ahead + radius and math.abs(rx * uy - ry * ux) <= radius + 92 then
					predicted[#predicted + 1] = {x = rx, y = ry, w = (u.weight or 1) + (u.on_me and 1 or 0)}
				end
			end
		end
		if #predicted < 2 then return false end
		local best, hits, cx, cy
		for _, off in ipairs({0, 0.42, -0.42}) do
			local fx, fy = ux * math.cos(off) - uy * math.sin(off), uy * math.cos(off) + ux * math.sin(off)
			for _, step in ipairs({min_d, math.max(min_d, ahead * 0.70), ahead}) do
				local sx, sy = fx * step, fy * step
				local n, weight = 0, 0
				for _, q in ipairs(predicted) do
					if (sx - q.x) ^ 2 + (sy - q.y) ^ 2 <= radius * radius then n, weight = n + 1, weight + q.w end
				end
				if n >= 2 and (not best or weight > best) then best, hits, cx, cy = weight, n, x + sx, y + sy end
			end
		end
		if not best then return false end
		local point = Vector(cx, cy, Entity.GetAbsOrigin(hero).z)
		if not fight.cast_route_ok(ctx.tag, ab, point) or Ability.CastPosition(ab, point, false, ctx.push == true, true, ctx.tag) == false then return false end
		bex_mem.impact = {x = cx, y = cy, at = t + flight, r = radius}
		return issued(ctx, ab, " exit-root hits=" .. hits)
	end

	fight.bex_is_mad = bex_is_mad
end
