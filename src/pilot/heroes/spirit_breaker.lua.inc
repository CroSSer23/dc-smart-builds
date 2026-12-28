function hb.sb_charging(hero)
	return hb.has_mod(hero, "modifier_spirit_breaker_charge_of_darkness") or hb.has_mod(hero, "modifier_spirit_breaker_charge_of_darkness_dc")
end
function hb.sb_bulldozing(hero)
	return hb.has_mod(hero, "modifier_spirit_breaker_bulldoze") or hb.has_mod(hero, "modifier_spirit_breaker_bulldoze_dc")
end
function hb.sb_valid(u)
	return u.npc ~= nil and Entity.IsAlive(u.npc) and u.visible ~= false and (u.hp or 1) > 0
		and not (u.immune or u.attack_only or u.decoy or u.prio_destroy)
end
function hb.sb_landing(units, x, y, lead, except, cap)
	local n = 0
	for i = 1, #units do
		local v = units[i]
		if v ~= except and not v.decoy and not v.attack_only and v.visible ~= false and (v.hp or 1) > 0 then
			local dx, dy = v.x + (v.vx or 0) * lead - x, v.y + (v.vy or 0) * lead - y
			if dx * dx + dy * dy < 184900 then
				n = n + ((v.big or v.elite) and 2 or 1)
				if n > cap then return n end
			end
		end
	end
	return n
end
function hb.sb_chain_ok(hero, ctx, chg, stray)
	if not fight.has_relic(hero, "frenzied_whistle") then return true end
	if (NPC.GetMana(hero) or 0) < 2 * math.max(1, Ability.GetManaCost(chg) or 0) then return true end
	if ctx.door_open then return false end
	local left, g = ctx.wave_left, ctx.exit_goal
	if not left then return true end
	local hx, hy = origin(hero)
	return left > 8 + ((g and dist(hx, hy, g.x, g.y) or 0) + (stray or 2800)) / math.max(225, NPC.GetMoveSpeed(hero) or 300)
end
function fight.sb_flee(hero, ctx, allow_fn)
	if ctx.max_cast_point and ctx.max_cast_point < 0.2 then return false end
	if ctx.hold_ground or ctx.dodge_pending or ctx.dodge_only or ctx.no_dash or ctx.exit_rush or ctx.boss_fight or hb.sb_charging(hero) then return false end
	local hx, hy = origin(hero)
	local crowd = hb.enemies_in(ctx.units, hx, hy, 420)
	if crowd < 5 then return false end
	local chg = hb.find_ab(hero, {"spirit_breaker_charge_of_darkness_dc", "spirit_breaker_charge_of_darkness"}, allow_fn)
	if not chg or not hb.sb_chain_ok(hero, ctx, chg) then return false end
	local limit, mind = ctx.max_cast_point, ctx.mind
	ctx.max_cast_point, ctx.mind = 0.36, nil
	local ok, cp, inst = false, nil, nil
	if hb.ready_ok(hero, chg, ctx) then
		local speed = math.max(500, (NPC.GetMoveSpeed(hero) or 300) + special(chg, {"movement_speed"}))
		local cap = math.min(ctx.hp < 0.35 and 2 or 4, math.floor(crowd / 2))
		local g = ctx.exit_goal
		local best, score
		for _, u in ipairs(ctx.units) do
			local d = dist(hx, hy, u.x, u.y)
			if d >= 650 and d <= 2200 and hb.sb_valid(u) and not (u.big or u.hero or u.elite) then
				local lead = math.min(1.45, 0.1 + d / speed)
				local x, y = u.x + (u.vx or 0) * lead, u.y + (u.vy or 0) * lead
				local pack = hb.sb_landing(ctx.units, x, y, lead, u, cap)
				local sc = math.min(d, 1400) - pack * 250 - (g and dist(x, y, g.x, g.y) * 0.4 or 0)
				if pack <= cap and dist(hx, hy, x, y) >= 600 and (not score or sc > score) and hb.sb_can_return(ctx, hx, hy, x, y, lead)
					and fight.safe_dash(ctx, u.x, u.y, true) and fight.safe_dash(ctx, x, y, true) then best, score = u, sc end
			end
		end
		if best then
			ok, cp, inst = hb.cast_tgt(chg, best.npc, ctx)
			if ok then ctx.aim_log = " out of the crowd " .. crowd end
		end
	end
	ctx.max_cast_point, ctx.mind = limit, mind
	return ok, cp, inst
end
function fight.sb_exit(hero, ctx, goal, allow_fn, route)
	if not goal or ctx.dodge_pending or ctx.no_dash or hb.sb_charging(hero) then return false end
	local hx, hy = origin(hero)
	local gx, gy = goal.x - hx, goal.y - hy
	local len = math.sqrt(gx * gx + gy * gy)
	if len < 360 then return false end
	route = route or function(x, y)
		if not GridNav or not GridNav.IsTraversable then return true end
		local z = Entity.GetAbsOrigin(hero).z
		local steps = math.max(1, math.ceil(dist(hx, hy, x, y) / 48))
		for i = 1, steps do
			local f = i / steps
			if not GridNav.IsTraversable(Vector(hx + (x - hx) * f, hy + (y - hy) * f, z)) then return false end
		end
		return true
	end
	local chg = hb.find_ab(hero, {"spirit_breaker_charge_of_darkness_dc", "spirit_breaker_charge_of_darkness"}, allow_fn)
	local best, score
	if chg and len >= 570 and (ctx.jammed and (ctx.door_open or (ctx.wave_left or 99) > 7) or hb.sb_chain_ok(hero, ctx, chg, 0)) and hb.ready_ok(hero, chg, ctx) then
		local speed = math.max(500, (NPC.GetMoveSpeed(hero) or 300) + special(chg, {"movement_speed"}))
		local cap = ctx.hp < 0.33 and 1 or (ctx.hp < 0.62 and 2 or 4)
		for _, u in ipairs(ctx.units) do
			local d = dist(hx, hy, u.x, u.y)
			if d >= 485 and d <= math.min(1900, len + 85) and hb.sb_valid(u) and not (u.big or u.hero or u.elite) then
				local lead = math.min(1.45, 0.10 + d / speed)
				local x, y = u.x + (u.vx or 0) * lead, u.y + (u.vy or 0) * lead
				local progress = len - dist(x, y, goal.x, goal.y)
				local side = math.abs((x - hx) * gy - (y - hy) * gx) / len
				if progress >= 385 and progress >= d * 0.68 and side <= math.min(395, d * 0.38)
					and len - dist(u.x, u.y, goal.x, goal.y) > d * 0.65 then
					local pack = hb.sb_landing(ctx.units, x, y, lead, u, cap)
					local sc = progress - side * 0.85 - pack * 175
					if pack <= cap and (not score or sc > score) and route(u.x, u.y) and route(x, y)
						and fight.safe_dash(ctx, u.x, u.y, true) and fight.safe_dash(ctx, x, y, true) then
						best, score = u, sc
					end
				end
			end
		end
	end
	local w = hb.find_ab(hero, {"spirit_breaker_bulldoze_dc", "spirit_breaker_bulldoze"}, allow_fn)
	if w and not hb.sb_bulldozing(hero) and hb.ready_ok(hero, w, ctx)
		and (not best or NPC.GetMana(hero) >= (Ability.GetManaCost(chg) or 0) + (Ability.GetManaCost(w) or 0)) then
		return hb.cast_nt(w, ctx)
	end
	if best then
		ctx.aim_log = string.format(" +%d", math.floor(len - dist(best.x, best.y, goal.x, goal.y)))
		return hb.cast_tgt(chg, best.npc, ctx)
	end
	return false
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
function hb.sb_ward_center(ctx, ns, hx, hy, rng, lead, radius)
	local damage = special(ns, {"damage"})
	if damage <= 0 then damage = 50 + 100 * Ability.GetLevel(ns) end
	local list = {}
	for _, u in ipairs(ctx.units) do
		if hb.sb_valid(u) and (u.hp or 0) > damage and (u.big or u.hero or u.elite or (u.hits_to_kill or 3) > 1.5) then
			local px, py = u.x + (u.vx or 0) * lead, u.y + (u.vy or 0) * lead
			if (px - hx) ^ 2 + (py - hy) ^ 2 <= (rng + radius + 575) ^ 2 then list[#list + 1] = u end
		end
	end
	if #list < 2 then return nil end
	local x, y, _, hits = fight.best_circle(hx, hy, list, radius, rng, lead, ctx.focus, true)
	if not x or hits < 2 then return nil end
	local n, priority = 0, false
	for i, u in ipairs(list) do
		local px, py = u.x + (u.vx or 0) * lead, u.y + (u.vy or 0) * lead
		if (px - x) ^ 2 + (py - y) ^ 2 <= radius * radius then
			priority = priority or u.big or u.hero or u.elite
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
	if not fight.safe_dash(ctx, x, y) then return nil end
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
function hb.sb_bonus(ctx, beam, trail, hx, hy, x, y, speed)
	local len = dist(hx, hy, x, y)
	if len < 1 then return 0 end
	local nx, ny = (x - hx) / len, (y - hy) / len
	local bonus = 0
	if trail then
		bonus = math.min(4, math.max(0, hb.line_hits(ctx, x, y, 138, 0.12, speed) - 1)) * 0.20
	end
	if not beam then return bonus end
	local count = hb.line_hits(ctx, hx + nx * beam.length, hy + ny * beam.length, 130, 0.26, 100000)
	local heal = 0
	for _, a in ipairs(beam.allies) do
		if a.dx * nx + a.dy * ny > 0 and math.abs(a.dx * ny - a.dy * nx) <= 130 then heal = heal + a.bonus end
	end
	return bonus + math.min(count, 5) * 0.18 + math.min(heal, 1.45)
end
function hb.sb_missing(hero, names)
	local state = "no ability"
	for _, name in ipairs(names) do
		local ab = NPC.GetAbility(hero, name)
		if hb.valid_ab(ab) then
			if not Ability.IsHidden(ab) then return (Ability.GetLevel(ab) or 0) > 0 and "deactivated" or "not learned" end
			state = "hidden"
		end
	end
	return state
end
function hb.sb_casting(npc, t)
	if NPC.IsChannellingAbility(npc) then return "channel" end
	local seen = hb.sb_casts or setmetatable({}, {__mode = "k"})
	hb.sb_casts = seen
	for i = 0, 15 do
		local ab = NPC.GetAbilityByIndex(npc, i)
		if hb.valid_ab(ab) and Ability.IsInAbilityPhase(ab) then
			local c = seen[npc]
			if not c or c.ab ~= ab or t < c.last or t - c.last > 0.4 then
				c = {ab = ab, at = t}
				seen[npc] = c
				hb.note("elite_cast", Ability.GetName(ab), fight.cast_delay(ab, 0))
			end
			c.last = t
			return "cast", fight.cast_delay(ab, 0) - (t - c.at) - 0.25
		end
	end
	seen[npc] = nil
end
function hb.sb_interrupt(hero, ctx, allow_fn, t)
	if ctx.boss_fight or fight.brawl or ctx.kiting or ctx.dodge_pending or ctx.exit_rush or ctx.no_dash or ctx.hp < 0.36
		or (ctx.wave_left and ctx.wave_left <= 6) then return false end
	local hx, hy = origin(hero)
	local ns, chg, around
	for _, u in ipairs(ctx.units) do
		local d = dist(hx, hy, u.x, u.y)
		if d <= 900 and not u.hero and fight.elite(u) and not (u.big and fight.is_dc_boss_name(u.name)) and hb.sb_valid(u) and not NPC.IsStunned(u.npc) then
			local kind, left = hb.sb_casting(u.npc, t)
			if kind then
				around = around or fight.i3_landing_units(ctx) or ctx.units
				chg = chg or hb.find_ab(hero, {"spirit_breaker_charge_of_darkness_dc", "spirit_breaker_charge_of_darkness"}, allow_fn)
				if chg and d > 390 and ctx.hp >= 0.52 and hb.ready_ok(hero, chg, ctx) and hb.sb_chain_ok(hero, ctx, chg) then
					local speed = math.max(500, (NPC.GetMoveSpeed(hero) or 300) + special(chg, {"movement_speed"}))
					local lead = fight.cast_delay(chg, 0) + 0.1 + d / speed
					local cap = ctx.hp < 0.62 and 3 or (hb.sb_bulldozing(hero) and 7 or 5)
					if (not left or left >= lead) and hb.sb_can_return(ctx, hx, hy, u.x, u.y, lead)
						and hb.sb_landing(around, u.x, u.y, lead, u, cap) <= cap and fight.safe_dash(ctx, u.x, u.y) then
						local ok, cp, inst = hb.cast_tgt(chg, u.npc, ctx)
						if ok then
							ctx.aim_log = string.format(" interrupt %s d=%.0f left=%s", kind, d, left and string.format("%.2f", left) or "?")
							return ok, cp, inst
						end
					end
				end
				ns = ns or hb.find_ab(hero, {"spirit_breaker_nether_strike_dc", "spirit_breaker_nether_strike"}, allow_fn)
				if ns and kind == "channel" and d <= hb.ab_range(hero, ns, 750) and hb.ready_ok(hero, ns, ctx) then
					local lead = fight.cast_delay(ns, 1)
					local beh = hb.ab_beh(ns)
					local cap = ctx.hp < 0.62 and 3 or 5
					if hb.sb_can_return(ctx, hx, hy, u.x, u.y, lead) and hb.sb_landing(around, u.x, u.y, lead, u, cap) <= cap
						and fight.safe_dash(ctx, u.x, u.y, false, lead) then
						local ok, cp, inst
						if has(beh, B_POINT) then ok, cp, inst = hb.cast_pos(ns, u.x, u.y, ctx)
						elseif has(beh, B_UNIT) then ok, cp, inst = hb.cast_tgt(ns, u.npc, ctx) end
						if ok then
							ctx.aim_log = string.format(" interrupt channel d=%.0f", d)
							return ok, cp, inst
						end
					end
				end
			end
		end
	end
	return false
end
function hb.spirit_breaker(hero, ctx, allow_fn)
	fight.i3_ctx(ctx)
	local t = GameRules.GetGameTime()
	if hb.sb_ward_check then hb.sb_watch_ward(hero, t) end
	if hb.sb_charging(hero) or ctx.dodge_only then return false end
	local hx, hy = origin(hero)
	local units = ctx.units
	local mind = ctx.mind
	ctx.mind = nil
	local cut, cut_cp, cut_inst = hb.sb_interrupt(hero, ctx, allow_fn, t)
	ctx.mind = mind
	if cut then return cut, cut_cp, cut_inst end
	local regalia = fight.has_relic(hero, "imperators_regalia")
	local bull = hb.find_ab(hero, {"spirit_breaker_bulldoze_dc", "spirit_breaker_bulldoze"}, allow_fn)
	if bull and not hb.sb_bulldozing(hero) and hb.ready_ok(hero, bull, ctx) then
		if hb.enemies_in(units, hx, hy, regalia and 1280 or 850) >= (regalia and 1 or 2) or ctx.big or ctx.hp < 0.70 then
			return hb.cast_nt(bull, ctx)
		end
	end
	if ctx.kiting or ctx.trapped or ctx.hp < 0.6 then
		local ok, cp, inst = fight.sb_flee(hero, ctx, allow_fn)
		if ok then return ok, cp, inst end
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
	local low = ctx.kiting or ctx.trapped or ctx.hp < 0.56
	if ns and wave_ok and ctx.hp >= (pshift and 0.25 or 0.36) and not ctx.dodge_pending and not ctx.exit_rush
		and not (low and swarmed and not pshift) and hb.ready_ok(hero, ns, ctx) then
		local ordinary = precious_ok(ctx) or pshift
		local beh = hb.ab_beh(ns)
		local rng = hb.ab_range(hero, ns, 750)
		if has(beh, B_POINT) then
			local lead = Ability.GetCastPoint(ns, false) or 1.0
			local radius = hb.radius(ns, 400)
			local ward = hb.sb_has_ward(hero, t)
			local x, y, n
			if ward and not ctx.boss_fight and not low and (not ctx.wave_left or ctx.wave_left > 8) then
				x, y, n = hb.sb_ward_center(ctx, ns, hx, hy, rng, lead, radius)
			end
			if ctx.boss_fight and ordinary then
				local boss = ctx.boss_u
				if fight.boss_available(boss) and fight.volley_target(boss) then
					local px, py = boss.x + (boss.vx or 0) * lead, boss.y + (boss.vy or 0) * lead
					local f = math.min(1, rng / math.max(1, dist(hx, hy, px, py)))
					local bx, by = hx + (px - hx) * f, hy + (py - hy) * f
					if dist(bx, by, px, py) <= radius - 35 and fight.safe_dash(ctx, bx, by, false, lead)
						and (pshift or not low or hb.enemies_in(units, bx, by, 360) < 5) then x, y = bx, by end
				end
			elseif not x and ordinary then
				local sc, hits
				x, y, sc, hits = fight.best_circle(hx, hy, units, radius, rng, lead, ctx.focus)
				if x and ((low and not pshift and hb.enemies_in(units, x, y, 360) >= 5)
					or (hits < (pshift and 2 or 3) and sc < (pshift and 2.2 or 2.8))
					or not fight.safe_dash(ctx, x, y, false, lead)) then x = nil end
			end
			if x and hb.sb_can_return(ctx, hx, hy, x, y, lead) then
				local ok, cp, inst = hb.cast_pos(ns, x, y, ctx)
				if ok and ward then
					hb.sb_ward_check = {at = t, due = t + math.max(0.35, lead + 0.29), ns = ns, name = Ability.GetName(ns)}
					if n then ctx.aim_log = " Voodoo Staff targets=" .. n end
				end
				return ok, cp, inst
			end
		elseif ordinary and has(beh, B_UNIT) then
			local u = ctx.boss_fight and ctx.boss_u or fight.best_unit(hx, hy, units, rng, 0, ctx.focus, false)
			if u and (u.big or u.hero or pshift) and fight.boss_target(ctx, u) and dist(hx, hy, u.x, u.y) <= rng
				and hb.sb_can_return(ctx, hx, hy, u.x, u.y, 1) and fight.safe_dash(ctx, u.x, u.y) then
				return hb.cast_tgt(ns, u.npc, ctx)
			end
		end
	end
	local names = {"spirit_breaker_charge_of_darkness_dc", "spirit_breaker_charge_of_darkness"}
	local chg = hb.find_ab(hero, names, allow_fn)
	local gate = not chg and (hb.find_ab(hero, names) and "switched off" or hb.sb_missing(hero, names)) or not wave_ok and "wave end"
		or ctx.exit_rush and "exit rush" or ctx.kiting and (ctx.hp < 0.6 or ctx.hold_ground) and "kiting" or ctx.dodge_pending and "dodge"
		or Ability.IsActivated and Ability.IsActivated(chg) == false and "deactivated" or not hb.ready_ok(hero, chg, ctx) and "not ready" or ctx.hp < 0.46 and "health"
	if gate then
		if gate ~= "not ready" or (Ability.GetCooldown(chg) or 0) <= 0 then ctx.charge_gate = {gate} end
	else
		local whistle = fight.has_relic(hero, "frenzied_whistle")
		local dice = fight.has_relic(hero, "heavy_dice")
		local repeated = false
		if whistle then
			local reserve = (bull and not hb.sb_bulldozing(hero)) and (Ability.GetManaCost(bull) or 0) or 0
			local mana = NPC.GetMana(hero) or 0
			local cost = math.max(1, Ability.GetManaCost(chg) or 0)
			local extra = math.min(2, math.max(0, math.floor(mana / cost) - 1))
			if extra > 0 then
				if not hb.sb_chain_ok(hero, ctx, chg) then
					ctx.charge_gate = {ctx.door_open and "whistle door open" or "whistle wave end"}
					return false
				end
				repeated = not (ctx.hp < 0.7 or (#units < 3 and not ctx.big)
					or hb.enemies_in(units, hx, hy, 550) >= 9 or mana < (1 + extra) * cost + reserve)
			end
		end
		local speed = math.max(500, (NPC.GetMoveSpeed(hero) or 300) + special(chg, {"movement_speed"}))
		local width = math.max(135, hb.radius(chg, 275) - 45)
		local cap = ctx.hp < 0.62 and 3 or (hb.sb_bulldozing(hero) and 7 or 5)
		local landing_units = fight.i3_landing_units(ctx) or units
		local g = ctx.exit_goal
		local beam = hb.sb_beam(hero, hx, hy)
		local trail = fight.has_relic(hero, "spectral_prowlers")
		local best_u, best_s, miss_s = nil, -math.huge, -math.huge
		ctx.charge_gate = {"no target in range"}
		for i = 1, #units do
			local u = units[i]
			local d = dist(hx, hy, u.x, u.y)
			if d > 420 and d <= 1600 and hb.sb_valid(u) and (u.big or u.hero or #units >= 2) then
				local lead = math.min(1.25, 0.1 + d / speed)
				local x, y = u.x + (u.vx or 0) * lead, u.y + (u.vy or 0) * lead
				local n = hb.line_hits(ctx, x, y, width, 0.1, speed)
				local beyond = g and ctx.wave_left and ctx.wave_left <= 26 and dist(x, y, g.x, g.y) > dist(hx, hy, g.x, g.y) + 225
				local s = (u.weight or 1) + math.min(6, n) * (dice and 1.0 or 0.78) - d / 1800
				if regalia then s = s + math.floor(d / 600) * 0.65 end
				if beam or trail then s = s + hb.sb_bonus(ctx, beam, trail, hx, hy, x, y, speed) end
				if s > best_s then
					local miss = beyond and "past the exit" or not (u.big or u.hero or n >= (repeated and 3 or 2)) and "few hits"
						or whistle and ctx.hp < 0.60 and not u.big and "whistle health" or dist(hx, hy, x, y) > 1600 and "too far"
						or not hb.sb_can_return(ctx, hx, hy, x, y, lead) and "no way back"
						or hb.sb_landing(landing_units, x, y, lead, u, cap) > cap and "crowded landing"
						or not (fight.safe_dash(ctx, u.x, u.y) and fight.safe_dash(ctx, x, y)) and "unsafe path"
					if not miss then
						best_s, best_u = s, u
					elseif s > miss_s then
						miss_s, ctx.charge_gate = s, {miss, d, n}
					end
				end
			end
		end
		if best_u then
			local ok, cp, inst = hb.cast_tgt(chg, best_u.npc, ctx)
			ctx.charge_gate = not ok and {"refused by " .. (ctx.reject_why or "game") .. ", cast range " .. (Ability.GetCastRange(chg) or 0), dist(hx, hy, best_u.x, best_u.y), 0} or nil
			return ok, cp, inst
		end
	end
	return false
end
