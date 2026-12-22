local file = assert(io.open(arg[1], "rb"))
local src = file:read("a"):gsub("\r\n", "\n")
file:close()
local function section(first, last)
	local start = assert(src:find(first, 1, true), first)
	return src:sub(start, assert(src:find(last, start + #first, true), last) - 1)
end

local vec = {}
vec.__index = vec
local function pt(x, y) return setmetatable({x = x, y = y, z = 0}, vec) end
function vec.__sub(a, b) return pt(a.x - b.x, a.y - b.y) end
function vec:Length2D() return math.sqrt(self.x ^ 2 + self.y ^ 2) end
local start, gate = pt(-5856, -9952), pt(-3479, -11264)
local turn, side = pt(-6156, -9952), pt(-6156, -11264)
local route = {start, turn, side, gate}
local clock, builds, hot, wall = 0, 0, false, false
local run = {encounter = "combat_2_cosmic_siphon", stage_start_at = 225, hold = {}}
local plates = {
	route_scale = function() return 1 end,
	refresh_trees = function() return {} end,
	hot_segment = function() return hot end,
	path_hits_walls = function() return wall end,
	simplify_path = function(a, path) return {path[#path]}, (path[#path] - a):Length2D() end,
	unlearn_walls_along = function() return false end
}
local on = {Get = function() return true end}
local env = setmetatable({
	run = run, plates = plates, ui = {ported_extra = on, fight = on}, shared = {}, fight = {}, spot = {},
	GridNav = {BuildPath = function() builds = builds + 1 return route end},
	now = function() return clock end, log = function() end, find_path = function() end,
	snap_goal_traversable = function(_, goal) return goal end,
	carrying_crystal = function() return false end, PILOT = {yielding = function() return false end}
}, {__index = _G})
local nav = section("local function ensure_path(pos, goal, force, slot)", "path_length = function(pos, goal)")
local bends = section("function plates.exit_bend(", "function plates.exit_late(")
assert(load(nav .. "\n" .. bends, "corridor", "t", env))()
local function bend(t, pos, goal, owner)
	clock = t
	return plates.exit_bend(owner or run.hold, pos or start, goal or gate, t)
end

local p, remaining = bend(308.5)
assert(p == turn and remaining == 300 + 1312 + 2677)
local q, left = bend(309, pt(-6016, -9952))
assert(q == turn and left == remaining - 160)
assert(bend(309.3, pt(-6136, -9952)) == side)
assert(bend(309.8, pt(-6156, -10200)) == side and builds == 1)
assert(bend(310.3, pt(-6156, -10200)) == side)
run.last_move, run.nav_stick = {}, {}
assert(not bend(310.8, pt(-6156, -10200)))
assert(not run.last_move and not run.nav_stick)
assert(not bend(311.1, pt(-6156, -10200)))
assert(bend(311.5) == turn)

local original = route
route = {start, gate}
run.wall_version = 1
assert(not bend(311.6))
route = {start, turn, side}
run.wall_version = 2
assert(not bend(311.7))
route = original
run.wall_version = 3
assert(not bend(311.8, pt(-3500, -11264)))
assert(bend(311.9) == turn)
hot = true
assert(not bend(312))
hot, wall = false, true
assert(not bend(312.2))
wall = false
run.wall_version = 4
assert(bend(312.5) == turn)
run.encounter, route = "combat_3", {start, gate}
assert(not bend(312.6))
run.backstage_since, route = 313, original
assert(bend(313, start, gate, run) == turn)
route = {start, gate}
assert(not bend(2, start, gate, run))
print("Corridor turns, progress, fallback and room reset OK")

local function yes() return true end
local function no() return false end
local function idle() end
local moved, walked, task
env.ui.objectives, env.ui.items = on, {Get = no}
env.hero, env.pos, env.exit_goal = {}, start, gate
env.Entity, env.Enum = {GetTeamNum = idle, GetAbsOrigin = function() return env.pos end}, {TeamType = {}}
env.Heroes = {InRadius = idle}
env.NPC = {GetMoveSpeed = function() return 349 end, IsStunned = no, IsChannellingAbility = no, HasModifier = no, IsRunning = no}
env.Vector, env.GridNav.IsTraversable = pt, yes
env.wants = function(which) return which == "Survive" end
env.phase_left = function() return 0.5 end
env.exit_spot, env.hold_spot = function() return gate end, function() return gate end
env.fight.combat_health, env.hp_frac = function() return 0.05 end, function() return 0.05 end
env.fight.enemies, env.size_up = function() return {} end, idle
env.crowd_weight, env.engage_limit = function() return 7 end, function() return 2 end
env.path_length = function(a, b) return (a - b):Length2D() end
env.waypoint = function() return pt(-5882, -10080) end
env.set_task = function(label) task = label end
env.move_to = function(dest) moved = dest end
env.walk_to = function(dest) walked = dest end
env.sustain, env.stalled = no, no
plates.clear_line_wide, plates.door_boost, plates.try_exit_push = no, no, no
plates.door_through_pt = function(_, dest) return dest end
plates.exit_lane_step = function(_, _, _, via) assert(via == turn) return false end
plates.bex_exit_cover, plates.grapple_exit, plates.arc_cover = no, no, no
plates.exit_late = function() error("deadline took over the turn") end
assert(load(section("function plates.exit_window(", "function plates.exit_pressure("), "window", "t", env))()
local prepare = assert(load(section("local hold, hold_exit, hold_left, hunt_reach,", "local escort_live = spot.escort_active(hero) ~= nil")
	.. "end end", "prepare", "t", env))
local rush = assert(load(section("if not run.backstage_since and open then", "elseif roshan_live and roshan_dist < 760 then\n\t\tif PILOT.yielding(now()) then return true end"), "rush", "t", env))
route, clock, run.backstage_since, run.encounter = original, 308.5, nil, "combat_2_cosmic_siphon"
run.hold, run.objectives, run.jl, run.jgate = {}, {}, idle, {}
assert(prepare() and moved == turn and task == "to_exit")
assert(env.shared.goal.x == turn.x)
run.nav_stick, run.exit_jam = {}, {}
clock, env.t_now, env.open, env.finale_phase, moved = 311, 311, true, 1, nil
assert(rush() and moved == turn and task == "backstage")
assert(not run.nav_stick and not run.exit_jam)
moved, env.PILOT.yielding = nil, yes
assert(rush() and not moved and not walked)
env.PILOT.yielding, env.roshan_live, env.roshan_dist = no, true, 700
local escape = pt(-5600, -9500)
plates.roshan_escape_pt = function() return escape end
assert(rush() and moved == escape)

env.finale_phase, env.roshan_live, env.pos, moved = 3, false, pt(gate.x - 800, gate.y), nil
run.bend, run.path, route = nil, nil, {env.pos, gate}
plates.try_exit_push = function() error("pushed through a wall") end
assert(rush() and walked == gate and not moved)
walked, plates.clear_line_wide = nil, yes
plates.try_exit_push = function() env.move_to(gate) return true end
assert(rush() and moved == gate and not walked)
print("Exit before and after opening, dodger, Roshan and direct push OK")

run.hold, run.len_path = {}, nil
route = {start, gate}
local before = builds
assert(not bend(315))
assert(not bend(315.3, pt(start.x + 76, start.y)))
assert(not bend(315.8, pt(start.x + 224, start.y)))
assert(builds == before + 1)
route, run.len_path = original, nil
assert(bend(316) == turn)
local beyond = pt(turn.x - 100, turn.y)
route = {beyond, side, gate}
assert(bend(316.3, beyond) == side)
env.shared.dodge_until = 316.4
route = {start, gate}
assert(bend(316.5), "a short dodge dropped the corridor bend")
env.shared.dodge_until = nil
run.hold.bend = nil

local unjam = section("function plates.exit_unjam(", "function plates.defend_exit(")
local late = section("function plates.exit_late(", "function plates.crowded_route(")
local deadlines = section("function plates.exit_pressure(", "function plates.gate_late(")
assert(load(unjam .. deadlines .. late, "deadline", "t", env))()
run.len_path, run.exit_jam, route = nil, nil, original
assert(bend(317) == turn and bend(317.5) == turn)
assert(not bend(318))
local close = {{x = start.x, y = start.y + 100}, {x = start.x, y = start.y - 120}}
local attempts = 0
plates.breakout_step = function() attempts = attempts + 1 return true end
run.nav_stick, walked = {}, nil
assert(plates.exit_late({}, start, gate, close, 2700, 8, 12, 0.05, 7, 318))
assert(attempts == 1 and not walked and not run.nav_stick)
assert(not bend(318.5))

local push = section("function plates.try_exit_push(", "function run.exit_redirect(")
env.learn_wall_cell, env.find_airlock = idle, idle
plates.door_through_pt = function(_, dest) return dest end
env.fight.enemies = function() return close end
assert(load(push, "push", "t", env))()
env.pos, run.exit_push, moved = pt(gate.x - 200, gate.y), nil, nil
for _, t in ipairs({319, 319.5, 320, 320.5}) do
	clock, env.t_now = t, t
	assert(rush())
end
assert(run.exit_route.phase == "cross" and run.exit_route.step == 1 and not run.exit_push)
assert(moved and moved ~= gate and (moved - env.pos):Length2D() < 160, "a stalled door crossing did not side-step")
print("Straight path caching, overshoot, body block and gate timeout OK")
