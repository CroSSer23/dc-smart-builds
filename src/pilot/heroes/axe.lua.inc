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
function hb.axe_spinning(r, t)
	return r and t >= r.start and (r.frenzy or (r.until_t and t < r.until_t)
		or (not r.single and t - r.start < r.window and (r.pending ~= nil or r.count > 0)))
end
function fight.save_axe_call(hero, bm, ctx)
	local call = hb.find_ab(hero, {"axe_berserkers_call_dc", "axe_berserkers_call"}, ctx.allow_spell)
	return call and hb.ready_ok(hero, call, ctx)
		and fight.order_mana(hero, ctx) < (Ability.GetManaCost(bm) or 0) + (Ability.GetManaCost(call) or 0)
end
function hb.axe_call(hero, call, ctx, drum)
	local bm = NPC.GetItem(hero, "item_blade_mail", true)
	if ctx.items_enabled ~= false and bm and (not ctx.allow_item or ctx.allow_item(bm)) and ready(hero, bm, ctx) and not NPC.HasState(hero, MUTED)
		and fight.order_mana(hero, ctx) >= (Ability.GetManaCost(bm) or 0) + (Ability.GetManaCost(call) or 0)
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
function hb.axe_helix_heal(hero, ctx, hunger)
	local e = hb.find_ab(hero, {"axe_counter_helix_dc", "axe_counter_helix"})
	if not e then return 0 end
	local x, y = origin(hero)
	local radius = hb.radius(e, 275)
	local delay = Ability.GetCastPoint(hunger, false) or 0.3
	local t = GameRules.GetGameTime()
	local damage = hb.kv(e, "damage", 100)
	local n, total = 0, 0
	for _, u in ipairs(ctx.units) do
		if dist(x, y, u.x + (u.vx or 0) * delay, u.y + (u.vy or 0) * delay) <= radius and fight.volley_target(u, false) then
			local hp = fight.expected_health(u, Entity.GetHealth(u.npc), t, delay)
			if hp > 0 then n, total = n + 1, total + math.min(hp, damage) end
		end
	end
	if n < 3 then return 0 end
	return total * hb.kv(hunger, "lifesteal_percent", 13) * 0.01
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
		if a.d <= rng and not NPC.HasModifier(a.a, "modifier_axe_battle_hunger_dc") and fight.can_heal(a.a) then
			local near = hb.enemies_in(ctx.units, a.x, a.y, 590)
			local front = near > 0 and ((NPC.IsAttacking and NPC.IsAttacking(a.a)) or (a.a == hero and
				(near >= 2 or NPC.HasModifier(hero, hb.AXE_RAGE_MOD) or NPC.HasModifier(hero, hb.AXE_DRUM_MOD))))
			local heal = a.a == hero and near >= 3 and hb.axe_helix_heal(hero, ctx, ab) or 0
			local sustain = heal > 0 and (a.hp < 0.96 or NPC.HasModifier(hero, "modifier_axe_berserkers_call_armor")
				or NPC.HasModifier(hero, hb.AXE_DRUM_MOD) or NPC.HasModifier(hero, hb.AXE_RAGE_MOD))
			local score = gain(a, 1) + math.min(3, near) * 0.043
			if sustain then score = score + math.min(0.55, heal / base) end
			if a.hp < 0.33 then score = score + 4 end
			if a.a == hero and a.hp < 0.75 and (ctx.kiting or ctx.trapped or ctx.exit_rush) and near >= 2 then score = score + 0.54 end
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
			if (sustain or a.hp < 0.65 or (stew and shared >= 0.26 and (near > 0 or a.loss > 0 or shared >= 1))
				or (a.a == hero and near > 0 and (a.hp < 0.88 or (a.hp < 0.96 and near >= 3))))
				and (not rank or score > rank) then best, rank, covered = a.a, score, n end
		end
	end
	return best, covered
end
function hb.axe_reserve(hero, allow_fn, ctx)
	local function soon(name, fallback)
		local ab = hb.find_ab(hero, {name}, allow_fn)
		if not ab or Ability.GetLevel(ab) <= 0 or Ability.IsHidden(ab) or (Ability.GetCooldown(ab) or 0) > 2 then return 0 end
		local cost = Ability.GetManaCost(ab) or 0
		return cost > 0 and cost or fallback
	end
	local reserve = 0
	if not NPC.HasModifier(hero, "modifier_axe_battle_hunger_dc") and (ctx.hp < 0.85 or fight.has_relic(hero, "bloody_stew")) then
		reserve = soon("axe_battle_hunger_dc", 80)
	end
	return reserve + soon("axe_culling_blade_dc", 50)
end
function hb.axe_spin(hero, ctx, allow_fn, continuation, before_cost)
	local t = GameRules.GetGameTime()
	local r = hb.axe_observe(hero, t)
	if r and (r.frenzy or r.until_t or r.pending) then return false end
	if r and r.single and t - r.start < 0.65 then return false end
	local started = r and not r.single and r.count > 0
	if not started and (continuation or ctx.dodge_pending or ctx.dodge_only or ctx.exit_rush) then return false end
	if not fight.has_relic(hero, "raging_rotor") then return false end
	local e = hb.find_ab(hero, {"axe_counter_helix_dc", "axe_counter_helix"}, allow_fn)
	if not e then return false end
	local reach = hb.radius(e, 275) - 18
	local n, major = hb.contact(ctx, reach, 0.06)
	if n == 0 or (not started and not (major or n >= 3 or (ctx.trapped and n >= 2))) then return false end
	if not started and ctx.kiting and not ctx.trapped and ctx.hp >= 0.5 and n < 3 then return false end
	local flags = hb.ab_beh(e)
	local cp = Ability.GetCastPoint(e, false) or Ability.GetCastPoint(e, true) or 0
	if not has(flags, B_NO_TARGET) or has(flags, 128) or cp > 0.03 then return false end
	if not hb.ready_ok(hero, e, ctx) then return false end
	local mp = NPC.GetMana(hero)
	if not started then
		local src = hb.relic_item(hero, "raging_rotor")
		r = {hero = hero, start = t, count = 0, goal = hb.kv(src, "trigger_casts", 5), window = hb.kv(src, "trigger_window", 2),
			duration = hb.kv(src, "frenzy_duration", 3), reserve = hb.axe_reserve(hero, allow_fn, ctx)}
		r.cost = Ability.GetManaCost(e) or 0
		if r.cost <= 0 then r.cost = hb.kv(src, "mana_cost", 60) end
	end
	if t - r.start >= r.window or mp < r.cost then return false end
	local remaining = (r.goal - r.count) * r.cost
	if not started and n >= 3 and not major and ctx.hp >= 0.85 and not ctx.boss_fight and not ctx.trapped
		and not fight.has_relic(hero, "bloody_stew") and mp >= remaining then r.reserve = 0 end
	if before_cost and (major or n < 3 or mp < remaining + r.reserve or mp >= remaining + r.reserve + before_cost) then return false end
	if mp < remaining + r.reserve then
		if started or n < 3 or mp < r.cost + r.reserve or (NPC.GetMaxMana(hero) >= r.goal * r.cost + r.reserve
			and not ctx.trapped and ctx.hp >= 0.45) then return false end
		local call = hb.find_ab(hero, {"axe_berserkers_call_dc", "axe_berserkers_call"}, allow_fn)
		if call and (Ability.GetCooldown(call) or 0) <= 0.55 and mp < r.cost + (Ability.GetManaCost(call) or 0) + r.reserve then return false end
		r.single = true
	end
	local m = NPC.GetModifier and NPC.GetModifier(hero, "modifier_item_dark_carnival_relic_raging_rotor")
	local stacks = m and Modifier and Modifier.GetStackCount and Modifier.GetStackCount(m)
	local sent, cast_point, inst = hb.cast_nt(e, ctx)
	if sent then
		r.pending, r.mana, r.prev_stacks, r.reach = t, mp, stacks, reach
		hb.axe_rotor = r
		ctx.aim_log = string.format(" rotor=%s targets=%d reserve=%d", r.single and "single" or ((r.count + 1) .. "/" .. r.goal), n, math.floor(r.reserve))
		return true, cast_point, inst
	end
	return false
end
function hb.cull_target(units, x, y, reach, radius, stationary)
	local best, best_score
	for _, u in ipairs(units) do
		if not u.decoy and u.visible ~= false and not u.prio_destroy and dist(x, y, u.x, u.y) <= reach then
			if u.npc and (NPC.IsBoss(u.npc) or fight.is_dc_boss_name((u.name or ""):lower())) then return u end
			local cx, cy = stationary and x or u.x, stationary and y or u.y
			local n, elite = 0, 0
			for _, other in ipairs(units) do
				if not other.decoy and other.visible ~= false and not other.prio_destroy and dist(cx, cy, other.x, other.y) <= radius then
					n = n + 1
					if fight.elite(other) then elite = elite + 1 end
				end
			end
			local score = elite * 3 + n
			if (elite >= 3 or n >= 7) and (not best_score or score > best_score) then
				best, best_score = u, score
			end
		end
	end
	return best
end
do
	local function boss_unit(u)
		return NPC.IsBoss(u.npc) or fight.is_dc_boss_name(u.name or "")
	end
	local function leap_ok(ctx, x, y, eta, escape)
		return (not GridNav or not GridNav.IsTraversable or GridNav.IsTraversable(Vector(x, y, Entity.GetAbsOrigin(ctx.hero).z)))
			and fight.safe_dash(ctx, x, y, escape, eta)
	end
	function hb.axe_landing(ctx, x, y, eta, radius, t)
		local n, risk = 0, 0
		for _, u in ipairs(ctx.units) do
			if fight.volley_target(u, true) then
				local gap = dist(x, y, u.x + (u.vx or 0) * eta, u.y + (u.vy or 0) * eta)
				if gap <= radius and not (fight.elite(u) or u.caster_boss or boss_unit(u)) then
					if fight.expected_health(u, Entity.GetHealth(u.npc), t, eta) > 0 then n = n + 1 end
				elseif gap < math.min(420, math.max(275, (u.reach or 150) + 64)) then
					risk = risk + (fight.elite(u) and 3 or 1)
				end
			end
		end
		return n, risk
	end
	function fight.axe_escape(hero, ctx, goal, slack, allow_fn)
		if not goal or ctx.no_dash or ctx.dodge_pending or ctx.dodge_only or fight.brawl then return false end
		local hx, hy = origin(hero)
		local dx, dy = goal.x - hx, goal.y - hy
		local d = math.sqrt(dx * dx + dy * dy)
		if d < 245 then return false end
		local near = hb.enemies_in(ctx.units, hx, hy, 420)
		local blade = hb.find_ab(hero, {"axe_culling_blade_dc"}, allow_fn)
		if near > 0 and (ctx.hp < 0.44 or near >= 3) and blade and hb.ready_ok(hero, blade, ctx) and has(hb.ab_beh(blade), B_POINT) then
			local reach = math.min(d - 18, hb.ab_range(hero, blade, 500) - 18)
			local radius = hb.radius(blade, 250) - 12
			local speed = special(blade, {"leap_speed"})
			if speed < 100 then speed = 1000 end
			local t = GameRules.GetGameTime()
			local best, rank
			for _, off in ipairs({0, 0.42, -0.42, 0.76, -0.76}) do
				local c, s = math.cos(off), math.sin(off)
				local x = hx + (c * dx - s * dy) * reach / d
				local y = hy + (c * dy + s * dx) * reach / d
				local gain = d - dist(x, y, goal.x, goal.y)
				local eta = 0.1 + reach / speed
				if gain >= 192 and leap_ok(ctx, x, y, eta, true) then
					local n, risk = hb.axe_landing(ctx, x, y, eta, radius, t)
					local score = gain + math.min(n, 5) * 105 - risk * 220
					if risk <= 1 and (n >= 2 or (ctx.hp < 0.46 and n > 0) or (ctx.hp < 0.30 and risk == 0 and near >= 2))
						and (not rank or score > rank) then best, rank = {x = x, y = y, gain = gain, n = n}, score end
				end
			end
			if best then
				ctx.aim_log = string.format(" exit kills=%d gain=%.0f", best.n, best.gain)
				return hb.cast_pos(blade, best.x, best.y, ctx)
			end
		end
		if ctx.hp < 0.64 and slack >= 0.58 and (not ctx.danger_fn or (ctx.danger_fn(hx, hy) or 0) < 0.2)
			and not hb.has_mod(hero, "modifier_axe_battle_hunger_dc") then
			local w = hb.find_ab(hero, {"axe_battle_hunger_dc"}, allow_fn)
			if w and hb.ready_ok(hero, w, ctx) then
				ctx.aim_log = " exit heal=self"
				return hb.cast_tgt(w, hero, ctx)
			end
		end
		return false
	end
	local function call_plan(hero, ctx, call, drum, t)
		local x, y = origin(hero)
		local radius = math.max(100, hb.radius(call, 315) - 18)
		local lead = math.min(0.55, (Ability.GetCastPoint(call, false) or 0) + 0.06)
		local list = {}
		for _, u in ipairs(ctx.units) do
			if dist(x, y, u.x, u.y) <= radius + 640 and fight.volley_target(u, false) then
				if fight.expected_health(u, Entity.GetHealth(u.npc), t, lead) > 0 then
					list[#list + 1] = {u = u, major = u.elite or u.hero or u.big or boss_unit(u) or (u.name or ""):find("captain", 1, true)}
				end
			end
		end
		local function hits(cx, cy, delay)
			local n, major = 0, false
			for _, entry in ipairs(list) do
				local u = entry.u
				local dx, dy = u.x + (u.vx or 0) * delay - cx, u.y + (u.vy or 0) * delay - cy
				if dx * dx + dy * dy <= radius * radius then
					n = n + 1
					if entry.major then major = true end
				end
			end
			return n, major
		end
		local n, big = hits(x, y, lead)
		if big or (n >= 2 and (ctx.hp < 0.45 or ctx.trapped)) then return true, n end
		if drum then
			local soon, priority = hits(x, y, lead + 0.25)
			return n >= 2 or (not ctx.kiting and (soon >= 2 or priority)), math.max(n, soon)
		end
		if #list < 3 or ctx.kiting or ctx.exit_rush or ctx.spotlight or ctx.boss_fight or ctx.hp < 0.55 then
			return n >= 3, n
		end
		local state = hb.axe_gather
		if not state or state.hero ~= hero or t < state.start or t - state.start > 1.8 then
			state = {hero = hero, start = t}
			hb.axe_gather = state
		end
		if t - state.start >= 0.48 then return n >= 3, n end
		local best = math.max(n, hits(x, y, lead + 0.26) or 0)
		local goal
		local step = math.min(155, (NPC.GetMoveSpeed(hero) or 300) * 0.32)
		if ctx.tag == "dc_selfplay" and ctx.landing_safe and not ctx.no_dash and not ctx.free_window and not fight.brawl then
			for k = 0, 11 do
				local a = k * math.pi / 6
				local cx, cy = x + math.cos(a) * step, y + math.sin(a) * step
				local count = hits(cx, cy, lead + 0.32)
				if count >= 3 and count > best and leap_ok(ctx, cx, cy, 0.32, false) then
					best, goal = count, {x = cx, y = cy, hits = count}
				end
			end
		end
		if best >= 3 and best > n then
			ctx.axe_gather = goal
			return false, n
		end
		return n >= 3, n
	end
	local function cull_execute(hero, ctx, ab, rng, radius, t)
		local hx, hy = origin(hero)
		local execute = special(ab, {"captain_execute_pct"})
		local dmg = special(ab, {"damage", "kill_threshold"})
		local speed = special(ab, {"leap_speed"})
		if speed < 100 then speed = 1050 end
		local active, priority = {}, nil
		for _, u in ipairs(ctx.units) do
			if fight.boss_target(ctx, u) and fight.volley_target(u, true) and dist(hx, hy, u.x, u.y) <= rng + radius + 150 then
				local dt = 0.1 + math.min(rng, dist(hx, hy, u.x, u.y)) / speed
				local now_hp = Entity.GetHealth(u.npc)
				local regen = math.max(0, NPC.GetHealthRegen and NPC.GetHealthRegen(u.npc) or 0) * dt
				local hp = fight.expected_health(u, now_hp, t, dt)
				if hp > 0 then
					active[#active + 1] = u
					if ctx.captains_only then hp = now_hp + hb.barriers(u.npc) + regen
					elseif hp >= now_hp then hp = hp + regen end
					local boss = boss_unit(u)
					local captain = u.elite or (u.name or ""):find("captain", 1, true) or fight.captain(u)
					if (captain and not boss and hp * 100 <= Entity.GetMaxHealth(u.npc) * execute)
						or ((boss or captain) and hp <= dmg) then
						local px, py = u.x + (u.vx or 0) * dt, u.y + (u.vy or 0) * dt
						local d = dist(hx, hy, px, py)
						if d > rng then
							px, py = hx + (px - hx) * rng / d, hy + (py - hy) * rng / d
						end
						if d <= rng + radius - 35 and leap_ok(ctx, px, py, dt) then
							if captain and not boss then return px, py, "execute" end
							priority = {px, py}
						end
					end
				end
			end
		end
		if priority then return priority[1], priority[2], "finish" end
		return nil, nil, nil, active, speed
	end
	function fight.finish_axe(hero, ctx)
		local cull = hb.find_ab(hero, {"axe_culling_blade_dc", "axe_culling_blade"})
		if not cull or ctx.hp < 0.38 or NPC.HasState(hero, Enum.ModifierState.MODIFIER_STATE_ROOTED)
			or not has(hb.ab_beh(cull), B_POINT) or not hb.ready_ok(hero, cull, ctx) then return false end
		local prey = {}
		for _, u in ipairs(ctx.units) do
			if fight.captain_prey(u) then prey[#prey + 1] = u end
		end
		ctx.units = prey
		local x, y, why = cull_execute(hero, ctx, cull, hb.ab_range(hero, cull, 500), hb.radius(cull, 250), GameRules.GetGameTime())
		return why == "execute" and hb.cast_pos(cull, x, y, ctx)
	end
	local function cull_landing(hero, ctx, rng, radius, active, speed)
		if not active or #active == 0 then return end
		local hx, hy = origin(hero)
		local whet = fight.has_relic(hero, "executioners_whetstone")
		local focus = ctx.focus and fight.volley_target(ctx.focus, true) and ctx.focus or nil
		local lead_t = 0.1 + math.min(0.65, (focus and dist(hx, hy, focus.x, focus.y) or rng * 0.65) / speed)
		local x, y = fight.best_circle(hx, hy, active, radius, rng, lead_t, focus, whet)
		if not x then return end
		local dt = 0.1 + dist(hx, hy, x, y) / speed
		if not leap_ok(ctx, x, y, dt) then return end
		local t = GameRules.GetGameTime()
		local _, risk = hb.axe_landing(ctx, x, y, dt, radius - 12, t)
		if risk > (ctx.hp >= 0.80 and 6 or ctx.hp >= 0.60 and 4 or 1) then
			local _, here = hb.axe_landing(ctx, hx, hy, dt, radius - 12, t)
			if risk > here then return end
		end
		local creeps, major, boss = 0, 0, false
		for _, u in ipairs(active) do
			if dist(x, y, u.x + (u.vx or 0) * dt, u.y + (u.vy or 0) * dt) <= radius then
				if boss_unit(u) then boss = true
				elseif fight.elite(u) then major = major + 1
				else creeps = creeps + 1 end
			end
		end
		if boss or creeps + major >= 3 or (major > 0 and creeps >= 1) or (whet and creeps >= 2) then
			return x, y, "creeps=" .. creeps .. " captains=" .. major .. " left=" .. risk
		end
	end

	function hb.axe(hero, ctx, allow_fn)
		fight.i3_ctx(ctx)
		local hx, hy = origin(hero)
		local units = ctx.units
		local t = GameRules.GetGameTime()
		local cull = hb.find_ab(hero, {"axe_culling_blade_dc", "axe_culling_blade"}, allow_fn)
		local flags, rng, radius, active, speed
		if cull and not ctx.final_boss and ctx.hp >= 0.38 and not ctx.kiting
			and not ctx.dodge_pending and not ctx.dodge_only and hb.ready_ok(hero, cull, ctx) then
			flags, rng, radius = hb.ab_beh(cull), hb.ab_range(hero, cull, 500), hb.radius(cull, 250)
			if has(flags, B_POINT) then
				local x, y, why
				x, y, why, active, speed = cull_execute(hero, ctx, cull, rng, radius, t)
				if x then
					ctx.aim_log = " cull=" .. why
					return hb.cast_pos(cull, x, y, ctx)
				end
			end
		else
			cull = nil
		end
		local rotor = hb.axe_observe(hero, t)
		if hb.axe_spinning(rotor, t) and not rotor.frenzy and not rotor.until_t then
			local sent, cp, inst = hb.axe_spin(hero, ctx, allow_fn, true)
			if sent then return true, cp, inst end
			if rotor.pending or (NPC.GetMana(hero) >= (rotor.goal - rotor.count) * rotor.cost + rotor.reserve
				and hb.contact(ctx, rotor.reach or 257, 0.10) > 0) then return false end
		end
		if ctx.dodge_only then return false end
		local call = hb.find_ab(hero, {"axe_berserkers_call_dc", "axe_berserkers_call"}, allow_fn)
		local drum = call and fight.has_relic(hero, "red_mist_war_drum")
		local running = drum and hb.axe_drum_running(hero, call, t)
		if call and not running and not ctx.dodge_pending and hb.ready_ok(hero, call, ctx) then
			local cast, hits = call_plan(hero, ctx, call, drum, t)
			if cast then
				if hits >= 3 and not drum and not ctx.trapped and not ctx.boss_fight and ctx.hp >= 0.85
					and fight.has_relic(hero, "raging_rotor") and not fight.has_relic(hero, "bloody_stew") then
					local sent, cp, inst = hb.axe_spin(hero, ctx, allow_fn, false, Ability.GetManaCost(call) or 0)
					if sent then return true, cp, inst end
				end
				ctx.aim_log = " call_targets=" .. hits
				hb.axe_gather = nil
				return hb.axe_call(hero, call, ctx, drum)
			end
			if ctx.axe_gather then return false end
		end
		local hunger = hb.find_ab(hero, {"axe_battle_hunger_dc"}, allow_fn)
		if hunger and not ctx.dodge_pending and hb.ready_ok(hero, hunger, ctx) then
			local stew = fight.has_relic(hero, "bloody_stew")
			local target, covered = hb.axe_hunger_target(hero, ctx, hunger, stew)
			if target then
				if target == hero and ctx.hp >= 0.85 and not stew and not ctx.trapped and not ctx.boss_fight
					and fight.has_relic(hero, "raging_rotor") then
					local sent, cp, inst = hb.axe_spin(hero, ctx, allow_fn, false, Ability.GetManaCost(hunger) or 0)
					if sent then return true, cp, inst end
				end
				ctx.aim_log = " hunger=" .. (NPC.GetUnitName(target) or "?") .. (stew and " shared=" .. tostring(covered) or "")
				return hb.cast_tgt(hunger, target, ctx)
			end
		end
		if fight.has_relic(hero, "raging_rotor") then
			local sent, cp, inst = hb.axe_spin(hero, ctx, allow_fn, false)
			if sent then return true, cp, inst end
		else
			local e = hb.find_ab(hero, {"axe_counter_helix_dc", "axe_counter_helix"}, allow_fn)
			if e and Ability.GetLevel(e) > 0 and not Ability.IsHidden(e) and has(hb.ab_beh(e), B_NO_TARGET)
				and not has(hb.ab_beh(e), B_PASSIVE) and hb.ready_ok(hero, e, ctx)
				and (ctx.mana or 0) >= ((ctx.trapped or ctx.hp < 0.45) and 0.16 or 0.30) then
				local n, major = hb.contact(ctx, hb.radius(e, 275) - 18, 0.06)
				if n >= 5 or (major and ctx.mana >= 0.35) or (ctx.trapped and n >= 3)
					or (ctx.hp < 0.5 and n >= 4) then return hb.cast_nt(e, ctx) end
			end
		end
		if not cull then return false end
		local stationary = has(flags, B_NO_TARGET) and not has(flags, B_UNIT) and not has(flags, B_POINT)
		if not has(flags, B_POINT) then
			local target = hb.cull_target(units, hx, hy, stationary and radius or rng, radius, stationary)
			if not target or not fight.boss_target(ctx, target) or (not stationary and not leap_ok(ctx, target.x, target.y)) then return false end
			if has(flags, B_UNIT) then return hb.cast_tgt(cull, target.npc, ctx) end
			if stationary then return hb.cast_nt(cull, ctx) end
			return hb.cast_pos(cull, target.x, target.y, ctx)
		end
		local x, y, why = cull_landing(hero, ctx, rng, radius, active, speed)
		if x then
			ctx.aim_log = " cull=" .. why
			return hb.cast_pos(cull, x, y, ctx)
		end
		return false
	end
end
fight.axe_observe, fight.axe_spin = hb.axe_observe, hb.axe_spin
