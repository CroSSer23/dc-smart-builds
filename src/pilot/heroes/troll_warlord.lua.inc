function hb.troll_warlord(hero, ctx, allow_fn)
	local hx, hy = origin(hero)
	local units = ctx.units
	local t = GameRules.GetGameTime()
	local bt = hb.find_ab(hero, {"troll_warlord_battle_trance", "troll_warlord_battle_trance_dc"}, allow_fn)
	if bt and hb.ready_ok(hero, bt, ctx) then
		local n_close = hb.enemies_in(units, hx, hy, 550)
		if (ctx.hp < 0.38 and n_close >= 1) or (precious_ok(ctx) and ctx.big and n_close >= 1 and ctx.hp < 0.72)
			or (not hb.has_mod(hero, "modifier_troll_warlord_battle_trance") and not hb.protected(hero) and hb.lethal(hero, ctx)) then
			return hb.cast_nt(bt, ctx)
		end
	end
	local wam = hb.find_ab(hero, {"troll_warlord_whirling_axes_melee"}, allow_fn)
	if wam and hb.ready_ok(hero, wam, ctx) then
		if fight.contact_targets(wam, units, hx, hy, 450) >= 1 then
			return hb.cast_nt(wam, ctx)
		end
	end
	local war = hb.find_ab(hero, {"troll_warlord_whirling_axes_ranged"}, allow_fn)
	if war and hb.ready_ok(hero, war, ctx) then
		local rng = hb.ab_range(hero, war, 950)
		local x, y, sc, hits = fight.best_line(hx, hy, units, 240, rng, 1500, 0.2, ctx.focus)
		if x and hits > 0 and (hits >= 2 or sc >= 2.0 or ctx.mana >= 0.25) then
			return hb.cast_pos(war, x, y, ctx)
		end
	end
	local rage = hb.find_ab(hero, {"troll_warlord_switch_stance", "troll_warlord_berserkers_rage"}, allow_fn)
	if rage and hb.ready_ok(hero, rage, ctx) and (t - (hb.stance_t or -99)) >= 1.2 then
		local is_melee = Ability.GetToggleState(rage) or (NPC.GetAttackRange(hero) or 150) < 260
		local near = fight.nearest(hx, hy, units)
		local nd = near and dist(hx, hy, near.x, near.y) or 9999
		local want_melee = (not ctx.kiting) and nd <= 270 and ctx.hp >= 0.40
		local want_ranged = ctx.kiting or nd > 380 or ctx.hp < 0.34
		if (want_melee and not is_melee) or (want_ranged and is_melee) then
			hb.stance_t = t
			if has(hb.ab_beh(rage), B_TOGGLE) then
				Ability.Toggle(rage, false, ctx.push == true, true, ctx.tag)
				mark(rage)
				return true, 0, true
			else
				return hb.cast_nt(rage, ctx)
			end
		end
	end
	return false
end
