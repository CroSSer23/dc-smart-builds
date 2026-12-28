function hb.mr_flight(leap)
	local len, speed = special(leap, {"leap_distance", "distance"}), special(leap, {"leap_speed"})
	if len <= 0 then len = 650 end
	return len, (Ability.GetCastPoint(leap, false) or 0) + len / (speed > 0 and speed or 1300)
end
function hb.mr_escape(hero, ctx, allow, units, hx, hy)
	local t = GameRules.GetGameTime()
	if ctx.hp >= 0.55 or ctx.no_dash or ctx.free_window or ctx.exit_rush or ctx.spotlight or rd.shared.dc_spotlight_active
		or t < (rd.shared.dodge_until or 0) or hb.enemies_in(units, hx, hy, 320) < 2 or NPC.IsChannellingAbility(hero)
		or NPC.HasState(hero, Enum.ModifierState.MODIFIER_STATE_ROOTED)
		or (hb.leap_owner == hero and hb.leap_t and t >= hb.leap_t and t - hb.leap_t < 1.0) then return false end
	local leap = hb.find_ab(hero, {"mirana_leap_dc", "mirana_leap"}, allow)
	if not leap or not hb.ready_ok(hero, leap, ctx) then return false end
	if ctx.hp >= 0.30 and Ability.GetCurrentCharges and Ability.GetCurrentCharges(leap) == 1 then return false end
	local fx, fy = hb.hero_forward(hero)
	if not fx then return false end
	local len, eta = hb.mr_flight(leap)
	local point = has(hb.ab_beh(leap), B_POINT)
	local best, x, y = 300, nil, nil
	for _, angle in ipairs(point and {0, 0.82, -0.82, 1.42, -1.42, 3.14159} or {0}) do
		local c, s = math.cos(angle), math.sin(angle)
		local lx, ly = hx + (fx * c - fy * s) * len, hy + (fy * c + fx * s) * len
		local clear = math.huge
		for _, u in ipairs(ctx.units) do
			clear = math.min(clear, dist(lx, ly, u.x, u.y), dist(lx, ly, u.x + (u.vx or 0) * eta, u.y + (u.vy or 0) * eta))
		end
		if clear > best and fight.safe_dash(ctx, lx, ly, true, eta)
			and (not ctx.landing_safe or ctx.landing_safe(hero, lx, ly, eta + 0.38, true, true)) then best, x, y = clear, lx, ly end
	end
	if not x then return false end
	local ok, cp
	if point then ok, cp = hb.cast_pos(leap, x, y, ctx) else ok, cp = hb.cast_nt(leap, ctx) end
	if not ok then return false end
	hb.leap_owner, hb.leap_t = hero, t
	ctx.aim_log = string.format(" | leap away (%.0f,%.0f) clear=%.0f hp=%.2f point=%s", x, y, math.min(best, 9999), ctx.hp, tostring(point))
	return true, math.max(cp or 0, eta), false
end
function hb.mr_leap(hero, ctx, allow, hx, hy)
	if ctx.dodge_pending or ctx.no_dash or ctx.free_window or ctx.dodge_only or ctx.spotlight or rd.shared.dc_spotlight_active
		or ctx.exit_rush or ctx.kiting or ctx.trapped or ctx.leap_hold or ctx.hp < 0.60
		or NPC.IsChannellingAbility(hero) or NPC.HasState(hero, Enum.ModifierState.MODIFIER_STATE_ROOTED) then return false end
	local leap = hb.find_ab(hero, {"mirana_leap_dc", "mirana_leap"}, allow)
	if not leap or not hb.ready_ok(hero, leap, ctx) then return false end
	local fx, fy = hb.hero_forward(hero)
	if not fx or hb.unsafe(ctx, hx, hy) then return false end
	local n = Ability.GetCurrentCharges and Ability.GetCurrentCharges(leap)
	if (n or 0) < 2 or NPC.HasModifier(hero, "modifier_mirana_leap") or NPC.HasModifier(hero, "modifier_mirana_leap_buff")
		or NPC.HasModifier(hero, "modifier_mirana_leap_dc_buff") or NPC.GetMana(hero) < 2 * (Ability.GetManaCost(leap) or 0) then return false end
	local t = GameRules.GetGameTime()
	if hb.leap_owner == hero and hb.leap_t and t >= hb.leap_t and t - hb.leap_t < 2.0 then return false end
	local len, eta = hb.mr_flight(leap)
	local reach = (NPC.GetAttackRange(hero) or 0) + (NPC.GetAttackRangeBonus(hero) or 0)
	if reach <= 0 then reach = 600 end
	local saddle = fight.has_relic(hero, "moonstrider_saddle")
	local point = has(hb.ab_beh(leap), B_POINT)
	local dmg4 = attack_damage(hero) * 4
	local best, x, y = 0, nil, nil
	local function consider(dx, dy)
		local lx, ly = hx + dx * len, hy + dy * len
		local count, major, heavy = 0, false, false
		local crowd, keeps = 0, not ctx.boss_fight and not ctx.focus
		for _, u in ipairs(ctx.units) do
			if u.visible ~= false and not (u.decoy or u.immune or u.attack_only) and (u.hp or 0) > 0
				and u.npc and Entity.IsAlive(u.npc) and not Entity.IsDormant(u.npc) then
				local d2 = (lx - u.x - (u.vx or 0) * eta) ^ 2 + (ly - u.y - (u.vy or 0) * eta) ^ 2
				local elite = u.big or fight.elite(u)
				local nearest = math.min((lx - u.x) ^ 2 + (ly - u.y) ^ 2, d2)
				if nearest < (elite and 365 or 275) ^ 2 then return end
				if nearest < 180625 then
					crowd = crowd + 1
					if crowd >= 3 then return end
				end
				if d2 <= (reach - 20) ^ 2 then
					local focus = ctx.boss_fight and ctx.boss_u or ctx.focus
					if focus and u.npc == focus.npc then keeps = true end
					count = count + 1
					major = major or elite
					heavy = heavy or u.hp > dmg4
				end
			end
		end
		if not keeps then return end
		local score = major and 4 or ((count >= 2 or heavy) and 2 or 0)
		if score == 0 then return end
		if saddle then
			for _, ally in ipairs(fight.heroes()) do
				if ally ~= hero and Entity.IsAlive(ally) and Entity.IsSameTeam(ally, hero) and not Entity.IsDormant(ally) then
					local ax, ay = origin(ally)
					if (ax - lx) ^ 2 + (ay - ly) ^ 2 <= 90000 then score = score + 2 end
				end
			end
		end
		if score <= best then return end
		if saddle and ctx.landing_safe then
			if not ctx.landing_safe(hero, lx, ly, eta, false, true) then return end
			if ctx.danger_fn and (ctx.danger_fn(lx, ly) or 0) > 0.25 then return end
		elseif not fight.safe_dash(ctx, lx, ly, false, eta) then return end
		if ctx.landing_safe and not ctx.landing_safe(hero, lx, ly, eta + 0.38, false, true) then return end
		best, x, y = score, lx, ly
	end
	consider(fx, fy)
	if point then
		for _, angle in ipairs({0.82, -0.82, 1.42, -1.42, 3.14159}) do
			local c, s = math.cos(angle), math.sin(angle)
			consider(fx * c - fy * s, fy * c + fx * s)
		end
	end
	if not x then return false end
	local ok, cp
	if point then ok, cp = hb.cast_pos(leap, x, y, ctx) else ok, cp = hb.cast_nt(leap, ctx) end
	if not ok then return false end
	hb.leap_owner, hb.leap_t = hero, t
	return true, math.max(cp or 0, eta), false
end
function hb.mr_arrow(hero, ctx, arr, units, dmg, hx, hy)
	local speed = special(arr, {"arrow_speed"})
	if speed <= 0 then speed = 900 end
	local length = special(arr, {"arrow_range"})
	if length <= 0 then length = 3000 end
	local radius = special(arr, {"arrow_width"})
	if radius <= 0 then radius = 115 end
	local prep = Ability.GetCastPoint(arr, false) or 0.50
	local tipped = fight.has_relic(hero, "moonlit_fletching")
	local candidates, finish, best = {}, nil, nil
	local raw = special(arr, {"damage", "AbilityDamage"})
	if ctx.captains_only then raw = hb.listed_damage(arr, {"damage", "AbilityDamage"})
	elseif raw <= 0 then raw = 60 + 100 * math.min(3, Ability.GetLevel(arr) - 1) end
	local bonus = special(arr, {"arrow_bonus_damage"})
	if bonus <= 0 then bonus = ctx.captains_only and 0 or 180 end
	local pierce = special(arr, {"pierce_units"}) > 0
	for _, u in ipairs(units) do
		local px, py, eta = hb.intercept(u, hx, hy, prep, speed, length)
		local d = px and math.sqrt(px * px + py * py)
		if d and d >= 1 then
			local major = fight.elite(u)
			local lethal = tipped and major
				and (not ctx.captains_only or (fight.captain_prey(u) and (pierce or hb.ahead(ctx, u, hx + px, hy + py, radius, prep, speed) == 0)))
				and hb.magic_finish(hero, u, raw + bonus * math.min(1, d / 1500), eta)
			local c = {npc = u.npc, x = hx + px, y = hy + py, vx = 0, vy = 0, hull = u.hull or 24,
				weight = (u.weight or 1) + (major and 2 or 0), major = major, hp = u.hp}
			candidates[#candidates + 1] = c
			if lethal and (not best or eta < best) then finish, best = c, eta end
		end
	end
	if ctx.captains_only then return finish ~= nil and hb.cast_pos(arr, finish.x, finish.y, ctx) end
	local x, y
	if finish then x, y = finish.x, finish.y
	else x, y = fight.best_line(hx, hy, candidates, radius * 2, length, 0, 0, nil) end
	if x then
		local dx, dy = x - hx, y - hy
		local d = math.max(1, math.sqrt(dx * dx + dy * dy))
		local worth, hits, first, close = false, 0, nil, math.huge
		for _, u in ipairs(candidates) do
			local rx, ry = u.x - hx, u.y - hy
			if dx * rx + dy * ry > 0 and math.abs(dx * ry - dy * rx) <= (radius + u.hull * 0.5) * d then
				hits = hits + 1
				local along = dx * rx + dy * ry
				if along < close then first, close = u, along end
				if u.major or (ctx.mana >= 0.35 and u.hp > dmg) then worth = true end
			end
		end
		if finish and (pierce or first == finish) then return hb.cast_pos(arr, x, y, ctx) end
		if (pierce and (hits >= 2 or worth)) or (not pierce and first
			and (first.major or (hits == 1 and not ctx.big and worth))) then return hb.cast_pos(arr, x, y, ctx) end
	end
	return false
end
function fight.finish_mirana(hero, ctx)
	local arr = hb.find_ab(hero, {"mirana_arrow_dc", "mirana_arrow"})
	if not arr or not hb.ready_ok(hero, arr, ctx) then return false end
	local hx, hy = origin(hero)
	return hb.mr_arrow(hero, ctx, arr, ctx.units, attack_damage(hero), hx, hy)
end
function hb.mirana(hero, ctx, allow_fn)
	local hx, hy = origin(hero)
	local units = {}
	for _, u in ipairs(ctx.units) do
		if u.npc and Entity.IsAlive(u.npc) and not Entity.IsDormant(u.npc) and u.visible ~= false
			and not (u.decoy or u.immune or u.attack_only or u.prio_destroy) and (u.hp or 0) > 0 then
			units[#units + 1] = u
		end
	end
	if #units == 0 or ctx.dodge_only or ctx.dodge_pending then return false end
	local H = __require("assets.dc_hazard")
	if H and H.finale_channel_unsafe and H.finale_channel_unsafe(hero, GameRules.GetGameTime()) then return false end
	local fled, ecp, einst = hb.mr_escape(hero, ctx, allow_fn, units, hx, hy)
	if fled then return fled, ecp, einst end
	local dmg = attack_damage(hero)
	local flare = hb.find_ab(hero, {"mirana_solar_flare_dc", "mirana_solar_flare"}, allow_fn)
	local sunb = fight.has_relic(hero, "sunburst_quiver")
	if flare and not hb.has_mod(hero, "modifier_mirana_solar_flare") and not hb.has_mod(hero, "modifier_mirana_solar_flare_buff")
		and hb.ready_ok(hero, flare, ctx) and (precious_ok(ctx) or sunb) then
		local n = hb.future_hits(units, hx, hy, 1050, 0.5)
		local sustained = false
		for _, u in ipairs(units) do
			if (u.x - hx) ^ 2 + (u.y - hy) ^ 2 <= 1102500 and u.hp > dmg * 2 then
				sustained = true
				break
			end
		end
		local support = false
		if sunb and n > 0 and sustained then
			for _, ally in ipairs(fight.heroes()) do
				if ally ~= hero and Entity.IsAlive(ally) and Entity.IsSameTeam(ally, hero) and not Entity.IsDormant(ally) and NPC.IsAttacking(ally) then
					local ax, ay = origin(ally)
					if (ax - hx) ^ 2 + (ay - hy) ^ 2 <= 1000000 then
						support = true
						break
					end
				end
			end
		end
		if sustained and (n >= (sunb and 2 or 3) or (n > 0 and ctx.big) or support) then
			return hb.cast_nt(flare, ctx)
		end
	end
	local leaped, lcp, linst = hb.mr_leap(hero, ctx, allow_fn, hx, hy)
	if leaped then return leaped, lcp, linst end
	local arr = hb.find_ab(hero, {"mirana_arrow_dc", "mirana_arrow"}, allow_fn)
	if arr and hb.ready_ok(hero, arr, ctx) then
		local ok, cp, inst = hb.mr_arrow(hero, ctx, arr, units, dmg, hx, hy)
		if ok then return ok, cp, inst end
	end
	local star = hb.find_ab(hero, {"mirana_starfall_dc", "mirana_starfall"}, allow_fn)
	if star and hb.ready_ok(hero, star, ctx) then
		if has(hb.ab_beh(star), B_POINT) or fight.has_relic(hero, "starcallers_sight") then
			if ctx.hp >= 0.48 and hb.can_channel(ctx, 300) then
				local rng = math.max(800, hb.ab_range(hero, star, 800))
				local radius = special(star, {"aoe_radius", "radius", "starfall_radius"})
				if radius <= 0 then radius = 450 end
				local x, y, sc, hits = fight.best_circle(hx, hy, units, radius, rng, 0.82, ctx.focus, true)
				if x and (hits >= 2 or sc >= 2.4) and hb.future_hits(units, x, y, radius, 0.25) > 0
					and hb.future_hits(units, x, y, radius, 1.30) > 0 then
					return hb.cast_pos(star, x, y, ctx)
				end
			end
		else
			local n_s, sc_s = hb.future_hits(units, hx, hy, math.max(hb.radius(star, 620), special(star, {"starfall_radius"})), Ability.GetCastPoint(star, false) or 0)
			if n_s >= 2 or sc_s >= 2.4 or (n_s >= 1 and ctx.mana >= 0.35 and units[1].hp > dmg) then
				return hb.cast_nt(star, ctx)
			end
		end
	end
	return false
end
