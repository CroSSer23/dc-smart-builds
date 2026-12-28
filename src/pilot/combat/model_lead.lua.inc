PILOT.MODEL_SURE = 0.35

function PILOT.model_mind(hero, units, t)
	local casts, walks = ui.model_casts and ui.model_casts:Get(), ui.model_walks and ui.model_walks:Get()
	if not (casts or walks) then return end
	local brain = PILOT.brain((hero_key(hero):gsub("_dc$", "")), t)
	if not brain then return end
	local seen = run.model_seen
	if not seen or seen.hero ~= hero or seen.brain ~= brain or t < seen.at then
		seen = {hero = hero, brain = brain, tally = seen and seen.hero == hero and t >= seen.at and seen.tally or nil, at = t - 1, cd = {}, cast = {}, hp = {}}
		run.model_seen = seen
	end
	if seen.retry and t < seen.retry then return end
	if t - seen.at < 0.199999 and seen.casts == casts and seen.walks == walks then return seen end
	PILOT.model_count(seen, t)
	seen.at, seen.casts, seen.walks, seen.want, seen.way, seen.odds = t, casts, walks, nil, nil, nil
	local ok, err = pcall(function()
		local look = PILOT.model_look(hero, units, t, brain)
		if not look then return end
		if casts then
			local z = PILOT.net.cast(brain.cast, look)
			seen.want, seen.odds = {}, {}
			for i = 1, 4 do seen.want[i], seen.odds[i] = z[i] > brain.limit[i], 1 / (1 + math.exp(-z[i])) end
		end
		if walks then seen.way = PILOT.net.walk(brain.walk, look) end
	end)
	if not ok then
		PILOT.model_fault = tostring(err)
		seen.want, seen.way, seen.odds, seen.wait, seen.sample = nil, nil, nil, nil, nil
		seen.retry = t + 5
		log("model paused for 5s", PILOT.model_fault)
	else
		seen.retry, PILOT.model_fault = nil, nil
	end
	return seen
end

PILOT.MODEL_STARTS = {
	arc_warden_flux = true, axe_battle_hunger = true,
	crystal_maiden_crystal_nova = true, crystal_maiden_frostbite = true, dawnbreaker_celestial_hammer = true, dazzle_poison_touch = true,
	gyrocopter_rocket_barrage = true, gyrocopter_flak_cannon = true,
	hoodwink_acorn_shot = true, keeper_of_the_light_blinding_light = true, kez_talon_toss = true,
	lina_dragon_slave = true, lina_laguna_blade = true, mars_spear = true,
	mirana_starfall = true, muerta_the_calling = true, muerta_pierce_the_veil = true,
	snapfire_lil_shredder = true, spirit_breaker_bulldoze = true, techies_sticky_bomb = true,
	troll_warlord_whirling_axes_melee = true, troll_warlord_whirling_axes_ranged = true, troll_warlord_battle_trance = true,
	venomancer_venomous_gale = true, venomancer_plague_ward = true, venomancer_noxious_plague = true,
}

function PILOT.model_first(hero, ctx, order)
	local m = ctx.mind
	ctx.lead = nil
	if not m then return order end
	local since = m.held.since or {}
	m.held.since = since
	local best, top
	for name, i in pairs(m.slot) do
		if not m.want[i] or since[i] and (m.t < since[i].last or m.t - since[i].last > 0.5) then since[i] = nil end
		if m.want[i] then
			since[i] = since[i] or {from = m.t}
			since[i].last = m.t
			local ab = PILOT.MODEL_STARTS[name] and m.t - since[i].from >= 0.3 and (NPC.GetAbility(hero, name) or NPC.GetAbility(hero, name .. "_dc"))
			if ab and (Ability.GetLevel(ab) or 0) > 0 and (Ability.GetCooldown(ab) or 0) <= 0 and (Ability.GetBehavior(ab, false) or 0) & 128 == 0
				and not (name == "mirana_starfall" and fight.has_relic(hero, "starcallers_sight")) and not (ctx.formation and fight.tactical_spells[name]) and (not top or m.odds[i] > top) then best, top = ab, m.odds[i] end
		end
	end
	if not best or (ctx.hp or 1) < 0.5 or (ctx.mana or 0) < 0.2 or ctx.kiting or ctx.dodge_only or ctx.dodge_pending or ctx.exit_rush or ctx.free_window
		or ctx.wheels or m.t < (shared.cog_until or 0) then return order end
	ctx.lead = best
	return PILOT.net.join({best}, order)
end

function PILOT.model_count(seen, t)
	local n = seen.tally or {all = 0, led = 0, same = 0, steps = 0, casts = 0, said = t}
	seen.tally = n
	n.all = n.all + 1
	local walked, cast = run.model_walked, run.model_cast
	if walked and t >= walked and t - walked < 0.25 or cast and t >= cast.t and t - cast.t < 0.25 then
		n.led = n.led + 1
	elseif PILOT.model_same(run, t) then
		n.same = n.same + 1
	end
	if t - n.said >= 30 then
		n.said = t
		log("model total", string.format("led %d%% agreed %d%% steps %d casts %d", n.led * 100 // n.all, n.same * 100 // n.all, n.steps, n.casts))
	end
end

function PILOT.model_same(r, t)
	local view = r.model_view
	if not view or view.led or t < view.t or t - view.t > 0.5 then return false end
	return r.task == "fight" and (view.why == "stand" or view.why == "strike")
end
shared.model_same = PILOT.model_same

function PILOT.model_tell(target, why, pos, t)
	local seen = run.model_seen
	if not seen or t - seen.at > 0.5 then return end
	local best, share = PILOT.model_heading(seen)
	local word = share and "stand" or nil
	if best then
		word = "side"
		if target then
			local side = PILOT.net.side[best]
			local dx, dy = target.x - pos.x, target.y - pos.y
			local c = (dx * side[1] + dy * side[2]) / math.max(1, math.sqrt(dx * dx + dy * dy))
			word = c > 0.7 and "to" or c < -0.5 and "away" or "side"
		end
	end
	local old = run.model_view
	local led = why == nil
	local from = old and old.led and led and t - old.t < 0.5
	if led and not from then seen.tally.steps = seen.tally.steps + 1 end
	run.model_view = {t = t, word = word, share = share, why = why, led = led}
	if (not old or old.why ~= why or old.word ~= word) and t - (seen.told or -99) >= (led and not from and 0 or 0.5) then
		seen.told = t
		log("model", led and "leads" or "waits", word or "-", string.format("%.0f%%", (share or 0) * 100), why or "")
	end
end

function PILOT.model_heading(seen)
	local way = seen and seen.way
	if not way then return end
	local top, sum = -math.huge, 0
	for i = 1, 17 do top = math.max(top, way[i]) end
	local p = {}
	for i = 1, 17 do p[i] = math.exp(way[i] - top); sum = sum + p[i] end
	if way[17] == top then return nil, p[17] / sum end
	local best, share, near = 1, 0, {}
	for i = 1, 16 do
		local s = (p[i] + p[(i - 2) % 16 + 1] + p[i % 16 + 1]) / sum
		near[i] = s
		if s > share then best, share = i, s end
	end
	return best, share, near
end

function PILOT.model_flees(hero, units, target, pos, t)
	local best, share = PILOT.model_heading(PILOT.model_mind(hero, units, t))
	if not best or not target or share < 0.5 then return false end
	local side = PILOT.net.side[best]
	local dx, dy = target.x - pos.x, target.y - pos.y
	return (dx * side[1] + dy * side[2]) / math.max(1, math.sqrt(dx * dx + dy * dy)) < -0.5
end

function PILOT.model_lead(hero, units, target, reach, ready, pos, t, hp, careful)
	local best, share, near = PILOT.model_heading(PILOT.model_mind(hero, units, t))
	if not best then return nil, nil, share and "stand" or "silent" end
	if share < PILOT.MODEL_SURE then return nil, nil, "unsure" end
	local hx, hy = pos.x, pos.y
	local inside, away = false, false
	if target then
		local dx, dy = target.x - hx, target.y - hy
		local d = math.max(1, math.sqrt(dx * dx + dy * dy))
		inside = d <= reach + (target.hull or 24)
		local side = PILOT.net.side[best]
		local toward = (dx * side[1] + dy * side[2]) / d
		away = toward < -0.5
		local strike = inside or not away or (hp or 1) >= 0.45
		if careful then strike = inside or d <= reach + (target.hull or 24) + 260 and toward > 0.7 end
		if ready and strike then return nil, nil, "strike" end
	end
	local led = run.model_led
	if not led or t < led.last or t - led.last > 1 or led.shot ~= run.last_shot then
		led = {from = t, last = t, shot = run.last_shot}
		run.model_led = led
	end
	if t - led.from > 4 then
		led.last = t
		return nil, nil, "long"
	end
	if target and not inside and not away and not clear_line(pos, Vector(target.x, target.y, pos.z)) then
		led.last = t
		return nil, nil, "far"
	end
	local here = spot.point_hazard(hx, hy, t)
	local calm = math.max(0.25, here + 0.01)
	local room
	for _, turn in ipairs({0, 1, -1, 2, -2, 3, -3}) do
		local i = (best - 1 + turn) % 16 + 1
		if math.abs(turn) < 2 or near[i] >= share * 0.3 then
			local side = PILOT.net.side[i]
			for _, step in ipairs(inside and not away and {120} or {260, 130}) do
				local x, y = hx + side[1] * step, hy + side[2] * step
				if (not inside or away or math.sqrt((x-target.x)^2 + (y-target.y)^2) <= reach + (target.hull or 24)) and walkable(x, y, pos.z, hx, hy, t) and clear_line(pos, Vector(x, y, pos.z))
					and spot.point_hazard(x, y, t) < 0.25 and spot.point_hazard((hx + x) / 2, (hy + y) / 2, t) < calm then
					local cost = closed_cost(x, y, pos.z)
					if cost >= 2 then room = room or closed_cost(hx, hy, pos.z) end
					if cost < 2 or cost <= room + 0.3 then
						led.last = t
						return x, y
					end
				end
			end
		end
	end
	if here >= 0.8 then return nil, nil, "hazard" end
	return nil, nil, "wall"
end
shared.model_fault = function() return PILOT.model_fault end

