function hb.dazzle(hero, ctx, allow_fn)
	local hx, hy = origin(hero)
	local units = ctx.units
	local sg = hb.find_ab(hero, {"dazzle_shallow_grave_dc", "dazzle_shallow_grave"}, allow_fn)
	if sg and hb.ready_ok(hero, sg, ctx) then
		local rng = hb.ab_range(hero, sg, 900)
		local doomed = hb.lethal_ally(hero, rng, ctx, true) or hb.urgent_lethal(hero, ctx, rng, hb.rlc(hero, "gravediggers_cloak"), sg)
		if doomed then return hb.cast_tgt(sg, doomed, ctx) end
		local ally = hb.best_ally(hero, rng, "hurt", units, 0.34)
		local ahp = ally and (Entity.GetHealth(ally) / math.max(1, Entity.GetMaxHealth(ally))) or 1
		if ally and ahp < 0.34 and not hb.protected(ally) then
			return hb.cast_tgt(sg, ally, ctx)
		elseif ctx.hp < 0.32 and not hb.protected(hero) and hb.enemies_in(units, hx, hy, 900) >= 1 then
			return hb.cast_tgt(sg, hero, ctx)
		end
	end
	local orchid = hb.rlc(hero, "hexbloom_orchid")
	local sw = hb.find_ab(hero, {"dazzle_shadow_wave_dc", "dazzle_shadow_wave"}, allow_fn)
	local swr, srad, sbounce, target, rows = 0, 185, 475, nil, {}
	if sw and hb.ready_ok(hero, sw, ctx) then
		swr = hb.ab_range(hero, sw, 800)
		srad = hb.kvr(sw, 185, {"damage_radius"})
		sbounce = hb.kvr(sw, 475, {"bounce_radius"})
		local amount = special(sw, {"damage"})
		if amount <= 0 then amount = 100 end
		local charm = hb.rlc(hero, "dezun_charm")
		rows = hb.trows(hero, ctx)
		local rank
		for _, a in ipairs(rows) do
			if a.d <= swr + 40 then
				local urgent = a.hp < 0.49 or hb.protected(a.unit) or (a.hp < 0.70 and a.drop > 0.075)
				local hurt = a.missing >= amount * 0.78 and a.hp < 0.87
				local shield = charm and a.near > 0 and (a.drop > 0 or a.near >= 2)
				if shield or ((urgent or hurt) and fight.can_heal(a.unit)) then
					local sc = 1 - a.hp + math.min(0.20, a.drop) + (urgent and 2 or 0) + (shield and 0.25 or 0)
						+ math.min(3, a.near) * 0.03 + (a.unit ~= hero and 0.15 or 0)
					for _, b in ipairs(rows) do
						if a ~= b and b.missing >= amount * 0.6 and fight.can_heal(b.unit) and dist(a.x, a.y, b.x, b.y) <= sbounce then sc = sc + 0.12 end
					end
					if not rank or sc > rank then target, rank = a, sc end
				end
			end
		end
		if target and rank >= 2 then return hb.cast_tgt(sw, target.unit, ctx) end
	else
		sw = nil
	end
	local pt = hb.find_ab(hero, {"dazzle_poison_touch", "dazzle_poison_touch_dc"}, allow_fn)
	if pt and hb.ready_ok(hero, pt, ctx) and not (target and target.hp < 0.65) then
		local u = fight.kite_unit(ctx, pt, hx, hy, hb.ab_range(hero, pt, 700), orchid and 400 or 280)
		if u then return hb.cast_tgt(pt, u.npc, ctx) end
	end
	if sw then
		local first, rank
		if NPC.HasScepter(hero) then
			for _, u in ipairs(units) do
				if u.npc and not u.immune and not u.attack_only and u.visible ~= false and dist(hx, hy, u.x, u.y) <= swr
					and (not target or target.unit == hero or dist(target.x, target.y, u.x, u.y) <= srad - 20) then
					local n = hb.fhits(units, u.x, u.y, sbounce, 0.3)
					local poison = orchid and (hb.has_mod(u.npc, "modifier_dazzle_poison_touch") or hb.has_mod(u.npc, "modifier_dazzle_poison_touch_debuff"))
					local sc = math.min(n, 6) + (hb.eliteu(u) and 3 or 0) + (poison and 2 or 0)
					if (sc >= 2 or target) and (not rank or sc > rank) then first, rank = u.npc, sc end
				end
			end
		end
		if first or target then return hb.cast_tgt(sw, first or target.unit, ctx) end
		for _, a in ipairs(rows) do
			if a.d <= swr then
				local n, sc = hb.fhits(units, a.x, a.y, srad, 0.3)
				if (n >= 2 or sc >= 2.2) and (not rank or sc > rank) then first, rank = a.unit, sc end
			end
		end
		if first then return hb.cast_tgt(sw, first, ctx) end
	end
	local np = hb.find_ab(hero, {"dazzle_nothl_projection_dc"}, allow_fn)
	if np and hb.ready_ok(hero, np, ctx) and hb.chanok(ctx, 260) and hb.can_channel(ctx)
		and (precious_ok(ctx) or (hb.rlc(hero, "nothl_sigil") and (#units >= 2 or ctx.big))) then
		local u = fight.best_unit(hx, hy, units, 1050, 320, ctx.focus, true)
		if u then
			local d = math.max(1, dist(hx, hy, u.x, u.y))
			local r = math.min(hb.ab_range(hero, np, 450) - 15, math.max(90, d - 340)) / d
			return hb.cast_pos(np, hx + (u.x - hx) * r, hy + (u.y - hy) * r, ctx)
		end
	end
	return false
end
