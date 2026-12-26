local src = io.open(arg[1], "rb"):read("a"):gsub("\r\n", "\n")
local function cut(a, b)
	local i = assert(src:find(a, 1, true), "missing " .. a)
	return src:sub(i, assert(src:find(b, i, true)) - 1)
end
local sc, coat, chp, boss = true, true, 900, true
local cm = setmetatable({spot = {boss_blocked_spells = {crystal_maiden_freezing_field = true, kunkka_x_marks_the_spot = true}},
	Heroes = {GetLocal = function() return 1 end}, run = {}, wants = function() return boss end,
	fight = {has_scepter = function() return sc end, has_relic = function() return coat end},
	Entity = {GetHealth = function() return chp end, GetMaxHealth = function() return 1000 end}}, {__index = _G})
load(cut("function spot.block_boss_spell(", "local function spell_user_enabled("), "c", "t", cm)()
local block = cm.spot.block_boss_spell
local bad = {}
local function check(n, c) if not c then bad[#bad + 1] = n end end
check("cm coat+agh", block("crystal_maiden_freezing_field_dc") == false)
chp = 600 check("cm low", block("crystal_maiden_freezing_field_dc") == true)
chp, coat = 900, false check("cm no coat", block("crystal_maiden_freezing_field_dc") == true)
coat, sc = true, false check("cm no agh", block("crystal_maiden_freezing_field_dc") == true)
check("kk", block("kunkka_x_marks_the_spot") == true)
boss = false check("cm wave", block("crystal_maiden_freezing_field_dc") == false)
local plates = {}
load(cut("plates.SOUV = {", "\n}") .. "\n}", "s", "t", {plates = plates})()
load(cut("function plates.skill_open(", "\nend") .. "\nend", "p", "t", setmetatable({plates = plates, run = {train_blocked = {}},
	fight = {has_relic = function(_, r) return r == "sea_legs" end}, Entity = {GetIndex = function(a) return a end},
	NPC = {GetAbility = function(_, n) return n end},
	Ability = {GetLevel = function(a) return a:find("torrent", 1, true) and 1 or 0 end, IsHidden = function() return false end, CanBeUpgraded = function() return true end}}, {__index = _G}))()
check("kunkka X second", plates.skill_open("H", "kunkka", 2, 10) == nil)
if not src:find("function fight.nothl_save(", 1, true) then bad[#bad + 1] = "dazzle save absent" else
	local hp, sent, grave, time, usable = 300, {}, false, 10, true
	local hero, copy, soul = {}, {copy = true}, {}
	local env = setmetatable({fight = {nothl = {}, nothl_on = function() return true end, world = function() return {hero, copy, soul} end,
		summon_ui = {enable = {Get = function() return false end}}},
		hb = {graved = function() return grave end, golem = {reset = function() end}}, log = function() end, Vector = function() return 0 end,
		Players = {GetLocal = function() return 1 end},
		Player = {GetPlayerID = function() return 0 end, PrepareUnitOrders = function(_, o, tg, _, ab, iss, u) sent[#sent + 1] = {o, tg, ab, iss, u} end},
		Enum = {UnitOrder = {DOTA_UNIT_ORDER_CAST_TARGET = 6}, PlayerOrderIssuer = {DOTA_ORDER_ISSUER_PASSED_UNIT_ONLY = 3}},
		GameRules = {GetGameTime = function() return time end},
		Entity = {IsAlive = function() return true end, GetHealth = function() return hp end, GetMaxHealth = function() return 1000 end},
		NPC = {GetUnitName = function() return "npc_dota_hero_dazzle" end, IsIllusion = function(u) return u ~= hero end, IsControllableByPlayer = function() return true end,
			GetAbility = function(u, n) return n == "dazzle_shallow_grave" and u or nil end, IsStunned = function() return false end, GetMana = function() return 1 end},
		Ability = {GetLevel = function() return 1 end, IsHidden = function() return false end, IsCastable = function(a) return usable and not a.copy end}}, {__index = _G})
	load(cut("function fight.nothl_save(", "\nend") .. "\nend", "d", "t", env)()
	local i = assert(src:find("function fight.micro_summons_tick(", 1, true))
	local j = assert(src:find("\n\tend", i, true))
	assert(load("local golem, rd = hb.golem, {shared = {}}\n" .. src:sub(i, j) .. "\tend", "m", "t", env))()
	local tick = env.fight.micro_summons_tick
	tick(hero, "T") check("grave on body from soul", #sent == 1 and sent[1][2] == hero and sent[1][3] == soul and sent[1][5] == soul)
	time = 10.3 tick(hero, "T") check("throttle", #sent == 1)
	time, grave = 12, true tick(hero, "T") check("graved", #sent == 1)
	grave, hp = false, 900 tick(hero, "T") check("healthy", #sent == 1)
	hp, usable = 300, false tick(hero, "T") check("cooldown", #sent == 1)
	usable, env.fight.nothl = true, nil tick(hero, "T") check("no ult", #sent == 1)
end
assert(#bad == 0, table.concat(bad, "; "))
print("OK")
