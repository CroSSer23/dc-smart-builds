local f = assert(io.open(assert(arg[1]), "rb"))
local src = f:read("a"):gsub("\r\n", "\n")
f:close()
local function fragment(first, last, env)
	local i = assert(src:find(first, 1, true), first)
	local j = assert(src:find(last, i + #first, true), last)
	return assert(load(src:sub(i, j - 1), "sweepM", "t", setmetatable(env, {__index = _G})))()
end
local function dist(ax, ay, bx, by) return math.sqrt((ax - bx) ^ 2 + (ay - by) ^ 2) end
local function has(flags, bit) return flags % (bit * 2) >= bit end
local function yes() return true end
local function no() return false end

local hb, fight = {}, {heroes = function() return {} end}
local NPC = {IsConsideredHero = no, IsStunned = no, HasState = no, IsIllusion = no}
local base = {hb = hb, fight = fight, dist = dist, has = has, NPC = NPC}
local function env(extra)
	local e = {}
	for k, v in pairs(base) do e[k] = v end
	for k, v in pairs(extra or {}) do e[k] = v end
	return e
end

fragment("function fight.elite(u)", "function fight.boss_available(u)", env())
fragment("function hb.enemies_in(units, px, py, r)", "function hb.best_ally(", env())
fragment("function hb.eliteu(u)", "function hb.allyok(hero, a)", env())

local troll_hero, abilities_asked = {}, 0
hb.find_ab = function() abilities_asked = abilities_asked + 1 end
fragment("function fight.troll_commit(hero, ctx, allow)", "function hb.troll_warlord(hero, ctx, allow_fn)",
	env({rd = {shared = {dc_spotlight_active = false}}}))
fight.troll_trance = no
assert(fight.troll_commit(troll_hero, {units = {}, spotlight = true}, nil) == false)
assert(abilities_asked == 0, "troll: Battle Trance searched while the spotlight is up")
assert(fight.troll_commit(troll_hero, {units = {}}, nil) == false and abilities_asked == 1)

local void_hero = {x = 0, y = 0}
fragment("function hb.vs_pulled(hero, ctx, t, phase, radius)", "function hb.vs_retreat(hero, ctx, step, hx, hy)",
	env({origin = function(e) return e.x, e.y end}))
hb.void_pull = {hero = void_hero, t = 10, x = 0, y = 0, nx = 1, ny = 0}
local lone = {x = 200, y = 0, elite = true, name = "npc_dota_creep_mid", hp = 900}
assert(hb.vs_pulled(void_hero, {units = {lone}}, 10.2, 0.5, 400) == true, "void: elite unit in the pull lane ignored")
lone.elite = nil
assert(hb.vs_pulled(void_hero, {units = {lone}}, 10.2, 0.5, 400) == false)

local pos, hpv = {}, {}
local Entity = {
	GetHealth = function(e) return hpv[e] end, GetMaxHealth = function() return 1000 end,
	GetIndex = function(e) return e.idx end, IsAlive = yes, IsDormant = no,
	GetTeamNum = function() return 2 end
}
local frame = 0
local aid_env = env({
	origin = function(e) return pos[e][1], pos[e][2] end, Entity = Entity, Entities = {Contains = yes},
	GameRules = {GetGameTime = function() return 50 end}, cur_frame = function() return frame end,
	Enum = {ModifierState = {}}, HEXED = 1, SILENCED = 2, OUT_OF_GAME = 3, rd = {ROOTED = 4}, special = function() return 0 end
})
fragment("function hb.allyok(hero, a)", "function hb.fhits(", aid_env)
fragment("function hb.trows(hero, ctx)", "function hb.icept(", aid_env)
fragment("function hb.aw_aid_target(", "function hb.aw_cast_flux(", aid_env)
fragment("function hb.aid_target(hero, ctx, rng, limit, dispel, with_self, filter)", "function hb.urgent_save(", aid_env)

local me, a, b = {idx = 1}, {idx = 2}, {idx = 3}
pos[me], pos[a], pos[b] = {0, 0}, {300, 0}, {-300, 0}
hpv[me], hpv[a], hpv[b] = 1000, 500, 500
fight.heroes = function() return {me, a, b} end
local units = {{x = 750, y = 0}, {x = -700, y = 0}}
frame = 1
assert(hb.aw_aid_target(me, {units = units}, 900, 0.80, false) == b, "aid: pressure must use the 420 radius")

pos[a], pos[b] = {620, 0}, {-2000, 0}
hpv[a] = 300
fight.heroes = function() return {me, a} end
frame = 2
local casts = {}
local tech_env = env({
	origin = function(e) return pos[e][1], pos[e][2] end, Entity = Entity, Ability = {GetLevel = function() return 1 end},
	B_UNIT = 8, B_POINT = 4, B_NO_TARGET = 2, Entities = {Contains = yes}
})
fragment("function hb.tech_tazer(hero, ctx, ab, t, risk, coil)", "function hb.tech_stop(hero, ctx, t, allow_fn)", tech_env)
hb.ab_beh = function() return 8 end
hb.ab_range = function() return 600 end
hb.kv = function(_, _, v) return v end
hb.contact = function() return 0, false end
hb.future_hits = function() return 1 end
hb.best_ally = function() end
hb.cast_tgt = function(_, tgt) casts[#casts + 1] = tgt return true, 0.1, false end
hb.cast_nt = function() casts[#casts + 1] = "nt" return true, 0, true end
hb.cast_pos = function() casts[#casts + 1] = "pos" return true, 0.1, false end
local tazer_ctx = {hero = me, units = {{x = 700, y = 0}}, hp = 1}
hb.tech_tazer(me, tazer_ctx, {}, 50, 1, false)
assert(#casts == 0, "techies: Tazer sent to an ally outside its cast range")
pos[a] = {560, 0}
frame = 3
hb.tech_tazer(me, tazer_ctx, {}, 50, 1, false)
assert(casts[1] == a)
local jumps = {}
NPC.GetCastRangeBonus = function() return 0 end
fragment("function hb.tech_blast(hero, ctx, ab, risk, mana, cap, t)", "function hb.tech_detonate(hero, ctx, t, allow_fn)",
	env({origin = function(e) return pos[e][1], pos[e][2] end, Ability = {GetCastPoint = function() return 0.5 end}}))
fight.has_relic = function(_, key) return key == "medic_spring" end
fight.best_circle = function() end
fight.safe_dash = yes
hb.unsafe = no
hb.tech_afford = yes
hb.tech_danger = function() return 0 end
hb.radius = function(_, v) return v end
hb.tech_jump = function(_, _, _, x, y) jumps[#jumps + 1] = {x, y} return true end
hb.ab_range = function() return 1000 end
pos[a], hpv[a] = {1420, 0}, 300
frame = 4
local blast_ctx = {hero = me, units = {{x = 1500, y = 0}}, hp = 1}
hb.tech_blast(me, blast_ctx, {}, 0.9, 500, 500, 50)
assert(#jumps == 0, "techies: Blast Off rescue aimed at an ally outside its range")
pos[a] = {1300, 0}
frame = 5
hb.tech_blast(me, blast_ctx, {}, 0.9, 500, 500, 50)
assert(#jumps == 1 and jumps[1][1] == 1300)
print("r153_sweepM ok")
