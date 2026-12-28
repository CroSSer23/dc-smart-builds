local f = assert(io.open(assert(arg[1]), "rb"))
local src = f:read("a"):gsub("\r\n", "\n")
f:close()
local function cut(first, last)
	local i = assert(src:find(first, 1, true), first)
	return src:sub(i, assert(src:find(last, i + #first, true), last) - 1)
end
local function near(a, b, eps) assert(math.abs(a - b) <= eps, a .. " ~= " .. b) end

assert(src:find('"Hero Model Abilities", true', 1, true) and src:find('"Hero Model Movement", true', 1, true), "both model switches start on")

local PILOT, run, walls, hazard = {}, {}, {}, 0
local env = setmetatable({PILOT = PILOT, run = run, shared = {}, log = function() end,
	walkable = function(x, y) return not walls[math.floor(math.deg(math.atan(y, x)) / 22.5 + 0.5) % 16 + 1] end,
	clear_line = function() return true end, closed_cost = function() return 0 end,
	spot = {point_hazard = function() return hazard end}, Vector = function(x, y, z) return {x = x, y = y, z = z} end}, {__index = _G})
local home = os.tmpname():gsub("^\\", (os.getenv("TEMP") or ".") .. "\\")
env.Engine = {GetCheatDirectory = function() return "" end}
assert(load(cut("PILOT.net = {", "shared.model_fault = "), "model", "t", env))()
local net = PILOT.net
assert(PILOT.brain_file() == "scripts\\carnival_pilot_weights.txt", "weights sit next to the script")
PILOT.brain_file = function() return home end
local fixture = assert(io.open(arg[1]:gsub("[^\\/]*[\\/][^\\/]*$", "") .. "tests/hero_weights_fixture.txt", "rb") or io.open("tests/hero_weights_fixture.txt", "rb"))
local body = fixture:read("a")
fixture:close()
local function store(text)
	local f = assert(io.open(home, "wb"))
	f:write(text)
	f:close()
end
os.remove(home)
local none, why0 = PILOT.brain("ursa", 1)
assert(not none and why0 == "file", "no file leaves the rules in charge")
store(body)
assert(not PILOT.brain("ursa", 5), "a missing file is not read every tick")
local brain = assert(PILOT.brain("ursa", 40))
assert(brain.runs == 191 and brain.slot.ursa_enrage == 3 and brain.names[3] == "enrage" and #brain.limit == 4 and not brain.slot["-"])
assert(PILOT.brain("ursa", 45) == brain and PILOT.brain("ursa", 700) == brain, "the same file is not parsed twice")
store((body:gsub("202612270001 1\n", "202612280001 1\n", 1)))
local fresh = PILOT.brain("ursa", 1400)
assert(fresh ~= brain and fresh.stamp == "202612280001", "a newer file is picked up")
store(body:sub(1, #body // 2))
assert(PILOT.brain("ursa", 2100) == fresh, "a half written file keeps the loaded model")
for text, want in pairs({[body:sub(1, #body // 2)] = "broken", [(body:gsub("^carnival_weights 1", "carnival_weights 2"))] = "version", [(body:gsub("walk d4 [^\n]+\n", ""))] = "broken", [(body:gsub("walk d2 (%d+)", "walk d2 9"))] = "broken"}) do
	PILOT.brain_held = nil
	store(text)
	local n, w = PILOT.brain("ursa", 1)
	assert(not n and w == want, want .. " " .. tostring(w))
end
PILOT.brain_held = nil
store((body:gsub("(limit %S+) %S+", "%1 99", 1)))
local mute = assert(PILOT.brain("ursa", 1))
assert(mute.slot.ursa_overpower == 1 and mute.slot.ursa_earthshock == nil, "an ability the model cannot time is left to the rules")
PILOT.brain_held = nil
store(body)
local alien, why1 = PILOT.brain("axe", 1)
assert(not alien and why1 == "hero", "another hero never borrows the weights")
os.remove(home)
local cast, walk = brain.cast, brain.walk

local GOLD = {
	{look = {me = {0.9503312, 0.9566666, 0.7151779, 0.04966887, 0.8666667, 0.556, 0.4166667, 1, 1, 0, 0, 1, 0.09, 0, 1, 0.93, 1, 1, 0}, mates = {1, 0.094, -0.504, 1, 1, -0.398, -0.4033333, 0.912881, 1, 0.1806667, -0.6766667, 0.5743062}, room = {0.58, -0.13, 0.5943905, 0, 0, 0, 1, 0, 1, 0, 0, 0.9333333}, near = {0, 0.125, 0.25, 0.4341238, 0, 0.03273381, 2, 0, 2.62, 1.14, 0.78, 3, 0, 0, 0.2498201, 0.567194, 0.2150155, 0},
		ray = {{1, 1, 1, 1}, {1, 1, 1, 1}, {1, 1, 1, 1}, {1, 1, 1, 1}, {1, 1, 1, 1}, {1, 1, 1, 1}, {1, 1, 1, 1}, {1, 1, 1, 0}, {1, 1, 1, 0}, {1, 1, 1, 0}, {1, 1, 1, 0}, {1, 1, 1, 0}, {1, 1, 1, 0}, {1, 1, 1, 1}, {1, 1, 1, 1}, {1, 1, 1, 1}},
		foes = {{1, 0.392, -0.025, 0.3927964, 0.091, 0.02817337, 3, 0.25, 0.625, 0, 0, -0.15, -0.35, 0.5209486}, {1, 0.547, -0.15, 0.567194, 0.6945, 0.2150155, 3, 0.25, 0.625, 0, 1, -0.25, -0.29, 0.7237059}, {1, 0.58, 0.064, 0.5835204, 0.836, 0.2588235, 3, 0.25, 0.625, 0, 0, -0.2, -0.32, 0.7422374}, {1, 0.298, -0.954, 0.9994599, 2.5, 0.9654799, 3, 0.25, 0.625, 0, 0, 0.01, -0.01, 0.8738415}, {1, 0.206, -1.018, 1.038634, 1.737, 0.5377709, 3, 0.25, 0.625, 0, 0, 0.01, 0, 0.815335}}},
		cast = {-2.721438, -1.411559, -0.765094},
		walk = {0.8533888, -0.5113594, -1.710504, -2.549727, -2.857536, -2.709661, -2.563425, -1.996103, -1.815286, -2.107312, -2.116637, -1.735616, -0.8336666, -0.490982, 0.07487531, 1.277612, -0.7851468}},
	{look = {me = {0.9503312, 0.9566666, 0.7151779, 0.04966887, 0.8666667, 0.556, 0.4166667, 1, 1, 0, 0, 1, 0.09, 0, 1, 0.93, 1, 1, 0}, mates = {1, 0.094, -0.504, 1, 1, -0.398, -0.4033333, 0.912881, 1, 0.1806667, -0.6766667, 0.5743062}, room = {0.58, -0.13, 0.5943905, 0, 0, 0, 1, 0, 1, 0, 0, 0.9333333}, near = {0, 0.125, 0.25, 0.4341238, 0, 0.03273381, 2, 0, 2.62, 1.14, 0.78, 3, 0, 0, 0.2498201, 0.567194, 0.2150155, 0},
		ray = {{1, 1, 1, 1}, {1, 1, 1, 1}, {1, 1, 1, 1}, {1, 1, 1, 1}, {1, 1, 1, 1}, {1, 1, 1, 1}, {1, 1, 1, 1}, {1, 1, 1, 0}, {1, 1, 1, 0}, {1, 1, 1, 0}, {1, 1, 1, 0}, {1, 1, 1, 0}, {1, 1, 1, 0}, {1, 1, 1, 1}, {1, 1, 1, 1}, {1, 1, 1, 1}},
		foes = {{1, 0.392, -0.025, 0.3927964, 0.091, 0.02817337, 3, 0.25, 0.625, 0, 0, -0.15, -0.35, 0.5209486}, {1, 0.547, -0.15, 0.567194, 0.6945, 0.2150155, 3, 0.25, 0.625, 0, 1, -0.25, -0.29, 0.7237059}, {1, 0.58, 0.064, 0.5835204, 0.836, 0.2588235, 3, 0.25, 0.625, 0, 0, -0.2, -0.32, 0.7422374}, {1, 0.298, -0.954, 0.9994599, 2.5, 0.9654799, 3, 0.25, 0.625, 0, 0, 0.01, -0.01, 0.8738415}, {1, 0.206, -1.018, 1.038634, 1.737, 0.5377709, 3, 0.25, 0.625, 0, 0, 0.01, 0, 0.815335}}},
		cast = {-2.721438, -1.411559, -0.765094},
		walk = {0.8533888, -0.5113594, -1.710504, -2.549727, -2.857536, -2.709661, -2.563425, -1.996103, -1.815286, -2.107312, -2.116637, -1.735616, -0.8336666, -0.490982, 0.07487531, 1.277612, -0.7851468}},
	{look = {me = {1, 1.323333, 1, 0, 0.8666667, 0.972, 0.25, 1, 1, 0, 1, 1, 0, 0, 1, 0.35, 1, 1, 0}, mates = {1, -0.1013333, -0.4633333, 1, 1, 0.3986667, 0.424, 1, 1, 0.3966667, 0.772, 0.5826746}, room = {0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0.9333333}, near = {0, 0, 0, 0, 0, 0.0001028807, 1.075357, 0, 3, 3, 3, 3, 0, 0, 0.0001028807, 1.075357, 6.944445e-06, 1},
		ray = {{1, 0, 0, 0}, {1, 0, 0, 0}, {1, 0, 0, 0}, {1, 0, 0, 0}, {1, 0, 0, 0}, {1, 0, 0, 0}, {1, 0, 0, 0}, {1, 0, 0, 0}, {1, 0, 0, 0}, {1, 0, 0, 0}, {1, 0, 0, 0}, {1, 0, 0, 0}, {1, 0, 0, 0}, {1, 0, 0, 0}, {1, 0, 0, 0}, {1, 0, 0, 0}},
		foes = {{1, -0.054, 1.074, 1.075357, 0.0005, 6.944445e-06, 0, 0.001666667, 0.6875, 1, 1, 0, 0, 0.06931472}, {1, 1.464, 0.222, 1.480736, 0.02, 1, 0.1, 0.1666667, 0.5, 0, 0, 0, 0, 0.3713572}, {1, 1.462, 0.404, 1.516793, 0.02, 1, 0.1, 0.1666667, 0.5, 0, 0, 0, 0, 0.3713572}}},
		cast = {-7.632326, -6.842757, -7.821571},
		walk = {-5.80006, -5.722366, -5.555087, -5.362366, -5.238975, -5.513295, -5.634838, -5.953231, -6.112925, -6.166864, -5.888166, -5.663992, -5.524582, -5.44733, -5.420905, -5.662505, 0.9510533}},
}
for _, g in ipairs(GOLD) do
	local a, b = net.cast(cast, g.look), net.walk(walk, g.look)
	for i = 1, 3 do near(a[i], g.cast[i], 0.02) end
	for i = 1, 17 do near(b[i], g.walk[i], 0.05) end
end

local function way(i, v)
	local w = {}
	for k = 1, 17 do w[k] = 0 end
	w[i] = v
	if i < 17 then w[(i - 2) % 16 + 1], w[i % 16 + 1] = v * 0.6, v * 0.6 end
	return {way = w}
end
assert(PILOT.model_heading(way(3, 8)) == 3)
assert(PILOT.model_heading(way(17, 8)) == nil and PILOT.model_heading({}) == nil and PILOT.model_heading(nil) == nil)
local _, share = PILOT.model_heading(way(3, 0.5))
assert(share < PILOT.MODEL_SURE, "a weak opinion does not move the hero")

local mind = way(5, 8)
PILOT.model_mind = function() return mind end
local at = {x = 0, y = 0, z = 0}
local enemy = {x = 1000, y = 0, hull = 24}
local function lead(target, ready, t, hp, careful) return PILOT.model_lead({}, {}, target, 150, ready, at, t, hp, careful) end
local x, y = lead(enemy, false, 1)
near(x, 0, 0.01); near(y, 260, 0.01)
local _, _, why
for i, spot in ipairs({{x = 0, y = 1000}, {x = 0, y = 300}, {x = 1000, y = 0}, {x = 0, y = -600}}) do
	_, _, why = lead(spot, true, 1, 0.45)
	assert(why == "strike", "a ready attack is never put off for a step " .. i)
end
assert(lead({x = 0, y = -600}, true, 1, 0.44), "a badly hurt hero may still step away")
_, _, why = lead({x = 0, y = 600}, true, 1, 0.44)
assert(why == "strike", "only away from the enemy")
assert(lead({x = 0, y = -600}, true, 1, 0.6, true) and lead({x = 1000, y = 0}, true, 1, 0.6, true), "the careful style keeps its steps")
_, _, why = lead({x = 0, y = 300}, true, 1, 0.6, true)
assert(why == "strike", "the careful style finishes a short walk")
assert(not lead({x = 100, y = 0, hull = 24}, true, 1), "a ready attack in reach comes first")
assert(lead({x = 100, y = 0, hull = 24}, false, 1), "the step fits between two attacks")
local clear = env.clear_line
env.clear_line = function(_, to) return to.x ~= 1000 end
_, _, why = lead(enemy, false, 1)
assert(why == "far", "the path leads to an enemy behind a wall")
assert(lead({x = 1000, y = -1000}, false, 1), "the model may still step away from it")
env.clear_line = clear
walls[5] = true
x, y = lead(enemy, false, 1.1)
assert(x < -50 and y > 200, "a blocked direction falls to its neighbour")
walls[4], walls[6] = true, true
assert(not lead(enemy, false, 1.2), "no open direction leaves the rules in charge")
mind = way(5, 8)
mind.way[7], mind.way[8] = 7.9, 7.9
x, y = lead(enemy, false, 1.2)
assert(x < -150 and y > 150, "with the first choice blocked the next likely direction is taken")
walls = {}
mind = way(5, 8)
local open_floor, tight = env.walkable, env.closed_cost
env.walkable = function(hx, hy) return math.sqrt(hx * hx + hy * hy) < 200 end
x, y = lead(enemy, false, 1.2)
near(y, 130, 0.01)
env.walkable = open_floor
env.closed_cost = function() return 2.3 end
assert(lead(enemy, false, 1.2), "a tight room does not stop the model")
env.closed_cost = function(hx, hy) return hx == 0 and hy == 0 and 0.5 or 2.3 end
assert(not lead(enemy, false, 1.2), "the model does not walk from open ground into a dead end")
env.closed_cost = tight
hazard = 1
_, _, why = lead(enemy, false, 1.3)
assert(why == "hazard", "with no safe step out of danger the rules take over")
hazard = 0.5
assert(not lead(enemy, false, 1.3), "never steps into a hazard")
hazard = nil
local mist = env.spot.point_hazard
env.spot.point_hazard = function(hx, hy) return hy < 200 and 0.6 or 0 end
assert(lead(enemy, false, 1.3), "the model may walk out of a danger zone to a safe point")
env.spot.point_hazard = mist
hazard = 0
run.model_led = nil
local steps, stop = 0, nil
for i = 0, 60 do
	if lead(enemy, false, 10 + i * 0.1) then steps = steps + 1 else stop = stop or i end
end
assert(stop and stop <= 42 and steps < 45, "leading without an attack is limited")
run.model_led = nil
steps = 0
for i = 0, 100 do
	env.clear_line = function(_, to) return to.x ~= 1000 or i % 25 < 10 end
	if lead(enemy, false, 30 + i * 0.1) then steps = steps + 1 end
end
env.clear_line = clear
assert(steps <= 20, "a corner on the way does not renew the time to lead: " .. steps)
run.last_shot = 17
assert(lead(enemy, false, 17), "an attack gives the lead back")

local hb = {}
assert(load("local hb = ...\n" .. cut("function hb.model_turn(", "function hb.on_turn("), "turn"))(hb)
local held = {}
local function turn(want, t)
	local m = {want = {want}, held = held, t = t}
	return hb.model_turn(m, 1, "Overpower"), m.pick
end
local go, pick = turn(true, 1)
assert(go and pick == "Overpower")
assert(not turn(false, 1) and not turn(false, 1.3))
go, pick = turn(false, 1.7)
assert(go and not pick, "the rules take over when the model stays silent")

local mine, foe = {}, {}
assert(load("local hb, Ability, Entity = ...\n" .. cut("function hb.on_turn(", "function hb.cast_nt("), "gate"))(hb,
	{GetName = function(a) return a end}, {GetTeamNum = function(u) return u == foe and 3 or 2 end})
local held2 = {}
local function gate(ab, want, t, extra, tgt)
	local ctx = {hp = 0.9, hero = mine, mind = {want = {want}, held = held2, slot = {lina_dragon_slave = 1}, names = {"dragon slave"}, t = t}}
	for k, v in pairs(extra or {}) do ctx[k] = v end
	return hb.on_turn(ab, ctx, tgt), ctx.mind.pick
end
local open, said = gate("lina_dragon_slave_dc", true, 1)
assert(open and said == "dragon slave", "the model times a spell of any hero")
assert(not gate("lina_dragon_slave_dc", false, 1) and not gate("lina_dragon_slave", false, 1.4, nil, foe))
assert(gate("lina_dragon_slave", false, 1.7), "a spell waits 0.6 s at most")
held2 = {}
assert(gate("lina_laguna_blade", false, 1), "an unknown spell stays with the rules")
for _, calm in ipairs({{hp = 0.4}, {kiting = true}, {dodge_pending = true}, {exit_rush = true}, {free_window = 1}}) do
	assert(gate("lina_dragon_slave", false, 1, calm), "danger never waits for the model")
end
assert(gate("lina_dragon_slave", false, 1, nil, mine), "help for an ally never waits")
assert(hb.on_turn("lina_dragon_slave", {hp = 1}))

local clock, st = 5, {}
local N = {WARN = 1, ACCENT_HOT = 2, LOSE = 3, TEXT = 4}
local driver = assert(load("local T, N, shared = ...\n" .. cut("local function hud_driver(", "local function hud_sample(") .. "\nreturn hud_driver"))(function(_, en) return en end, N, st)
assert(driver({task = "fight"}, clock) == "bot rules")
assert(driver({task = "dodge_manual", model_cast = {t = 5, name = "Enrage"}}, clock) == "you")
assert(driver({task = "dc_dodge", model_walked = 5}, clock) == "dodger")
assert(driver({task = "fight", model_cast = {t = 4.5, name = "Enrage"}}, clock) == "model · Enrage")
assert(driver({task = "reposition", model_walked = 4.8}, clock) == "model · movement")
st.model_same = PILOT.model_same
assert(driver({task = "fight", model_view = {t = 4.9, why = "stand"}}, clock) == "model and rules agree")
assert(driver({task = "kite", model_view = {t = 4.9, why = "stand"}}, clock) == "bot rules")
st.model_same = nil
run.model_seen = {at = 1, way = way(1, 8).way, tally = {all = 0, led = 0, same = 0, steps = 0, casts = 0, said = 1}}
PILOT.model_tell(enemy, nil, at, 1)
PILOT.model_tell(enemy, nil, at, 1.2)
assert(run.model_view.led and run.model_view.word == "to" and run.model_seen.tally.steps == 1, "one step is counted once")
PILOT.model_tell(enemy, "dodge", at, 1.4)
assert(not run.model_view.led and run.model_view.why == "dodge")
assert(driver({task = "fight", model_walked = 4, model_seen = {at = 4.9, way = {}}}, clock) == "rules · model ready")
st.brain_state = function() return {why = "file"} end
assert(driver({task = "fight"}, clock) == "rules · no weights file")
st.brain_state = function() return {why = "version"} end
assert(driver({task = "fight"}, clock) == "rules · weights file does not fit")
st.brain_state = nil
st.model_fault = function() return "x" end
assert(driver({task = "fight"}, clock) == "rules · model error")
print("Ursa model: trained outputs, safe steps, ability turns and panel owner OK")
