local f = assert(io.open(assert(arg[1]), "rb"))
local src = f:read("a"):gsub("\r\n", "\n")
f:close()
local function cut(a, b)
	local i = assert(src:find(a, 1, true), a)
	local j = assert(src:find(b, i + #a, true), b)
	return src:sub(i, j - 1)
end
local function chunk(code, env) return assert(load(code, "hand_back", "t", setmetatable(env, {__index = _G})))() end
local failed, count = {}, 0
local function check(name, fn)
	count = count + 1
	local ok, err = pcall(fn)
	if not ok then failed[#failed + 1] = name .. ": " .. tostring(err) end
end
local function yes() return true end
local function no() return false end
local function pt(x, y) return {x = x, y = y, z = 0} end

check("a shop the player opened again stays open off the plate", function()
	local w = {left = 60, t = 100, plate = false}
	local ext = {}
	chunk(cut("function ext.shop_reviewing(", "function ext.chest_before_shop("), {ext = ext, PLATE = "plate", log = function() end,
		run = {in_airlock = true, shop_finishes = {[7] = 1}}, now = function() return w.t end, phase_left = function() return w.left end,
		set_task = function() end, NPC = {HasModifier = function() return w.plate end}})
	local function open(manual) return {entindex = 7, opened = w.t, manual = manual} end
	assert(ext.shop_reviewing("H", open(true)), "closed on the player")
	assert(not ext.shop_reviewing("H", open(nil)), "a visit of its own is closed as before")
	local d = open(true)
	assert(ext.shop_reviewing("H", d))
	w.left = 12
	assert(not ext.shop_reviewing("H", d), "too late to shop")
	w.left, d = 60, open(true)
	assert(ext.shop_reviewing("H", d))
	w.t = w.t + 50
	assert(not ext.shop_reviewing("H", d), "never holds the team for long")
	w.plate = true
	assert(ext.shop_reviewing("H", open(nil)), "the plate rule still works")
	d = open(true)
	assert(ext.shop_reviewing("H", d))
	w.t = w.t + 50
	assert(ext.shop_reviewing("H", d), "closed on a player standing on the plate")
end)

check("near the end the hero does not walk back to a group farther from the exit", function()
	local hero, roster, team = {p = pt(0, 0)}, nil, {}
	chunk(cut("local rally\nfunction team.regroup(", "function team.formation("), {team = team, all_heroes = function() return roster end,
		dist2d = function(a, b, c, d) return math.sqrt((a - c) ^ 2 + (b - d) ^ 2) end, Enum = {ModifierState = {}},
		Entity = {IsAlive = yes, IsEntity = yes, IsDormant = no, GetTeamNum = function() return 2 end, GetAbsOrigin = function(e) return e.p end},
		NPC = {GetMoveSpeed = function() return 400 end, IsIllusion = no, HasState = no, IsRanged = yes}})
	local exit = pt(1200, 1200)
	roster = {hero, {p = pt(-800, 1400)}, {p = pt(-850, 1500)}}
	assert(team.regroup(hero, hero.p, exit, 60, "a", 10), "joins them with time left")
	assert(team.regroup(hero, hero.p, exit, 35, "a", 10.5) == nil, "walked away from the exit")
	roster = {hero, {p = pt(1500, 100)}, {p = pt(1500, 200)}}
	assert(team.regroup(hero, hero.p, exit, 35, "a", 20), "a group nearer to the exit is still joined")
end)

check("a walk to a drop keeps the time it was given", function()
	local w = {t = 0, x = 0}
	local V = setmetatable({}, {__call = function(self, x) return setmetatable({x = x, y = 0, z = 0}, self) end})
	V.__index, V.__sub = V, function(a, b) return V(a.x - b.x) end
	function V:Length2D() return math.abs(self.x) end
	local plates, run = {loot_route = yes}, {}
	chunk(cut("function plates.approach_pickup(", "\nend\n") .. "\nend", {plates = plates, run = run, now = function() return w.t end, log = function() end, set_task = function() end,
		Entities = {Contains = yes}, Entity = {IsDormant = no, GetIndex = function() return 5 end, GetAbsOrigin = function(e) return e == "H" and V(w.x) or V(1500) end},
		NPC = {IsStunned = no, IsRunning = yes, GetMoveSpeed = function() return 300 end, GetHullRadius = function() return 24 end}, ORDER = {},
		ext = {loot_unsafe = no}, fight = {enemies = function() return {} end}, order = yes, walk_to = yes, shared = {}, nav_to = yes})
	for _ = 1, 28 do
		w.t, w.x = w.t + 0.2, w.x + 50
		pcall(plates.approach_pickup, "H", "E", {idx = 5, pos = V(1500), kind = "other", d = 1500 - w.x}, math.max(4.2, (1500 - w.x) / 300 + 1.4))
	end
	assert(run.pickup_watch and not run.pickup_skip_temp[5], "gave up while walking there")
	w.t = w.t + 0.9
	for _ = 1, 12 do
		w.t = w.t + 0.2
		pcall(plates.approach_pickup, "H", "E", {idx = 5, pos = V(1500), kind = "other"}, 4.2)
	end
	assert(run.pickup_skip_temp[5], "still gives up when it cannot get there")
end)

check("the target the player chose is kept for a moment", function()
	local boss, frog = {npc = "boss", x = 500, y = 0}, {npc = "frog", x = 400, y = 0}
	local env = {run = {}, PILOT = {visible = yes}, clear_line = yes, Vector = pt, Entity = {},
		fight = {hittable = yes, dist = function(a, b, c, d) return math.sqrt((a - c) ^ 2 + (b - d) ^ 2) end}}
	local pick = chunk("return function(o)\nlocal t, units, hx, hy, pos, range, hp = o.t, o.units, 0, 0, {z = 0}, 600, o.hp or 1\n"
		.. "local goal, exit_rush, drain, prio_chase, finish = o.goal, o.rush, nil, nil, nil\nlocal target, focus, boss_chase = o.target, o.target, o.chase\n"
		.. cut("local pick = run.hand_target", '\tlocal enc_t = run.encounter or ""') .. "\nreturn target, boss_chase\nend", env)
	local function go(o)
		env.run.hand_target = {npc = "frog", t = 10}
		o.t, o.units, o.target = o.t or 11, o.units or {boss, frog}, boss
		return pick(o)
	end
	assert(go({}) == frog, "player's target dropped")
	local _, chase = go({chase = boss})
	assert(chase == nil, "chased another one")
	assert(go({t = 14}) == boss and env.run.hand_target == nil, "forgotten after three seconds")
	assert(go({units = {boss}}) == boss, "dead or allied target")
	assert(go({rush = true}) == boss and go({goal = true}) == boss, "not on the way out")
	assert(go({hp = 0.3}) == boss, "not while hurt")
	frog.x = 900
	assert(go({}) == boss, "out of range")
	frog.x, frog.prio_destroy = 400, nil
	boss.prio_destroy = true
	assert(go({}) == boss, "a ward to destroy comes first")
end)

check("releasing the combo key leaves the player a moment for his own order", function()
	local run, task = {}, nil
	local step = chunk("return function(t)\n" .. cut("if combo_held() then\n\t\tfight.void_phase = nil\n\t\text.release_dodge()", "\text.check_hopeless_solo") .. "\nend",
		{run = run, fight = {}, combo_held = yes, set_task = function(s) task = s end, ext = {release_dodge = function() end, chg_dodger = function() end}})
	step(10)
	assert(task == "paused" and run.next_order and run.next_order > 10.2 and run.next_order <= 10.5, "acts at once")
end)

assert(#failed == 0, "\n" .. table.concat(failed, "\n"))
print("hand_back: " .. count .. " checks passed")
