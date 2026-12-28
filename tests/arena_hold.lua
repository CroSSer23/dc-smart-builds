local f = assert(io.open(assert(arg[1]), "rb"))
local src = f:read("a"):gsub("\r\n", "\n")
f:close()
local function cut(first, last)
	local i = assert(src:find(first, 1, true), first)
	local j = assert(src:find(last, i + #first, true), last)
	return src:sub(i, j - 1)
end
local failed = {}
local function check(name, fn)
	local ok, err = pcall(fn)
	if not ok then failed[#failed + 1] = name .. ": " .. tostring(err) end
end
local function yes() return true end
local function no() return false end
local function zero() return 0 end
local function toggle(v) return {Get = function() return v end} end
local V = {}
V.__index = V
local function vec(x, y, z) return setmetatable({x = x, y = y, z = z or 0}, V) end
V.__sub = function(a, b) return vec(a.x - b.x, a.y - b.y) end
function V:Length2D() return math.sqrt(self.x * self.x + self.y * self.y) end
local function stub(t) return setmetatable(t or {}, {__index = function() return no end}) end

local CODE = cut("function plates.exit_calm(", "function plates.exit_ahead(") .. cut("function ext.arena_victim(", "function plates.approach_lane(") .. "\n"
	.. cut("local function optional_safe(hero)", "\tlocal near_hold = false") .. "\n\treturn true\nend\n"
	.. "return function()\n" .. cut("\tlocal roshan_live = roshan_pos ~= nil\n", "\tif not open then run.opt_open_since")
	.. cut("\tlocal hold, hold_exit, hold_left, hunt_reach,", "\tif run.survive_boss and hold and not open then") .. "\nreturn 'hunt'\nend"

local function room(o)
	local got = {}
	local pos, door = vec(o.x or 0, 0), vec(o.door or 3000, 0)
	local run = {encounter = "combat_5", task = "fight", exit_hurt = o.hurt, survive_boss = o.survive_boss, in_airlock = o.airlock}
	local env
	env = {run = run, shared = {dodge_until = 0, dc_dodger_pending = o.dodge, dc_spotlight_active = o.light}, hero = "H", pos = pos, open = o.open == true, want_exit = o.open == true,
		roshan_pos = o.roshan and vec(900, 0) or nil, Vector = vec, bonus_done_early = false, unsafe_loot = false,
		ui = setmetatable({fight = toggle(true), objectives = toggle(true), optional = toggle(true), fight_style = toggle(0)}, {__index = function() return toggle(false) end}),
		wants = function(k) return k == (o.goal or "Survive") end, phase_left = function() return o.left end, now = function() return 10 end,
		exit_spot = function() return door end, hint_spot = function() return door end, hold_spot = function() return door end, waypoint = function(_, g) return g end,
		path_length = function(a, b) return (a - b):Length2D() end, hp_frac = function() return o.hp or 0.55 end, crowd_weight = zero, engage_limit = function() return 8 end,
		size_up = no, stalled = function() return false, nil, 0 end, sustain = no, backstage_open = function() return o.open == true end, nearest_pickup = no, nearest_npc = no,
		carrying_crystal = function() return o.crystal == true end, crystal_wait = no, crystal_vip = function() return "vip" end,
		optional_step = function() if not o.crystal then return false end got.did = "optional" return true end,
		walk_to = function(p) got.did, got.to = "walk", p end, move_to = function(p) got.did, got.to = "walk", p end,
		order = function() got.did = "hold" end, set_task = function(k) run.task = k end,
		combat_step = function(_, units, goal, pull) got.did, got.goal, got.pull = "combat", goal, pull return true end,
		fight_step = no, Heroes = {InRadius = function() return {} end}, Enum = {TeamType = {}, ModifierState = {}}, ORDER = {},
		Ability = {GetCooldown = function() return o.failed and 0 or 40 end},
		Entity = {GetAbsOrigin = function(e) return e == "vip" and vec(-900, 0) or pos end, GetTeamNum = zero, GetHealth = zero, IsAlive = yes},
		NPC = stub({GetMoveSpeed = function() return 300 end, IsRunning = yes}),
		TEAM = {regroup = function() return o.regroup and vec(-2500, 0) or nil end},
		plates = stub({travel_time = function(_, a, b) return (a - b):Length2D() / 300 end, mana_frac = function() return 1 end, exit_window = function(left, travel, buf) return left < travel + buf end,
			find_roshan = function() if o.roshan then return "R", vec(900, 0), 900 end end, exit_bend = function() end, ally_info = function() return {}, {} end,
			exit_targets = function(u) return u end}),
		spot = stub({active = o.spotlight == true, best = false, boss = nil, point_hazard = function() return o.hazard or 0 end, filter_reachable = function(_, u) return u, true end,
			phase_targets = function(u) return u end, escort_active = function() end, find_any_boss = function() return nil, nil, false end}),
		side = {}, sready = stub(), PILOT = stub(), log = no, spot_cost = zero}
	env.fight = setmetatable({brawl = false, dist = function(a, b, c, d) return math.sqrt((a - c) ^ 2 + (b - d) ^ 2) end, combat_health = function(_, hp) return hp end,
		enemies = function() return o.units or {} end, world = function() return {} end, boss_available = yes},
		{__index = function(_, k) if k ~= "lc_arena" then return no end end})
	env.ext = {crystal_route = yes, lc_arena = function() end}
	if o.arena ~= false then
		env.fight.lc_arena = {owner = "H", x = 0, y = 0, r = 625, until_t = o.until_t or 18, started = 9, verify_at = 9.5, ability = "ult"}
	end
	local step = assert(load(CODE, "arena", "t", setmetatable(env, {__index = _G})))()
	function got.step(x, left, hp)
		pos.x, o.left, o.hp, got.did, got.to, got.goal = x, left, hp or o.hp, nil, nil, nil
		got.ret = step()
		return got
	end
	got.ret = step()
	got.env, got.run = env, run
	return got
end
local function stays(o)
	local g = room(o)
	return g.ret == true and (g.did == "hold" or g.did == "walk" and g.to.x == 0 and g.to.y == 0), tostring(g.ret) .. " " .. tostring(g.did)
end

check("the owner waits inside an empty arena instead of hunting", function()
	assert(stays({left = 60}))
	assert(stays({left = 60, x = 900}))
	assert(room({left = 60, x = 900}).did == "walk", "does not come back after a dodge")
	assert(room({left = 60, arena = false}).ret == "hunt", "control: no arena, the hunt goes on")
	assert(room({left = 60, until_t = 9.9}).ret == "hunt", "control: an expired arena holds the hero")
	assert(room({left = 60, failed = true}).ret == "hunt", "control: a failed cast holds the hero")
end)

check("optional work waits until the arena is over", function()
	assert(stays({left = 60, crystal = true}))
	assert(room({left = 60, crystal = true, arena = false}).did == "optional", "control: the crystal is forgotten")
end)

check("the arena owner does not regroup", function()
	assert(stays({left = 60, regroup = true}))
	local g = room({left = 60, regroup = true, units = {{x = 100, y = 0}}})
	assert(g.did == "combat" and g.goal == nil, "fights on the way to the group")
	assert(room({left = 60, regroup = true, arena = false}).run.team_goal, "control: no regroup without an arena")
end)

check("a room without a survival clock does not push the owner on", function()
	local g = room({goal = "Other", units = {{x = 100, y = 0}}})
	assert(g.did == "combat" and g.goal == nil, "pushes to the exit")
	g = room({goal = "Other", units = {{x = 100, y = 0}}, arena = false})
	assert(g.did == "combat" and g.goal, "control: no push without an arena")
end)

check("the walk to the exit starts when the walking time says so", function()
	assert(stays({left = 15.5, hurt = true}))
	local function leaves(o) local g = room(o) return g.did == "walk" and g.to.x == 3000 end
	assert(leaves({left = 14.5, hurt = true}), "control: stays past the deadline")
	assert(leaves({left = 15.5, hurt = true, arena = false}), "control: the scenario has no early exit walk")
end)

check("a healthy hero is not released by the walking time he ignores", function()
	for _, left in ipairs({14.5, 9, 3.5}) do
		local door = left < 4 and 2000 or nil
		assert(stays({left = left, hp = 0.9, door = door}), "leaves the empty ring at " .. left)
		local foe = {npc = "prey", x = 100, y = 0, hp = 500}
		local g = room({left = left, hp = 0.5, door = door, units = {foe}})
		assert(g.did == "combat" and g.goal == nil, "stops the fight at " .. left)
		assert(g.env.ext.formation_focus("H", {foe}, g.env.pos, 0.5, 10, false, 174) == foe and g.run.guard_zone == g.env.fight.lc_arena, "drops the victim at " .. left)
	end
	assert(not stays({left = 2.9, hp = 0.9}), "control: the last three seconds are not free")
	assert(stays({left = 14.5, hp = 0.9, hurt = true}), "control: a healed hero is still counted as hurt")
	for name, o in pairs({["low hp"] = {hp = 0.29}, Roshan = {roshan = true}, ["open exit"] = {open = true}}) do
		o.left = 14.5
		assert(not stays(o), name)
		assert(o.hp or room(o).run.exit_hurt == nil, "control: not a healthy hero")
	end
end)

check("a healthy hero far from the exit is released in time", function()
	local g = room({left = 15, hp = 0.9, door = 5000})
	g.run.exit_far = nil
	assert(g.env.ext.arena_held("H"), "control: held while the exit is no concern")
	g.run.exit_far = true
	assert(g.env.ext.leave_time("H", g.env.pos) and not g.env.ext.arena_held("H"), "the ring keeps him from a distant exit")
end)

check("the hold never returns once the walk to the exit has begun", function()
	for _, units in ipairs({{}, {{npc = "prey", x = 100, y = 0, hp = 500}}}) do
		local g = room({left = 15.5, hurt = true, units = units})
		assert(g.env.ext.arena_held("H"), "control: not held before the deadline")
		local x, left = 0, 14.9
		for _ = 1, 12 do
			g.step(x, left)
			assert(not g.env.ext.arena_held("H") and g.run.exit_commit_until, "held again at " .. x)
			assert(#units > 0 or g.did == "walk" and g.to.x == 3000, "turns back at " .. x)
			assert(g.env.ext.formation_focus("H", units, g.env.pos, 0.55, 10, false, 174) == nil and g.run.guard_zone == nil, "guards the ring again at " .. x)
			x, left = x + 90, left - 0.2
		end
		assert(g.env.fight.lc_arena and left > (3000 - x) / 300 + 5, "control: the deadline did not move away")
		g.step(500, 14.5, 0.9)
		assert(not g.env.ext.arena_held("H"), "healing brings the hold back")
		g.env.fight.lc_arena = {owner = "H", x = 500, y = 0, r = 625, until_t = 18, started = 9}
		assert(g.env.ext.arena_held("H"), "control: a new cast is not held")
	end
end)

check("real dangers break the hold", function()
	for name, o in pairs({["low hp"] = {hp = 0.29}, Roshan = {roshan = true}, ["open exit"] = {open = true}, spotlight = {spotlight = true},
		["pending dodge"] = {dodge = true}, hazard = {hazard = 1}, ["lit spotlight"] = {light = true}, airlock = {airlock = true}, ["far away"] = {x = 1300}}) do
		o.left = 60
		assert(not stays(o), name)
	end
end)

check("a boss outside an empty arena does not pull the owner out", function()
	local g = room({left = 60})
	local env, foe = g.env, {npc = "cog", x = 1500, y = 0, hp = 900}
	env.spot.cog_first = yes
	assert(env.ext.formation_focus("H", {foe}, env.pos, 0.8, 10, false, 174) == nil, "chases the boss")
	assert(env.run.guard_zone == env.fight.lc_arena and env.run.guard_zone, "the arena is not held")
end)

check("the arena is not cast when the walk to the exit comes first", function()
	local env = {hb = {ab_range = function() return 500 end, lc_stage_boss = no}, special = zero, Ability = {GetLevel = function() return 1 end},
		Entity = {GetHealth = function() return 900 end}, origin = function() return 0, 0 end, fight = {volley_target = yes, has_relic = no, expected_health = function(_, hp) return hp end,
			captain = no, best_circle = function(_, _, group, _, _, _, _, _, _, worth) return worth(0, 0, #group) end}}
	assert(load(cut("function hb.lc_arena_plan(", "function hb.legion("), "plan", "t", setmetatable(env, {__index = _G})))()
	local units = {}
	for i = 1, 8 do units[i] = {npc = i, x = 20 * i, y = 100} end
	local function plan(left, leave) return env.hb.lc_arena_plan("H", {units = units, wave_left = left, leave_time = leave}, "ult", 10, 0.2) end
	assert(plan(15, 14) == nil and plan(24, 22) == nil, "cast right before leaving")
	assert(env.hb.lc_arena_plan("H", {units = units, door_open = true}, "ult", 10, 0.2) == nil, "cast at the open door")
	assert(src:find("ctx.door_open = backstage_open()", 1, true), "the fight step does not tell the heroes about the open door")
	local calm = room({left = 14.5, hp = 0.9}).env
	assert(calm.ext.leave_time("H", calm.pos) == nil and plan(5, calm.ext.leave_time("H", calm.pos)), "a healthy hero is refused by a walk he does not take")
	local hurt = room({left = 14.5, hurt = true}).env
	assert(plan(17.5, hurt.ext.leave_time("H", hurt.pos)) == nil, "control: a hurt hero casts right before leaving")
	assert(plan(17.5, 14) and plan(40, 14) and plan(nil, nil), "control: a useful cast is refused")
end)

if #failed > 0 then error(#failed .. " failed:\n" .. table.concat(failed, "\n"), 0) end
print("arena hold OK")
