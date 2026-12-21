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
				if count >= 2 or hb.eliteu(u) then return true end
			end
		end
	end
	return false
end
function hb.vs_retreat(hero, ctx, step, hx, hy)
	if not step or ctx.no_dash or ctx.exit_rush or ctx.boss_fight or ctx.dodge_pending or rd.shared.dc_spotlight_active or not hb.ready_ok(hero, step, ctx) then return false end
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
		if clear > 360 and (not best or clear > best) and hb.dashok(ctx, x, y, true) and fight.safe_dash(ctx, x, y, true, 0.35) then best, bx, by = clear, x, y end
	end
	if bx then return hb.cast_pos(step, bx, by, ctx) end
	return false
end
function hb.void_exit_plan(hero, ctx, dis, t, phase, radius)
	if ctx.tag ~= "dc_selfplay" or ctx.hp < 0.72 or ctx.kiting or ctx.trapped or ctx.spotlight or ctx.no_dash
		or ctx.boss_fight or ctx.exit_rush or ctx.dodge_only or fight.brawl or rd.shared.dc_dodger_pending
		or phase < 0.55 or phase > 1.2 or radius <= 35 then return end
	local fx, fy = hb.hero_forward(hero)
	if not fx or fx * fx + fy * fy < 0.5 then return end
	local ring = special(dis, {"first_ring_distance_offset"})
	local count = special(dis, {"portals_per_ring"})
	if ring <= 0 then ring = 520 end
	if count <= 0 then count = 6 end
	if count < 3 or count > 12 or count % 1 ~= 0 or ring > 850 then return end
	local pos = Entity.GetAbsOrigin(hero)
	if not pos then return end
	local mobs = {}
	for _, u in ipairs(ctx.units) do
		if fight.volley_target(u) and (pos.x - u.x)^2 + (pos.y - u.y)^2 <= (ring + radius + 650)^2 then
			if #mobs == 24 then return end
			mobs[#mobs + 1] = {npc = u.npc}
		end
	end
	if #mobs < 3 then return end
	return {hero = hero, cast = t, phase = phase, pos = pos, radius = radius, ring = ring,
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

local function remnant_state(hero, ab)
	if not hb.valid_ab(ab) or (NPC.GetAbility(hero, "void_spirit_aether_remnant_dc") ~= ab
		and NPC.GetAbility(hero, "void_spirit_aether_remnant") ~= ab) then return end
	local cd
	if Ability.GetCooldown then
		local ok, value = pcall(Ability.GetCooldown, ab)
		if ok and type(value) == "number" then cd = value end
	end
	if Ability.GetCurrentCharges then
		local ok, charges = pcall(Ability.GetCurrentCharges, ab)
		if ok and type(charges) == "number" then return cd, charges end
	end
	return cd
end

function hb.void_spirit(hero, ctx, allow_fn)
	local hx, hy = origin(hero)
	local units = ctx.units
	local now = GameRules.GetGameTime()
	local near = hb.enemies_in(units, hx, hy, 330)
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
		local pull, plan = hb.void_pull
		hb.void_pull = nil
		if not risk and ctx.tag == "dc_selfplay" and pull.ab then
			local cd, charges = remnant_state(hero, pull.ab)
			if (cd and pull.cd and cd > pull.cd) or (charges and pull.charges and charges < pull.charges) then
				plan = hb.void_exit_plan(hero, ctx, dis, now, phase, radius)
			end
		end
		local ok, cp, inst = hb.cast_nt(dis, ctx)
		fight.void_phase = ok and plan or nil
		return ok, cp, inst
	end
	local rp = hb.find_ab(hero, {"void_spirit_resonant_pulse_dc", "void_spirit_resonant_pulse"}, allow_fn)
	if rp and hb.ready_ok(hero, rp, ctx) and hb.future_hits(units, hx, hy, hb.radius(rp, 500), fight.cast_delay(rp, 0)) >= 1 then
		return hb.cast_nt(rp, ctx)
	end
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
				if dis and dl <= 490 and dl >= 180 and phase <= 1.2 and hb.ready_ok(hero, dis, ctx)
					and (NPC.GetMana(hero) or 0) >= (Ability.GetManaCost(dis) or 0) + (Ability.GetManaCost(ar) or 0) then
					offset = dl - 96
				end
				local px, py = x - nx * offset, y - ny * offset
				local cd, charges
				if ctx.tag == "dc_selfplay" then cd, charges = remnant_state(hero, ar) end
				local ok, cp, inst = hb.cast_vec(ar, px, py, x + nx * 350, y + ny * 350, ctx)
				if ok then hb.void_pull = {hero = hero, t = now, x = px, y = py, nx = nx, ny = ny,
					ab = ar, cd = cd, charges = charges} end
				return ok, cp, inst
			end
		end
	end
	if dis and not ctx.dodge_pending and hb.ready_ok(hero, dis, ctx) then
		local n_d = hb.enemies_in(units, hx, hy, 450)
		local count, elite = hb.contact(ctx, radius, fight.cast_delay(dis, 0.3) + phase)
		if (ctx.hp < 0.48 and n_d >= 1) or count >= 3 or elite then
			return hb.cast_nt(dis, ctx)
		end
	end
	if step and not ctx.kiting and not ctx.dodge_pending and ctx.hp >= 0.44 and hb.ready_ok(hero, step, ctx) then
		local cap = special(step, {"max_travel_distance"})
		local rng = hb.ab_range(hero, step, cap > 0 and cap or 900)
		if cap > 0 then rng = math.min(rng, cap) end
		local reserve = false
		if ctx.hp < 0.65 and Ability.GetCurrentCharges then
			local okc, charges = pcall(Ability.GetCurrentCharges, step)
			reserve = okc and charges == 1
		end
		if not reserve then
			local eager = hb.rlc(hero, "dimensional_blade") or hb.rlc(hero, "aether_echoes")
			local x, y, sc, hits = fight.best_line(hx, hy, units, 200, rng, 0, 0.15, ctx.focus)
			if x and (hits >= 2 or sc >= 2.2 or (eager and hits >= 1 and (ctx.big or sc >= 1.5))) then
				local dx, dy = x - hx, y - hy
				local dl = math.max(1, math.sqrt(dx * dx + dy * dy))
				local far = dl
				for i = 1, #units do
					local u = units[i]
					local ux, uy = u.x - hx, u.y - hy
					local along = (ux * dx + uy * dy) / dl
					local side = math.abs(ux * dy - uy * dx) / dl
					if along > far and along <= rng and side <= 100 + (u.hull or 24) * 0.5 then far = along end
				end
				local step_d = math.min(rng - 40, math.max(300, far + 140))
				local lx, ly = hx + dx / dl * step_d, hy + dy / dl * step_d
				if hb.enemies_in(units, lx, ly, 260) <= 3 and hb.dashok(ctx, lx, ly) and fight.safe_dash(ctx, lx, ly) then
					return hb.cast_pos(step, lx, ly, ctx)
				end
			end
		end
	end
	return false
end
