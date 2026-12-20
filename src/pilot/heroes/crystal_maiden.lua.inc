function hb.cm(hero, ctx, allow_fn)
	local hx, hy = origin(hero)
	local units = ctx.units
	local t = GameRules.GetGameTime()
	local cane = hb.find_ab(hero, {"dark_carnival_chilling_cane"}, allow_fn)
	if cane and (Ability.GetLevel(cane) or 0) > 0 and not Ability.IsHidden(cane) and (t - hb.last_cane_t) >= 0.8 then
		local is_on = Ability.GetToggleState(cane)
		if not is_on and ctx.mana >= 0.30 then
			Ability.Toggle(cane, false, ctx.push == true, true, ctx.tag)
			hb.last_cane_t = t
		elseif is_on and ctx.mana < 0.14 then
			Ability.Toggle(cane, false, ctx.push == true, true, ctx.tag)
			hb.last_cane_t = t
		end
	end
	local ok_m, cp_m, in_m = hb.cm_mana(hero, ctx, allow_fn)
	if ok_m then return ok_m, cp_m, in_m end
	local fb = hb.find_ab(hero, {"crystal_maiden_frostbite_dc", "crystal_maiden_frostbite"}, allow_fn)
	if fb and hb.ready_ok(hero, fb, ctx) then
		local rng = hb.ab_range(hero, fb, 600)
		local igloo = hb.has_mod(hero, "modifier_item_dark_carnival_relic_miniature_igloo")
		if igloo and ctx.hp < 0.48 then
			return hb.cast_tgt(fb, hero, ctx)
		end
		local u = fight.kite_unit(ctx, fb, hx, hy, rng, 0)
		if u and (u.big or u.hero or ctx.mana >= 0.25) then
			return hb.cast_tgt(fb, u.npc, ctx)
		end
	end
	local nova = hb.find_ab(hero, {"crystal_maiden_crystal_nova"}, allow_fn)
	if nova and hb.ready_ok(hero, nova, ctx) and hb.has_mod(hero, "modifier_item_dark_carnival_relic_frosty_locket") then
		hb.observe_team(hero)
		local nr = hb.ab_range(hero, nova, 700)
		local la = hb.aid_target(hero, ctx, math.max(nr, 1050), 0.68)
		if la then
			local lx, ly = origin(la)
			local ld = dist(hx, hy, lx, ly)
			if ld > nr then lx, ly = hx + (lx - hx) * nr / ld, hy + (ly - hy) * nr / ld end
			return hb.cast_pos(nova, lx, ly, ctx)
		end
	end
	if nova and hb.ready_ok(hero, nova, ctx) then
		local rng = hb.ab_range(hero, nova, 700)
		local rad = hb.radius(nova, 425)
		local x, y, sc, hits = fight.best_circle(hx, hy, units, rad, rng, 0.3, ctx.focus)
		local f = ctx.focus
		local kill = x and f and not f.immune and dist(x, y, f.x + (f.vx or 0) * 0.3, f.y + (f.vy or 0) * 0.3) <= rad - 30
			and hb.magic_finish(hero, f, special(nova, {"nova_damage", "damage"}), 0.3)
		if x and hits >= 1 and (hits >= 2 or sc >= 2.2 or ctx.mana >= 0.35 or kill) then
			return hb.cast_pos(nova, x, y, ctx)
		end
	end
	local ff = hb.find_ab(hero, {"crystal_maiden_freezing_field_dc", "crystal_maiden_freezing_field"}, allow_fn)
	if ff and hb.ready_ok(hero, ff, ctx) and precious_ok(ctx) then
		local beh = hb.ab_beh(ff)
		local safe = ctx.hp >= 0.50 or NPC.HasState(hero, MAGIC_IMMUNE)
			or hb.has_mod(hero, "modifier_item_glimmer_cape_fade") or hb.has_mod(hero, "modifier_item_crimson_guard_extra")
		if safe and not ctx.kiting then
			if has(beh, B_POINT) then
				local rng = hb.ab_range(hero, ff, 900)
				local x, y, sc, hits = fight.best_circle(hx, hy, units, 650, rng, 0.2, ctx.focus)
				if x and (hits >= 4 or sc >= 3.5) then
					hb.arctic_ff_t = t
					return hb.cast_pos(ff, x, y, ctx)
				end
			else
				local n_ff, sc_ff = hb.enemies_in(units, hx, hy, 720)
				if n_ff >= 4 or sc_ff >= 3.5 then
					return hb.cast_nt(ff, ctx)
				end
			end
		end
	end
	return false
end
