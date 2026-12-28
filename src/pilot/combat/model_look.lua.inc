function PILOT.model_arts(hero, t, arts)
	local seen, out, age = run.model_seen, {}, {}
	local mana = NPC.GetMana(hero) or 0
	for i, names in ipairs(arts) do
		local ab
		for _, name in ipairs(names) do
			local found = NPC.GetAbility(hero, name)
			if found and not (Ability.IsHidden and Ability.IsHidden(found)) and (Ability.GetLevel(found) or 0) > 0 then ab = found break end
		end
		local level = ab and Ability.GetLevel(ab) or 0
		if level <= 0 then ab, seen.cast[i] = nil, nil end
		local cd = ab and Ability.GetCooldown(ab) or 0
		if cd > (seen.cd[i] or 0) + 0.3 then seen.cast[i] = t end
		seen.cd[i] = cd
		out[#out + 1] = ab and cd <= 0 and mana >= (Ability.GetManaCost(ab) or 0) and 1 or 0
		out[#out + 1] = level / 4
		out[#out + 1] = math.min(cd, 20) / 10
		age[i] = seen.cast[i] and t >= seen.cast[i] and math.min((t - seen.cast[i]) * 30, 300) or 300
	end
	return out, age
end

function PILOT.model_drop(hp, t)
	local list = run.model_seen.hp
	while list[1] and (list[1].t > t or t - list[1].t > 1.25) do table.remove(list, 1) end
	local old = hp
	for _, s in ipairs(list) do
		if t - s.t >= 0.95 then old = s.hp end
	end
	if list[1] and t - list[1].t < 0.95 then old = hp end
	list[#list + 1] = {t = t, hp = hp}
	return old - hp
end

function PILOT.model_motion(hx, hy, t)
	local seen = run.model_seen
	local prev = seen.sample
	local dx, dy = 0, 0
	if prev and t > prev.t and t - prev.t <= 0.400001 then
		dx, dy = (hx - prev.x) / 100, (hy - prev.y) / 100
	end
	seen.sample = {x = hx, y = hy, t = t}
	local length = math.sqrt(dx * dx + dy * dy)
	local scale = 2 / math.max(2, length)
	return {dx * scale, dy * scale, length * scale, 0, 0, 0}
end

function PILOT.model_look(hero, units, t, brain)
	local pos = Entity.GetAbsOrigin(hero)
	local hx, hy = pos.x, pos.y
	local room = PILOT.model_motion(hx, hy, t)
	local cap = math.max(1, Entity.GetMaxHealth(hero) or 1)
	local life = Entity.GetHealth(hero) or 0
	local blow = math.max(1, (NPC.GetMinDamage(hero) or 0) + (NPC.GetBonusDamage(hero) or 0))
	local arts, age = PILOT.model_arts(hero, t, brain.arts)
	local drop = PILOT.model_drop(life / cap, t)
	local near = {}
	for _, u in ipairs(fight.enemies(hero, pos, 1600)) do
		local hurt = NPC.GetMinDamage(u.npc) or 0
		if u.max_hp > 30 and not u.decoy and (hurt > 0 or u.big) then
			near[#near + 1] = {u = u, hurt = hurt, d = fight.dist(hx, hy, u.x, u.y), i = #near}
		end
	end
	table.sort(near, function(a, b)
		if a.d == b.d then return a.i < b.i end
		return a.d < b.d
	end)
	if not near[1] or near[1].d > 1200 then return end
	local look = {foes = {}, mates = {}, ray = {}}
	local aim = run.focus or (run.last_move and run.last_move.attack_target) or run.model_seen.aim
	run.model_seen.aim = aim
	local mark = near[1]
	local close, mid, far, close_hp, mid_hp, boss_d, threat = 0, 0, 0, 0, 0, 2, 0
	for i = 1, math.min(12, #near) do
		local n = near[i]
		local u, d = n.u, n.d
		local rng = NPC.GetAttackRange(u.npc) or 0
		local boss = NPC.IsBoss(u.npc) == true
		if d < 250 then close, close_hp = close + 1, close_hp + u.hp end
		if d < 400 then mid, mid_hp = mid + 1, mid_hp + u.hp end
		if d < 700 then far = far + 1 end
		if u.npc == aim then mark = n end
		if boss then boss_d = math.min(boss_d, d / 1000) end
		if d < rng + 150 then threat = threat + math.min(n.hurt, 600) end
		look.foes[i] = {1, (u.x - hx) / 1000, (u.y - hy) / 1000, d / 1000, math.min(u.hp, 5000) / 2000, u.hp / u.max_hp, math.min(n.hurt, 600) / 200,
			rng / 600, (NPC.GetBaseSpeed(u.npc) or 0) / 400, boss and 1 or 0, u.npc == aim and 1 or 0,
			math.max(-2, math.min(2, (u.vx or 0) * 0.002)), math.max(-2, math.min(2, (u.vy or 0) * 0.002)), math.log(1 + u.hp) / 10}
	end
	look.me = {life / cap, life / 3000, (NPC.GetMana(hero) or 0) / math.max(1, NPC.GetMaxMana(hero) or 1), drop, (NPC.GetCurrentLevel(hero) or 1) / 30, blow / 500, math.min(12, #near) / 12}
	table.move(arts, 1, 12, 8, look.me)
	local mates = {}
	for _, h in ipairs(Heroes.GetAll()) do
		if h ~= hero and Entity.GetTeamNum(h) == Entity.GetTeamNum(hero) and Entity.IsAlive(h) and not NPC.IsIllusion(h) then
			local p = Entity.GetAbsOrigin(h)
			local d = fight.dist(hx, hy, p.x, p.y)
			if d < 3000 then
				local x, y = math.floor(p.x - hx + 0.5), math.floor(p.y - hy + 0.5)
				mates[#mates + 1] = {i = #mates, d = x*x + y*y, x = x, y = y, hp = (Entity.GetHealth(h) or 0) / math.max(1, Entity.GetMaxHealth(h) or 1)}
			end
		end
	end
	table.sort(mates, function(a, b) return a.d < b.d or (a.d == b.d and a.i < b.i) end)
	for i = 1, 3 do
		local m = mates[i]
		table.move(m and {1, m.x / 1500, m.y / 1500, m.hp} or {0, 0, 0, 0}, 1, 4, 4 * i - 3, look.mates)
	end
	local H = __require("assets.dc_hazard")
	local armed = #H.active_list() > 0
	local function harm(x, y)
		if not armed then return 0 end
		local q = H.query(x, y, t, nil, nil, hero)
		return q.count > 0 and 1 / (1 + q.min_tti) or 0
	end
	local shelter = 2500
	for _, z in ipairs(H.safe_zones()) do
		local d = z.x and z.y and fight.dist(hx, hy, z.x, z.y) or math.huge
		if d < shelter then
			shelter = d
			room[4], room[5], room[6] = (z.x - hx) / math.max(1, d), (z.y - hy) / math.max(1, d), math.max(1, d) / 1000
		end
	end
	local gm = run.gamemode and Entities.Contains(run.gamemode) and run.gamemode
	local phase = gm and Entity.GetField(gm, "m_eCurrentGameState")
	local round = gm and Entity.GetField(gm, "m_nCurrentRoundNumber")
	local over = backstage_open()
	if type(phase) == "number" then over = phase ~= 0 and phase ~= 2 end
	local name = (run.encounter or ""):lower()
	local duel = wants("DefeatBoss") or name:find("_automaton", 1, true) ~= nil or name:find("cogliacci", 1, true) ~= nil or name:find("aghanim", 1, true) ~= nil
	room[7], room[8], room[9], room[10] = harm(hx, hy), not duel and not over and 1 or 0, duel and not over and 1 or 0, over and 1 or 0
	room[11], room[12] = name:find("holdout", 1, true) and 1 or 0, type(round) == "number" and round / 15 or 0
	look.room = room
	for i = 1, 16 do
		local ux, uy = PILOT.net.side[i][1], PILOT.net.side[i][2]
		look.ray[i] = {1, harm(hx + ux * 150, hy + uy * 150), harm(hx + ux * 300, hy + uy * 300), harm(hx + ux * 500, hy + uy * 500)}
	end
	look.near = {close / 5, mid / 8, far / 12, math.log(1 + mid_hp) / 12, math.log(1 + close_hp) / 12, math.min(near[1].u.hp / blow, 40) / 20, boss_d,
		threat / cap * 3, age[1] / 100, age[2] / 100, age[3] / 100, age[4] / 100, age[1] <= 12 and 1 or 0, age[2] <= 12 and 1 or 0,
		math.min(mark.u.hp / blow, 40) / 20, mark.d / 1000, mark.u.hp / mark.u.max_hp, NPC.IsBoss(mark.u.npc) == true and 1 or 0}
	return look
end

