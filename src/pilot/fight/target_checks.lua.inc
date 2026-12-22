function hb.rlc(hero, key)
	local stem = "dark_carnival_relic_" .. key
	return NPC.HasModifier(hero, "modifier_item_" .. stem) or NPC.HasModifier(hero, "modifier_" .. stem)
		or NPC.GetItem(hero, "item_" .. stem, true) ~= nil
end
function hb.kvr(ab, def, keys)
	local v = special(ab, keys or {"radius"})
	if v >= 60 and v <= 1600 then return v end
	return def
end
function hb.eliteu(u)
	if not u or u.prio_destroy or u.visible == false then return false end
	if u.big or u.hero then return true end
	return (u.name or ""):find("captain", 1, true) ~= nil
end
function hb.allyok(hero, a)
	if not a or not Entities.Contains(a) or not Entity.IsAlive(a) or Entity.IsDormant(a) or NPC.IsIllusion(a)
		or Entity.GetTeamNum(a) ~= Entity.GetTeamNum(hero) then return false end
	local oog = Enum.ModifierState and Enum.ModifierState.MODIFIER_STATE_OUT_OF_GAME
	return not (oog and NPC.HasState(a, oog))
end
function hb.fhits(units, x, y, r, delay)
	local n, sc = 0, 0
	local dl = delay or 0
	for i = 1, #units do
		local u = units[i]
		if not u.attack_only and u.visible ~= false
			and dist(x, y, u.x + (u.vx or 0) * dl, u.y + (u.vy or 0) * dl) <= r + math.min(48, (u.hull or 0) * 0.5) then
			n = n + 1
			sc = sc + (u.weight or 1)
		end
	end
	return n, sc
end
function hb.dashok(ctx, x, y, escape)
	if hb.unsafe(ctx, x, y) then return false end
	local hx, hy = origin(ctx.hero)
	local steps = math.ceil(dist(hx, hy, x, y) / 100)
	local leaving = escape and hb.unsafe(ctx, hx, hy)
	for i = 1, steps - 1 do
		local bad = hb.unsafe(ctx, hx + (x - hx) * i / steps, hy + (y - hy) * i / steps)
		if bad and not leaving then return false end
		if not bad then leaving = false end
	end
	return true
end
function hb.chanok(ctx, clear)
	if ctx.kiting or ctx.dodge_only then return false end
	local hx, hy = origin(ctx.hero)
	if hb.unsafe(ctx, hx, hy) then return false end
	return hb.fhits(ctx.units, hx, hy, clear, 0) == 0 and hb.fhits(ctx.units, hx, hy, clear, 0.45) == 0
end
function hb.trows(hero, ctx)
	local f = cur_frame()
	local c = hb.trows_c
	if c and c.f == f and c.hero == hero and c.units == ctx.units then return c.rows end
	local t = GameRules.GetGameTime()
	local hx, hy = origin(hero)
	local mem = hb.trows_hp or {}
	hb.trows_hp = mem
	local list = {hero}
	if not fight.brawl then
		for _, a in ipairs(fight.heroes()) do
			if a ~= hero then list[#list + 1] = a end
		end
	end
	local rows = {}
	for _, u in ipairs(list) do
		if hb.allyok(hero, u) then
			local x, y = origin(u)
			local hp, cap = Entity.GetHealth(u), math.max(1, Entity.GetMaxHealth(u))
			local idx = Entity.GetIndex(u)
			local s = mem[idx]
			if not s or t < s.t or t - s.t > 0.48 or s.cap ~= cap then
				s = {t = t, hp = hp, cap = cap}
				mem[idx] = s
			end
			rows[#rows + 1] = {unit = u, x = x, y = y, d = dist(hx, hy, x, y), hp = hp / cap, missing = cap - hp,
				drop = math.max(0, (s.hp - hp) / cap), near = hb.enemies_in(ctx.units, x, y, 480)}
		end
	end
	hb.trows_c = {f = f, hero = hero, units = ctx.units, rows = rows}
	return rows
end
function hb.icept(u, hx, hy, prep, speed, range)
	if speed <= 0 or range <= 0 then return nil end
	local vx, vy = u.vx or 0, u.vy or 0
	local dx, dy = u.x - hx + vx * prep, u.y - hy + vy * prep
	local r2 = dx * dx + dy * dy
	local dot = dx * vx + dy * vy
	local disc = dot * dot + (speed * speed - vx * vx - vy * vy) * r2
	if disc < 0 then return nil end
	local div = math.sqrt(disc) - dot
	if div <= 0 then return nil end
	local flight = r2 / div
	if flight * speed > range then return nil end
	return dx + vx * flight, dy + vy * flight, prep + flight
end
