function fight.solar_guardian(hero, ab, ctx, rescue)
	local chp = ctx.hp or 1
	if not ab or chp <= 0.35 or ctx.dodge_only or ctx.dodge_pending or ctx.skip_solar or ctx.breakout or ctx.exit_rush
		or NPC.IsChannellingAbility(hero) or not hb.ready_ok(hero, ab, ctx) then return false end
	local hx, hy = origin(hero)
	local radius = hb.kvr(ab, 500, {"radius"})
	local offset = special(ab, {"max_offset_distance"})
	offset = math.min(offset > 0 and offset or 350, radius * 0.65)
	local pulsar = hb.rlc(hero, "pulsar_explosion")
	local burst = rescue and rescue.burst or 0
	local best, rank
	local function consider(ally)
		if not ally or ally == hero or not hb.allyok(hero, ally) or fight.is_double(ally) then return end
		local ax, ay = origin(ally)
		local hp = Entity.GetHealth(ally) / math.max(1, Entity.GetMaxHealth(ally))
		local d = dist(hx, hy, ax, ay)
		local urgent = hp <= 0.40 or (hp <= 0.60 and burst >= 0.22)
		if d > 3200 or (not urgent and (rescue or ctx.kiting or chp < 0.48)) then return end
		local units = ctx.units or {}
		if d > 800 and urgent then units = fight.enemies(hero, Entity.GetAbsOrigin(ally), radius + 300) or {} end
		local pressure, n, sx, sy, fx, fy = 0, 0, 0, 0, 0, 0
		for _, u in ipairs(units) do
			if u.visible ~= false and not u.decoy and not u.prio_destroy and not u.attack_only and (u.hp or 1) > 0 then
				local r = dist(ax, ay, u.x, u.y)
				if r <= radius + 150 then pressure = pressure + 1 end
				if r <= radius + offset and (u.hits_to_kill or 2) > 1 then
					n, sx, sy = n + 1, sx + u.x, sy + u.y
					fx, fy = fx + u.x + (u.vx or 0) * 0.85, fy + u.y + (u.vy or 0) * 0.85
				end
			end
		end
		local save = urgent and (pressure > 0 or burst >= 0.22)
		if not save and (rescue or ctx.kiting or n < 6 or chp < 0.48) then return end
		local function score(x, y)
			if hb.unsafe(ctx, x, y) then return end
			local hits, lasting = 0, 0
			for _, u in ipairs(units) do
				if u.visible ~= false and not u.decoy and not u.prio_destroy and not u.attack_only and (u.hp or 1) > 0
					and (u.hits_to_kill or 2) > 1 and dist(x, y, u.x, u.y) <= radius then
					hits = hits + 1
					if dist(x, y, u.x + (u.vx or 0) * 0.85, u.y + (u.vy or 0) * 0.85) <= radius then lasting = lasting + 1 end
				end
			end
			if not save and (hits < 6 or lasting < 5 or (ctx.wave_left and ctx.wave_left <= 2)) then return end
			local value = (save and 1000 + (1 - hp + burst) * 150 or 0) + lasting * 3 + hits - dist(ax, ay, x, y) / 100
			if pulsar and not save then value = value + hb.fhits(units, x, y, radius * 0.57, 0.85) * 1.6 end
			if not rank or value > rank then rank, best = value, {x = x, y = y, hits = hits, stay = lasting, hp = hp, save = save} end
		end
		score(ax, ay)
		if n >= 6 and not save then
			local dx, dy = sx / n - ax, sy / n - ay
			local k = math.min(1, offset / math.max(1, math.sqrt(dx * dx + dy * dy)))
			score(ax + dx * k, ay + dy * k)
			dx, dy = (sx + fx) / (2 * n) - ax, (sy + fy) / (2 * n) - ay
			k = math.min(1, offset / math.max(1, math.sqrt(dx * dx + dy * dy)))
			score(ax + dx * k, ay + dy * k)
		end
	end
	if rescue then
		consider(rescue.npc)
	else
		for _, ally in ipairs(fight.heroes()) do consider(ally) end
	end
	if not best then return false end
	if not best.save and hb.db_spinning(hero) then return false end
	local ok, cp, inst = hb.cast_pos(ab, best.x, best.y, ctx)
	if ok and Log and Log.Write then
		Log.Write(string.format("[DC-DB] Solar Guardian %s hp=%.0f%% targets=%d forecast=%d", best.save and "save" or "wave", best.hp * 100, best.hits, best.stay))
	end
	return ok, cp, inst
end
function hb.db_pulse(hero, ctx, ch, sg)
	local hx, hy = origin(hero)
	local range = hb.ab_range(hero, ch, 1100)
	local radius = hb.kvr(sg, 500, {"radius"}) * 0.5
	local speed = special(ch, {"projectile_speed"})
	local cp = Ability.GetCastPoint(ch, false) or 0.25
	local group = {}
	for _, u in ipairs(ctx.units) do
		if not (u.decoy or u.attack_only or u.prio_destroy or u.immune) and u.visible ~= false and (u.hp or 0) > 0 then
			local eta = math.min(1.1, cp + dist(hx, hy, u.x, u.y) / (speed > 0 and speed or 1600) + 0.24)
			group[#group + 1] = {x = u.x + (u.vx or 0) * eta, y = u.y + (u.vy or 0) * eta, vx = 0, vy = 0, hull = 0,
				weight = fight.elite(u) and 3.5 or (u.hits_to_kill or 2) > 1 and 1 or 0.35}
		end
	end
	for _, r in ipairs(hb.trows(hero, ctx)) do
		if r.hp <= 0.76 and (r.hp <= 0.48 or hb.enemies_in(ctx.units, r.x, r.y, 460) > 0) and not fight.is_double(r.unit) then
			group[#group + 1] = {x = r.x, y = r.y, vx = 0, vy = 0, hull = 0, weight = r.hp <= 0.4 and 8 or 2.4}
		end
	end
	local x, y, score, hits = fight.best_circle(hx, hy, group, radius, range, 0)
	if x and (score >= 3 or (hits >= 2 and score >= 1.8)) then return x, y end
	return nil
end
function hb.dawnbreaker(hero, ctx, allow_fn)
	local hx, hy = origin(hero)
	local units = ctx.units
	local sg = hb.find_ab(hero, {"dawnbreaker_solar_guardian", "dawnbreaker_solar_guardian_dc"}, allow_fn)
	if sg then
		local ok, cp, inst = fight.solar_guardian(hero, sg, ctx)
		if ok then return ok, cp, inst end
	end
	if ctx.dodge_pending or ctx.dodge_only or ctx.exit_rush then return false end
	local ch = hb.find_ab(hero, {"dawnbreaker_celestial_hammer"}, allow_fn)
	if ch and hb.db_spinning(hero) then ch = hb.reject(ch, ctx, "starbreaker") end
	local learned = sg or NPC.GetAbility(hero, "dawnbreaker_solar_guardian") or NPC.GetAbility(hero, "dawnbreaker_solar_guardian_dc")
	local gleam = ch and learned and hb.valid_ab(learned) and (Ability.GetLevel(learned) or 0) > 0
		and hb.ready_ok(hero, ch, ctx) and hb.rlc(hero, "gleaming_hammer")
	local chx, chy
	if gleam then
		chx, chy = hb.db_pulse(hero, ctx, ch, learned)
		if chx and (ctx.hp <= 0.48 or hb.aw_aid_target(hero, ctx, hb.ab_range(hero, ch, 1100), 0.42, false)) then
			return hb.cast_pos(ch, chx, chy, ctx)
		end
	end
	local lum = hb.find_ab(hero, {"dawnbreaker_luminosity_dc", "dawnbreaker_luminosity"}, allow_fn)
	if lum and hb.ready_ok(hero, lum, ctx) and has(hb.ab_beh(lum), B_NO_TARGET) and not ctx.kiting then
		local reach = math.max(170, (NPC.GetAttackRange(hero) or 150) + (NPC.GetAttackRangeBonus(hero) or 0)) + 42
		local n, elite = hb.contact(ctx, reach, 0.22)
		if n > 0 and (not hb.rlc(hero, "solar_battery") or n >= 2 or elite or ctx.hp < 0.7
			or (hb.rlc(hero, "sunward_armor") and hb.fhits(units, hx, hy, 315, 0.26) >= 2)) then
			return hb.cast_nt(lum, ctx)
		end
	end
	if chx then return hb.cast_pos(ch, chx, chy, ctx) end
	local sb = hb.find_ab(hero, {"dawnbreaker_fire_wreath"}, allow_fn)
	if sb and hb.ready_ok(hero, sb, ctx) and ctx.hp >= 0.35 and not ctx.kiting and not ctx.no_dash and not hb.db_hammer_out(hero) then
		local x, y, sc, hits = fight.best_line(hx, hy, units, 300, 380, 0, 0.24, ctx.focus)
		if x and (hits >= 2 or sc >= 2.0) then
			local k = math.min(1, 240 / math.max(1, dist(hx, hy, x, y)))
			if hb.dashok(ctx, hx + (x - hx) * k, hy + (y - hy) * k) and fight.safe_dash(ctx, hx + (x - hx) * k, hy + (y - hy) * k) then
				return hb.cast_pos(sb, x, y, ctx)
			end
		end
	end
	if ch and not gleam and hb.ready_ok(hero, ch, ctx) then
		local rng = hb.ab_range(hero, ch, 1100)
		local x, y, sc, hits = fight.best_line(hx, hy, units, 200, rng, 1600, 0.25, ctx.focus)
		if x and (hits >= 2 or sc >= 2.2) then
			return hb.cast_pos(ch, x, y, ctx)
		end
	end
	return false
end
function hb.db_spinning(hero)
	if not (hb.has_mod(hero, "modifier_dawnbreaker_fire_wreath_caster") or hb.has_mod(hero, "modifier_dawnbreaker_fire_wreath_caster_dc")) then return false end
	hb.note("starbreaker_kept")
	return true
end
function hb.db_hammer_out(hero)
	local back = NPC.GetAbility(hero, "dawnbreaker_converge") or NPC.GetAbility(hero, "dawnbreaker_converge_dc")
	local ham = NPC.GetAbility(hero, "dawnbreaker_celestial_hammer") or NPC.GetAbility(hero, "dawnbreaker_celestial_hammer_dc")
	if not back or not ham or Ability.IsHidden(back) or not Ability.IsActivated(back)
		or not (Ability.IsHidden(ham) or not Ability.IsActivated(ham)) then return false end
	hb.note("hammer_out")
	return true
end
