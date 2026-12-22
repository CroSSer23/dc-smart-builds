local f = assert(io.open(assert(arg[1]), "rb"))
local src = f:read("a"):gsub("\r\n", "\n")
f:close()
local function span(first, last)
	local i = assert(src:find(first, 1, true), first)
	local j = assert(src:find(last, i + #first, true), last)
	return i, j
end
local function cut(first, last)
	local i, j = span(first, last)
	return src:sub(i, j - 1)
end
local function fragment(first, last, env, tail, head)
	return assert(load((head or "") .. cut(first, last) .. (tail or ""), "r85a", "t", setmetatable(env, {__index = _G})))()
end
local failed = {}
local function check(name, fn)
	local ok, err = pcall(fn)
	if not ok then failed[#failed + 1] = name .. ": " .. tostring(err) end
end
local function yes() return true end
local function no() return false end
local function zero() return 0 end
local function d2(ax, ay, bx, by) return math.sqrt((ax - bx) ^ 2 + (ay - by) ^ 2) end
local V = {}
V.__index = V
V.__sub = function(a, b) return setmetatable({x = a.x - b.x, y = a.y - b.y, z = 0}, V) end
function V:Length2D() return math.sqrt(self.x * self.x + self.y * self.y) end
local function vec(x, y, z) return setmetatable({x = x, y = y, z = z or 0}, V) end

local KK_FROM, KK_TO = "function hb.kk_charges(ab)", "hb.DISPATCH.axe"

local function kunkka_env(o)
	local clock = {t = 10}
	local cd, casts, orders = {}, {}, {}
	local names = {ghostship = "ship", torrent_storm = false, tidal_wave = false, torrent = "tor", tidebringer = "tide"}
	local env = {
		TAG = "dc_selfplay", run = {cleave = true}, shared = {}, spell_user_enabled = yes,
		ORDER = {DOTA_UNIT_ORDER_ATTACK_TARGET = 4}, Vector = vec, ext = {},
		GameRules = {GetGameTime = function() return clock.t end},
		Enum = {ModifierState = {MODIFIER_STATE_ROOTED = 1, MODIFIER_STATE_SILENCED = 2, MODIFIER_STATE_HEXED = 3, MODIFIER_STATE_DISARMED = 4}},
		NPC = {IsStunned = no, HasState = no, IsChannellingAbility = no, IsAttacking = no, IsRunning = no, HasModifier = no,
			GetMoveSpeed = function() return 300 end, GetAttackRange = function() return 150 end, GetAttackRangeBonus = zero, GetMana = function() return 999 end,
			GetUnitName = function(u) return u end, IsBoss = no},
		Entity = {IsAlive = yes, IsDormant = no, GetTeamNum = function(u) return u == "hero" and 2 or 3 end, GetAbsOrigin = function() return vec(0, 0) end},
		Ability = {GetCooldown = function(ab) return cd[ab] or 0 end, GetCastPoint = function(ab) return ab == "ship" and 0.3 or 0.4 end,
			GetManaCost = function() return 50 end, GetLevel = function() return 2 end, IsCastable = yes,
			GetCurrentCharges = function() return o.charges or 1 end},
		precious_ok = yes,
		origin = function() return 0, 0 end,
		order = function(kind, npc) orders[#orders + 1] = {kind, npc} return true, nil, false end,
		attack_point = function() return 0.3 end, face_time = function() return 0.1 end, attack_interval = function() return 1.2 end,
		set_task = function() end, clear_line = yes,
		hb = {
			find_ab = function(_, list)
				for key, ab in pairs(names) do
					if list[1]:find(key, 1, true) and not (key == "torrent" and list[1]:find("storm", 1, true)) then return ab or nil end
				end
			end,
			ready_ok = function(_, ab) return (cd[ab] or 0) == 0 end, valid_ab = yes,
			kv = function(_, _, base) return base end, radius = function(_, base) return base end,
			ab_range = function(_, _, base) return base end,
			cast_pos = function(ab, x, y) casts[#casts + 1] = {ab, x, y, clock.t} cd[ab] = 8 return true, 0.3, false end,
			cast_tgt = function(ab, target) casts[#casts + 1] = {ab, target, clock.t} return true end,
		},
		fight = {i3_unit_intent = function() end, boss_target = yes, elite = no, volley_target = yes, largo_active = no,
			order_mana = function() return 999 end, can_strike = yes, busy = no,
			spear_order = function() end, dist = d2,
			best_circle = function(_, _, list)
				local sx, sy = 0, 0
				for _, v in ipairs(list) do sx, sy = sx + v.x, sy + v.y end
				if #list == 0 then return nil end
				return sx / #list, sy / #list, #list, #list
			end},
		spot = {is_stage_boss = no},
	}
	env.ext.swing_note = function() end
	fragment(KK_FROM, KK_TO, env)
	fragment("function ext.swing_order(hero, npc, t, point, units)", "function ext.swing_note(hero, npc, t)", env)
	fragment("function spot.boss_swing(hero, u, t, point)", "function spot.boss_ranged_gap(", env)
	return env, clock, casts, orders, cd
end

local function pack()
	return {
		{npc = "m1", x = 120, y = 0, hp = 500, weight = 1},
		{npc = "m2", x = 140, y = 30, hp = 500, weight = 1},
		{npc = "m3", x = 160, y = -30, hp = 500, weight = 1},
	}
end

check("U7: Kunkka holds every attack between Ghostship and the follow-up Torrent", function()
	local env, clock, casts, orders = kunkka_env({})
	local units = pack()
	local ctx = {tag = "dc_selfplay", units = units, mana = 1}
	local fired = env.hb.kunkka("hero", ctx, yes)
	assert(fired == true and casts[1] and casts[1][1] == "ship", "Ghostship not cast by hb.kunkka")
	local p = env.hb.ship
	assert(p and p.due > clock.t and p.deadline > p.due, "ship combo not armed")
	clock.t = (10 + p.due) / 2
	assert(env.hb.kunkka("hero", {tag = "dc_selfplay", units = units, mana = 1}, yes) == false and #casts == 1, "hb.kunkka cast before p.due")
	assert(env.fight.kk_ship_pending("hero", "dc_selfplay") == true, "ship not pending inside the window")
	local sent = env.ext.swing_order("hero", "m1", clock.t, 0.3, units)
	assert(not sent and #orders == 0 and #casts == 1, "normal attack issued while waiting for Torrent after Ghostship")
	assert(env.spot.boss_swing("hero", {npc = "m1"}, clock.t, 0.3) == false and #orders == 0, "boss swing attacked while waiting for Torrent")
	env.shared.dodge_resume_at = clock.t
	assert(env.spot.wave_recover("hero", units, vec(0, 0), units[1], clock.t, 0.9, 0, true, false, true) == false and #orders == 0,
		"resume swing attacked while waiting for Torrent")
	clock.t = p.due + 0.01
	local q = env.hb.kunkka("hero", {tag = "dc_selfplay", units = units, mana = 1}, yes)
	assert(q == true and casts[2] and casts[2][1] == "tor" and env.hb.ship == nil, "Torrent follow-up not cast at p.due")
	assert(env.ext.swing_order("hero", "m1", clock.t, 0.3, nil) == true and #orders == 1 and orders[1][2] == "m1",
		"control: attack after the Torrent follow-up refused")
	env, clock, casts, orders = kunkka_env({})
	env.run.cleave = false
	assert(env.ext.swing_order("hero", "m1", clock.t, 0.3, pack()) == true and #orders == 1, "control: swing without a ship refused")
	env.hb.ship = {hero = "hero", tag = "dc_selfplay", start = 9, due = 9.5, deadline = 9.9}
	assert(env.ext.swing_order("hero", "m1", clock.t, 0.3, pack()) == true and #orders == 2, "negative: expired ship still blocks swings")
	env.hb.ship = {hero = "hero", tag = "dc_combo", start = 9, due = 10.5, deadline = 11}
	assert(env.ext.swing_order("hero", "m1", clock.t, 0.3, pack()) == true and #orders == 3, "negative: another tag's ship blocks selfplay swings")
	assert(env.spot.boss_swing("hero", {npc = "boss"}, clock.t, 0.3) == true and orders[4][2] == "boss", "control: boss swing refused")
end)

local function tir_env(o)
	local env = {
		run = {cleave = o.cleave ~= false, jl = function() end, guard_zone = o.guard_zone}, shared = {}, wants = no, ui = {},
		Vector = vec, clear_line = yes, now = function() return 10 end, attack_point = function() return 0.3 end,
		NPC = {GetUnitName = function() return "npc_dota_hero_kunkka" end, IsRanged = no, HasState = no, IsStunned = no,
			IsChannellingAbility = no, GetAttackRange = function() return 150 end, GetAttackRangeBonus = zero, GetMana = function() return 999 end},
		Entity = {GetHealth = function() return 1000 end, GetMaxHealth = function() return 1000 end, IsDormant = no, GetTeamNum = zero},
		GameRules = {GetGameTime = function() return 10 end},
		Enum = {ModifierState = {}},
		Ability = {GetCooldown = function() return o.cd or 0 end, GetLevel = function() return 2 end, IsCastable = yes,
			GetCurrentCharges = function() return o.charges or 1 end},
		TEAM = {covered = no, target_score = zero, priority_target = function() return nil end},
		PILOT = {loaded = yes, visible = yes, team = function() return {list = {}} end,
			pressure = function() return 0, 0, 0 end, rank = function(_, u) return u.rank or 0.5 end, yielding = no},
		spot = {is_boss_unit = no},
		hb = {find_ab = function() return "tide" end, kv = function(_, _, base) return base end},
		fight = {brawl = false, dist = d2, elite = no, spear_focus = function() return nil end},
		origin = function() return 0, 0 end,
	}
	fragment("function fight.tide_cone(hero, point)", "function fight.cast_tide(hero, target, units, tag, allow, point, urgent)", env)
	fragment("function fight.cleave_score(cone, units, target, hx, hy)", "function hb.kunkka(hero, ctx, allow_fn)", env)
	env.hb.kk_charges = function() return o.charges or 1 end
	return fragment("local function target_in_range(", "\nend\n", env, "\nend\nreturn target_in_range"), env
end

local function tide_field()
	local side = {npc = "side", x = 120, y = 120, hp = 500}
	local lane = {npc = "lane", x = 170, y = 0, hp = 500}
	local back1 = {npc = "back1", x = 400, y = 20, hp = 500}
	local back2 = {npc = "back2", x = 500, y = -30, hp = 500}
	return side, lane, back1, back2
end

check("R4a: Tidebringer cone decides the swing target regardless of list order", function()
	local tir = tir_env({})
	local side, lane, back1, back2 = tide_field()
	local a = tir("hero", {side, lane, back1, back2}, 0, 0, 200, 0, true)
	local b = tir("hero", {lane, side, back1, back2}, 0, 0, 200, 0, true)
	local c = tir("hero", {back2, side, back1, lane}, 0, 0, 200, 0, true)
	assert(a == lane and b == lane and c == lane, "cleave target depends on list order: " .. tostring(a and a.npc) .. " " .. tostring(b and b.npc) .. " " .. tostring(c and c.npc))
	local env
	tir, env = tir_env({charges = 0, cd = 4})
	env.hb.tide_charged = "tide"
	assert(tir("hero", {side, lane, back1, back2}, 0, 0, 200, 0, true) == side, "control: an empty Tidebringer reordered targets")
	tir = tir_env({cleave = false})
	assert(tir("hero", {side, lane, back1, back2}, 0, 0, 200, 0, true) == side, "control: a non-cleave hero reordered targets")
	tir = tir_env({guard_zone = {center = {x = 0, y = 0}, radius = 900}})
	assert(tir("hero", {side, lane, back1, back2}, 0, 0, 200, 0, true) == side, "control: guard zone took the cleave score")
	tir = tir_env({})
	local ward = {npc = "ward", x = 100, y = -100, hp = 5, prio_destroy = 1200, rank = 4.2}
	side.rank = 4.9
	assert(tir("hero", {side, lane, ward, back1, back2}, 0, 0, 200, 0, true) == ward, "negative: a cone pick outranked a priority object")
	side.rank = nil
end)

local HW_ENTRY = "function spot.caltrops_step(hero, units, pos, t)"
local COMBAT_FROM = "\tlocal shield = not (drain or exit_rush or goal or fight.brawl or door_left or run.guard_zone or trapped or run.survive_boss\n"
local COMBAT_TO = "\tif not (exit_rush or is_rooted or NPC.HasState(hero, Enum.ModifierState.MODIFIER_STATE_TETHERED) or NPC.HasModifier(hero, \"modifier_tidehunter_dead_in_the_water\")"

local function hw_env(o)
	local calls = {moves = {}, attacks = 0, runes = 0, logs = 0}
	local env = {
		hero = "hero", run = {_is_hoodwink = true}, shared = {}, hp = o.hp or 0.6, t = o.t or 20,
		pos = vec(0, 0), hx = 0, hy = 0, range = 600, ready = true, point = 0.3, swinging = false,
		drain = nil, exit_rush = false, goal = nil, door_left = nil, trapped = false, is_rooted = false,
		evade = false, pinched = false, kiting_now = false, pending_attack = false, pull = nil, TAG = "dc_selfplay",
		Vector = vec, Enum = {ModifierState = {MODIFIER_STATE_TETHERED = 9}}, ORDER = {},
		NPC = {HasModifier = function(_, m)
				if m == "modifier_hoodwink_scurry_active" then return o.scurry ~= false end
				return false
			end, HasState = no, IsStunned = no, GetMoveSpeed = function() return 400 end},
		Entity = {IsAlive = yes},
		wants = no, clear_line = yes, walkable = yes,
		fight = {dist = d2, brawl = false, has_relic = function(_, r) return r == "conifer_caltrops" and o.relic ~= false end,
			largo_active = no, kk_ship_pending = no, aw_rune_spawn_t = o.aw},
		spot = {active = false, point_hazard = function(x, y) return (o.hazard and d2(x, y, 0, 0) < 60) and 1 or 0 end,
			outside_penalty = zero, boss_front_dot = zero, ward_in_reach = no, hit_shodo = no},
		plates = {grab_nearby_rune = function() calls.runes = calls.runes + 1 return true end},
		ext = {snap_volley = no, light_satanic = no},
		set_task = function(name) calls.task = name end,
		move_to = function(p) calls.moves[#calls.moves + 1] = p end,
		log = function() calls.logs = calls.logs + 1 end,
		attack_cast = function() calls.attacks = calls.attacks + 1 return true end,
	}
	env.units = {
		{npc = "a", x = 400, y = 0, hp = 300, name = "npc_dota_creature_x"},
		{npc = "b", x = 450, y = 60, hp = 300, name = "npc_dota_creature_x"},
		{npc = "c", x = 430, y = -60, hp = 300, name = "npc_dota_creature_x"},
	}
	env.nearest, env.target = env.units[1], env.units[1]
	if src:find(HW_ENTRY, 1, true) then
		env.spot.caltrops_step = fragment(HW_ENTRY, "\nend\n", env, "\nend\nreturn spot.caltrops_step")
	end
	local step = fragment(COMBAT_FROM, COMBAT_TO, env, "\nreturn 'flow' end", "return function()\n")
	return env, calls, step
end

check("R4b: Scurry with Conifer Caltrops runs the arc before attacks and runes", function()
	local env, calls, step = hw_env({aw = 19})
	assert(step() == true, "combat step did not take the Scurry run")
	assert(calls.attacks == 0 and calls.runes == 0, "attack or rune pickup interrupted the Caltrops run")
	assert(#calls.moves == 1 and calls.task == "kite", "no Scurry move order")
	local dest = calls.moves[1]
	local gap = d2(dest.x, dest.y, 400, 0)
	assert(gap > 380 and gap < 440, "arc point not ~410 from the nearest enemy: " .. gap)
	local arc = env.run.hw_arc
	assert(arc and arc.tx == dest.x and arc.ty == dest.y and arc.path == 0, "route not remembered")
	env.t = 20.1
	env.pos = vec(dest.x * 0.15, dest.y * 0.15)
	env.hx, env.hy = env.pos.x, env.pos.y
	env.run.last_move = {pos = dest, attack = false, sent_t = 20}
	assert(step() == true and calls.attacks == 0 and calls.runes == 0, "second tick dropped the run")
	assert(env.run.hw_arc == arc and arc.tx == dest.x and arc.path > 0 and arc.last == 20.1, "route not continued on the next tick")
	assert(#calls.moves == 1, "fresh move order repeated inside 0.16 s")
	local walked = arc.path
	env.t = 20.2
	env.pos = vec(dest.x * 0.3, dest.y * 0.3)
	env.hx, env.hy = env.pos.x, env.pos.y
	assert(step() == true and calls.attacks == 0 and #calls.moves == 2 and calls.moves[2].x == dest.x and calls.moves[2].y == dest.y,
		"next tick did not keep the arc destination")
	assert(arc.path > walked and arc.last == 20.2, "path along the 400-unit tree spacing not accumulated")
	for _, o in ipairs({{hazard = true}, {hp = 0.40}, {relic = false}, {scurry = false}}) do
		env, calls, step = hw_env(o)
		env.run.hw_arc = {hero = "hero", last = 19.9, at = 19.9, path = 50, base = 0, tx = 1, ty = 1, x = 0, y = 0}
		assert(step() == true and calls.attacks == 1 and #calls.moves == 0, "Caltrops run taken in an unsafe or invalid state")
		if not o.hp then assert(env.run.hw_arc == nil, "stale route kept after leaving the run") end
	end
	env, calls, step = hw_env({})
	env.units = {{npc = "far", x = 1500, y = 0, hp = 300}}
	env.nearest, env.target = env.units[1], env.units[1]
	assert(step() == true and calls.attacks == 1 and #calls.moves == 0 and env.run.hw_arc == nil, "run toward a pack beyond 820")
	env, calls, step = hw_env({})
	env.swinging = true
	assert(step() == true and calls.attacks == 1 and #calls.moves == 0, "Scurry run cancelled an attack wind-up")
end)

check("R4b: regeneration rune waits while a Caltrops run is live", function()
	local env, calls, step = hw_env({})
	step()
	local regen = {}
	local gate = assert(load("return function()\n" .. cut("if hp < 0.85 and not (is_rooted", "if not (exit_rush or is_rooted or fight.brawl or NPC.IsStunned(hero))")
		.. "return false end", "regen", "t", setmetatable({
			hero = "hero", hp = 0.6, t = 20.05, run = env.run, shared = {}, spot = {active = false}, fight = {brawl = false},
			NPC = {HasModifier = no}, PLATE = "plate", left = nil, close_u = {}, trapped = false, evade = false, pinched = false,
			plates = {grab_nearby_rune = function() regen[#regen + 1] = true return true end}}, {__index = _G})))()
	assert(gate() == false and #regen == 0, "regen rune pickup interrupted a live Caltrops run")
	env.run.hw_arc.last = 19
	assert(gate() == true and #regen == 1, "control: a stale run still blocks the regen rune")
end)

local function ship_paths(env)
	env.spot.point_hazard = zero
	env.log = function() end
	env.Entity.GetHealth = function() return 500 end
	env.fight_step = no
	env.plates = {}
	local drain = fragment("	if finish and t >= (shared.dodge_until or 0) and hp >= 0.35", "	local left = phase_left()", env,
		"\nreturn false end", "return function(hero, finish, t, hp, hx, hy, swinging, ready, point) local drain = finish\n")
	fragment("function plates.make_gap(hero, pos, near, t, range, ready, swinging)", "\nend\n", env, "\nend")
	return drain
end

local function ship_window(env, casts)
	assert(env.hb.kunkka("hero", {tag = "dc_selfplay", units = pack(), mana = 1}, yes) == true and casts[1][1] == "ship", "Ghostship not cast")
	return env.hb.ship
end

check("V U7: Pugna drain interrupt waits for the Torrent after Ghostship", function()
	local env, clock, casts, orders = kunkka_env({})
	local drain = ship_paths(env)
	local p = ship_window(env, casts)
	clock.t = (10 + p.due) / 2
	local pugna = {npc = "pugna", name = "npc_dota_pugna_automaton", x = 120, y = 0}
	assert(drain("hero", pugna, clock.t, 0.9, 0, 0, false, true, 0.3) == false and #orders == 0, "drain interrupt attacked while waiting for Torrent")
	clock.t = p.due + 0.01
	assert(env.hb.kunkka("hero", {tag = "dc_selfplay", units = pack(), mana = 1}, yes) == true and env.hb.ship == nil, "Torrent follow-up not cast")
	assert(drain("hero", pugna, clock.t, 0.9, 0, 0, false, true, 0.3) == true and #orders == 1 and orders[1][2] == "pugna", "control: drain interrupt refused after the Torrent")
	env, clock, casts, orders = kunkka_env({})
	drain = ship_paths(env)
	assert(drain("hero", pugna, clock.t, 0.9, 0, 0, false, true, 0.3) == true and #orders == 1, "control: drain interrupt refused without a ship")
end)

check("V U7: breakout hit waits for the Torrent after Ghostship", function()
	local env, clock, casts, orders = kunkka_env({})
	ship_paths(env)
	local p = ship_window(env, casts)
	clock.t = (10 + p.due) / 2
	assert(env.plates.make_gap("hero", vec(0, 0), pack(), clock.t, 150, true, false) == false and #orders == 0, "breakout hit attacked while waiting for Torrent")
	clock.t = p.due + 0.01
	assert(env.hb.kunkka("hero", {tag = "dc_selfplay", units = pack(), mana = 1}, yes) == true and env.hb.ship == nil, "Torrent follow-up not cast")
	assert(env.plates.make_gap("hero", vec(0, 0), pack(), clock.t, 150, true, false) == true and #orders == 1 and orders[1][2] == "m1", "control: breakout hit refused after the Torrent")
end)

check("V R4b: regeneration rune waits on the first tick of a Scurry run", function()
	local grabbed = {}
	local function gate(o)
		local env = {hero = "hero", hp = o.hp or 0.6, t = 20, run = {_is_hoodwink = o.hoodwink ~= false}, shared = {}, spot = {active = false},
			fight = {brawl = false, has_relic = function(_, r) return r == "conifer_caltrops" and o.relic ~= false end},
			NPC = {HasModifier = function(_, m) return m == "modifier_hoodwink_scurry_active" and o.scurry ~= false end},
			PLATE = "plate", left = nil, close_u = {}, trapped = false, evade = false, pinched = false,
			plates = {grab_nearby_rune = function() grabbed[#grabbed + 1] = true return true end}}
		return assert(load("return function()\n" .. cut("if hp < 0.85 and not (is_rooted", "if not (exit_rush or is_rooted or fight.brawl or NPC.IsStunned(hero))")
			.. "return false end", "regen", "t", setmetatable(env, {__index = _G})))()()
	end
	assert(gate({}) == false and #grabbed == 0, "regen rune pickup preempted the first Scurry tick")
	assert(gate({scurry = false}) == true and #grabbed == 1, "control: no Scurry still blocks the regen rune")
	assert(gate({relic = false}) == true and #grabbed == 2, "control: Scurry without Caltrops still blocks the regen rune")
	assert(gate({hp = 0.40}) == true and #grabbed == 3, "control: low hp Scurry still blocks the regen rune")
end)

if #failed > 0 then error(#failed .. " failed:\n" .. table.concat(failed, "\n")) end
print("r85 combat_a: Kunkka ship hold, Tidebringer target choice, Hoodwink Caltrops run OK")
