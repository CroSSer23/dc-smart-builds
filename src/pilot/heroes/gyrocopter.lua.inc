function hb.gyro_calldown_dir(hx, hy, sx, sy, units, focus)
	local best_dx, best_dy, best_sc = nil, nil, -1
	local function eval_dir(ux, uy)
		local sc = 0
		for i = 1, #units do
			local u = units[i]
			local rx, ry = u.x + (u.vx or 0) * 1.4 - sx, u.y + (u.vy or 0) * 1.4 - sy
			local along = rx * ux + ry * uy
			if along >= -180 and along <= 1050 and math.abs(rx * uy - ry * ux) <= 340 then
				local w = (u.weight or 1) * (u.big and 2.2 or 1.0)
				if focus and u.npc == focus.npc then w = w * 1.4 end
				if along >= 100 and along <= 850 then w = w * 1.2 end
				sc = sc + w
			end
		end
		if sc > best_sc then best_sc, best_dx, best_dy = sc, ux, uy end
	end
	if focus then
		local vx, vy = focus.vx or 0, focus.vy or 0
		local sp = math.sqrt(vx * vx + vy * vy)
		if sp >= 40 then eval_dir(vx / sp, vy / sp) end
	end
	for i = 1, #units do
		local rx, ry = units[i].x - sx, units[i].y - sy
		local rl = math.sqrt(rx * rx + ry * ry)
		if rl >= 90 and rl <= 1150 then eval_dir(rx / rl, ry / rl) end
	end
	for k = 0, 7 do
		eval_dir(math.cos(k * 0.785398), math.sin(k * 0.785398))
	end
	if not best_dx then
		local dx, dy = sx - hx, sy - hy
		local dl = math.max(1, math.sqrt(dx * dx + dy * dy))
		best_dx, best_dy = dx / dl, dy / dl
	end
	return sx + best_dx * 650, sy + best_dy * 650
end
function hb.gyro_flak_ready(hero, ctx, allow, hx, hy)
	local trapped = ctx.trapped
	if (ctx.exit_rush or ctx.kiting) and not trapped then return nil end
	local ab = hb.find_ab(hero, {"gyrocopter_flak_cannon", "gyrocopter_flak_cannon_dc"}, allow)
	if not ab or not hb.ready_ok(hero, ab, ctx) or hb.has_mod(hero, "modifier_gyrocopter_flak_cannon")
		or hb.has_mod(hero, "modifier_gyrocopter_flak_cannon_dc") then return nil end
	local dis = Enum.ModifierState.MODIFIER_STATE_DISARMED
	if dis and NPC.HasState(hero, dis) then return nil end
	local t = GameRules.GetGameTime()
	local last = hb.gyro_flak
	if last and last.ab == ab and t >= last.t and t - last.t < 2.5 then return nil end
	local reach = math.max(1, (NPC.GetAttackRange(hero) or 365) + (NPC.GetAttackRangeBonus(hero) or 0) - 8)
	local radius = hb.radius(ab, 1050)
	local damage = math.max(1, attack_damage(hero))
	local n, durable, in_range, front, boss = 0, 0, false, false, false
	for _, u in ipairs(ctx.units) do
		local dx, dy = u.x - hx, u.y - hy
		local d2 = dx * dx + dy * dy
		if d2 <= radius * radius and fight.volley_target(u, true) then
			local major = fight.elite(u)
			n = n + 1
			if (u.hp or 1) > damage or major then durable = durable + 1 end
			if u.big or u.boss_prof or u.boss_state then boss = true end
			if d2 <= reach * reach and (dx + (u.vx or 0) * 0.28) ^ 2 + (dy + (u.vy or 0) * 0.28) ^ 2 <= (reach + 8) ^ 2 then
				in_range = true
				if major and (u.hp or 0) > damage then front = true end
			end
		end
	end
	if not in_range then return nil end
	local napalm = front and fight.has_relic(hero, "napalm_array")
	if boss and not trapped then
		if not ((n >= 3 and durable >= 2) or (napalm and (n >= 2 or ctx.mana >= 0.65))) then return nil end
	elseif not ((n >= 2 and (durable > 0 or n >= 3 or trapped)) or napalm) then
		return nil
	end
	local reserve = 0
	if not trapped and (boss or ctx.big or front) then
		for _, names in ipairs({{"gyrocopter_call_down_dc", "gyrocopter_call_down"}, {"gyrocopter_homing_missile_dc", "gyrocopter_homing_missile"},
			{"gyrocopter_rocket_barrage_dc", "gyrocopter_rocket_barrage"}}) do
			local nx = hb.find_ab(hero, names, allow)
			if nx and Ability.GetLevel(nx) > 0 and (Ability.GetCooldown(nx) or 0) <= 3 then reserve = math.max(reserve, Ability.GetManaCost(nx) or 0) end
		end
	end
	if NPC.GetMana(hero) - (Ability.GetManaCost(ab) or 0) < reserve then return nil end
	ctx.aim_log = string.format("flak live=%d durable=%d reserve=%d", n, durable, reserve)
	return ab
end
function hb.gyro_prime_flak(hero, ab, ctx)
	local ok, cp, inst = hb.cast_nt(ab, ctx)
	if ok then hb.gyro_flak = {ab = ab, t = GameRules.GetGameTime()} end
	return ok, cp, inst
end
function hb.gyro_barrage(hero, ctx, allow, hx, hy, boxed)
	local ab = hb.find_ab(hero, {"gyrocopter_rocket_barrage_dc", "gyrocopter_rocket_barrage"}, allow)
	if not ab or not hb.ready_ok(hero, ab, ctx) or hb.has_mod(hero, "modifier_gyrocopter_rocket_barrage")
		or hb.has_mod(hero, "modifier_gyrocopter_rocket_barrage_dc") then return false end
	local flags = hb.ab_beh(ab)
	local area = hb.radius(ab, 400)
	local units = {}
	for _, u in ipairs(ctx.units) do
		if fight.volley_target(u) then units[#units + 1] = u end
	end
	if #units == 0 then return false end
	if not (has(flags, B_POINT) or has(flags, B_UNIT) or fight.has_relic(hero, "rocket_rig")) then
		local n = hb.future_hits(units, hx, hy, area, 0.3)
		if n < (boxed and 2 or 1) then return false end
		if n == 1 and not (ctx.kiting or ctx.trapped) then
			local worth = false
			local dmg = attack_damage(hero)
			for _, u in ipairs(units) do
				local x, y = u.x - hx + (u.vx or 0) * 0.30, u.y - hy + (u.vy or 0) * 0.30
				if x * x + y * y <= area * area and not u.immune and (fight.elite(u) or (u.hp or math.huge) > dmg) then
					worth = true
					break
				end
			end
			if not worth then return false end
		end
		return hb.cast_nt(ab, ctx)
	end
	local rng = hb.ab_range(hero, ab, 650)
	local best, who, tx, ty = 0, nil, nil, nil
	local function consider(x, y, ally)
		if (x - hx) ^ 2 + (y - hy) ^ 2 > rng * rng + 1 then return end
		local n, v = hb.future_hits(units, x, y, area, 0.18)
		local m, w = hb.future_hits(units, x, y, area, 0.92)
		if math.max(n, m) < 2 and (boxed or math.max(v, w) < 2) then return end
		local score = v + w * 1.1 + (ally and 0.1 or 0)
		if score > best then best, who, tx, ty = score, ally, x, y end
	end
	if has(flags, B_UNIT) then
		consider(hx, hy, hero)
		if not boxed then
			local ally = hb.best_ally(hero, rng, "frontline", units)
			if ally then
				local ax, ay = origin(ally)
				consider(ax, ay, ally)
			end
		end
	end
	if has(flags, B_POINT) then
		if boxed then
			consider(hx, hy, nil)
		else
			local x, y = fight.best_circle(hx, hy, units, area, rng, 0.55, ctx.focus)
			if x then consider(x, y, nil) end
		end
	end
	if who then return hb.cast_tgt(ab, who, ctx) end
	if tx then return hb.cast_pos(ab, tx, ty, ctx) end
	return false
end
function hb.gyro_missile(hero, ctx, allow, hx, hy)
	local ab = hb.find_ab(hero, {"gyrocopter_homing_missile_dc", "gyrocopter_homing_missile"}, allow)
	if not ab or not hb.ready_ok(hero, ab, ctx) then return false end
	local t = GameRules.GetGameTime()
	local rng = hb.ab_range(hero, ab, 1050)
	local radio = fight.has_relic(hero, "aviators_radio")
	local damage = attack_damage(hero)
	local speed, delay = special(ab, {"speed"}), special(ab, {"pre_flight_time"})
	if speed <= 0 then speed = 500 end
	if delay <= 0 then delay = 0.5 end
	local lock = hb.gyro_mis
	local pick, score, flight = nil, -math.huge, 0
	for _, u in ipairs(ctx.units) do
		local d = dist(hx, hy, u.x, u.y)
		local waiting = lock ~= nil and u.npc == lock.npc and t >= lock.sent and t < lock.until_t
		local major = fight.elite(u)
		if d <= rng and not waiting and fight.volley_target(u) and (major or (u.hp or math.huge) > damage * 1.15 or (ctx.kiting and d < 400)) then
			local eta = delay + d / speed
			local lead = math.min(eta, 1.15)
			local x, y = u.x + (u.vx or 0) * lead, u.y + (u.vy or 0) * lead
			local n = radio and hb.future_hits(ctx.units, x, y, 400, lead) or 1
			local s = (u.weight or 1) + (major and 4 or 0) + (ctx.focus == u and 0.45 or 0)
				+ math.min(5, n - 1) * 1.5 + math.min(2, (u.hp or 0) / math.max(1, damage) * 0.18) - eta * 0.25
			if s > score and (major or ctx.kiting or (ctx.mana >= 0.25 and (#ctx.units >= 2 or (u.hp or 0) > damage * 3))) then
				pick, score, flight = u, s, eta
			end
		end
	end
	if not pick then return false end
	ctx.aim_log = string.format("missile hp=%.0f eta=%.2f", pick.hp or 0, flight)
	local ok, cp, inst = hb.cast_tgt(ab, pick.npc, ctx)
	if ok then
		local stun = special(ab, {"stun_duration"})
		hb.gyro_mis = {npc = pick.npc, sent = t, until_t = t + math.min(3.2, flight + math.max(0.35, stun - 0.65))}
	end
	return ok, cp, inst
end
function fight.gyro_breakout(hero, units, tag, allow, can_hit)
	if NPC.HasState(hero, SILENCED) then return end
	local key = (NPC.GetUnitName(hero) or ""):lower():gsub("^npc_dota_hero_", ""):gsub("_dc$", "")
	local reach = fight.engage_radius[key] or 700
	local hx, hy = origin(hero)
	local valid, focus, best = {}, nil, -math.huge
	for _, u in ipairs(units) do
		if u.visible ~= false and not u.decoy and not u.attack_only and (u.hp or 1) > 0 then
			valid[#valid + 1] = u
			local dx, dy = u.x - hx, u.y - hy
			local d = math.sqrt(dx * dx + dy * dy)
			local px, py = dx + (u.vx or 0) * 0.25, dy + (u.vy or 0) * 0.25
			local close = d <= reach and px * px + py * py <= (reach + 60) ^ 2
			local score = (u.weight or 1) + (u.hero and 2 or 0) + (close and 3 or 0) - d / reach
			if score > best then best, focus = score, u end
		end
	end
	local ctx = fight.context(hero, valid, focus, tag, false)
	ctx.trapped, ctx.kiting, ctx.max_cast_point = true, true, 0.12
	ctx.dodge_pending = rd.shared.dc_dodger_pending and true or false
	if ctx.dodge_pending then return end
	if hb.gyro_barrage(hero, ctx, allow, hx, hy, true) then return fight.last_cast_nm or "gyrocopter_rocket_barrage" end
	local flak = can_hit and hb.gyro_flak_ready(hero, ctx, allow, hx, hy)
	if flak and hb.gyro_prime_flak(hero, flak, ctx) then return fight.last_cast_nm or "gyrocopter_flak_cannon" end
end
function hb.gyro_strike(hero, ctx, allow, hx, hy, boss)
	local cd = hb.find_ab(hero, {"gyrocopter_call_down_dc", "gyrocopter_call_down"}, allow)
	if not cd or not hb.ready_ok(hero, cd, ctx) or ctx.exit_rush or (ctx.wave_left and ctx.wave_left <= 1.5) then return false end
	local wing = fight.has_relic(hero, "wingmans_badge")
	local targets, focus = {}, nil
	local damage = attack_damage(hero)
	for _, u in ipairs(ctx.units) do
		if (u.hp or math.huge) > damage * 0.95 and fight.volley_target(u) then
			targets[#targets + 1] = u
			if u == ctx.focus then focus = u end
		end
	end
	if #targets == 0 or not (wing or precious_ok({units = targets})) then return false end
	local rng, area = hb.ab_range(hero, cd, 1000), hb.radius(cd, 425)
	local first = special(cd, {"strike_delay"})
	local delay = (first > 0 and first or 1) + (Ability.GetCastPoint(cd, false) or 0)
	if boss and (boss.hp or 0) > damage * 2 and fight.volley_target(boss) then
		local vx, vy = boss.vx or 0, boss.vy or 0
		local px, py = boss.x + vx * delay, boss.y + vy * delay
		local dx, dy = px - hx, py - hy
		local d = math.max(1, math.sqrt(dx * dx + dy * dy))
		local sp = math.sqrt(vx * vx + vy * vy)
		local ux, uy = dx / d, dy / d
		if sp > 60 then ux, uy = vx / sp, vy / sp end
		local sep = special(cd, {"strike_separation"})
		local offset = math.max(0, math.min(area * 0.65, ((sep > 0 and sep or 500) - sp) * 0.5))
		local sx, sy = px - ux * offset, py - uy * offset
		local sd = math.max(1, dist(hx, hy, sx, sy))
		if sd > rng then sx, sy = hx + (sx - hx) * rng / sd, hy + (sy - hy) * rng / sd end
		if (sx - px) ^ 2 + (sy - py) ^ 2 <= (area - 35) ^ 2 then
			ctx.aim_log = string.format("boss lead=%.2f offset=%.0f", delay, offset)
			return hb.cast_vec(cd, sx, sy, sx + ux * 650, sy + uy * 650, ctx)
		end
	end
	if ctx.boss_fight then return false end
	local sx, sy, sc, hits = fight.best_circle(hx, hy, targets, area, rng, delay, focus)
	if sx and (hits >= 3 or sc >= 3 or (wing and hits >= 2)) then
		local ex, ey = hb.gyro_calldown_dir(hx, hy, sx, sy, targets, focus)
		ctx.aim_log = "strike hits=" .. hits
		return hb.cast_vec(cd, sx, sy, ex, ey, ctx)
	end
	return false
end
function hb.gyro(hero, ctx, allow_fn)
	if ctx.dodge_pending or ctx.dodge_only or #ctx.units == 0 then return false end
	local hx, hy = origin(hero)
	local allow = allow_fn
	local boss, nearest
	for _, u in ipairs(ctx.units) do
		if (ctx.boss_fight or u.big or u.boss_prof or u.boss_state) and fight.boss_target(ctx, u) and fight.volley_target(u) then
			local d2 = (u.x - hx) ^ 2 + (u.y - hy) ^ 2
			if not nearest or d2 < nearest then boss, nearest = u, d2 end
		end
	end
	if boss then
		local ok, cp, inst = hb.gyro_strike(hero, ctx, allow, hx, hy, boss)
		if ok then return ok, cp, inst end
		local ult = hb.find_ab(hero, {"gyrocopter_call_down_dc", "gyrocopter_call_down"}, allow)
		local ucd = ult and Ability.GetCooldown(ult) or 0
		local reserve = (ult and Ability.GetLevel(ult) > 0 and ucd > 0 and ucd <= 3 and not ctx.trapped) and (Ability.GetManaCost(ult) or 0) or 0
		if reserve > 0 then
			allow = function(a)
				return NPC.GetMana(hero) - (Ability.GetManaCost(a) or 0) >= reserve and (not allow_fn or allow_fn(a) ~= false)
			end
		end
		if fight.has_relic(hero, "rocket_rig") or nearest < 160000 then
			ok, cp, inst = hb.gyro_barrage(hero, ctx, allow, hx, hy, false)
			if ok then return ok, cp, inst end
		end
		ok, cp, inst = hb.gyro_missile(hero, ctx, allow, hx, hy)
		if ok then return ok, cp, inst end
	end
	local flak = hb.gyro_flak_ready(hero, ctx, allow, hx, hy)
	if flak then
		if ctx.tag ~= "dc_selfplay" and ctx.hp < 0.72 and not NPC.HasState(hero, MUTED) then
			local sat = NPC.GetItem(hero, "item_satanic", true)
			if sat and (not ctx.allow_item or ctx.allow_item(sat)) and ready(hero, sat) and not hb.has_mod(hero, "modifier_item_satanic_unholy")
				and Ability.CastNoTarget(sat, false, ctx.push == true, true, ctx.tag) ~= false then mark(sat) end
		end
		return hb.gyro_prime_flak(hero, flak, ctx)
	end
	if boss then return false end
	local ok, cp, inst = hb.gyro_missile(hero, ctx, allow, hx, hy)
	if ok then return ok, cp, inst end
	ok, cp, inst = hb.gyro_barrage(hero, ctx, allow, hx, hy, false)
	if ok then return ok, cp, inst end
	return hb.gyro_strike(hero, ctx, allow, hx, hy, nil)
end
