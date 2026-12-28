function hb.tech_afford(mana, cap, ab, risk, valuable)
	if not mana then return true end
	local cost = math.max(0, Ability.GetManaCost(ab) or 0)
	if cost == 0 then return true end
	local reserve = valuable and 0.12 or 0.27
	if risk < 0.42 then reserve = reserve + 0.07 end
	return mana - cost >= cap * reserve
end
function hb.tech_viable(u, t, eta)
	return fight.volley_target(u) and fight.expected_health(u, Entity.GetHealth(u.npc), t, eta) > 0
end
function hb.tech_danger(ctx, x, y)
	local danger = ctx.danger_fn or __require("assets.dc_shared").danger_at
	return danger and (danger(x, y) or 0) or 0
end
function hb.tech_tazer(hero, ctx, ab, t, risk, coil)
	local hx, hy = origin(hero)
	local beh = hb.ab_beh(ab)
	local range = hb.ab_range(hero, ab, 600)
	local radius = hb.kv(ab, "explosion_radius", 400)
	if coil then radius = math.max(radius, 600) end
	local danger, elite = hb.contact(ctx, 390, 0.12)
	local close = danger >= 2 or (danger >= 1 and (elite or risk < 0.72 or ctx.kiting))
	local target, urgent
	if has(beh, B_UNIT) then
		local ally = hb.aw_aid_target(hero, ctx, range, 0.68, false)
		if ally and ally ~= hero then
			local ax, ay = origin(ally)
			if hb.future_hits(ctx.units, ax, ay, 430, 0.20) > 0 then
				target, urgent = ally, Entity.GetHealth(ally) / math.max(1, Entity.GetMaxHealth(ally)) < 0.40
			end
		end
		if close and (risk < 0.43 or (not urgent and (ctx.trapped or ctx.kiting or not target))) then
			target, urgent = hero, true
		end
	end
	if not urgent and (has(beh, B_POINT) or coil) then
		local x, y, _, n = fight.best_circle(hx, hy, ctx.units, radius - 45, range, 0.70, ctx.focus, true)
		if x and (n >= 2 or (ctx.focus and fight.elite(ctx.focus) and dist(x, y, ctx.focus.x, ctx.focus.y) < radius)) then
			local ok, cp, inst = hb.cast_pos(ab, x, y, ctx)
			if ok then hb.tazer_buff = {hero = hero, at = t, ground = true} end
			return ok, cp, inst
		end
	end
	if not target and has(beh, B_UNIT) then
		local front = hb.best_ally(hero, range, "frontline", ctx.units)
		if front then
			local ax, ay = origin(front)
			if hb.future_hits(ctx.units, ax, ay, 390, 0.22) >= 2 then target = front end
		end
		if not target and danger > 0 then target = hero end
	end
	local ok, cp, inst
	if target then
		ok, cp, inst = hb.cast_tgt(ab, target, ctx)
	elseif has(beh, B_NO_TARGET) and close then
		ok, cp, inst = hb.cast_nt(ab, ctx)
		target = hero
	end
	if ok then
		local level = math.min(4, math.max(1, Ability.GetLevel(ab)))
		hb.tazer_buff = {hero = hero, at = t, target = target, radius = radius, duration = hb.kv(ab, "duration", 6),
			source = ab, damage = hb.kv(ab, "damage", 10 + 50 * level)}
	end
	return ok, cp, inst
end
function hb.tech_stop(hero, ctx, t, allow_fn)
	local buff = hb.tazer_buff
	if not buff then return end
	if buff.hero ~= hero or t < buff.at or (buff.duration and t - buff.at >= buff.duration) then
		hb.tazer_buff = nil
		return
	end
	if buff.ground or t - buff.at < 0.1
		or (allow_fn and (not hb.valid_ab(buff.source) or allow_fn(buff.source) == false)) then return end
	local tgt = buff.target
	if not tgt or not Entities.Contains(tgt) or not Entity.IsAlive(tgt) then return end
	local hp = Entity.GetHealth(tgt) / math.max(1, Entity.GetMaxHealth(tgt))
	local x, y = origin(tgt)
	local victims, kills = 0, 0
	for _, u in ipairs(ctx.units) do
		if hb.tech_viable(u, t, 0.1) and dist(x, y, u.x, u.y) <= buff.radius - 10
			and dist(x, y, u.x + (u.vx or 0) * 0.1, u.y + (u.vy or 0) * 0.1) <= buff.radius - 10 then
			victims = victims + 1
			if hb.magic_finish(hero, u, buff.damage, 0.1) then kills = kills + 1 end
		end
	end
	if kills == 0 and (hp > 0.45 or victims < 2) then return end
	local stop = hb.find_ab(hero, {"techies_reactive_tazer_stop_dc", "techies_reactive_tazer_stop"}, allow_fn)
	if not stop or not hb.ready_ok(hero, stop, ctx) then return end
	local ok, cp, inst = hb.cast_nt(stop, ctx)
	if ok then
		hb.tazer_buff = nil
		ctx.aim_log = string.format(" Tazer hits=%d lethal=%d raw=%.0f", victims, kills, buff.damage)
	end
	return ok, cp, inst
end
function hb.tech_flight(hero, t)
	local p = hb.techies_flight
	if not p then return nil end
	if p.hero ~= hero or t < p.at or t > p.land + 0.12 then
		hb.techies_flight = nil
		return nil
	end
	return p
end
function hb.tech_sticky(hero, ctx, ab, risk, mana, cap, t)
	local hx, hy = origin(hero)
	local range = hb.ab_range(hero, ab, 1000)
	local bonus = fight.has_relic(hero, "cluster_charge") or fight.has_relic(hero, "caustic_finale")
	local splash = hb.kv(ab, "explosion_radius", 350)
	local jump = hb.tech_flight(hero, t)
	if jump and jump.exit then return end
	local eta = jump and math.max(0, jump.land - t) or 0
	local delay = hb.kv(ab, "countdown", 1.5) + (Ability.GetCastPoint(ab, false) or 0)
	local valid, focus = {}, nil
	for _, u in ipairs(ctx.units) do
		if hb.tech_viable(u, t, delay) and not (jump and dist(jump.x, jump.y, u.x + (u.vx or 0) * eta, u.y + (u.vy or 0) * eta)
			<= jump.radius and hb.magic_finish(hero, u, jump.raw, eta)) then
			valid[#valid + 1] = u
			if u == ctx.focus then focus = u end
		end
	end
	if #valid == 0 then return end
	local x, y, _, n = fight.best_circle(hx, hy, valid, hb.radius(ab, 300), range, 0.38, focus, bonus)
	if not x then return end
	local future = hb.future_hits(valid, x, y, splash, 0.90)
	local major = focus and fight.elite(focus) and dist(focus.x, focus.y, x, y) <= splash
	if n < 1 or not hb.tech_afford(mana, cap, ab, risk, major or math.max(n, future) >= 2) then return end
	ctx.aim_log = string.format(" Sticky alive=%d rejected=%d jump=%s", #valid, #ctx.units - #valid, tostring(jump ~= nil))
	return hb.cast_pos(ab, x, y, ctx)
end
function hb.tech_mines(hero, ctx, ab, risk, mana, cap)
	if ctx.last_hit then return end
	local hx, hy = origin(hero)
	local radius = hb.radius(ab, 500)
	local arm = hb.kv(ab, "activation_delay", 1)
	local range = hb.ab_range(hero, ab, 450)
	local spacing = hb.kv(ab, "placement_radius", 350) + 5
	local x, y = hb.new_zone("mine", ctx, radius - 32, range, arm, spacing, 1, math.huge)
	if not x then return end
	if fight.has_relic(hero, "bombastic_ordnance") and dist(hx, hy, x, y) < 115 then
		local f = ctx.focus or ctx.units[1]
		if not f then return end
		local dx, dy = f.x - hx, f.y - hy
		local d = math.sqrt(dx * dx + dy * dy)
		if d < 1 or range < 160 then return end
		x, y = hx + dx * 160 / d, hy + dy * 160 / d
		for _, p in ipairs(hb.active_zones("mine", hero, GameRules.GetGameTime())) do
			if dist(p.x, p.y, x, y) < spacing then return end
		end
	end
	local n = hb.future_hits(ctx.units, x, y, radius - 24, arm)
	local focus = ctx.focus
	local major = focus and fight.elite(focus) and dist(x, y, focus.x + (focus.vx or 0) * arm, focus.y + (focus.vy or 0) * arm) < radius
	if n < 1 or (n < 2 and not major) or not hb.tech_afford(mana, cap, ab, risk, major or n >= 3) then return end
	local count = Ability.GetCurrentCharges and Ability.GetCurrentCharges(ab)
	if count == 1 and not major and n < 3 and not ctx.trapped then return end
	return hb.place("mine", ab, x, y, ctx, 6)
end
function fight.note_spawn(npc)
	if not npc or not Entity.IsNPC(npc) or NPC.IsHero(npc) then return end
	local t = GameRules.GetGameTime()
	local list = hb.spawns or {}
	hb.spawns = list
	while list[1] and (#list >= 64 or t < list[1].t or t - list[1].t > 2.5) do table.remove(list, 1) end
	local ok, p = pcall(Entity.GetAbsOrigin, npc)
	local known = ok and p and (p.x ~= 0 or p.y ~= 0)
	list[#list + 1] = {npc = npc, t = t, x = known and p.x or nil, y = known and p.y or nil}
end
function hb.tech_spawn_mine(hero, ctx, ab, risk, mana, cap, t)
	if not hb.spawns then return end
	local alive, fresh = {}, {}
	for _, u in ipairs(ctx.units) do
		if not (u.hero or u.decoy or u.attack_only or u.prio_destroy) and (u.hp or 1) > 0 then alive[u.npc] = u end
	end
	for _, s in ipairs(hb.spawns) do
		local u = alive[s.npc]
		if u and t >= s.t and t - s.t <= 2.5 then
			if not s.x and t - s.t <= 0.5 then s.x, s.y = u.x, u.y end
			if s.x then
				fresh[#fresh + 1] = s
				alive[s.npc] = nil
			end
		end
	end
	if #fresh < 2 or ctx.last_hit or ctx.boss_fight or ctx.exit_rush
		or (Ability.GetCurrentCharges and Ability.GetCurrentCharges(ab) or 0) < 2 or not hb.tech_afford(mana, cap, ab, risk, false) then return end
	local hx, hy = origin(hero)
	local range, spacing = hb.ab_range(hero, ab, 450), hb.kv(ab, "placement_radius", 350) + 5
	local zones = hb.active_zones("mine", hero, t)
	local gap = fight.has_relic(hero, "bombastic_ordnance") and 115 or 0
	local best, spot = 1, nil
	for _, s in ipairs(fresh) do
		local d = dist(hx, hy, s.x, s.y)
		local free, n = d <= range and d >= gap, 0
		for _, z in ipairs(zones) do
			if dist(z.x, z.y, s.x, s.y) < spacing then free = false end
		end
		for _, o in ipairs(fresh) do
			if dist(o.x, o.y, s.x, s.y) <= 150 then n = n + 1 end
		end
		if free and n > best then best, spot = n, s end
	end
	if not spot then return end
	local ok, cp, inst = hb.place("mine", ab, spot.x, spot.y, ctx, 6)
	if ok then ctx.aim_log = string.format(" mine on spawn point (%.0f,%.0f) spawned=%d", spot.x, spot.y, best) end
	return ok, cp, inst
end
function hb.tech_jump(hero, ctx, ab, x, y, t, lead, exit)
	local ok, cp, inst = hb.cast_pos(ab, x, y, ctx)
	if ok then
		hb.medic_windup_t = t
		hb.techies_flight = {hero = hero, at = t, land = t + lead, x = x, y = y, exit = exit, ab = ab,
			radius = hb.radius(ab, 400), raw = hb.kv(ab, "damage", 100 + 100 * math.min(4, Ability.GetLevel(ab)))}
	end
	return ok, cp, inst
end
function hb.tech_launch(hero, ctx, ab, t)
	local ok, cp, inst = hb.cast_nt(ab, ctx)
	local p = ok and hb.tech_flight(hero, t)
	if p then
		p.land = t + hb.kv(p.ab, "duration", 0.75)
		p.launched = true
	end
	return ok, cp, inst
end
function fight.techies_depart(hero, goal, t, tag, allow_fn, check)
	local ab = hb.find_ab(hero, {"techies_suicide_dc", "techies_suicide"}, allow_fn)
	if not ab or hb.tech_flight(hero, t) then return end
	local ctx = fight.context(hero, {}, nil, tag, false)
	if not hb.ready_ok(hero, ab, ctx) then return end
	local risk, mana, cap = fight.combat_health(hero, ctx.hp)
	if risk < 0.44 or not hb.tech_afford(mana, cap, ab, risk, true) then return end
	local pos = Entity.GetAbsOrigin(hero)
	local len = (goal - pos):Length2D()
	local range = hb.ab_range(hero, ab, 1000)
	local medic = fight.has_relic(hero, "medic_spring")
	if medic then range = math.max(range, 1400 + (NPC.GetCastRangeBonus(hero) or 0)) end
	local cp = Ability.GetCastPoint(ab, false) or 1
	local lead = (medic and math.min(cp, 0.35) or cp) + hb.kv(ab, "duration", 0.75)
	local speed = math.max(1, NPC.GetMoveSpeed(hero) or 300)
	local turn = 0.16
	if NPC.GetTimeToFacePosition then
		local ok, a = pcall(NPC.GetTimeToFacePosition, hero, goal)
		if ok and type(a) == "number" and a >= 0 then turn = a end
	end
	local max = math.min(range - 24, len)
	for i = 0, 3 do
		local distance = max - 100 * i
		local gain = distance / speed - lead - turn
		if distance < 400 or gain < 0.20 then break end
		local x, y = pos.x + (goal.x - pos.x) * distance / len, pos.y + (goal.y - pos.y) * distance / len
		if check(pos, Vector(x, y, pos.z), turn + lead, turn + cp) then
			if hb.tech_jump(hero, ctx, ab, x, y, t, lead + turn, true) then return lead + turn, gain, cp end
			return
		end
	end
end
function fight.techies_traveling(hero, t, tag, allow_fn)
	local p = hb.tech_flight(hero, t)
	if not p or not p.exit or t >= p.land then return false end
	if not p.launched and t >= p.at + 0.35 then
		local launch = hb.find_ab(hero, {"techies_suicide_launch_dc", "techies_suicide_launch"}, allow_fn)
		local ctx = fight.context(hero, {}, nil, tag, false)
		if launch and hb.ready_ok(hero, launch, ctx) then hb.tech_launch(hero, ctx, launch, t) end
	end
	return true
end
function hb.tech_blast(hero, ctx, ab, risk, mana, cap, t)
	if ctx.exit_rush or ctx.reserve_jump or ctx.no_dash or ctx.dodge_pending or ctx.dodge_only or risk < 0.46 then return end
	local hx, hy = origin(hero)
	local radius = hb.radius(ab, 400)
	local medic = fight.has_relic(hero, "medic_spring")
	local range = hb.ab_range(hero, ab, 1000)
	if medic then range = math.max(range, 1400 + (NPC.GetCastRangeBonus(hero) or 0)) end
	local prep = math.max(0, Ability.GetCastPoint(ab, false) or 1)
	local lead = hb.kv(ab, "duration", 0.75) + (medic and math.min(prep, 0.35) or prep)
	local x, y, _, n = fight.best_circle(hx, hy, ctx.units, radius - 24, range, lead, ctx.focus, true, lead)
	local rescue = false
	if medic then
		local ally = hb.aw_aid_target(hero, ctx, range, 0.52, false)
		if ally and ally ~= hero then
			local ax, ay = origin(ally)
			local around = hb.future_hits(ctx.units, ax, ay, radius - 40, lead)
			if around > 0 and fight.safe_dash(ctx, ax, ay) and not hb.unsafe(ctx, ax, ay) then
				x, y, n, rescue = ax, ay, around, true
			end
		end
	end
	if not x or not hb.tech_afford(mana, cap, ab, risk, rescue or n >= 3) then return end
	if not rescue and (ctx.kiting or risk < 0.60 or n < 3) then return end
	if hb.tech_danger(ctx, hx, hy) > 0.25 then return end
	if not fight.safe_dash(ctx, x, y, false, lead) or hb.unsafe(ctx, x, y) then return end
	return hb.tech_jump(hero, ctx, ab, x, y, t, lead, false)
end
function hb.tech_detonate(hero, ctx, t, allow_fn)
	local p = hb.tmad
	if not p then return end
	if p.hero ~= hero or t < p.at or t > p.at + 90 then
		hb.tmad = nil
		return
	end
	if t < p.at + p.cp or ctx.dodge_pending or ctx.dodge_only or ctx.exit_rush then return end
	local button = hb.find_ab(hero, {"techies_focused_detonate_dc", "techies_focused_detonate"}, allow_fn)
	if not button or not hb.ready_ok(hero, button, ctx) or (Ability.GetCooldown(button) or 0) > 0.03 then return end
	if allow_fn and (not hb.valid_ab(p.source) or allow_fn(p.source) == false) then return end
	local hits, kills, major = 0, 0, false
	for _, u in ipairs(ctx.units) do
		if hb.tech_viable(u, t, p.delay) and dist(p.x, p.y, u.x + (u.vx or 0) * p.delay, u.y + (u.vy or 0) * p.delay) <= p.radius then
			hits = hits + 1
			if fight.elite(u) then major = true end
			if hb.magic_finish(hero, u, p.raw, p.delay) then kills = kills + 1 end
		end
	end
	if hits < 2 and not major and kills == 0 then return end
	local ok, cp, inst = hb.cast_nt(button, ctx)
	if ok then
		ctx.aim_log = string.format(" MAD detonate (%.0f,%.0f) hits=%d lethal=%d", p.x, p.y, hits, kills)
		hb.tmad = nil
	end
	return ok, cp, inst
end
function hb.tech_mad(hero, ctx, ab, risk, mana, cap, t)
	if ctx.dodge_pending or ctx.dodge_only or ctx.exit_rush or ctx.kiting or ctx.trapped
		or risk < 0.56 or not has(hb.ab_beh(ab), B_POINT) or not hb.ready_ok(hero, ab, ctx) then return end
	local cp = math.max(0.7, Ability.GetCastPoint(ab, false) or 1)
	local p = hb.tmad
	if (ctx.max_cast_point and cp > ctx.max_cast_point) or (p and p.hero == hero and t >= p.at and t < p.at + p.cp + 0.35) then return end
	local hx, hy = origin(hero)
	if hb.tech_danger(ctx, hx, hy) > 0.1 or hb.contact(ctx, 250, 0.28) > 0 or hb.unsafe(ctx, hx, hy)
		or not hb.tech_afford(mana, cap, ab, risk, true) then return end
	local delay = hb.kv(ab, "explosion_delay", 1.5)
	local lead = math.max(cp, 1) + delay
	local r = math.max(50, hb.radius(ab, 400) - 36)
	local range = hb.ab_range(hero, ab, 450)
	local valid, focus = {}, nil
	for _, u in ipairs(ctx.units) do
		if hb.tech_viable(u, t, lead) then
			valid[#valid + 1] = u
			if u == ctx.focus then focus = u end
		end
	end
	local x, y = fight.best_circle(hx, hy, valid, r, range, lead, focus, false, lead)
	if not x or dist(hx, hy, x, y) > range then return end
	local raw = hb.kv(ab, "current_damage", hb.kv(ab, "base_damage", 50)
		+ (NPC.GetMaxMana(hero) or 0) * hb.kv(ab, "max_mana_pct_as_damage", 40) / 100)
	local hits, important = 0, false
	for _, u in ipairs(valid) do
		if dist(x, y, u.x + (u.vx or 0) * lead, u.y + (u.vy or 0) * lead) <= r then
			hits = hits + 1
			if fight.elite(u) and (u.hp or 0) > 500 then important = true end
		end
	end
	if hits < 2 and not important then return end
	local ok, cast, inst = hb.cast_pos(ab, x, y, ctx)
	if ok then
		hb.tmad = {hero = hero, source = ab, at = t, cp = cp, x = x, y = y, delay = delay, radius = r, raw = raw}
		ctx.aim_log = string.format(" MAD plant (%.0f,%.0f) hits=%d delay=%.2f", x, y, hits, delay)
	end
	return ok, cast, inst
end
function hb.techies(hero, ctx, allow_fn)
	local hx, hy = origin(hero)
	local t = GameRules.GetGameTime()
	local risk, mana, cap = fight.combat_health(hero, ctx.hp)
	local launch = hb.find_ab(hero, {"techies_suicide_launch_dc", "techies_suicide_launch"}, allow_fn)
	if launch and hb.ready_ok(hero, launch, ctx) then
		local mw = hb.medic_windup_t or -99
		if t < mw or t - mw >= 0.35 or risk < 0.55 then return hb.tech_launch(hero, ctx, launch, t) end
		return false
	end
	local ok, cp, inst = hb.tech_stop(hero, ctx, t, allow_fn)
	if ok then return ok, cp, inst end
	ok, cp, inst = hb.tech_detonate(hero, ctx, t, allow_fn)
	if ok then return ok, cp, inst end
	local tz = hb.find_ab(hero, {"techies_reactive_tazer_dc", "techies_reactive_tazer"}, allow_fn)
	if tz and hb.ready_ok(hero, tz, ctx) then
		ok, cp, inst = hb.tech_tazer(hero, ctx, tz, t, risk, fight.has_relic(hero, "spare_coil"))
		if ok then return ok, cp, inst end
	end
	local bomb = hb.find_ab(hero, {"techies_mutually_assured_destruction_dc", "techies_mutually_assured_destruction"}, allow_fn)
	if bomb then
		ok, cp, inst = hb.tech_mad(hero, ctx, bomb, risk, mana, cap, t)
		if ok then return ok, cp, inst end
	end
	local sb = hb.find_ab(hero, {"techies_sticky_bomb"}, allow_fn)
	if sb and hb.ready_ok(hero, sb, ctx) then
		ok, cp, inst = hb.tech_sticky(hero, ctx, sb, risk, mana, cap, t)
		if ok then return ok, cp, inst end
	end
	local lm = hb.find_ab(hero, {"techies_land_mines", "techies_land_mines_dc"}, allow_fn)
	if lm and hb.ready_ok(hero, lm, ctx) then
		ok, cp, inst = hb.tech_mines(hero, ctx, lm, risk, mana, cap)
		if ok == nil then ok, cp, inst = hb.tech_spawn_mine(hero, ctx, lm, risk, mana, cap, t) end
		if ok then return ok, cp, inst end
	end
	local sign = hb.find_ab(hero, {"techies_minefield_sign_dc"}, allow_fn)
	if sign and hb.ready_ok(hero, sign, ctx) and risk >= 0.58 and hb.can_channel(ctx, 230) then
		local n, elite = hb.contact(ctx, hb.kv(sign, "aura_radius", 650) - 55, 0.75)
		if n >= 3 or (elite and n >= 1) then return hb.cast_pos(sign, hx, hy, ctx) end
	end
	local bo = hb.find_ab(hero, {"techies_suicide", "techies_suicide_dc"}, allow_fn)
	if bo and hb.ready_ok(hero, bo, ctx) then
		ok, cp, inst = hb.tech_blast(hero, ctx, bo, risk, mana, cap, t)
		if ok then return ok, cp, inst end
	end
	return false
end
