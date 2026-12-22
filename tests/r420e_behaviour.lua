local f = assert(io.open(assert(arg[1]), "rb"))
local src = f:read("a"):gsub("\r\n", "\n")
f:close()
local function span(first, last)
	local i = assert(src:find(first, 1, true), first)
	local j = assert(src:find(last, i + #first, true), last)
	return i, j
end
local function between(first, last)
	local i, j = span(first, last)
	return src:sub(i, j - 1)
end
local function fragment(first, last, env, tail, head)
	local i, j = span(first, last)
	return assert(load((head or "") .. src:sub(i, j - 1) .. (tail or ""), "r420e", "t", setmetatable(env, {__index = _G})))()
end
local function has(s) return src:find(s, 1, true) ~= nil end
local failed = {}
local function check(name, fn)
	local ok, err = pcall(fn)
	if not ok then failed[#failed + 1] = name .. ": " .. tostring(err) end
end
local function no() return false end
local function yes() return true end
local V = {}
V.__index = V
V.__sub = function(a, b) return setmetatable({x = a.x - b.x, y = a.y - b.y, z = 0}, V) end
function V:Length2D() return math.sqrt(self.x * self.x + self.y * self.y) end
local function vec(x, y) return setmetatable({x = x, y = y, z = 0}, V) end

check("roshan_at is stamped before the farm branch", function()
	local function run_it(live, route)
		fragment("\t\tlocal dist_exit = (exit_goal - pos):Length2D()\n", "\t\tif not route.farm_done and (route.farm_at",
			{exit_goal = vec(900, 0), pos = vec(0, 0), route = route, roshan_live = live, t_now = 7})
		return route
	end
	assert(run_it(true, {}).roshan_at == 7, "live Roshan not stamped on the exit tick")
	assert(run_it(false, {roshan_at = 3}).roshan_at == nil, "negative: stale stamp survives a dead Roshan")
end)

check("outposts_cleared is a plain flag cleared by room, stage and game end", function()
	local run = {interaction = {kind = "outpost"}, encounter = "combat_1_posts", stage_start_at = 5, objectives = {}}
	fragment("\t\tif data.notification_type == 16 and tonumber(data.objective_type) == 5 then\n", '\t\t\tlog("outposts complete", run.encounter)',
		{data = {notification_type = 16, objective_type = 5}, run = run, __reset_pchan = function() end}, "end")
	assert(run.outposts_cleared == true, "completion event stores a stage key")
	local env = {run = run, NPC = {HasModifier = no, HasState = no, GetModifiers = function() return {} end},
		Enum = {ModifierState = {}}, Modifier = {GetName = function() return "" end}}
	local done = fragment("local function outpost_done(npc)", "\nlocal function carrying_crystal(hero)", env, "\nreturn outpost_done")
	run.stage_start_at = 9
	assert(done({}) == true, "flag lost when the stage clock moves")
	local reset = "\t\tif run.encounter ~= \"\" and run.outpost_room ~= run.encounter then\n"
	run.outpost_room = "combat_1_posts"
	fragment(reset, "\t\tend\n", {run = run}, "\t\tend\n")
	assert(run.outposts_cleared == true, "negative: same room clears the flag")
	run.encounter = "combat_2_posts"
	fragment(reset, "\t\tend\n", {run = run}, "\t\tend\n")
	assert(run.outposts_cleared == nil and run.outpost_room == "combat_2_posts", "room change keeps the flag")
	assert(done({}) == false, "negative: next room outpost still done")
	assert(has("\tif #outposts > 0 and not run.outposts_cleared then\n"), "optional gate still compares a key")
	assert(has("\t\trun.outposts_cleared, run.obj_done, run.outpost_abort_at, run.op_target, run.op_tries = nil, nil, nil, nil, nil\n"), "stage start keeps the flag")
	assert(has("\trun.outposts_cleared, run.outpost_room, run.obj_done = nil, nil, nil\n"), "game end keeps the flag")
end)

check("hb.can_channel refuses finale and wheel channels", function()
	local haz = {finale = false, wheel = false}
	local env = {hb = {}, fight = {brawl = false}, rd = {shared = {dc_spotlight_active = false}},
		GameRules = {GetGameTime = function() return 4 end},
		__require = function(n) assert(n == "assets.dc_hazard", n) return {
			finale_channel_unsafe = function() return haz.finale end, wheel_unresolved = function() return haz.wheel end} end}
	fragment("function hb.can_channel(ctx, clearance)\n", "\tlocal x, y = origin(ctx.hero)\n", env, "\treturn true\nend\n")
	local ctx = {tag = "dc_selfplay", hero = "h"}
	assert(env.hb.can_channel(ctx) == true, "control: clean channel refused")
	haz.wheel = true
	assert(env.hb.can_channel(ctx) == false, "unresolved wheel still channels")
	haz.wheel, haz.finale = false, true
	assert(env.hb.can_channel(ctx) == false, "finale volley still channels")
	env.fight.brawl = true
	assert(env.hb.can_channel(ctx) == true, "negative: brawl blocked by the finale guard")
	env.fight.brawl = false
	assert(env.hb.can_channel({tag = "dc_combo", hero = "h"}) == true, "negative: combo key blocked by the self-play guard")
	haz.finale = false
	env.rd.shared.dc_spotlight_active = true
	assert(env.hb.can_channel(ctx) == false, "spotlight still channels")
	local meteor = between("\tif ctx.tag == \"dc_selfplay\" then\n\t\tlocal haz = __require(\"assets.dc_hazard\")", "\tfight.meteor = {hero = hero")
	assert(meteor:find("wheel_unresolved", 1, true) and not meteor:find("dc_spotlight_active", 1, true), "Meteor receipt keeps the extra spotlight gate")
end)

check("watchdog exclusions are complete", function()
	local body = between("\tlocal enc_now = (run.encounter or \"\"):lower()\n", "\t\tlocal hpos = Entity.GetAbsOrigin(hero)\n")
	assert(body:find('(run.detail == "mystery shuffle" or run.detail == "mystery opening" or run.detail == "mystery done")', 1, true), "mystery walk still exempt")
	assert(not body:find("dodge_ext", 1, true), "external dodge parks the watchdog")
	assert(body:find('run.task ~= "dodge_manual"', 1, true), "control: manual dodge lost its exemption")
end)

check("heavy melee hits are tracked and reset per room", function()
	local MAX = 1000
	local hero, src_npc = {id = 1}, {id = 2}
	local env = {run = {_hero_idx = 1, encounter = "r"}, now = function() return 10 end,
		Entity = {IsEntity = yes, IsNPC = yes, GetIndex = function(e) return e.id end, GetMaxHealth = function() return MAX end,
			GetHealth = function() return 900 end},
		NPC = {IsRanged = function(e) return e.ranged == true end}, selfplay = {}, fight = {}}
	env.run.pressure_time = function() return 9 end
	fragment("function selfplay.OnEntityHurt(data)\n", "\t\tlocal p = run.pressure\n", env, "end end", "")
	env.selfplay.OnEntityHurt({target = hero, source = src_npc, damage = 150})
	local h = env.run.heavy_melee
	assert(h and h.npc == src_npc and h.amount == 150 and h.room == "r", "heavy melee hit not tracked")
	env.run.heavy_melee = nil
	env.selfplay.OnEntityHurt({target = hero, source = src_npc, damage = 50})
	assert(env.run.heavy_melee == nil, "negative: light hit tracked")
	env.selfplay.OnEntityHurt({target = hero, source = {id = 3, ranged = true}, damage = 400})
	assert(env.run.heavy_melee == nil, "negative: ranged hit tracked")
	env.selfplay.OnEntityHurt({target = hero, source = src_npc, damage = 400, ability = {}})
	assert(env.run.heavy_melee == nil, "negative: spell hit tracked")
	assert(has("\t\trun.hit_at, run.pressure, run.heavy_melee = nil, nil, nil\n"), "room change keeps heavy melee")
end)

local function peel_env(over)
	local orders = {}
	local env = {
		run = {encounter = "r", hit_at = 9.9}, spot = {}, shared = {}, fight = {brawl = false, busy = no, has_relic = no},
		plates = {crowded_route = no, breakout_lane = function(a, b) return 200 end, breakout_safe = yes},
		NPC = {IsStunned = no, HasModifier = no, IsRanged = no, HasState = no, IsRunning = yes, GetHullRadius = function() return 24 end,
			GetMinDamage = function() return 50 end, GetBonusDamage = function() return 0 end, GetAttackRange = function() return 150 end},
		Entity = {GetHealth = function() return 100 end},
		Enum = {ModifierState = {}}, ORDER = {DOTA_UNIT_ORDER_MOVE_TO_POSITION = 1},
		set_task = function() end, stuck_cost = function() return 0 end,
		order = function(k, tg, p) orders[#orders + 1] = p return true end,
		Vector = function(x, y, z) return setmetatable({x = x, y = y, z = z or 0}, V) end,
	}
	for k, v in pairs(over or {}) do env[k] = v end
	fragment("function spot.burst_pressure(t, hp)\n", "\nfunction spot.peel(", env, "")
	fragment("function spot.peel(hero, pos, units, near, t, hp, goal, retreat, gate, box_chaser)\n", "\nfunction PILOT.pressure(tm, u, d, t)", env, "")
	return env, orders
end

check("peel breaks a low-hp hero out of a melee crowd", function()
	local env, orders = peel_env()
	local pos = vec(0, 0)
	local units = {{x = 100, y = 0, hull = 24}, {x = 0, y = 120, hull = 24}, {x = -150, y = 20, hull = 24}, {x = 300, y = 100, hull = 24}}
	assert(env.spot.peel("h", pos, units, units, 10, 0.20, nil, false) == true and #orders == 1, "low-hp crowd does not peel")
	assert(env.run.peel and env.run.peel.room == "r" and env.run.peel.until_t > 10, "peel not remembered")
	local dest = orders[1]
	assert((dest.x - 100) ^ 2 + dest.y ^ 2 > 100 ^ 2, "peel walks into the nearest attacker")
	env, orders = peel_env()
	assert(env.spot.peel("h", pos, units, units, 10, 0.90, nil, false) == false and #orders == 0, "negative: healthy hero peels")
	env, orders = peel_env()
	env.fight.brawl = true
	assert(env.spot.peel("h", pos, units, units, 10, 0.20, nil, false) == false and #orders == 0, "negative: brawl peels")
	env, orders = peel_env()
	env.run.pressure = {room = "r", start = 9, until_t = 11}
	assert(env.spot.burst_pressure(10, 0.8) == true and env.spot.burst_pressure(10, 0.9) == false, "burst pressure window")
end)

check("Largo defending and peel stages run inside combat_step", function()
	local body = between("\tif (not shield and attack_cast(nil, tide, volley, ready)) or pending_attack then return true end\n", "\tif shared.dc_dodger_native_active and shared.dc_spotlight_active and run._dodger then")
	assert(body:find("and spot.peel(hero, pos, units, close_u, t, hp, goal or anchor or goal_final or retreat_hint, retreat_hint ~= nil, nil,", 1, true), "peel stage missing")
	assert(body:find("and spot.largo_position(hero, units, pos, nil, anchor, t, hp, true) then return true end", 1, true), "Largo defending stage missing")
	local i = body:find("spot.peel(", 1, true)
	local j = body:find("spot.largo_position(", 1, true)
	assert(i and j and i < j, "Largo defending runs before the peel")
	assert(body:find("close_melee > 0 and (hp < 0.50 or (close_melee >= 2.5 and hp < 0.80) or (not ready and close_melee >= 2))", 1, true), "Largo gate drifted")
end)

check("low-hp hero ignores Broodmother eggs while threatened", function()
	local env = {run = {}, spot = {}}
	fragment("function spot.guard_eggs(units, pos, hp)\n", "\nfunction spot.burst_pressure(", env, "")
	local egg = {name = "npc_dota_broodmother_egg", x = 900, y = 0, npc = "egg"}
	local mob = {name = "npc_dota_creep", x = 200, y = 0}
	env.run.focus = "egg"
	local out = env.spot.guard_eggs({egg, mob}, vec(0, 0), 0.30)
	assert(#out == 1 and out[1] == mob and env.run.focus == nil, "eggs stay targets at low hp")
	assert(#env.spot.guard_eggs({egg, mob}, vec(0, 0), 0.50) == 2, "negative: healthy hero drops eggs")
	assert(#env.spot.guard_eggs({egg, {name = "x", x = 2000, y = 0}}, vec(0, 0), 0.30) == 2, "negative: eggs dropped without a threat")
	assert(has("\tif hp < 0.39 and not fight.brawl then units = spot.guard_eggs(units, pos, hp) end\n"), "combat_step does not filter eggs")
end)

assert(#failed == 0, "\n" .. table.concat(failed, "\n"))
print("r420e behaviour OK")
