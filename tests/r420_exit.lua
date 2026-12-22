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
		HAZ = {escape = {urgent = fragment("function E.urgent(h)", "\nend\n", {}, "\nend\nreturn E.urgent", "local E = {}\n")}},
	}, "\nend\nreturn should_dodge")
end
local function body() return {roshan_body = true, t = 3, dt = "phys", bkb = true, cc = true, r = 540, dmax = 3500} end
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

local function vest_head(live)
	local route = {phase = "approach", goal = vec(1000, 0)}
	local env = {
		plates = {exit_plan = function() return route end, exit_dodge_ctx = function() end},
		hero = "hero", exit_goal = vec(1000, 0), t_now = 10, run = {}, pos = vec(0, 0),
		roshan_live = live ~= false, hp_frac = function() return 0.9 end, PILOT = {yielding = no},
	}
	return fragment("local route = plates.exit_plan(hero, exit_goal, t_now)", "\t\tlocal past_threshold = route.phase", env,
		"\nreturn route\nend", "return function()\n")()
end

local function cross_env(esc)
	local moves = {}
	local env = {
		path_length = function() return 0 end, finale_phase = 1, dist_exit = 200, t_now = 10, run = {}, pos = vec(1800, 0),
		hero = "hero", exit_goal = vec(2000, 0), route = {phase = "cross", step = 0, depth = -50},
		roshan_live = true, roshan_dist = 600, roshan_pos = vec(2000, 300), shared = {},
		set_task = function() end, sustain = function() end, carrying_crystal = no,
		plates = {door_through_pt = function() return vec(2200, 0) end, clear_line_wide = yes,
			roshan_escape_pt = function() return esc end, door_side_step = function() end},
		move_to = function(p) moves[#moves + 1] = p end, walk_to = function(p) moves[#moves + 1] = p end,
	}
	local fn = fragment("\t\tlocal eff_exit = path_length(pos, exit_goal)\n", "\t\tlocal exit_wp = waypoint(pos, through_pt)\n", env,
		"\nreturn 'fell'\nend", "return function()\n")
	return fn, env, moves
end

check("Roshan body goes to the exit brain only while the brain steers around him", function()
	assert(vest_head().roshan_at == 10, "live Roshan is not handed to the exit brain each tick")
	assert(vest_head(false).roshan_at == nil, "negative: dead Roshan still handed to the exit brain")
	local esc = vec(1700, -300)
	local fn, env, moves = cross_env(esc)
	assert(fn() == true and moves[1] == esc and env.route.roshan_at == 10, "crossing walks into Roshan without a steer")
	fn, env, moves = cross_env(nil)
	assert(fn() == true and moves[1].x == 2200 and env.route.roshan_at == nil, "negative: no steer still hands Roshan over")
	local tail = between("\t\tlocal exit_wp = waypoint(pos, through_pt)\n", "\t\tlocal ep = run.exit_push\n")
	assert(tail:find("if esc_pt then\n\t\t\t\troute.roshan_at = t_now", 1, true), "open-room Roshan steer does not hand over")
end)

check("escape segments still see Roshan while the brain owns his body", function()
	local make = fragment("\tlocal seg_fn = ", "\n", {}, "\nreturn seg_fn\nend", "return function(ctx, filter_fn)\n")
	local sf = make({exit_roshan = true}, no)
	assert(sf({roshan = true}, 0.3) == true and sf({}, 0.3) == false, "Roshan dropped from escape checks")
	assert(make({}, no) == no and make(nil, no) == no, "negative: plain filter replaced")
	assert(src:find("HAZ.eval_segment(hx,hy,cx,cy,t,ms,seg_fn,ft,wheels)", 1, true)
		and src:find("HAZ.eval_segment(hx,hy,hx+dx*f,hy+dy*f,t,ms,seg_fn,ft,", 1, true), "escape segments use the dodge filter")
end)

check("spirit siphon tether carries the siphon flag for the exit swarm rule", function()
	local active = {}
	local env = {active = active, TIER_LETHAL = 3, H = {}}
	fragment("function H.siphon(src, idx, p, t, hit)", "\nend\n", env, "\nend\n")
	env.H.siphon("dp", 1, vec(0, 0), 1, false)
	local hz = assert(active["drain:1"])
	assert(hz.siphon == true and hz.label == "spirit_siphon", "siphon tether has no siphon flag")
	local sd = dodge_fn()
	local want, why = sd(hz, 0.3, DEF, 3, false, 1, {exit_lane = true, exit_swarm = true})
	assert(want == false and why == "exit_swarm", "exit swarm still breaks the tether: " .. tostring(why))
	assert(select(2, sd(hz, 0.3, DEF, 3, false, 1, {exit_lane = true})) ~= "exit_swarm", "negative: healthy lane drops the tether")
end)

check("door mobility runs during the Roshan chase and after a push ban", function()
	local boosts = {}
	local env = {
		pos = vec(0, 0), through_pt = vec(900, 0), t_now = 10, shared = {}, hero = "hero",
		exit_goal = vec(800, 0), dist_exit = 800, eff_exit = 800, hp = 0.8,
		run = {exit_push_ban = 12}, route = {step = 1},
		roshan_live = true, roshan_dist = 600, roshan_pos = vec(400, 300),
		waypoint = function(_, g) return g end, carrying_crystal = yes, ui = {items = {Get = no}},
		set_task = function() end, sustain = function() end, move_to = function() end,
		plates = {door_boost = function(...) boosts[#boosts + 1] = {...} return true end,
			roshan_escape_pt = function() return vec(1, 1) end},
	}
	local fn = fragment("\t\tlocal exit_wp = waypoint(pos, through_pt)\n", "\t\tlocal ep = run.exit_push\n", env,
		"\nreturn 'fell'\nend", "return function()\n")
	assert(fn() == true and #boosts == 1, "no door mobility beside Roshan or under a push ban")
	assert(env.route.mobility_at == 10.5, "door mobility not throttled on the route")
	env.t_now = 10.2
	fn()
	assert(#boosts == 1, "negative: mobility retried inside its throttle")
	local db = between("function plates.door_boost(", "function plates.escort_live(")
	assert(db:find("plates.door_through_pt(hero, goal, run.exit_route and run.exit_route.step or 0)", 1, true), "door boost ignores the route step")
end)

local function angles_env()
	local H = {}
	fragment("function H.line_radius(h,along)", "local function eval_one(", {H = H})
	local D = {}
	fragment("function D.lane_volley(h)", "local function build_candidates(", {D = D, HAZ = H})
	return D
end

check("exit angles add on-axis door steps after a disk or beam cut", function()
	local D = angles_env()
	local pts = {}
	local function add(x, y, b) pts[#pts + 1] = {x = x, y = y, b = b} end
	local function axis()
		local n = 0
		for _, p in ipairs(pts) do if p.y == 0 and p.b == 200 then n = n + 1 end end
		return n
	end
	D.exit_angles(add, 0, 0, 30, {roshan = true, r = 540}, {exit_flow = true, exit_x = 1000, exit_y = 0})
	assert(axis() == 3, "no straight candidates toward the door: " .. axis())
	pts = {}
	D.exit_angles(add, 0, 0, 30, {roshan = true, r = 540}, {exit_flow = true, exit_x = 200, exit_y = 0})
	assert(axis() == 1, "negative: steps beyond the door added")
end)

check("flame exit cuts use the cone width at the cut point", function()
	local D = angles_env()
	local pts = {}
	local function add(x, y) pts[#pts + 1] = {x = x, y = y} end
	local flame = {flame = true, x = -300, y = 0, ux = 1, uy = 0, w = 195, dist = 600}
	flame.ew = flame.w + flame.dist * 0.4142
	D.exit_angles(add, 0, 0, 30, flame, {exit_lane = true, exit_x = 2000, exit_y = 0})
	local p = assert(pts[1], "no flame cut")
	local half = flame.w + (flame.ew - flame.w) * (300 + p.x) / 600
	assert(math.abs(math.abs(p.y) - (half + 78)) < 0.01, "flame cut inside the cone: " .. p.y)
end)

check("exit swarm caps dodges into a melee pack on the door line", function()
	local risk = -400
	local env = {strictly_safe = true, is_wheel = false, spray = false, ctx = {exit_swarm = true},
		cx = 0, cy = 0, enemies = {}, def = {hp_frac = 0.4}, D = {melee_pressure = function() return risk end}, seg = {}}
	local fn = fragment("\t\t\tif strictly_safe and not is_wheel and not spot_sz and not seg.cleave_gap and not seg.bounce_gap\n\t\t\t\tand (spray or (ctx and ctx.exit_swarm)) then",
		"\t\t\tif enr_allies", env, "\nreturn sc, rank\nend", "return function()\nlocal sc, rank = 0, 3\n")
	local sc, rank = fn()
	assert(sc == -800 and rank == 2.86, "melee pack on the door line not capped")
	risk = -100
	sc, rank = fn()
	assert(sc == 0 and rank == 3, "negative: light pressure capped")
	env.ctx, risk = {}, -400
	sc, rank = fn()
	assert(sc == 0 and rank == 3, "negative: cap without swarm or spray")
	assert(src:find("local spray = D.lane_volley(q.primary) and not (spot_sz or is_wheel or has_wheels or q.outside_safe or def.tethered or tether_anchor)", 1, true), "spray missing")
end)

check("Lich pull handling follows exit_run and exit_lane, not any open door", function()
	local HAZ = {lich_pull = function() return {x = 0, y = 0}, 1 end}
	local pull_of = fragment("\tlocal pull, pull_in = HAZ.lich_pull(t)\n", "\tlocal w_lag", {HAZ = HAZ}, "\nreturn pull\nend", "return function(t, ctx)\n")
	assert(pull_of(1, {exit_x = 5}) ~= nil, "a far door drops the Lich pull")
	assert(pull_of(1, {exit_run = true}) == nil, "negative: exit run keeps the Lich pull")
	local D = {}
	fragment("function D.lich_step(hero, p, def, ctx, filter)", "\tlocal dx, dy = p.x - src.x", {D = D, HAZ = HAZ}, "\treturn 'step'\nend")
	local def = {gt = 1, bkb_rem = 0}
	assert(D.lich_step("h", vec(0, 0), def, {exit_x = 5, rush_door = true}) == "step", "a far door skips the Lich pre-step")
	assert(D.lich_step("h", vec(0, 0), def, {exit_lane = true}) == false and D.lich_step("h", vec(0, 0), def, {exit_run = true}) == false,
		"negative: exit lane still pre-steps")
	assert(src:find('q.primary.layer == "cast" and not (ctx and (ctx.manual_play or ctx.exit_run or ctx.rush_door)) then', 1, true),
		"Chain Frost sidestep still keyed on exit_x")
end)

check("exit goal keeps the locked arrow goal and the last exit goal", function()
	local G = vec(3000, 0)
	local env = {want_exit = true, run = {exit_route = {arrow = true, goal = G}}, exit_spot = function() return vec(100, 0) end, hint_spot = function() end}
	local fn = fragment("\tlocal exit_goal = want_exit and (", "\tif want_exit and exit_goal then", env, "\nreturn exit_goal\nend", "return function()\n")
	assert(fn() == G, "lost arrow jumps to the scanned spot")
	env.run, env.exit_spot = {last_exit_goal = G}, function() end
	assert(fn() == G, "no spot drops the exit goal")
	env.run, env.exit_spot = {exit_route = {goal = G}}, function() return vec(100, 0) end
	assert(fn().x == 100, "negative: unlocked route beats the scan")
end)

check("pre-open gate lane feeds the dodger door, lane and swarm", function()
	local lane = {room = "r", t = 10, door = vec(1000, 0), via = vec(300, 200), until_t = 12, final = true, swarm = true}
	local env = {run = {encounter = "r", gate_lane = lane}, Entity = {GetAbsOrigin = function() return vec(0, 0) end},
		hp_frac = function() return 0.9 end, plates = {}}
	fragment("local function next_exit_turn(", "function plates.follow_exit_bend(", env)
	local ctx = {}
	env.plates.exit_dodge_ctx(ctx, "hero", lane.door, nil, 10.5)
	assert(ctx.exit_flow and ctx.exit_lane and ctx.exit_swarm and ctx.exit_x == 300 and ctx.exit_y == 200, "pre-open approach not fed")
	assert(not ctx.exit_run and not ctx.rush_door, "negative: closed gate treated as the run")
	env.plates.exit_dodge_ctx(ctx, "hero", lane.door, nil, 12.5)
	assert(not ctx.exit_lane and not ctx.exit_flow, "negative: expired lane kept")
	local calls = {}
	local uenv = {dctx = {}, hero = "hero", t = 11, backstage_open = no, ui = {objectives = {Get = yes}},
		run = {gate_lane = lane}, wants = function(k) return k == "Survive" end, carrying_crystal = no,
		plates = {exit_approach = function() return lane end, exit_dodge_ctx = function(...) calls[#calls + 1] = {...} end}}
	fragment("\t\t\tlocal door = (run.backstage_since", "\t\t\tlocal an, sw = run.anim, run.swing", uenv)
	assert(calls[1][3] == lane.door, "brain drops the pre-open door")
	uenv.run.in_airlock = true
	fragment("\t\t\tlocal door = (run.backstage_since", "\t\t\tlocal an, sw = run.anim, run.swing", uenv)
	assert(calls[2][3] == nil, "negative: airlock keeps the gate lane door")
	assert(src:find("run.gate_lane = not greedy_stay and left < travel + buf", 1, true), "flood does not record the gate lane")
	assert(src:find("run.exit_commit_until, run.to_exit_lock, run.hold_override, run.gate_lane = nil, nil, nil, nil", 1, true),
		"free wave keeps the gate lane")
end)

check("exit route follows the corridor bend in bonus rooms, brawls and spotlights", function()
	local R, hold = {}, {}
	local env = {run = {exit_route = R, hold = hold, in_airlock = true, encounter = "bonus_tight_rope"}, fight = {brawl = true},
		spot = {active = true}, shared = {dc_spotlight_active = true}, ui = {ported_extra = {Get = no}}, plates = {}}
	fragment("function plates.exit_bend(owner, pos, goal, t)", "\tlocal r = owner.bend", env, "\treturn 'bend'\nend")
	assert(env.plates.exit_bend(R, vec(0, 0), vec(1000, 0), 1) == "bend", "exit route bend gated off")
	assert(env.plates.exit_bend(hold, vec(0, 0), vec(1000, 0), 1) == nil, "negative: survival bend ignores its gates")
	assert(env.plates.exit_bend(R, vec(0, 0), vec(300, 0), 1) == nil, "negative: close door still bends")
end)

local function path_env(o)
	local env = {
		now = function() return 5 end, run = {backstage_since = o.exiting and 1 or nil, last_exit_goal = o.last},
		plates = {route_scale = function() return 0 end, path_hits_walls = no, refresh_trees = function() return {} end},
		GridNav = {BuildPath = function(_, g) return o.paths(g) end},
		snap_goal_traversable = function(_, g) return g end,
	}
	return fragment("local function ensure_path(pos, goal, force, slot)", "\tlocal hot = false", env, "\nreturn native_ok\nend\nreturn ensure_path")
end

check("backstage engine paths accept a short arch tail and retry the last exit goal", function()
	local goal = vec(700, 0)
	local short = function() return {vec(30, 0), vec(60, 0)} end
	assert(path_env({exiting = true, paths = short})(vec(0, 0), goal, true), "short engine path rejected on the exit run")
	assert(not path_env({paths = short})(vec(0, 0), goal, true), "negative: normal rooms accept a short engine path")
	local arch = vec(650, 0)
	local retry = function(g) if g == arch then return {vec(300, 0), vec(640, 0)} end return {} end
	assert(path_env({exiting = true, last = arch, paths = retry})(vec(0, 0), goal, true), "no retry toward the last exit goal")
end)

check("open-room exit bias is not doubled for a Roshan primary", function()
	local env = {ctx = {exit_x = 0, exit_y = 0}, is_wheel = false, hx = 1000, hy = 0, cx = 500, cy = 0, q = {primary = {roshan = true}}}
	local fn = fragment("\t\t\tif ctx and ctx.exit_x and ctx.exit_y and not is_wheel then", "\t\t\tif kiting and kx", env,
		"\nreturn sc\nend", "return function()\nlocal sc, rank = 0, 3\n")
	assert(fn() == 600, "Roshan primary doubles the far-door bias: " .. fn())
	env.cx = 900
	assert(math.abs(fn() - 220) < 1e-9, "negative: small gain scaled")
end)

check("Roshan within 560 always gets a steer beside a short leg", function()
	local env = {GridNav = {IsTraversable = yes}, shared = {blocked_at = no}, plates = {tree_blocked_pt = no}, Vector = Vector, run = {}}
	local fn = fragment("\tlocal function open_xy(x, y)", "\tif not need_steer then", env, "\nreturn need_steer\nend",
		"return function(pos, goal, rpos)\nlocal rdist, z = (rpos - pos):Length2D(), 0\n")
	assert(fn(vec(0, 0), vec(300, 0), vec(100, 500)) == true, "Roshan beside a short leg skipped")
	assert(fn(vec(0, 0), vec(300, 0), vec(-500, 0)) == nil, "negative: Roshan behind with an open lane still steers")
end)

check("room changes drop the previous door goal and route", function()
	local _, n = src:gsub("run%.last_exit_goal, run%.exit_route, run%.door_side_t = nil, nil, nil", "")
	assert(n >= 3, "stale exit goal survives room changes: " .. n)
	assert(src:find("run.exit_route, run.finale_commit_until, run.last_exit_goal = nil, nil, nil", 1, true), "closed gate keeps the last exit goal")
end)

check("exit_reach keeps the exit run past a ready reach, and no never-set lane flags", function()
	local sd = dodge_fn()
	local reach = {sh = "circle", t = 3, dt = "magic", precaution = true, pulverize = true}
	assert(select(2, sd(reach, 0.3, DEF, 3, false, 1, {exit_run = true})) == "exit_reach", "exit run reversed for a pulverize reach (escape.lua.inc produces it)")
	assert(select(2, sd(reach, 0.3, DEF, 3, false, 1)) ~= "exit_reach", "negative: exit_reach outside an exit run")
	reach.precaution = nil
	assert(select(2, sd(reach, 0.3, DEF, 3, false, 1, {exit_run = true})) ~= "exit_reach", "negative: a live pulverize channel skipped on the exit run")
	assert(not src:find("h.bubble_lane or h.ranged_shot", 1, true), "lane_volley keeps never-set flags")
end)

assert(#failed == 0, "\n" .. table.concat(failed, "\n"))
print("r420 exit OK")
