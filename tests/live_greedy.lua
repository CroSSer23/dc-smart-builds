local f = assert(io.open(assert(arg[1]), "rb"))
local src = f:read("a"):gsub("\r\n", "\n")
f:close()
local function cut(a, b)
	local i = assert(src:find(a, 1, true), a)
	local j = assert(src:find(b, i + #a, true), b)
	return src:sub(i, j - 1)
end
local function chunk(code, env) return assert(load(code, "live_greedy", "t", setmetatable(env, {__index = _G})))() end
local failed, count = {}, 0
local function check(name, fn)
	count = count + 1
	local ok, err = pcall(fn)
	if not ok then failed[#failed + 1] = name .. ": " .. tostring(err) end
end
local function yes() return true end
local function no() return false end
local V = {}
V.__index = V
local function vec(x, y, z) return setmetatable({x = x, y = y, z = z or 0}, V) end
V.__sub = function(a, b) return vec(a.x - b.x, a.y - b.y) end
V.__add = function(a, b) return vec(a.x + b.x, a.y + b.y) end
V.__mul = function(a, k) return vec(a.x * k, a.y * k) end
function V:Length2D() return math.sqrt(self.x ^ 2 + self.y ^ 2) end
function V:Normalized() local d = math.max(1e-6, self:Length2D()) return vec(self.x / d, self.y / d) end
local function dist(x, y, a, b) return math.sqrt((x - a) ^ 2 + (y - b) ^ 2) end
local function toggle(v) return {Get = function() return v end} end

local function pocket(half, gap)
	local w = {pos = vec(0, 0), sent = {}}
	w.env = {plates = {grid_ok = yes, breakout_safe = yes}, shared = {}, run = {encounter = "room"}, Enum = {ModifierState = {}},
		Vector = vec, ORDER = {DOTA_UNIT_ORDER_MOVE_TO_POSITION = 1}, set_task = function() end, ui = {items = toggle(false)},
		NPC = {IsRunning = yes, HasModifier = no, GetHullRadius = function() return 24 end,
			GetMoveSpeed = function() return w.speed or 334 end}, fight = {dist = dist},
		order = function(_, _, dest) w.sent[#w.sent + 1] = dest return true end}
	chunk(cut("function plates.breakout_step(", "function plates.make_gap("), w.env)
	w.env.plates.breakout_lane = function(p, d)
		if math.abs(d.y - p.y) > 1 then return nil end
		if (d.x > p.x and p.x > half) or (d.x < p.x and p.x < -half) then return nil end
		return gap or 30
	end
	function w.tick(t, dt)
		local moving, pinned = w.env.plates.breakout_step(1, w.pos, {}, t, nil, 1, not w.unarmed)
		local dest = w.sent[#w.sent]
		if moving and dest then
			local dx = dest.x - w.pos.x
			w.pos = vec(w.pos.x + (dx > 0 and 1 or -1) * math.min(math.abs(dx), (w.speed or 334) * dt), 0)
		end
		return moving, pinned
	end
	return w
end

check("closed pocket: stops pacing and fights", function()
	local w, still, turns, last = pocket(90), 0, 0, nil
	for i = 0, 159 do
		local n = #w.sent
		local moving, pinned = w.tick(i * 0.05, 0.05)
		if not moving then
			still = still + 1
			assert(pinned, "gives the turn to the attack")
		elseif #w.sent > n then
			local s = w.sent[#w.sent].x > w.pos.x
			if last ~= nil and s ~= last then turns = turns + 1 end
			last = s
		end
	end
	assert(still >= 70, "stood and fought " .. still .. " of 160 ticks")
	assert(turns <= 8, "turned around " .. turns .. " times")
end)

check("open lane: runs all the way without pausing", function()
	local w = pocket(5000)
	for i = 0, 79 do assert(w.tick(i * 0.05, 0.05), "kept running at " .. i) end
	assert(math.abs(w.pos.x) > 1100, "travelled " .. w.pos.x)
end)

check("open lane: a slowed hero keeps running too", function()
	local w = pocket(5000)
	w.speed = 170
	for i = 0, 79 do assert(w.tick(i * 0.05, 0.05), "kept running at " .. i) end
end)

check("closed pocket: nobody holds when no attack follows or the hero is phased", function()
	local w = pocket(90)
	w.unarmed = true
	for i = 0, 79 do assert(w.tick(i * 0.05, 0.05), "unarmed hero keeps looking for a way") end
	w = pocket(90)
	local i = 0
	while w.tick(i * 0.05, 0.05) do i = i + 1 end
	w.env.NPC.HasModifier = function(_, m) return m == "modifier_item_phase_boots_active" end
	w.env.plates.breakout_lane = function() return 30 end
	assert(w.tick((i + 1) * 0.05, 0.05), "phase boots end the hold")
end)

check("closed pocket: a wide lane is taken at once", function()
	local w = pocket(90)
	local i = 0
	while w.tick(i * 0.05, 0.05) do i = i + 1 assert(i < 60, "never held") end
	w.env.plates.breakout_lane = function() return 200 end
	assert(w.tick((i + 1) * 0.05, 0.05), "ran into the opening")
end)

local anchor = "return function(free_wave, greedy_stay)\nlocal hold, anchor_pull, is_boss_stage = \"door\", 0.25, false\n"
	.. cut("else\n\t\t\t\tlocal anchor_ok = ", "\t\t\t\tif run.survive_boss and eff_hold"):sub(5) .. "\nreturn eff_hold, eff_pull\nend"
check("greedy: the door does not pull during a free wave", function()
	local pick = chunk(anchor, {run = {}})
	assert(pick(true, true) == nil, "no anchor while the wave is free")
	assert(pick(false, true) == "door" and pick(false, false) == "door", "anchor when it is time to go")
end)

local window = "return function(greedy_stay, left, travel, buf)\n" .. cut("local committed = run.exit_commit_until", "\n\t\t\tfree_wave = ") .. "\nreturn in_win\nend"
check("greedy: leaves later than the other styles", function()
	local env = {run = {hold = {}}, plates = {}, now = function() return 50 end}
	chunk(cut("function plates.exit_window(", "\nend\n") .. "\nend", env)
	local go = chunk(window, env)
	local function first(greedy, travel)
		env.run.hold = {}
		for left = 40, 0, -1 do if go(greedy, left, travel, 5) then return left end end
	end
	assert(first(false, 13) == 22 and first(true, 13) == 22, "far from the door")
	assert(first(false, 1) == 12 and first(true, 1) == 3, "next to the door")
	assert(first(true, 30) == 35, "a long way back still starts early")
	env.run.hold = {}
	assert(go(true, 18, 12, 5), "four thousand units away with 18 s left it is time to go")
	env.run.hold = {}
	assert(go(false, 14, 2, 10), "danger starts the exit")
	env.run.exit_commit_until = 54
	assert(go(true, 14, 2, 5), "a safe tick does not cancel it")
	env.run.exit_commit_until = 49
	assert(not go(true, 14, 2, 5), "goes back to the fight once the commit is over")
end)

local stage = "return function(hero, pos, exit_goal, fleft, roshan_live, roshan, roshan_pos, roshan_dist)\nlocal t_now, boss_just_died, open = now(), false, not shut\n"
	.. cut("local greedy = run.greedy_until ~= 0 and", "\t\tif boss_just_died and not run.backstage_since and")
	.. cut("local enc_side = run.encounter", "\t\tif not run.backstage_since and open then") .. "\nend"
local function after_timer(o)
	local w = {t = 100, hp = 1, log = {}, fights = 0, walks = 0, mobs = o.mobs or {}}
	local env = {run = {had_survive_obj = true, objectives = {}, arrow = o.exit, arrow_at = 100}, shared = {}, shut = o.shut, now = function() return w.t end,
		ui = {fight = toggle(true), fight_style = toggle(o.style or 2), exit_farm = toggle(o.farm)},
		plates = {travel_time = function(_, a, b, plain) return (a - b):Length2D() / (o.speed or 300) * (o.pad and not plain and 1.35 or 1) end},
		hp_frac = function() return w.hp end, wants = no, Vector = vec, stalled = no, size_up = function() end, spot = {filter_reachable = function(_, u) return u, true end, mark_bad_target = function() end}, DC_COMBAT = {careful = function() return o.style == 0 end}, set_task = function(a) w.task = a end,
		fight = {dist = dist, enemies = function() return w.mobs end}, NPC = {IsRanged = o.melee and no or yes, GetMoveSpeed = function() return o.speed or 300 end}, ORDER = {},
		ally_anchor = function() return o.team, 100 end, crowd_weight = function() return w.weight or 0 end, engage_limit = function() return 5 end,
		combat_step = function() w.fights, w.careful = w.fights + 1, w.env.DC_COMBAT.careful() return true end, walk_to = function() w.walks = w.walks + 1 end,
		order = function() end, log = function(s) w.log[#w.log + 1] = s end}
	w.env = env
	local step = chunk(stage, env)
	function w.step(fleft, rp)
		return step("H", w.pos or vec(0, 0), o.exit, fleft, rp ~= nil, rp and "R", rp, rp and (rp - (w.pos or vec(0, 0))):Length2D() or math.huge)
	end
	return w
end
check("greedy: keeps killing after the timer with Roshan far away", function()
	local w = after_timer({exit = vec(600, 0), mobs = {{x = 500, y = 0, name = "m"}}})
	for i = 0, 20 do
		w.t = 100 + i
		assert(w.step(0, vec(-5000, 0)) == true, "left after " .. i .. "s: " .. tostring(w.log[#w.log]))
	end
	assert(w.fights == 21, "fought " .. w.fights)
	w.t = 121
	assert(not w.step(0, vec(-2000, 0)) and w.log[#w.log]:find("roshan near", 1, true), "leaves when Roshan is close")
end)
check("greedy: leaves when Roshan can cut off the door", function()
	local w = after_timer({exit = vec(800, 0), mobs = {{x = 500, y = 0, name = "m"}}})
	assert(w.step(0, vec(4300, 0)) == true, "enough time")
	assert(not w.step(0, vec(3500, 0)) and w.log[#w.log]:find("roshan near", 1, true), "Roshan stands behind the door")
end)
check("greedy: a live clock and an empty room still end it", function()
	local w = after_timer({exit = vec(600, 0), mobs = {{x = 500, y = 0, name = "m"}}})
	w.hp = 0.5
	assert(w.step(9) == true, "keeps fighting at half health")
	w.hp = 0.44
	assert(not w.step(9) and w.log[#w.log]:find("phase timer", 1, true), "clock runs out")
	w = after_timer({exit = vec(600, 0)})
	assert(w.step(nil) == true, "waits a little")
	w.t = 104
	assert(w.step(nil) == true, "still waits")
	w.t = 105
	assert(not w.step(nil) and w.log[#w.log]:find("no mobs", 1, true), "goes when nobody comes")
end)

check("greedy: does not flip at the edge and forgives a pause", function()
	local w = after_timer({exit = vec(880, 0), mobs = {{x = 300, y = 0, name = "m"}}})
	local far = vec(-6000, 0)
	assert(w.step(0, far) == true, "starts near the door")
	w.pos = vec(-150, 0)
	assert(w.step(0, far) == true, "a step back does not end it")
	w.t = 110
	assert(w.step(0, far) == true, "mobs are still here after a pause")
	w.t, w.pos = 114, vec(-2500, 0)
	assert(not w.step(nil) and w.log[#w.log]:find("far from exit", 1, true), "pushed too far after Roshan was seen")
	w.pos, w.t = vec(0, 0), 118
	assert(not w.step(nil), "Roshan is out of sight, not gone")
	assert(w.step(0, vec(-9000, 0)) == true, "returns to the mobs once Roshan is seen far away")
end)
check("greedy: far from the open door it goes instead of fighting", function()
	local w = after_timer({exit = vec(4000, 0), mobs = {{x = 500, y = 0, name = "m"}}})
	assert(w.step(nil) == true and w.fights == 1, "Roshan is not out: distance alone does not end the fight")
	w = after_timer({exit = vec(4000, 0), mobs = {{x = 500, y = 0, name = "m"}}})
	assert(not w.step(0, vec(2000, 3000)) and w.fights == 0, "Roshan is closer to the door")
	w = after_timer({exit = vec(4000, 0), mobs = {{x = 500, y = 0, name = "m"}}})
	assert(w.step(60) == true and w.fights == 1, "a long live clock still allows it")
end)

check("greedy: a crowd outside the gate is not an empty room", function()
	local w = after_timer({exit = vec(700, 0), mobs = {{x = -400, y = 0, name = "m"}, {x = -500, y = 100, name = "m"}}})
	for i = 0, 10 do
		w.t = 100 + i
		assert(w.step(0, vec(-7000, 0)) == true, "left after " .. i .. "s: " .. tostring(w.log[#w.log]))
	end
	assert(w.fights == 11, "fought " .. w.fights)
	w = after_timer({exit = vec(700, 0), mobs = {{x = -1200, y = 0, name = "m"}}})
	assert(w.step(0, vec(-4600, 0)) == true and w.fights == 0, "does not go to mobs next to Roshan")
	w = after_timer({exit = vec(1500, 0), mobs = {{x = 100, y = 0, name = "m"}}})
	assert(w.step(0, vec(-7000, 0)) == true and w.fights == 1, "fights on the way when Roshan is far")
	assert(not w.step(0, vec(-2100, 0)), "leaves at once when he comes")
	w = after_timer({exit = vec(1300, 0), mobs = {{x = -100, y = 0, name = "m"}}})
	assert(w.step(nil) == true and w.fights == 1, "fights while Roshan is not seen yet")
end)

check("greedy: a retreat from Roshan is not final", function()
	local w = after_timer({exit = vec(2500, 0), mobs = {{x = 300, y = 0, name = "m"}}})
	assert(not w.step(0, vec(-2000, 0)) and w.log[#w.log]:find("roshan near", 1, true), "goes to the door")
	w.pos, w.t = vec(2100, 0), 107
	assert(not w.step(0, vec(-500, 0)), "Roshan still follows")
	assert(w.step(0, vec(-5000, 0)) == true and w.log[#w.log]:find("back to the fight", 1, true), "Roshan went away")
end)
check("greedy: a healthy hero without Roshan is not scared off by a crowd, a hit or the clock", function()
	local mobs = {}
	for i = 1, 6 do mobs[i] = {x = 40 * i, y = 0, name = "m"} end
	mobs[7] = {x = 300, y = 0, name = "e", big = true}
	local w = after_timer({exit = vec(700, 0), mobs = mobs})
	assert(w.step(3) == true, "clock")
	w.t, w.hp = 101, 0.75
	assert(w.step(1) == true and w.fights == 2, "hit: " .. tostring(w.log[#w.log]))
	local solo = after_timer({exit = vec(700, 0), mobs = {{x = 300, y = 0, name = "e", big = true}}})
	assert(solo.step(nil) == true and solo.fights == 1, "an elite is fought, not ignored")
	w.t, w.hp = 102, 0.38
	assert(not w.step(1) and w.log[#w.log]:find("low hp", 1, true), "a wounded hero leaves")
	w.t, w.hp = 106, 0.5
	assert(not w.step(nil), "still wounded")
	w.hp = 0.65
	assert(w.step(nil) == true, "a healed hero returns")
	w = after_timer({exit = vec(500, 0), mobs = {{x = 300, y = 0, name = "c", decoy = true}}})
	assert(w.step(nil) == true and w.fights == 0, "a decoy is not a fight")
	w.t = 113
	assert(not w.step(nil) and w.log[#w.log]:find("no mobs", 1, true), "a decoy does not keep him outside")
end)
check("greedy: walks to the team fight instead of waiting inside", function()
	local w = after_timer({exit = vec(500, 0), mobs = {{x = -1900, y = 0, name = "m"}}})
	for i = 0, 20 do
		w.t = 100 + i
		assert(w.step(nil) == true, "entered after " .. i .. "s: " .. tostring(w.log[#w.log]))
	end
	assert(w.walks == 21, "walked " .. w.walks)
end)

local creeps = {{x = 300, y = 0, name = "m"}}
local function last(w) return tostring(w.log[#w.log]) end
check("a healthy hero far from the door stays until Roshan is a real danger", function()
	local w = after_timer({exit = vec(2200, 0), pad = true, mobs = creeps})
	assert(w.step(0, vec(-2800, 0)) == true and w.fights == 1, "Roshan is 5000 from the door: " .. last(w))
	w = after_timer({exit = vec(2200, 0), pad = true, mobs = creeps})
	assert(not w.step(0, vec(-2100, 0)) and last(w):find("roshan near", 1, true), "Roshan is close to the hero")
	w = after_timer({exit = vec(2200, 0), pad = true, mobs = creeps})
	assert(not w.step(0, vec(2200, 4500)) and last(w):find("roshan near", 1, true), "Roshan reaches the door too soon")
end)
check("a hurt hero keeps the wider reserve", function()
	local function at(hp)
		local w = after_timer({exit = vec(3287, 0), speed = 491, pad = true, mobs = creeps})
		w.hp = hp
		return w.step(0, vec(-2413, 0)) == true, last(w)
	end
	assert(at(1), "a full-hp hero stays")
	local stays, why = at(0.66)
	assert(not stays and why:find("roshan near", 1, true), "a hero at 66% leaves")
end)
check("a hurt hero keeps the crowd guards while Roshan is coming", function()
	local function at(hp, rx, o, weight)
		o.pad, o.mobs = true, o.mobs or creeps
		local w = after_timer(o)
		w.hp, w.weight = hp, weight
		return w.step(0, vec(rx, 0)) == true, last(w)
	end
	local elite = {{x = 300, y = 0, name = "e", big = true}}
	for _, hp in ipairs({0.66, 0.78}) do
		for _, d in ipairs({6500, 6750, 7000}) do
			local stays, why = at(hp, 3287 - d, {exit = vec(3287, 0), speed = 491}, 20)
			assert(not stays and why:find("heavy pack", 1, true), hp .. " with Roshan " .. d .. " from the door: " .. why)
		end
		local stays, why = at(hp, 1500 - 5100, {exit = vec(1500, 0), speed = 350}, 20)
		assert(not stays and why:find("heavy pack", 1, true), "short walk: " .. why)
		stays, why = at(hp, 3287 - 6750, {exit = vec(3287, 0), speed = 491, mobs = elite})
		assert(not stays and why:find("big enemy", 1, true), "elite: " .. why)
	end
	assert(at(1, 3287 - 6750, {exit = vec(3287, 0), speed = 491}, 20), "a full-hp hero takes that crowd")
	assert(at(0.66, 3287 - 9000, {exit = vec(3287, 0), speed = 491}, 20), "Roshan is far enough for a hurt hero too")
end)
check("Roshan on the way causes one retreat, not a run back and forth", function()
	for _, speed in ipairs({200, 260, 320, 450}) do
		local w = after_timer({exit = vec(2600, 0), speed = 350, pad = true, mobs = creeps})
		w.pos = vec(0, 0)
		local gap, first = 6000, nil
		for i = 0, 400 do
			w.t = 100 + i * 0.1
			if w.step(0, vec(2600 - gap, 0)) ~= true then
				first = first or i * 0.1
				w.pos = vec(w.pos.x + 35, 0)
			end
			if w.pos.x > 2500 then break end
			gap = gap - speed * 0.1
		end
		local left, back = 0, 0
		for _, s in ipairs(w.log) do
			if s:find("to the gate", 1, true) then left = left + 1 end
			if s:find("back to the fight", 1, true) then back = back + 1 end
		end
		assert(first and first > 2 and w.pos.x > 2500, speed .. ": left after " .. tostring(first))
		assert(left == 1 and back == 0, speed .. ": left " .. left .. " times")
	end
end)

local function careful(o)
	o.style, o.farm, o.pad, o.exit, o.mobs = o.style or 0, o.farm ~= false, true, o.exit or vec(700, 0), o.mobs or creeps
	return after_timer(o)
end
check("the open exit switch keeps a careful hero in the fight while it is safe", function()
	for style = 0, 1 do
		local w = careful({style = style})
		for i = 0, 5 do
			w.t = 100 + i
			assert(w.step(0, vec(-5000, 0)) == true, "left after " .. i .. "s: " .. last(w))
		end
		assert(w.fights == 6 and w.careful == (style == 0), "fought " .. w.fights)
		assert(careful({style = style}).step(nil) == true, "Roshan is not out yet")
		w.hp = 0.46
		assert(w.step(0, vec(-5000, 0)) == true and w.fights == 7, "keeps fighting above 45%")
		w.hp = 0.44
		assert(not w.step(0, vec(-5000, 0)) and last(w):find("low hp", 1, true) and last(w):find("entering exit", 1, true), "leaves below 45%")
		w.hp, w.t = 1, 110
		assert(not w.step(0, vec(-5000, 0)) and not w.step(nil) and w.fights == 7, "a careful hero does not come back")
	end
end)
check("a careful hero leaves on a crowd, a big enemy, Roshan or the clock at full hp", function()
	local function why(o, fleft, rp, weight)
		local w = careful(o)
		w.weight = weight
		assert(not w.step(fleft, rp) and w.fights == 0, "stayed")
		return last(w)
	end
	assert(why({team = vec(0, 100)}, nil, nil, 7):find("heavy pack", 1, true))
	assert(why({melee = true, team = vec(0, 100), mobs = {{x = 100, y = 0}, {x = 0, y = 100}, {x = -100, y = 0}}}):find("surrounded", 1, true))
	assert(why({team = vec(0, 100), mobs = {{x = 300, y = 0, big = true}}}):find("big enemy", 1, true))
	assert(why({}, 0, vec(-2100, 0)):find("roshan near", 1, true))
	assert(why({exit = vec(2200, 0)}, 0, vec(-2800, 0)):find("roshan near", 1, true))
	assert(why({}, 9):find("phase timer", 1, true))
	local w = after_timer({exit = vec(700, 0), mobs = creeps})
	w.weight = 7
	assert(w.step(nil) == true, "negative: a greedy hero takes that crowd")
	w = careful({mobs = {}})
	assert(w.step(nil) == true, "waits a little")
	w.t = 105
	assert(not w.step(nil) and last(w):find("no mobs", 1, true), "goes when nobody comes")
end)
check("the switch changes nothing when off, before the door opens, in boss and bonus rooms or for greedy", function()
	local function idle(w, what)
		assert(w.step(nil) == nil and w.step(0, vec(-5000, 0)) == nil and w.fights == 0 and w.walks == 0 and #w.log == 0 and w.env.run.greedy_until == nil, what)
	end
	for style = 0, 1 do
		idle(careful({style = style, farm = false}), "switch off")
		idle(careful({style = style, shut = true}), "closed door")
		local w = careful({style = style})
		w.env.run.had_survive_obj, w.env.run.had_boss_obj = nil, true
		idle(w, "boss room")
		w = careful({style = style})
		w.env.run.encounter = "bonus_tight_rope"
		assert(w.step(nil) == nil and w.fights == 0 and w.env.run.greedy_until == 0, "bonus room")
	end
	for _, farm in ipairs({true, false}) do
		local w = careful({style = 2, farm = farm})
		w.hp = 0.55
		assert(w.step(nil) == true and w.fights == 1, "greedy has its own limits")
	end
end)

check("a switch or style changed during the fight gives the exit rush back at once", function()
	local rush = "return function(t)\nreturn true\n" .. cut("and (t >= (run.greedy_until or 0)", "\n\t\tand (run.backstage_since ~= nil") .. "\nend"
	local function begin(style)
		local w = careful({style = style})
		w.on = {fight = true, style = style, farm = true}
		w.env.ui = {fight = {Get = function() return w.on.fight end}, fight_style = {Get = function() return w.on.style end},
			exit_farm = {Get = function() return w.on.farm end}}
		function w.rush() return chunk(rush, {run = w.env.run})(w.t) end
		assert(w.step(nil) == true and w.fights == 1 and not w.rush(), "fights at the door")
		w.t = 101
		return w
	end
	local w = begin(0)
	w.on.farm = false
	assert(w.step(nil) == nil and w.fights == 1 and w.rush(), "switch off")
	w.on.farm = true
	assert(w.step(nil) == true and w.fights == 2 and not w.rush(), "switch on again")
	w = begin(2)
	w.on.style, w.on.farm = 0, false
	assert(w.step(nil) == nil and w.rush(), "style changed")
	w = begin(1)
	w.on.fight = false
	assert(w.step(nil) == nil and w.rush(), "fighting off")
	w = begin(0)
	w.hp = 0.44
	assert(not w.step(nil) and w.rush(), "left the fight")
	w.hp, w.on.farm = 1, false
	assert(w.step(nil) == nil, "switch off after leaving")
	w.on.farm = true
	assert(w.step(nil) == nil and w.fights == 1, "leaving stays final")
end)

local charge = "return function(hp_now, overwhelmed, calm, free_wave, flood)\nlocal hero, pos, bend, hold, t_fl, eff_d, cw, left, travel, buf = 1, 1, nil, 1, 100, 2000, 9, 30, 5, 5\n"
	.. "local in_danger = hp_now < 0.44 or overwhelmed\n" .. cut("if run._is_sb and ui.fight:Get() and eff_d > 600", "\t\t\tlocal leaving = run.hold and") .. "\nend"
check("a calm Spirit Breaker does not charge out of a free wave", function()
	local go = chunk(charge, {run = {_is_sb = true}, ui = {fight = toggle(true)}, plates = {sb_exit_cover = yes}, carrying_crystal = no, set_task = function() end})
	assert(not go(1, true, true, true), "a crowd alone does not send him to the door")
	assert(go(0.35, true, false, true) and go(0.5, true, false, true), "a hurt hero still escapes")
	assert(go(1, true, true, false, true), "the clock still sends him")
end)

assert(#failed == 0, table.concat(failed, "\n"))
print("live_greedy: " .. count .. " checks passed")
