local function inv_lifted(u, t, impact)
	if not (u and u.npc and NPC.GetModifier and Modifier.GetDieTime) then return false end
	local m = NPC.GetModifier(u.npc, "modifier_invoker_tornado_dc") or NPC.GetModifier(u.npc, "modifier_invoker_tornado")
	if not m then return false end
	local expires = Modifier.GetDieTime(m)
	return type(expires) == "number" and expires > t + impact - 0.04 and expires > t and expires < t + 8
end

local function inv_grounded(units, hx, hy, t, delay, blast)
	local keep
	for i, u in ipairs(units) do
		local impact = delay
		if blast then impact = impact + math.max(0, dist(hx, hy, u.x, u.y) - 225 - (u.hull or 24)) / 1100 end
		if inv_lifted(u, t, impact) then
			if not keep then
				keep = {}
				for j = 1, i - 1 do keep[j] = units[j] end
			end
		elseif keep then keep[#keep + 1] = u end
	end
	return keep or units
end

local function inv_alacrity(hero, focus, hx, hy, range)
	local best, score = nil, -1
	local ms = Enum.ModifierState
	local function consider(a)
		if not a or not Entity.IsEntity(a) or not Entity.IsAlive(a) or Entity.IsDormant(a)
			or not Entity.IsSameTeam(hero, a) or NPC.IsIllusion(a) or NPC.IsStunned(a)
			or NPC.HasState(a, ms.MODIFIER_STATE_DISARMED) or NPC.HasState(a, ms.MODIFIER_STATE_INVULNERABLE)
			or NPC.HasState(a, ms.MODIFIER_STATE_UNTARGETABLE) or NPC.HasState(a, ms.MODIFIER_STATE_OUT_OF_GAME)
			or NPC.HasModifier(a, "modifier_invoker_alacrity") or NPC.HasModifier(a, "modifier_invoker_alacrity_dc") then return end
		local x, y = origin(a)
		if a ~= hero and dist(hx, hy, x, y) > range - 8 then return end
		local value = math.max(1, attack_damage(a)) * math.max(0.1, NPC.GetAttacksPerSecond(a, false) or 1)
		local reach = (NPC.GetAttackRange(a) or 150) + (NPC.GetAttackRangeBonus(a) or 0) + 90
		if dist(x, y, focus.x, focus.y) > reach then value = value * 0.35 end
		if value > score then best, score = a, value end
	end
	consider(hero)
	if not fight.brawl then
		for _, a in ipairs(fight.heroes()) do if a ~= hero then consider(a) end end
	end
	return best
end

function fight.invoker_near(units, x, y, radius, delay)
	local n = 0
	for _, u in ipairs(units) do
		if u.visible ~= false and not (u.decoy or u.attack_only) and dist(x, y, u.x + (u.vx or 0) * delay, u.y + (u.vy or 0) * delay) <= radius then n = n + 1 end
	end
	return n
end

function fight.invoker_meteor_aim(hx, hy, units, ab, range, dt, focus)
	local speed, roll, radius = 300, 465, 275
	if inv_valid_ab(ab) then
		local s, r, a = special(ab, {"travel_speed"}), special(ab, {"travel_distance"}), special(ab, {"area_of_effect"})
		if s > 0 then speed = s end
		if r > 0 then roll = r end
		if a > 0 then radius = a end
	end
	local lead = math.min(dt, 1.2)
	local function at(u, t)
		local rx, ry, vx, vy = u.x - hx, u.y - hy, u.vx or 0, u.vy or 0
		local closing = -(rx * vx + ry * vy)
		if closing > 0 then
			local d = math.sqrt(rx * rx + ry * ry)
			t = math.min(t, math.max(0, d - 110) * d / closing)
		end
		return u.x + vx * t, u.y + vy * t
	end
	local bx, by, best, bhits = nil, nil, -1, 0
	local function try(ax, ay)
		local d = dist(hx, hy, ax, ay)
		if d < 1 then return end
		local dx, dy = (ax - hx) / d, (ay - hy) / d
		local start = math.max(65, math.min(range - 25, d))
		local score, hits, led = 0, 0, false
		for _, u in ipairs(units) do
			if u.visible ~= false and not (u.decoy or u.attack_only) then
				local reach, ticks = radius + (u.hull or 0) * 0.5, 0
				for k = 0, 4 do
					local after = roll / speed * k / 4
					local along = start + roll * k / 4
					local ux, uy = at(u, lead + after)
					if dist(hx + dx * along, hy + dy * along, ux, uy) <= reach then ticks = ticks + 1 end
				end
				if ticks > 0 then
					hits, score = hits + 1, score + (u.weight or 1) * (0.8 + 0.2 * math.min(ticks, 3) / 3)
					led = led or focus ~= nil and u.npc == focus.npc
				end
			end
		end
		if focus and not led then score = score * (focus.hero and 0.78 or focus.big and 0.88 or 0.95) end
		if hits > 0 and score > best + 0.001 then bx, by, best, bhits = hx + dx * start, hy + dy * start, score, hits end
	end
	for _, u in ipairs(units) do
		local x, y = at(u, lead)
		local d = dist(hx, hy, x, y)
		if u.visible ~= false and not (u.decoy or u.attack_only) and d <= range + roll + radius then
			try(x, y)
			if d > 230 then try(x - (x - hx) * radius * 0.6 / d, y - (y - hy) * radius * 0.6 / d) end
		end
	end
	return bx, by, best, bhits
end

local function inv_eval_cast(hero, canon, ab, ctx, do_cast)
	local t = GameRules.GetGameTime()
	local hx, hy = origin(hero)
	local hz = Entity.GetAbsOrigin(hero).z
	local units = ctx.units or {}
	local bonus = NPC.GetCastRangeBonus(hero) or 0
	local push = ctx.push == true

	if canon == "invoker_ghost_walk" then
		if inv_is_invis(hero) then return false, 0 end
		local near = fight.nearest(hx, hy, units)
		if (ctx.hp or 1) > 0.30 or not near or dist(hx, hy, near.x, near.y) > 580 then return false, 0 end
		if do_cast and ab then
			if Ability.CastNoTarget(ab, false, push, true, ctx.tag) == false then return false, 0 end
			mark(ab)
			inv_record_cast(canon, ab, t)
			invoker_mem.wex_burst_until = t + 0.95
			return true, 0.05
		end
		return true, 1000
	end

	if #units == 0 then return false, 0 end
	local near = fight.nearest(hx, hy, units)
	local near_d = near and dist(hx, hy, near.x, near.y) or 9999

	if canon == "invoker_forge_spirit" then
		if near_d > 1600 then return false, 0 end
		local forges = inv_count_forged(hero)
		local _, lv = inv_orb_info(hero)
		local cap = (lv.Q >= 4 and lv.E >= 4) and 2 or 1
		if #forges >= cap then return false, 0 end
		if do_cast and ab then
			if Ability.CastNoTarget(ab, false, push, true, ctx.tag) == false then return false, 0 end
			mark(ab)
			inv_record_cast(canon, ab, t)
			return true, 0.05
		end
		return true, (#forges == 0 and 92 or 66)
	elseif canon == "invoker_alacrity" then
		if near_d > 1600 then return false, 0 end
		local r = ab and Ability.GetCastRange(ab) or 0
		local tgt = inv_alacrity(hero, ctx.boss_u or ctx.focus or near, hx, hy, (r > 0 and r or 650) + bonus)
		if not tgt then return false, 0 end
		if do_cast and ab then
			if not fight.cast_route_ok(ctx.tag, ab, Entity.GetAbsOrigin(tgt)) then return false, 0 end
			if fight.reflecting(hero, tgt) or Ability.CastTarget(ab, tgt, false, push, true, ctx.tag) == false then return false, 0 end
			mark(ab)
			inv_record_cast(canon, ab, t)
			return true, 0.05
		end
		return true, fight.has_relic(hero, "emberfall_gauntlets") and #units >= 3 and 106 or 94
	elseif canon == "invoker_chaos_meteor" then
		local range = math.max(ab and Ability.GetCastRange(ab) or 700, 700) + bonus
		local land = inv_valid_ab(ab) and special(ab, {"land_time"}) or 0
		if land <= 0 then land = 1.30 end
		local dt = land + inv_latency() + (ab and Ability.GetCastPoint(ab, false) or 0.05)
		units = inv_grounded(units, hx, hy, t, dt, false)
		local focus = #units == #ctx.units and ctx.focus or nil
		local x, y, score, hits = fight.invoker_meteor_aim(hx, hy, units, ab, range, dt, focus)
		if not x or hits <= 0 then
			x, y, score, hits = fight.best_circle(hx, hy, units, 275, range, 1.15, focus)
		end
		if not x or hits <= 0 then return false, 0 end
		if hits < 2 and score < 2.0 and not ctx.big and (ctx.mana or 1) < 0.25 then return false, 0 end
		if do_cast and ab then
			if #units == 1 and not units[1].attack_only and not units[1].decoy then
				local u = units[1]
				local vx, vy = u.vx or 0, u.vy or 0
				local d = dist(hx, hy, u.x, u.y)
				if vx * vx + vy * vy < 80 ^ 2 and d > 90 and d <= range + 100 then
					local radius = special(ab, {"area_of_effect", "radius"})
					local offset = math.min(d - 65, (radius > 0 and radius or 275) * 0.6)
					x, y = u.x + vx * dt - (u.x - hx) * offset / d, u.y + vy * dt - (u.y - hy) * offset / d
				end
			end
			local cp = inv_clamp_pos(hx, hy, x, y, math.max(300, range - 25), hz)
			if not inv_safe_cast_pos(hero, ab, cp, push, ctx.tag) then return false, 0 end
			mark(ab)
			inv_record_cast(canon, ab, t)
			invoker_mem.meteor_at = t
			return true, 0.05
		end
		local beside = fight.has_relic(hero, "meteoric_lodestone") and fight.invoker_near(units, x, y, 525, math.min(dt, 1.2)) - hits or 0
		local prio = 88 + math.min(18, hits * 3) + math.min(16, math.max(0, beside) * 4) + ((t - (invoker_mem.tornado_at or -99) <= 2.3) and 14 or 0)
		return true, prio
	elseif canon == "invoker_deafening_blast" then
		local range = math.max(ab and Ability.GetCastRange(ab) or 1000, 950) + bonus
		local dt = inv_latency() + (ab and Ability.GetCastPoint(ab, false) or 0.05)
		units = inv_grounded(units, hx, hy, t, dt, true)
		local x, y, score, hits = fight.best_line(hx, hy, units, 250, math.min(range, 1100), 1100, 0.15, #units == #ctx.units and ctx.focus or nil)
		if not x or hits <= 0 then return false, 0 end
		local ring = fight.has_relic(hero, "resounding_gong") and fight.invoker_near(units, hx, hy, math.min(range, 900), 0.35) or 0
		hits = math.max(hits, ring)
		local post_meteor = (t - (invoker_mem.meteor_at or -99)) <= 2.4
		local close_n = 0
		for i = 1, #units do
			if dist(hx, hy, units[i].x, units[i].y) <= 460 then close_n = close_n + 1 end
		end
		local peel = close_n >= 2 or ((ctx.hp or 1) < 0.55 and close_n >= 1)
		if not post_meteor and not peel and hits < 2 and score < 2.0 and not ctx.big and (ctx.mana or 1) < 0.25 then return false, 0 end
		if do_cast and ab then
			local cp = inv_clamp_pos(hx, hy, x, y, math.max(300, range - 25), hz)
			if not inv_safe_cast_pos(hero, ab, cp, push, ctx.tag) then return false, 0 end
			mark(ab)
			inv_record_cast(canon, ab, t)
			return true, 0.05
		end
		local prio = ring >= 4 and 114 or post_meteor and 112 or (peel and 85 or (70 + math.min(14, hits * 2)))
		return true, prio
	elseif canon == "invoker_emp" then
		if ab and (not Entities.Contains(ab) or not fight.is_ab(ab)) then return false, 0 end
		local ok_r, cr = false, 0
		if ab then ok_r, cr = pcall(Ability.GetCastRange, ab) end
		local range = math.max((ok_r and cr) or 950, 950) + bonus
		local radius = ab and special(ab, {"area_of_effect"}) or 0
		if radius <= 0 then radius = 675 end
		local targets, focus = {}, nil
		for _, u in ipairs(units) do
			if u.visible ~= false and not (u.immune or u.decoy or u.attack_only or u.prio_destroy) and (u.hp or 1) > 0 then
				targets[#targets + 1] = u
				if u == ctx.focus then focus = u end
			end
		end
		local x, y, score, hits = fight.best_circle(hx, hy, targets, radius, range - 20, 1.2, focus)
		if hits > 0 and hits < #targets and #targets >= 3 then
			local ax, ay, sc, n = fight.best_circle(hx, hy, targets, radius, range - 20, 1.2, focus, true)
			if n > hits then x, y, score, hits = ax, ay, sc, n end
		end
		if not x or hits <= 0 then return false, 0 end
		local torn = invoker_mem.tornado_at
		local post_torn = torn and t >= torn and t - torn <= 2.2
		if not post_torn and hits < 2 and score < 2.2 and not ctx.big then
			if (ctx.mana or 1) > 0.72 then return false, 0 end
			local drain = false
			for _, u in ipairs(targets) do
				if u.npc and Entities.Contains(u.npc) and dist(x, y, u.x + (u.vx or 0) * 1.2, u.y + (u.vy or 0) * 1.2) <= radius
					and (NPC.GetMana(u.npc) or 0) > 0 then
					drain = true
					break
				end
			end
			if not drain then return false, 0 end
		end
		if do_cast and ab then
			local cp = inv_clamp_pos(hx, hy, x, y, math.max(400, range - 20), hz)
			if inv_safe_cast_pos(hero, ab, cp, push, ctx.tag) then
				pcall(mark, ab)
				inv_record_cast(canon, ab, t)
				return true, 0.05
			end
			invoker_mem.fail_until[canon] = t + 0.15
			return false, 0
		end
		local prio = post_torn and 98 or (74 + math.min(16, hits * 2) + ((ctx.mana or 1) < 0.55 and 12 or 0))
		return true, prio
	elseif canon == "invoker_tornado" then
		local meteor_hot = (t - (invoker_mem.meteor_at or -99)) < 2.2
		if meteor_hot and (ctx.hp or 1) > 0.38 then return false, 0 end
		local ok_r, cr = false, 0
		if ab then ok_r, cr = pcall(Ability.GetCastRange, ab) end
		local range = math.max((ok_r and cr) or 1400, 1200) + bonus
		local eff_len = math.min(2000, range)
		local x, y, score, hits = fight.best_line(hx, hy, units, 200, eff_len, 1000, 0.15, ctx.focus)
		if not x or (hits < 2 and score < 2.2 and not ctx.big and (ctx.hp or 1) > 0.45) then return false, 0 end
		if do_cast and ab then
			local cp = inv_clamp_pos(hx, hy, x, y, math.max(400, eff_len - 80), hz)
			if inv_safe_cast_pos(hero, ab, cp, push, ctx.tag) then
				pcall(mark, ab)
				inv_record_cast(canon, ab, t)
				invoker_mem.tornado_at = t
				return true, 0.05
			end
			invoker_mem.fail_until[canon] = t + 0.15
			return false, 0
		end
		local prio = ((ctx.hp or 1) < 0.45 and near_d < 420) and 92 or (72 + math.min(14, hits * 2))
		return true, prio
	elseif canon == "invoker_sun_strike" then
		local is_cata = ab and inv_has_cataclysm(hero, ab) and ((ctx.heroes or 0) >= 1 or ctx.big)
		if is_cata then
			if do_cast and ab then
				if Ability.CastTarget(ab, hero, false, push, true, ctx.tag) == false then
					invoker_mem.fail_until[canon] = t + 1
					return false, 0
				end
				mark(ab)
				inv_record_cast(canon, ab, t)
				return true, 0.05
			end
			return true, 96
		end
		local sh = __require("assets.dc_shared")
		local has_mirror = fight.has_relic(hero, "solar_mirror")
		if has_mirror and (ctx.skip_solar or ctx.exit_rush or ctx.spotlight or sh.dc_spotlight_active or ctx.trapped
			or ctx.kiting or (ctx.hp or 1) < 0.55) then return false, 0 end
		local ss_rad, ss_delay = 175, 1.7
		if ab and inv_valid_ab(ab) then
			local ok_a, aoe = pcall(Ability.GetLevelSpecialValueFor, ab, "area_of_effect", 1)
			if ok_a and type(aoe) == "number" and aoe > 100 then ss_rad = aoe end
			local ok_d, dl = pcall(Ability.GetLevelSpecialValueFor, ab, "delay", 1)
			if ok_d and type(dl) == "number" and dl > 0.2 and dl < 2.5 then ss_delay = dl end
		end
		if has_mirror then
			local mirror = NPC.GetItem(hero, "item_dark_carnival_relic_solar_mirror", true)
			local extra = mirror and special(mirror, { "sun_strike_bonus_radius" }) or 0
			local m_delay = mirror and special(mirror, { "sun_strike_delay" }) or 0
			ss_rad = math.max(ss_rad, 175 + (extra > 0 and extra or 200))
			ss_delay = m_delay > 0 and m_delay or 0.5
		end
		local dt = ss_delay + inv_latency() + (ab and Ability.GetCastPoint(ab, false) or 0.05)
		local projected = {}
		for _, u in ipairs(units) do
			if fight.volley_target(u) and not inv_lifted(u, t, dt) and fight.expected_health(u, u.hp or Entity.GetHealth(u.npc), t, dt) > 0 then
				local vx, vy = u.vx or 0, u.vy or 0
				local lead_t = dt
				local controlled = disabled(u.npc) or NPC.HasModifier(u.npc, "modifier_invoker_tornado")
					or NPC.HasModifier(u.npc, "modifier_invoker_tornado_dc")
				local slowed = NPC.HasModifier(u.npc, "modifier_invoker_ice_wall_slow_debuff")
					or NPC.HasModifier(u.npc, "modifier_invoker_ice_wall_slow_debuff_dc")
				if controlled then
					lead_t = 0
				elseif u.on_me and not u.ranged then
					local dx, dy = hx - u.x, hy - u.y
					local speed = math.sqrt(vx * vx + vy * vy)
					local distance = math.sqrt(dx * dx + dy * dy)
					if speed > 10 and dx * vx + dy * vy > 0.90 * distance * speed then
						lead_t = math.min(dt, math.max(0, distance - 100) / speed)
					end
				end
				local precision = controlled and 0.06 or slowed and 0.04 or 0
				projected[#projected + 1] = { x = u.x + vx * lead_t, y = u.y + vy * lead_t, vx = 0, vy = 0, hull = 0,
					weight = precision + (ctx.big and ((u.weight or 1) + (u.big and 3 or 0)) or (1 + math.min(0.05, (u.weight or 1) * 0.01))) }
			end
		end
		local x, y, score, hits = fight.best_circle(hx, hy, projected, ss_rad, 2000, 0, nil, false)
		if not x or hits <= 0 then return false, 0 end
		local danger = ctx.danger_fn or sh.danger_at
		if has_mirror and danger and (danger(x, y) or 0) > 0.25 then return false, 0 end
		if not has_mirror and not ctx.big and hits < 2 and score < 1.8 and (ctx.mana or 1) < 0.45 then return false, 0 end
		if do_cast and ab then
			if inv_safe_cast_pos(hero, ab, Vector(x, y, hz), push, ctx.tag) then
				pcall(mark, ab)
				inv_record_cast(canon, ab, t)
				ctx.aim_log = string.format("Sun Strike (%.0f,%.0f), целей %d, прогноз %.2f с", x, y, hits, dt)
				return true, 0.05
			end
			invoker_mem.fail_until[canon] = t + 0.15
			return false, 0
		end
		local post_torn = (t - (invoker_mem.tornado_at or -99)) <= 2.3
		if hits >= 2 and not ctx.boss_fight and (NPC.GetCurrentLevel(hero) or 1) <= 4 then return true, 138 end
		return true, (post_torn and 88 or ((has_mirror and 86 or 68) + (ctx.big and 10 or 0)))
	elseif canon == "invoker_ice_wall" then
		if ab and inv_has_quas_scepter(hero, ab) then
			local vcr = math.max(Ability.GetLevelSpecialValueFor(ab, "vector_cast_range", 1) or 900, 700) + bonus
			local x, y, score, hits = fight.best_circle(hx, hy, units, 260, vcr, 0.25, ctx.focus)
			if not x or (hits < 2 and score < 2.5 and not ctx.big) then return false, 0 end
			if do_cast then
				local sp = inv_clamp_pos(hx, hy, x, y, vcr - 30, hz)
				local dx, dy = sp.x - hx, sp.y - hy
				local dl = math.sqrt(dx * dx + dy * dy)
				if dl < 1 then dx, dy, dl = 1, 0, 1 end
				if not fight.cast_vector(ab, sp.x, sp.y, sp.x + dx / dl * 550, sp.y + dy / dl * 550, ctx) then return false, 0 end
				inv_record_cast(canon, ab, t)
				return true, 0.05
			end
			return true, 76
		end
		local close_n, cx, cy, tw = 0, 0, 0, 0
		for i = 1, #units do
			local u = units[i]
			local d = dist(hx, hy, u.x, u.y)
			if d <= 520 then
				close_n = close_n + 1
				cx, cy = cx + u.x * u.weight, cy + u.y * u.weight
				tw = tw + u.weight
			end
		end
		if close_n == 0 then return false, 0 end
		cx, cy = cx / math.max(0.01, tw), cy / math.max(0.01, tw)
		if not do_cast then
			return true, (84 + math.min(18, close_n * 3))
		end
		if not ab then return false, 0 end
		local fx, fy = inv_hero_forward(hero)
		local dx, dy = cx - hx, cy - hy
		local dl = math.sqrt(dx * dx + dy * dy)
		local facing_ok = true
		if fx and dl > 10 then
			facing_ok = (fx * (dx / dl) + fy * (dy / dl)) >= 0.45
		end
		if not facing_ok and not ctx.kiting and t >= (invoker_mem.wall_turn_until or 0) then
			local player = ctx.player or Players.GetLocal()
			if player then
				local step_p = Vector(hx + dx / dl * 55, hy + dy / dl * 55, hz)
				if ctx.tag == "dc_selfplay" and __require("assets.dc_dodger").filter_order(hero,
					Enum.UnitOrder.DOTA_UNIT_ORDER_MOVE_TO_POSITION, nil, step_p, ctx.diff, ctx) ~= "allow" then return false, 0 end
				if Player.PrepareUnitOrders(player, Enum.UnitOrder.DOTA_UNIT_ORDER_MOVE_TO_POSITION, nil, step_p, nil,
					Enum.PlayerOrderIssuer.DOTA_ORDER_ISSUER_PASSED_UNIT_ONLY, hero, false, false, push, true, ctx.tag) == false then return false, 0 end
				invoker_mem.wall_turn_until = t + 0.16
				return true, 0.09
			end
		end
		if Ability.CastNoTarget(ab, false, push, true, ctx.tag) == false then return false, 0 end
		mark(ab)
		inv_record_cast(canon, ab, t)
		return true, 0.05
	elseif canon == "invoker_cold_snap" then
		local ok_r, cr = false, 0
		if ab then ok_r, cr = pcall(Ability.GetCastRange, ab) end
		local strict = ctx.tag == "dc_selfplay" and ctx.kiting == true and not ctx.dodge_only
		local range = (strict and ok_r and cr and cr > 0 and cr or math.max((ok_r and cr) or 1000, 950)) + bonus
		local u = fight.best_unit(hx, hy, units, range, 0, ctx.focus, true, strict)
		local shatter = false
		if not (ctx.boss_fight or ctx.kiting or u and (u.big or u.hero)) and fight.has_relic(hero, "frostbound_compass") then
			local weakest = attack_damage(hero) * 2.5
			for _, v in ipairs(units) do
				if (v.hp or math.huge) < weakest and fight.volley_target(v) and not v.immune and dist(hx, hy, v.x, v.y) <= range
					and not NPC.HasModifier(v.npc, "modifier_invoker_cold_snap") and not NPC.HasModifier(v.npc, "modifier_invoker_cold_snap_dc")
					and fight.expected_health(v, v.hp, t, 0.25) > 0 and fight.invoker_near(units, v.x, v.y, 600, 0.25) >= 3 then
					u, weakest, shatter = v, v.hp, true
				end
			end
		end
		if not u or u.immune or NPC.HasModifier(u.npc, "modifier_invoker_cold_snap") or NPC.HasModifier(u.npc, "modifier_invoker_cold_snap_dc")
			or (not shatter and not u.big and not u.hero and u.hp < attack_damage(hero) * 1.2) or not fight.target_ready(ctx, ab, u.npc) then return false, 0 end
		if do_cast and ab then
			if inv_safe_cast_target(hero, ab, u.npc, push, ctx) then
				pcall(mark, ab)
				inv_record_cast(canon, ab, t)
				return true, 0.05
			end
			invoker_mem.fail_until[canon] = t + 0.15
			return false, 0
		end
		return true, shatter and 102 or ((u.big or u.hero) and 90 or 76)
	end
	return false, 0
end

