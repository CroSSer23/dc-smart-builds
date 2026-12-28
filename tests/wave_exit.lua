local f = assert(io.open(assert(arg[1]), "rb"))
local src = f:read("a"):gsub("\r\n", "\n")
f:close()
local function cut(first, last)
	local i = assert(src:find(first, 1, true), first)
	return src:sub(i, assert(src:find(last, i + #first, true), last) - 1)
end

local PILOT, run, wall, hazard, closed = {}, {}, nil, nil, nil
local env = setmetatable({PILOT = PILOT, run = run,
	fight = {dist = function(a, b, c, d) return math.sqrt((a - c) ^ 2 + (b - d) ^ 2) end},
	spot = {point_hazard = function(x, y) return hazard and hazard(x, y) and 1 or 0 end},
	walkable = function(x, y) return not (wall and wall(x, y)) end,
	clear_line = function() return true end,
	closed_cost = function(x, y) return closed and closed(x, y) and 3 or 0 end,
	Vector = function(x, y, z) return {x = x, y = y, z = z} end}, {__index = _G})
assert(load(cut("function PILOT.wave_exit(", "function PILOT.clown_swarm("), "wave", "t", env))()

local hero = {x = 0, y = 0, z = 0}
local function pack(n, x, y, o)
	local out = {}
	for i = 1, n do
		local u = {x = x + (i % 7) * 20, y = y + (i % 5) * 20 - 40, hp = 250, threat = 1}
		for k, v in pairs(o or {}) do u[k] = v end
		out[i] = u
	end
	return out
end
local function go(units, cap, t)
	run.wave_run = nil
	return PILOT.wave_exit(units, hero, cap, t or 10)
end

assert(not go(pack(13, 500, 0), 5), "a small group is a normal fight")
assert(not go(pack(20, 500, 0), 40), "a group the hero can handle is a normal fight")
assert(not go(pack(40, 1500, 0), 5), "a far wave does not move the hero yet")
for _, o in ipairs({{ranged = true}, {big = true}, {hero = true}, {decoy = true}, {visible = false}, {hp = 0}}) do
	assert(not go(pack(40, 500, 0, o), 5), "only visible living melee mobs make a wave")
end

local x, y, gap = go(pack(20, 500, 0), 10)
assert(x and x < -80 and gap > 450 and gap < 520, "the hero leaves away from the wave")
x = go(pack(40, 500, 0, {threat = 0.2}), 16)
assert(x and x < -80, "a huge wave counts even when allies share it")

wall = function(px) return px < -100 end
x, y = go(pack(40, 500, 0), 10)
assert(x and x > -150 and math.abs(y) > 200, "a wall behind turns the way along it")
wall = function() return true end
assert(not go(pack(40, 500, 0), 10) and not run.wave_run, "no open way leaves the old rules in charge")
wall, hazard = nil, function(px) return px < -150 end
x = go(pack(40, 500, 0), 10)
assert(x and x > -200, "the way does not cross a danger zone")
hazard = nil

local function heading(goal, left)
	run.wave_run = nil
	local gx, gy = PILOT.wave_exit(pack(40, 500, 0), hero, 10, 10, goal, left)
	return gx, gy
end
local px, py = heading()
closed = function(cx, cy) return math.cos(math.atan(cy, cx) - math.atan(py, px)) > 0.98 end
x, y = heading()
assert(math.abs(x - px) + math.abs(y - py) > 50, "a dead end on the best way turns the hero aside")
closed = nil
for _, side in ipairs({1, -1}) do
	x, y = heading({x = -300, y = 2500 * side}, 15)
	assert(y * side > 100 and x < 0, "late in the wave the way bends to the exit")
end
for _, far in ipairs({600, 750, 850}) do
	run.wave_run = nil
	local wide = {}
	for i = 1, 24 do wide[i] = {x = far + (i % 4) * 15, y = (i % 7 - 3) * 45, hp = 250, threat = 1} end
	x = PILOT.wave_exit(wide, hero, 10, 10, {x = 3000, y = 0}, 13)
	assert(x < 150, "a pack between the hero and the exit is not walked into: " .. far)
end
x, y = heading({x = 2500, y = 0}, 13)
assert(x < 80, "the exit behind the wave does not pull the hero into it")

local units = pack(40, 500, 0)
go(units, 10, 10)
local way = run.wave_run.a
PILOT.wave_exit(pack(40, -500, 0), hero, 10, 10.05)
assert(run.wave_run.a == way and run.wave_run.t == 10, "the way holds between close ticks")
PILOT.wave_exit(pack(40, -500, 0), hero, 10, 10.3)
assert(math.cos(way) < 0 and math.cos(run.wave_run.a) > 0, "the way changes when the wave comes from the other side")
PILOT.wave_exit(units, hero, 10, 5)
assert(run.wave_run.t == 5, "a clock reset drops the old way")

assert(src:find("if ranged and run.pack_stand ~= t and not (trapped", 1, true), "a hero told to stand in the pack is not pulled out")
local call = cut("PILOT.wave_exit(units, pos,", "local angles, pack = {}, 0")
assert(call:find("gap < 650", 1, true) and call:find("gap > 330 then return shoot()", 1, true), "the hero still shoots while the wave is not close")
print("OK")
