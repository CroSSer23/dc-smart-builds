function hb.vs_pulled(hero, ctx, t, phase, radius)
	local pull = hb.void_pull
	if not pull or pull.hero ~= hero or t < pull.t or t - pull.t > 0.70 or phase > 1.2 then return false end
	local hx, hy = origin(hero)
	if (hx - pull.x) ^ 2 + (hy - pull.y) ^ 2 > (radius - 30) ^ 2 then return false end
	local count = 0
	for _, u in ipairs(ctx.units) do
		if u.visible ~= false and not u.attack_only and not u.immune then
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
	if not step or not hb.ready_ok(hero, step, ctx) then return false end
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
function hb.void_spirit(hero, ctx, allow_fn)
	local hx, hy = origin(hero)
	local units = ctx.units
	local now = GameRules.GetGameTime()
	local near = hb.enemies_in(units, hx, hy, 330)
	local risk = near > 0 and (ctx.hp < 0.44 or (near >= 3 and ctx.hp < 0.60 and ctx.kiting))
	local dis = hb.find_ab(hero, {"void_spirit_dissimilate", "void_spirit_dissimilate_dc"}, allow_fn)
	local step = hb.find_ab(hero, {"void_spirit_astral_step", "void_spirit_astral_step_dc"}, allow_fn)
	local phase = dis and special(dis, {"phase_duration"}) or 0
	if phase <= 0 then phase = 1.1 end
	if phase <= 1.1 and hb.rlc(hero, "rift_aid_kit") then phase = phase + 1.5 end
	local radius = dis and special(dis, {"damage_radius"}) or 0
	if radius <= 0 then radius = 275 end
	if risk then
		local ok, cp, inst = hb.vs_retreat(hero, ctx, step, hx, hy)
		if ok then return ok, cp, inst end
	end
	if dis and (risk or hb.vs_pulled(hero, ctx, now, phase, radius)) and hb.ready_ok(hero, dis, ctx) then
		hb.void_pull = nil
		return hb.cast_nt(dis, ctx)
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
				local offset = dl >= 450 and 210 or 120
				if dis and dl <= 490 and dl >= 180 and phase <= 1.2 and hb.ready_ok(hero, dis, ctx)
					and (NPC.GetMana(hero) or 0) >= (Ability.GetManaCost(dis) or 0) + (Ability.GetManaCost(ar) or 0) then
					offset = dl - 96
				end
				local px, py = x - nx * offset, y - ny * offset
				local ok, cp, inst = hb.cast_vec(ar, px, py, x + nx * 350, y + ny * 350, ctx)
				if ok then hb.void_pull = {hero = hero, t = now, x = px, y = py, nx = nx, ny = ny} end
				return ok, cp, inst
			end
		end
	end
	if dis and hb.ready_ok(hero, dis, ctx) then
		local n_d = hb.enemies_in(units, hx, hy, 450)
		local count, elite = hb.contact(ctx, radius, fight.cast_delay(dis, 0.3) + phase)
		if (ctx.hp < 0.48 and n_d >= 1) or count >= 3 or elite then
			return hb.cast_nt(dis, ctx)
		end
	end
	if step and not ctx.kiting and ctx.hp >= 0.44 and hb.ready_ok(hero, step, ctx) then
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
