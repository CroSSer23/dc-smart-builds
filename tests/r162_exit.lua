local f = assert(io.open(assert(arg[1]), "rb"))
local src = f:read("a"):gsub("\r\n", "\n")
f:close()
local first = assert(src:find("function plates.exit_calm(", 1, true), "exit timing for a healthy hero is missing")
local last = assert(src:find("function plates.exit_pressure(", first, true))
local plates, run, crystal, escort, plate = {}, {}, false, nil, false
local fight = {dist = function(a, b, c, d) return math.sqrt((a - c) ^ 2 + (b - d) ^ 2) end}
assert(load(src:sub(first, last - 1), "exit", "t", setmetatable({plates = plates, run = run, fight = fight,
	spot = {escort_active = function() return escort end}, carrying_crystal = function() return crystal end, wants = function(k) return plate and k == "StandOnPressurePlate" end}, {__index = _G})))()

assert(plates.exit_calm("H", 0.9, false), "healthy hero must be calm")
assert(not plates.exit_calm("H", 0.5, false), "wounded hero leaves early")
assert(not plates.exit_calm("H", 0.9, true), "overwhelmed hero leaves early")
crystal = true
assert(not plates.exit_calm("H", 0.9, false), "crystal carrier leaves early")
crystal, escort = false, {}
assert(not plates.exit_calm("H", 0.9, false), "escort leaves early")
escort, run.survive_boss = nil, true
assert(not plates.exit_calm("H", 0.9, false), "boss room keeps its own timing")
run.survive_boss, plate = nil, true
assert(not plates.exit_calm("H", 0.9, false), "a room with plates keeps its own timing")
plate = false

local travel, buf = plates.exit_need(1400, 1000, 350, 2, 0)
assert(math.abs(travel - 4.6) < 0.01 and buf == 3, "time to leave")
run.hold = {}
assert(not plates.exit_window(12, travel, buf, true), "left for the gate far too early")
assert(plates.exit_window(7.5, travel, buf, true), "did not leave in time")
assert(plates.exit_window(7, 0.5, buf, true), "turned back after leaving")
run.hold = {}
assert(plates.exit_window(12, travel, buf), "a hero in trouble keeps the early window")
local _, crowded = plates.exit_need(1400, 1000, 350, 6, 0)
local _, learned = plates.exit_need(1400, 1000, 350, 2, 2)
assert(crowded > buf and learned > buf, "crowd and past late exits add time")

local pos, hold = {x = 0, y = 0}, {x = 0, y = 0}
local near, side, far = {x = 200, y = 0}, {x = 500, y = 0}, {x = 1000, y = 0}
local function pick(left) return plates.exit_targets({near, side, far}, pos, {hold = hold, left = left, speed = 350}) end
local late = pick(5)
assert(#late == 2 and late[1] == near and late[2] == side, "mobs by the gate must be fought, far ones left alone")
assert(#pick(14) == 3, "far mobs are fine while there is time to return")
local all = {near, far}
assert(plates.exit_targets(all, pos, nil) == all, "outside the exit window nothing is filtered")
for _, needle in ipairs({"units = plates.exit_targets(units, pos, gate_filter)", "raw_units = plates.exit_targets(raw_units, pos, gate_filter)",
	"if calm then travel, buf = plates.exit_need(plen, d, speed, cw, lead) end"}) do
	assert(src:find(needle, 1, true), needle)
end
print("OK")
