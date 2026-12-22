__loaders["assets.dc_team"] = function()
local team = {}
local function all_heroes() return __require("assets.dc_fight").heroes() end
local STATS = __require("assets.dc_stats")
local function norm_hero_name(hero_or_name)
	local s
	if type(hero_or_name) == "string" then
		s = hero_or_name
	elseif hero_or_name and Entity.IsEntity and Entities.Contains(hero_or_name) and Entity.IsEntity(hero_or_name) then
		local ok, un = pcall(NPC.GetUnitName, hero_or_name)
		s = ok and un or ""
	else
		s = ""
	end
	s = s:lower():gsub("^npc_dota_hero_", "")
	return s == "largo_dc" and "largo" or s
end
team.hero_key = norm_hero_name
team.ROLE_AFFINITY = {
	TANK_AURA = {
		axe = 100, legion_commander = 95, largo = 90, shredder = 90, mars = 88,
		kunkka = 86, bristleback = 86, dawnbreaker = 84, dark_seer = 82,
		sven = 78, spirit_breaker = 76, ursa = 64, marci = 60,
	},
	SUPPORT_HEAL = {
		largo = 100, dazzle = 96, oracle = 94, witch_doctor = 92,
		keeper_of_the_light = 88, crystal_maiden = 86, dark_seer = 80,
		dawnbreaker = 55,
	},
	CARRY_AOE = {
		venomancer = 98, gyrocopter = 95, snapfire = 92, hoodwink = 90,
		lina = 88, bex = 86, invoker = 85, muerta = 84, kunkka = 82,
		shredder = 80, dark_seer = 78, sniper = 76, mirana = 74,
		techies = 72, crystal_maiden = 70,
	},
	CARRY_BOSS = {
		marci = 96, sniper = 94, muerta = 92, mirana = 90, hoodwink = 88,
		troll_warlord = 88, ursa = 86, windrunner = 85, kez = 84,
		void_spirit = 82, arc_warden = 82, legion_commander = 80,
		lina = 78, gyrocopter = 76, venomancer = 74,
	},
}
team.BOT_TIER_BONUS = {
	largo = 14, venomancer = 13, axe = 13, legion_commander = 11,
	marci = 10, hoodwink = 10, mirana = 9, muerta = 9, snapfire = 8,
	gyrocopter = 8, crystal_maiden = 8, dark_seer = 8, shredder = 8,
	sniper = 7, kunkka = 7, lina = 6, void_spirit = 6,
}
team.SUPPORT_MIN = 60
team.PRIMARY_ROLE = {
	axe = "TANK_AURA", shredder = "TANK_AURA", mars = "TANK_AURA",
	legion_commander = "TANK_AURA", bristleback = "TANK_AURA", dawnbreaker = "TANK_AURA",
	kunkka = "TANK_AURA", sven = "TANK_AURA", spirit_breaker = "TANK_AURA",
	largo = "SUPPORT_HEAL", dazzle = "SUPPORT_HEAL", oracle = "SUPPORT_HEAL",
	witch_doctor = "SUPPORT_HEAL", crystal_maiden = "SUPPORT_HEAL",
	dark_seer = "SUPPORT_HEAL", keeper_of_the_light = "SUPPORT_HEAL",
	venomancer = "CARRY_AOE", gyrocopter = "CARRY_AOE", snapfire = "CARRY_AOE",
	hoodwink = "CARRY_AOE", lina = "CARRY_AOE", bex = "CARRY_AOE",
	invoker = "CARRY_AOE", techies = "CARRY_AOE",
	marci = "CARRY_BOSS", sniper = "CARRY_BOSS", muerta = "CARRY_BOSS",
	mirana = "CARRY_BOSS", troll_warlord = "CARRY_BOSS", ursa = "CARRY_BOSS",
	windrunner = "CARRY_BOSS", kez = "CARRY_BOSS", void_spirit = "CARRY_BOSS",
	arc_warden = "CARRY_BOSS",
}
function team.hero_primary_role(name)
	local k = norm_hero_name(name):gsub("_dc$", "")
	return team.PRIMARY_ROLE[k] or "CARRY_AOE"
end
function team.role_score(name, role)
	local k = norm_hero_name(name):gsub("_dc$", "")
	local tbl = team.ROLE_AFFINITY[role]
	return (tbl and tbl[k]) or 0
end
local _role_cache = {f = -1, team_num = -1, map = nil, by_role = nil}
local function dist2d(ax, ay, bx, by)
	local dx, dy = ax - bx, ay - by
	return math.sqrt(dx * dx + dy * dy)
end
local function health_frac(h)
	return Entity.GetHealth(h) / math.max(1, Entity.GetMaxHealth(h))
end
local function is_teammate(h, my_team)
	return h and Entities.Contains(h) and Entity.IsEntity(h) and not NPC.IsIllusion(h) and Entity.GetTeamNum(h) == my_team
end
local function is_live_ally(h, hero, my_team)
	return h and h ~= hero and Entities.Contains(h) and Entity.IsEntity(h) and Entity.IsAlive(h) and not Entity.IsDormant(h)
		and not NPC.IsIllusion(h) and Entity.GetTeamNum(h) == my_team
end
function team.roles(hero)
	if not hero or not Entities.Contains(hero) or not Entity.IsEntity(hero) then return "CARRY_AOE", {}, {} end
	local f = GlobalVars and GlobalVars.GetFrameCount and GlobalVars.GetFrameCount() or math.floor(GameRules.GetGameTime() * 10)
	local my_team = Entity.GetTeamNum(hero)
	local my_idx = Entity.GetIndex(hero)
	if _role_cache.f == f and _role_cache.team_num == my_team and _role_cache.map then
		return _role_cache.map[my_idx] or "CARRY_AOE", _role_cache.map, _role_cache.by_role
	end
	local roster = {}
	for _, h in ipairs(all_heroes()) do
		if is_teammate(h, my_team) then
			local idx = Entity.GetIndex(h)
			roster[#roster + 1] = {
				npc = h,
				idx = idx,
				key = norm_hero_name(h),
				ranged = NPC.IsRanged(h),
				max_hp = Entity.GetMaxHealth(h) or 600,
			}
		end
	end
	table.sort(roster, function(a, b) return a.idx < b.idx end)
	local map, by_role = {}, {}
	local assigned = {}
	local function pick_best_for(role, min_sc)
		local best_e, best_sc = nil, (min_sc or 0) - 0.001
		for i = 1, #roster do
			local e = roster[i]
			if not assigned[e.idx] then
				local sc = team.role_score(e.key, role)
				if role == "TANK_AURA" and not e.ranged then
					sc = sc + 15 + math.min(20, e.max_hp / 250)
				elseif role == "SUPPORT_HEAL" and e.ranged then
					sc = sc + 5
				elseif (role == "CARRY_AOE" or role == "CARRY_BOSS") and e.ranged then
					sc = sc + 8
				end
				if sc > best_sc then
					best_sc, best_e = sc, e
				end
			end
		end
		if best_e then
			assigned[best_e.idx] = true
			map[best_e.idx] = role
			by_role[role] = best_e.npc
		end
	end
	if #roster == 1 then
		local e = roster[1]
		local r = (team.role_score(e.key, "TANK_AURA") >= 80 and not e.ranged) and "TANK_AURA" or "CARRY_AOE"
		map[e.idx] = r
		by_role[r] = e.npc
	else
		for _, e in ipairs(roster) do
			if e.key == "largo" then
				assigned[e.idx], map[e.idx], by_role.SUPPORT_HEAL = true, "SUPPORT_HEAL", e.npc
				break
			end
		end
		pick_best_for("TANK_AURA")
		if not by_role.SUPPORT_HEAL then pick_best_for("SUPPORT_HEAL", team.SUPPORT_MIN) end
		pick_best_for("CARRY_AOE")
		pick_best_for("CARRY_BOSS")
		for i = 1, #roster do
			local e = roster[i]
			if not assigned[e.idx] then
				map[e.idx] = "CARRY_AOE"
			end
		end
	end
	_role_cache.f = f
	_role_cache.team_num = my_team
	_role_cache.map = map
	_role_cache.by_role = by_role
	return map[my_idx] or "CARRY_AOE", map, by_role
end
local rally
function team.regroup(hero, pos, exit, left, stage, t)
	if not hero or not Entity.IsAlive(hero) or not exit or not left or left <= 10 then
		rally = nil
		return
	end
	if rally and (rally.hero ~= hero or rally.stage ~= stage or t < rally.t or t - rally.t > 1.0) then rally = nil end
	local allies = {}
	local teamnum = Entity.GetTeamNum(hero)
	local gate = dist2d(pos.x, pos.y, exit.x, exit.y)
	local speed = math.max(190, NPC.GetMoveSpeed(hero) or 300)
	for _, a in ipairs(all_heroes()) do
		if a ~= hero and Entity.IsEntity(a) and Entity.IsAlive(a) and not Entity.IsDormant(a)
			and Entity.GetTeamNum(a) == teamnum and not NPC.IsIllusion(a)
			and not NPC.HasState(a, Enum.ModifierState.MODIFIER_STATE_OUT_OF_GAME) then
			local p = Entity.GetAbsOrigin(a)
			if p and math.abs((p.z or 0) - (pos.z or 0)) <= 350 then
				local d = dist2d(pos.x, pos.y, p.x, p.y)
				local de = dist2d(exit.x, exit.y, p.x, p.y)
				if d <= 6800 and de <= gate + 750 and de <= 6500 then
					allies[#allies + 1] = {npc = a, p = p, d = d, gate = de}
				end
			end
		end
	end
	local best, rank
	for _, a in ipairs(allies) do
		local n = 0
		for _, b in ipairs(allies) do
			if (a.p.x - b.p.x) ^ 2 + (a.p.y - b.p.y) ^ 2 <= 1350 ^ 2 then n = n + 1 end
		end
		if n >= 2 then
			local score = n * 9000 - a.d - 0.42 * a.gate + (rally and rally.ally == a.npc and 460 or 0)
			if not rank or score > rank then best, rank = a, score end
		end
	end
	if not best or best.d <= (rally and 790 or (NPC.IsRanged(hero) and 1440 or 1720))
		or left < 5 + 1.23 * (math.max(0, best.d - 650) + best.gate) / speed then
		rally = nil
		return
	end
	if not rally then rally = {hero = hero, stage = stage} end
	rally.t, rally.ally = t, best.npc
	return best.p
end
function team.formation(hero, units)
	if not hero or not Entity.IsAlive(hero) then return nil end
	local my_role, _, by_role = team.roles(hero)
	local my_team = Entity.GetTeamNum(hero)
	local hpos = Entity.GetAbsOrigin(hero)
	local hx, hy, hz = hpos.x, hpos.y, hpos.z or 0
	local allies = {}
	local sum_x, sum_y, cnt = 0, 0, 0
	local hurt_ally, hurt_hp = nil, 0.55
	for _, h in ipairs(all_heroes()) do
		if is_live_ally(h, hero, my_team) then
			local p = Entity.GetAbsOrigin(h)
			if p and math.abs((p.z or hz) - hz) <= 350 then
				local d = dist2d(hx, hy, p.x, p.y)
				if d <= 2400 then
					local ahp = health_frac(h)
					allies[#allies + 1] = {npc = h, x = p.x, y = p.y, hp = ahp, d = d}
					sum_x, sum_y, cnt = sum_x + p.x, sum_y + p.y, cnt + 1
					if ahp < hurt_hp and d <= 1500 then
						hurt_hp, hurt_ally = ahp, allies[#allies]
					end
				end
			end
		end
	end
	if cnt == 0 then return nil end
	local anc_x, anc_y = sum_x / cnt, sum_y / cnt
	local tank_u = by_role.TANK_AURA
	if tank_u and tank_u ~= hero and Entities.Contains(tank_u) and Entity.IsEntity(tank_u) and Entity.IsAlive(tank_u) and not Entity.IsDormant(tank_u) then
		local tp = Entity.GetAbsOrigin(tank_u)
		if tp and math.abs((tp.z or hz) - hz) <= 350 and dist2d(hx, hy, tp.x, tp.y) <= 2200 then
			anc_x, anc_y = tp.x, tp.y
		end
	end
	local leader
	if my_role ~= "TANK_AURA" and team.hero_primary_role(NPC.GetUnitName(hero)) == "SUPPORT_HEAL" then
		local best = -math.huge
		for _, a in ipairs(allies) do
			local role = team.hero_primary_role(NPC.GetUnitName(a.npc))
			if role ~= "SUPPORT_HEAL" and a.d <= 1800 then
				local dps = math.max(1, (NPC.GetMinDamage(a.npc) or 0) + (NPC.GetBonusDamage(a.npc) or 0))
					* (NPC.GetAttacksPerSecond and NPC.GetAttacksPerSecond(a.npc, false) or 1)
				local weight = math.min(750, dps) + (role == "TANK_AURA" and 190 or 0) + a.hp * 90 - a.d * 0.12
				if weight > best then leader, best = a, weight end
			end
		end
		if leader then
			anc_x, anc_y = leader.x, leader.y
			my_role = "SUPPORT_HEAL"
		end
	end
	local ex, ey, en = 0, 0, 0
	if units and #units > 0 then
		for i = 1, #units do
			local u = units[i]
			if dist2d(hx, hy, u.x, u.y) <= 1600 then
				local w = u.big and 3 or 1
				ex, ey, en = ex + u.x * w, ey + u.y * w, en + w
			end
		end
	end
	local ideal_x, ideal_y = nil, nil
	if my_role ~= "TANK_AURA" and en > 0 then
		local ecx, ecy = ex / en, ey / en
		local bx, by = anc_x - ecx, anc_y - ecy
		local bl = math.sqrt(bx * bx + by * by)
		if bl > 30 then
			local offset = leader and (NPC.IsRanged(hero) and 315 or 175) or 520
			ideal_x = anc_x + (bx / bl) * offset
			ideal_y = anc_y + (by / bl) * offset
		end
	end
	local int_x, int_y = nil, nil
	if my_role == "TANK_AURA" and hurt_ally and units and #units > 0 then
		local px, py, pn = 0, 0, 0
		for i = 1, #units do
			local u = units[i]
			if dist2d(hurt_ally.x, hurt_ally.y, u.x, u.y) <= 560 then
				px, py, pn = px + u.x, py + u.y, pn + 1
			end
		end
		if pn >= 1 then
			int_x = (hurt_ally.x + px / pn) * 0.5
			int_y = (hurt_ally.y + py / pn) * 0.5
		end
	end
	return {
		my_role = my_role, leader = leader,
		anchor_x = anc_x, anchor_y = anc_y,
		team_x = sum_x / cnt, team_y = sum_y / cnt,
		ideal_x = ideal_x, ideal_y = ideal_y,
		intercept_x = int_x, intercept_y = int_y,
		allies_n = cnt,
	}
end
function team.formation_cost(fctx, x, y)
	if not fctx then return 0 end
	if fctx.my_role == "TANK_AURA" then
		local c = 0
		if fctx.intercept_x then
			local di = dist2d(x, y, fctx.intercept_x, fctx.intercept_y)
			c = c + math.min(2.0, di / 420)
		end
		local dt = dist2d(x, y, fctx.team_x, fctx.team_y)
		if dt > 1100 then
			c = c + math.min(1.6, (dt - 1100) / 500)
		end
		return c
	end
	local c = 0
	local da = dist2d(x, y, fctx.anchor_x, fctx.anchor_y)
	if da > 850 then
		c = c + math.min(2.1, (da - 850) / 360)
	elseif da < 260 then
		c = c + 0.35 * (260 - da) / 260
	end
	if fctx.ideal_x then
		local did = dist2d(x, y, fctx.ideal_x, fctx.ideal_y)
		c = c + math.min(1.0, did / 680)
	end
	return c
end
local PRIO_PATTERNS = {
	{"death_prophet", 770},
	{"stun_frog", 760},
	{"bubble_frog", 745},
	{"bubble_cannon", 745},
	{"frog_shaman", 735},
	{"giga_melee_frog", 725},
	{"giga_frog", 715},
	{"automaton", 710},
	{"cosmic_horror", 690},
	{"side_gunner", 520},
}
local function is_boss_name(ln)
	if ln == "" then return false end
	if ln:find("dagger", 1, true) or ln:find("bounce_ball", 1, true) or ln:find("thinker", 1, true)
		or ln:find("crate", 1, true) or ln:find("vase", 1, true) or ln:find("chest", 1, true) then
		return false
	end
	return ln:find("cogliacci", 1, true) ~= nil
		or ln:find("_automaton$") ~= nil
		or ln:find("^npc_dota_boss_") ~= nil
		or ln:find("dark_carnival_boss", 1, true) ~= nil
		or ln:find("puppet_king", 1, true) ~= nil
		or ln:find("showstopper", 1, true) ~= nil
end
function team.target_score(u)
	if not u or u.decoy then return -999 end
	local name = (u.name or ""):lower()
	local score = 0
	if u.prio_destroy then
		score = u.prio_destroy
	elseif u.hero then
		score = 1050
	elseif u.big and (is_boss_name(name) or (NPC.IsBoss and u.npc and NPC.IsBoss(u.npc))) then
		score = 1000
	else
		for i = 1, #PRIO_PATTERNS do
			local p = PRIO_PATTERNS[i]
			if name:find(p[1], 1, true) then
				score = p[2]
				break
			end
		end
		if score == 0 then
			if u.ranged or u.caster then
				score = 420
			elseif u.big or (u.hits_to_kill or 0) >= 6 then
				score = 240
			else
				score = 100
			end
		end
	end
	local max_hp = (u.npc and Entity.GetMaxHealth(u.npc)) or math.max(1, u.hp or 1)
	local hp_frac = (u.hp or max_hp) / math.max(1, max_hp)
	score = score + (1 - hp_frac) * 65
	return score
end
local pending, pending_count, last_launch = {}, 0, nil
function team.ally_shot(hero, data, t)
	if not (hero and data and data.isAttack and (data.moveSpeed or 0) > 0) then return end
	local a, n = data.source, data.target
	if not a or not n or a == hero or not Entity.IsEntity(a) or not Entity.IsEntity(n)
		or not Entity.IsNPC(a) or not Entity.IsNPC(n) or not NPC.IsHero(a)
		or Entity.GetTeamNum(a) ~= Entity.GetTeamNum(hero) or Entity.GetTeamNum(n) == Entity.GetTeamNum(a)
		or NPC.IsIllusion(a) or __require("assets.dc_fight").is_double(a)
		or not Entity.IsAlive(n) or Entity.IsDormant(n) or not NPC.IsVisible(n) then return end
	local p, q = Entity.GetAbsOrigin(a), Entity.GetAbsOrigin(n)
	if not p or not q or math.abs(p.z - q.z) > 300 then return end
	local eta = dist2d(p.x, p.y, q.x, q.y) / data.moveSpeed
	if eta <= 0 or eta > 0.45 then return end
	local amount = (NPC.GetMinDamage(a) or 0) + (NPC.GetBonusDamage(a) or 0)
	local mult = NPC.GetArmorDamageMultiplier and NPC.GetArmorDamageMultiplier(n)
	if type(mult) ~= "number" or mult <= 0 then return end
	amount = math.floor(amount * math.min(1, mult))
	if amount <= 0 or amount < Entity.GetHealth(n) then return end
	if not last_launch or t < last_launch or t - last_launch > 0.5 or pending_count >= 32 then
		pending, pending_count = {}, 0
	end
	last_launch = t
	local old = pending[n]
	if not old then pending_count = pending_count + 1 end
	if not old or old.impact < t or old.impact > t + eta then
		pending[n] = {start = t, impact = t + eta, damage = amount}
	end
end

function team.covered(u, t)
	local hit = t and pending[u.npc]
	return hit and t >= hit.start and t < hit.impact and u.hp and u.hp > 0 and hit.damage >= u.hp
		and not (u.big or u.hero or u.elite or u.prio_destroy or u.attack_only or u.no_basic_attack or u.immune)
end

function team.priority_target(units, t)
	if not units or #units == 0 then return nil end
	local best, best_sc, best_idx = nil, -1e9, math.huge
	for i = 1, #units do
		local u = units[i]
		if u.visible ~= false and not u.decoy and u.npc and Entities.Contains(u.npc) then
			local sc = team.target_score(u)
			if t and #units > 1 and sc < 550 and team.covered(u, t) then sc = sc - 100 end
			local idx = Entity.GetIndex(u.npc) or 0
			if sc > best_sc + 0.01 or (math.abs(sc - best_sc) <= 0.01 and idx < best_idx) then
				best, best_sc, best_idx = u, sc, idx
			end
		end
	end
	return best
end
function team.should_yield_hp_orb(hero, orb_pos)
	if not hero or not orb_pos then return false end
	local my_hp = health_frac(hero)
	if my_hp <= 0.72 then return false end
	local my_team = Entity.GetTeamNum(hero)
	for _, h in ipairs(all_heroes()) do
		if is_live_ally(h, hero, my_team) then
			local ahp = health_frac(h)
			if ahp < 0.55 then
				local ap = Entity.GetAbsOrigin(h)
				if ap and dist2d(ap.x, ap.y, orb_pos.x, orb_pos.y) <= 700 then
					return true
				end
			end
		end
	end
	return false
end
function team.optional_group_ok(hero, obj_pos)
	if not hero or not Entity.IsAlive(hero) then return false end
	local diff = tonumber(STATS and STATS.read_difficulty and STATS.read_difficulty()) or 1
	if diff < 3 then return true end
	local my_team = Entity.GetTeamNum(hero)
	local hpos = Entity.GetAbsOrigin(hero)
	local ref = obj_pos or hpos
	local total_team, alive_team, near_allies, hp_sum = 0, 0, 0, 0
	for _, h in ipairs(all_heroes()) do
		if is_teammate(h, my_team) then
			total_team = total_team + 1
			if Entity.IsAlive(h) and not Entity.IsDormant(h) then
				alive_team = alive_team + 1
				local ahp = health_frac(h)
				hp_sum = hp_sum + ahp
				if h ~= hero then
					local ap = Entity.GetAbsOrigin(h)
					if ap and (dist2d(ap.x, ap.y, hpos.x, hpos.y) <= 1850 or dist2d(ap.x, ap.y, ref.x, ref.y) <= 1850) then
						near_allies = near_allies + 1
					end
				end
			end
		end
	end
	if total_team <= 2 then
		return alive_team > 0 and (hp_sum / alive_team) > 0.55
	end
	local req_allies = math.min(2, alive_team - 1)
	if near_allies < req_allies then return false end
	if alive_team == 0 or (hp_sum / alive_team) <= 0.55 then return false end
	return true
end
function team.reset()
	rally = nil
	_role_cache.f = -1
	_role_cache.team_num = -1
	_role_cache.map = nil
	_role_cache.by_role = nil
end
return team
end

