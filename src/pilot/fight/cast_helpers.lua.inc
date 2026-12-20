function hb.cone_aim(targets)
	local best, n, score = nil, 0, 0
	local function aim(a)
		local hits, total, priority = 0, 0, false
		for _, p in ipairs(targets) do
			local delta = math.abs((p.a - a + math.pi) % (2 * math.pi) - math.pi)
			if delta <= p.half + 1e-6 then
				hits, total = hits + 1, total + p.weight - 0.18 * delta / p.half
				priority = priority or p.elite
			end
		end
		if (hits >= 2 or priority) and (hits > n or (hits == n and total > score)) then
			best, n, score = a, hits, total
		end
	end
	for _, p in ipairs(targets) do
		aim(p.a)
		aim(p.a - p.half)
		aim(p.a + p.half)
	end
	return best, n
end
function hb.blast_cone(ctx, hx, hy, units, range, narrow, wide, speed, near, delay)
	local targets = {}
	for _, u in ipairs(units) do
		if u.visible ~= false and not (u.decoy or u.immune or u.attack_only or u.prio_destroy) and (u.hp or 1) > 0 then
			local x, y = u.x - hx, u.y - hy
			local t = delay + math.sqrt(x * x + y * y) / speed
			x, y = x + (u.vx or 0) * t, y + (u.vy or 0) * t
			local d = math.sqrt(x * x + y * y)
			if d > 0 and d <= range then
				local width = narrow + (wide - narrow) * d / range
				local elite = fight.elite(u)
				targets[#targets + 1] = {a = math.atan(y, x), half = math.atan(width / d), elite = elite,
					weight = 1 + (elite and 2 or 0) + (d <= near and 0.6 or 0) + (ctx.focus and u.npc == ctx.focus.npc and 0.2 or 0)}
			end
		end
	end
	local best, n = hb.cone_aim(targets)
	if best then return hx + math.cos(best) * (range - 1), hy + math.sin(best) * (range - 1), n end
	return nil
end
function hb.radius(ab, default)
	local r = special(ab, {"radius", "aoe_radius", "damage_radius", "leap_radius"})
	return (r >= 80 and r <= 1600) and r or default
end
function hb.can_channel(ctx, clearance)
	if ctx.dodge_pending or ctx.dodge_only or ctx.kiting or ctx.trapped or ctx.spotlight or ctx.finale_volley then return false end
	if ctx.tag == "dc_selfplay" and not fight.brawl and rd.shared and rd.shared.dc_spotlight_active then return false end
	local x, y = origin(ctx.hero)
	local danger = ctx.danger_fn or (rd.shared and rd.shared.danger_at)
	if danger and (danger(x, y) or 0) > 0.25 then return false end
	clearance = clearance or 0
	for _, u in ipairs(ctx.units) do
		if dist(x, y, u.x, u.y) < clearance or dist(x, y, u.x + (u.vx or 0) * 0.45, u.y + (u.vy or 0) * 0.45) < clearance then
			return false
		end
	end
	return true
end
function hb.contact(ctx, radius, delay)
	local x, y = origin(ctx.hero)
	local n, elite = 0, false
	for _, u in ipairs(ctx.units) do
		if u.visible ~= false and not u.decoy and not u.attack_only and (u.hp or 1) > 0 then
			local r = radius + math.min(48, (u.hull or 0) * 0.5)
			if dist(x, y, u.x + (u.vx or 0) * delay, u.y + (u.vy or 0) * delay) <= r then
				n = n + 1
				if fight.elite(u) then elite = true end
			end
		end
	end
	return n, elite
end
function fight.contact_targets(ab, units, hx, hy, fallback)
	local r = special(ab, {"radius", "whirling_radius", "rebuke_radius"})
	if r < 100 or r > 1000 then r = fallback end
	local limit = (r - 18) ^ 2
	local lead = math.min(0.55, fight.cast_delay(ab, 0) + 0.06)
	local hits, score = {}, 0
	for _, u in ipairs(units) do
		if u.visible ~= false and not u.decoy and not u.attack_only then
			local dx, dy = u.x - hx, u.y - hy
			local px, py = dx + (u.vx or 0) * lead, dy + (u.vy or 0) * lead
			if dx * dx + dy * dy <= limit and px * px + py * py <= limit then
				hits[#hits + 1] = u
				score = score + (u.weight or 1)
			end
		end
	end
	return #hits, score, hits
end
function hb.active_zones(key, hero, t)
	hb.zones = hb.zones or {}
	local list = hb.zones[key]
	if not list or list.owner ~= hero then
		list = {owner = hero}
		hb.zones[key] = list
	end
	for i = #list, 1, -1 do
		if t < list[i].at or t >= list[i].expires then table.remove(list, i) end
	end
	return list
end
function hb.new_zone(key, ctx, radius, range, delay, spacing, minimum, weight, most_hits)
	local hx, hy = origin(ctx.hero)
	local list = hb.active_zones(key, ctx.hero, GameRules.GetGameTime())
	local function free(x, y)
		for _, p in ipairs(list) do
			if dist(x, y, p.x, p.y) < spacing then return false end
		end
		return true
	end
	local x, y, score, hits = fight.best_circle(hx, hy, ctx.units, radius, range, delay, ctx.focus)
	if not x or (hits < minimum and score < weight) then return nil end
	if free(x, y) then return x, y end
	local other = {}
	for _, u in ipairs(ctx.units) do
		if free(u.x + (u.vx or 0) * delay, u.y + (u.vy or 0) * delay) then other[#other + 1] = u end
	end
	if #other == 0 then return nil end
	x, y, score, hits = fight.best_circle(hx, hy, other, radius, range, delay, nil)
	if x and free(x, y) and (hits >= minimum or score >= weight) then return x, y end
	return nil
end
function hb.place(key, ab, x, y, ctx, duration, radius)
	local ok, cp, inst = hb.cast_pos(ab, x, y, ctx)
	if ok then
		local t = GameRules.GetGameTime()
		hb[key .. "_x"], hb[key .. "_y"], hb[key .. "_t"] = x, y, t
		if duration then
			local list = hb.active_zones(key, ctx.hero, t)
			if #list >= 8 then table.remove(list, 1) end
			list[#list + 1] = {x = x, y = y, at = t, expires = t + duration, radius = radius}
		end
	end
	return ok, cp, inst
end
function hb.line_hits(ctx, x, y, width, delay, speed)
	local hx, hy = origin(ctx.hero)
	local length = dist(hx, hy, x, y)
	if length < 1 then return 0 end
	local nx, ny = (x - hx) / length, (y - hy) / length
	local count, first, closest = 0, nil, math.huge
	for _, u in ipairs(ctx.units) do
		local dx, dy = u.x - hx, u.y - hy
		local sp = speed or 0
		local lead_t = math.min(1.5, delay + (sp > 0 and math.max(0, dx * nx + dy * ny) / sp or 0))
		dx, dy = dx + (u.vx or 0) * lead_t, dy + (u.vy or 0) * lead_t
		local along = dx * nx + dy * ny
		local radius = width + (u.hull or 0) * 0.5
		if along > 0 and along <= length + radius and math.abs(dx * ny - dy * nx) <= radius then
			count = count + 1
			if along < closest then first, closest = u, along end
		end
	end
	return count, first
end
function hb.cast_pos(ab, x, y, ctx)
	local cp = fight.cast_delay(ab, 0)
	if not cast_point(ab, x, y, ctx) then return false end
	return true, cp, false
end
function hb.cast_vec(ab, sx, sy, ex, ey, ctx)
	local cp = fight.cast_delay(ab, 0)
	if cast_vector(ab, sx, sy, ex, ey, ctx) then
		return true, cp, false
	end
	return false
end
fight.cast_vector = cast_vector
function hb.cast_vec_tgt(ab, tgt, ex, ey, ctx)
	local player = ctx.player or Players.GetLocal()
	if not player or not (tgt and Entities.Contains(tgt)) then return false end
	local cp = fight.cast_delay(ab, 0)
	local ep = Vector(ex, ey, Entity.GetAbsOrigin(ctx.hero).z)
	local push = ctx.push == true
	local v_ord = (Enum and Enum.UnitOrder and Enum.UnitOrder.DOTA_UNIT_ORDER_VECTOR_TARGET_POSITION) or 30
	local ok1, r1 = pcall(Player.PrepareUnitOrders, player, v_ord, nil, ep, ab,
		Enum.PlayerOrderIssuer.DOTA_ORDER_ISSUER_PASSED_UNIT_ONLY, ctx.hero, false, false, push, true, ctx.tag)
	if not ok1 or r1 == false then return false end
	local ok2, r2 = pcall(Player.PrepareUnitOrders, player, Enum.UnitOrder.DOTA_UNIT_ORDER_CAST_TARGET, tgt, Vector(0, 0, 0), ab,
		Enum.PlayerOrderIssuer.DOTA_ORDER_ISSUER_PASSED_UNIT_ONLY, ctx.hero, false, false, push, true, ctx.tag)
	if not ok2 or r2 == false then return false end
	mark(ab)
	return true, cp, false
end
fight.cast_vec_tgt = hb.cast_vec_tgt
hb.SKIP_AUTOCAST = {
	lina_dragon_slave = "off", hoodwink_acorn_shot = true, snapfire_firesnap_cookie = true, axe_culling_blade = true,
	marci_grapple = true, marci_grapple_throw = true, mars_spear = true, shredder_timber_chain = true,
	dawnbreaker_celestial_hammer = true, marci_rebound = true, marci_companion_run = true,
	techies_suicide = true, techies_suicide_launch = true,
}
function fight.ensure_autocasts(hero, ctx, allow_fn)
	if not hero or not Entities.Contains(hero) or not Entity.IsAlive(hero) or NPC.HasState(hero, SILENCED) then return false end
	local t = GameRules.GetGameTime()
	if t < hb.last_ac_t then hb.last_ac_t = -99 end
	if t - hb.last_ac_t < 1.0 then return false end
	if (ctx and ctx.mana or 1) < 0.12 then return false end
	hb.last_ac_t = t
	if not Ability.GetAutoCastState or not Ability.ToggleMod then return false end
	for i = 0, 9 do
		local ab = NPC.GetAbilityByIndex(hero, i)
		if hb.valid_ab(ab) and (Ability.GetLevel(ab) or 0) > 0 and not Ability.IsHidden(ab) then
			local beh = hb.ab_beh(ab)
			if type(B_AUTOCAST) == "number" and B_AUTOCAST > 0 and has(beh, B_AUTOCAST) then
				local ok_n, an = pcall(Ability.GetName, ab)
				local skip = ok_n and type(an) == "string" and hb.SKIP_AUTOCAST[(an:lower():gsub("_dc$", ""))]
				local ok_s, st = pcall(Ability.GetAutoCastState, ab)
				if skip then
					if skip == "off" and ok_s and st then
						pcall(Ability.ToggleMod, ab, false, ctx and ctx.push == true or false, true, (ctx and ctx.tag) or "dc_ac")
						log("autocast off", an)
						return true
					end
				elseif ok_s and not st and (not allow_fn or allow_fn(ab)) then
					pcall(Ability.ToggleMod, ab, false, ctx and ctx.push == true or false, true, (ctx and ctx.tag) or "dc_ac")
					return true
				end
			end
		end
	end
	return false
end
hb.channels = {
	crystal_maiden = "crystal_maiden_freezing_field",
	hoodwink = "hoodwink_sharpshooter",
	mirana = "mirana_starfall",
	snapfire = "snapfire_mortimer_kisses",
	windrunner = "windrunner_powershot",
	oracle = "oracle_fortunes_end",
}
function fight.check_channel_stop(hero, tag, push, danger_fn, allow_fn)
	if not hero or not Entities.Contains(hero) or not Entity.IsAlive(hero) then return false end
	if not NPC.IsChannellingAbility(hero) then return false end
	local key = (NPC.GetUnitName(hero) or ""):lower():gsub("^npc_dota_hero_", ""):gsub("_dc$", "")
	local name = hb.channels[key]
	if not name then return false end
	if allow_fn then
		local cab = NPC.GetAbility(hero, name .. "_dc")
		if not hb.valid_ab(cab) then cab = NPC.GetAbility(hero, name) end
		if hb.valid_ab(cab) and allow_fn(cab) == false then return false end
	end
	local t = GameRules.GetGameTime()
	if t < hb.chan_stop_t then hb.chan_stop_t = -99 end
	if t - hb.chan_stop_t < 0.12 then return false end
	local pos = Entity.GetAbsOrigin(hero)
	local hx, hy = pos.x, pos.y
	local hp = Entity.GetHealth(hero) / math.max(1, Entity.GetMaxHealth(hero))
	local in_hazard = danger_fn and (danger_fn(hx, hy) or 0) > 0
	local magic_imm = NPC.HasState(hero, MAGIC_IMMUNE)
	local hname = (NPC.GetUnitName(hero) or ""):lower()
	if hname:find("crystal_maiden", 1, true) then
		local stop_ab = NPC.GetAbility(hero, "crystal_maiden_freezing_field_stop_dc")
			or NPC.GetAbility(hero, "crystal_maiden_freezing_field_stop")
		if hb.valid_ab(stop_ab) and (not allow_fn or allow_fn(stop_ab)) and not Ability.IsHidden(stop_ab) and ready(hero, stop_ab) then
			local arctic = (t - (hb.arctic_ff_t or -99)) < 11.0 or hb.has_mod(hero, "modifier_item_dark_carnival_relic_arctic_coat")
			local units = fight.enemies(hero, pos, arctic and 1400 or 950)
			if in_hazard or (hp < 0.30 and not magic_imm) or (#units == 0) then
				Ability.CastNoTarget(stop_ab, false, push == true, true, tag or "dc_chan")
				mark(stop_ab)
				hb.chan_stop_t = t
				local why_cm = in_hazard and "опасность под ногами" or (#units == 0 and "нет врагов рядом" or "критически мало HP")
				log("chan_stop: CM freezing_field", why_cm)
				return true
			end
		end
		return false
	end
	if hname:find("hoodwink", 1, true) then
		local rel = NPC.GetAbility(hero, "hoodwink_sharpshooter_release")
		if hb.valid_ab(rel) and (not allow_fn or allow_fn(rel)) and not Ability.IsHidden(rel) and ready(hero, rel) then
			local units = fight.enemies(hero, pos, 340)
			local wm = NPC.GetModifier and NPC.GetModifier(hero, "modifier_hoodwink_sharpshooter_windup")
			local full = wm ~= nil and t - (Modifier.GetCreationTime(wm) or t) >= 3.0
			if in_hazard or hp < 0.34 or #units > 0 or full then
				Ability.CastNoTarget(rel, false, push == true, true, tag or "dc_chan")
				mark(rel)
				hb.chan_stop_t = t
				log("chan_stop: Hoodwink sharpshooter_release")
				return true
			end
		end
		return false
	end
	if hname:find("snapfire", 1, true) or hname:find("mirana", 1, true)
		or hname:find("windrunner", 1, true) or hname:find("oracle", 1, true) then
		local units = fight.enemies(hero, pos, 290)
		if in_hazard or (hp < 0.30 and not magic_imm) or (#units > 0 and hp < 0.50) then
			local player = Players.GetLocal()
			if player then
				Player.PrepareUnitOrders(player, Enum.UnitOrder.DOTA_UNIT_ORDER_STOP, nil, Vector(0, 0, 0), nil,
					Enum.PlayerOrderIssuer.DOTA_ORDER_ISSUER_PASSED_UNIT_ONLY, hero, false, false, push == true, true, tag or "dc_chan")
				hb.chan_stop_t = t
				log("chan_stop:", hname)
				return true
			end
		end
	end
	return false
end
function fight.micro_summons(hero, ctx)
	if fight.minions_enabled and not fight.minions_enabled() then return false end
	if not hero or not Entities.Contains(hero) or not Entity.IsAlive(hero) or not ctx or not ctx.units or #ctx.units == 0 then return false end
	local hname = (NPC.GetUnitName(hero) or ""):lower()
	if hname:find("arc_warden", 1, true) and hb.arc_warden_micro_clone then
		hb.arc_warden_micro_clone(hero, ctx)
	end
	return false
end
function fight.hero_brain_step(hero, ctx, allow_fn)
	if not hero or not Entities.Contains(hero) or not Entity.IsAlive(hero) or NPC.HasState(hero, SILENCED) or #ctx.units == 0 then
		return false, 0, false
	end
	local hname = (NPC.GetUnitName(hero) or ""):lower()
	local key = hname:gsub("^npc_dota_hero_", ""):gsub("_dc$", "")
	local fn = hb.DISPATCH[key]
	if not fn then return false, 0, false end
	fight.ensure_autocasts(hero, ctx, allow_fn)
	ctx._brain_declined = nil
	local fired, cp, inst = fn(hero, ctx, allow_fn)
	ctx._brain_declined = not fired
	if fired then
		return true, cp or 0.15, inst == true
	end
	return false, 0, false
end
do
	local prev_reset = fight._reset_brains
	fight._reset_brains = function()
		if prev_reset then prev_reset() end
		hb.reset()
	end
end
