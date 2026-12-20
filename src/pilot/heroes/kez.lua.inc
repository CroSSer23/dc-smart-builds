function hb.kez(hero, ctx, allow_fn)
	local hx, hy = origin(hero)
	local units = ctx.units
	local t = GameRules.GetGameTime()
	local rdance = hb.find_ab(hero, {"kez_raptor_dance", "kez_raptor_dance_dc"}, allow_fn)
	if rdance and hb.ready_ok(hero, rdance, ctx) and precious_ok(ctx) then
		local n_rd, el_rd = hb.contact(ctx, hb.radius(rdance, 425), fight.cast_delay(rdance, 0))
		if n_rd >= 3 or (el_rd and n_rd >= 1) or (n_rd >= 1 and ctx.hp < 0.38) then
			return hb.cast_nt(rdance, ctx)
		end
	end
	local eslash = hb.find_ab(hero, {"kez_echo_slash"}, allow_fn)
	if eslash and hb.ready_ok(hero, eslash, ctx) then
		local x, y, sc, hits = fight.best_line(hx, hy, units, 240, 620, 0, 0.25, ctx.focus)
		if x and hits > 0 and (hits >= 2 or sc >= 2.0 or ctx.mana >= 0.25) then
			return hb.cast_pos(eslash, x, y, ctx)
		end
	end
	local gclaw = hb.find_ab(hero, {"kez_grappling_claw"}, allow_fn)
	if gclaw and hb.ready_ok(hero, gclaw, ctx) and ctx.hp >= 0.40 and not ctx.kiting then
		local rng = hb.ab_range(hero, gclaw, 800)
		local kraw = hb.has_mod(hero, "modifier_item_dark_carnival_relic_kraws_old_faithful")
		local u = fight.best_unit(hx, hy, units, rng, 0, ctx.focus, false)
		if u and dist(hx, hy, u.x, u.y) >= (kraw and 155 or 220) and not hb.unsafe(ctx, u.x, u.y) and hb.enemies_in(units, u.x, u.y, 350) < 4
			and fight.safe_dash(ctx, u.x, u.y, false, fight.cast_delay(gclaw, 0) + dist(hx, hy, u.x, u.y) / 1800) then
			return hb.cast_tgt(gclaw, u.npc, ctx)
		end
	end
	local kkat = hb.find_ab(hero, {"kez_kazurai_katana"}, allow_fn)
	if kkat and hb.ready_ok(hero, kkat, ctx) and has(hb.ab_beh(kkat), B_UNIT) then
		local u = fight.best_unit(hx, hy, units, 300, 0, ctx.focus, false)
		if u and (u.big or u.hero or (u.hp or 0) > attack_damage(hero) * 2.0) then
			return hb.cast_tgt(kkat, u.npc, ctx)
		end
	end
	local rveil = hb.find_ab(hero, {"kez_ravens_veil", "kez_ravens_veil_dc"}, allow_fn)
	if rveil and hb.ready_ok(hero, rveil, ctx) and (precious_ok(ctx) or ctx.hp < 0.45) then
		if hb.enemies_in(units, hx, hy, 650) >= 2 or ctx.hp < 0.45 then
			return hb.cast_nt(rveil, ctx)
		end
	end
	local frush = hb.find_ab(hero, {"kez_falcon_rush"}, allow_fn)
	if frush and hb.ready_ok(hero, frush, ctx) then
		if hb.enemies_in(units, hx, hy, 600) >= 1 then
			return hb.cast_nt(frush, ctx)
		end
	end
	local ttoss = hb.find_ab(hero, {"kez_talon_toss"}, allow_fn)
	if ttoss and hb.ready_ok(hero, ttoss, ctx) then
		local rng = hb.ab_range(hero, ttoss, 1100)
		local u = fight.best_unit(hx, hy, units, rng, 350, ctx.focus, true)
		if u then return hb.cast_tgt(ttoss, u.npc, ctx) end
	end
	local sw = hb.find_ab(hero, {"kez_switch_weapons"}, allow_fn)
	local st_t = hb.stance_t or -99
	if sw and hb.ready_ok(hero, sw, ctx) and (t < st_t or t - st_t >= 2.2) and hb.enemies_in(units, hx, hy, 750) >= 1 then
		local ok_sw, cp_sw, in_sw = hb.cast_nt(sw, ctx)
		if ok_sw then hb.stance_t = t end
		return ok_sw, cp_sw, in_sw
	end
	return false
end
