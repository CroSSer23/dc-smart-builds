function hb.hoodwink(hero, ctx, allow_fn)
	local hx, hy = origin(hero)
	local units = ctx.units
	local t = GameRules.GetGameTime()
	local boom = hb.find_ab(hero, {"hoodwink_hunters_boomerang"}, allow_fn)
	if boom and hb.ready_ok(hero, boom, ctx) then
		local rng = hb.ab_range(hero, boom, 900)
		local x, y, sc, hits = fight.best_line(hx, hy, units, 240, rng, 1100, 0.2, ctx.focus)
		if x and hits > 0 and (hits >= 2 or sc >= 2.2 or ctx.big) then
			return hb.cast_pos(boom, x, y, ctx)
		end
	end
	local bw = hb.find_ab(hero, {"hoodwink_bushwhack"}, allow_fn)
	if bw and hb.ready_ok(hero, bw, ctx) then
		local rng = hb.ab_range(hero, bw, 1000)
		local net_s = hb.has_mod(hero, "modifier_item_dark_carnival_relic_bandits_net")
		if hb.acorn_x and (t - hb.acorn_t) <= 3.5 and dist(hx, hy, hb.acorn_x, hb.acorn_y) <= rng then
			if hb.enemies_in(units, hb.acorn_x, hb.acorn_y, 285) >= 1 then
				return hb.cast_pos(bw, hb.acorn_x, hb.acorn_y, ctx)
			end
		end
		if not net_s then
			local x, y, _, hits = fight.best_circle(hx, hy, units, 265, rng, 0.35, ctx.focus)
			if x and (hits >= 2 or (ctx.big and hits >= 1)) and hb.tree_near(x, y, Entity.GetAbsOrigin(hero).z, 265) then
				return hb.cast_pos(bw, x, y, ctx)
			end
		end
		if net_s then
			local x, y, sc, hits = fight.best_circle(hx, hy, units, 265, rng, 0.35, ctx.focus)
			if x and (hits >= 2 or sc >= 2.5) then
				return hb.cast_pos(bw, x, y, ctx)
			end
		end
	end
	local ac = hb.find_ab(hero, {"hoodwink_acorn_shot"}, allow_fn)
	if ac and hb.ready_ok(hero, ac, ctx) then
		local rng = hb.ab_range(hero, ac, 900)
		local x, y, sc, hits = fight.best_circle(hx, hy, units, 300, rng, 0.2, ctx.focus)
		if x and hits > 0 and (hits >= 2 or sc >= 2.0 or ctx.mana >= 0.30) then
			hb.acorn_x, hb.acorn_y, hb.acorn_t = x, y, t
			return hb.cast_pos(ac, x, y, ctx)
		end
	end
	local scur = hb.find_ab(hero, {"hoodwink_scurry"}, allow_fn)
	if scur and hb.ready_ok(hero, scur, ctx) and not hb.has_mod(hero, "modifier_hoodwink_scurry_active") then
		local calt = hb.has_mod(hero, "modifier_item_dark_carnival_relic_conifer_caltrops")
		if ctx.kiting or ctx.hp < 0.65 or hb.enemies_in(units, hx, hy, 400) >= 1 or calt then
			return hb.cast_nt(scur, ctx)
		end
	end
	local dec = hb.find_ab(hero, {"hoodwink_decoy"}, allow_fn)
	if dec and hb.ready_ok(hero, dec, ctx) then
		if ctx.kiting or hb.enemies_in(units, hx, hy, 450) >= 2 then
			return hb.cast_nt(dec, ctx)
		end
	end
	local ss = hb.find_ab(hero, {"hoodwink_sharpshooter"}, allow_fn)
	if ss and hb.ready_ok(hero, ss, ctx) and not ctx.kiting and ctx.hp >= 0.48 and precious_ok(ctx) then
		if hb.enemies_in(units, hx, hy, 460) == 0 and hb.can_channel(ctx, 440) then
			local u = fight.best_unit(hx, hy, units, 2400, 0, ctx.focus, true, nil, true)
			if u and (u.big or u.hero or #units >= 4) then
				return hb.cast_pos(ss, u.x, u.y, ctx)
			end
		end
	end
	return false
end
