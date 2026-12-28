local f = assert(io.open(assert(arg[1]), "rb"))
local src = f:read("a"):gsub("\r\n", "\n")
f:close()
local function cut(first, last)
	local i = assert(src:find(first, 1, true), first)
	return src:sub(i, assert(src:find(last, i + #first, true), last) - 1)
end
local function compile(text, env)
	return assert(load(text, "memory_moves", "t", setmetatable(env, {__index = _G})))
end
local failed = {}
local function check(name, fn)
	local ok, err = pcall(fn)
	if not ok then failed[#failed + 1] = name .. ": " .. tostring(err) end
end
local function eq(got, want, what)
	if got ~= want then error((what or "value") .. ": got " .. tostring(got) .. ", want " .. tostring(want), 2) end
end
local function yes() return true end
local function no() return false end
local function zero() return 0 end
local function noop() end
local function toggle(v) return {Get = function() return v end} end
local function d2(ax, ay, bx, by) return math.sqrt((ax - bx) ^ 2 + (ay - by) ^ 2) end
local V = {}
V.__index = V
V.__sub = function(a, b) return setmetatable({x = a.x - b.x, y = a.y - b.y, z = 0}, V) end
function V:Length2D() return math.sqrt(self.x * self.x + self.y * self.y) end
local function vec(x, y) return setmetatable({x = x, y = y, z = 0}, V) end

local head = '__modules[#__modules + 1] = {"run_memory", '
local text = cut(head, "\nend)()}")
local function memory(level, on, run)
	local shared = {run = run or {}}
	shared.run.on = true
	local m = compile("return " .. text:sub(#head + 1) .. "\nend)()", {
		Config = {ReadString = function(_, name) return name == "imported" and "1" or "" end, WriteString = noop},
		__require = function(name) return name == "assets.dc_shared" and shared or {} end})()
	m.enabled = function() return on end
	m.start_run("npc_dota_hero_axe", 5, {crowd = level, exit = level, boss = level})
	return shared
end
local function plain() return {} end
local OFF = {{"no memory", plain}, {"switch off", function(run) return memory(3, false, run) end}, {"level 0", function(run) return memory(0, true, run) end}}
local function at(level) return function(run) return memory(level, true, run) end end

local ALLOW = cut("\tlocal allow_mul = easy_pack", "\tlocal blocked, ring_walls = 0, 0") .. "\nreturn allowance, run.care"
local function allowance(make, o, hp)
	local run = {pack_stand = o.stand and 100 or nil, guard_zone = o.guard, minigame = o.minigame, survive_boss = o.survive}
	return compile(ALLOW, {hp = hp, t = 100, limit = 6.3, bold = o.careful and 0.98 or 1.24, careful = o.careful, boss_fight_mode = o.boss,
		ranged = o.ranged, easy_pack = o.easy, has_sustain = o.sustain, goal = o.goal, exit_rush = o.rush, door_left = o.door, is_rooted = o.rooted,
		evade = o.evade, run = run, fight = {brawl = o.brawl}, hero = "h", wants = function(k) return k == "StandOnPressurePlate" and o.plate end,
		NPC = {IsStunned = function() return o.stunned == true end}, shared = make(run)})()
end
local function today(o, hp)
	local careful = o.careful
	local mul = o.easy and (careful and 1.25 or 1.55) or (o.boss and hp >= 0.45 and (careful and 2.0 or 3.0))
		or (hp >= (careful and 0.82 or 0.78) and (careful and 1.15 or 1.30)) or (hp >= 0.45 and (careful and 0.92 or 1.04))
		or (careful and 0.78 or (o.ranged or hp < 0.40) and 0.58 or 0.92)
	if o.sustain and hp >= 0.42 then mul = mul + 0.22 end
	return o.evade and 0 or 6.3 * mul * (careful and 0.98 or 1.24)
end
local STYLES = {{}, {careful = true}, {boss = true}, {boss = true, careful = true}, {ranged = true}, {easy = true}, {sustain = true}, {goal = 1}, {rush = true}, {evade = true}}

check("without a lesson the pack allowance is exactly as before", function()
	for _, off in ipairs(OFF) do
		for i, o in ipairs(STYLES) do
			for hp = 0, 100 do eq(allowance(off[2], o, hp / 100), today(o, hp / 100), off[1] .. " style " .. i .. " hp " .. hp) end
		end
	end
end)

check("a crowd lesson lowers the pack allowance by six percent per level", function()
	local retreat = "return " .. assert(cut("pack > math.max(4, allowance * 2)", " and #angles"))
	local function leaves(pack, allow) return compile(retreat, {pack = pack, allowance = allow})() end
	for level = 1, 3 do
		for _, o in ipairs({{}, {careful = true}, {ranged = true}, {easy = true}}) do
			local got, care = allowance(at(level), o, 0.6)
			assert(math.abs(got / today(o, 0.6) - (1 - 0.06 * level)) < 1e-9, "level " .. level) eq(care, level)
		end
	end
	eq(leaves(15, today({}, 0.6)), false, "today the pack of 15 is taken")
	eq(leaves(15, (allowance(at(3), {}, 0.6))), true, "level 3 leaves the pack of 15")
	eq(leaves(9, (allowance(at(3), {}, 0.6))), false, "level 3 still fights smaller packs")
end)

check("a crowd lesson never acts where the hero must stay", function()
	for _, k in ipairs({"goal", "rush", "door", "guard", "minigame", "survive", "brawl", "rooted", "stand", "stunned", "plate"}) do
		local o = {[k] = true}
		local got, care = allowance(at(3), o, 0.6)
		eq(got, today(o, 0.6), k) eq(care, 0, k)
	end
end)

check("a boss lesson moves only the health gate of the boss boldness", function()
	local o = {boss = true}
	for level = 1, 3 do
		local gate = 45 + 3 * level
		for hp = 0, 100 do
			if hp ~= gate then
				local want = (hp < 45 or hp > gate) and today(o, hp / 100) or today({}, hp / 100)
				eq(allowance(at(level), o, hp / 100), want, "level " .. level .. " hp " .. hp)
			end
		end
	end
end)

check("a boss lesson keeps attacking a boss at healthy hp", function()
	local PUMP = cut("\tlocal pump = (fight.brawl and hp >= 0.55)", "\tlocal pump_target = target") .. "\nreturn pump"
	local function pump(make, hp, o)
		o = o or {}
		local run = {burst_t = o.burst and 99, burst_v = o.burst}
		return compile(PUMP, {fight = {brawl = o.brawl == true}, hp = hp, boss_fight_mode = not o.brawl, run = run, t = 100, hero = "h",
			Entity = {GetHealth = function() return 1000 end}, shared = make(run)})()
	end
	for _, off in ipairs(OFF) do
		for hp = 0, 100 do eq(pump(off[2], hp / 100), hp >= 45, off[1] .. " hp " .. hp) end
		eq(pump(off[2], 0.9, {burst = 700}), false, off[1] .. " burst") eq(pump(off[2], 0.6, {brawl = true}), true, off[1] .. " brawl")
	end
	for level = 1, 3 do
		eq(pump(at(level), 0.44 + 0.03 * level), false, "below, level " .. level) eq(pump(at(level), 0.46 + 0.03 * level), true, "above, level " .. level)
		eq(pump(at(level), 0.55), true, "healthy") eq(pump(at(level), 0.56, {brawl = true}), true, "brawl gate unchanged")
	end
end)

check("a crowd lesson starts the low health escape earlier", function()
	local STAGE = cut("\tif not (exit_rush or is_rooted or NPC.HasState(hero, Enum.ModifierState.MODIFIER_STATE_TETHERED) or NPC.HasModifier(hero, \"modifier_tidehunter_dead_in_the_water\")\n\t\tor shield or (target and target.prio_destroy))",
		"\tif run._is_largo and not (shield")
	local function asked(make, o, hp)
		local run = {pack_stand = o.stand and 100 or nil}
		local env = {hp = hp, t = 100, limit = 6.3, bold = 1.24, run = run, fight = {brawl = false}, hero = "h", ranged = o.stand, wants = no,
			Enum = {ModifierState = {MODIFIER_STATE_TETHERED = 1}}, NPC = {IsStunned = no, HasState = no, HasModifier = no}, shared = make(run), goal = o.goal,
			spot = {burst_pressure = no, peel = yes}}
		return compile(ALLOW:gsub("return allowance, run%.care$", "") .. STAGE .. "\nreturn false", env)()
	end
	for _, off in ipairs(OFF) do eq(asked(off[2], {}, 0.485), true, off[1]) eq(asked(off[2], {}, 0.49), false, off[1]) end
	for level = 1, 3 do
		eq(asked(at(level), {}, 0.485 + 0.02 * level), true, "level " .. level) eq(asked(at(level), {}, 0.495 + 0.02 * level), false, "level " .. level)
		eq(asked(at(level), {goal = 1}, 0.495), false, "walking to an objective") eq(asked(at(level), {stand = true}, 0.40), false, "standing ground")
	end
end)

check("the escape itself accepts the earlier threshold", function()
	local PEEL = cut("function spot.burst_pressure(t, hp)\n", "\nfunction PILOT.pressure(tm, u, d, t)")
	local pos = vec(0, 0)
	local four = {{x = 100, y = 0, hull = 24}, {x = 0, y = 120, hull = 24}, {x = -400, y = 20, hull = 24}, {x = 300, y = 200, hull = 24}}
	local seven = {{x = 100, y = 0, hull = 24}, {x = 0, y = 120, hull = 24}, {x = -120, y = 20, hull = 24}, {x = 300, y = 200, hull = 24},
		{x = -300, y = 200, hull = 24}, {x = 300, y = -200, hull = 24}, {x = -300, y = -200, hull = 24}}
	local function peel(care, hp, units, gate)
		local orders = 0
		local env = {run = {encounter = "r", hit_at = 9.9, care = care}, spot = {}, shared = {}, fight = {brawl = false, busy = no, has_relic = no},
			plates = {crowded_route = no, breakout_lane = function() return 200 end, breakout_safe = yes},
			NPC = {IsStunned = no, HasModifier = no, IsRanged = no, HasState = no, IsRunning = yes, GetHullRadius = function() return 24 end},
			Enum = {ModifierState = {}}, ORDER = {DOTA_UNIT_ORDER_MOVE_TO_POSITION = 1}, set_task = noop, stuck_cost = zero, Vector = vec,
			order = function() orders = orders + 1 return true end}
		compile(PEEL, env)()
		return env.spot.peel("h", pos, units, units, 10, hp, gate and vec(300, 0) or nil, false, gate) == true and orders == 1
	end
	for _, care in ipairs({0, false}) do
		care = care or nil
		eq(peel(care, 0.36, four), true) eq(peel(care, 0.37, four), false) eq(peel(care, 0.48, seven), true) eq(peel(care, 0.49, seven), false)
	end
	for care = 1, 3 do
		eq(peel(care, 0.355 + 0.02 * care, four), true, "four, level " .. care) eq(peel(care, 0.365 + 0.02 * care, four), false, "four, level " .. care)
		eq(peel(care, 0.475 + 0.02 * care, seven), true, "seven, level " .. care) eq(peel(care, 0.485 + 0.02 * care, seven), false, "seven, level " .. care)
	end
	local gate = {speed = 300, left = 3, threats = {}}
	eq(peel(3, 0.54, four, gate), peel(0, 0.54, four, gate), "gate escape unchanged") eq(peel(0, 0.54, four, gate), false) eq(peel(0, 0.52, four, gate), true)
end)

check("an exit lesson ends the careful fight at the open door earlier", function()
	local STAY = "return function(hero, pos, exit_goal, fleft, roshan_live, roshan, roshan_pos, roshan_dist)\nlocal t_now, boss_just_died, open = 10, false, true\n"
		.. cut("local greedy = run.greedy_until ~= 0 and", "\t\tif boss_just_died and not run.backstage_since and")
		.. cut("local g_rs = roshan_live and", "\t\tif not run.backstage_since and open then") .. "\nend"
	local function stays(make, rosh, left)
		local run = {objectives = {}, had_survive_obj = true}
		local env = {ui = {exit_farm = toggle(true), fight = toggle(true), fight_style = toggle(0)}, run = run, shared = make(run),
			fight = {enemies = function() return {{npc = "creep", x = 100, y = 0, hp = 300}} end, dist = d2}, Vector = vec, ORDER = {}, DC_COMBAT = {},
			spot = {filter_reachable = function(_, u) return u end}, NPC = {GetMoveSpeed = function() return 300 end, IsRanged = no}, hp_frac = function() return 0.9 end,
			plates = {travel_time = function(_, p, q, plain) return (plain and 1 or 1.35) * (p - q):Length2D() / 300 end}, ally_anchor = noop,
			wants = no, stalled = no, size_up = noop, crowd_weight = zero, engage_limit = function() return 5 end, combat_step = yes, walk_to = noop, order = noop, log = noop, set_task = noop}
		return compile(STAY, env)()("h", vec(0, 0), vec(400, 0), left, true, "rosh", vec(-rosh, 0), rosh) == true
	end
	for _, off in ipairs(OFF) do
		eq(stays(off[2], 9000, 9.9), true, off[1]) eq(stays(off[2], 9000, 9.7), false, off[1]) eq(stays(off[2], 2220), true, off[1]) eq(stays(off[2], 2190), false, off[1])
	end
	for level = 1, 3 do
		eq(stays(at(level), 9000, 9.7 + 1.25 * level), false, "timer, level " .. level) eq(stays(at(level), 9000, 9.9 + 1.25 * level), true, "timer, level " .. level)
		eq(stays(at(level), 2200 + 562 * level), false, "Roshan, level " .. level) eq(stays(at(level), 2220 + 563 * level), true, "Roshan, level " .. level)
	end
end)

local WINDOW = cut("function plates.exit_calm(", "function plates.exit_pressure(")
local ROOM = cut("\tlocal hold, hold_exit, hold_left, hunt_reach,", "\tif not unsafe_loot and not hold and not exit_priority")
	.. cut("\tif exit_priority and not spot.active and (hold or run.survive_boss) then", "\tif run.survive_boss and hold and not open then") .. "\nreturn 'fight on'"
local function room(make, left, o)
	o = o or {}
	local got = {walks = 0, holds = 0, optional = 0}
	local door = vec(o.dist or 1000, 0)
	local run = {encounter = "combat_2", guard_zone = o.guard, interaction = o.interaction, dialog = o.dialog, minigame = o.minigame, task = "fight", exit_hurt = o.hp == nil}
	local env = {run = run, shared = make(run), open = false, want_exit = false, roshan_live = false, hero = "h", pos = vec(0, 0),
		ui = {objectives = toggle(true), fight = toggle(true), fight_style = toggle(0), optional = toggle(true)},
		wants = function(k) return k == "Survive" or (k == "StandOnPressurePlate" and o.plate == true) end,
		phase_left = function() return left end, exit_spot = function() return door end, hold_spot = function() return door end, now = function() return 100 end,
		carrying_crystal = function() return o.crystal == true end, path_length = function(a, b) return (a - b):Length2D() end,
		Heroes = {InRadius = function() return {} end}, Entity = {GetTeamNum = zero}, Enum = {TeamType = {}}, ORDER = {DOTA_UNIT_ORDER_HOLD_POSITION = 10},
		NPC = {GetMoveSpeed = function() return 300 end, IsRunning = yes}, hp_frac = function() return o.hp or 0.55 end, size_up = noop, crowd_weight = zero,
		engage_limit = function() return 6 end, waypoint = function(_, b) return b end, stalled = function() return false, nil, 0 end, sustain = no, optional_safe = yes,
		optional_step = function() got.optional = got.optional + 1 return o.busy == true end,
		fight = {combat_health = function(_, hp) return hp end, enemies = function() return {} end, dist = function(a, b, c, d) return math.sqrt((a - c) ^ 2 + (b - d) ^ 2) end}, fight_step = no, spot = {escort_active = function() return o.escort end},
		plates = {exit_bend = noop, grapple_exit = no, exit_late = no, evade_at_gate = no, defend_exit = no},
		walk_to = function() got.walks = got.walks + 1 end, order = function(kind) assert(kind == 10) got.holds = got.holds + 1 end,
		set_task = function(name) run.task = name end, unsafe_loot = o.unsafe,
		nearest_pickup = function(_, radius, q)
			eq(radius, 460) eq(q.safe_only, true) eq(q.exit_pos, door) assert(q.exit_left <= 14)
			return o.coin and "coin" or nil, {}
		end}
	env.plates.mana_frac = function() return 1 end
	env.plates.approach_pickup = function(_, drop) assert(drop == "coin") got.coins = (got.coins or 0) + 1 return o.coin ~= "blocked" end
	compile("local plates = plates\n" .. WINDOW, env)()
	local step = compile("return function()\n" .. ROOM .. "\nend", env)()
	for _ = 1, o.ticks or 1 do step() end
	return got, run
end
local LEAVE = 1.45 * 1000 / 300 + 5

check("an exit lesson starts the walk to the door earlier", function()
	for _, off in ipairs(OFF) do
		eq(room(off[2], LEAVE - 0.1).walks, 1, off[1]) eq(room(off[2], LEAVE + 0.1).walks, 0, off[1])
	end
	for level = 1, 3 do
		eq(room(at(level), LEAVE + 1.25 * level - 0.1).walks, 1, "level " .. level) eq(room(at(level), LEAVE + 1.25 * level + 0.1).walks, 0, "level " .. level)
	end
end)

check("a healthy hero near the door is not sent to it by the clock", function()
	for level = 0, 3 do
		for _, left in ipairs({30, 12, 8, 4}) do
			eq(room(level == 0 and plain or at(level), left, {hp = 0.9, dist = 450}).walks, 0, "level " .. level .. " left " .. left)
		end
	end
	eq(room(plain, 40, {hp = 0.9, dist = 5000}).walks, 0, "far away with a lot of time")
	eq(room(plain, 17, {hp = 0.9, dist = 5000}).walks, 0, "far away with time to walk")
	for _, left in ipairs({15, 12, 5, 1}) do
		eq(room(plain, left, {hp = 0.9, dist = 5000}).walks, 1, "too far to stay, left " .. left)
	end
	for _, k in ipairs({"minigame", "plate", "crystal", "escort"}) do
		eq(room(plain, LEAVE - 0.1, {hp = 0.9, [k] = true}).walks, room(plain, LEAVE - 0.1, {[k] = true}).walks, k .. " as today")
	end
end)

check("an exit lesson waits for required work, escorts and rewards", function()
	for _, k in ipairs({"guard", "interaction", "dialog", "minigame", "plate", "crystal", "escort"}) do
		local o = {[k] = true}
		eq(room(at(3), LEAVE + 0.1, o).walks, 0, k) eq(room(at(3), LEAVE - 0.1, o).walks, room(plain, LEAVE - 0.1, o).walks, k .. " as today")
	end
	for level = 0, 3 do
		eq(room(at(level), LEAVE + 8.1, {busy = true}).optional, 1, "optional work kept, level " .. level)
		eq(room(at(level), LEAVE + 7.9, {busy = true}).optional, 0, "optional cut-off unchanged, level " .. level)
	end
end)

check("an exit lesson does not wander at the closed door", function()
	local got, run = room(at(3), 8, {dist = 100, ticks = 20})
	eq(got.walks, 0) eq(got.holds, 1, "one hold order") eq(run.task, "hold")
	eq(room(plain, 8, {dist = 100, ticks = 20}).holds, 0, "today the hero still fights here")
end)

check("an exit lesson still picks up what lies next to the door", function()
	local base = 1.45 * 100 / 300 + 5
	for level = 1, 3 do
		local got = room(at(level), base + 1.25 * level - 0.1, {dist = 100, coin = true})
		eq(got.coins, 1, "level " .. level) eq(got.holds, 0, "level " .. level)
		eq(room(at(level), base - 0.1, {dist = 100, coin = true}).coins, nil, "as today in the last seconds, level " .. level)
	end
	eq(room(plain, base - 0.1, {dist = 100, coin = true}).coins, nil, "today")
	local got = room(at(3), base + 1, {dist = 100, coin = "blocked"})
	eq(got.coins, 1) eq(got.holds, 1, "waits when the pickup is not reachable")
	eq(room(at(3), base + 1, {dist = 100, coin = true, unsafe = true}).coins, nil, "enemies near the loot")
end)

check("after an emergency stop no helper takes over", function()
	local function helper(halted)
		local held = 0
		local env = {sniper = {}, shared = {halted = halted}, charging = true, os = {clock = zero}, Heroes = {GetLocal = function() return "h" end},
			hold_charge = function() held = held + 1 return true end}
		compile(cut("function sniper.OnUpdate()\n", "\tif t < next_check then return end\n\tnext_check = t + 0.1\n\tif shared.sp_on") .. "end", env)()
		env.sniper.OnUpdate()
		return held, env.charging
	end
	eq(helper(nil), 1) eq(helper(true), 0) eq(select(2, helper(true)), false)
	local BODY = cut("local function selfplay_on_update_body()\n", "\tif not run.armed then run.on, run.armed = true, true end") .. "end\nreturn selfplay_on_update_body"
	local function body(halted, enabled)
		local calls = {}
		local function note(name) return function() calls[name] = (calls[name] or 0) + 1 end end
		local shared = {halted = halted}
		compile(BODY, {fight = {largo_results = noop}, ui = {enable = toggle(enabled), manual_dodge = toggle(true)}, shared = shared, run = {}, set_task = noop,
			ext = {custom = yes, release_manual = note("release"), release_dodge = noop, chg_dodger = note("dodger"), manual_dodge = note("manual")},
			plates = {interact = {cancel = noop}}})()()
		return calls, shared
	end
	local calls = body(nil, false)
	eq(calls.manual, 1, "today manual dodge works with autoplay off") eq(calls.release, nil)
	calls = body(true, false)
	eq(calls.manual, nil, "manual dodge after a stop") eq(calls.release, 1) eq(calls.dodger, 1)
	eq(select(2, body(true, true)).halted, nil, "enabling autoplay ends the stop")
	local LINE = cut("\tlocal manual = not bot.enable:Get()", "\n\tif not (on or manual) then") .. "\nreturn manual"
	local bot = {enable = toggle(false), manual_dodge = toggle(true)}
	eq(compile(LINE, {bot = bot, shared = {}, combo = {enable = toggle(true)}})(), true)
	eq(compile(LINE, {bot = bot, shared = {halted = true}, combo = {enable = toggle(true)}})(), false)
end)

assert(#failed == 0, "\n" .. table.concat(failed, "\n"))
print("run memory: pack, boss, escape, exit and stop decisions OK")
