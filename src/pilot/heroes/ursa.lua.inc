function hb.ursa(hero, ctx, allow_fn)
	local hx, hy = origin(hero)
	local units = ctx.units
	local enr = hb.find_ab(hero, {"ursa_enrage", "ursa_enrage_dc"}, allow_fn)
	if enr and hb.ready_ok(hero, enr, ctx) then
		local paws = hb.has_mod(hero, "modifier_item_dark_carnival_relic_rampage_paws")
		local n_close, el_close = hb.contact(ctx, 390, 0.1)
		if (ctx.hp < 0.54 and n_close >= 1) or (paws and (n_close >= 3 or el_close)) or (ctx.big and n_close >= 2) then
			return hb.cast_nt(enr, ctx)
		end
	end
	local fs = hb.find_ab(hero, {"ursa_fury_swipes_dc", "ursa_fury_swipes"}, allow_fn)
	if fs and hb.ready_ok(hero, fs, ctx) and has(hb.ab_beh(fs), B_NO_TARGET) and not has(hb.ab_beh(fs), B_PASSIVE) then
		local n_fs = hb.contact(ctx, 820, 0)
		if (n_fs >= 2 or (ctx.big and n_fs >= 1)) and (NPC.GetMana(hero) or 0) >= 50 then
			return hb.cast_nt(fs, ctx)
		end
	end
	local op = hb.find_ab(hero, {"ursa_overpower"}, allow_fn)
	if op and hb.ready_ok(hero, op, ctx) and not hb.has_mod(hero, "modifier_ursa_overpower") then
		if hb.contact(ctx, 420, 0.35) >= 1 or hb.enemies_in(units, hx, hy, 420) >= 1 then
			return hb.cast_nt(op, ctx)
		end
	end
	local es = hb.find_ab(hero, {"ursa_earthshock"}, allow_fn)
	if es and hb.ready_ok(hero, es, ctx) then
		local fx, fy = hb.hero_forward(hero)
		if fx then
			local radius = special(es, {"shock_radius", "radius"})
			if radius < 100 then radius = 385 end
			local hop = special(es, {"hop_distance"})
			if hop <= 0 then hop = 250 end
			local lx, ly = hx + fx * hop, hy + fy * hop
			local n_l, sc_l = hb.enemies_in(units, lx, ly, radius - 16)
			if (n_l >= 2 or sc_l >= 2.0 or (n_l >= 1 and ctx.focus and dist(lx, ly, ctx.focus.x, ctx.focus.y) <= radius - 16)) and not hb.unsafe(ctx, lx, ly) then
				return hb.cast_nt(es, ctx)
			end
		elseif hb.enemies_in(units, hx, hy, 385) >= 1 then
			return hb.cast_nt(es, ctx)
		end
	end
	return false
end
