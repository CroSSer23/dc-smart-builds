local function stuck_cost(hx, hy, x, y, now_t)
	local dirs = run.stuck_dirs
	if not dirs then return 0 end
	local a, t, c = math.atan(y - hy, x - hx), now_t or now(), 0
	for _, d in ipairs(dirs) do
		if t < d.until_t and math.abs(math.atan(math.sin(a - d.a), math.cos(a - d.a))) < math.rad(45) then c = c + (d.penalty or 4) end
	end
	return c
end

local function best_spot(hx, hy, z, units, margin, goal, pull, ally, recovering)
	local t = now()
	local pushing = goal ~= nil and (pull or 0) >= 0.8
	local unknown_pen = pushing and 0.08 or 0.6
	local has_goal = goal ~= nil
	local gx, gy = has_goal and goal.x or 0, has_goal and goal.y or 0
	local gscale = has_goal and ((pull or 0) / 150) or 0
	local near_u = units
	if #units > 16 then
		near_u = {}
		local lim2 = 1650 * 1650
		for i = 1, #units do
			local u = units[i]
			local ux, uy = u.x - hx, u.y - hy
			if ux * ux + uy * uy <= lim2 then near_u[#near_u + 1] = u end
		end
	end
	local cx, cy, cw = 0, 0, 0
	for i = 1, #near_u do
		local u = near_u[i]
		local th = u.threat or 0
		local ux, uy = u.x - hx, u.y - hy
		if th > 0 and ux * ux + uy * uy < 810000 then
			cx, cy, cw = cx + u.x * th, cy + u.y * th, cw + th
		end
	end
	if cw > 0 then cx, cy = cx / cw, cy / cw end
	local hug_k = cw > 0 and (pushing and 0.7 or 1.2) or 0.3
	local here_ad = ally and fight.dist(hx, hy, ally.x, ally.y) or 0
	local use_ally = ally ~= nil and here_ad > 500
	local here_td = cw > 0 and fight.dist(hx, hy, cx, cy) or 0
	local n_ring = #RING
	local rcos, rsin = RING.cos, RING.sin
	local lanes, lane_sum = {}, 0
	for i = 1, n_ring do
		lanes[i] = lane_cost(hx, hy, z, RING[i], near_u, pushing, rcos[i], rsin[i], t)
		lane_sum = lane_sum + lanes[i]
	end
	local shape = run.party_t == t and not recovering and not pushing and run.party_shape or nil
	if shape and cw > 0 and shape.my_role == "TANK_AURA" then shape = nil end
	local LANE = 0.25
	local here_gc = has_goal and (gscale * fight.dist(hx, hy, gx, gy)) or 0
	local here = spot_cost(hx, hy, near_u, margin, nil, 0, 0) + LANE * lane_sum / n_ring + here_gc + closed_cost(hx, hy, z, pushing, t)
		+ hug_k * hug_cost(hx, hy, z, t) + (shape and TEAM.formation_cost(shape, hx, hy) * 0.6 or 0)
	local best_x, best_y, best_c = hx, hy, here
	local move_x, move_y, move_c
	local mv_prev = run.mv
	local mv_a = (mv_prev and (t - (mv_prev.t or 0)) < 1.6) and mv_prev.a or nil
	local alt_x, alt_y, alt_c
	local radii = {170, 340, 520}
	for i = 1, n_ring do
		local ca, sa = rcos[i], rsin[i]
		local lcost = LANE * lanes[i]
		local ray_a = RING[i]
		local mom_pen = 0
		if mv_a then
			local da = math.abs(math.atan(math.sin(ray_a - mv_a), math.cos(ray_a - mv_a)))
			if da < 1.05 then mom_pen = -0.55 elseif da > 2.15 then mom_pen = 0.70 end
		end
		local px, py = hx, hy
		for ri = 1, 3 do
			local r = radii[ri]
			local x, y = hx + ca * r, hy + sa * r
			if not walkable(x, y, z, px, py, t) then break end
			px, py = x, y
			local gc = has_goal and (gscale * fight.dist(x, y, gx, gy)) or 0
			local stuck = stuck_cost(hx, hy, x, y, t)
			local dir_bias = (not pushing) and (mom_pen * 0.45) or 0
			local c = spot_cost(x, y, near_u, margin, nil, 0, 0) + r / 600 + lcost + gc + stuck
				+ closed_cost(x, y, z, pushing, t) + (known_ground(x, y) and 0 or unknown_pen)
				+ hug_k * hug_cost(x, y, z, t) + (shape and TEAM.formation_cost(shape, x, y) * 0.6 or 0) + dir_bias
			if use_ally then
				local ab = 0.9 * math.min(0, fight.dist(x, y, ally.x, ally.y) - here_ad) / 520
				if ab < 0 and not (cw > 0 and fight.dist(x, y, cx, cy) < here_td - 15) then c = c + ab end
			end
			if c < best_c then best_x, best_y, best_c = x, y, c end
			local mc = c - dir_bias + mom_pen - (ri >= 2 and 0.22 or 0)
			if not move_c or mc < move_c then move_x, move_y, move_c = x, y, mc end
			if recovering and stuck == 0 and (not alt_c or c < alt_c) then alt_x, alt_y, alt_c = x, y, c end
		end
	end
	if alt_c and alt_c <= here + 3 then return alt_x, alt_y, here, alt_c, alt_x, alt_y end
	local spot = run.spot
	if spot and t < spot.until_t and fight.dist(hx, hy, spot.x, spot.y) > 60 and walkable(spot.x, spot.y, z, hx, hy, t) then
		local pulls_back = has_goal and (pull or 0) >= 2.2
			and fight.dist(spot.x, spot.y, gx, gy) > fight.dist(hx, hy, gx, gy) + 40
		if not pulls_back then
			local a = math.atan(spot.y - hy, spot.x - hx)
			local gc = has_goal and (gscale * fight.dist(spot.x, spot.y, gx, gy)) or 0
			local c = spot_cost(spot.x, spot.y, near_u, margin, nil, 0, 0) + LANE * lane_cost(hx, hy, z, a, near_u, pushing, nil, nil, t) + gc
				+ stuck_cost(hx, hy, spot.x, spot.y, t) + closed_cost(spot.x, spot.y, z, pushing, t)
				+ hug_k * hug_cost(spot.x, spot.y, z, t) + (shape and TEAM.formation_cost(shape, spot.x, spot.y) * 0.6 or 0)
			if use_ally then
				local ab = 0.9 * math.min(0, fight.dist(spot.x, spot.y, ally.x, ally.y) - here_ad) / 520
				if ab < 0 and not (cw > 0 and fight.dist(spot.x, spot.y, cx, cy) < here_td - 15) then c = c + ab end
			end
			if c <= best_c + 0.25 then best_x, best_y, best_c = spot.x, spot.y, c end
		end
	end
	return best_x, best_y, here, best_c, move_x, move_y
end

local function boss_dump(hero)
	local t = now()
	local kind = run.encounter or "boss"
	local key = tostring(kind)
	if run.bdump_enc == key and not (ui.debug and ui.debug:Get()) then return end
	if run.bdump_enc == key and t < (run.bdump_next or 0) then return end
	run.bdump_enc = key
	run.bdump_next = t + 5
	local pos = Entity.GetAbsOrigin(hero)
	Log.Write(string.format("[bdump] %s pos=(%.0f,%.0f,%.0f)", tostring(kind), pos.x, pos.y, pos.z or 0))
	local n_ent = 0
	for _, e in ipairs(fight.entities()) do
		if e ~= hero then
			local ok_o, o = pcall(Entity.GetAbsOrigin, e)
			if ok_o and o then
				local d = (o - pos):Length2D()
				if d <= 2600 then
					local cn = "?"
					local ok_cn, cnv = pcall(Entity.GetClassName, e)
					if ok_cn and cnv then cn = cnv end
					local un = ""
					local ok_n, unv = pcall(NPC.GetUnitName, e)
					if ok_n and unv then un = unv end
					local mods = {}
					local ok_ms, ms = pcall(NPC.GetModifiers, e)
					if ok_ms and ms then
						for _, m in ipairs(ms) do
							local ok_mn, mn = pcall(Modifier.GetName, m)
							if ok_mn and mn and mn ~= "" then mods[#mods + 1] = mn end
						end
					end
					Log.Write(string.format("[bdump] %s d=%.0f pos=(%.0f,%.0f) unit=%s mods=%s",
						tostring(cn), d, o.x, o.y, tostring(un), table.concat(mods, ",")))
					n_ent = n_ent + 1
					if n_ent >= 70 then break end
				end
			end
		end
	end
	Log.Write(string.format("[bdump] end of %s survey (%d entities)", tostring(kind), n_ent))
end

local function ally_anchor(hero, hx, hy)
	local t = now()
	local c = run.ally_c
	if c and t >= c.t and t - c.t < 0.25 then return c.p, c.near end
	local sx, sy, n, near = 0, 0, 0, math.huge
	for _, u in ipairs(fight.heroes()) do
		if u ~= hero and Entity.IsAlive(u) and NPC.IsHero(u) and not NPC.IsIllusion(u) and Entity.IsSameTeam(hero, u) then
			local p = Entity.GetAbsOrigin(u)
			local du = fight.dist(hx, hy, p.x, p.y)
			if du < 2500 then sx, sy, n = sx + p.x, sy + p.y, n + 1 end
			if du < near then near = du end
		end
	end
	local p = n > 0 and {x = sx / n, y = sy / n} or nil
	run.ally_c = {t = t, p = p, near = near}
	return p, near
end

PILOT = {
	stat = {}, stat_n = 0, ELITE = "modifier_dark_carnival_elite_",
	BLINK_ITEMS = {item_blink = true, item_arcane_blink = true, item_swift_blink = true, item_overwhelming_blink = true},
	BLINK_SPELLS = {antimage_blink = true, queenofpain_blink = true, faceless_void_time_walk = true, void_spirit_astral_step = true, morphling_waveform = true},
	spell_ok = function() return true end,
}

function PILOT.unit_stat(npc, t)
	local key = Entity.GetIndex(npc)
	local s = PILOT.stat[key]
	if s and s.npc == npc and t >= s.at and t < s.until_t then return s end
	if PILOT.stat_n > 400 then PILOT.stat, PILOT.stat_n = {}, 0 end
	local lo = NPC.GetTrueDamage(npc) or 0
	local hi = NPC.GetTrueMaximumDamage(npc) or lo
	local ok_a, aps = pcall(NPC.GetAttacksPerSecond, npc)
	aps = (ok_a and type(aps) == "number" and aps > 0) and aps or 0.6
	local ok_p, ap = pcall(NPC.GetAttackAnimPoint, npc)
	local elite = false
	for _, m in ipairs(NPC.GetModifiers(npc) or {}) do
		local nm = Modifier.GetName(m) or ""
		if nm == "modifier_dark_carnival_elite" or nm:sub(1, #PILOT.ELITE) == PILOT.ELITE then elite = true break end
	end
	if not PILOT.stat[key] then PILOT.stat_n = PILOT.stat_n + 1 end
	s = {
		npc = npc, dmg = (lo + hi) * 0.5, aps = aps, ap = (ok_p and type(ap) == "number") and ap or 0.4,
		rng = (NPC.GetAttackRange(npc) or 150) + (NPC.GetAttackRangeBonus(npc) or 0),
		ms = math.max(150, NPC.GetMoveSpeed(npc) or 300), elite = elite, at = t, until_t = t + 0.75,
	}
	PILOT.stat[key] = s
	return s
end

function PILOT.loaded(hero)
	return Engine.IsInGame() and Engine.GetLevelNameShort() == "camp" and hero and Entities.Contains(hero)
end

function PILOT.visible(u)
	return u.visible ~= false and u.npc and Entities.Contains(u.npc) and Entity.IsAlive(u.npc)
end

function PILOT.attack_target(npc)
	if not NPC.GetAttackTarget then return end
	local ok, target = pcall(NPC.GetAttackTarget, npc)
	if ok and target and Entities.Contains(target) and Entity.IsEntity(target) then return target end
end

function PILOT.team(hero, hx, hy, t)
	if not PILOT.loaded(hero) then return {list = {}, dps = 0} end
	local tm = PILOT.team_c
	if tm and not fight.brawl and tm.hero == hero and t >= tm.at and t < tm.until_t then
		local valid = true
		for _, a in ipairs(tm.list) do
			if not Entities.Contains(a.npc) or not Entity.IsAlive(a.npc) or not NPC.IsAttacking(a.npc)
				or a.target ~= PILOT.attack_target(a.npc) then valid = false break end
		end
		if valid then
			return tm
		end
	end
	local me = PILOT.unit_stat(hero, t)
	tm = {hero = hero, list = {}, dps = 0, at = t, until_t = t + 0.25,
		hull = NPC.GetHullRadius(hero) or 24, arm = NPC.GetArmorDamageMultiplier(hero) or 1,
		hit = math.max(1, me.dmg), aps = me.aps, rng = me.rng, ms = me.ms, cap = (Entity.GetMaxHealth(hero) or 4000) * 0.25}
	if fight.brawl then return tm end
	local ok_r, allies = pcall(Heroes.InRadius, Vector(hx, hy, 0), 1200, Entity.GetTeamNum(hero), Enum.TeamType.TEAM_FRIEND, true, true)
	if ok_r and type(allies) == "table" then
		for _, a in ipairs(allies) do
			if a ~= hero and Entities.Contains(a) and Entity.IsAlive(a) and not Entity.IsDormant(a)
				and not NPC.IsIllusion(a) and NPC.IsAttacking(a) then
				local pos, s = Entity.GetAbsOrigin(a), PILOT.unit_stat(a, t)
				local dps = math.max(0, s.dmg * s.aps)
				tm.list[#tm.list + 1] = {npc = a, target = PILOT.attack_target(a), x = pos.x, y = pos.y,
					hull = NPC.GetHullRadius(a) or 24, rng = s.rng, dps = dps}
				tm.dps = tm.dps + dps
			end
		end
	end
	PILOT.team_c = tm
	return tm
end

function PILOT.share(tm, u, s, my_gap)
	if #tm.list == 0 then return 1, 0 end
	local target = PILOT.attack_target(u.npc)
	local share, support = 1, 0
	local mine = 1 / (1 + math.max(0, my_gap) / 150)
	local sum = mine
	for _, a in ipairs(tm.list) do
		local gap = fight.dist(a.x, a.y, u.x, u.y) - (u.hull or 24) - a.hull
		local helping = gap <= a.rng and (not a.target or a.target == u.npc)
		if helping then support = support + a.dps * (a.target and 0.65 or 0.3) end
		if gap <= s.rng then
			if target == a.npc then
				share = 0.55
			elseif not target then
				sum = sum + 1
			end
		end
	end
	if not target then
		share = math.max(0.3, mine / sum)
	end
	return share, support
end

