local hw_fn = {}
function hw_fn.value(ab, key, default)
	local n = special(ab, {key})
	return n > 0 and n or default
end
function hw_fn.skill(hero, name, allow_fn)
	local id = "hoodwink_" .. name
	return hb.find_ab(hero, {id, id .. "_dc"}, allow_fn)
end
function hw_fn.impact(ab, d, speed)
	return (Ability.GetCastPoint(ab, false) or 0.2) + d / speed
end
function hw_fn.live(u)
	return u.npc and u.visible ~= false and not (u.decoy or u.immune or u.attack_only or u.prio_destroy)
		and (u.hp or 1) > 0 and Entity.IsAlive(u.npc) and not Entity.IsDormant(u.npc)
		and not NPC.HasState(u.npc, Enum.ModifierState.MODIFIER_STATE_INVULNERABLE)
end
function hw_fn.projected(u, delay)
	return u.x + (u.vx or 0) * delay, u.y + (u.vy or 0) * delay
end
function hw_fn.tree(x, y, z, r)
	local p = Vector(x, y, z)
	local function any(ok, list)
		if not ok or type(list) ~= "table" then return false end
		for _, tr in ipairs(list) do
			if Entity.IsEntity(tr) then
				local live = true
				if Tree and Tree.IsActive then
					local ok_a, active = pcall(Tree.IsActive, tr)
					live = ok_a and active
				end
				local o = live and Entity.GetAbsOrigin(tr)
				if o and (o.x - x) ^ 2 + (o.y - y) ^ 2 <= r * r then return true end
			end
		end
		return false
	end
	if Trees and Trees.InRadius and any(pcall(Trees.InRadius, p, r, true)) then return true end
	return TempTrees ~= nil and TempTrees.InRadius ~= nil and any(pcall(TempTrees.InRadius, p, r))
end
function hw_fn.doomed(s, u, t)
	local w = s and s.net
	if not w or t > w.finish or not w.kills[u.npc] then return false end
	if t > w.at + 0.28 then
		if not NPC.HasModifier(u.npc, "modifier_hoodwink_bushwhack_trap")
			and not NPC.HasModifier(u.npc, "modifier_hoodwink_bushwhack") then return false end
		local left = math.min(1, (w.finish - t + 0.25) / (w.finish - w.at - 0.12))
		if (u.hp or Entity.GetHealth(u.npc)) > w.kills[u.npc] * left then return false end
	end
	local x, y = hw_fn.projected(u, math.max(0, w.at - t))
	return dist(w.x, w.y, x, y) <= w.r + 30 and (u.hp or Entity.GetHealth(u.npc)) <= w.kills[u.npc]
end
function hw_fn.trap(hero, ctx, s, w, x, y, r, speed, t, planted)
	local hx, hy = origin(hero)
	local delay = hw_fn.impact(w, dist(hx, hy, x, y), speed)
	local duration = hw_fn.value(w, "debuff_duration", 1.2 + 0.2 * math.min(4, Ability.GetLevel(w)))
	local damage = hw_fn.value(w, "total_damage", 90 * math.min(4, Ability.GetLevel(w)))
	local kills, hits, lethal, important = {}, 0, 0, false
	for _, u in ipairs(ctx.units) do
		if hw_fn.live(u) and not hw_fn.doomed(s, u, t) then
			local px, py = hw_fn.projected(u, delay)
			if dist(px, py, x, y) <= r then
				hits = hits + 1
				important = important or fight.elite(u)
				local dealt = hb.magic_hit(hero, u, damage)
				local regen = NPC.GetHealthRegen and NPC.GetHealthRegen(u.npc) or 0
				local threshold = dealt - math.ceil(math.max(0, regen) * (delay + duration))
				if (u.hp or Entity.GetHealth(u.npc)) <= threshold then
					kills[u.npc], lethal = dealt, lethal + 1
				end
			end
		end
	end
	if hits == 0 or (hits == 1 and not (important or planted or ctx.kiting)) then return false end
	local ok, cp, inst = hb.cast_pos(w, x, y, ctx)
	if ok then
		s.tree = nil
		s.net = {x = x, y = y, r = r, at = t + delay, finish = t + delay + duration + 0.12, kills = kills}
		ctx.aim_log = string.format(" W hits=%d lethal=%d dmg=%d eta=%.2f", hits, lethal, damage, delay)
	end
	return ok, cp, inst
end
function hw_fn.acorn(hero, ctx, s, q, w, wr, r, t, net)
	local hx, hy = origin(hero)
	local range = hb.ab_range(hero, q, 750)
	local bounce = hw_fn.value(q, "bounce_range", 525)
	local speed = hw_fn.value(q, "projectile_speed", 2200)
	local interval = hw_fn.value(q, "bounce_delay", 0.1)
	local limit = hw_fn.value(q, "bounce_count", 4 + Ability.GetLevel(q))
	local combo = w and NPC.GetMana(hero) >= (Ability.GetManaCost(q) or 0) + (Ability.GetManaCost(w) or 0)
	local pick, best, ox, oy, pairs_count
	local candidates = {}
	for _, u in ipairs(ctx.units) do
		if dist(hx, hy, u.x, u.y) <= range + bounce + 100 and hw_fn.live(u) and not hw_fn.doomed(s, u, t) then
			candidates[#candidates + 1] = u
		end
	end
	for _, u in ipairs(candidates) do
		local d = dist(hx, hy, u.x, u.y)
		if d <= range then
			local delay = hw_fn.impact(q, d, speed)
			local x, y = hw_fn.projected(u, delay)
			local count, weight, sx, sy, group = 0, 0, x, y, 1
			for _, v in ipairs(candidates) do
				if v.npc ~= u.npc then
					local px, py = hw_fn.projected(v, delay + interval + dist(x, y, v.x, v.y) / speed)
					local gap = dist(x, y, px, py)
					if gap <= bounce then
						count = count + 1
						weight = weight + math.min(4, v.weight or 1) + 1 - gap / bounce
						if gap <= r * 1.6 then sx, sy, group = sx + px, sy + py, group + 1 end
					end
				end
			end
			if count >= 1 then
				local score = math.min(count, limit) * 20 + weight + math.min(4, u.weight or 1) - d / 1000
				if not best or score > best then
					best, pick, pairs_count = score, u, count
					ox, oy = sx / group, sy / group
				end
			end
		end
	end
	if not pick then return false end
	local point = (net or combo) and dist(hx, hy, ox, oy) <= range and (not combo or dist(hx, hy, ox, oy) <= wr)
	local ok, cp, inst
	if point or not has(hb.ab_beh(q), B_UNIT) then
		if not point then ox, oy = pick.x, pick.y end
		ok, cp, inst = hb.cast_pos(q, ox, oy, ctx)
		if ok and combo then
			local at = t + hw_fn.impact(q, dist(hx, hy, ox, oy), speed)
			s.tree = {x = ox, y = oy, at = at, expires = at + 1.25}
		end
	else
		ok, cp, inst = hb.cast_tgt(q, pick.npc, ctx)
	end
	if ok then ctx.aim_log = string.format(" Q neighbours=%d tree=%s", pairs_count, tostring(point)) end
	return ok, cp, inst
end
function hw_fn.captain(u)
	return fight.captain(u)
end
function hw_fn.certain(hero, ctx, ss, u, speed)
	if not fight.captain_prey(u) then return false end
	local hx, hy = origin(hero)
	local prep = (Ability.GetCastPoint(ss, false) or 0.2) + hw_fn.value(ss, "max_charge_time", 3)
	local eta = prep + dist(hx, hy, u.x, u.y) / speed
	local x, y = hw_fn.projected(u, eta)
	local ahead = hb.ahead(ctx, u, x, y, hw_fn.value(ss, "arrow_width", 125), prep, speed, fight.elite)
	local pierce = 1 - hw_fn.value(ss, "pierce_hero_damage_reduction_pct", 15) / 100
	return hb.magic_finish(hero, u, special(ss, {"max_damage"}) * pierce ^ ahead, eta)
end
function hw_fn.shoot(hero, ctx, s, ss, t, lens)
	if not hb.can_channel(ctx, 440) or ctx.hp < 0.48 then return false end
	local hx, hy = origin(hero)
	local range = hw_fn.value(ss, "arrow_range", 3000)
	local damage = hw_fn.value(ss, "max_damage", 550 + 325 * math.max(0, Ability.GetLevel(ss) - 1))
	local speed = hw_fn.value(ss, "arrow_speed", 2200)
	local best, pick
	for _, u in ipairs(ctx.units) do
		if hw_fn.live(u) and not hw_fn.doomed(s, u, t) and dist(hx, hy, u.x, u.y) <= range then
			local execute
			if ctx.captains_only then execute = hw_fn.certain(hero, ctx, ss, u, speed)
			else execute = lens and hw_fn.captain(u) and (u.hp or math.huge) <= hb.magic_hit(hero, u, damage) end
			if execute or (not ctx.captains_only and (u.big or u.hero) and precious_ok(ctx)) then
				local score = (execute and 100 or 0) + (u.weight or 1) - dist(hx, hy, u.x, u.y) / range
				if not best or score > best then best, pick = score, u end
			end
		end
	end
	local x, y
	if pick then
		x, y = hw_fn.projected(pick, math.min(1, 0.35 + dist(hx, hy, pick.x, pick.y) / speed))
	elseif not lens and #ctx.units >= 4 and precious_ok(ctx) then
		local survivors = {}
		for _, u in ipairs(ctx.units) do
			if hw_fn.live(u) and not hw_fn.doomed(s, u, t) then survivors[#survivors + 1] = u end
		end
		local ax, ay, _, hits = fight.best_line(hx, hy, survivors, hw_fn.value(ss, "arrow_width", 125) * 1.8, range, speed, 0.9, ctx.focus)
		if ax and hits >= 4 then x, y = ax, ay end
	end
	if not x then return false end
	local ok, cp, inst = hb.cast_pos(ss, x, y, ctx)
	if ok then
		local d = math.max(1, dist(hx, hy, x, y))
		local charge = hw_fn.value(ss, "max_charge_time", 3)
		local start = t + (cp or 0)
		s.released = nil
		s.shot = {at = t, tag = ctx.tag, pack = not pick, target = pick and pick.npc, expires = start + hw_fn.value(ss, "misfire_time", 5) + 0.4,
			start = start, charge = charge, full = start + charge, speed = speed, range = range, width = hw_fn.value(ss, "arrow_width", 125),
			damage = damage, base = hw_fn.value(ss, "base_power", 0.2), pierce = 1 - hw_fn.value(ss, "pierce_hero_damage_reduction_pct", 15) / 100,
			dx = (x - hx) / d, dy = (y - hy) / d, turns = 0, push = ctx.push == true,
			ability = ss, sure = ctx.captains_only == true}
	end
	return ok, cp, inst
end
function hw_fn.memory(hero, t)
	local s = hb.hw
	if not s or s.hero ~= hero or s.t > t then
		s = {hero = hero}
		hb.hw = s
	end
	s.t = t
	return s
end
function fight.finish_hoodwink(hero, ctx)
	local ss = hw_fn.skill(hero, "sharpshooter")
	if not ss or not hb.ready_ok(hero, ss, ctx) then return false end
	local t = GameRules.GetGameTime()
	return hw_fn.shoot(hero, ctx, hw_fn.memory(hero, t), ss, t, true)
end
function hb.hoodwink(hero, ctx, allow_fn)
	fight.i3_ctx(ctx)
	local t = GameRules.GetGameTime()
	local s = hw_fn.memory(hero, t)
	local hx, hy = origin(hero)
	local units = ctx.units
	local calt = fight.has_relic(hero, "conifer_caltrops")
	local scurry = hw_fn.skill(hero, "scurry", allow_fn)
	local running = NPC.HasModifier(hero, "modifier_hoodwink_scurry_active")
	local can_run = scurry and not running and not ctx.charging and hb.ready_ok(hero, scurry, ctx)
		and not ctx.no_dash and not ctx.exit_rush and not NPC.HasState(hero, Enum.ModifierState.MODIFIER_STATE_ROOTED)
	if can_run and (ctx.kiting or ctx.trapped or ctx.hp < 0.55) and hb.enemies_in(units, hx, hy, 650) > 0 then
		return hb.cast_nt(scurry, ctx)
	end
	if ctx.dodge_only or ctx.dodge_pending then return false end
	local net = fight.has_relic(hero, "bandits_net")
	local w = hw_fn.skill(hero, "bushwhack", allow_fn)
	local q = hw_fn.skill(hero, "acorn_shot", allow_fn)
	local w_ready = w and hb.ready_ok(hero, w, ctx)
	local wr = w_ready and hb.ab_range(hero, w, 1000)
	local radius = w_ready and hw_fn.value(w, "trap_radius", 275) or 275
	local speed = w_ready and hw_fn.value(w, "projectile_speed", 1200)
	local a = s.tree
	if a and t > a.expires then
		s.tree = nil
		a = nil
	end
	if w_ready then
		local z = Entity.GetAbsOrigin(hero).z
		if a and t >= a.at and dist(hx, hy, a.x, a.y) <= wr
			and (net or hw_fn.tree(a.x, a.y, z, radius) or (not (TempTrees and TempTrees.InRadius) and t >= a.at + 0.08)) then
			local ok, cp, inst = hw_fn.trap(hero, ctx, s, w, a.x, a.y, radius, speed, t, true)
			if ok then return ok, cp, inst end
		end
		if not a or t > a.at + 0.2 then
			local delay = hw_fn.impact(w, math.min(wr, 550), speed)
			local x, y, _, n = fight.best_circle(hx, hy, units, radius, wr, delay, ctx.focus, true)
			if x and n >= 1 then
				local anchor = net or hw_fn.tree(x, y, z, radius)
				if not anchor and n >= 2 then
					for i = 1, math.min(6, #units) do
						local px, py = hw_fn.projected(units[i], delay)
						local gap = dist(x, y, px, py)
						if gap > 30 and gap <= radius and dist(hx, hy, px, py) <= wr
							and hb.future_hits(units, px, py, radius, delay) >= n and hw_fn.tree(px, py, z, radius) then
							x, y, anchor = px, py, true
							break
						end
					end
				end
				if anchor then
					local ok, cp, inst = hw_fn.trap(hero, ctx, s, w, x, y, radius, speed, t, false)
					if ok then return ok, cp, inst end
				end
			end
		end
	end
	if s.net and t > s.net.finish then s.net = nil end
	local targets, near = 0, 0
	for _, u in ipairs(units) do
		if hw_fn.live(u) and not hw_fn.doomed(s, u, t) then
			targets = targets + 1
			if dist(hx, hy, u.x, u.y) <= 500 then near = near + 1 end
		end
	end
	if targets == 0 then return false end
	if can_run and calt and near > 0 and q and Ability.GetLevel(q) > 0 and not a then
		return hb.cast_nt(scurry, ctx)
	end
	if a and w_ready and t <= a.at + 0.2 then return false end
	local ss = not ctx.charging and hw_fn.skill(hero, "sharpshooter", allow_fn)
	local lens = ss and fight.has_relic(hero, "squirrel_scope")
	local can_shoot = ss and hb.ready_ok(hero, ss, ctx) and not ctx.exit_rush and not (running and calt)
	if can_shoot and lens then
		local ok, cp, inst = hw_fn.shoot(hero, ctx, s, ss, t, true)
		if ok then return ok, cp, inst end
	end
	local boom = hw_fn.skill(hero, "hunters_boomerang", allow_fn)
	if boom and hb.ready_ok(hero, boom, ctx) and not (calt and running) then
		local rng = hb.ab_range(hero, boom, 1100)
		local x, y, sc, hits = fight.best_line(hx, hy, units, hw_fn.value(boom, "radius", 150), rng, hw_fn.value(boom, "speed", 900), 0.2, ctx.focus)
		if x and (hits >= 2 or sc >= 2.2 or ctx.big) then return hb.cast_pos(boom, x, y, ctx) end
	end
	if targets >= 2 and q and hb.ready_ok(hero, q, ctx) and not (a and w_ready) then
		local ok, cp, inst = hw_fn.acorn(hero, ctx, s, q, w_ready and w, wr, radius, t, net)
		if ok then return ok, cp, inst end
	end
	if ctx.charging then return false end
	if can_run and not calt and hb.enemies_in(units, hx, hy, 350) > 0 then return hb.cast_nt(scurry, ctx) end
	local dec = hw_fn.skill(hero, "decoy", allow_fn)
	if dec and hb.ready_ok(hero, dec, ctx) and (ctx.kiting or near >= 2) then return hb.cast_nt(dec, ctx) end
	if can_shoot and not lens then return hw_fn.shoot(hero, ctx, s, ss, t, false) end
	return false
end
function hw_fn.prey(hero, pos, shot, units, t)
	local rows = {}
	for _, u in ipairs(units) do
		local eta = math.max(0, shot.full - t) + dist(pos.x, pos.y, u.x, u.y) / shot.speed
		if hw_fn.live(u) and (u.npc == shot.target or (fight.captain_prey(u) and hb.magic_finish(hero, u, shot.damage, eta))) then
			rows[#rows + 1] = u
		end
	end
	local n = shot.target
	return (#rows > 0 or (n and Entities.Contains(n) and Entity.IsAlive(n))) and rows or nil
end
function hw_fn.aim(hero, pos, shot, units, t)
	local best, pick, x, y
	local remaining = math.min(0.55, math.max(0, shot.full - t))
	for _, u in ipairs(units) do
		if hw_fn.live(u) and not hw_fn.doomed(hb.hw, u, t) then
			local px, py = u.x, u.y
			for _ = 1, 2 do
				px, py = hw_fn.projected(u, remaining + dist(pos.x, pos.y, px, py) / shot.speed)
			end
			local d = dist(pos.x, pos.y, px, py)
			if d > 10 and d <= shot.range then
				local dx, dy = (px - pos.x) / d, (py - pos.y) / d
				local dot = dx * shot.dx + dy * shot.dy
				local score = (u.npc == shot.target and 10 or 0) + (fight.elite(u) and 5 or 0) + dot * 3 - d / shot.range
				if not best or score > best then
					best, pick, x, y = score, u, px, py
				end
			end
		end
	end
	if shot.pack and pick then
		local candidates = {}
		for _, u in ipairs(units) do
			if hw_fn.live(u) and not hw_fn.doomed(hb.hw, u, t) then
				local ax, ay = u.x - pos.x, u.y - pos.y
				if ax * shot.dx + ay * shot.dy > 0 and math.abs(ax * shot.dy - ay * shot.dx) < shot.width * 3 then
					candidates[#candidates + 1] = u
				end
			end
		end
		if #candidates >= 2 then
			local ax, ay, _, count = fight.best_line(pos.x, pos.y, candidates, shot.width * 1.8, shot.range, shot.speed, remaining)
			if ax and count >= 2 then
				x, y = ax, ay
				local nearest = math.huge
				for _, u in ipairs(candidates) do
					local px, py = hw_fn.projected(u, math.min(1.2, remaining + dist(pos.x, pos.y, u.x, u.y) / shot.speed))
					local gap = dist(x, y, px, py)
					if gap < nearest then pick, nearest = u, gap end
				end
			end
		end
	end
	if not pick then return end
	local d = math.max(1, dist(pos.x, pos.y, x, y))
	local dx, dy = (x - pos.x) / d, (y - pos.y) / d
	local changed = shot.target ~= pick.npc
	shot.target = pick.npc
	local cross = math.abs(shot.dx * dy - shot.dy * dx)
	if not changed and shot.dx * dx + shot.dy * dy > 0 and cross * d < math.min(30, shot.width * 0.18)
		and not shot.restore then return end
	local player = Players.GetLocal()
	if player and Player.PrepareUnitOrders(player, Enum.UnitOrder.DOTA_UNIT_ORDER_MOVE_TO_POSITION, nil,
		Vector(x, y, pos.z), nil, Enum.PlayerOrderIssuer.DOTA_ORDER_ISSUER_PASSED_UNIT_ONLY, hero,
		false, false, shot.push, true, shot.tag) ~= false then
		shot.dx, shot.dy, shot.restore = dx, dy, nil
		shot.turns = shot.turns + 1
	end
end
function hw_fn.enough(hero, pos, shot, units, t)
	if not shot.target or t - shot.start < 0.10 then return false end
	local rot = Entity.GetRotation(hero)
	local f = rot and rot:GetForward()
	if not f then return false end
	local len = math.sqrt(f.x * f.x + f.y * f.y)
	if len < 0.01 then return false end
	local dx, dy = f.x / len, f.y / len
	local hits = {}
	for _, u in ipairs(units) do
		if hw_fn.live(u) and not hw_fn.doomed(hb.hw, u, t) then
			local px, py = u.x - pos.x, u.y - pos.y
			local along = px * dx + py * dy
			local flight = math.max(0, along) / shot.speed + 0.05
			px, py = px + (u.vx or 0) * flight, py + (u.vy or 0) * flight
			along = px * dx + py * dy
			if along > 0 and along <= shot.range and math.abs(px * dy - py * dx) <= shot.width - 10 then
				hits[#hits + 1] = {u = u, d = along, flight = flight}
			end
		end
	end
	table.sort(hits, function(p, q) return p.d < q.d end)
	local power = math.max(shot.base, math.min(1, (t - shot.start) / shot.charge))
	local raw = shot.damage * power
	local found, all, important = false, true, false
	for _, hit in ipairs(hits) do
		local u = hit.u
		local cap = hw_fn.captain(u)
		local major = cap or u.hero or u.big
		local regen = NPC.GetHealthRegen and NPC.GetHealthRegen(u.npc) or 0
		local hp = math.max(u.hp or 0, Entity.GetHealth(u.npc)) + math.max(0, regen) * hit.flight + hb.barriers(u.npc, true)
		local lethal = hb.magic_hit(hero, u, raw * (major and 1 or 0.5)) >= math.ceil(hp)
		if u.npc == shot.target then
			found = lethal
			important = major
		end
		all = all and lethal
		if cap then raw = raw * shot.pierce end
	end
	return found and (important or all)
end
function hb.hoodwink_release(hero, pos, t, tag, push, in_hazard, hp, reason)
	local rel = hw_fn.skill(hero, "sharpshooter_release")
	if not hb.valid_ab(rel) or Ability.IsHidden(rel) or not ready(hero, rel) then return false end
	local s = hb.hw
	local shot = s and s.hero == hero and s.shot
	if not reason and not in_hazard and hp >= 0.34
		and ((shot and shot.sure) or #fight.enemies(hero, pos, 340) == 0) then return false end
	if Ability.CastNoTarget(rel, false, push == true, true, tag or "dc_chan") == false then return false end
	mark(rel)
	hb.chan_stop_t = t
	if shot then
		s.shot = nil
		s.released = {tag = shot.tag, t = t}
		log(string.format("HW release=%s elapsed=%.2f max=%.2f turns=%d",
			reason or "danger", t - shot.start, shot.charge, shot.turns))
	end
	return true
end
function fight.hw_evade(hero, t, tag)
	local s = hb.hw
	if not s or s.hero ~= hero then return false end
	local shot, release = s.shot, s.released
	local active = shot and shot.tag == tag and t >= shot.at and t <= shot.expires
	local pending = release and release.tag == tag and t >= release.t and t - release.t < 0.6
	if not active and not pending then return false end
	local winding = NPC.HasModifier(hero, "modifier_hoodwink_sharpshooter_windup")
	local rel = hw_fn.skill(hero, "sharpshooter_release")
	local visible = hb.valid_ab(rel) and not Ability.IsHidden(rel)
	if pending and not active then
		if not winding and not visible then
			s.released = nil
			return false
		end
		if t - release.t < 0.11 then return true end
	end
	if active and hb.hoodwink_release(hero, Entity.GetAbsOrigin(hero), t, tag, false, true, 0, "dodge") then return true end
	if not (winding or visible or (active and t < shot.start + 0.12)) then
		s.shot = nil
		return false
	end
	local player = Players.GetLocal()
	if player and Player.PrepareUnitOrders(player, Enum.UnitOrder.DOTA_UNIT_ORDER_STOP, nil, Vector(0, 0, 0), nil,
		Enum.PlayerOrderIssuer.DOTA_ORDER_ISSUER_PASSED_UNIT_ONLY, hero, false, false, false, true, tag) ~= false then
		s.shot, s.released = nil, nil
		log("HW stop for dodge")
		return true
	end
	return false
end
function fight.hw_charge(hero, t, tag, allow_fn, danger)
	local s = hb.hw
	local shot = s and s.shot
	if not shot or s.hero ~= hero or shot.tag ~= tag then return false end
	if t < shot.at or t > shot.expires or not Entity.IsAlive(hero) then
		s.shot = nil
		return false
	end
	local rel = hw_fn.skill(hero, "sharpshooter_release")
	if not hb.valid_ab(rel) or Ability.IsHidden(rel) then
		if shot.seen or (t > shot.at + (shot.sure and 1.2 or 0.65) and not Ability.IsInAbilityPhase(shot.ability)
			and not NPC.HasModifier(hero, "modifier_hoodwink_sharpshooter_windup")) then
			s.shot = nil
			return false
		end
		return true
	end
	if not shot.seen then
		shot.seen = true
		local m = NPC.GetModifier(hero, "modifier_hoodwink_sharpshooter_windup")
		local born = m and Modifier.GetCreationTime(m)
		if born and born >= shot.at - 0.05 and born <= t then
			shot.start, shot.full = born, born + shot.charge
		end
	end
	local pos = Entity.GetAbsOrigin(hero)
	if t < (shot.poll or 0) and (shot.sure or t < shot.full) then return true end
	local units, prey
	if shot.sure then
		units = fight.enemies(hero, pos, shot.range + 100)
		prey = hw_fn.prey(hero, pos, shot, units, t)
		if not prey then
			s.shot = nil
			return false
		end
		if shot.poll and t - shot.poll > 0.25 then shot.restore, shot.turn_until = true, t + 0.4 end
	end
	if t >= shot.full and (not prey or (#prey > 0 and t >= (shot.turn_until or 0))) then
		hb.hoodwink_release(hero, pos, t, tag, shot.push, false, 1, "full")
		return true
	end
	shot.poll = t + 0.075
	local hp = Entity.GetHealth(hero) / math.max(1, Entity.GetMaxHealth(hero))
	local unsafe = danger and (danger(pos.x, pos.y) or 0) > 0
	if hb.hoodwink_release(hero, pos, t, tag, shot.push, unsafe, hp) then return true end
	if unsafe or hp < 0.34 or t < (shot.next_cast or 0) or NPC.IsStunned(hero)
		or NPC.HasState(hero, SILENCED) then return true end
	units = units or fight.enemies(hero, pos, shot.range + 100)
	hw_fn.aim(hero, pos, shot, prey or units, t)
	if hw_fn.enough(hero, pos, shot, units, t) then
		hb.hoodwink_release(hero, pos, t, tag, shot.push, false, 1, "lethal")
		return true
	end
	if shot.full - t < 0.45 then return true end
	local close, valid, focus, best = 0, {}, nil, -math.huge
	local reach = fight.engage_radius.hoodwink or 700
	for _, u in ipairs(units) do
		local d = dist(pos.x, pos.y, u.x, u.y)
		if d <= 1350 then
			close = close + 1
			if u.visible ~= false and not u.decoy and not u.attack_only and (u.hp or 1) > 0 then
				valid[#valid + 1] = u
				local px, py = u.x - pos.x + (u.vx or 0) * 0.25, u.y - pos.y + (u.vy or 0) * 0.25
				local near = d <= reach and px * px + py * py <= (reach + 60) ^ 2
				local score = (u.weight or 1) + (u.hero and 2 or 0) + (near and 3 or 0) + (u.npc == shot.target and 0.65 or 0) - d / reach
				if score > best then best, focus = score, u end
			end
		end
	end
	if close > 0 then
		local ctx = fight.context(hero, valid, focus, tag, false)
		if not ctx.near_count then fight.engagement(ctx) end
		ctx.charging, ctx.push, ctx.max_cast_point = true, shot.push, shot.full - t - 0.2
		local ok, cp = hb.hoodwink(hero, ctx, allow_fn)
		if ok then
			shot.next_cast = t + (cp or 0.2) + 0.08
			shot.restore = true
			log("HW during R", ctx.aim_log or "")
		end
	end
	return true
end
