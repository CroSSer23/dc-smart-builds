local f = assert(io.open(assert(arg[1]), "rb"))
local src = f:read("a"):gsub("\r\n", "\n")
f:close()
local function fragment(first, last, env, tail)
	local i = assert(src:find(first, 1, true), first)
	local j = assert(src:find(last, i + #first, true), last)
	return assert(load(src:sub(i, j - 1) .. (tail or ""), "heroes", "t", setmetatable(env, {__index = _G})))()
end
local function has(marker) return src:find(marker, 1, true) ~= nil end
local function yes() return true end
local function no() return false end
local function near(a, b) return math.abs(a - b) < 1e-9 end
local D
D = setmetatable({}, {__index = function() return D end, __call = function() return nil end})
local function loose(t) return setmetatable(t, {__index = function() return D end}) end

local hero, foe = {id = "hero"}, {id = "duel"}
local mods, dead = {}, {}
local fight, spot, run, shared = {busy = no}, {}, {on = true}, {dodge_resume_at = 99.8}
local Ent = {IsEntity = function(e) return e ~= nil end, IsAlive = function(e) return not dead[e] end}
local Npc = {HasModifier = function(e, m) return mods[e] == m end}
if has("function fight.lc_duel_live(") then
	fragment("function fight.lc_duel_live(", "fight.legion_items, fight.legion_rescue =", {fight = fight, Entity = Ent, NPC = Npc})
end
fragment("function spot.resume_window(", "function spot.hold_in_range(", {spot = spot, shared = shared, run = run, fight = fight,
	ui = {fight = {Get = yes}}, attack_interval = function() return 1 end})
assert(spot.resume_window(hero, 100) == true)
fight.lc_duel = {owner = hero, npc = foe, at = 4.5, until_t = 10}
assert(spot.resume_window(hero, 100) == true, "expired duel must not block resume_window")
assert(fight.lc_duel == nil)
fight.lc_duel = {owner = {id = "old"}, npc = foe, at = 99.5, until_t = 105}
assert(spot.resume_window(hero, 100) == true and fight.lc_duel == nil)
mods[hero] = "modifier_legion_commander_duel"
fight.lc_duel = {owner = hero, npc = foe, at = 99.5, until_t = 105}
assert(spot.resume_window(hero, 100) == false and fight.lc_duel)
mods[hero] = nil
fight.lc_duel = {owner = hero, npc = foe, at = 99.7, until_t = 105}
assert(spot.resume_window(hero, 100) == false and fight.lc_duel)
assert(spot.resume_window(hero, 100.5) == true and fight.lc_duel == nil)
mods[foe] = "modifier_legion_commander_duel"
fight.lc_duel = {owner = hero, npc = foe, at = 99.5, until_t = 105}
dead[foe] = true
assert(spot.resume_window(hero, 100) == true and fight.lc_duel == nil)

local tc = {name = "shredder_timber_chain_dc"}
local chained = 0
local hb = {}
local Ab = {GetCastPoint = function() return 0.30 end, GetManaCost = function() return 60 end, GetName = function(a) return a.name end}
local f2 = {I3_WARD_FREE = {}, HOLD_DAMAGE = {}}
local clock = {GetGameTime = function() return 50 end}
fragment("function hb.ready_ok(", "function hb.ab_beh(", {hb = hb, fight = f2, ready = yes, GameRules = clock, Ability = Ab, Entity = {GetIndex = function() return 1 end}})
fragment("function fight.hold_damage(", "function fight.opt_on(", {fight = f2, Ability = Ab})
fragment("function fight.ward_hold(", "function fight.cast_window(", {fight = f2, Ability = Ab})
hb.enemies_in = function() return 2, 3 end
hb.find_ab = function(_, names) return names[1] == "shredder_timber_chain_dc" and tc or nil end
hb.sh_chain = function(_, ctx, ab, escape)
	assert(ab == tc and escape == true)
	chained = chained + 1
	return true, 0.3, false
end
fragment("function hb.timber(", "function fight.manual_chakram(", {hb = hb, fight = f2, GameRules = clock, Ability = Ab,
	origin = function() return 0, 0 end})
local function timber(extra)
	local ctx = {hero = hero, units = {{decoy = true, x = 100, y = 0}}, hp = 0.2, chain_escape = true, max_cast_point = 0.28}
	for k, v in pairs(extra or {}) do ctx[k] = v end
	chained = 0
	local cp = ctx.max_cast_point
	local fired = hb.timber(hero, ctx, nil)
	assert(ctx.max_cast_point == cp)
	return fired, chained
end
local fired, n = timber()
assert(fired == true and n == 1)
fired, n = timber({ward_response = 0.75, ward_hp = 1000, ward_max = 1000})
assert(fired == true and n == 1)
fired, n = timber({ward_response = 0.75, ward_hp = 100, ward_max = 500})
assert(fired == false and n == 0, "escape Timber Chain must keep the lethal Nether Ward check")
fired, n = timber({ward_response = 0.75, ward_hp = 100, ward_max = 500, max_cast_point = 0.40})
assert(fired == false and n == 0)

local cap, step_run
local function step(key, units, moving, opts, fired_cp)
	cap, step_run = nil, {}
	local f3 = loose({engage_radius = {}, nothl_recent = no, nothl_on = no, origin = function() return 0, 0 end,
		dist = function(ax, ay, bx, by) return math.sqrt((ax - bx) ^ 2 + (ay - by) ^ 2) end,
		nearest = function(_, _, list) return list[1] end, combo_order = function() return {} end,
		context = function(_, list, focus, _, _, attack)
			cap = {units = list, focus = focus, attack = attack}
			return {units = list, focus = focus, attack_units = attack}
		end,
		hero_brain_step = function() if fired_cp then return true, fired_cp, false end return false, 0, false end})
	local env = setmetatable({fight = f3, run = step_run, shared = {}, spot = {boss_context = function() end}, HERO_PLAN = {}, TAG = "dc_selfplay",
		hero_key = function() return key end, now = function() return 100 end,
		NPC = loose({GetUnitName = function() return "npc_dota_hero_" .. key end})},
		{__index = function(_, k) local v = _G[k] if v ~= nil then return v end return D end})
	local i = assert(src:find("function fight.pick_focus(", 1, true))
	local j = assert(src:find("function fight.defensive_pass(", i, true))
	assert(load(src:sub(i, j - 1), "fight_step", "t", env))()
	return env.fight_step(hero, units, moving, true, opts)
end
local mob = {npc = "mob", x = 300, y = 0, hp = 200, weight = 1}
local ward = {npc = "ward", x = 200, y = 0, hp = 4, attack_only = true, name = "npc_dota_pugna_nether_ward"}
assert(step("gyrocopter", {mob, ward}, false, {}) == false)
assert(#cap.units == 1 and cap.units[1] == mob and cap.focus == mob and #cap.attack == 2)
assert(step("spirit_breaker", {mob}, false, {}) == false)
assert(#cap.units == 1 and cap.focus == mob)
assert(step("spirit_breaker", {ward}, false, {}) == false)
assert(#cap.units == 0 and #cap.attack == 1)
assert(cap.focus == nil, "attack-only unit must not become the spell focus")

hb.find_ab = function() return {name = "gyrocopter_homing_missile_dc"} end
hb.ready_ok, hb.ab_range = yes, function() return 1050 end
local missile
hb.cast_tgt = function(_, npc) missile = npc return true, 0.2, false end
fragment("function hb.gyro_missile(", "function fight.gyro_breakout(", {hb = hb, GameRules = clock,
	fight = {has_relic = no, elite = no, volley_target = function(u) return not u.attack_only end},
	attack_damage = function() return 100 end, special = function() return 0 end,
	dist = function(ax, ay, bx, by) return math.sqrt((ax - bx) ^ 2 + (ay - by) ^ 2) end})
step("gyrocopter", {mob, ward}, false, {})
assert(not hb.gyro_missile(hero, {units = cap.units, focus = cap.focus, mana = 0.5}, nil, 0, 0) and missile == nil, "guard: spell list must not carry the ward")
assert(hb.gyro_missile(hero, {units = cap.attack, focus = mob, mana = 0.5}, nil, 0, 0) and missile == "mob", "guard: missile skips attack-only units")
fragment("function hb.line_hits(", "function hb.cast_pos(", {hb = hb, origin = function() return 0, 0 end,
	dist = function(ax, ay, bx, by) return math.sqrt((ax - bx) ^ 2 + (ay - by) ^ 2) end})
assert(hb.line_hits({hero = hero, units = cap.units}, 400, 0, 100, 0.1, 900) == 1)
assert(hb.line_hits({hero = hero, units = cap.attack}, 400, 0, 100, 0.1, 900) == 2)
step("gyrocopter", {}, false, {})
assert(#cap.units == 0 and cap.focus == nil)

assert(step("gyrocopter", {mob}, false, {}, 0.30) == true and near(step_run.next_order, 100.40))
assert(step("gyrocopter", {mob}, true, {kiting = true}, 0.30) == true)
assert(near(step_run.next_order, 100.36), "post-cast pad while moving must be cast point + 0.06")
assert(step("gyrocopter", {mob}, false, {kiting = true}, 0.30) == true and near(step_run.next_order, 100.40))
assert(step("arc_warden", {mob}, true, {kiting = true}, 0.30) == true and near(step_run.next_order, 100.33))
assert(step("gyrocopter", {mob}, true, {kiting = true}, 0.0) == true and near(step_run.next_order, 100.06))
