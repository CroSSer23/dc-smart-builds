local path = arg and arg[1] or "dist/carnival_pilot.lua"
local f = assert(io.open(path, "rb"))
local src = f:read("a"):gsub("\r\n", "\n")
f:close()
local function cut(a, b)
	local i = assert(src:find(a, 1, true), a)
	return src:sub(i, assert(src:find(b, i + #a, true), b) - 1)
end
local function yes() return true end
local function no() return false end
local function dist(a, b, c, d) return math.sqrt((a - c) ^ 2 + (b - d) ^ 2) end
local function near(units, x, y, r)
	local n = 0
	for _, u in ipairs(units) do if dist(u.x, u.y, x, y) <= r then n = n + 1 end end
	return n
end
local function pack(n, x, y)
	local out = {}
	for i = 1, n do out[i] = {npc = i, x = x, y = (y or 0) + i, vx = 0, vy = 0, hp = 500, weight = 1} end
	return out
end

local env = setmetatable({hb = {}, precious_ok = yes}, {__index = _G})
env.fight = {}
env.Entity = {GetAbsOrigin = function() return {x = 0, y = 0} end}
env.hb.find_ab = function() return "ult" end
env.hb.rlc = no
env.hb.can_channel = function(ctx) return not (ctx.kiting or ctx.trapped or ctx.dodge_pending) end
env.hb.unsafe, env.hb.enemies_in = no, near
env.origin = function() return 0, 0 end
env.hb.ready_ok = function(_, _, ctx) return not (ctx.max_cast_point and ctx.max_cast_point < 0.5) end
env.hb.cast_pos = function(_, x, y) return true, x, y end
env.fight.kisses_aim = function(_, units, _, _, need) if #units >= need then return units[1].x, units[1].y end end
assert(load(cut("function hb.kisses(", "function hb.snapfire("), "kisses", "t", env))()
local function kisses(units, o)
	local ctx = {hp = 1, units = units}
	env.fight.enemies = function(_, _, r) return r >= 1500 and (o and o.far or units) or {} end
	for k, v in pairs(o or {}) do if k ~= "far" then ctx[k] = v end end
	local ok = env.hb.kisses("hero", ctx, units, yes)
	assert(ctx.kiting == (o and o.kiting) and ctx.max_cast_point == (o and o.max_cast_point), "cast context was not restored")
	return ok
end
assert(kisses(pack(5, 700), {snap_in_range = true, max_cast_point = 0.2}), "five mobs with a target in attack range must get the ultimate")
assert(kisses(pack(5, 900), {kiting = true}), "a retreat with free space must allow the ultimate")
assert(kisses(pack(3, 700)), "three mobs are enough when nothing else presses")
assert(not kisses(pack(3, 700), {snap_in_range = true}), "three mobs do not replace attacks")
assert(kisses(pack(1, 700), {far = pack(8, 1500)}), "a distant wave must count for the ultimate")
env.precious_ok = no
assert(kisses(pack(5, 700)), "five ordinary mobs together are worth the ultimate")
assert(not kisses(pack(4, 700)), "a small ordinary group is not worth the ultimate")
env.precious_ok = yes
assert(not kisses(pack(6, 500), {kiting = true}), "a close pack forbids the ultimate on a retreat")
assert(not kisses(pack(6, 250)), "a pack in contact forbids the ultimate")
assert(kisses(pack(2, 250), {far = pack(6, 900)}) and not kisses(pack(2, 250), {far = pack(6, 900), hp = 0.6}), "two mobs in contact are fine only for a healthy hero")
assert(not kisses(pack(6, 700), {hp = 0.4}) and not kisses(pack(6, 700), {exit_rush = true}) and not kisses(pack(6, 700), {trapped = true}) and not kisses(pack(6, 700), {dodge_pending = true}))

local a = setmetatable({fight = {sf_ok = yes, is_dc_boss_name = no, best_circle = function(_, _, p) return p[1].x, p[1].y, 0, #p end}, hb = {ab_range = function() return 3000 end},
	origin = function(n) if type(n) == "table" then return n.x, n.y end return 0, 0 end, special = function() return 275 end, attack_damage = function() return 100 end, dist = dist,
	Entity = {GetHealth = function() return 500 end}, NPC = {IsBoss = no}}, {__index = _G})
assert(load(cut("function fight.kisses_aim(", "function hb.kisses("), "aim", "t", a))()
local function aim(n, x, vx, active, hp)
	local units = pack(n, x)
	for _, u in ipairs(units) do u.npc, u.vx, u.hp = {x = u.x, y = u.y}, vx, hp or u.hp end
	return a.fight.kisses_aim("hero", units, "ult", active) ~= nil
end
assert(aim(5, 900, 0) and aim(5, 1500, -330), "a standing or distant pack is a target")
assert(not aim(5, 900, -330), "a pack that closes under the minimum range must not start the ultimate")
assert(aim(5, 900, -330, true), "an ultimate that is already going keeps its target")
assert(not aim(6, 900, 0, false, 50) and aim(16, 900, 0, false, 50), "weak mobs count only as a crowd")

local spot
local v = setmetatable({hb = {}, fight = {}, special = function() return 900 end, Ability = {GetCurrentCharges = function() return 2 end}}, {__index = _G})
v.hb.ready_ok, v.hb.rlc = yes, no
v.hb.ab_range = function() return 900 end
v.hb.enemies_in = near
v.hb.cast_pos = function(_, x) spot = x return true end
v.fight.best_line = function(_, _, units) return units[1].x, 0, #units, #units end
v.fight.safe_dash = yes
assert(load(cut("function hb.vs_strike(", "function hb.void_spirit("), "strike", "t", v))()
local function strike(units, o)
	local ctx = {hp = 1, units = units}
	for k, x in pairs(o or {}) do ctx[k] = x end
	spot = nil
	return v.hb.vs_strike("hero", ctx, "step", 0, 0, o and o.near or 0)
end
assert(strike(pack(3, 400), {kiting = true}) and spot == 860, "a retreating hero must dash through the pack to free ground")
assert(strike(pack(2, 400)) and spot == 540)
assert(strike(pack(6, 400)) and spot == 860, "a crowded landing must be replaced by the far one")
assert(not strike(pack(6, 800), {kiting = true}), "a landing inside the pack must stay forbidden")
assert(not strike(pack(1, 400)) and not strike(pack(3, 400), {hp = 0.3}) and not strike(pack(3, 400), {no_dash = true}) and not strike(pack(3, 400), {dodge_pending = true}))
v.fight.safe_dash = no
assert(not strike(pack(3, 400)))
local body = cut("function hb.void_spirit(", "function hb.slark(")
assert(body:find("hb.vs_strike(", 1, true) < body:find("void_spirit_aether_remnant_dc", 1, true), "the strike must come before the remnant")
local mod = true
local w = setmetatable({run = {}, ext = {}, NPC = {HasModifier = function(_, m) return mod and m == "modifier_snapfire_mortimer_kisses" end}}, {__index = _G})
assert(load(cut("function ext.kisses_watch(", "function ext.kisses_step("), "watch", "t", w))()
assert(w.ext.kisses_watch("hero", 5) == true and w.run.kisses_at == nil, "an ultimate cast by the player must hold movement orders")
w.run.kisses_lost = 4.5
assert(w.ext.kisses_watch("hero", 5) == false and w.run.kisses_at == 5, "an ultimate cast by the bot must be steered again once it starts")
assert(w.ext.kisses_watch("hero", 5.1) == false and w.run.kisses_at == 5)
w.run.kisses_at, mod = nil, false
assert(w.ext.kisses_watch("hero", 5.2) == false and w.run.kisses_at == nil)
print("ultimate use OK")
