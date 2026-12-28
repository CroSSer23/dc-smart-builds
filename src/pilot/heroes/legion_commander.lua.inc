fight.lc_managed_set = {
	item_berserkers_sabatons = true, item_armlet = true, item_phase_boots = true, item_satanic = true, item_blade_mail = true, item_ristuls_devotion = true,
	item_crimson_guard = true, item_pipe = true, item_black_king_bar = true, item_shivas_guard = true,
	item_watchers_gaze = true, item_manta = true, item_harpoon = true, item_mask_of_madness = true,
}
function fight.lc_item_managed(item, ctx)
	if not (ctx and ctx.tag == "dc_selfplay" and ctx.hero) or ctx.dodge_only then return false end
	local ok, nm = pcall(Ability.GetName, item)
	if not ok or not fight.lc_managed_set[nm] then return false end
	return (NPC.GetUnitName(ctx.hero) or ""):find("legion_commander", 1, true) ~= nil
end
hb.LC_PRESS = {"legion_commander_press_the_attack_dc", "legion_commander_press_the_attack"}
hb.LC_ODDS = {"legion_commander_overwhelming_odds_dc", "legion_commander_overwhelming_odds"}
hb.LC_ARENA = {"legion_commander_gladiators_unite", "legion_commander_gladiators_unite_dc"}
function hb.legion_items(hero, ctx, allow_fn)
	if ctx.items_enabled == false or not ctx.allow_item or not ctx.units or #ctx.units == 0 or ctx.dodge_only or NPC.IsStunned(hero) or NPC.HasState(hero, MUTED) then return 0 end
	fight.i3_ctx(ctx)
	local hx, hy = origin(hero)
	local units = ctx.units
	local focus = ctx.focus or fight.nearest(hx, hy, units)
	local d_foc = focus and dist(hx, hy, focus.x, focus.y) or 9999
	local n350 = hb.enemies_in(units, hx, hy, 350)
	local n600 = hb.enemies_in(units, hx, hy, 600)
	if hb.enemies_in(units, hx, hy, 950) == 0 and d_foc > 1150 then return 0 end
	local hp = ctx.hp or 1
	local fired, first_nm = 0, nil
	local mana = fight.order_mana(hero, ctx)
	local function usable(iname, panic)
		local it = NPC.GetItem(hero, iname, true)
		if not it then return nil end
		if panic then
			local spec = fight.item_spec(it)
			if not (spec and spec.dodge) or (fight.brain_item_enabled and not fight.brain_item_enabled(iname)) then return nil end
		elseif not ctx.allow_item(it) then return nil end
		if not ready(hero, it, ctx) or fight.item_buff_active(hero, it) or (Ability.IsPassive and Ability.IsPassive(it)) then return nil end

		return it
	end
	local function fire_nt(iname, panic)
		if fired >= 3 then return false end
		local it = usable(iname, panic)
		if not it or Ability.CastNoTarget(it, false, ctx.push == true, true, ctx.tag) == false then return false end
		mark(it)
		mana = fight.burst_spent(hero, ctx, it, mana)
		fired = fired + 1
		first_nm = first_nm or iname
		return true
	end
	local function fire_toggle_on(iname)
		if fired >= 3 then return false end
		if fight.ext_armlet_active and fight.ext_armlet_active(iname) then return false end
		local it = usable(iname)
		if not it or (Ability.GetToggleState and Ability.GetToggleState(it)) then return false end
		if Ability.Toggle(it, false, ctx.push == true, true, ctx.tag) == false then return false end
		mark(it)
		mana = fight.burst_spent(hero, ctx, it, mana)
		fired = fired + 1
		first_nm = first_nm or iname
		return true
	end
	if hp <= 0.58 and fight.can_drain(hero, units) then fire_nt("item_satanic") end
	local immune = NPC.HasState(hero, MAGIC_IMMUNE)
	if not immune and ((ctx.trapped and hp < 0.72) or (hp < 0.44 and n600 >= 3) or (ctx.big and hp < 0.55 and d_foc <= 600)) then
		immune = fire_nt("item_black_king_bar", true)
	end
	local root = Enum.ModifierState.MODIFIER_STATE_ROOTED
	if not immune and ((root and NPC.HasState(hero, root)) or (ctx.trapped and hp < 0.55)) then fire_nt("item_manta", true) end
	if hp >= 0.24 and (n600 >= 1 or d_foc <= 750) then
		fire_toggle_on("item_berserkers_sabatons")
		fire_toggle_on("item_armlet")
	end
	if (d_foc >= 220 and d_foc <= 1150) or n350 >= 2 or ctx.kiting or hp < 0.78 then fire_nt("item_phase_boots") end
	if n350 >= 2 or ctx.trapped or (n350 >= 1 and (hp < 0.74 or ctx.big)) then fire_nt("item_blade_mail") end
	if n600 >= 2 or ctx.trapped or ctx.big or (n600 >= 1 and hp < 0.78) then
		fire_nt("item_ristuls_devotion")
		fire_nt("item_crimson_guard")
		fire_nt("item_pipe")
	end
	if n600 >= 2 or (ctx.big and d_foc <= 650) or ctx.trapped then
		fire_nt("item_shivas_guard")
		fire_nt("item_watchers_gaze")
	end
	if fired < 3 and focus and not ctx.kiting and not ctx.dodge_pending and not ctx.exit_rush and not ctx.spotlight
		and hp >= 0.40 and fight.volley_target(focus) and fight.safe_dash(ctx, focus.x, focus.y)
		and d_foc >= 270 and d_foc <= 720 then
		local harp = usable("item_harpoon")
		if harp and d_foc <= hb.ab_range(hero, harp, 720) and fight.cast_route_ok(ctx.tag, harp, Entity.GetAbsOrigin(focus.npc))
			and fight.target_order(ctx, harp, focus.npc) ~= false then
			mark(harp)
			mana = fight.burst_spent(hero, ctx, harp, mana)
			fired = fired + 1

			first_nm = first_nm or "item_harpoon"
		end
	end
	if fired < 3 and not ctx.dodge_pending and not ctx.exit_rush and not ctx.trapped and not ctx.spotlight
		and (n350 >= 1 or d_foc <= 320) and hp >= 0.48 and not ctx.kiting and NPC.GetItem(hero, "item_mask_of_madness", true) then
		local pta = hb.find_ab(hero, hb.LC_PRESS, allow_fn)
		local oo = hb.find_ab(hero, hb.LC_ODDS, allow_fn)
		local ult = hb.find_ab(hero, hb.LC_ARENA, allow_fn)
		if not ((pta and ready(hero, pta)) or (oo and ready(hero, oo)) or (ult and ready(hero, ult) and precious_ok(ctx))) then
			fire_nt("item_mask_of_madness")
		end
	end
	return fired, first_nm
end
function hb.lc_control(unit, strong)
	local m = Enum.ModifierState
	local function st(f) return f ~= nil and NPC.HasState(unit, f) end
	if strong and (NPC.IsStunned(unit) or st(m.MODIFIER_STATE_HEXED) or st(m.MODIFIER_STATE_TAUNTED)) then return 4 end
	if st(m.MODIFIER_STATE_FEARED) then return 4 end
	if st(m.MODIFIER_STATE_SILENCED) or st(m.MODIFIER_STATE_ROOTED) then return 3 end
	if st(m.MODIFIER_STATE_DISARMED) then return 2 end
	return 0
end
function fight.press_target(pta, unit)
	local strong = Ability.GetName(pta) == hb.LC_PRESS[2] or special(pta, {"strong_dispel"}) > 0
	local cc = hb.lc_control(unit, strong)
	if cc > 0 then return cc end
	if hb.has_mod(unit, "modifier_legion_commander_press_the_attack")
		or hb.has_mod(unit, "modifier_legion_commander_press_the_attack_dc") then return nil end
	return 0
end
function hb.lc_stage_boss(u)
	local name = u.name or (u.npc and NPC.GetUnitName(u.npc)) or ""
	return (u.npc ~= nil and NPC.IsBoss(u.npc)) or fight.is_dc_boss_name(name)
		or name:find("dark_carnival_boss", 1, true) ~= nil or name:find("puppet_king", 1, true) ~= nil
end
function hb.lc_eligible(u)
	return u.visible ~= false and not u.decoy and not u.attack_only and not u.prio_destroy
		and u.npc and Entity.IsEntity(u.npc) and Entity.IsAlive(u.npc) and not Entity.IsDormant(u.npc) and (u.hp or 1) > 0
end
function hb.legion_rescue(hero, ctx, allow_fn, frontline, barrier_cost)
	local drops = {}
	for _, a in ipairs(ctx.units and hb.support_rows(hero, ctx) or {}) do drops[a.unit] = a.drop end
	local pta = hb.find_ab(hero, hb.LC_PRESS, allow_fn)
	local mcp = ctx.max_cast_point
	ctx.max_cast_point = nil
	local ok_ready = hb.ready_ok(hero, pta, ctx)
	ctx.max_cast_point = mcp
	if not ok_ready then return false end
	local hx, hy = origin(hero)
	local range = hb.ab_range(hero, pta, 700)
	local team = Entity.GetTeamNum(hero)
	local units = ctx.units
	local pyre = fight.has_relic(hero, "pyrebrand") and not ctx.exit_rush and not ctx.dodge_pending
	local best, score, urgent, struck
	local function consider(mate)
		if not Entities.Contains(mate) or not Entity.IsAlive(mate) or Entity.IsDormant(mate) or Entity.GetTeamNum(mate) ~= team
			or NPC.IsIllusion(mate) or fight.is_double(mate) or NPC.HasState(mate, OUT_OF_GAME) then return end
		local x, y = origin(mate)
		if dist(hx, hy, x, y) > range then return end
		local hp = Entity.GetHealth(mate) / math.max(1, Entity.GetMaxHealth(mate))
		local cc = fight.press_target(pta, mate)
		if not cc then return end
		local pressure = units and hb.enemies_in(units, x, y, 420) or 0
		local burn = 0
		if pyre and units then
			local contact = hb.enemies_in(units, x, y, 600)
			if contact >= 2 or (contact == 1 and ctx.focus and (ctx.focus.big or hb.lc_stage_boss(ctx.focus))
				and dist(x, y, ctx.focus.x, ctx.focus.y) <= 600) then
				local regen = math.max(0, NPC.GetHealthRegen and NPC.GetHealthRegen(mate) or 0)
				burn = (regen + 0.01 * Entity.GetMaxHealth(mate)) * math.min(6, contact)
			end
		end
		local early = frontline and mate == hero and hp > 0.65 and hp <= 0.82 and fight.can_heal(hero)
		local drop = drops[mate] or 0
		local hit = mate ~= hero and drop >= 0.04 and hp <= 0.86 and (ctx.mana or 1) >= 0.28 and fight.can_heal(mate)
		if cc == 0 and hp > 0.65 then
			if not early and not hit and (burn == 0 or (ctx.mana or 1) < 0.28) then return end
			if barrier_cost and fight.order_mana(hero, ctx) < barrier_cost + (Ability.GetManaCost(pta) or 0) then return end
		end
		local rank = cc * 2 + (hp <= 0.25 and 3 or 0) + 1 - hp + math.min(pressure, 3) * 0.04 + math.min(0.5, drop * 2)
		if hp > 0.65 and cc == 0 and not hit then rank = early and 0.30 or 0.28 * burn / (burn + 80) end
		if not best or rank > score then best, score, urgent, struck = mate, rank, cc > 0 or hp <= 0.25, drop end
	end
	consider(hero)
	for _, mate in ipairs(fight.heroes()) do
		if mate ~= hero then consider(mate) end
	end
	if not best or (not urgent and ctx.max_cast_point and (Ability.GetCastPoint(pta, false) or 0) > ctx.max_cast_point) then return false end
	if best == hero and frontline and not urgent and ctx.hp > 0.65 then ctx.aim_log = " press=frontline" end
	local beh = hb.ab_beh(pta)
	local ok, cp, inst
	if has(beh, B_POINT) and not has(beh, B_UNIT) then
		local x, y = origin(best)
		ok, cp, inst = hb.cast_pos(pta, x, y, ctx)
	else
		ok, cp, inst = hb.cast_tgt(pta, best, ctx)
	end
	if ok and best ~= hero and struck > 0 then ctx.aim_log = string.format(" press=ally hit=%.2f", struck) end
	return ok, cp, inst
end
function hb.lc_cluster(hero, units, radius, reach, delay)
	local hx, hy = origin(hero)
	local group = {}
	for _, u in ipairs(units) do
		if hb.lc_eligible(u) then
			group[#group + 1] = {x = u.x + (u.vx or 0) * delay, y = u.y + (u.vy or 0) * delay, vx = 0, vy = 0, hull = 0, src = u,
				weight = fight.captain(u) and 2 or 1}
		end
	end
	if #group == 0 then return nil end
	local x, y, _, hits = fight.best_circle(hx, hy, group, radius, reach, 0, nil, true)
	if not x or hits == 0 then return nil end
	local sx, sy, boss = 0, 0, false
	for _, p in ipairs(group) do
		if dist(x, y, p.x, p.y) <= radius then
			sx, sy = sx + p.x, sy + p.y
			if hits == 1 then boss = hb.lc_stage_boss(p.src) end
		end
	end
	local mx, my = sx / hits, sy / hits
	local scale = math.min(1, reach / math.max(1, dist(hx, hy, mx, my)))
	mx, my = hx + (mx - hx) * scale, hy + (my - hy) * scale
	for _, p in ipairs(group) do
		if dist(x, y, p.x, p.y) <= radius and dist(mx, my, p.x, p.y) > radius then return x, y, hits, boss end
	end
	return mx, my, hits, boss
end
function hb.lc_contact(hero, units, t, radius, delay)
	local x, y = origin(hero)
	local count, near, melee, first = 0, 0, false, nil
	for _, u in ipairs(units) do
		local dx, dy = u.x - x + (u.vx or 0) * delay, u.y - y + (u.vy or 0) * delay
		local d2 = dx * dx + dy * dy
		if d2 <= radius * radius and hb.lc_eligible(u) and fight.expected_health(u, Entity.GetHealth(u.npc), t, delay) > 0 then
			count, first = count + 1, first or u
			if d2 <= 176400 then near = near + 1 end
			if d2 <= 48400 then melee = true end
		end
	end
	return count, melee and near >= 3, count == 1 and hb.lc_stage_boss(first)
end
function hb.lc_arena_plan(hero, ctx, ult, t, delay)
	local r = special(ult, {"radius", "arena_radius"})
	if r < 280 or r > 1400 then r = 625 end
	local reach = math.max(0, math.min(hb.ab_range(hero, ult, 500) - 8, r - 125))
	local level = math.min(3, math.max(1, Ability.GetLevel(ult)))
	local cap = special(ult, {"permanent_bonus_damage_max"})
	local creep = special(ult, {"bonus_damage_per_unit"})
	local captain = special(ult, {"bonus_damage_per_captain"})
	if cap == 0 then cap = 3 + 3 * level end
	if creep == 0 then creep = 1 end
	if captain == 0 then captain = 4 * level end
	local duration = special(ult, {"duration"})
	if duration < 3 or duration > 30 then duration = 12 end
	if ctx.door_open then return nil end
	if ctx.wave_left and ctx.leave_time and ctx.wave_left < ctx.leave_time + 3 then return nil end
	local opening = ctx.wave_age and ctx.wave_age < 4
	local ending = not opening and ctx.wave_left and ctx.wave_left <= duration + 3
	local hx, hy = origin(hero)
	local group, near = {}, 0
	local inner = r - 42
	local reach_c = math.min(500, inner)
	for _, u in ipairs(ctx.units) do
		local vx, vy = u.vx or 0, u.vy or 0
		local x, y = u.x + vx * delay, u.y + vy * delay
		local d2 = (x - hx) ^ 2 + (y - hy) ^ 2
		if d2 <= (reach + inner) ^ 2 and fight.volley_target(u, true) and not u.hero and not hb.lc_stage_boss(u) then
			local hp = Entity.GetHealth(u.npc)
			if fight.expected_health(u, hp, t, delay) > 0 then
				local major = fight.captain(u)
				local close = d2 <= reach_c ^ 2 and (u.x - hx) ^ 2 + (u.y - hy) ^ 2 <= reach_c ^ 2
				if close then near = near + 1 end
				local reward = major and captain or creep
				group[#group + 1] = {x = x, y = y, vx = 0, vy = 0, hull = 0, weight = reward + 0.01,
					reward = reward, near = close, major = major, fx = x + vx * 0.55, fy = y + vy * 0.55,
					dying = fight.expected_health(u, hp, t, delay + 0.55) <= 0}
			end
		end
	end
	if #group < 4 or near < 3 then return nil end
	local picked
	local mates = {}
	local horn = fight.has_relic(hero, "commanders_warhorn")
	if horn then
		for _, a in ipairs(hb.support_rows(hero, ctx)) do
			if a.unit ~= hero then mates[#mates + 1] = a end
		end
	end
	local function worth_casting(x, y, hits)
		if hits < 4 then return false end
		local n, close, gain, leaders = 0, 0, 0, 0
		for _, p in ipairs(group) do
			if (p.x - x) ^ 2 + (p.y - y) ^ 2 <= inner ^ 2 and (p.dying or (p.fx - x) ^ 2 + (p.fy - y) ^ 2 <= r ^ 2) then
				n, gain = n + 1, gain + p.reward
				if p.near then close = close + 1 end
				if p.major then leaders = leaders + 1 end
			end
		end
		if n < 4 or close < 3 then return false end
		if opening and (n < 8 or close < 5) then return false end
		if not ending and (gain < cap or (leaders == 0 and n < 6)) then return false end
		local rank = horn and gain + n * 0.01 + hb.enemies_in(mates, x, y, inner) * 0.15 - dist(hx, hy, x, y) * 0.00001
		if horn and picked and rank <= picked.rank then return false end
		picked = {x = x, y = y, r = r, duration = duration, count = n, close = close, gain = gain, cap = cap, rank = rank}
		return not horn
	end
	fight.best_circle(hx, hy, group, inner, reach, 0, nil, false, nil, worth_casting)
	return picked
end
function hb.legion(hero, ctx, allow_fn)
	fight.i3_ctx(ctx)
	local units = ctx.units
	if not units or #units == 0 then return hb.legion_rescue(hero, ctx, allow_fn) end
	local t = GameRules.GetGameTime()
	local oo = hb.find_ab(hero, hb.LC_ODDS, allow_fn)
	local can_odds, delay = hb.ready_ok(hero, oo, ctx)
	local beh = can_odds and hb.ab_beh(oo) or 0
	local point = has(beh, B_POINT) and not has(beh, B_NO_TARGET)
	local radius = can_odds and hb.radius(oo, 600) or 600
	local count, frontline, boss = 0, false, false
	if can_odds or (ctx.hp > 0.65 and ctx.hp <= 0.82 and #units >= 3) then
		count, frontline, boss = hb.lc_contact(hero, units, t, radius, delay or 0.2)
	end
	frontline = frontline and ctx.hp <= 0.82 and not ctx.dodge_only and not ctx.dodge_pending
		and not ctx.exit_rush and not ctx.spotlight and (not ctx.wave_left or ctx.wave_left > 1.5)
	local barrier_cost
	if frontline and can_odds and not point and ((NPC.HasShard and NPC.HasShard(hero))
		or NPC.HasModifier(hero, "modifier_item_aghanims_shard")
		or NPC.HasModifier(hero, "modifier_item_aghanims_shard_consumed")) then
		barrier_cost = Ability.GetManaCost(oo) or 0
	end
	local saved, scp, sinst = hb.legion_rescue(hero, ctx, allow_fn, frontline, barrier_cost)
	if saved then return true, scp, sinst end
	if ctx.dodge_only then return false end
	local arena = fight.lc_arena
	local active = arena ~= nil and arena.owner == hero and t < arena.until_t
	local ult = hb.find_ab(hero, hb.LC_ARENA, allow_fn)
	if #units >= 4 and ult and not active and not ctx.exit_rush and not ctx.dodge_pending
		and not ctx.kiting and not ctx.spotlight and (not ctx.wave_left or ctx.wave_left > 2)
		and (not barrier_cost or fight.order_mana(hero, ctx) >= barrier_cost + (Ability.GetManaCost(ult) or 0)) then
		local ready_ult, cast_time = hb.ready_ok(hero, ult, ctx)
		local plan = ready_ult and hb.lc_arena_plan(hero, ctx, ult, t, cast_time)
		if plan then
			local ok, cp, inst = hb.cast_pos(ult, plan.x, plan.y, ctx)
			if ok then
				fight.lc_arena = {owner = hero, x = plan.x, y = plan.y, r = plan.r, radius = plan.r,
					center = Vector(plan.x, plan.y, Entity.GetAbsOrigin(hero).z), until_t = t + cast_time + plan.duration,
					ability = ult, started = t, verify_at = t + cast_time + 0.65}
				ctx.aim_log = string.format(" arena=%d close=%d potential=%g cap=%g left=%s",
					plan.count, plan.close, plan.gain, plan.cap, tostring(ctx.wave_left))
				return true, cp, inst
			end
		end
	end
	if can_odds then
		if point then
			local x, y, hits, solo_boss = hb.lc_cluster(hero, units, radius, hb.ab_range(hero, oo, 900), delay)
			if x and (hits >= 2 or solo_boss) then return hb.cast_pos(oo, x, y, ctx) end
		elseif count >= 2 or boss then
			ctx.aim_log = " odds_targets=" .. count .. (barrier_cost and " shield" or "")
			return hb.cast_nt(oo, ctx)
		end
	end
	local hx, hy = origin(hero)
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
function fight.lc_duel_live(hero, t)
	local duel = fight.lc_duel
	if not duel then return nil end
	if duel.owner ~= hero or t < (duel.at or 0) or t >= (duel.until_t or 0) or not duel.npc or not Entity.IsEntity(duel.npc)
		or not Entity.IsAlive(duel.npc) or (t > (duel.at or 0) + 0.65 and not NPC.HasModifier(hero, "modifier_legion_commander_duel")
		and not NPC.HasModifier(duel.npc, "modifier_legion_commander_duel")) then
		fight.lc_duel = nil
		return nil
	end
	return duel
end
fight.legion_items, fight.legion_rescue = hb.legion_items, hb.legion_rescue
