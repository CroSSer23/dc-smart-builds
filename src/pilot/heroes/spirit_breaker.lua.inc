function hb.sb_charging(hero)
	return hb.has_mod(hero, "modifier_spirit_breaker_charge_of_darkness") or hb.has_mod(hero, "modifier_spirit_breaker_charge_of_darkness_dc")
end
function hb.sb_bulldozing(hero)
	return hb.has_mod(hero, "modifier_spirit_breaker_bulldoze") or hb.has_mod(hero, "modifier_spirit_breaker_bulldoze_dc")
end
function hb.sb_valid(u)
	return u.npc ~= nil and Entity.IsAlive(u.npc) and u.visible ~= false and (u.hp or 1) > 0
		and not (u.immune or u.attack_only or u.prio_destroy) and not NPC.IsIllusion(u.npc)
end
function hb.sb_landing(units, x, y, lead, except, cap)
	local n = 0
	for i = 1, #units do
		local v = units[i]
		if v ~= except and not v.attack_only and v.visible ~= false and (v.hp or 1) > 0 then
			local dx, dy = v.x + (v.vx or 0) * lead - x, v.y + (v.vy or 0) * lead - y
			if dx * dx + dy * dy < 184900 then
				n = n + (hb.h1_major(v) and 2 or 1)
				if n > cap then return n end
			end
		end
	end
	return n
end
function hb.sb_can_return(ctx, hx, hy, x, y, delay)
	local left = ctx.wave_left
	if not left or left > 55 then return true end
	if left <= 6 then return false end
	local g = ctx.exit_goal
	if not g then return left > 10 end
	local after = dist(x, y, g.x, g.y)
	local speed = math.max(225, math.min(420, NPC.GetMoveSpeed(ctx.hero) or 300))
	if left <= 12 and after > dist(hx, hy, g.x, g.y) + 60 then return false end
	return left > delay + 4 + after * 1.35 / speed
end
function hb.sb_watch_ward(hero, t)
	local p = hb.sb_ward_check
	if not p then return end
	if t < p.at or t - p.at >= 20 then hb.sb_ward_check = nil return end
	local ns = NPC.GetAbility(hero, p.name)
	if not ns or ns ~= p.ns then hb.sb_ward_check = nil return end
	if (Ability.GetCooldown(ns) or 0) > 0 and not Ability.IsInAbilityPhase(ns) then
		hb.sb_ward_at = p.at
		hb.sb_ward_check = nil
	elseif t >= p.due and not Ability.IsInAbilityPhase(ns) then
		hb.sb_ward_check = nil
	end
end
function hb.sb_has_ward(hero, t)
	if not fight.has_relic(hero, "death_ward") then return false end
	if hb.sb_ward_check or (hb.sb_ward_at and t >= hb.sb_ward_at and t - hb.sb_ward_at < 20) then return false end
	local it = NPC.GetItem(hero, "item_dark_carnival_relic_death_ward", true)
	return not it or (Ability.GetCooldown(it) or 0) <= 0
end
function hb.sb_ward_center(hero, ctx, ns, hx, hy, rng, lead, radius)
	local damage = special(ns, {"damage"})
	if damage <= 0 then damage = 50 + 100 * Ability.GetLevel(ns) end
	local list = {}
	for _, u in ipairs(ctx.units) do
		if hb.sb_valid(u) and (u.hp or 0) > damage and (hb.h1_major(u) or (u.hits_to_kill or 3) > 1.5) then
			local px, py = u.x + (u.vx or 0) * lead, u.y + (u.vy or 0) * lead
			if (px - hx) ^ 2 + (py - hy) ^ 2 <= (rng + radius + 575) ^ 2 then list[#list + 1] = u end
		end
	end
	if #list < 2 then return nil end
	local x, y, _, hits = fight.best_circle(hx, hy, list, radius, rng, lead, ctx.focus)
	if not x or hits < 2 then return nil end
	local n, priority = 0, false
	for i, u in ipairs(list) do
		local px, py = u.x + (u.vx or 0) * lead, u.y + (u.vy or 0) * lead
		if (px - x) ^ 2 + (py - y) ^ 2 <= radius * radius then
			priority = priority or hb.h1_major(u)
			local count = 1
			for j, v in ipairs(list) do
				if i ~= j and (v.x + (v.vx or 0) * lead - px) ^ 2 + (v.y + (v.vy or 0) * lead - py) ^ 2 <= 330625 then
					count = count + 1
					if count == 7 then break end
				end
			end
			n = math.max(count, n)
			if n == 7 then break end
		end
	end
	if n < 3 and not (n >= 2 and priority) then return nil end
	if not hb.h1_safe(ctx, x, y) then return nil end
	return x, y, n
end
function hb.sb_beam(hero, hx, hy)
	if not fight.has_relic(hero, "sun_beam") or fight.has_relic(hero, "sun_beam_cooldown") or fight.has_relic(hero, "sun_beam_active") then return nil end
	local item = NPC.GetItem(hero, "item_dark_carnival_relic_sun_beam", true)
	if item and (Ability.GetCooldown(item) or 0) > 0 then return nil end
	local length = item and special(item, {"beam_length"}) or 0
	if length <= 0 then length = 1000 end
	local allies, team = {}, Entity.GetTeamNum(hero)
	for _, a in ipairs(fight.heroes()) do
		if a ~= hero and Entities.Contains(a) and Entity.IsAlive(a) and not Entity.IsDormant(a) and Entity.GetTeamNum(a) == team
			and not NPC.IsIllusion(a) and not NPC.HasState(a, OUT_OF_GAME) then
			local x, y = origin(a)
			local frac = Entity.GetHealth(a) / math.max(1, Entity.GetMaxHealth(a))
			if frac < 0.92 and dist(hx, hy, x, y) <= length then
				allies[#allies + 1] = {dx = x - hx, dy = y - hy, bonus = math.min(1.05, (1 - frac) * 1.6)}
			end
		end
	end
	return {allies = allies, length = length}
end
function hb.sb_bonus(units, beam, trail, hx, hy, x, y, speed)
	local len = dist(hx, hy, x, y)
	if len < 1 then return 0 end
	local nx, ny = (x - hx) / len, (y - hy) / len
	local bonus = 0
	if trail then
		bonus = math.min(4, math.max(0, hb.h1_line_hits(units, hx, hy, x, y, 138, speed) - 1)) * 0.20
	end
	if not beam then return bonus end
	local count = hb.h1_line_hits(units, hx, hy, hx + nx * beam.length, hy + ny * beam.length, 130, 100000)
	local heal = 0
	for _, a in ipairs(beam.allies) do
		if a.dx * nx + a.dy * ny > 0 and math.abs(a.dx * ny - a.dy * nx) <= 130 then heal = heal + a.bonus end
	end
	return bonus + math.min(count, 5) * 0.18 + math.min(heal, 1.45)
end
function hb.spirit_breaker(hero, ctx, allow_fn)
	local t = GameRules.GetGameTime()
	if hb.sb_ward_check then hb.sb_watch_ward(hero, t) end
	if hb.sb_charging(hero) or ctx.dodge_only then return false end
	local hx, hy = origin(hero)
	local units = ctx.units
	local risk = fight.combat_health(hero, ctx.hp)
	local regalia = fight.has_relic(hero, "imperators_regalia")
	local bull = hb.find_ab(hero, {"spirit_breaker_bulldoze_dc", "spirit_breaker_bulldoze"}, allow_fn)
	if bull and not hb.sb_bulldozing(hero) and hb.ready_ok(hero, bull, ctx) then
		if hb.enemies_in(units, hx, hy, regalia and 1280 or 850) >= (regalia and 1 or 2) or ctx.big or ctx.hp < 0.70 then
			return hb.cast_nt(bull, ctx)
		end
	end
	local pp = hb.find_ab(hero, {"spirit_breaker_planar_pocket"}, allow_fn)
	if pp and hb.ready_ok(hero, pp, ctx) then
		if hb.enemies_in(units, hx, hy, 700) >= 2 or ctx.big then
			return hb.cast_nt(pp, ctx)
		end
	end
	local wave_ok = not ctx.wave_left or ctx.wave_left > 6
	local ns = hb.find_ab(hero, {"spirit_breaker_nether_strike_dc", "spirit_breaker_nether_strike"}, allow_fn)
	local pshift = fight.has_relic(hero, "planeshifting_gauntlets")
	local swarmed = hb.enemies_in(units, hx, hy, 420) >= 5
	local low = ctx.kiting or ctx.trapped or risk < 0.56
	if ns and wave_ok and risk >= (pshift and 0.25 or 0.36) and not (low and swarmed and not pshift)
		and (precious_ok(ctx) or pshift) and hb.ready_ok(hero, ns, ctx) then
		local beh = hb.ab_beh(ns)
		local rng = hb.ab_range(hero, ns, 750)
		if has(beh, B_POINT) then
			local lead = fight.cast_delay(ns, 1.0)
			local radius = hb.kv(ns, "radius", 350)
			local ward = hb.sb_has_ward(hero, t)
			local x, y
			if ward and not low then x, y = hb.sb_ward_center(hero, ctx, ns, hx, hy, rng, lead, radius) end
			if not x then
				local sc, hits
				x, y, sc, hits = fight.best_circle(hx, hy, units, radius, rng, lead, ctx.focus)
				if x and ((low and not pshift and hb.enemies_in(units, x, y, 360) >= 5)
					or (hits < (pshift and 2 or 3) and sc < (pshift and 2.2 or 2.8)) or not hb.h1_safe(ctx, x, y)) then x = nil end
			end
			if x and hb.sb_can_return(ctx, hx, hy, x, y, lead) then
				local ok, cp, inst = hb.cast_pos(ns, x, y, ctx)
				if ok and ward then
					hb.sb_ward_check = {at = t, due = t + math.max(0.35, lead + 0.29), ns = ns, name = Ability.GetName(ns)}
				end
				return ok, cp, inst
			end
		elseif has(beh, B_UNIT) then
			local f_ns = ctx.focus and (ctx.focus.big or ctx.focus.hero) and ctx.focus or nil
			local u = fight.best_unit(hx, hy, units, rng, 0, f_ns, false)
			if u and (u.big or u.hero or pshift) and hb.sb_can_return(ctx, hx, hy, u.x, u.y, 1) and hb.h1_safe(ctx, u.x, u.y) then
				return hb.cast_tgt(ns, u.npc, ctx)
			end
		end
	end
	local chg = hb.find_ab(hero, {"spirit_breaker_charge_of_darkness_dc", "spirit_breaker_charge_of_darkness"}, allow_fn)
	if chg and wave_ok and not ctx.kiting and risk >= 0.46 and hb.ready_ok(hero, chg, ctx) then
		local whistle = fight.has_relic(hero, "frenzied_whistle")
		local dice = fight.has_relic(hero, "heavy_dice")
		local repeated = false
		if whistle then
			local reserve = (bull and not hb.sb_bulldozing(hero)) and (Ability.GetManaCost(bull) or 0) or 0
			local mana = NPC.GetMana(hero) or 0
			local cost = math.max(1, Ability.GetManaCost(chg) or 0)
			local extra = math.min(2, math.max(0, math.floor(mana / cost) - 1))
			if extra > 0 then
				repeated = true
				local back = ctx.exit_goal and dist(hx, hy, ctx.exit_goal.x, ctx.exit_goal.y) or 0
				local deadline = 9 + (back + extra * 2500) / math.max(225, NPC.GetMoveSpeed(hero) or 300)
				if ctx.hp < 0.7 or (ctx.wave_left and ctx.wave_left <= deadline) or (#units < 3 and not ctx.big)
					or hb.enemies_in(units, hx, hy, 550) >= 9 or mana < (1 + extra) * cost + reserve then return false end
			end
		end
		local speed = math.max(500, (NPC.GetMoveSpeed(hero) or 300) + special(chg, {"movement_speed"}))
		local width = math.max(135, hb.kv(chg, "bash_radius", 275) - 45)
		local cap = ctx.hp < 0.62 and 3 or (hb.sb_bulldozing(hero) and 7 or 5)
		local beam = hb.sb_beam(hero, hx, hy)
		local trail = fight.has_relic(hero, "spectral_prowlers")
		local best_u, best_s = nil, -math.huge
		for i = 1, #units do
			local u = units[i]
			local d = dist(hx, hy, u.x, u.y)
			if d > 420 and d <= 1600 and hb.sb_valid(u) and (u.big or u.hero or #units >= 2) then
				local lead = math.min(1.25, 0.1 + d / speed)
				local x, y = u.x + (u.vx or 0) * lead, u.y + (u.vy or 0) * lead
				local n = hb.h1_line_hits(units, hx, hy, x, y, width, speed)
				local s = (u.weight or 1) + math.min(6, n) * (dice and 1.0 or 0.78) - d / 1800
				if regalia then s = s + math.floor(d / 600) * 0.65 end
				if beam or trail then s = s + hb.sb_bonus(units, beam, trail, hx, hy, x, y, speed) end
				if repeated and not u.big and not u.hero and n < 3 then s = -math.huge end
				if (u.big or u.hero or n >= 2) and (not whistle or ctx.hp >= 0.60 or u.big) and s > best_s and dist(hx, hy, x, y) <= 1600
					and hb.sb_can_return(ctx, hx, hy, x, y, lead) and hb.sb_landing(units, x, y, lead, u, cap) <= cap
					and hb.h1_safe(ctx, u.x, u.y) and hb.h1_safe(ctx, x, y) then
					best_s, best_u = s, u
				end
			end
		end
		if best_u then
			return hb.cast_tgt(chg, best_u.npc, ctx)
		end
	end
	return false
end
