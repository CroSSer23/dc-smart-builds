function hb.mars_bulwark(hero, ctx, allow_fn)
	local bul = hb.find_ab(hero, {"mars_bulwark_dc", "mars_bulwark"}, allow_fn)
	if not bul or not ready(hero, bul) then return false end
	local beh = hb.ab_beh(bul)
	local hx, hy = origin(hero)
	local is_on = (Ability.GetToggleState and Ability.GetToggleState(bul)) or hb.has_mod(hero, "modifier_mars_bulwark_active")
		or hb.has_mod(hero, "modifier_mars_bulwark_active_dc")
	local want = hb.rlc(hero, "legion_standard") and not ctx.kiting and ctx.hp >= 0.36 and hb.enemies_in(ctx.units, hx, hy, 640) >= 1
	local now = GameRules.GetGameTime()
	if is_on and math.abs(now - (hb.bul_t or -99)) >= 0.5 then
		local costs = NPC.HasState(hero, Enum.ModifierState.MODIFIER_STATE_DISARMED) == true
		if costs ~= hb.bul_costs then log("reactive", "bulwark", costs and "stops attacks" or "keeps attacks") end
		hb.bul_costs = costs
	end
	if want and hb.bul_costs and not ctx.boss_fight and ctx.hp >= 0.50 then
		local need = 3
		for _, a in ipairs(hb.support_rows(hero, ctx)) do
			if a.unit ~= hero and a.hp < 0.6 and a.d <= 200 then need = 2 end
		end
		want = hb.enemies_in(ctx.units, hx, hy, 425) >= need - (is_on and 1 or 0)
	end
	if (want and true or false) == (is_on and true or false) then return false end
	if now < (hb.bul_t or -99) then hb.bul_t = nil end
	if now - (hb.bul_t or -99) < 1 then return false end
	if has(beh, B_TOGGLE) and not has(beh, B_POINT) then
		if Ability.Toggle(bul, false, ctx.push == true, true, ctx.tag) == false then return false end
		mark(bul)
		hb.bul_t = now
		return true, 0, true
	end
	local ok, cp, inst
	if has(beh, B_POINT) then
		local tgt = want and (ctx.focus or fight.nearest(hx, hy, ctx.units)) or nil
		if want and not tgt then return false end
		ok, cp, inst = hb.cast_pos(bul, tgt and tgt.x or hx, tgt and tgt.y or hy, ctx)
	else
		ok, cp, inst = hb.cast_nt(bul, ctx)
	end
	if ok then hb.bul_t = now end
	return ok, cp, inst
end
function hb.mars(hero, ctx, allow_fn)
	fight.i3_ctx(ctx)
	local hx, hy = origin(hero)
	local units = ctx.units
	local okb, cpb, instb = hb.mars_bulwark(hero, ctx, allow_fn)
	if okb then return okb, cpb, instb end
	local arena = hb.find_ab(hero, {"mars_arena_of_blood_dc", "mars_arena_of_blood"}, allow_fn)
	if arena and not ctx.dodge_pending and not ctx.kiting and hb.ready_ok(hero, arena, ctx) and precious_ok(ctx) then
		local rng = hb.ab_range(hero, arena, 450)
		local rad = hb.radius(arena, 520)
		local x, y, sc, hits = fight.best_circle(hx, hy, units, rad, rng, 0.35, ctx.focus, true)
		if x and (hits >= 4 or sc >= 3.8) and hb.future_hits(units, x, y, rad, 0.65) >= math.min(3, hits) then
			return hb.cast_pos(arena, x, y, ctx)
		end
	end
	local spear = hb.find_ab(hero, {"mars_spear_dc", "mars_spear"}, allow_fn)
	if spear and hb.ready_ok(hero, spear, ctx) then
		local rng = hb.ab_range(hero, spear, 1100)
		local x, y, sc, hits = fight.best_line(hx, hy, units, 180, rng, 1400, 0.25, ctx.focus)
		local blast = 0
		if x and hits < 2 and fight.has_relic(hero, "boomstick") then
			local k = rng / math.max(1, dist(hx, hy, x, y))
			blast = hb.future_hits(units, hx + (x - hx) * k, hy + (y - hy) * k, 600, 0.25 + rng / 1400)
		end
		if x and (hits >= 2 or sc >= 2.2 or ctx.big or blast >= 3) then
			if blast >= 3 then ctx.aim_log = " spear_blast=" .. blast end
			return hb.cast_pos(spear, x, y, ctx)
		end
	end
	local reb = hb.find_ab(hero, {"mars_gods_rebuke_dc", "mars_gods_rebuke"}, allow_fn)
	if reb and hb.ready_ok(hero, reb, ctx) then
		local total_r = hb.rlc(hero, "total_rebuke")
		if not total_r or ctx.hp >= 0.42 then
			local count, _, near = fight.contact_targets(reb, units, hx, hy, 500)
			local ang = special(reb, {"angle"})
			local edge = math.cos(math.rad((ang > 0 and ang <= 360 and ang or 140) * 0.5))
			local aim, best, hits
			for _, u in ipairs(near) do
				local dx, dy = u.x - hx, u.y - hy
				local d = math.max(1, dist(hx, hy, u.x, u.y))
				local sc, n = 0, 0
				for _, v in ipairs(near) do
					if v == u or dx * (v.x - hx) + dy * (v.y - hy) >= edge * d * dist(hx, hy, v.x, v.y) then
						sc, n = sc + (v.weight or 1), n + 1
					end
				end
				if (not best or sc > best) and (not total_r or (hb.dashok(ctx, u.x, u.y) and fight.safe_dash(ctx, u.x, u.y))) then best, hits, aim = sc, n, u end
			end
			if count > 0 and aim and (hits >= 2 or best >= 2.0 or ctx.mana >= 0.25) then
				return hb.cast_pos(reb, aim.x, aim.y, ctx)
			end
		end
	end
	return false
end
