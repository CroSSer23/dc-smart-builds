local f = assert(io.open(assert(arg[1]), "rb"))
local src = f:read("a"):gsub("\r\n", "\n")
f:close()
local first = assert(src:find("function plates.exit_calm(", 1, true), "exit rules for a healthy hero are missing")
local last = assert(src:find("function plates.exit_pressure(", first, true))
local plates, run, crystal, escort, plate = {}, {encounter = "a", stage_start_at = 1}, false, nil, false
local fight = {dist = function(a, b, c, d) return math.sqrt((a - c) ^ 2 + (b - d) ^ 2) end}
assert(load(src:sub(first, last - 1), "exit", "t", setmetatable({plates = plates, run = run, fight = fight,
	spot = {escort_active = function() return escort end}, carrying_crystal = function() return crystal end, wants = function(k) return plate and k == "StandOnPressurePlate" end}, {__index = _G})))()

assert(plates.exit_calm("H", 0.9), "healthy hero must be calm")
assert(plates.exit_calm("H", 0.5), "a scratched hero keeps fighting")
assert(not plates.exit_calm("H", 0.4), "wounded hero leaves early")
assert(not plates.exit_calm("H", 0.5), "the choice must not flicker while health hovers")
assert(plates.exit_calm("H", 0.65), "healed hero fights again")
crystal = true
assert(not plates.exit_calm("H", 0.9), "crystal carrier leaves early")
crystal, escort = false, {}
assert(not plates.exit_calm("H", 0.9), "escort leaves early")
escort, run.survive_boss = nil, true
assert(not plates.exit_calm("H", 0.9), "boss room keeps its own timing")
run.survive_boss, plate = nil, true
assert(not plates.exit_calm("H", 0.9), "a room with plates keeps its own timing")
plate = false

local hold = {x = 0, y = 0}
for _, gone in ipairs({"exit_lead", "exit_trip", "gate_filter.push"}) do
	assert(not src:find(gone, 1, true), "the clock must not move a healthy hero: " .. gone)
end

run.hold = {}
assert(plates.exit_window(12, 4.6, 3), "a hero in trouble keeps the early window")
local near, far = {x = 200, y = 0}, {x = 1000, y = 0}
local all = {near, far}
assert(plates.exit_targets(all, nil) == all, "no limit outside the exit rules")
local kept = plates.exit_targets(all, {x = 0, y = 0, hold = hold, close = 260, reach = 560})
assert(#kept == 1 and kept[1] == near, "a wounded hero at the gate ignores far mobs")
for _, needle in ipairs({"units = plates.exit_targets(units, gate_filter)", "raw_units = plates.exit_targets(raw_units, gate_filter)",
	"far = plates.exit_targets(far, gate_filter)", "free_wave = not exit_priority and (calm or not in_win)"}) do
	assert(src:find(needle, 1, true), needle)
end
print("OK")
