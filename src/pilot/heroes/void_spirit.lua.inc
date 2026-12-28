function hb.vs_pulled(hero, ctx, t, phase, radius)
	local pull = hb.void_pull
	if not pull or pull.hero ~= hero or t < pull.t or t - pull.t > 0.70 or phase > 1.2 then return false end
	local hx, hy = origin(hero)
	if (hx - pull.x) ^ 2 + (hy - pull.y) ^ 2 > (radius - 30) ^ 2 then return false end
	local count = 0
	for _, u in ipairs(ctx.units) do
		if u.visible ~= false and not u.decoy and not u.attack_only and not u.immune and (u.hp or 1) > 0 then
			local dx = u.x + (u.vx or 0) * 0.20 - pull.x
			local dy = u.y + (u.vy or 0) * 0.20 - pull.y
			local along = dx * pull.nx + dy * pull.ny
			if along >= -40 and along <= 450 and math.abs(dx * pull.ny - dy * pull.nx) < 135 then
				count = count + 1
				if count >= 2 or fight.elite(u) then return true end
			end
		end
	end
	return false
end
function hb.vs_retreat(hero, ctx, step, hx, hy)
	if not step or ctx.no_dash or ctx.exit_rush or ctx.spotlight or ctx.boss_fight or ctx.dodge_pending
		or not ctx.landing_safe or not hb.ready_ok(hero, step, ctx) then return false end
	local cap = special(step, {"max_travel_distance"})
	local d = math.min(580, hb.ab_range(hero, step, cap > 0 and cap or 900) - 35, cap > 0 and cap - 35 or 900)
	if d < 300 then return false end
	local best, bx, by
	for i = 0, 7 do
		local x, y = hx + d * math.cos(i * math.pi / 4), hy + d * math.sin(i * math.pi / 4)
		local clear = 720
		for _, u in ipairs(ctx.units) do
			local dx, dy = u.x + (u.vx or 0) * 0.35 - x, u.y + (u.vy or 0) * 0.35 - y
			clear = math.min(clear, math.sqrt(dx * dx + dy * dy))
		end
		if clear > 360 and (not best or clear > best) and fight.safe_dash(ctx, x, y, true, 0.35) then best, bx, by = clear, x, y end
	end
	if bx then return hb.cast_pos(step, bx, by, ctx) end
	return false
end
function hb.void_exit_plan(hero, ctx, dis, t, phase, radius, flee)
	if ctx.tag ~= "dc_selfplay" or (not flee and (ctx.hp < 0.72 or ctx.kiting or ctx.trapped)) or ctx.spotlight or (ctx.no_dash and not (flee and ctx.local_defense))
		or ctx.boss_fight or ctx.exit_rush or ctx.dodge_only or fight.brawl or rd.shared.dc_dodger_pending
		or phase < 0.55 or phase > (flee and 2.8 or 1.2) or radius <= 35 then return end
	local fx, fy = hb.hero_forward(hero)
	if not fx or fx * fx + fy * fy < 0.5 then return end
	local ring = special(dis, {"first_ring_distance_offset"})
	local count = special(dis, {"portals_per_ring"})
	if ring > 0 then hb.void_ring = ring else ring = hb.void_ring or 520 end
	if count <= 0 then count = 6 end
	if count < 3 or count > 12 or count % 1 ~= 0 or ring > 850 then return end
	local pos = Entity.GetAbsOrigin(hero)
	if not pos then return end
	local mobs = {}
	for _, u in ipairs(ctx.units) do
		if u.npc and u.visible ~= false and not (u.decoy or u.attack_only or (u.immune and not flee)) and (u.hp or 1) > 0
			and (pos.x - u.x)^2 + (pos.y - u.y)^2 <= (ring + radius + 650)^2 then
			if #mobs == 24 and not flee then return end
			mobs[#mobs + 1] = {npc = u.npc}
		end
	end
	if #mobs < (flee and 1 or 3) then return end
	return {hero = hero, flee = flee, cast = t, phase = phase, pos = pos, radius = radius, ring = ring,
		count = count, angle = math.atan(fy, fx), mobs = mobs}
end

function fight.void_portal(plan, t, safe, waiting)
	local left = plan.phase - (t - plan.start)
	if plan.done or plan.stopped or left < 0.12 or left > 0.45 then return end
	local dt = plan.sample and t - plan.sample
	if dt and (left > 0.24 or t < plan.sample + 0.05 or dt > 0.38) then return end
	for _, m in ipairs(plan.mobs) do
		local unit = m.npc
		if Entities.Contains(unit) and Entity.IsAlive(unit) and not Entity.IsDormant(unit) then
			local x, y = origin(unit)
			m.px, m.py = x, y
			if dt and m.x then
				local dx, dy = x - m.x, y - m.y
				if dx * dx + dy * dy < (650 * dt)^2 then
					m.px, m.py = x + dx * left / dt, y + dy * left / dt
				end
			end
			if not dt or not waiting then m.x, m.y = x, y end
		else
			m.x, m.y, m.px, m.py = nil, nil, nil, nil
		end
	end
	if not dt or not waiting then plan.sample = t end
	if not dt then return end
	local function hits(x, y, r)
		local total = 0
		for _, m in ipairs(plan.mobs) do
			if m.px and (x - m.px)^2 + (y - m.py)^2 <= r * r then total = total + 1 end
		end
		return total
	end
	local pos = plan.pos
	if plan.flee then
		local least, far, fx, fy = hits(pos.x, pos.y, 350), 0, nil, nil
		for i = 0, plan.count - 1 do
			local a = plan.angle + 2 * math.pi * i / plan.count
			local x, y = pos.x + plan.ring * math.cos(a), pos.y + plan.ring * math.sin(a)
			local n, clear = hits(x, y, 350), math.huge
			for _, m in ipairs(plan.mobs) do
				if m.px then clear = math.min(clear, (x - m.px)^2 + (y - m.py)^2) end
			end
			if (n < least or (fx and n == least and clear > far)) and safe(x, y, pos.z) then
				least, far, fx, fy = n, clear, x, y
			end
		end
		if not fx then plan.stopped = true end
		return fx, fy
	end
	local best = math.max(2, hits(pos.x, pos.y, plan.radius + 15) + 1)
	local bx, by
	for i = 0, plan.count - 1 do
		local a = plan.angle + 2 * math.pi * i / plan.count
		local x, y = pos.x + plan.ring * math.cos(a), pos.y + plan.ring * math.sin(a)
		local n = hits(x, y, plan.radius - 35)
		if n > best and hits(x, y, 140) < 3 and hits(x, y, 350) <= 4 and safe(x, y, pos.z) then
			bx, by, best = x, y, n
		end
	end
	if not bx then plan.stopped = true end
	return bx, by
end

function hb.vs_watch(ctx, ar, hx, hy, x, y, nx, ny, offset, rng)
	local speed, arm = special(ar, {"projectile_speed"}), special(ar, {"activation_delay"})
	local length, width = special(ar, {"remnant_watch_distance"}), special(ar, {"remnant_watch_radius"})
	if speed <= 0 then speed = 900 end
	if length <= 0 then length = 450 end
	if width <= 0 then width = 130 end
	local cp = fight.cast_delay(ar, 0)
	local function count(dx, dy)
		local px, py = x - dx * offset, y - dy * offset
		local d = dist(hx, hy, px, py)
		if d > rng then return -1 end
		local lead, n = cp + d / speed + math.max(0, arm), 0
		for _, u in ipairs(ctx.units) do
			if u.visible ~= false and not (u.decoy or u.attack_only or u.immune) and (u.hp or 1) > 0 then
				for i = 0, 2 do
					local t = lead + i * 0.25
					local rx, ry = u.x + (u.vx or 0) * t - px, u.y + (u.vy or 0) * t - py
					local along = rx * dx + ry * dy
					if along >= 0 and along <= length and math.abs(rx * dy - ry * dx) <= width then n = n + 1 end
				end
			end
		end
		return n
	end
	local base = count(nx, ny)
	local best, bx, by = base, nx, ny
	for i = 1, 11 do
		local c, s = math.cos(i * math.pi / 6), math.sin(i * math.pi / 6)
		local dx, dy = nx * c - ny * s, ny * c + nx * s
		local n = count(dx, dy)
		if n > best then best, bx, by = n, dx, dy end
	end
	if best > base then ctx.aim_log = string.format(" lane=%d straight=%d", best, base) end
	return bx, by
end
function hb.vs_gloves(hero, ctx)
	if ctx.hp < 0.60 or ctx.kiting or ctx.trapped or not hb.rlc(hero, "reverberating_gloves") or not NPC.GetModifier then return false end
	for _, name in ipairs({"modifier_void_spirit_resonant_pulse_physical_buff", "modifier_void_spirit_resonant_pulse_physical_buff_dc"}) do
		local mod = NPC.GetModifier(hero, name)
		if mod then
			local ok, die = pcall(Modifier.GetDieTime, mod)
			if ok and type(die) == "number" and die > GameRules.GetGameTime() + 0.1 then return true end
		end
	end
	return false
end
function hb.vs_strike(hero, ctx, step, hx, hy, near)
	if not step or ctx.no_dash or ctx.exit_rush or ctx.dodge_pending or ctx.hp < 0.44 or not hb.ready_ok(hero, step, ctx) then return false end
	local units = ctx.units
	local cap = special(step, {"max_travel_distance"})
	local rng = hb.ab_range(hero, step, cap > 0 and cap or 900)
	if cap > 0 then rng = math.min(rng, cap) end
	local eager = hb.rlc(hero, "dimensional_blade") or hb.rlc(hero, "aether_echoes")
	if ctx.hp < ((ctx.boss_fight or eager) and 0.65 or 0.85) and Ability.GetCurrentCharges then
		local okc, charges = pcall(Ability.GetCurrentCharges, step)
		if okc and charges == 1 then
			if ctx.hp >= 0.65 then hb.note("step_reserve", string.format("hp=%.2f", ctx.hp)) end
			return false
		end
	end
	local x, y, sc, hits = fight.best_line(hx, hy, units, 200, rng, 0, 0.15, ctx.focus)
	if not x or not (hits >= 2 or sc >= 2.2 or (eager and hits >= 1 and (ctx.big or sc >= 1.5))) then return false end
	local dx, dy = x - hx, y - hy
	local dl = math.max(1, math.sqrt(dx * dx + dy * dy))
	local limit = ctx.kiting and 1 or math.max(3, near)
	for _, d in ipairs({math.min(rng - 40, math.max(300, dl + 140)), rng - 40}) do
		local lx, ly = hx + dx / dl * d, hy + dy / dl * d
		if hb.enemies_in(units, lx, ly, 260) <= limit and fight.safe_dash(ctx, lx, ly) then
			return hb.cast_pos(step, lx, ly, ctx)
		end
	end
	return false
end
function hb.void_spirit(hero, ctx, allow_fn)
	local hx, hy = origin(hero)
	local units = ctx.units
	local now = GameRules.GetGameTime()
	local near = hb.enemies_in(units, hx, hy, 330)
	local flee = ctx.hp < 0.72 or ctx.kiting == true or ctx.trapped == true
	local risk = near > 0 and (ctx.hp < 0.44 or (near >= 3 and ctx.hp < 0.60 and (ctx.trapped or ctx.kiting)))
	local dis = hb.find_ab(hero, {"void_spirit_dissimilate", "void_spirit_dissimilate_dc"}, allow_fn)
	local step = hb.find_ab(hero, {"void_spirit_astral_step", "void_spirit_astral_step_dc"}, allow_fn)
	local phase = dis and special(dis, {"phase_duration"}) or 0
	if phase <= 0 then phase = 1.1 end
	if phase <= 1.1 and hb.rlc(hero, "rift_aid_kit") then phase = phase + 1.5 end
	local radius = dis and special(dis, {"damage_radius"}) or 0
	if radius <= 0 then radius = 275 end
	if risk and not ctx.dodge_pending then
		local ok, cp, inst = hb.vs_retreat(hero, ctx, step, hx, hy)
		if ok then return ok, cp, inst end
	end
	if dis and not ctx.dodge_pending and (risk or hb.vs_pulled(hero, ctx, now, phase, radius)) and hb.ready_ok(hero, dis, ctx) then
		hb.void_pull, fight.void_phase = nil, nil
		local ok, cp, inst = hb.cast_nt(dis, ctx)
		if ok then fight.void_phase = hb.void_exit_plan(hero, ctx, dis, now, phase, radius, flee) end
		return ok, cp, inst
	end
	local rp = hb.find_ab(hero, {"void_spirit_resonant_pulse_dc", "void_spirit_resonant_pulse"}, allow_fn)
	if rp and hb.ready_ok(hero, rp, ctx) and hb.future_hits(units, hx, hy, hb.radius(rp, 500), Ability.GetCastPoint(rp, false) or 0) >= 1 then
		if not hb.vs_gloves(hero, ctx) then return hb.cast_nt(rp, ctx) end
		hb.note("pulse_hold")
	end
	local ok, cp, inst = hb.vs_strike(hero, ctx, step, hx, hy, near)
	if ok then return ok, cp, inst end
	local ar = hb.find_ab(hero, {"void_spirit_aether_remnant_dc", "void_spirit_aether_remnant"}, allow_fn)
	if ar and hb.ready_ok(hero, ar, ctx) then
		local rng = hb.ab_range(hero, ar, 850)
		local x, y, sc, hits = fight.best_circle(hx, hy, units, 260, rng, 0.25, ctx.focus)
		if x and (hits >= 2 or sc >= 2.2 or ctx.mana >= 0.30) then
			local dx, dy = x - hx, y - hy
			local dl = math.sqrt(dx * dx + dy * dy)
			if dl >= 1 then
				local nx, ny = dx / dl, dy / dl
				local offset = dl >= 450 and not ctx.boss_fight and 210 or 120
				local follow = dis and dl <= 490 and dl >= 180 and phase <= 1.2 and hb.ready_ok(hero, dis, ctx)
					and (NPC.GetMana(hero) or 0) >= (Ability.GetManaCost(dis) or 0) + (Ability.GetManaCost(ar) or 0)
				if follow then offset = dl - 96 else nx, ny = hb.vs_watch(ctx, ar, hx, hy, x, y, nx, ny, offset, rng) end
				local px, py = x - nx * offset, y - ny * offset
				local ok, cp, inst = hb.cast_vec(ar, px, py, x + nx * 350, y + ny * 350, ctx)
				if ok then hb.void_pull = {hero = hero, t = now, x = px, y = py, nx = nx, ny = ny} end
				return ok, cp, inst
			end
		end
	end
	if dis and not ctx.dodge_pending and hb.ready_ok(hero, dis, ctx) then
		local n_d = hb.enemies_in(units, hx, hy, 450)
		local count, elite = hb.contact(ctx, radius, (Ability.GetCastPoint(dis, false) or 0.3) + phase)
		if (ctx.hp < 0.48 and n_d >= 1) or count >= 3 or elite then
			local ok, cp, inst = hb.cast_nt(dis, ctx)
			if ok then fight.void_phase = hb.void_exit_plan(hero, ctx, dis, now, phase, radius, flee) end
			return ok, cp, inst
		end
	end
	return false
end
