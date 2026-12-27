local f = assert(io.open(assert(arg[1]), "rb"))
local src = f:read("a"):gsub("\r\n", "\n")
f:close()
local function cut(first, last, from)
	local i = assert(src:find(first, from or 1, true), first)
	local j = assert(src:find(last, i + #first, true), last)
	return src:sub(i, j - 1), i
end
local failed = {}
local function check(name, fn)
	local ok, err = pcall(fn)
	if not ok then failed[#failed + 1] = name .. ": " .. tostring(err) end
end
local function yes() return true end
local function no() return false end
local function stub()
	return setmetatable({}, {__index = function(t, k) local fn = function() end rawset(t, k, fn) return fn end})
end
local function lazy(v) return setmetatable({}, {__index = function() return v end}) end
local V = {}
V.__index = V
local function vec(x, y, z) return setmetatable({x = x, y = y, z = z or 0}, V) end
V.__sub = function(a, b) return vec(a.x - b.x, a.y - b.y, (a.z or 0) - (b.z or 0)) end
V.__add = function(a, b) return vec(a.x + b.x, a.y + b.y, (a.z or 0) + (b.z or 0)) end
V.__mul = function(a, b) return vec(a.x * b, a.y * b) end
function V:Length2D() return math.sqrt(self.x ^ 2 + self.y ^ 2) end
function V:Length() return math.sqrt(self.x ^ 2 + self.y ^ 2 + self.z ^ 2) end
function V:Normalized() local l = self:Length2D() return vec(self.x / l, self.y / l) end
local function gap(a, b, c, d) return math.sqrt((a - c) ^ 2 + (b - d) ^ 2) end

local LANE_HEAD = "\t\tlocal route = plates.exit_plan(hero, exit_goal, t_now)\n"
local EXIT = "local walk_to\nlocal path_length\n"
	.. cut("local function stalled(pos, goal, patience, loiter)", "\nlocal walk_to\n") .. "\n"
	.. cut("local function move_to(pos, attack_move, skip_clip)", "\nlocal path_length\n") .. "\n"
	.. cut("local function cell_of(v)", "function plates.watch_approach(") .. "\n"
	.. cut("function plates.roshan_escape_pt(", "local function exit_spot(") .. "\n"
	.. cut("function plates.exit_unjam(", "function plates.defend_exit(") .. "\n"
	.. cut("function plates.exit_bend(", "function plates.follow_exit_bend(") .. [[

return function(hero)
	local pos = Entity.GetAbsOrigin(hero)
	local t_now, open = now(), true
	local roshan = W.roshan
	local roshan_pos = roshan and Vector(roshan.x, roshan.y) or nil
	local roshan_live = roshan ~= nil
	local roshan_dist = roshan and (roshan_pos - pos):Length2D() or math.huge
	local fleft = nil
	local finale_phase = roshan_live and 2 or 1
	local exit_goal = run.arrow
	if open then
]] .. cut(LANE_HEAD, "\tlocal hold, hold_exit, hold_left,") .. "\nreturn false end"

local function exit_world(o)
	local door, sx, sy = o.door or vec(0, 0), o.sx or 3800, o.sy or 0
	local ax, near, far = o.ax or 1, o.near or 60, o.far or 440
	local W = {t = 100, pos = vec(o.x, o.y or 0), breakouts = 0, orders = {}}
	W.roshan = o.roshan and {x = o.roshan[1], y = o.roshan[2]} or nil
	local env = {W = W, GRID = 64, TAG = "t", NPC_PREFIX = "npc_dota_dark", SHOPKEEPER = "shop", PLATE = "p", Vector = vec,
		RING = {}, ORDER = lazy(1), Enum = {ModifierState = lazy(1)}}
	local run = {safe = vec(sx, sy), stage_start_pos = vec(sx, sy), encounter = o.room or "combat_6_acrobat", arrow = door,
		objectives = {GetBackstage = false, DefeatBoss = o.boss}, boss_killed = o.boss, boss_killed_at = o.boss and 97,
		backstage_since = 100, backstage_open = true, wall_version = 0, jgate = {}, jl = function() end, detour_side = 1,
		route_risk = function() return 0 end}
	env.run = run
	env.shared = {journal = false}
	env.ext = {enabled = no, same_walk = yes, PURSUIT = {}, block_orders = {},
		remember_walk = function(p, a, t, d) run.last_move = {pos = p, attack = a, until_t = t + d, sent_t = t} end}
	env.plates = {exit_farm = no, door_boost = no, is_old_point = no, techies_depart = no, grapple_exit = no, cm_depart = no,
		axe_exit_cover = no, ally_info = function() return 0, {}, nil end,
		breakout_step = function() W.breakouts = W.breakouts + 1 W.breakout_at = W.breakout_at or W.t - 100 return true end}
	env.fight = {heroes = function() return {} end, brawl = false, busy = no, spell_silenced = no, dist = gap,
		enemies = function()
			local out = {}
			for i = 1, o.crowd or 0 do
				local a = i * 2 * math.pi / o.crowd
				out[i] = {npc = {}, name = "clown", hp = 200, weight = 1, threat = 1, x = W.pos.x + 130 * math.cos(a), y = W.pos.y + 130 * math.sin(a)}
			end
			return out
		end}
	env.spot = {active = false}
	env.ui = {fight = {Get = yes}, items = {Get = yes}, ported_extra = {Get = yes}, exit_farm = {Get = no}, objectives = {Get = yes}}
	env.PILOT = {yielding = no, spell_ok = yes, brain_item_ok = yes}
	env.now = function() return W.t end
	env.log = function() end
	env.set_task = function(a) run.task = a end
	env.hp_frac = function() return 1 end
	for _, k in ipairs({"sustain", "carrying_crystal", "hero_restricted", "stand_on_plate", "fight_step", "combat_step"}) do env[k] = no end
	env.find_airlock, env.nearest_npc = function() end, function() end
	env.Heroes = {GetLocal = function() return "h" end, GetAll = function() return {} end}
	env.Entities = {Contains = yes}
	env.Entity = {GetAbsOrigin = function() return vec(W.pos.x, W.pos.y) end, IsAlive = yes, IsEntity = yes,
		GetTeamNum = function() return 2 end, GetIndex = function() return 1 end}
	env.NPC = {IsStunned = no, HasModifier = no, HasState = no, IsChannellingAbility = no, IsRunning = function() return W.target ~= nil end,
		GetMoveSpeed = function() return 350 end, GetMana = function() return 0 end, GetItem = function() end,
		GetUnitName = function() return "npc_dota_hero_axe" end, GetHullRadius = function() return 24 end}
	env.GlobalVars = {GetFrameCount = function() return math.floor(W.t * 30 + 0.5) end}
	local function depth(p) return (p.x - door.x) * ax end
	env.GridNav = {}
	function env.GridNav.IsTraversable(p)
		local d = (math.floor(p.x / 64) * 64 + 32 - door.x) * ax
		local side = math.abs(math.floor(p.y / 64) * 64 + 32 - door.y)
		if d >= far then return side <= 1500 end
		return d <= near and side <= 400
	end
	function env.GridNav.BuildPath(a, b)
		if env.GridNav.IsTraversable(b) and (depth(a) >= far) == (depth(b) >= far) then return {b} end
		if not o.partial then return {} end
		local n, last = math.ceil((b - a):Length2D() / 16), a
		for i = 1, n do
			local p = a + (b - a) * (i / n)
			if not env.GridNav.IsTraversable(p) then break end
			last = p
		end
		return {last}
	end
	env.order = function(_, target, p)
		if W.t < (run.next_order or 0) then return false end
		W.target = p
		if p then W.orders[#W.orders + 1] = {(p - door):Length2D(), (W.pos - door):Length2D()} end
		run.next_order = W.t + 0.15
		return true, p, false
	end
	setmetatable(env, {__index = _G})
	W.env, W.door, W.step = env, door, assert(load(EXIT, "exit", "t", env))()
	return W
end

local function chase(o)
	local W = exit_world(o)
	local dt, speed, last = 1 / 30, o.speed or 350, nil
	local out = {back = 0, closest = math.huge}
	local limit = o.limit or 9
	while W.t < 100 + limit do
		W.step("h")
		if W.target and speed > 0 then
			local d = W.target - W.pos
			local len = d:Length2D()
			if len < 12 then W.target = nil else W.pos = W.pos + d * (math.min(len, speed * dt) / len) end
		end
		local r = W.roshan
		if r and o.chase then
			local d = gap(W.pos.x, W.pos.y, r.x, r.y)
			out.closest = math.min(out.closest, d)
			if d > 1 then r.x, r.y = r.x + (W.pos.x - r.x) / d * o.chase * dt, r.y + (W.pos.y - r.y) / d * o.chase * dt end
		end
		W.t = W.t + dt
		local left = (W.pos - W.door):Length2D()
		if last and left > last + 0.5 then out.back = out.back + dt end
		last = left
		if left <= 300 then out.entry = W.t - 100 break end
	end
	out.breakouts, out.breakout_at, out.world, out.left = W.breakouts, W.breakout_at, W, last
	return out
end
local function show(r) return string.format("entry %s back %.1f closest %.0f left %.0f", tostring(r.entry), r.back, r.closest, r.left) end

check("Roshan right behind does not turn the hero away from an open gate", function()
	for _, partial in ipairs({false, true}) do
		for _, pace in ipairs({330, 400}) do
			local r = chase({x = 1300, partial = partial, roshan = {1800, 0}, chase = pace})
			assert(r.entry and r.entry < 3.4 and r.back == 0 and r.closest > 250, pace .. " " .. show(r))
			r = chase({x = 1300, partial = partial, roshan = {1800, 0}, chase = pace, boss = true, room = "boss_automaton_morphling"})
			assert(r.entry and r.entry < 3.4 and r.back == 0, "boss room " .. show(r))
			assert(r.world.env.run.task == "backstage", "boss room task " .. tostring(r.world.env.run.task))
		end
		local r = chase({door = vec(-9216, -1431), x = -7905, y = -1431, sx = -5416, sy = -1431, partial = partial,
			roshan = {-7355, -1431}, chase = 400})
		assert(r.entry and r.entry < 3.4 and r.back == 0 and r.closest > 250, "left side gate " .. show(r))
	end
end)

check("control: the run without Roshan stays direct", function()
	for _, partial in ipairs({false, true}) do
		local r = chase({x = 1300, partial = partial})
		assert(r.entry and r.entry < 4 and r.back == 0, "straight " .. show(r))
		r = chase({door = vec(1431, -5120), x = 2330, y = -4998, sx = 2330, sy = -4998, partial = partial, room = "bonus_tight_rope"})
		assert(r.entry and r.entry < 3 and r.back == 0, "tight rope " .. show(r))
		for _, o in ipairs(r.world.orders) do assert(o[1] <= o[2], "order leads away from the gate") end
		r = chase({x = 2400, y = 300, boss = true, partial = partial, room = "boss_automaton_morphling"})
		assert(r.entry and r.entry < 7 and r.back == 0, "boss room " .. show(r))
	end
end)

check("control: Roshan ahead or a gate further than 800 keeps the steering", function()
	local W = exit_world({x = 700, partial = true})
	local plates, run = W.env.plates, W.env.run
	run.last_exit_goal = vec(0, 0)
	local pt = plates.roshan_escape_pt(vec(900, 0), vec(0, 0), vec(500, 0))
	assert(pt and gap(pt.x, pt.y, 500, 0) > 400, "Roshan ahead is not avoided")
	run.roshan_steer, run.last_exit_goal = nil, vec(-900, 0)
	pt = plates.roshan_escape_pt(vec(700, 0), vec(0, 0), vec(1200, 0))
	assert(pt, "distant gate skips the walkability check")
	run.roshan_steer, run.last_exit_goal, run.backstage_since = nil, vec(0, 0), nil
	pt = plates.roshan_escape_pt(vec(700, 0), vec(0, 0), vec(1200, 0))
	assert(pt, "closed gate skips the walkability check")
	run.roshan_steer, run.backstage_since = nil, 100
	assert(plates.roshan_escape_pt(vec(1300, 0), vec(600, 0), vec(1800, 0)) == nil, "open ground behind the hero still steers")
end)

check("a fresh Roshan stamp hands his body over to the exit run", function()
	local W = exit_world({x = 1300})
	local plates, ctx = W.env.plates, {}
	plates.exit_dodge_ctx(ctx, "h", vec(0, 0), {goal = vec(0, 0), phase = "approach", roshan_at = 99.9}, 100)
	assert(ctx.exit_roshan == true and ctx.exit_run == true, "fresh stamp ignored")
	plates.exit_dodge_ctx(ctx, "h", vec(0, 0), {goal = vec(0, 0), phase = "approach", roshan_at = 99}, 100)
	assert(ctx.exit_roshan == false, "control: stale stamp accepted")
end)

check("boss coins are swept only until Roshan arrives", function()
	local body = cut("\t\tlocal boss_just_died = (not roshan_live)", "\t\tlocal enc_side = run.encounter or \"\"")
	local function sweep(live)
		local got = 0
		local env = setmetatable({roshan_live = live, is_boss_room_now = true, ui = {boss_coins = {Get = yes}, fight = {Get = yes}, fight_style = {Get = function() return 0 end}}, t_now = 100, pos = vec(1300, 0),
			exit_goal = vec(0, 0), finale_phase = 1, hero = "h", run = {boss_killed_at = 97, objectives = {}}, spot = {}, hp_frac = function() return 1 end,
			plates = {travel_time = function() return 3 end, approach_pickup = function() got = got + 1 return true end},
			fight = {enemies = function() return {} end}, nearest_pickup = function() return {}, {pos = vec(1500, 0)} end}, {__index = _G})
		assert(load(body, "sweep", "t", env))()
		return got
	end
	assert(sweep(true) == 0, "sweep continues with Roshan alive")
	assert(sweep(false) == 1, "control: coins ignored without Roshan")
end)

check("a hero pinned at the open gate breaks out while Roshan is still 1200 away", function()
	local function pinned(rosh, speed, pace)
		return chase({x = 700, partial = true, crowd = 8, speed = speed or 0, roshan = {700 + rosh, 0}, chase = pace, limit = 6})
	end
	local r = pinned(1200)
	assert(r.breakouts > 0 and r.breakout_at <= 1, "no breakout at 1200")
	assert(pinned(3000).breakouts > 0, "control: distant Roshan stops the breakout")
	assert(pinned(700).breakouts == 0, "control: breakout with Roshan at 700")
	r = pinned(1200, 350, 400)
	assert(r.breakouts == 0 and r.entry and r.entry < 3.2, "control: running hero breaks out " .. show(r))
end)

local COMBAT_HEAD = "return function(units, target, close_melee)\n\tlocal nearest, trapped, is_rooted, exit_rush, stuck_bodies = target, false, false, false, false\n"
	.. "\tlocal goal, box_chaser, boss_tgt, door_left, retreat_hint, anchor, goal_final, drain, swinging, pending_attack, boss_chase\n\tlocal cast_max_cp, ally, ally_a, steer_goal, focus, pull, is_tethered, prio_chase, field, ring_focus\n"
local kite_line, kite_at = cut("\tlocal kiting_now = box_chaser ~= nil", "\n\tif kiting_now and not exit_rush")
local COMBAT = COMBAT_HEAD .. kite_line .. "\n"
	.. "\tlocal function attack_cast() env_casts[#env_casts + 1] = kiting_now return false end\n"
	.. cut("\tlocal left = phase_left()\n\tlocal limit = engage_limit(hero, hp)", "\nlocal IMMEDIATE, NO_TARGET = 2048, 4", kite_at)
local COMBAT_DEFS = cut("local function engage_limit(hero, hp)", "\nlocal function crowd_weight(")
	.. "\n" .. cut("function PILOT.pack_contact(", "function spot.boss_orbit_spot(")
	.. "\n" .. cut("function spot.burst_pressure(", "function PILOT.pressure(")
	.. "\n" .. cut("function plates.crowded_route(", "function plates.evade_at_gate(")

local function combat(o)
	local log, hp = {}, o.hp or 0.7
	local env = stub()
	local function put(k, v) rawset(env, k, v) end
	local key = o.hero or "muerta"
	local ranged = o.ranged ~= false
	for k, v in pairs({hero = "H", t = 20, hp = hp, hx = 0, hy = 0, pos = vec(0, 0), range = ranged and 600 or 175, ready = o.ready ~= false,
		point = 0.3, spa = 0.8, ranged = ranged, careful = o.careful == true, PLATE = "p", TAG = "x", ORDER = {}, HERO_PLAN = {[key] = {attacker = true}},
		snap_physical = false, target_ir = false, after_dodge = false, env_casts = {}, Vector = vec, RING = {cos = {}, sin = {}}}) do put(k, v) end
	for k, v in pairs({math = math, string = string, table = table, ipairs = ipairs, pairs = pairs, type = type, tostring = tostring, pcall = pcall, next = next}) do put(k, v) end
	for i = 1, 16 do env.RING.cos[i], env.RING.sin[i] = math.cos(i * math.pi / 8), math.sin(i * math.pi / 8) end
	put("run", {encounter = "combat_7_broodmother", hit_at = o.hit_at, pressure = o.pressure})
	put("shared", {danger_at = function() return o.danger or 0 end, dc_dodger_pending = o.dodge, kiting_until = 0})
	local units = {}
	local n = o.n or 7
	for i = 1, n do
		local a = i * 2 * math.pi / n
		units[i] = {npc = "c" .. i, name = "creep", x = 120 * math.cos(a), y = 120 * math.sin(a), vx = 0, vy = 0, hull = 24, reach = 150,
			threat = o.threat or 1, hp = 900, hits_to_kill = 9}
	end
	if o.caster then units[n + 1] = {npc = "w", name = "w", x = 400, y = 0, hull = 24, reach = 600, threat = 2, hp = 900, caster = true, ranged = true, on_me = true} end
	put("NPC", stub())
	for k, v in pairs({HasModifier = function(_, m) return o.mods ~= nil and o.mods[m] == true end, HasState = no, IsStunned = no, IsRanged = function() return ranged end,
		GetModifier = function(_, m) if o.veil and m == "modifier_muerta_pierce_the_veil_buff" then return {die = 20 + o.veil} end end,
		GetUnitName = function(u) return u == "H" and "npc_dota_hero_" .. key or "creep" end, GetCurrentLevel = function() return 15 end,
		GetHullRadius = function() return 24 end, GetAttackRange = function() return 150 end, GetMinDamage = function() return 100 end,
		GetBonusDamage = function() return 0 end}) do rawset(env.NPC, k, v) end
	put("Modifier", {GetDieTime = function(m) return m.die end})
	put("Entity", stub())
	rawset(env.Entity, "GetMaxHealth", function() return 2500 end)
	rawset(env.Entity, "GetHealth", function() return 2500 * hp end)
	put("Entities", {Contains = yes})
	put("Enum", {ModifierState = {}})
	put("DC_COMBAT", {careful = function() return o.careful == true end})
	put("fight", stub())
	for k, v in pairs({dist = gap, brawl = false, aw_hold = false, aw_rune_spawn_t = false, can_strike = yes, busy = no, has_relic = no, lc_duel_live = no, elite = no}) do rawset(env.fight, k, v) end
	put("spot", stub())
	for k, v in pairs({active = false, boss = false, best = false, point_hazard = function() return 0 end, is_stage_boss = no, wave_recover = no,
		filter_reachable = function() return units, false, units end}) do rawset(env.spot, k, v) end
	put("ui", setmetatable({}, {__index = function() return {Get = no} end}))
	put("PILOT", {clown_swarm = no, wave_exit = no})
	put("plates", stub())
	for k, v in pairs({grid_ok = yes, tree_blocked_pt = no, pressure_ring = function() return {}, o.press or 0 end, breakout_lane = function() return 200 end, breakout_safe = yes,
		breakout_step = function() log[#log + 1] = "MOVE boxed" return true end}) do rawset(env.plates, k, v) end
	put("ext", stub())
	rawset(env.ext, "swing_order", function(_, u) log[#log + 1] = "ATTACK " .. u return true end)
	rawset(env.ext, "diff_cfg", function() return {engage = 1, buffer = 1} end)
	rawset(env.ext, "DIFF_TABLE", {{engage = 1, buffer = 1, tank_ehp = 1800, tank_run = 0.34}})
	put("hero_key", function() return key end)
	put("order", function() log[#log + 1] = "MOVE " .. tostring(env.run.task) return true end)
	put("set_task", function(k) env.run.task = k end)
	put("wants", function(k) return o.wants == k end)
	put("walkable", yes)
	put("clear_line", yes)
	for _, k in ipairs({"lane_cost", "stuck_cost", "closed_cost", "face_time"}) do put(k, function() return 0 end) end
	put("best_spot", function() return 400, 0, 5, 0, 400, 0 end)
	put("attack_buff_up", no)
	assert(load(COMBAT_DEFS .. "\nPILOT.limit = engage_limit", "defs", "t", env))()
	put("engage_limit", env.PILOT.limit)
	assert(load(COMBAT, "combat", "t", env))()(units, units[1], n * (o.threat or 1))
	return {text = table.concat(log, " | "), move = table.concat(log, " "):find("MOVE", 1, true) ~= nil,
		attack = table.concat(log, " "):find("ATTACK", 1, true) ~= nil, env = env, standing = env.run.pack_stand == 20}
end
local function stands(name, o)
	local r = combat(o)
	assert(r.standing and not r.move, name .. " moves: " .. r.text)
	assert(o.ready == false and not r.attack or o.ready ~= false and r.attack, name .. ": " .. r.text)
	assert(r.env.shared.kiting_until <= 20, name .. " extends the kite window")
end
local function leaves(name, o)
	local r = combat(o)
	assert(not r.standing and r.move, "control " .. name .. " does not move: " .. r.text)
end

check("Muerta keeps shooting inside a melee pack while Pierce the Veil lasts", function()
	stands("seven melee", {veil = 4})
	stands("seven melee at 45% hp", {veil = 4, hp = 0.45})
	stands("boxed pack", {veil = 4, n = 14, press = 4})
	stands("forty-five melee", {veil = 4, n = 45, hp = 0.9})
	stands("reload", {veil = 4, ready = false})
	stands("fresh hits before the ultimate", {veil = 4, hp = 0.45, hit_at = 19.5})
end)

check("control: every other pack situation still makes Muerta leave", function()
	leaves("no ultimate", {})
	leaves("ultimate ending", {veil = 0.3})
	leaves("low hp", {veil = 4, hp = 0.3})
	leaves("ground danger", {veil = 4, danger = 0.5})
	leaves("caster on her", {veil = 4, caster = true})
	leaves("pending dodge", {veil = 4, dodge = true})
	assert(not combat({veil = 4, wants = "DefeatBoss"}).standing, "stands during a boss objective")
	leaves("another ranged hero", {veil = 4, hero = "sniper"})
	local r = combat({veil = 4, hp = 0.6, pressure = {room = "combat_7_broodmother", start = 19.8, until_t = 20.5}})
	assert(r.move, "burst damage does not move her: " .. r.text)
	local axe = {hero = "axe", ranged = false, n = 5, mods = {modifier_axe_berserkers_call_armor = true}}
	assert(combat(axe).standing, "Axe lost the pack stand")
	assert(combat({hero = "legion_commander", ranged = false, n = 5, mods = {modifier_legion_commander_press_the_attack = true}}).standing, "Legion Commander lost the pack stand")
	axe.ranged = true
	assert(not combat(axe).standing, "ranged hero uses the melee stand")
end)

check("Aggressive style lowers the crowd allowance below 45% hp", function()
	local function allow(o)
		o.n, o.threat = o.n or 1, o.threat or 0.1
		local r = combat(o)
		return tonumber(r.env.run.dbg:match("allow ([%d%.]+)")) / r.env.PILOT.limit("H", o.hp), r
	end
	local function near(a, b, name) assert(math.abs(a - b) < 0.03, string.format("%s allowance %.3f, expected %.3f", name, a, b)) end
	near(allow({hero = "sniper", hp = 0.30}), 0.72, "ranged low hp")
	near(allow({hero = "axe", ranged = false, hp = 0.38}), 0.72, "melee below 40%")
	near(allow({hero = "sniper", hp = 0.30, wants = "DefeatBoss"}), 0.72, "boss fight low hp")
	near(allow({hero = "axe", ranged = false, hp = 0.42}), 0.92 * 1.24, "control: melee at 42%")
	near(allow({hero = "sniper", hp = 0.30, careful = true}), 0.78 * 0.98, "control: Careful")
	near(allow({hero = "sniper", hp = 0.60}), 1.04 * 1.24, "control: 60% hp")
end)

check("Aggressive ranged hero backs off between the new and the old allowance", function()
	local low = combat({hero = "sniper", hp = 0.30, n = 3, threat = 3.2 / 3})
	assert(low.move and not low.attack, "low hp shoots: " .. low.text)
	local high = combat({hero = "sniper", hp = 0.60, n = 3, threat = 3.2 / 3})
	assert(high.attack and not high.move, "control: 60% hp leaves: " .. high.text)
end)

local function dead_shot(count, lane)
	local hero, hb, fight = {}, {}, {}
	local shot = {damage = 1, speed = 2000, ricochet_radius_start = 115, ricochet_distance_multiplier = 1.5}
	local units = {}
	local function add(x, y) units[#units + 1] = {npc = {id = #units + 1}, x = x, y = y, hp = 500, hull = 24, hits_to_kill = 1} end
	add(600, 0)
	for i = 2, count do
		local a = 0.9 + (i - 2) * 4.4 / math.max(1, count - 2)
		add(700 * math.cos(a), 700 * math.sin(a))
	end
	for i = 1, lane do add(700 + i * 40, (700 + i * 40 - 600) * 0.5) end
	if lane > 0 then units[2].x, units[2].y = 900, 150 end
	local sent
	fight.elite, fight.cast_delay, fight.i3_ctx, fight.i3_unit_intent = no, function() return 0.15 end, function() end, function() end
	fight.volley_target, fight.live_target, fight.cast_route_ok, fight.boss_target = yes, yes, yes, no
	hb.find_ab = function(_, names) if names[1]:find("dead_shot", 1, true) then return shot end end
	hb.ready_ok, hb.has_mod, hb.rlc, hb.magic_finish = yes, no, no, no
	hb.ab_beh, hb.ab_range = function() return 3 end, function(_, _, d) return d end
	hb.cast_vec_tgt = function(_, npc, x, y) sent = {npc = npc, x = x, y = y} return true, 0.2, false end
	local env = setmetatable({hb = hb, fight = fight, dist = gap, origin = function() return 0, 0 end, B_VECTOR = 1, B_UNIT = 2, B_POINT = 4,
		has = function(bits, flag) return bits & flag ~= 0 end, special = function(ab, keys) return ab[keys[1]] or 0 end,
		GameRules = {GetGameTime = function() return 10 end}, Entities = {Contains = yes}, Entity = {IsAlive = yes, GetAbsOrigin = function() return vec(0, 0) end},
		NPC = {IsAttacking = no}, fighting_range = function() return 600 end}, {__index = _G})
	assert(load(cut("function hb.mu_rico(", "function hb.hoodwink("), "muerta", "t", env))()
	local ctx = {units = units, hp = 0.9, hero = hero, tag = "x"}
	assert(hb.muerta(hero, ctx), "Dead Shot not cast")
	return sent, tonumber((ctx.aim_log or ""):match("ricochet=(%d+)")), units
end

check("Dead Shot counts the whole pack when it picks the ricochet", function()
	local sent, hits, units = dead_shot(14, 20)
	assert(sent.npc == units[1].npc, "wrong first target " .. sent.npc.id)
	local dx, dy = sent.x - 600, sent.y
	assert(math.abs(dy / dx - 0.5) < 0.05 and dx > 0, "ricochet misses the lane")
	assert(hits and hits >= 20, "hits counted " .. tostring(hits))
end)

check("control: a small pack keeps the same Dead Shot", function()
	local sent, hits = dead_shot(8, 0)
	assert(sent.npc.id == 1 and hits == 1 and gap(sent.x, sent.y, 168, 1436) < 2, "small pack " .. sent.npc.id .. " " .. tostring(hits) .. " " .. sent.x .. " " .. sent.y)
end)

check("the cast record carries the aim note", function()
	local body = cut('\t\tlog("brain", hkl,', '\t\tlocal cnm = fight.last_cast_nm')
	local function record(note)
		local out
		assert(load(body, "log", "t", {log = function(...) out = {...} end, hkl = "muerta", fight = {last_cast_nm = "shot"}, units = {}, opts = {}, ctx = {aim_log = note}}))()
		return table.concat(out, " ")
	end
	assert(record(" ricochet=21"):find("ricochet=21", 1, true), "aim note missing")
	assert(record(nil):find("shot", 1, true), "control: record without a note fails")
end)

local HAZARDS = "local __loaders, __loaded = {}, {}\nlocal function __require(name)\n local m = __loaded[name]\n if m == nil then m = assert(__loaders[name], name)() __loaded[name] = m end\n return m\nend\n"
	.. cut('__loaders["assets.dc_shared"]', '__loaders["assets.dc_net"]')
	.. cut('__loaders["assets.dc_escape"]', "local __modules = {}")
	.. '\n__loaders["assets.dc_fight"] = function() return setmetatable({}, {__index = function() return function() end end}) end\nreturn __require'
local function calling(o)
	local clock, ents = 100, {}
	local function unit(u) u.__ent = true ents[#ents + 1] = u return u end
	local hero = unit({name = "npc_dota_hero_axe", idx = 1, x = 0, y = 0, team = 2, hero = true})
	local mate = o.mate and unit({name = "npc_dota_hero_muerta", idx = 9, x = 300, y = 0, team = 2, hero = true})
	local env = {Vector = vec, Color = function(...) return {...} end, Log = {Write = function() end}}
	local function api(k, t) env[k] = setmetatable(t, getmetatable(stub())) end
	api("GameRules", {GetGameTime = function() return clock end})
	api("Engine", {GetLevelNameShort = function() return "dc_room" end, IsInGame = yes})
	api("Entity", {IsEntity = function(e) return type(e) == "table" and e.__ent == true end, IsAbility = no, GetIndex = function(e) return e.idx end,
		GetAbsOrigin = function(e) return vec(e.x, e.y) end, IsAlive = yes, GetTeamNum = function(e) return e.team end,
		IsSameTeam = function(a, b) return a.team == b.team end, GetHealth = function() return 1000 end, GetMaxHealth = function() return 1000 end,
		IsHero = function(e) return e.hero == true end, IsNPC = yes, IsDormant = no,
		GetRotation = function() return {GetForward = function() return vec(1, 0) end} end})
	api("NPC", {GetUnitName = function(e) return e.name end, HasModifier = no, GetModifiers = function() return {} end, GetHullRadius = function() return 24 end,
		GetMoveSpeed = function() return 320 end, GetAttackRange = function() return 150 end, GetAttackRangeBonus = function() return 0 end,
		IsRanged = no, HasState = no, IsChannellingAbility = no, IsStunned = no, IsRooted = no})
	api("Entities", {Contains = yes})
	env.Heroes = {GetLocal = function() return hero end, GetAll = function() return {hero, mate} end}
	env.NPCs = {GetAll = function() return ents end, InRadius = function() return ents end}
	env.Enum = setmetatable({}, {__index = function(t, k) local s = setmetatable({}, {__index = function(_, n) return #n end}) rawset(t, k, s) return s end})
	for _, k in ipairs({"Ability", "Players", "Menu", "Render", "Modifier", "Particle", "Abilities", "Trees", "GridNav", "World"}) do env[k] = stub() end
	env.Config = {ReadString = function(_, _, d) return d end, ReadInt = function(_, _, d) return d end, WriteString = function() end, WriteInt = function() end}
	setmetatable(env, {__index = _G})
	local req = assert(load(HAZARDS, "hazards", "t", env))()
	local H, shared = req("assets.dc_hazard"), req("assets.dc_shared")
	H.tick(hero)
	clock = clock + 4
	H.tick(hero)
	shared.boss_active_name, shared.boss_active_at, shared.run_stage = o.boss, os.clock(), o.stage
	local owner = o.owner and unit({name = o.owner, idx = 20, x = 50, y = 0, team = 3, hero = o.owner:find("hero", 1, true) ~= nil}) or nil
	H.on_particle_create({index = 5, fullName = "particles/units/heroes/hero_muerta/" .. (o.effect or "muerta_calling_aoe") .. ".vpcf", entity = owner})
	H.on_particle_update({index = 5, controlPoint = 0, position = vec(50, 0)})
	clock = clock + 0.05
	H.tick(hero)
	local n = 0
	for _, h in ipairs(H.active_list()) do if tostring(h.label):find("calling", 1, true) then n = n + 1 end end
	return n
end

check("an allied Muerta's own Calling is not dodged in boss rooms", function()
	assert(calling({mate = true, boss = "npc_dota_sven_automaton", stage = "combat_9_sven_automaton"}) == 0, "Sven room")
	assert(calling({mate = true, boss = "npc_dota_boss_cogliacci", stage = "combat_15_cogliacci"}) == 0, "Cogliacci room")
end)

check("control: a hostile Calling is still dodged", function()
	assert(calling({mate = true, stage = "combat_7_broodmother"}) == 0, "wave room")
	assert(calling({mate = true, boss = "npc_dota_morphling_automaton", stage = "combat_9_morphling_automaton"}) == 1, "Morphling room")
	assert(calling({boss = "npc_dota_morphling_automaton", stage = "combat_9_morphling_automaton"}) == 1, "Morphling room without Muerta")
	assert(calling({mate = true, stage = "bonus_player_battle", effect = "muerta_calling", owner = "npc_dota_hero_muerta"}) == 1, "enemy hero")
	assert(calling({mate = true, stage = "combat_7_broodmother", owner = "npc_dota_thinker"}) == 1, "enemy thinker")
end)

if #failed > 0 then error(#failed .. " failed:\n" .. table.concat(failed, "\n"), 0) end
print("bugs_move OK")
