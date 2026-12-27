local file = assert(io.open(assert(arg[1]), "rb"))
local src = file:read("a"):gsub("\r\n", "\n")
file:close()
local function section(first, last)
	local i = assert(src:find(first, 1, true), first)
	return src:sub(i, assert(src:find(last, i + #first, true), last) - 1)
end
local vec = {}
vec.__index = vec
local function pt(x, y) return setmetatable({x = x, y = y, z = 0}, vec) end
function vec.__sub(a, b) return pt(a.x - b.x, a.y - b.y) end
function vec:Length2D() return math.sqrt(self.x ^ 2 + self.y ^ 2) end

local run, shared, sent, open, accept = {encounter = "room"}, {}, {}, true, true
local plates = {}
local env = setmetatable({plates = plates, run = run, shared = shared, Vector = pt,
	ui = {fight = {Get = function() return true end}},
	fight = {dist = function(a, b, c, d) return math.sqrt((a - c) ^ 2 + (b - d) ^ 2) end, busy = function() return false end},
	spot = {}, ext = {}, hero_restricted = function() return false end, set_task = function(n, d) run.task, run.detail = n, d end,
	NPC = setmetatable({GetHullRadius = function() return 24 end, GetMoveSpeed = function() return 320 end}, {__index = function() return function() return false end end}),
	waypoint = function(_, goal) return goal end, Enum = {},
	ORDER = {DOTA_UNIT_ORDER_MOVE_TO_POSITION = 1},
	order = function(_, _, p) if not accept then return false end sent[#sent + 1] = p return true end}, {__index = _G})
local code = section("function plates.exit_lane_step(", "function plates.bex_exit_cover(") .. section("function plates.exit_weak(", "function plates.exit_late(")
	.. section("function plates.crowded_route(", "function plates.evade_at_gate(") .. section("function plates.breakout_lane(", "function plates.breakout_step(")
assert(load(code, "exit", "t", env))()
plates.step_safe = function() return open end
local breaks = 0
plates.breakout_step = function() breaks = breaks + 1 return true end

local here, gate = pt(0, 0), pt(2000, 0)
local function mob(x, y) return {x = x, y = y, hull = 24, hp = 100, npc = {}} end
local wall = {mob(250, -60), mob(260, 10), mob(300, 60), mob(330, -20), mob(380, 40)}
local function go(units, hp, slack, t, dist) sent, breaks = {}, 0 return plates.exit_weak({}, here, gate, units, dist or 2000, slack or -4, hp or 0.05, t or 10) end

assert(go(wall), "a dying hero does not walk into the pack")
if #sent > 0 then
	assert(math.abs(sent[1].y) > 60, "the step goes around the pack")
else
	assert(breaks == 1)
end
assert(shared.goal and shared.goal.x == 2000)
open, run.exit_side = false, nil
assert(go(wall, 0.05, -4, 20) and breaks == 1 and #sent == 0, "no safe side step: break out through a gap")
open = true
assert(not go(wall, 0.6, -4, 30), "a healthy hero keeps the old exit")
assert(not go({}, 0.05, -4, 31), "an empty road stays direct")
assert(not go({mob(-300, 0), mob(-320, 60), mob(-340, -60)}, 0.05, -4, 32), "mobs behind do not slow the exit")
assert(not go(wall, 0.05, -4, 33, 300), "the gate itself is not a detour")
run.refused_at = 39.9
local bite = {mob(-150, 0)}
assert(go(bite, 0.2, -4, 40) and breaks == 1, "a refused walk under attack looks for another way")
run.refused_at = 39
assert(not go(bite, 0.2, -4, 40))
shared.dodge_until = 51
assert(not go(wall, 0.05, -4, 50), "a dodge comes first")
print("Weak hero leaves around the pack OK")
