function hb.kez_ult_contact(ctx, ab, x, y, radius, delay)
	if not ctx.boss_fight or ctx.hp < 0.45 then return true end
	local b = ctx.boss_u
	if not fight.boss_available(b) then return false end
	local r = special(ab, {"radius", "aoe_radius", "blind_radius"})
	if r < 100 then r = radius end
	return dist(x, y, b.x + (b.vx or 0) * delay, b.y + (b.vy or 0) * delay) <= r
end
function hb.kez_echo(hero, ctx, ab)
	local flags = hb.ab_beh(ab)
	local fixed = has(flags, B_NO_TARGET) and not has(flags, B_POINT)
	if hb.echo_flags ~= flags then
		hb.echo_flags = flags
		log("reactive", "echo_slash", fixed and "no target" or "point", flags)
	end
	local hx, hy = origin(hero)
	local n, score
	if fixed then n, score = hb.facing_hits(hero, ctx.units, 620, 120, 0.25) end
	if n then
		if n >= 1 and (n >= 2 or score >= 2.0 or ctx.mana >= 0.25) then
			local ok, cp, inst = hb.cast_nt(ab, ctx)
			if ok then ctx.aim_log = " echo_ahead=" .. n end
			return ok, cp, inst
		end
		return false
	end
	local x, y, sc, hits = fight.best_line(hx, hy, ctx.units, 240, 620, 0, 0.25, ctx.focus)
	if x and hits > 0 and (hits >= 2 or sc >= 2.0 or ctx.mana >= 0.25) then
		return hb.cast_pos(ab, x, y, ctx)
	end
	return false
end
function hb.attacker(hero, ctx)
	local hx, hy = origin(hero)
	local t = GameRules.GetGameTime()
	local best, rank
	for _, u in ipairs(ctx.units) do
		local d = dist(hx, hy, u.x, u.y)
		if u.visible ~= false and not u.decoy and d <= math.max(240, (u.reach or 150) + 75) then
			local ok, target = pcall(NPC.GetAttackTarget, u.npc)
			local at = fight.hurt_by and fight.hurt_by[Entity.GetIndex(u.npc)]
			local aims = ok and target == hero
			if aims or (at and t >= at and t - at <= 1.5) then
				local score = (aims and 1000 or 0) + (u.big and 400 or 0) - d
				if not best or score > rank then best, rank = u, score end
			end
		end
	end
	return best
end
function hb.kez(hero, ctx, allow_fn)
	local hx, hy = origin(hero)
	local units = ctx.units
	local t = GameRules.GetGameTime()
	local rdance = hb.find_ab(hero, {"kez_raptor_dance_dc", "kez_raptor_dance"}, allow_fn)
	if rdance and hb.ready_ok(hero, rdance, ctx) and precious_ok(ctx) then
		local cpd = fight.cast_delay(rdance, 1)
		local n_rd, el_rd = hb.contact(ctx, hb.radius(rdance, 425), cpd)
		if not ctx.dodge_pending and (n_rd >= 3 or el_rd or (n_rd >= 1 and ctx.hp < 0.38))
			and hb.kez_ult_contact(ctx, rdance, hx, hy, 425, cpd) then
			return hb.cast_nt(rdance, ctx)
		end
	end
	local eslash = hb.find_ab(hero, {"kez_echo_slash"}, allow_fn)
	if eslash and hb.ready_ok(hero, eslash, ctx) then
		local ok, cp, inst = hb.kez_echo(hero, ctx, eslash)
		if ok then return true, cp, inst end
	end
	local gclaw = hb.find_ab(hero, {"kez_grappling_claw"}, allow_fn)
	if gclaw and hb.ready_ok(hero, gclaw, ctx) and ctx.hp >= 0.40 and not ctx.kiting and not ctx.trapped and not ctx.dodge_pending and not ctx.exit_rush then
		local rng = hb.ab_range(hero, gclaw, 800)
		local kraw = fight.has_relic(hero, "kraws_old_faithful")
		local speed = special(gclaw, {"grapple_speed"})
		local cp = fight.cast_delay(gclaw, 0)
		local best, top
		for _, u in ipairs(units) do
			local d = dist(hx, hy, u.x, u.y)
			local score = (u.weight or 1) + (u == ctx.focus and 1 or 0) - d * 0.0002
			if d >= (kraw and 155 or 220) and d <= rng and (not top or score > top)
				and fight.volley_target(u) and fight.live_target(hero, u.npc)
				and fight.safe_dash(ctx, u.x, u.y, false, cp + d / (speed > 0 and speed or 1800)) then
				best, top = u, score
			end
		end
		if best then return hb.cast_tgt(gclaw, best.npc, ctx) end
	end
	local kkat = hb.find_ab(hero, {"kez_kazurai_katana"}, allow_fn)
	if kkat and hb.ready_ok(hero, kkat, ctx) and has(hb.ab_beh(kkat), B_UNIT) then
		local u = fight.best_unit(hx, hy, units, hb.ab_range(hero, kkat, 200), 0, ctx.focus, false)
		if u and (u.big or u.hero or (u.hp or 0) > attack_damage(hero) * 2.0) then
			return hb.cast_tgt(kkat, u.npc, ctx)
		end
	end
	local talon = fight.has_relic(hero, "adepts_talon")
	if talon or (ctx.hp < 0.35 and not ctx.exit_rush and not ctx.dodge_pending) then
		local shodo = hb.find_ab(hero, {"kez_shodo_sai"}, allow_fn)
		if shodo and hb.ready_ok(hero, shodo, ctx) then
			local n_close = hb.enemies_in(units, hx, hy, 420)
			local foe = hb.attacker(hero, ctx)
			if foe and (ctx.hp < 0.35 or talon and (ctx.hp < 0.56 or n_close >= 3)) and has(hb.ab_beh(shodo), B_POINT) then
				ctx.aim_log = " shodo=attacker" .. (talon and "" or " emergency")
				return hb.cast_pos(shodo, foe.x, foe.y, ctx)
			end
			if talon and ((ctx.hp < 0.56 and n_close >= 1) or n_close >= 3) then
				local near = fight.nearest(hx, hy, units)
				if near and has(hb.ab_beh(shodo), B_POINT) then
					return hb.cast_pos(shodo, near.x, near.y, ctx)
				elseif has(hb.ab_beh(shodo), B_NO_TARGET) then
					return hb.cast_nt(shodo, ctx)
				end
			end
		end
	end
	local rveil = hb.find_ab(hero, {"kez_ravens_veil_dc", "kez_ravens_veil"}, allow_fn)
	local shawk = fight.has_relic(hero, "shadowhawks_charm")
	if rveil and hb.ready_ok(hero, rveil, ctx) and (precious_ok(ctx) or ctx.hp < 0.45 or shawk) then
		if ctx.hp < 0.45 or (hb.kez_ult_contact(ctx, rveil, hx, hy, 650, fight.cast_delay(rveil, 0))
			and (ctx.boss_fight or hb.enemies_in(units, hx, hy, 650) >= (shawk and 1 or 2))) then
			return hb.cast_nt(rveil, ctx)
		end
	end
	local frush = hb.find_ab(hero, {"kez_falcon_rush"}, allow_fn)
	if frush and hb.ready_ok(hero, frush, ctx) then
		if not ctx.kiting and hb.future_hits(units, hx, hy, 600, 0.3) >= 1 then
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
	if sw and not ctx.dodge_pending and not hb.has_mod(hero, "modifier_kez_falcon_rush_buff") and hb.ready_ok(hero, sw, ctx)
		and (t < st_t or t - st_t >= 2.2) and hb.enemies_in(units, hx, hy, 750) >= 1 then
		local ok_sw, cp_sw, in_sw = hb.cast_nt(sw, ctx)
		if ok_sw then hb.stance_t = t end
		return ok_sw, cp_sw, in_sw
	end
	return false
end
