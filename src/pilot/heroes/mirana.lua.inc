function hb.mirana(hero, ctx, allow_fn)
	local hx, hy = origin(hero)
	local units = ctx.units
	local flare = hb.find_ab(hero, {"mirana_solar_flare", "mirana_solar_flare_dc", "mirana_invis", "mirana_invis_dc"}, allow_fn)
	if flare and hb.ready_ok(hero, flare, ctx) and precious_ok(ctx) and not hb.has_mod(hero, "modifier_mirana_solar_flare")
		and not hb.has_mod(hero, "modifier_mirana_solar_flare_buff") then
		if hb.enemies_in(units, hx, hy, 1000) >= 3 or ctx.big then
			return hb.cast_nt(flare, ctx)
		end
	end
	local star = hb.find_ab(hero, {"mirana_starfall_dc", "mirana_starfall"}, allow_fn)
	if star and hb.ready_ok(hero, star, ctx) then
		local beh = hb.ab_beh(star)
		if has(beh, B_POINT) then
			if ctx.hp >= 0.48 and hb.can_channel(ctx, 300) then
				local rng = hb.ab_range(hero, star, 900)
				local x, y, sc, hits = fight.best_circle(hx, hy, units, 450, rng, 0.3, ctx.focus)
				if x and (hits >= 3 or sc >= 3.0) and hb.future_hits(units, x, y, 450, 1.30) > 0 then
					return hb.cast_pos(star, x, y, ctx)
				end
			end
		else
			local n_s, sc_s = hb.future_hits(units, hx, hy, hb.radius(star, 620), fight.cast_delay(star, 0))
			if n_s >= 2 or sc_s >= 2.4 or (n_s >= 1 and ctx.mana >= 0.35) then
				return hb.cast_nt(star, ctx)
			end
		end
	end
	local arr = hb.find_ab(hero, {"mirana_arrow"}, allow_fn)
	if arr and hb.ready_ok(hero, arr, ctx) then
		local aspd, araw = special(arr, {"arrow_speed"}), special(arr, {"arrow_damage", "damage", "AbilityDamage"})
		local aprep = fight.cast_delay(arr, 0.5)
		if aspd <= 0 then aspd = 900 end
		for _, u in ipairs(araw > 0 and units or {}) do
			if hb.eliteu(u) and not (u.immune or u.decoy or u.attack_only) then
				local px, py, eta = hb.intercept(u, hx, hy, aprep, aspd, 1500)
				if px and hb.magic_finish(hero, u, araw, eta) then
					local _, first = hb.line_hits(ctx, hx + px, hy + py, 115, aprep, aspd)
					if first == u then return hb.cast_pos(arr, hx + px, hy + py, ctx) end
				end
			end
		end
		local x, y, sc, hits = fight.best_line(hx, hy, units, 140, 1500, 900, fight.cast_delay(arr, 0.5), ctx.focus, true, true)
		if x and hits > 0 and (sc >= 2.0 or ctx.big or ctx.mana >= 0.35) then
			return hb.cast_pos(arr, x, y, ctx)
		end
	end
	local leap = hb.find_ab(hero, {"mirana_leap"}, allow_fn)
	if leap and hb.ready_ok(hero, leap, ctx) then
		local fx, fy = hb.hero_forward(hero)
		if fx then
			local reach = special(leap, {"leap_distance"})
			if reach <= 0 then reach = 650 end
			local lx, ly = hx + fx * reach, hy + fy * reach
			local lspd = special(leap, {"leap_speed"})
			local leta = fight.cast_delay(leap, 0) + reach / (lspd > 0 and lspd or 1300)
			local land_n = hb.enemies_in(units, lx, ly, 380)
			local close_n = hb.enemies_in(units, hx, hy, 320)
			local moon = hb.has_mod(hero, "modifier_item_dark_carnival_relic_moonstrider_saddle")
			local t_l = GameRules.GetGameTime()
			if land_n == 0 and ((close_n >= 2 and ctx.hp < 0.55) or (moon and ctx.big and close_n >= 1)) and not hb.unsafe(ctx, lx, ly) and fight.safe_dash(ctx, lx, ly, true, leta) then
				hb.leap_t = t_l
				return hb.cast_nt(leap, ctx)
			end
			local atk = (NPC.GetAttackRange(hero) or 600) + 60
			local chg = (Ability.GetCurrentCharges and Ability.GetCurrentCharges(leap)) or 0
			local lt = hb.leap_t or -99
			if chg >= 2 and not ctx.kiting and ctx.hp >= 0.50 and (t_l < lt or t_l - lt >= 2) and not hb.has_mod(hero, "modifier_mirana_leap_buff")
				and hb.enemies_in(units, lx, ly, ctx.big and 365 or 275) == 0 and hb.enemies_in(units, lx, ly, 425) < 3
				and hb.enemies_in(units, hx, hy, atk) == 0 and hb.enemies_in(units, lx, ly, atk) >= 1 and not hb.unsafe(ctx, lx, ly) and fight.safe_dash(ctx, lx, ly, false, leta) then
				local ok_l, cp_l, in_l = hb.cast_nt(leap, ctx)
				if ok_l then hb.leap_t = t_l end
				return ok_l, cp_l, in_l
			end
		end
	end
	return false
end
