fight.lc_managed_set = {
	item_phase_boots = true, item_satanic = true, item_blade_mail = true, item_ristuls_devotion = true,
	item_crimson_guard = true, item_pipe = true, item_black_king_bar = true, item_shivas_guard = true,
	item_watchers_gaze = true, item_manta = true, item_harpoon = true, item_mask_of_madness = true,
}
function fight.lc_item_managed(item, ctx)
	if not (ctx and ctx.tag == "dc_selfplay" and ctx.hero) or ctx.dodge_only then return false end
	local ok, nm = pcall(Ability.GetName, item)
	if not ok or not fight.lc_managed_set[nm] then return false end
	return (NPC.GetUnitName(ctx.hero) or ""):find("legion_commander", 1, true) ~= nil
end
function hb.legion_items(hero, ctx, allow_fn)
	if not ctx.allow_item or ctx.dodge_only or NPC.IsStunned(hero) or NPC.HasState(hero, MUTED) then return 0 end
	local hx, hy = origin(hero)
	local units = ctx.units
	local focus = ctx.focus or fight.nearest(hx, hy, units)
	local d_foc = focus and dist(hx, hy, focus.x, focus.y) or 9999
	local n350 = hb.enemies_in(units, hx, hy, 350)
	local n600 = hb.enemies_in(units, hx, hy, 600)
	if hb.enemies_in(units, hx, hy, 950) == 0 and d_foc > 1150 then return 0 end
	local hp = ctx.hp or 1
	local trapped = hb.h1_trapped(ctx, hx, hy)
	local fired = 0
	local function usable(iname)
		local it = NPC.GetItem(hero, iname, true)
		if not it or not ctx.allow_item(it) or not ready(hero, it) or fight.item_buff_active(hero, it)
			or (Ability.IsPassive and Ability.IsPassive(it)) then return nil end
		return it
	end
	local function fire_nt(iname)
		if fired >= 3 then return false end
		local it = usable(iname)
		if not it or Ability.CastNoTarget(it, false, ctx.push == true, true, ctx.tag) == false then return false end
		mark(it)
		fired = fired + 1
		return true
	end
	if hp <= 0.58 and fight.can_drain(hero, units) then fire_nt("item_satanic") end
	local immune = NPC.HasState(hero, MAGIC_IMMUNE)
	if not immune and ((trapped and hp < 0.72) or (hp < 0.44 and n600 >= 3) or (ctx.big and hp < 0.55 and d_foc <= 600)) then
		immune = fire_nt("item_black_king_bar")
	end
	local root = Enum.ModifierState.MODIFIER_STATE_ROOTED
	if not immune and ((root and NPC.HasState(hero, root)) or (trapped and hp < 0.55)) then fire_nt("item_manta") end
	if (d_foc >= 220 and d_foc <= 1150) or n350 >= 2 or ctx.kiting or hp < 0.78 then fire_nt("item_phase_boots") end
	if n350 >= 2 or trapped or (n350 >= 1 and (hp < 0.74 or ctx.big)) then fire_nt("item_blade_mail") end
	if n600 >= 2 or trapped or ctx.big or (n600 >= 1 and hp < 0.78) then
		fire_nt("item_ristuls_devotion")
		fire_nt("item_crimson_guard")
		fire_nt("item_pipe")
	end
	if n600 >= 2 or (ctx.big and d_foc <= 650) or trapped then
		fire_nt("item_shivas_guard")
		fire_nt("item_watchers_gaze")
	end
	if fired < 3 and focus and not ctx.kiting and not ctx.dodge_pending and not ctx.exit_rush and hp >= 0.40
		and d_foc >= 270 and d_foc <= 720 and fight.volley_target(focus) and hb.h1_safe(ctx, focus.x, focus.y) then
		local harp = usable("item_harpoon")
		if harp and d_foc <= hb.ab_range(hero, harp, 720) and fight.cast_route_ok(ctx.tag, harp, Entity.GetAbsOrigin(focus.npc)) then
			local ok, cp = hb.cast_tgt(harp, focus.npc, ctx)
			if ok then
				fired = fired + 1
				return fired, cp
			end
		end
	end
	if fired < 3 and not ctx.kiting and not trapped and not ctx.dodge_pending and not ctx.exit_rush and (n350 >= 1 or d_foc <= 320) and hp >= 0.48 then
		local pta = hb.find_ab(hero, {"legion_commander_press_the_attack_dc", "legion_commander_press_the_attack"}, allow_fn)
		local oo = hb.find_ab(hero, {"legion_commander_overwhelming_odds_dc", "legion_commander_overwhelming_odds"}, allow_fn)
		local ult = hb.find_ab(hero, {"legion_commander_gladiators_unite", "legion_commander_gladiators_unite_dc"}, allow_fn)
		if not ((pta and ready(hero, pta)) or (oo and ready(hero, oo)) or (ult and ready(hero, ult) and precious_ok(ctx))) then
			fire_nt("item_mask_of_madness")
		end
	end
	return fired
end
function hb.lc_control(unit)
	local m = Enum.ModifierState
	local function st(f) return f ~= nil and NPC.HasState(unit, f) end
	if NPC.IsStunned(unit) or st(m.MODIFIER_STATE_HEXED) or st(m.MODIFIER_STATE_FEARED) or st(m.MODIFIER_STATE_TAUNTED) then return 4 end
	if st(m.MODIFIER_STATE_SILENCED) or st(m.MODIFIER_STATE_ROOTED) then return 3 end
	if st(m.MODIFIER_STATE_DISARMED) then return 2 end
	return 0
end
function hb.lc_stage_boss(u)
	local name = u.name or (u.npc and NPC.GetUnitName(u.npc)) or ""
	return (u.npc ~= nil and NPC.IsBoss(u.npc)) or fight.is_dc_boss_name(name)
		or name:find("dark_carnival_boss", 1, true) ~= nil or name:find("puppet_king", 1, true) ~= nil
end
function hb.legion_rescue(hero, ctx, allow_fn)
	local pta = hb.find_ab(hero, {"legion_commander_press_the_attack_dc", "legion_commander_press_the_attack"}, allow_fn)
	if not pta or not ready(hero, pta) or fight.ward_lethal(pta, ctx) then return false end
	local hx, hy = origin(hero)
	local range = hb.ab_range(hero, pta, 700)
	local team = Entity.GetTeamNum(hero)
	local units = ctx.units or {}
	local pyre = fight.has_relic(hero, "pyrebrand") and not ctx.exit_rush and not ctx.dodge_pending
	local strong = special(pta, {"strong_dispel"}) > 0
	local best, score, urgent
	local function consider(mate)
		if not Entities.Contains(mate) or not Entity.IsAlive(mate) or Entity.IsDormant(mate) or Entity.GetTeamNum(mate) ~= team
			or NPC.IsIllusion(mate) or NPC.HasModifier(mate, "modifier_arc_warden_tempest_double")
			or NPC.HasModifier(mate, "modifier_arc_warden_tempest_double_dc") or NPC.HasState(mate, OUT_OF_GAME) then return end
		local x, y = origin(mate)
		if dist(hx, hy, x, y) > range then return end
		local hp = Entity.GetHealth(mate) / math.max(1, Entity.GetMaxHealth(mate))
		local cc = hb.lc_control(mate)
		if cc == 4 and not strong and (NPC.IsStunned(mate) or NPC.HasState(mate, HEXED)) then cc = hb.cc_rank(mate, false) end
		if cc == 0 and (hb.has_mod(mate, "modifier_legion_commander_press_the_attack")
			or hb.has_mod(mate, "modifier_legion_commander_press_the_attack_dc")) then return end
		local pressure = hb.enemies_in(units, x, y, 420)
		local burn = 0
		if pyre then
			local contact = hb.enemies_in(units, x, y, 600)
			if contact >= 2 or (contact == 1 and ctx.focus and (ctx.focus.big or hb.lc_stage_boss(ctx.focus))
				and dist(x, y, ctx.focus.x, ctx.focus.y) <= 600) then
				local regen = math.max(0, NPC.GetHealthRegen and NPC.GetHealthRegen(mate) or 0)
				burn = (regen + 0.01 * Entity.GetMaxHealth(mate)) * math.min(6, contact)
			end
		end
		if cc == 0 and hp > 0.65 and (burn == 0 or (ctx.mana or 1) < 0.28) then return end
		local rank = cc * 2 + (hp <= 0.25 and 3 or 0) + 1 - hp + math.min(pressure, 3) * 0.04
		if hp > 0.65 and cc == 0 then rank = 0.28 * burn / (burn + 80) end
		if not best or rank > score then best, score, urgent = mate, rank, cc > 0 or hp <= 0.25 end
	end
	consider(hero)
	for _, mate in ipairs(fight.heroes()) do
		if mate ~= hero then consider(mate) end
	end
	if not best or (not urgent and ctx.max_cast_point and fight.cast_delay(pta, 0) > ctx.max_cast_point) then return false end
	local beh = hb.ab_beh(pta)
	if has(beh, B_POINT) and not has(beh, B_UNIT) then
		local x, y = origin(best)
		return hb.cast_pos(pta, x, y, ctx)
	end
	return hb.cast_tgt(pta, best, ctx)
end
function hb.lc_cluster(hero, units, radius, reach, delay)
	local hx, hy = origin(hero)
	local group = {}
	for _, u in ipairs(units) do
		if u.visible ~= false and not u.decoy and not u.attack_only and not u.prio_destroy and u.npc and Entity.IsAlive(u.npc) and (u.hp or 1) > 0 then
			group[#group + 1] = {x = u.x + (u.vx or 0) * delay, y = u.y + (u.vy or 0) * delay, vx = 0, vy = 0, hull = 0, src = u,
				weight = (u.name or ""):find("captain", 1, true) and 2 or 1}
		end
	end
	if #group == 0 then return nil end
	local x, y, _, hits = fight.best_circle(hx, hy, group, radius, reach, 0, nil, true)
	if not x or hits == 0 then return nil end
	local sx, sy, n, boss = 0, 0, 0, false
	for _, p in ipairs(group) do
		if dist(x, y, p.x, p.y) <= radius then
			sx, sy, n = sx + p.x, sy + p.y, n + 1
			if hits == 1 then boss = hb.lc_stage_boss(p.src) end
		end
	end
	if n == 0 then return x, y, hits, boss end
	local mx, my = sx / n, sy / n
	local scale = math.min(1, reach / math.max(1, dist(hx, hy, mx, my)))
	mx, my = hx + (mx - hx) * scale, hy + (my - hy) * scale
	for _, p in ipairs(group) do
		if dist(x, y, p.x, p.y) <= radius and dist(mx, my, p.x, p.y) > radius then return x, y, hits, boss end
	end
	return mx, my, hits, boss
end
function hb.legion(hero, ctx, allow_fn)
	local units = ctx.units
	local saved, scp, sinst = hb.legion_rescue(hero, ctx, allow_fn)
	if saved then return true, scp, sinst end
	if #units == 0 or ctx.dodge_only then return false end
	local hx, hy = origin(hero)
	local t = GameRules.GetGameTime()
	local arena = fight.lc_arena
	local active = arena ~= nil and arena.owner == hero and t >= arena.started and t < arena.until_t
	local ult = hb.find_ab(hero, {"legion_commander_gladiators_unite", "legion_commander_gladiators_unite_dc"}, allow_fn)
	if #units >= 4 and ult and not active and not ctx.exit_rush and not ctx.dodge_pending and not ctx.kiting
		and (not ctx.wave_left or ctx.wave_left > 1.5) and ready(hero, ult) and not fight.ward_lethal(ult, ctx) then
		local delay = fight.cast_delay(ult, 0.3)
		if not ctx.max_cast_point or delay <= ctx.max_cast_point then
			local r = special(ult, {"radius", "arena_radius"})
			if r < 280 or r > 900 then r = 625 end
			local reach = math.max(0, math.min(hb.ab_range(hero, ult, 500) - 8, r - 125))
			local x, y, count = hb.lc_cluster(hero, units, r - 42, reach, delay)
			if x and count >= 4 and hb.future_hits(units, x, y, r, delay + 0.45) >= 3 then
				local duration = special(ult, {"duration"})
				if duration < 3 or duration > 25 then duration = 12 end
				local ok, cp, inst = hb.cast_pos(ult, x, y, ctx)
				if ok then
					fight.lc_arena = {owner = hero, x = x, y = y, r = r, radius = r, until_t = t + delay + duration, ability = ult, started = t}
					return true, cp, inst
				end
			end
		end
	end
	local oo = hb.find_ab(hero, {"legion_commander_overwhelming_odds_dc", "legion_commander_overwhelming_odds"}, allow_fn)
	if oo and ready(hero, oo) and not fight.ward_lethal(oo, ctx) then
		local delay = fight.cast_delay(oo, 0)
		if not ctx.max_cast_point or delay <= ctx.max_cast_point then
			local beh = hb.ab_beh(oo)
			local point = has(beh, B_POINT) and not has(beh, B_NO_TARGET)
			local rad = special(oo, {"radius", "aoe_radius"})
			if rad < 280 or rad > 1000 then rad = 550 end
			local x, y, count, boss = hb.lc_cluster(hero, units, rad, point and hb.ab_range(hero, oo, 900) or 0, delay)
			if x and (count >= 2 or boss) then
				if point then return hb.cast_pos(oo, x, y, ctx) end
				return hb.cast_nt(oo, ctx)
			end
		end
	end
	local duel = hb.find_ab(hero, {"legion_commander_duel_dc", "legion_commander_duel"}, allow_fn)
	if duel and hb.ready_ok(hero, duel, ctx) and not ctx.kiting and ctx.hp >= 0.45 and precious_ok(ctx) then
		local rng_d = hb.ab_range(hero, duel, 200) + 120
		local tgt = ctx.focus
		if not (tgt and dist(hx, hy, tgt.x, tgt.y) <= rng_d and (tgt.big or tgt.hero or (tgt.weight or 1) >= 2)) then
			tgt = nil
			for i = 1, #units do
				local u = units[i]
				if (u.big or u.hero) and dist(hx, hy, u.x, u.y) <= rng_d then tgt = u break end
			end
		end
		if tgt then
			local ok, cp, inst = hb.cast_tgt(duel, tgt.npc, ctx)
			if ok then
				local duration = special(duel, {"duration"})
				fight.lc_duel = {owner = hero, npc = tgt.npc, at = t, until_t = t + (duration > 0 and math.min(duration, 10) or 5.5)}
			end
			return ok, cp, inst
		end
	end
	return false
end
fight.legion_items, fight.legion_rescue = hb.legion_items, hb.legion_rescue
