function hb.techies(hero, ctx, allow_fn)
	local hx, hy = origin(hero)
	local units = ctx.units
	local t = GameRules.GetGameTime()
	local launch = hb.find_ab(hero, {"techies_suicide_launch_dc", "techies_suicide_launch"}, allow_fn)
	if launch and hb.ready_ok(hero, launch, ctx) then
		local mw = hb.medic_windup_t or -99
		if t < mw or t - mw >= 0.35 or ctx.hp < 0.55 then return hb.cast_nt(launch, ctx) end
		return false
	end
	local buff = hb.tazer_buff
	if buff and (t < buff.t or t - buff.t >= buff.dur or not (buff.tgt and Entities.Contains(buff.tgt) and Entity.IsAlive(buff.tgt))) then
		hb.tazer_buff, buff = nil, nil
	end
	local stop = buff and t - buff.t >= 0.1 and hb.find_ab(hero, {"techies_reactive_tazer_stop_dc", "techies_reactive_tazer_stop"}, allow_fn)
	if stop and hb.ready_ok(hero, stop, ctx) then
		local bx, by = origin(buff.tgt)
		local victims, kills = 0, 0
		for _, u in ipairs(units) do
			if dist(bx, by, u.x, u.y) <= buff.r - 10 then
				victims = victims + 1
				if hb.magic_finish(hero, u, buff.dmg, 0.1) then kills = kills + 1 end
			end
		end
		local thp = Entity.GetHealth(buff.tgt) / math.max(1, Entity.GetMaxHealth(buff.tgt))
		if kills > 0 or (thp <= 0.45 and victims >= 2) then
			local ok, cp, inst = hb.cast_nt(stop, ctx)
			if ok then
				hb.tazer_buff = nil
				return ok, cp, inst
			end
		end
	end
	local mad = hb.tmad
	if mad and (t < mad.t or t - mad.t > 90) then hb.tmad, mad = nil, nil end
	if mad and t >= mad.t + mad.cp then
		local btn = hb.find_ab(hero, {"techies_focused_detonate_dc", "techies_focused_detonate"}, allow_fn)
		if btn and hb.ready_ok(hero, btn, ctx) then
			local n_d, el_d = 0, false
			for _, u in ipairs(units) do
				if dist(mad.x, mad.y, u.x, u.y) <= mad.r then
					n_d = n_d + 1
					if u.big or u.hero then el_d = true end
				end
			end
			if n_d >= 2 or el_d then
				local ok, cp, inst = hb.cast_nt(btn, ctx)
				if ok then
					hb.tmad = nil
					return ok, cp, inst
				end
			end
		end
	end
	local tz = hb.find_ab(hero, {"techies_reactive_tazer_dc", "techies_reactive_tazer"}, allow_fn)
	if tz and hb.ready_ok(hero, tz, ctx) then
		local beh = hb.ab_beh(tz)
		if has(beh, B_UNIT) then
			local rng = hb.ab_range(hero, tz, 600)
			local coil = hb.has_mod(hero, "modifier_item_dark_carnival_relic_spare_coil")
			local ally = coil and hb.best_ally(hero, rng, "frontline", units) or hb.aid_target(hero, ctx, rng, 0.72)
			local ahp = ally and (Entity.GetHealth(ally) / math.max(1, Entity.GetMaxHealth(ally))) or 1
			local ally_near = 0
			if ally and coil then
				local ax, ay = origin(ally)
				ally_near = hb.enemies_in(units, ax, ay, 450)
			end
			if ally and (ahp < 0.72 or ally_near >= 2) then
				return hb.tazer_note(tz, ally, t, hb.cast_tgt(tz, ally, ctx))
			elseif ctx.hp < 0.75 or hb.enemies_in(units, hx, hy, 400) >= 1 then
				return hb.tazer_note(tz, hero, t, hb.cast_tgt(tz, hero, ctx))
			end
		elseif has(beh, B_NO_TARGET) and (ctx.hp < 0.75 or hb.enemies_in(units, hx, hy, 400) >= 1) then
			return hb.tazer_note(tz, hero, t, hb.cast_nt(tz, ctx))
		end
	end
	local bomb = hb.find_ab(hero, {"techies_mutually_assured_destruction_dc", "techies_mutually_assured_destruction"}, allow_fn)
	if bomb and hb.ready_ok(hero, bomb, ctx) and has(hb.ab_beh(bomb), B_POINT) and not ctx.kiting and ctx.hp >= 0.56
		and hb.contact(ctx, 250, 0.28) == 0 and not hb.unsafe(ctx, hx, hy) then
		local cp = math.max(0.7, fight.cast_delay(bomb, 1))
		if not (ctx.max_cast_point and cp > ctx.max_cast_point) and not (mad and t < mad.t + mad.cp + 0.35) then
			local delay = special(bomb, {"explosion_delay"})
			local rad = special(bomb, {"radius"})
			local r = math.max(50, (rad > 0 and rad or 400) - 36)
			local x, y, sc, hits = fight.best_circle(hx, hy, units, r, hb.ab_range(hero, bomb, 450), math.max(cp, 1) + (delay > 0 and delay or 1.5), ctx.focus)
			if x and (hits >= 2 or (ctx.big and sc >= 2.0)) then
				local ok, cp2, inst = hb.cast_pos(bomb, x, y, ctx)
				if ok then
					hb.tmad = {t = t, cp = cp, x = x, y = y, r = r}
					return ok, cp2, inst
				end
			end
		end
	end
	local sb = hb.find_ab(hero, {"techies_sticky_bomb"}, allow_fn)
	if sb and hb.ready_ok(hero, sb, ctx) then
		local rng = hb.ab_range(hero, sb, 1000)
		local x, y, sc, hits = fight.best_circle(hx, hy, units, hb.radius(sb, 300), rng, 0.35, ctx.focus)
		if x and (hits >= 1 or sc >= 1.5) then
			return hb.cast_pos(sb, x, y, ctx)
		end
	end
	local lm = hb.find_ab(hero, {"techies_land_mines", "techies_land_mines_dc"}, allow_fn)
	if lm and hb.ready_ok(hero, lm, ctx) then
		local rng = hb.ab_range(hero, lm, 450)
		local x, y = hb.new_zone("mine", ctx, 400, rng, 0.4, 355, 1, math.huge)
		if x then return hb.place("mine", lm, x, y, ctx, 6) end
	end
	local bo = hb.find_ab(hero, {"techies_suicide", "techies_suicide_dc"}, allow_fn)
	local sign = hb.find_ab(hero, {"techies_minefield_sign_dc"}, allow_fn)
	if sign and hb.ready_ok(hero, sign, ctx) and ctx.hp >= 0.58 and hb.can_channel(ctx, 230) then
		local ar = special(sign, {"aura_radius"})
		local n_sg, el_sg = hb.contact(ctx, (ar > 0 and ar or 650) - 55, 0.75)
		if n_sg >= 3 or (el_sg and n_sg >= 1) then return hb.cast_pos(sign, hx, hy, ctx) end
	end
	if bo and hb.ready_ok(hero, bo, ctx) and hb.has_mod(hero, "modifier_item_dark_carnival_relic_medic_spring") then
		local mrng = math.max(hb.ab_range(hero, bo, 1000), 1400 + (NPC.GetCastRangeBonus(hero) or 0))
		local ally = hb.aid_target(hero, ctx, mrng, 0.52)
		local ax, ay = 0, 0
		if ally then ax, ay = origin(ally) end
		if ally and hb.enemies_in(units, ax, ay, 360) > 0 and not hb.unsafe(ctx, ax, ay) then
			local ok, cp, inst = hb.cast_pos(bo, ax, ay, ctx)
			if ok then
				hb.medic_windup_t = t
				return ok, cp, inst
			end
		end
	end
	if bo and hb.ready_ok(hero, bo, ctx) and not ctx.kiting and ctx.hp >= 0.56 then
		local rng = hb.ab_range(hero, bo, 1000)
		local x, y, sc, hits = fight.best_circle(hx, hy, units, 400, rng, 0.75, ctx.focus)
		if x and (hits >= 3 or sc >= 3.5) and not hb.unsafe(ctx, x, y) and fight.safe_dash(ctx, x, y, false, 0.75) then
			local ok, cp, inst = hb.cast_pos(bo, x, y, ctx)
			if ok then hb.medic_windup_t = t end
			return ok, cp, inst
		end
	end
	return false
end
