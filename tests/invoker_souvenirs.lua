local f = assert(io.open(assert(arg[1]), "rb"))
local src = f:read("a"):gsub("\r\n", "\n")
f:close()
local function cut(a, b, env, tail)
	local i = assert(src:find(a, 1, true), a)
	local j = assert(src:find(b, i + #a, true), b)
	return assert(load(src:sub(i, j - 1) .. (tail or ""), "s", "t", setmetatable(env, {__index = _G})))()
end
local function dist(a, b, c, d) return math.sqrt((a - c) ^ 2 + (b - d) ^ 2) end
local yes, no = function() return true end, function() return false end

local field, scepter, beh, count = 2, true, 0, 3
local cataclysm = cut("local function inv_has_cataclysm(", "local function inv_hero_forward(", {NPC = {HasScepter = function() return scepter end},
	Entity = {GetField = function() if field == nil then error("no field") end return field end}, B_UNIT = 8, has = function(a, b) return a & b ~= 0 end,
	Ability = {GetBehavior = function() return beh end, GetLevelSpecialValueFor = function() return count end}}, "\nreturn inv_has_cataclysm")
assert(not cataclysm("h", "ss"), "another upgrade is not Cataclysm even if the count is listed")
field = 3
assert(cataclysm("h", "ss"), "the chosen Cataclysm")
scepter = false
assert(not cataclysm("h", "ss"), "no scepter")
field, scepter = nil, true
assert(not cataclysm("h", "ss"), "an unreadable choice falls back to the way the spell is cast")
beh = 8
assert(cataclysm("h", "ss"))

local relics, casts, mem = {}, {}, {fail_until = {}}
local fight = {has_relic = function(_, k) return relics[k] == true end, nearest = function(_, _, us) return us[1] end, brawl = true, heroes = function() return {} end,
	best_unit = function() return nil end, volley_target = yes, expected_health = function(_, hp) return hp end, target_ready = yes, reflecting = no, cast_route_ok = yes,
	best_circle = function() return nil, nil, -1, 0 end, best_line = function(_, _, us) return us[1].x, us[1].y, 1, 1 end}
local ONE = setmetatable({}, {__index = function() return 1 end})
local refuse = false
local eval = cut("local function inv_lifted(", "function fight.invoker_pick_aghanim(", {fight = fight, dist = dist, origin = function() return 0, 0 end, invoker_mem = mem, inv_valid_ab = yes,
	special = function() return 0 end, inv_latency = function() return 0 end, inv_has_cataclysm = yes, inv_has_quas_scepter = no, inv_is_invis = no, disabled = no,
	inv_clamp_pos = function(_, _, x, y) return {x = x, y = y} end, inv_safe_cast_pos = function(_, _, p) casts[#casts + 1] = p return true end,
	inv_safe_cast_target = function(_, _, n) casts[#casts + 1] = n return true end, inv_record_cast = no, mark = no, attack_damage = function() return 100 end,
	GameRules = {GetGameTime = function() return 10 end}, Enum = {ModifierState = ONE}, Modifier = {GetDieTime = function() return 0 end},
	Entity = {GetAbsOrigin = function() return {x = 0, y = 0, z = 0} end, IsEntity = yes, IsAlive = yes, IsDormant = no, IsSameTeam = yes},
	NPC = {GetCastRangeBonus = function() return 0 end, HasModifier = no, IsIllusion = no, IsStunned = no, HasState = no, GetAttacksPerSecond = function() return 1 end,
		GetAttackRange = function() return 600 end, GetAttackRangeBonus = function() return 0 end},
	Ability = {GetCastRange = function() return 700 end, GetCastPoint = function() return 0 end, CastTarget = function() return not refuse end}}, "\nreturn inv_eval_cast")
local function mob(x, y, more)
	local u = {x = x, y = y, vx = 0, vy = 0, hp = 1000, weight = 1, hull = 24}
	u.npc = u
	for k, v in pairs(more or {}) do u[k] = v end
	return u
end
local function score(canon, units, more)
	local ctx = {units = units, hp = 1, mana = 1, tag = "t"}
	for k, v in pairs(more or {}) do ctx[k] = v end
	local ok, n = eval("hero", canon, canon, ctx, false)
	return ok and n or 0
end
local function gain(relic, canon, units)
	relics = {}
	local before = score(canon, units)
	relics = {[relic] = true}
	return score(canon, units) - before
end
local pack = {mob(300, 0), mob(0, 300), mob(-300, 0), mob(0, -300)}
assert(gain("emberfall_gauntlets", "invoker_alacrity", pack) == 12 and gain("emberfall_gauntlets", "invoker_alacrity", {pack[1]}) == 0, "Alacrity rises on a pack")
assert(gain("resounding_gong", "invoker_deafening_blast", pack) > 20 and gain("resounding_gong", "invoker_deafening_blast", {mob(700, 0)}) == 0, "Blast counts all sides")
local wide = {mob(500, 0), mob(500, 450), mob(500, -450)}
assert(gain("meteoric_lodestone", "invoker_chaos_meteor", wide) == 8 and gain("meteoric_lodestone", "invoker_chaos_meteor", {wide[1]}) == 0, "Meteor counts enemies beside its path")
local weak = {mob(400, 0, {hp = 90}), mob(500, 0), mob(450, 100)}
assert(gain("frostbound_compass", "invoker_cold_snap", weak) == 102 and gain("frostbound_compass", "invoker_cold_snap", {weak[1]}) == 0, "Cold Snap shatters inside a group")
relics = {}

refuse = true
assert(not eval("hero", "invoker_sun_strike", "ss", {units = pack, big = true}, true) and mem.fail_until.invoker_sun_strike == 11, "a refused cast is not repeated every step")

local function aim(units, range) return fight.invoker_meteor_aim(0, 0, units, nil, range or 700, 1.3) end
local x, _, _, hits = aim({mob(100, 0), mob(1100, 0), mob(1100, 60), mob(1100, -60)}, 1200)
assert(hits == 3 and x > 600, "an enemy the meteor flies over is not counted: " .. hits)
x, _, _, hits = aim({mob(400, 0), mob(1000, 0)})
assert(hits == 2 and x >= 235 and x <= 675, "the roll reaches the second enemy")
local crowd = {}
for i = 1, 12 do crowd[i] = mob(-400 * math.cos(i / 2), 500 * math.sin(i * 2)) end
for i = 1, 12 do crowd[12 + i] = mob(600 + i % 4 * 20, 20 + i % 3 * 20) end
x, _, _, hits = aim(crowd)
assert(x > 300 and hits >= 12, "the pack is found wherever it stands in the list: " .. x .. " " .. hits)
for _, d in ipairs({200, 300, 350}) do
	local rush = {}
	for i = 1, 5 do rush[i] = mob(d, i * 20 - 60, {vx = -300}) end
	local x, _, _, hits = aim(rush)
	assert(x > 0 and hits == 5, "chasing enemies stop at the hero, the meteor lands in front of him: " .. x)
end
assert(not aim({mob(3000, 0)}) and not aim({mob(300, 0, {decoy = true})}), "nothing in reach")
print("invoker souvenirs OK")
