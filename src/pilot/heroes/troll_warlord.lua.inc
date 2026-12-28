function fight.troll_trance(hero)
	return NPC.HasModifier(hero, "modifier_troll_warlord_battle_trance")
		or NPC.HasModifier(hero, "modifier_troll_warlord_battle_trance_dc")
		or NPC.HasModifier(hero, "modifier_troll_warlord_battle_trance_buff")
end
function fight.troll_focus(hero, units, current, final)
	local sticky, boss
	for _, u in ipairs(units) do
		if u.prio_destroy and u.visible ~= false and (u.hp or 0) > 0 then return end
		if final and (u.name == "npc_dota_boss_cogliacci" or u.name == "npc_dota_practice_cogliacci")
			and fight.boss_available(u) and fight.volley_target(u, true) then
			boss = u
		elseif current and u.npc == current and fight.can_strike(hero, u, 0.12) then sticky = u end
	end
	if boss then return boss end
	if not final then return sticky end
end
function fight.troll_cast(bt, hero, ctx)
	local flags = hb.ab_beh(bt)
	if has(flags, B_UNIT) and not has(flags, B_NO_TARGET) then return hb.cast_tgt(bt, hero, ctx) end
	return hb.cast_nt(bt, ctx)
end
function fight.troll_commit(hero, ctx, allow)
	if ctx.ward_response or ctx.exit_rush or ctx.dodge_pending or ctx.dodge_only or ctx.free_window or ctx.spotlight or rd.shared.dc_spotlight_active
		or fight.troll_trance(hero) or (ctx.focus and ctx.focus.prio_destroy) then return false end
	local bt = hb.find_ab(hero, {"troll_warlord_battle_trance_dc", "troll_warlord_battle_trance"}, allow)
	if not bt or not hb.ready_ok(hero, bt, ctx) then return false end
	local hx, hy = origin(hero)
	local df = ctx.danger_fn or rd.shared.danger_at
	if df and (df(hx, hy) or 0) > 0.25 then return false end
	local delay = math.max(0, fight.cast_delay(bt, 0)) + 0.16
	local hits, heavy, near, major = 0, 0, 0, false
	local damage = math.max(1, attack_damage(hero))
	for _, u in ipairs(ctx.units) do
		if u.visible ~= false and not u.decoy and (u.hp or 0) > 0 and dist(hx, hy, u.x, u.y) <= 550 then
			near = near + 1
			if fight.can_strike(hero, u, delay) then
				hits = hits + 1
				if u.hp > damage * 1.35 then heavy = heavy + 1 end
				if fight.elite(u) and u.hp > damage * 3 then major = true end
			end
		end
	end
	if hits == 0 then return false end
	local boss = ctx.boss_u
	if ctx.boss_fight and (not fight.boss_available(boss) or not fight.can_strike(hero, boss, delay)
		or (boss.hp or 0) <= damage * 2) then return false end
	local save = ctx.hp <= 0.40 and (heavy > 0 or hits >= 2)
	local tank = ctx.hp <= 0.72 and (ctx.trapped or near >= 4) and hits >= 2 and heavy >= 1
	local push = not ctx.kiting and hits >= 3 and heavy >= 2 and (near >= 5 or fight.has_relic(hero, "hypnotic_salts"))
	local burn = major and (ctx.boss_fight or (not ctx.kiting and (ctx.hp <= 0.72 or near >= 3)))
	if not (save or tank or push or burn) then return false end
	return fight.troll_cast(bt, hero, ctx)
end
function hb.troll_warlord(hero, ctx, allow_fn)
	local hx, hy = origin(hero)
	local units = ctx.units
	local t = GameRules.GetGameTime()
	local active = fight.troll_trance(hero)
	if not active and not hb.protected(hero) and hb.lethal(hero, ctx) then
		local bt = hb.find_ab(hero, {"troll_warlord_battle_trance_dc", "troll_warlord_battle_trance"}, allow_fn)
		if bt and hb.ready_ok(hero, bt, ctx) then return fight.troll_cast(bt, hero, ctx) end
	end
	if not active then
		local fired, cp, inst = fight.troll_commit(hero, ctx, allow_fn)
		if fired then return true, cp, inst end
	end
	local focus = ctx.boss_u or ctx.focus
	local contact = focus and fight.can_strike(hero, focus, 0.12)
	if active and (contact or fight.can_drain(hero, units)) then return false end
	if ctx.boss_fight and ctx.boss_u then
		if contact or not fight.boss_available(ctx.boss_u) then return false end
		units = {ctx.boss_u}
	end
	local kit = ctx.mana >= 0.35 and not ctx.dodge_pending and fight.has_relic(hero, "berserkers_kit")
	local keep_hitting = contact and not ctx.kiting and not kit and hb.enemies_in(units, hx, hy, 480) < 2
	local spare = math.huge
	if not active and (ctx.hp <= 0.62 or ctx.trapped) then
		local bt = hb.find_ab(hero, {"troll_warlord_battle_trance_dc", "troll_warlord_battle_trance"}, allow_fn)
		if bt and ready(hero, bt, ctx) then spare = fight.order_mana(hero, ctx) - (Ability.GetManaCost(bt) or 0) end
	end
	local wam = hb.find_ab(hero, {"troll_warlord_whirling_axes_melee_dc", "troll_warlord_whirling_axes_melee"}, allow_fn)
	if wam and (Ability.GetManaCost(wam) or 0) > spare then hb.reject(wam, ctx, "trance mana") end
	if not keep_hitting and wam and hb.ready_ok(hero, wam, ctx) and (Ability.GetManaCost(wam) or 0) <= spare then
		if fight.contact_targets(wam, units, hx, hy, 450) >= 1 then
			return hb.cast_nt(wam, ctx)
		end
	end
	local war = hb.find_ab(hero, {"troll_warlord_whirling_axes_ranged_dc", "troll_warlord_whirling_axes_ranged"}, allow_fn)
	if war and (Ability.GetManaCost(war) or 0) > spare then hb.reject(war, ctx, "trance mana") end
	if not keep_hitting and war and hb.ready_ok(hero, war, ctx) and (Ability.GetManaCost(war) or 0) <= spare then
		local rng = hb.ab_range(hero, war, 950)
		local x, y, sc, hits = fight.best_line(hx, hy, units, 240, rng, 1500, 0.2, ctx.focus)
		if x and hits > 0 and (hits >= 2 or sc >= 2.0 or (not contact and ctx.mana >= 0.25 and focus and (focus.hp or 0) > attack_damage(hero))) then
			return hb.cast_pos(war, x, y, ctx)
		end
	end
	local rage = hb.find_ab(hero, {"troll_warlord_switch_stance", "troll_warlord_berserkers_rage"}, allow_fn)
	if rage and not (has(hb.ab_beh(rage), B_TOGGLE) or has(hb.ab_beh(rage), B_NO_TARGET)) then return false end
	if rage and hb.ready_ok(hero, rage, ctx) and (t - (hb.stance_t or -99)) >= 1.2 then
		local is_melee = Ability.GetToggleState(rage) or (NPC.GetAttackRange(hero) or 150) < 260
		local near = focus or fight.nearest(hx, hy, units)
		local nd = near and dist(hx, hy, near.x, near.y) or 9999
		local hold_d = near and dist(hx, hy, near.x + (near.vx or 0) * 0.3, near.y + (near.vy or 0) * 0.3) or nd
		local want_melee = not ctx.kiting and nd <= 195 and hold_d <= 205 and ctx.hp >= 0.40
		local want_ranged = ctx.kiting or (nd > 280 and hold_d > 260) or ctx.hp < 0.34
		local trick = fight.has_relic(hero, "trick_hatchets")
		local ht = hb.troll_hatchet_t or -99
		local weave_trick = trick and not ctx.boss_fight and not ctx.kiting and ctx.hp >= 0.44 and nd <= 520
			and (is_melee or want_melee) and (t < ht or t - ht >= 3.3)
		if (want_melee and not is_melee) or (want_ranged and is_melee) or weave_trick then
			local ok, cp, inst
			if has(hb.ab_beh(rage), B_TOGGLE) then
				if Ability.Toggle(rage, false, ctx.push == true, true, ctx.tag) == false then return false end
				mark(rage)
				ok, cp, inst = true, 0, true
			else
				ok, cp, inst = hb.cast_nt(rage, ctx)
			end
			if ok then
				hb.stance_t = t
				if trick then hb.troll_hatchet_t = t end
			end
			return ok, cp, inst
		end
	end
	return false
end
