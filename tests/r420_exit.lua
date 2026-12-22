local f = assert(io.open(assert(arg[1]), "rb"))
local src = f:read("a"):gsub("\r\n", "\n")
f:close()
local function span(first, last)
	local i = assert(src:find(first, 1, true), first)
	local j = assert(src:find(last, i + #first, true), last)
	return i, j
end
local function fragment(first, last, env, tail, head)
	local i, j = span(first, last)
	return assert(load((head or "") .. src:sub(i, j - 1) .. (tail or ""), "exit", "t", setmetatable(env, {__index = _G})))()
end
local function between(first, last)
	local i, j = span(first, last)
	return src:sub(i, j - 1)
end
local failed = {}
local function check(name, fn)
	local ok, err = pcall(fn)
	if not ok then failed[#failed + 1] = name .. ": " .. tostring(err) end
end
local function yes() return true end
local function no() return false end
local V = {}
V.__index = V
V.__sub = function(a, b) return setmetatable({x = a.x - b.x, y = a.y - b.y, z = 0}, V) end
function V:Length2D() return math.sqrt(self.x * self.x + self.y * self.y) end
local function vec(x, y) return setmetatable({x = x, y = y, z = 0}, V) end
local function Vector(x, y) return vec(x, y) end

local DEF = {gt = 10, bkb_rem = 0, eth_rem = 0, grave_rem = 0, max_hp = 1000, cur_hp = 900, hp_frac = 0.9,
	magic_res = 0.25, phys_red = 0.2}
local function dodge_fn()
	return fragment("local function should_dodge(hz, tti, def, diff, rush_door, barrage_mult", "\nend\n", {
		TIER_LETHAL = 3, TIER_HEAVY = 2, TIER_CHIP = 0, CHIP_THRESH = {},
		all_barrier = function() return 0 end,
	}, "\nend\nreturn should_dodge")
end
local function body() return {roshan = true, t = 3, dt = "phys", bkb = true, cc = true, r = 540, dmax = 3500} end
local function siphon() return {sh = "circle", t = 1, dt = "magic", precaution = true, siphon_reach = true, label = "siphon_range"} end

check("exit run hands Roshan and the siphon reach to the exit brain", function()
	local sd = dodge_fn()
	local want, why = sd(body(), 0.3, DEF, 3, false, 1, {exit_run = true, exit_roshan = true})
	assert(want == false and why == "exit_steer", "Roshan body kept on the exit run: " .. tostring(why))
	want, why = sd(siphon(), 0.3, DEF, 3, false, 1, {exit_lane = true})
	assert(want == false and why == "exit_siphon_range", "siphon range kept on the exit lane: " .. tostring(why))
end)

check("negative: dodges stay outside the exit hand-off", function()
	local sd = dodge_fn()
	assert(sd(body(), 0.3, DEF, 3, false, 1) == true, "no ctx lost the Roshan dodge")
	assert(sd(body(), 0.3, DEF, 3, false, 1, {exit_run = true}) == true, "Roshan dodged away without a recent brain steer")
	assert(sd(body(), 0.3, DEF, 3, false, 1, {exit_roshan = true}) == true, "exit_roshan alone is not an exit run")
	assert(sd(siphon(), 0.3, DEF, 3, false, 1) == true, "siphon range lost outside the exit lane")
	local kidnap = {sh = "circle", t = 2, dt = "magic", cc = true, precaution = true, label = "kidnap_range"}
	assert(sd(kidnap, 0.3, DEF, 3, false, 1, {exit_lane = true, exit_run = true}) == true, "kidnap range ignored on the exit run")
end)

check("dodger tick, burst override and order filter carry the exit context", function()
	assert(src:find("local want, why = should_dodge(hz, tti, def, diff, rush_door, b_mult, ctx)", 1, true), "tick drops ctx")
	assert(src:find("local want = should_dodge(hz, tti, def, diff or 3, rush_door, b_mult, context)", 1, true), "filter drops context")
	assert(src:find("and not (hz.roshan and ctx and ctx.exit_run and ctx.exit_roshan) then return true end", 1, true),
		"urgent burst takes the Roshan body back from the brain")
	assert(src:find('precaution = true, siphon_reach = true, exact_tti = false, t_hit = 0, label = "siphon_range"}', 1, true),
		"siphon_reach producer missing")
end)

local function ctx_env(o)
	local env = {
		run = {backstage_since = o.since == nil and 1 or o.since or nil},
		Entity = {GetAbsOrigin = function() return o.pos end},
		hp_frac = function() return o.hp or 0.9 end,
		plates = {},
	}
	fragment("local function next_exit_turn(", "function plates.follow_exit_bend(", env)
	return env.plates.exit_dodge_ctx
end

check("exit dodge context: run, lane, flow, Roshan and next bend", function()
	local door = vec(1000, 0)
	local route = {goal = door, phase = "approach"}
	local ctx = {}
	local fn = ctx_env({pos = vec(0, 0)})
	fn(ctx, "hero", door, route, 10)
	assert(ctx.exit_run and ctx.exit_lane and ctx.exit_flow and not ctx.rush_door and not ctx.exit_roshan, "flags")
	assert(ctx.exit_x == 1000 and ctx.exit_y == 0, "door target")
	route.roshan_at = 10
	fn(ctx, "hero", door, route, 10.1)
	assert(ctx.exit_roshan == true and ctx.exit_run == true, "recent brain Roshan steer not handed over")
	route.roshan_at = 9
	fn(ctx, "hero", door, route, 10.2)
	assert(ctx.exit_roshan == false, "stale Roshan steer kept")
	route.bend = {path = {vec(300, 200), vec(1000, 0)}, index = 1, seen = 10.2, pos = vec(0, 0)}
	fn(ctx, "hero", door, route, 10.3)
	assert(ctx.exit_x == 300 and ctx.exit_y == 200, "next corridor bend is not the dodge target")
end)

check("exit dodge context: stall, low hp and inside", function()
	local door = vec(1000, 0)
	local route = {goal = door, phase = "approach"}
	local ctx = {}
	local fn = ctx_env({pos = vec(0, 0)})
	fn(ctx, "hero", door, route, 10)
	fn(ctx, "hero", door, route, 10.5)
	assert(ctx.exit_stalled == true, "no progress for 0.5 s is not stalled")
	local moving = ctx_env({pos = vec(0, 0)})
	local r2, c2 = {goal = door, phase = "approach"}, {}
	moving(c2, "hero", door, r2, 10)
	local fn3 = ctx_env({pos = vec(120, 0)})
	fn3(c2, "hero", door, r2, 10.5)
	assert(c2.exit_stalled == false, "negative: progress reported as a stall")
	local weak = ctx_env({pos = vec(0, 0), hp = 0.2})
	weak(ctx, "hero", door, {goal = door, phase = "approach"}, 20)
	assert(ctx.exit_run == false and ctx.exit_swarm == true and ctx.exit_lane == true, "low hp far from the door")
	fn(ctx, "hero", door, {goal = door, phase = "inside"}, 30)
	assert(ctx.exit_x == nil and ctx.exit_run == false and ctx.exit_lane == false, "negative: inside still steers the dodger")
end)

local function plan_env(o)
	local env = {
		run = {objectives = o.objectives or {}, stage_start_pos = vec(0, 0)},
		Entity = {GetAbsOrigin = function() return o.pos end},
		NPC = {HasModifier = no, IsStunned = no},
		GridNav = {IsTraversable = yes}, Vector = Vector,
		plates = {clear_line_wide = yes},
	}
	fragment("function plates.exit_plan(", "local function next_exit_turn(", env)
	return env
end

check("exit plan phases, lane rotation and side nudge", function()
	local o = {pos = vec(0, 0)}
	local env = plan_env(o)
	local goal = vec(2000, 0)
	local r = env.plates.exit_plan("hero", goal, 1)
	assert(r.phase == "approach" and r.step == 0 and r.ux == 1 and r.uy == 0, "approach")
	o.pos = vec(1000, 0)
	env.plates.exit_plan("hero", goal, 1.1)
	r = env.plates.exit_plan("hero", goal, 2.5)
	assert(r.step == 1 and env.run.exit_push_ban == 3.5, "no progress for 1.25 s does not rotate the approach lane")
	o.pos = vec(1800, 0)
	r = env.plates.exit_plan("hero", goal, 3)
	assert(r.phase == "cross" and r.step == 0, "door crossing")
	r = env.plates.exit_plan("hero", goal, 3.7)
	assert(r.step == 1, "stuck crossing does not rotate")
	local nudge = env.plates.door_side_step(r, o.pos)
	assert(nudge and nudge.x == 1800 and math.abs(nudge.y) == 118, "side nudge")
	o.pos = vec(2150, 0)
	env.run.objectives.GetBackstage = true
	r = env.plates.exit_plan("hero", goal, 4)
	assert(r.phase == "inside" and env.run.in_vestibule == true, "inside")
end)

check("negative: a pending objective keeps the crossing going", function()
	local o = {pos = vec(2150, 0), objectives = {GetBackstage = false}}
	local env = plan_env(o)
	local r = env.plates.exit_plan("hero", vec(2000, 0), 1)
	assert(r.phase == "cross" and env.run.in_vestibule == false, "unconfirmed entry treated as inside")
end)

check("door through point lies beyond the arch on the route axis", function()
	local env = {
		run = {exit_route = {ux = 1, uy = 0, phase = "approach", depth = -500}},
		Entity = {GetAbsOrigin = function() return vec(1500, 0) end, GetIndex = function() return 4 end},
		GridNav = {IsTraversable = yes}, Vector = Vector, now = function() return 1 end,
		plates = {clear_line_wide = yes},
	}
	fragment("function plates.door_through_pt(", "function plates.try_exit_push(", env)
	local p = env.plates.door_through_pt("hero", vec(2000, 0), 0)
	assert(p.x == 2195 and p.y == 0, "through point " .. p.x .. "," .. p.y)
	env.run.exit_route.depth = 300
	p = env.plates.door_through_pt("hero", vec(2000, 0), 0)
	assert(p.x == 2445, "deep crossing does not push further in")
end)

check("hazard routing is off on the exit run", function()
	local env = {run = {route_grid = true, route_until = 100, backstage_since = 5}, plates = {}}
	fragment("function plates.route_scale(t)", "function plates.hot_segment(", env)
	assert(env.plates.route_scale(10) == 0, "exit run still uses hot segments")
	env.run.backstage_since = nil
	assert(env.plates.route_scale(10) == 1.65, "negative: normal routing lost")
end)

local function push_env(o)
	local moves = {}
	local env = {
		run = o.run or {}, t_now = o.t or 10, pos = vec(0, 0), exit_goal = o.goal, dist_exit = o.goal.x,
		eff_exit = o.goal.x, exit_wp = o.goal, through_pt = vec(o.goal.x + 220, 0), skip_door_clip = false,
		roshan_live = o.roshan ~= nil, roshan_dist = o.roshan, hp = 0.8, NPC = {IsStunned = no},
		stalled = no, log = function() end, set_task = function() end, Vector = Vector,
		plates = {clear_line_wide = yes},
		move_to = function(p, a, skip) moves[#moves + 1] = {p = p, skip = skip} end,
	}
	local out = fragment("\t\tlocal ep = run.exit_push\n", "\t\tlocal units = ui.fight:Get()", env, "\nreturn 'fell'\nend", "return function()\n")
	return out, env, moves
end

check("direct door push at 520 aims past the arch and slides once when blocked", function()
	local run_push, env, moves = push_env({goal = vec(480, 0)})
	assert(run_push() == true and moves[1].p.x == 700, "no direct push at 480")
	assert(env.run.exit_push and env.run.exit_push.best == 480, "push state")
	env.t_now, env.run.exit_push.chk_t = 12, 10.5
	assert(run_push() == true and #moves == 2 and moves[2].p.y ~= 0, "blocked push does not slide sideways")
	assert(env.run.exit_push == nil and env.run.exit_push_ban == 13.5, "slide does not ban the push")
	env.t_now = 12.2
	assert(run_push() == "fell", "push not banned after the slide")
end)

check("negative: no direct push far from the door or beside Roshan", function()
	local run_push = push_env({goal = vec(600, 0)})
	assert(run_push() == "fell", "pushed from 600 without a stall")
	run_push = push_env({goal = vec(480, 0), roshan = 700})
	assert(run_push() == "fell", "pushed into Roshan")
end)

check("vestibule follows the exit brain", function()
	local vest = between("local route = plates.exit_plan(hero, exit_goal, t_now)", "\telseif roshan_live and roshan_dist < 760 then\n\t\tif PILOT.yielding(now())")
	assert(vest:find("if route.phase == \"approach\" and not (roshan_live and roshan_dist < 900) then", 1, true), "approach bend")
	assert(vest:find("plates.exit_bend(route, pos, exit_goal, t_now)", 1, true), "bend owner is the route")
	assert(vest:find("if roshan_live and roshan_dist < 920 then", 1, true), "Roshan steer from 920")
	assert(vest:find("combat_step(hero, units, exit_wp, rush_pull, nil, through_pt, true)", 1, true), "pull aims past the arch")
	assert(vest:find("walk_to(through_pt, false)", 1, true), "walk aims past the arch")
	assert(not src:find("run.exit_blocked_goal = exit_goal", 1, true), "exit push ban still redirects the door walk")
	assert(src:find("if rdist >= (goal and 920 or 760) then", 1, true), "roshan_escape_pt range")
	assert(src:find("local function move_to(pos, attack_move, skip_clip)", 1, true), "move_to skip_clip")
end)

check("waypoint hands a split grid to the engine on the exit run", function()
	local wp = between("local function waypoint(pos, goal)", "pick_skirt_detour = function")
	assert(select(2, wp:gsub("local snapped = snap_goal_traversable%(pos, goal, 480%)", "")) == 2, "native handoff")
	assert(not wp:find("dx / dl * 150", 1, true), "exit overshoot kept")
	local bend = between("function plates.exit_bend(", "function plates.exit_plan(")
	assert(not bend:find("shared.dodge_until", 1, true), "a dodge still drops the corridor bend")
	assert(bend:find("combat_1_bubble_frogs", 1, true), "bubble frogs native order")
end)

check("brain feeds the full exit context to the dodger", function()
	local calls = {}
	local env = {
		dctx = {}, hero = "hero", t = 5, backstage_open = yes, ui = {objectives = {Get = yes}},
		run = {backstage_since = 1, arrow = vec(1, 2), exit_route = {}},
		plates = {exit_dodge_ctx = function(...) calls[#calls + 1] = {...} end},
	}
	fragment("\t\t\tlocal door = (run.backstage_since", "\t\t\tlocal an, sw = run.anim, run.swing", env)
	assert(#calls == 1 and calls[1][3] == env.run.arrow and calls[1][4] == env.run.exit_route and calls[1][5] == 5, "args")
	env.backstage_open = no
	fragment("\t\t\tlocal door = (run.backstage_since", "\t\t\tlocal an, sw = run.anim, run.swing", env)
	assert(#calls == 2 and calls[2][3] == nil, "negative: closed gate still reports a door")
end)

assert(#failed == 0, "\n" .. table.concat(failed, "\n"))
print("r420 exit OK")
