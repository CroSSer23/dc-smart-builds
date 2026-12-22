local file = assert(io.open(arg[1], "rb"))
local src = file:read("a"):gsub("\r\n", "\n")
file:close()
local function part(first, last)
	local a = assert(src:find(first, 1, true), first)
	return src:sub(a, assert(src:find(last, a + #first, true), last) - 1)
end

local t, issued, runes, blocked, unsafe, redirected = 403.7, {}, {}, false, false, false
local vec = {}
vec.__index = vec
local function point(x) return setmetatable({x = x, y = 0, z = 0}, vec) end
function vec.__sub(a, b) return point(a.x - b.x) end
function vec:Length2D() return math.abs(self.x) end
local function rune(id, kind, d)
	return {id = id, kind = kind, pos = point(d), class = "C_DOTA_Item_Rune"}
end
local hero = {pos = point(0)}
local function valid(e) return e and not e.dead end
local function no() return false end
local run, shared, plates = {}, {}, {}
local mobs = {}
local env = setmetatable({
	hero = hero, run = run, plates = plates, shared = shared, spot = {}, close_u = {}, hp = 0.07,
	ORDER = {DOTA_UNIT_ORDER_PICKUP_RUNE = 15, DOTA_UNIT_ORDER_MOVE_TO_POSITION = 1},
	Enum = {RuneType = {DOTA_RUNE_REGENERATION = 4}},
	Entities = {Contains = valid}, Entity = {IsEntity = valid, IsAlive = valid, IsDormant = no,
		GetIndex = function(e) return e.id end, GetAbsOrigin = function(e) return e.pos end,
		GetClassName = function(e) assert(valid(e)) return e.class end},
	Runes = {GetAll = function() return runes end},
	Rune = {GetRuneType = function(e) assert(valid(e) and e.class ~= "C_DOTAWearableItem") return e.kind end},
	NPC = {GetHullRadius = function() return 24 end, HasModifier = no, IsStunned = no, GetMoveSpeed = function() return 349 end},
	fight = {enemies = function() return mobs end, entities = function() return {} end},
	ext = {dodger_allows = function(_, kind) assert(kind == 1) return not redirected end},
	PILOT = {loaded = valid, yielding = function() return t < (shared.dodge_until or 0) end},
	hero_restricted = no, now = function() return t end, log = function() end,
	order = function(kind, e) assert(kind == 15 and valid(e)) issued[#issued + 1] = e return true end,
	hp_frac = function() return 0.07 end
}, {__index = _G})
local function loadpart(first, last)
	assert(load(part(first, last), first, "t", env))()
end
loadpart("function ext.rune_class(", "local function order(")
loadpart("function plates.is_regen(", "function plates.classify_pickup(")
loadpart("function plates.grab_nearby_rune(", "local function combat_step(")
loadpart("function plates.step_safe(", "function spot.point_hazard(")
loadpart("function plates.breakout_lane(", "function plates.breakout_safe(")
loadpart("function plates.loot_route(", "function plates.loot_low(")
loadpart("function ext.loot_unsafe(", "function ext.has_relic(")
env.hp_frac = function() return env.hp end
env.Entity.GetHealth = function() return env.hp * 100 end
env.Entity.GetMaxHealth = function() return 100 end
env.set_task = function(name) run.task = name end
env.crowd_weight = function() return #mobs end
env.engage_limit = function() return 2 end
env.GridNav = {IsTraversable = function() return not blocked end}
shared.danger_at = function() return unsafe and 1 or 0 end
plates.clear_line_wide = function() return not blocked end
local combat = assert(load(part("if hp < 0.85 and not (is_rooted", "if not (exit_rush or is_rooted or fight.brawl or NPC.IsStunned(hero))")
	.. "return false", "regen gate", "t", env))
local function step(time)
	t, env.t = time, time
	return combat()
end
local bounty, regen, cosmetic = rune(1, 5, 20), rune(2, 4, 74), rune(3, 4, 8)
cosmetic.class = "C_DOTAWearableItem"
runes = {cosmetic, bounty, regen}
mobs = {{x = -80, y = 0}, {x = -95, y = 45}, {x = -99, y = -25}}
env.close_u = mobs
env.trapped, env.pinched, env.evade = true, true, true
run.breakout = {until_t = 403.6}
assert(not step(403.5) and #issued == 0)
assert(step(403.7) and #issued == 1 and issued[1] == regen)
assert(step(403.87) and #issued == 1)
assert(not step(404.15) and #issued == 1)
regen.dead = true
assert(not step(407))
regen = rune(4, 4, 155)
runes = {bounty, regen}
assert(not step(408))
env.trapped, env.pinched, env.evade = false, false, false
for _, key in ipairs({"exit_rush", "is_rooted"}) do
	env[key] = true
	assert(not step(t + 1))
	env[key] = nil
end
shared.dodge_until = t + 2
assert(not step(t + 1))
shared.dc_dodger_pending = true
assert(not step(t + 2))
shared.dc_dodger_pending = nil
unsafe = true
assert(not step(t + 1))
unsafe, blocked = false, true
assert(not step(t + 1))
blocked, redirected = false, true
assert(not step(t + 1))
redirected, env.close_u = false, {{x = 90, y = 0}}
assert(not step(t + 1))
env.close_u = {}
mobs = {{x = 60, y = 0}}
assert(not step(t + 1))
runes = {regen}
assert(not plates.grab_nearby_rune(hero, 240, {}))
mobs = {}
local api = env.Rune
env.Rune = false
assert(not step(t + 1))
env.Rune = {GetRuneType = function() error("unavailable") end}
assert(not step(t + 1))
env.Rune = api
assert(step(t + 1) and #issued == 2 and issued[2] == regen)
print("Regeneration priority, close pickup, timeout, entity and dodge checks OK")

local info = {kind = "rune", rune = true}
mobs = {{x = -99, y = 0}, {x = -120, y = 0}, {x = -140, y = 0}}
env.hp = 1
assert(not plates.approach_pickup(hero, rune(8, 4, 75), info))
env.hp = 0.07
assert(not plates.approach_pickup(hero, rune(9, 4, 420), info))
assert(not plates.approach_pickup(hero, cosmetic, info))
assert(plates.approach_pickup(hero, rune(10, 4, 75), info))
assert(#issued == 3 and issued[3].id == 10)
local cached = rune(11, 4, 62)
runes, env.Runes, env.close_u, env.fight.aw_rune_spawn_t = {}, false, mobs, t
env.fight.entities = function() return {cosmetic, cached} end
assert(step(t + 0.1) and issued[4] == cached)
cached.dead = true
assert(not step(t + 0.1) and #issued == 4)
print("Full HP, unsafe detours and Arc Warden fallback OK")
