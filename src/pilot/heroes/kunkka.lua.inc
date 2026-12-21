function hb.kk_charges(ab)
	if not Ability.GetCurrentCharges then return 0 end
	local ok, n = pcall(Ability.GetCurrentCharges, ab)
	return ok and tonumber(n) or 0
end
function hb.kk_note(hero, ab, lead)
	local t = GameRules.GetGameTime()
	local list = hb.kk_pending
	if not list or list.hero ~= hero then
		list = {hero = hero}
		hb.kk_pending = list
	end
	for i = #list, 1, -1 do
		if t < list[i].start or t > list[i].impact + 0.2 then table.remove(list, i) end
	end
	list[#list + 1] = {ab = ab, start = t, impact = t + lead}
end
function hb.kk_wave_blocked(hero)
	local list = hb.kk_pending
	if not list or list.hero ~= hero then return false end
	local t = GameRules.GetGameTime()
	for i = 1, #list do
		local p = list[i]
		if t >= p.start and t < p.impact + 0.1 then
			if not p.confirmed and hb.valid_ab(p.ab) and (Ability.GetCooldown(p.ab) or 0) > 0 then p.confirmed = true end
			if p.confirmed or t < p.start + 0.85 then return true end
		end
	end
	return false
end
function hb.kk_ship_pending(hero, tag, window)
	local p = hb.ship
	if not p or p.hero ~= hero or p.tag ~= tag then return false end
	local t = GameRules.GetGameTime()
	return t >= p.start and t <= p.deadline and (not window or t + window >= p.due)
end
fight.kk_ship_pending = hb.kk_ship_pending
function hb.kk_forecast(u, hx, hy, dt, gap, now)
	local n, s = u.npc, u.track
	if not n or not Entity.IsAlive(n) or Entity.IsDormant(n) then return nil end
	local vx, vy = u.vx or 0, u.vy or 0
	local root = Enum.ModifierState.MODIFIER_STATE_ROOTED
	if NPC.IsStunned(n) or (root and NPC.HasState(n, root)) or NPC.IsChannellingAbility(n)
		or ((NPC.IsAttacking and NPC.IsAttacking(n)) and not (NPC.IsRunning and NPC.IsRunning(n))) then
		vx, vy = 0, 0
	elseif s and not s.steady then
		if NPC.IsRunning and NPC.IsRunning(n) then return nil end
		vx, vy = 0, 0
	elseif s and s.raw_x then
		if s.raw_x * s.raw_x + s.raw_y * s.raw_y < 625 then
			vx, vy = 0, 0
		elseif now - s.steady < 0.14 or now - s.t > 0.35 then
			return nil
		else
			vx, vy = s.raw_x * 0.75 + vx * 0.25, s.raw_y * 0.75 + vy * 0.25
		end
	end
	local speed = math.sqrt(vx * vx + vy * vy)
	if speed > math.max(550, (NPC.GetMoveSpeed(n) or 0) * 1.25) then return nil end
	local travel = dt + gap
	if speed > 25 and not u.caster_boss and (u.closing or u.chase_x or u.closing == nil) then
		local dx, dy = (u.chase_x or hx) - u.x, (u.chase_y or hy) - u.y
		local along = (dx * vx + dy * vy) / speed
		local side = (dx * vy - dy * vx) / speed
		local reach = (NPC.GetAttackRange(n) or 0) + (u.hull or 24)
		if along > 0 and reach > 50 and side * side < reach * reach then
			travel = math.min(travel, math.max(0, along - math.sqrt(reach * reach - side * side)) / speed)
		end
	end
	local lift = math.min(dt, travel)
	local crash = (gap > 0 and NPC.HasModifier(n, "modifier_absolute_no_cc")) and travel or lift
	return u.x + vx * lift, u.y + vy * lift, u.x + vx * crash, u.y + vy * crash
end
function hb.kk_targets(ctx, hx, hy, dt, gap, plan)
	fight.i3_unit_intent(ctx)
	local list = {}
	local t = GameRules.GetGameTime()
	for _, u in ipairs(ctx.units) do
		if (gap <= 0 or fight.boss_target(ctx, u)) and not u.immune and not u.attack_only and not u.decoy
			and u.visible ~= false and (u.hp or 1) > 0 then
			local x, y, ex, ey = hb.kk_forecast(u, hx, hy, dt, gap, t)
			if x and (not plan or (ex - plan.x) ^ 2 + (ey - plan.y) ^ 2 <= plan.r ^ 2) then
				local weight = (u.weight or 1) + (fight.elite(u) and 2 or 0)
				if ctx.tag == "dc_combo" and ctx.focus == u then weight = weight + 3 end
				if plan and plan.victims[u.npc] then weight = weight + 2 end
				list[#list + 1] = {x = x, y = y, ex = ex, ey = ey, vx = 0, vy = 0, hull = 0, weight = weight, unit = u}
			end
		end
	end
	return list
end
function hb.kk_center(hx, hy, list, radius, reach)
	local r = radius * 0.9
	local x, y, _, hits = fight.best_circle(hx, hy, list, r, reach, 0, nil)
	if not x then return nil end
	local sx, sy, total = 0, 0, 0
	for _, v in ipairs(list) do
		if (v.x - x) ^ 2 + (v.y - y) ^ 2 <= r * r then
			sx, sy, total = sx + v.x * v.weight, sy + v.y * v.weight, total + v.weight
		end
	end
	if total > 0 then
		local cx, cy = sx / total, sy / total
		if (cx - hx) ^ 2 + (cy - hy) ^ 2 <= reach * reach then
			for _, v in ipairs(list) do
				if (v.x - x) ^ 2 + (v.y - y) ^ 2 <= r * r and (v.x - cx) ^ 2 + (v.y - cy) ^ 2 > r * r then return x, y, hits end
			end
			x, y = cx, cy
		end
	end
	return x, y, hits
end
function hb.kk_turn(hero, x, y)
	if NPC.GetTimeToFacePosition then
		local ok, sec = pcall(NPC.GetTimeToFacePosition, hero, Vector(x, y, Entity.GetAbsOrigin(hero).z))
		if ok and type(sec) == "number" and sec > 0 then return math.min(0.45, sec) end
	end
	return 0
end
function hb.kk_torrent_delay(q)
	return fight.cast_delay(q, 0.4) + hb.kv(q, "delay", 1.6)
end
function hb.kk_aim_torrent(hero, ctx, tor, hx, hy, plan)
	local lead = hb.kk_torrent_delay(tor)
	local base = lead
	local reach, r = hb.ab_range(hero, tor, 1300), hb.radius(tor, 250)
	local now = GameRules.GetGameTime()
	for pass = 1, 2 do
		if ctx.wave_left and ctx.wave_left <= lead + 0.15 then return false end
		local gap = plan and (plan.hit - now - lead) or 0
		if plan and gap < 0.08 then return false end
		local list = hb.kk_targets(ctx, hx, hy, lead, gap, plan)
		local x, y, hits = hb.kk_center(hx, hy, list, r, reach)
		if not x then return false end
		local turn = pass == 1 and hb.kk_turn(hero, x, y) or 0
		if turn > 0.04 then
			lead = lead + turn
		else
			local important = false
			for _, v in ipairs(list) do
				if (v.x - x) ^ 2 + (v.y - y) ^ 2 <= r * r and (fight.elite(v.unit) or (plan and plan.victims[v.unit.npc])) then
					important = true
					break
				end
			end
			if not important and (hits < 1 or (hits < 2 and (plan or ctx.mana < 0.35))) then return false end
			local ok, cp, inst = hb.cast_pos(tor, x, y, ctx)
			if ok then
				hb.kk_note(hero, tor, lead)
				ctx.aim_log = string.format(" | Q=(%.0f,%.0f) lift=%.2f hits=%d", x, y, lead, hits)
				cp = cp + (lead - base)
			end
			return ok, cp, inst
		end
	end
	return false
end
function hb.kk_combo(hero, ctx, allow_fn, hx, hy, tor)
	local now = GameRules.GetGameTime()
	local p = hb.ship
	if p and (p.hero ~= hero or now < p.start or now > p.deadline or p.tor ~= tor or p.tag ~= ctx.tag) then
		hb.ship = nil
		p = nil
	end
	if p then
		if not hb.valid_ab(p.ab) then
			hb.ship = nil
			return false
		end
		if (Ability.GetCooldown(p.ab) or 0) > 0 then p.confirmed = true end
		if now < p.due then return false end
		if not p.confirmed then
			hb.ship = nil
			return false
		end
		if ctx.dodge_only or not hb.ready_ok(hero, tor, ctx) then return false end
		local ok, cp, inst = hb.kk_aim_torrent(hero, ctx, tor, hx, hy, p)
		if ok then hb.ship = nil end
		return ok, cp, inst
	end
	local ship = hb.find_ab(hero, {"kunkka_ghostship_dc", "kunkka_ghostship"}, allow_fn)
	if not ship or not tor or ctx.kiting or ctx.exit_rush or ctx.dodge_only or ctx.dodge_pending
		or not hb.ready_ok(hero, ship, ctx) or not hb.ready_ok(hero, tor, ctx)
		or fight.order_mana(hero) < (Ability.GetManaCost(ship) or 0) + (Ability.GetManaCost(tor) or 0) then return nil end
	local launch = fight.cast_delay(ship, 0.3)
	local impact = launch + hb.kv(ship, "ghostship_distance", 2000) / hb.kv(ship, "ghostship_speed", 650)
	local base = impact
	local stun = hb.kv(tor, "stun_duration", 1.4)
	local lead = hb.kk_torrent_delay(tor)
	local wait = math.max(launch + 0.12, impact - lead - math.min(0.80, stun * 0.6))
	local gap = impact - wait - lead
	if gap < 0.15 or gap >= stun then return nil end
	local qr, sr = hb.radius(tor, 250), hb.kv(ship, "ghostship_width", 450)
	local qreach, sreach = hb.ab_range(hero, tor, 1300), hb.ab_range(hero, ship, 1000)
	for pass = 1, 2 do
		if ctx.wave_left and ctx.wave_left <= impact + 0.25 then return nil end
		local group = hb.kk_targets(ctx, hx, hy, wait + lead, gap, nil)
		local qx, qy = hb.kk_center(hx, hy, group, qr, qreach)
		if not qx then return nil end
		local landing = {}
		for _, v in ipairs(group) do
			if (v.x - qx) ^ 2 + (v.y - qy) ^ 2 <= qr * qr then
				v.x, v.y = v.ex, v.ey
				landing[#landing + 1] = v
			end
		end
		local x, y = hb.kk_center(hx, hy, landing, sr, sreach)
		if not x then return nil end
		local turn = pass == 1 and hb.kk_turn(hero, x, y) or 0
		if turn > 0.04 then
			impact, wait = impact + turn, wait + turn
		else
			local good, important, victims = 0, false, {}
			for _, v in ipairs(landing) do
				if (v.x - x) ^ 2 + (v.y - y) ^ 2 <= (sr * 0.9) ^ 2 then
					victims[v.unit.npc] = true
					good = good + 1
					if fight.elite(v.unit) then important = true end
				end
			end
			if not important and (good < 3 or not precious_ok(ctx)) then return nil end
			local ok, cp, inst = hb.cast_pos(ship, x, y, ctx)
			if ok then
				hb.kk_note(hero, ship, impact)
				ctx.aim_log = string.format(" | R=(%.0f,%.0f) impact=%.2f Q after %.2f hits=%d", x, y, impact, wait, good)
				cp = cp + (impact - base)
				hb.ship = {hero = hero, tag = ctx.tag, ab = ship, tor = tor, start = now, due = now + wait,
					deadline = now + impact - lead - 0.08, hit = now + impact, x = x, y = y, r = sr, victims = victims}
			end
			return ok, cp, inst
		end
	end
	return nil
end
function hb.kk_tide_cone(hero, ab, point)
	local n = hb.kk_charges(ab)
	if n > 0 then hb.tide_charged = ab end
	if n <= 0 and (hb.tide_charged == ab or (Ability.GetCooldown(ab) or 0) > 0 or hb.kv(ab, "AbilityCharges", 0) > 0) then return nil end
	local l = math.min(4, math.max(1, Ability.GetLevel(ab)))
	return {ab = ab, charges = n, delay = math.min(0.65, math.max(0, point or 0.3)), range = hb.kv(ab, "cleave_distance", 525 + 125 * l),
		first = hb.kv(ab, "cleave_starting_width", 150), last = hb.kv(ab, "cleave_ending_width", 450 + 50 * l)}
end
function hb.kk_cleave_score(cone, units, target, hx, hy)
	if not cone or target.attack_only or target.decoy or target.visible == false then return 0 end
	local lt = cone.delay
	local x, y = target.x + (target.vx or 0) * lt, target.y + (target.vy or 0) * lt
	local dx, dy = x - hx, y - hy
	local len = math.sqrt(dx * dx + dy * dy)
	if len < 1 then return 0 end
	dx, dy = dx / len, dy / len
	local count, major = 0, 0
	for _, u in ipairs(units) do
		if u ~= target and u.visible ~= false and not u.decoy and not u.attack_only and (u.hp or 1) > 0 then
			local rx, ry = u.x + (u.vx or 0) * lt - x, u.y + (u.vy or 0) * lt - y
			local along = dx * rx + dy * ry
			if along > 0 and along <= cone.range and math.abs(dx * ry - dy * rx) <= cone.first + (cone.last - cone.first) * along / cone.range then
				count = count + 1
				if fight.elite(u) then major = major + 1 end
			end
		end
	end
	return count * 7 + major * 8
end
function hb.kk_tide(hero, ctx, allow_fn, hx, hy)
	if ctx.kiting or hb.kk_ship_pending(hero, ctx.tag) or NPC.IsStunned(hero) or NPC.IsChannellingAbility(hero) then return false end
	local dis = Enum.ModifierState.MODIFIER_STATE_DISARMED
	if (dis and NPC.HasState(hero, dis)) or NPC.HasState(hero, HEXED) or NPC.HasState(hero, SILENCED) then return false end
	local ab = hb.find_ab(hero, {"kunkka_tidebringer_dc", "kunkka_tidebringer"}, allow_fn)
	if not ab or not has(hb.ab_beh(ab), B_UNIT) or not hb.ready_ok(hero, ab, ctx) or not Ability.IsCastable(ab, NPC.GetMana(hero)) then return false end
	local okp, ap = pcall(NPC.GetAttackAnimPoint, hero)
	local cone = hb.kk_tide_cone(hero, ab, (okp and type(ap) == "number" and ap > 0 and ap < 1.5) and ap or 0.35)
	if not cone then return false end
	local t = GameRules.GetGameTime()
	local last = hb.tide_hit
	if last and last.ab == ab and t >= last.t and t - last.t < 0.38 and last.n == cone.charges then return false end
	local base = (NPC.GetAttackRange(hero) or 150) + (NPC.GetAttackRangeBonus(hero) or 0)
	local pick, best = nil, -1
	for _, u in ipairs(ctx.units) do
		local reach = base + (u.hull or 24)
		if u.npc and fight.volley_target(u, true) and (u.x - hx) ^ 2 + (u.y - hy) ^ 2 <= reach * reach then
			local s = hb.kk_cleave_score(cone, ctx.units, u, hx, hy)
			if cone.charges >= 2 or u.big or u.hero or fight.elite(u) or s >= 7 then
				s = s + ((ctx.focus and ctx.focus.npc == u.npc) and 1 or 0)
				if s > best then pick, best = u, s end
			end
		end
	end
	if not pick then return false end
	local ok, cp, inst = hb.cast_tgt(ab, pick.npc, ctx)
	if ok then hb.tide_hit = {ab = ab, n = cone.charges, t = t} end
	return ok, cp, inst
end
function hb.kunkka(hero, ctx, allow_fn)
	if ctx.dodge_only or ctx.exit_rush then return false end
	local hx, hy = origin(hero)
	local units = ctx.units
	local tor = hb.find_ab(hero, {"kunkka_torrent_dc", "kunkka_torrent"}, allow_fn)
	local fired, fcp, finst = hb.kk_combo(hero, ctx, allow_fn, hx, hy, tor)
	if fired ~= nil then return fired, fcp, finst end
	if not tor and not ctx.dodge_pending then
		local ship = hb.find_ab(hero, {"kunkka_ghostship_dc", "kunkka_ghostship"}, allow_fn)
		if ship and hb.ready_ok(hero, ship, ctx) and precious_ok(ctx) then
			local x, y, sc, hits = fight.best_line(hx, hy, units, 425, 1300, 650, 0.5, ctx.focus)
			if x and (hits >= 3 or sc >= 3.2) then
				local ok, cp, inst = hb.cast_pos(ship, x, y, ctx)
				if ok then hb.kk_note(hero, ship, fight.cast_delay(ship, 0.3) + 2000 / 650) end
				return ok, cp, inst
			end
		end
	end
	if ctx.hp >= 0.40 then
		local tok, tcp, tinst = hb.kk_tide(hero, ctx, allow_fn, hx, hy)
		if tok then return tok, tcp, tinst end
	end
	local ts = hb.find_ab(hero, {"kunkka_torrent_storm"}, allow_fn)
	if ts and not ctx.dodge_pending and (not ctx.wave_left or ctx.wave_left > 2) and hb.ready_ok(hero, ts, ctx) and precious_ok(ctx) then
		local x, y, sc, hits = fight.best_circle(hx, hy, units, 750, 1100, 0.5, ctx.focus)
		if x and (hits >= 4 or sc >= 3.8) then
			return hb.cast_pos(ts, x, y, ctx)
		end
	end
	if tor and hb.ready_ok(hero, tor, ctx) then
		local ok, cp, inst = hb.kk_aim_torrent(hero, ctx, tor, hx, hy, nil)
		if ok then return ok, cp, inst end
	end
	local tw = hb.find_ab(hero, {"kunkka_tidal_wave_dc", "kunkka_tidal_wave"}, allow_fn)
	if tw and not hb.kk_ship_pending(hero, ctx.tag) and not hb.kk_wave_blocked(hero) and hb.ready_ok(hero, tw, ctx) then
		local x, y, sc, hits = fight.best_line(hx, hy, units, 550, 1100, 700, 0.2, ctx.focus)
		if x and (hits >= 2 or sc >= 2.4) then
			return hb.cast_pos(tw, x, y, ctx)
		end
	end
	local xm = hb.find_ab(hero, {"kunkka_x_marks_the_spot_dc"}, allow_fn)
	if xm and hb.ready_ok(hero, xm, ctx) and fight.has_relic(hero, "sea_legs") then
		if hb.enemies_in(units, hx, hy, 700) >= 2 then
			return hb.cast_nt(xm, ctx)
		end
	end
	if ctx.hp < 0.40 then return hb.kk_tide(hero, ctx, allow_fn, hx, hy) end
	return false
end
