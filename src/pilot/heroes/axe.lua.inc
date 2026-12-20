hb.AXE_DRUM_MOD = "modifier_item_dark_carnival_relic_red_mist_war_drum_call"
hb.AXE_RAGE_MOD = "modifier_item_dark_carnival_relic_raging_rotor_frenzy"
function hb.axe_drum_running(hero, call, t)
	local s = hb.axe_drum
	if NPC.HasModifier(hero, hb.AXE_DRUM_MOD) then
		hb.axe_drum = {hero = hero, t = t, observed = true}
		return true
	end
	if not s or s.hero ~= hero or t < s.t then return false end
	if s.observed or t > s.expires then
		hb.axe_drum = nil
		return false
	end
	if not s.active and ((Ability.GetCooldown(call) or 0) > 0 or NPC.HasModifier(hero, "modifier_axe_berserkers_call_armor")
		or (t - s.t <= 1.1 and NPC.GetMana(hero) < s.mana - 45)) then s.active = true end
	if not s.active and t >= s.t + 0.65 then
		hb.axe_drum = nil
		return false
	end
	return true
end
function hb.axe_observe(hero, t)
	local r = hb.axe_rotor
	if r and (r.hero ~= hero or t < r.start or not fight.has_relic(hero, "raging_rotor")) then
		hb.axe_rotor, r = nil, nil
	end
	if NPC.HasModifier(hero, hb.AXE_RAGE_MOD) then
		if not (r and r.frenzy) then hb.axe_rotor = {hero = hero, start = t, frenzy = true} end
		return hb.axe_rotor
	end
	if not r then return nil end
	if r.frenzy or (r.until_t and t >= r.until_t) then
		hb.axe_rotor = nil
		return nil
	end
	if r.until_t then return r end
	local sent = r.pending
	if sent then
		local spent = r.mana - NPC.GetMana(hero)
		local m = NPC.GetModifier and NPC.GetModifier(hero, "modifier_item_dark_carnival_relic_raging_rotor")
		local stacks = m and Modifier and Modifier.GetStackCount and Modifier.GetStackCount(m)
		if (stacks and stacks == r.count + 1 and stacks ~= r.prev_stacks) or (spent >= r.cost * 0.68 and spent <= r.cost * 1.12) then
			r.count = r.count + 1
			r.pending = nil
			if r.count >= r.goal and sent - r.start < r.window then
				r.until_t = sent + r.duration
				return r
			end
		elseif t - sent >= 0.32 then
			r.pending = nil
		end
	end
	if t - r.start >= r.window and not r.pending then
		hb.axe_rotor = nil
		return nil
	end
	return r
end
function hb.axe_call(hero, call, ctx, drum)
	local bm = NPC.GetItem(hero, "item_blade_mail", true)
	if bm and ctx.allow_item and ctx.allow_item(bm) and ready(hero, bm) and not NPC.HasState(hero, MUTED)
		and not hb.has_mod(hero, "modifier_item_blade_mail_reflect")
		and Ability.CastNoTarget(bm, false, ctx.push == true, true, ctx.tag) ~= false then
		mark(bm)
	end
	local mana = NPC.GetMana(hero)
	local ok, cp, inst = hb.cast_nt(call, ctx)
	if ok and drum then
		local t = GameRules.GetGameTime()
		hb.axe_drum = {hero = hero, t = t, mana = mana,
			expires = t + (cp or 0.3) + hb.kv(hb.relic_item(hero, "red_mist_war_drum"), "active_duration", 7)}
	end
	return ok, cp, inst
end
function hb.axe_hunger_target(hero, ctx, ab, stew)
	local hx, hy = origin(hero)
	local rng = hb.ab_range(hero, ab, 600)
	local src = stew and hb.relic_item(hero, "bloody_stew")
	local radius = stew and hb.kv(src, "ally_heal_radius", 600) or 0
	local share = stew and hb.kv(src, "ally_heal_pct", 50) * 0.01 or 0
	local base = math.max(1, hb.kv(ab, "heal_per_second", 16) * hb.kv(ab, "duration", 9))
	local team = Entity.GetTeamNum(hero)
	local cands = {}
	local function add(a)
		if not Entity.IsAlive(a) or Entity.IsDormant(a) or NPC.IsIllusion(a) or Entity.GetTeamNum(a) ~= team
			or NPC.HasState(a, OUT_OF_GAME) then return end
		local x, y = origin(a)
		local d = dist(hx, hy, x, y)
		if d > rng + radius then return end
		local cap, hp = math.max(1, Entity.GetMaxHealth(a)), Entity.GetHealth(a)
		if hp <= 0 then return end
		cands[#cands + 1] = {a = a, x = x, y = y, hp = hp / cap, loss = math.max(0, cap - hp), d = d}
	end
	local function gain(b, fraction)
		if b.loss <= 0 then return 0 end
		return math.min(b.loss / base, fraction) * 0.19 + (1 - b.hp) * fraction
	end
	add(hero)
	if not fight.brawl then
		for _, a in ipairs(fight.heroes()) do
			if a ~= hero and Entities.Contains(a) then add(a) end
		end
	end
	local best, rank, covered
	for _, a in ipairs(cands) do
		if a.d <= rng and not NPC.HasModifier(a.a, "modifier_axe_battle_hunger_dc") then
			local near = hb.enemies_in(ctx.units, a.x, a.y, 590)
			local front = near > 0 and ((NPC.IsAttacking and NPC.IsAttacking(a.a)) or (a.a == hero and
				(near >= 2 or NPC.HasModifier(hero, hb.AXE_RAGE_MOD) or NPC.HasModifier(hero, hb.AXE_DRUM_MOD))))
			local score = gain(a, 1) + math.min(3, near) * 0.043
			if a.hp < 0.33 then score = score + 4 end
			if a.a == hero and a.hp < 0.75 and ctx.kiting and near >= 2 then score = score + 0.54 end
			local shared, n = 0, 0
			if stew then
				for _, b in ipairs(cands) do
					if a ~= b and b.loss > 0 and dist(a.x, a.y, b.x, b.y) <= radius then
						shared = shared + gain(b, share) + (b.hp < 0.33 and 1 or 0)
						n = n + 1
					end
				end
				score = score + shared + (front and 0.1 or 0)
			end
			if (a.hp < 0.65 or (stew and shared >= 0.26 and (near > 0 or a.loss > 0 or shared >= 1))
				or (a.a == hero and near > 0 and (a.hp < 0.88 or ctx.big or (a.hp < 0.96 and near >= 3))))
				and (not rank or score > rank) then best, rank, covered = a.a, score, n end
		end
	end
	return best, covered
end
function hb.axe_reserve(hero, allow_fn, ctx)
	local function soon(name, fallback)
		local ab = hb.find_ab(hero, {name}, allow_fn)
		if not ab or (Ability.GetCooldown(ab) or 0) > 2 then return 0 end
		local cost = Ability.GetManaCost(ab) or 0
		return cost > 0 and cost or fallback
	end
	local reserve = 0
	if not NPC.HasModifier(hero, "modifier_axe_battle_hunger_dc") and (ctx.hp < 0.85 or fight.has_relic(hero, "bloody_stew")) then
		reserve = soon("axe_battle_hunger_dc", 80)
	end
	return reserve + soon("axe_culling_blade_dc", 50)
end
function hb.axe_spin(hero, ctx, allow_fn, continuation)
	local t = GameRules.GetGameTime()
	local r = hb.axe_observe(hero, t)
	if r and (r.frenzy or r.until_t or r.pending) then return false end
	local started = r ~= nil and r.count > 0
	if not started and (continuation or ctx.dodge_only) then return false end
	if not fight.has_relic(hero, "raging_rotor") then return false end
	local e = hb.find_ab(hero, {"axe_counter_helix_dc", "axe_counter_helix"}, allow_fn)
	if not e or not hb.ready_ok(hero, e, ctx) then return false end
	local flags = hb.ab_beh(e)
	if not has(flags, B_NO_TARGET) or has(flags, B_PASSIVE) or has(flags, 128) or fight.cast_delay(e, 0) > 0.03 then return false end
	local hx, hy = origin(hero)
	local reach = hb.kv(e, "radius", 275) - 18
	local n, major = hb.h1_contact(ctx.units, hx, hy, reach, 0.06)
	local trapped = ctx.trapped == true or (ctx.kiting == true and n >= 3)
	if not started and ctx.kiting and not trapped then return false end
	if n == 0 or (not started and not (major or n >= 4 or (trapped and n >= 3))) then return false end
	local mp = NPC.GetMana(hero)
	if not started then
		local src = hb.relic_item(hero, "raging_rotor")
		r = {hero = hero, start = t, count = 0, goal = hb.kv(src, "trigger_casts", 5), window = hb.kv(src, "trigger_window", 2),
			duration = hb.kv(src, "frenzy_duration", 3), reserve = hb.axe_reserve(hero, allow_fn, ctx)}
		r.cost = Ability.GetManaCost(e) or 0
		if r.cost <= 0 then r.cost = hb.kv(src, "mana_cost", 60) end
	end
	if mp < (r.goal - r.count) * r.cost + r.reserve or t - r.start >= r.window then return false end
	local m = NPC.GetModifier and NPC.GetModifier(hero, "modifier_item_dark_carnival_relic_raging_rotor")
	local stacks = m and Modifier and Modifier.GetStackCount and Modifier.GetStackCount(m)
	local sent, cp, inst = hb.cast_nt(e, ctx)
	if sent then
		r.pending, r.mana, r.prev_stacks, r.reach = t, mp, stacks, reach
		hb.axe_rotor = r
		return true, cp, inst
	end
	return false
end
function hb.axe(hero, ctx, allow_fn)
	local hx, hy = origin(hero)
	local units = ctx.units
	local t = GameRules.GetGameTime()
	local rotor = hb.axe_observe(hero, t)
	if rotor and not rotor.frenzy and not rotor.until_t and (rotor.pending or rotor.count > 0) and t - rotor.start < rotor.window then
		local sent, cp, inst = hb.axe_spin(hero, ctx, allow_fn, true)
		if sent then return true, cp, inst end
		if rotor.pending or hb.h1_contact(units, hx, hy, rotor.reach or 257, 0.10) > 0 then return false end
	end
	if ctx.dodge_only then return false end
	local call = hb.find_ab(hero, {"axe_berserkers_call_dc", "axe_berserkers_call"}, allow_fn)
	local boss_room = false
	for i = 1, #units do
		if units[i].npc and NPC.IsBoss(units[i].npc) then boss_room = true; break end
	end
	local drum = call ~= nil and fight.has_relic(hero, "red_mist_war_drum")
	if call and (ctx.hp > 0.5 or not boss_room) and not (drum and hb.axe_drum_running(hero, call, t)) and hb.ready_ok(hero, call, ctx) then
		local rad = hb.radius(call, 315)
		local n_call, sc_call = fight.contact_targets(call, units, hx, hy, rad)
		local early = false
		if drum and not ctx.kiting then
			local approaching, big = hb.h1_contact(units, hx, hy, rad - 20, 0.58)
			early = approaching >= 2 or big
		end
		if early or n_call >= 3 or sc_call >= 3.0 or (n_call >= 1 and ctx.hp < 0.60) then
			return hb.axe_call(hero, call, ctx, drum)
		end
	end
	local hunger = hb.find_ab(hero, {"axe_battle_hunger_dc"}, allow_fn)
	if hunger and hb.ready_ok(hero, hunger, ctx) then
		local target = hb.axe_hunger_target(hero, ctx, hunger, fight.has_relic(hero, "bloody_stew"))
		if target then return hb.cast_tgt(hunger, target, ctx) end
	end
	if fight.has_relic(hero, "raging_rotor") then
		local sent, cp, inst = hb.axe_spin(hero, ctx, allow_fn, false)
		if sent then return true, cp, inst end
	else
		local helix = hb.find_ab(hero, {"axe_counter_helix_dc", "axe_counter_helix"}, allow_fn)
		if helix and hb.ready_ok(hero, helix, ctx) then
			local beh = hb.ab_beh(helix)
			if has(beh, B_NO_TARGET) and not has(beh, B_PASSIVE) then
				local n, major = hb.h1_contact(units, hx, hy, hb.kv(helix, "radius", 275) - 18, 0.06)
				local trapped = ctx.trapped == true or (ctx.kiting == true and n >= 3)
				if ctx.mana >= ((trapped or ctx.hp < 0.45) and 0.16 or 0.30)
					and (n >= 5 or (major and ctx.mana >= 0.35) or (trapped and n >= 3) or (ctx.hp < 0.5 and n >= 4)) then
					return hb.cast_nt(helix, ctx)
				end
			end
		end
	end
	local cull = hb.find_ab(hero, {"axe_culling_blade_dc", "axe_culling_blade"}, allow_fn)
	if cull and hb.ready_ok(hero, cull, ctx) and (fight.combat_health(hero, ctx.hp)) >= 0.38 then
		local rng = hb.ab_range(hero, cull, 550)
		local thresh = special(cull, {"kill_threshold", "damage"})
		if thresh <= 0 then thresh = 350 end
		for i = 1, #units do
			local u = units[i]
			if (u.big or u.hero) and u.hp <= thresh and dist(hx, hy, u.x, u.y) <= rng and not hb.unsafe(ctx, u.x, u.y) and fight.safe_dash(ctx, u.x, u.y) then
				return hb.cast_pos(cull, u.x, u.y, ctx)
			end
		end
		if not ctx.kiting then
			local x, y, sc, hits = fight.best_circle(hx, hy, units, 240, rng, 0.25, ctx.focus)
			if x and (hits >= 3 or (ctx.big and sc >= 3.0)) and not hb.unsafe(ctx, x, y) and fight.safe_dash(ctx, x, y) then
				return hb.cast_pos(cull, x, y, ctx)
			end
		end
	end
	return false
end
