function hb.sniper(hero, ctx, allow_fn)
	local hx, hy = origin(hero)
	local units = ctx.units
	local t = GameRules.GetGameTime()
	local cg = hb.find_ab(hero, {"sniper_concussive_grenade"}, allow_fn)
	if cg and hb.ready_ok(hero, cg, ctx) then
		local near = fight.nearest(hx, hy, units)
		if near and dist(hx, hy, near.x, near.y) <= 380 then
			local nd = math.max(1, dist(hx, hy, near.x, near.y))
			local push = hb.kv(cg, "knockback_distance", 475)
			if fight.safe_dash(ctx, hx - (near.x - hx) / nd * push, hy - (near.y - hy) / nd * push, true, fight.cast_delay(cg, 0.1) + 0.4) then
				return hb.cast_pos(cg, (hx + near.x) * 0.5, (hy + near.y) * 0.5, ctx)
			end
		end
	end
	local hs = hb.find_ab(hero, {"sniper_headshot_dc"}, allow_fn)
	if hs and hb.ready_ok(hero, hs, ctx) and has(hb.ab_beh(hs), B_POINT) then
		local rng = hb.ab_range(hero, hs, 600)
		local x, y, sc, hits = hb.blast_cone(ctx, hx, hy, units, math.min(rng, 600), 225, 450, 3000, 225, fight.cast_delay(hs, 0.3))
		if x then hits = sc else x, y, sc, hits = fight.best_line(hx, hy, units, 300, rng, 0, 0.1, ctx.focus) end
		if x and hits >= 1 then
			return hb.cast_pos(hs, x, y, ctx)
		end
	end
	local sh = hb.find_ab(hero, {"sniper_shrapnel_dc", "sniper_shrapnel"}, allow_fn)
	if sh and hb.ready_ok(hero, sh, ctx) then
		local zones = hb.active_zones("shrap", hero, t)
		if #zones == 0 or t - zones[#zones].at >= 2.5 then
			local radius = hb.radius(sh, 450)
			local fresh, crowd = {}, {}
			for _, u in ipairs(units) do
				local covered = u.immune or u.prio_destroy
				for _, z in ipairs(zones) do
					if dist(u.x, u.y, z.x, z.y) <= z.radius then covered = true; break end
				end
				if not covered then
					crowd[#crowd + 1] = u
					if u.big or u.hero or (u.hp or 0) > attack_damage(hero) * 1.5 then fresh[#fresh + 1] = u end
				end
			end
			local rng = hb.ab_range(hero, sh, 1600)
			local x, y, sc, hits = fight.best_circle(hx, hy, fresh, radius, rng, 0.8, ctx.focus)
			local sh_need = (((Ability.GetCurrentCharges and Ability.GetCurrentCharges(sh)) or 2) <= 1 and not ctx.big) and 3 or 2
			if not (x and (hits >= sh_need or sc >= 2.2 + (sh_need - 2) * 0.8)) and #crowd >= 6 then
				local cx, cy, csc, chits = fight.best_circle(hx, hy, crowd, radius, rng, 0.8, ctx.focus)
				if cx and chits >= 6 then x, y, sc, hits = cx, cy, csc, chits end
			end
			if x and (hits >= sh_need or sc >= 2.2 + (sh_need - 2) * 0.8) then
				local overlap = false
				for _, z in ipairs(zones) do
					if dist(x, y, z.x, z.y) < math.max(radius, z.radius) then overlap = true; break end
				end
				if not overlap then
					local duration = special(sh, {"duration"})
					return hb.place("shrap", sh, x, y, ctx, duration > 0 and duration or 8, radius)
				end
			end
		end
	end
	local ta = hb.find_ab(hero, {"sniper_take_aim_dc", "sniper_take_aim"}, allow_fn)
	if ta and hb.ready_ok(hero, ta, ctx) and (not ctx.kiting or fight.cast_delay(ta, 0) <= 0.1) then
		local near = fight.nearest(hx, hy, units)
		if near then
			local nd = dist(hx, hy, near.x, near.y)
			if nd >= 420 and nd <= fighting_range(ctx) + 320 then
				return hb.cast_nt(ta, ctx)
			end
		end
	end
	local ass = hb.find_ab(hero, {"sniper_assassinate_dc", "sniper_assassinate"}, allow_fn)
	if ass and hb.ready_ok(hero, ass, ctx) and hb.can_channel(ctx, 420) then
		local rng = hb.ab_range(hero, ass, 2800)
		local u = fight.best_unit(hx, hy, units, rng, 0, ctx.focus, false)
		local reflect = false
		for _, m in ipairs(u and NPC.GetModifiers(u.npc) or {}) do
			if (Modifier.GetName(m) or ""):find("counterspell", 1, true) then reflect = true end
		end
		if u and not reflect and (u.big or u.hero or (hb.has_mod(hero, "modifier_item_dark_carnival_relic_training_scope") and #units >= 3)) then
			return hb.cast_tgt(ass, u.npc, ctx)
		end
	end
	return false
end
