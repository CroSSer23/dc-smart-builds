local f = assert(io.open(assert(arg[1]), "rb"))
local src = f:read("a"):gsub("\r\n", "\n")
f:close()
local function fragment(first, last, env, tail)
	local i = assert(src:find(first, 1, true), first)
	local j = assert(src:find(last, i + #first, true), last)
	return assert(load(src:sub(i, j - 1) .. (tail or ""), "state", "t", setmetatable(env, {__index = _G})))()
end
local function yes() return true end
local function no() return false end
local function zero() return 0 end
local function pt(x, y) return {x = x, y = y, z = 0} end
local function d2(ax, ay, bx, by) return math.sqrt((ax - bx) ^ 2 + (ay - by) ^ 2) end

local hero = {name = "hero", ranged = false}
local roster = {}
local team = {}
local ENT = {
	IsAlive = function(e) return e and not e.dead end, IsEntity = yes, IsDormant = no,
	GetTeamNum = function(e) return e.team or 2 end, GetAbsOrigin = function(e) return e.p end
}
fragment("function team.regroup(", "function team.formation(", {
	team = team, dist2d = d2, all_heroes = function() return roster end, Entity = ENT,
	NPC = {GetMoveSpeed = function() return 300 end, IsIllusion = no, HasState = no, IsRanged = function(e) return e.ranged end},
	Enum = {ModifierState = {}}
})
local a1, a2 = {p = pt(2500, 0)}, {p = pt(2700, 200)}
roster = {hero, a1, a2}
local goal = team.regroup(hero, pt(0, 0), pt(0, 4000), 60, "combat_3", 10)
assert(goal == a1.p or goal == a2.p, "regroup picks the allied group")
assert(team.regroup(hero, pt(0, 0), pt(0, 4000), 9, "combat_3", 10.2) == nil, "no regroup at 10 s or less")
roster = {hero, a1}
assert(team.regroup(hero, pt(0, 0), pt(0, 4000), 60, "combat_3", 10.4) == nil, "a lone ally is not a group")
roster = {hero, {p = pt(900, 0)}, {p = pt(1000, 100)}}
assert(team.regroup(hero, pt(0, 0), pt(0, 4000), 60, "combat_3", 10.6) == nil, "already with the group")

local calls = {}
local regroup_env = {
	run = {}, free_wave = true, push_goal = nil, is_boss_stage = false, is_brawl = false, open = false,
	spot = {}, fight = {lc_duel_live = no}, carrying_crystal = no, hold_exit = pt(0, 4000), wave_exit = pt(0, 4000), hold_left = 50, hero = hero, pos = pt(0, 0),
	wants = function(o) return o == "Survive" end, phase_left = function() return 50 end, now = function() return 5 end,
	TEAM = {regroup = function(_, _, exit, left) calls.regroup = {exit, left} return pt(2500, 0) end},
	set_task = function(k) calls.task = k end, units = {},
	walk_to = function(g, atk) calls.walk = {g, atk} end,
	waypoint = function(_, g) return g end,
	combat_step = function(_, u, g, pull, anchor, final) calls.step = {g, pull, final} return true end
}
local function regroup_block()
	return fragment("		run.team_goal = nil\n		if free_wave", "		if run.axe_boxes and free_wave", regroup_env, "\nreturn 'fall'")
end
assert(regroup_block() == true and calls.task == "regroup" and calls.walk and calls.walk[2] == false, "regroup walks with no enemies")
assert(regroup_env.run.team_goal and calls.regroup[2] == 50, "run.team_goal written from raw phase_left")
regroup_env.units = {{}}
calls = {}
assert(regroup_block() == true and calls.step[3] == regroup_env.run.team_goal and calls.step[2] == 2.15, "regroup fights on the way")
regroup_env.is_boss_stage = true
calls = {}
assert(regroup_block() == "fall" and not calls.regroup and regroup_env.run.team_goal == nil, "no regroup on boss stages")
regroup_env.is_boss_stage = false
regroup_env.fight.lc_duel_live = function(h) calls.duel = h return {npc = {}} end
regroup_env.run.team_goal = pt(1, 1)
calls = {}
assert(regroup_block() == "fall" and not calls.regroup and calls.duel == hero and regroup_env.run.team_goal == nil, "no regroup during a live Duel")
regroup_env.fight.lc_duel_live = no

local ctx_combo = {units = {{name = "npc_dota_boss_x", npc = {}}}}
local fightt = {brawl = false, stage_name = yes, room_boss = yes, boss_available = yes}
fragment("function fight.set_combo_boss(", "function fight.boss_direct_damage(", {
	fight = fightt, Entities = {Contains = yes}, Entity = ENT, NPC = {GetUnitName = function() return "x" end}
})
fightt.set_combo_boss(ctx_combo, nil, true, "combat_9")
assert(ctx_combo.boss_fight == true and ctx_combo.boss_u ~= nil, "boss detected")
assert(ctx_combo.boss_uptime ~= true, "set_combo_boss alone never grants boss uptime")

local bspot, brun, objs = {landing_safe = 1}, {}, {DefeatBoss = true}
fragment("function spot.boss_context(", "function fight_step(", {
	spot = bspot, run = brun, wants = function(o) return objs[o] end,
	fight = {brawl = false, set_combo_boss = function(ctx) ctx.boss_fight, ctx.boss_u, ctx.boss_uptime = true, {}, false end}
})
local c1 = {}
bspot.boss_context(c1, true, 0.4)
assert(c1.boss_uptime == true and c1.next_attack_in == 0.4, "solo boss uptime and swing timer produced")
local c2 = {}
bspot.boss_context(c2)
assert(c2.boss_uptime == false and c2.next_attack_in == nil, "no uptime without the caller")
local c3 = {ward_response = 1}
bspot.boss_context(c3, true, 0.4)
assert(not c3.boss_uptime, "ward response blocks uptime")
objs.Survive = true
local c4 = {}
bspot.boss_context(c4, true, 0.4)
assert(c4.boss_fight == nil and not c4.boss_uptime, "survive stage skips the boss context")

local seen
local ac = fragment("	local function attack_cast(cap, tide, volley, ready_now)", "	local spa, point = attack_interval(hero), attack_point(hero)", {
	kiting_now = false, cast_max_cp = 0.3, snap_physical = false, target = nil, hp = 1, exit_rush = false, trapped = false,
	shared = {}, spot = {active = false, point_hazard = zero}, run = {anim = {t = 10}}, now = function() return 10.2 end,
	hx = 0, hy = 0, hero = hero, units = {{}}, t = 10.2, attack_interval = function() return 1.0 end, pos = pt(0, 0), ranged = true,
	Enum = {ModifierState = {}}, ext = {boss_attack_safe = yes},
	fight_step = function(_, _, _, _, o) seen = o return true end
}, "\nreturn attack_cast")
ac()
assert(seen.boss_uptime == true and math.abs(seen.next_attack_in - 0.8) < 1e-9, "attack cast passes solo uptime and next swing")

local mg_opts, mg_calls, largo = nil, 0, false
local plates = {}
fragment("function plates.make_gap(", "function plates.combat_move_active(", {
	plates = plates, shared = {}, NPC = {IsStunned = no}, spot = {point_hazard = zero},
	fight = {largo_active = function() return largo end, busy = no},
	fight_step = function(_, _, _, _, o) mg_opts, mg_calls = o, mg_calls + 1 return true end,
	run = {}, set_task = function() end
})
assert(plates.make_gap(hero, pt(0, 0), {}, 1, 150, true, false) == true and mg_opts.local_defense == true, "gap cast is local defense")
largo = true
assert(plates.make_gap(hero, pt(0, 0), {}, 1, 150, true, false) == false and mg_calls == 1, "no gap cast while Largo plays")

local brain_calls = 0
local bo_env = {
	opts = {breakout = true}, hkl = "npc_dota_hero_axe", ctx = {}, spell_user_enabled = yes, log = function() end,
	run = {}, now = function() return 3 end, ext = {pt_on_cast = function() end},
	fight = {hero_brain_step = function() brain_calls = brain_calls + 1 return true, 0.2 end}
}
local function breakout_block()
	return fragment("	if opts.breakout then\n		if hkl:find(\"crystal_maiden\", 1, true)", "	local largo_in_song = (largo_state == \"songmode\")", bo_env, "\nreturn 'pass'")
end
assert(breakout_block() == false and brain_calls == 0, "breakout call never casts for other heroes")
bo_env.hkl = "npc_dota_hero_crystal_maiden"
assert(breakout_block() == true and brain_calls == 1 and bo_env.run.next_order == 3.25, "CM unpin cast")

local duel_env = {fight = {}, spot = {}, Entity = ENT, NPC = {HasModifier = function(e, m) return e.duel end}}
fragment("function fight.lc_duel_live(", "fight.legion_items, fight.legion_rescue =", duel_env)
local foe = {duel = true}
duel_env.fight.lc_duel = {owner = hero, at = 1, until_t = 5, npc = foe}
assert(duel_env.fight.lc_duel_live(hero, 2), "live duel kept")
assert(duel_env.fight.lc_duel_live(hero, 6) == nil and duel_env.fight.lc_duel == nil, "expired duel cleared")
duel_env.fight.lc_duel = {owner = hero, at = 1, until_t = 5, npc = {dead = true}}
assert(duel_env.fight.lc_duel_live(hero, 2) == nil and duel_env.fight.lc_duel == nil, "dead duel target cleared")
duel_env.fight.lc_duel = {owner = hero, at = 1, until_t = 5, npc = {}}
assert(duel_env.fight.lc_duel_live(hero, 2) == nil, "missing Duel modifier after 0.65 s cleared")

local task
local ts_env = {
	exit_rush = false, goal = pt(1, 1), run = {task = "fight"}, set_task = function(k) task = k end, NPC = {IsAttacking = no}, hero = hero
}
ts_env.goal_final = ts_env.goal
ts_env.run.team_goal = ts_env.goal
fragment("	local cur_tk = run.task\n	if exit_rush then", "	local steer_goal = goal or", ts_env)
assert(task == "regroup", "regroup walk is labelled regroup")
local key = fragment("local function norm_hero_name(hero_or_name)", "team.hero_key = norm_hero_name", {Entity = ENT, Entities = {Contains = yes}}, "\nreturn norm_hero_name")
assert(key("npc_dota_hero_largo_dc") == "largo" and key("npc_dota_hero_axe") == "axe", "Carnival Largo maps to the largo role key")
local st_run, st_shared = {encounter = "combat_9"}, {}
fragment("	run.encounter = \"\"\n	for _, class in ipairs(game_hud", "	do\n		local lh_tp = Heroes.GetLocal()", {
	run = st_run, shared = st_shared,
	game_hud = {GetClassList = function() return {"combat_16_cogliacci_transformed", "combat_15_cogliacci", "Airlock"} end}
})
assert(st_run.encounter == "combat_16_cogliacci_transformed", "transformed Cogliacci class wins")
assert(st_shared.run_stage == "combat_16_cogliacci_transformed", "shared.run_stage produced from the HUD encounter")
print("r153_state ok")
