local f = assert(io.open(assert(arg[1]), "rb"))
local src = f:read("a"):gsub("\r\n", "\n")
f:close()
local function cut(a, b)
	local i = assert(src:find(a, 1, true), a)
	local j = assert(src:find(b, i + #a, true), b)
	return src:sub(i, j - 1)
end
local function chunk(code, env) return assert(load(code, "loss_causes", "t", setmetatable(env, {__index = _G})))() end
local failed, count = {}, 0
local function check(name, fn)
	count = count + 1
	local ok, err = pcall(fn)
	if not ok then failed[#failed + 1] = name .. ": " .. tostring(err) end
end
local function yes() return true end
local function no() return false end
local function none() end
local function pt(x, y) return {x = x, y = y, z = 0} end
local function dist(a, b, c, d) return math.sqrt((a - c) ^ 2 + (b - d) ^ 2) end

local function hammer(w)
	w.mods = w.mods or {{"modifier_item_dark_carnival_relic_healing_hammer", 0}, {"modifier_dark_carnival_relic_healing_hammer_charge", 10}}
	local env = {spot = {}, run = {}, log = none, clear_line = function() return not w.wall end,
		Enum = {ModifierState = {MODIFIER_STATE_INVULNERABLE = 1, MODIFIER_STATE_OUT_OF_GAME = 2, MODIFIER_STATE_ATTACK_IMMUNE = 3}},
		fight = {has_relic = function() return w.relic ~= false end, heroes = function() return w.team end, dist = dist},
		Modifier = {GetName = function(m) return m[1] end, GetStackCount = function(m) return m[2] end},
		Entity = {IsEntity = yes, IsDormant = no, IsAlive = function(e) return e.hp > 0 end, GetTeamNum = function(e) return e.side or 2 end,
			GetAbsOrigin = function(e) return pt(e.x, 0) end, GetHealth = function(e) return e.hp end, GetMaxHealth = function() return 1000 end},
		NPC = {GetModifiers = function() return w.mods end, IsIllusion = function(e) return e.fake end, GetHullRadius = function() return 24 end,
			HasState = function(e, s) return e.state == s end}}
	chunk(cut("function spot.hammer_charges(", "function spot.spire_shot("), env)
	return env
end

check("the hammer heals the weakest ally in reach", function()
	local hero = {x = 0, hp = 1000}
	local w = {team = {hero, {x = 300, hp = 500}, {x = 400, hp = 250}, {x = 900, hp = 100}, {x = 200, hp = 90, fake = true}, {x = 200, hp = 80, side = 3}, {x = 200, hp = 0}, {x = 210, hp = 70, state = 1}}}
	local env = hammer(w)
	local function pick(t) return (env.spot.hammer_ally(hero, pt(0, 0), 600, t or 1)) end
	assert(pick() == w.team[3], "wrong ally")
	w.team[3].hp, w.team[2].hp = 700, 650
	assert(pick() == nil, "negative: healthy allies are left alone")
	w.team[3].hp, w.wall = 250, true
	assert(pick() == nil, "negative: behind a wall")
	w.wall, w.mods[2][2] = nil, 0
	assert(pick() == nil, "negative: no charges")
	w.mods[2][2], w.relic = 10, false
	assert(pick() == nil, "negative: no souvenir")
end)

check("hits that spend no charges stop after a few tries", function()
	local hero = {x = 0, hp = 1000}
	local w = {team = {hero, {x = 300, hp = 300}}}
	local env = hammer(w)
	assert(env.spot.hammer_ally(hero, pt(0, 0), 600, 1))
	env.run.hammer.shots = 5
	assert(env.spot.hammer_ally(hero, pt(0, 0), 600, 2) == nil and env.spot.hammer_ally(hero, pt(0, 0), 600, 10) == nil)
	w.mods[2][2] = 11
	assert(env.spot.hammer_ally(hero, pt(0, 0), 600, 11) == nil, "a gained charge ended the pause")
	assert(env.spot.hammer_ally(hero, pt(0, 0), 600, 23), "tries again later")
	env.run.hammer.shots = 4
	w.mods[2][2] = 9
	assert(env.spot.hammer_ally(hero, pt(0, 0), 600, 24) and env.run.hammer.shots == 0, "a spent charge proves it works")
end)

check("the fight orders the healing hit", function()
	local w = {orders = {}}
	local ally = {name = "ally"}
	local env
	local function run_it(o)
		w.orders = {}
		env = {exit_rush = o.rush, drain = nil, is_tethered = false, hp = o.hp or 1, close_melee = o.melee or 0, t = 5, hero = "H", hx = 0, hy = 0, pos = pt(0, 0), range = 600,
			door_left = o.door, goal = o.goal, pull = o.pull, point = 0.3, swinging = o.swinging or false, ready = o.ready ~= false, shared = {}, run = {hammer = {shots = 0, n = 10}, swing = o.swing, survive_boss = o.survive, minigame = o.mini, guard_zone = o.guard}, log = none, set_task = none,
			spot = {point_hazard = function() return o.hazard or 0 end, hammer_ally = function() return ally, 0.3 end},
			NPC = {IsStunned = no, HasState = no, GetUnitName = function() return "ally" end}, Enum = {ModifierState = {}},
			fight = {busy = no, spear_order = none, brawl = o.brawl, summon_focus = "foe"}, ext = {swing_order = function(_, n) env.fight.summon_focus = n w.orders[#w.orders + 1] = n return true end}}
		local a = assert(src:find("\tif not (exit_rush or drain or is_tethered or shared.dc_dodger_pending or spot.active", 1, true), "no healing step")
		local b = assert(src:find("\tlocal hlvl = NPC.GetCurrentLevel(hero) or 1\n", a, true))
		return chunk(src:sub(a, b - 1), env), #w.orders
	end
	local done, n = run_it({})
	assert(done and n == 1 and w.orders[1] == ally and env.run.hammer.shots == 1 and env.fight.summon_focus == "foe")
	done, n = run_it({swinging = true, ready = false, swing = {target = ally}})
	assert(done and n == 0, "the hit is cancelled")
	for _, o in ipairs({{rush = true}, {hp = 0.3}, {hp = 0.45, melee = 1}, {hazard = 1}, {ready = false}, {door = 3}, {goal = {}, pull = 1.4}, {brawl = true}, {survive = true}, {mini = true}, {guard = {}}}) do
		done, n = run_it(o)
		assert(not done and n == 0, "negative")
	end
end)

check("a breakout on the way out is carried through", function()
	local steps, held, left = 0, false, 200
	local env = {plates = {breakout_step = function() steps = steps + 1 return true end}, shared = {}, NPC = {IsStunned = function() return held end, IsChannellingAbility = no},
		run = {encounter = "r", breakout = {dest = setmetatable(pt(1, 1), {__sub = function() return {Length2D = function() return left end} end}), t = 10, until_t = 10.65, room = "r"}}}
	chunk(cut("function plates.exit_unjam(", "function plates.defend_exit("), env)
	local pos = setmetatable(pt(0, 0), {__sub = function() return {Length2D = function() return 0 end} end})
	local near = {{x = 20, y = 0}, {x = 0, y = 20}}
	assert(env.plates.exit_unjam("H", pos, near, pt(9, 9), 10.1) and steps == 1, "dropped after one tick")
	assert(not env.plates.exit_unjam("H", pos, {near[1]}, pt(9, 9), 10.2) and steps == 1, "negative: the pack is gone")
	held = true
	assert(not env.plates.exit_unjam("H", pos, near, pt(9, 9), 10.3) and steps == 1, "negative: stunned")
	held, left = false, 40
	env.run.exit_jam = nil
	assert(not env.plates.exit_unjam("H", pos, near, pt(9, 9), 10.4) and steps == 1, "negative: chains a new hop on arrival")
	left = 200
	env.run.exit_jam = nil
	assert(not env.plates.exit_unjam("H", pos, near, pt(9, 9), 10.7) and steps == 1, "negative: it ran out")
end)

check("a round that starts while the HUD still says airlock is noticed", function()
	local w = {t = 100, left = 14, live = false}
	local run, ext = {in_airlock = true}, {al_live = function() return w.live end}
	chunk(cut("function ext.airlock_hud(", "function plates.travel_time("), {run = run, ext = ext, log = none, now = function() return w.t end, phase_left = function() return w.left end})
	assert(ext.airlock_hud(true))
	local arm = assert(src:match("\n\t\tplates%.retire_airlock%(%)\n(\t\tif run%.in_airlock then run%.al_suspect[^\n]+)\n\t\trun%.backstage_open"), "the round start is ignored")
	chunk(arm, {run = run, now = function() return w.t end})
	w.t, w.left = 102, 75
	assert(ext.airlock_hud(true), "negative: nobody around yet")
	w.t, w.live = 113, true
	assert(ext.airlock_hud(true) == false, "still in airlock mode among enemies")
	run.al_wave, run.al_suspect, w.live = nil, w.t + 45, false
	ext.airlock_hud(false)
	assert(run.al_suspect == nil)
end)

check("old zero heart targets are replaced once", function()
	local code = cut("\t\tif Config.ReadInt(\"dc_menu\", \"hearts\", 0) == 0 then", "\t\tlocal old_bl = life_gear")
	local function go(a, b, seen)
		local saved = seen or 0
		local function slider(v) return {v = v, Get = function(s) return s.v end, Set = function(s, n) s.v = n end} end
		local ui = {hearts_regular = slider(a), hearts_boss = slider(b)}
		chunk(code, {ui = ui, Config = {ReadInt = function() return saved end, WriteInt = function(_, _, v) saved = v end}})
		return ui.hearts_regular.v, ui.hearts_boss.v, saved
	end
	local a, b, s = go(0, 0)
	assert(a == 2 and b == 4 and s == 1)
	a, b = go(0, 3)
	assert(a == 0 and b == 3, "negative: a chosen value changed")
	a, b = go(0, 0, 1)
	assert(a == 0 and b == 0, "negative: zero set later is respected")
end)

check("an unrecognised souvenir card is taken instead of leaving", function()
	local B = {}
	local cards
	chunk(cut("function B.unknown_prize(", "local published = nil"), {B = B, each_child = function(_, fn) for _, c in ipairs(cards) do fn(c) end end,
		card_souvenir = function(c) return c.relic, c.picture end})
	local function card(i, relic, picture) return {relic = relic, picture = picture, IsVisible = yes, GetID = function() return "EventOption" .. i end} end
	cards = {card(0, "cursed", true), card(1, nil, true), card(2, nil, true), card(3, nil, false)}
	assert(B.unknown_prize("P") == 1)
	cards = {card(0, "cursed", true), card(3, nil, false)}
	assert(B.unknown_prize("P") == nil, "negative: known cards that were refused stay refused")
	assert(src:find('npc_name:find("door_prize", 1, true) and B.unknown_prize(panel) or B.safe_dismiss_index(panel, true)', 1, true))
end)

check("souvenir titles are learned from the game language", function()
	local titles = {["PYREBRAND"] = "item_dark_carnival_relic_pyrebrand", ["BLINK"] = "item_blink"}
	local code = cut("\ndo\n\tlocal names = {}\n\tfor _, item in pairs(ITEM_BY_TITLE) do", "\nend\n") .. "\nend\n"
	chunk(code, {ITEM_BY_TITLE = titles, upper = string.upper, GameLocalizer = {FindItem = function(i) return i == "item_dark_carnival_relic_pyrebrand" and "Marca de Fogo" or error("x") end}})
	assert(titles["Marca de Fogo"] == "item_dark_carnival_relic_pyrebrand" and titles["MARCA DE FOGO"] and titles["BLINK"] == "item_blink")
	chunk(code, {ITEM_BY_TITLE = titles, upper = string.upper})
end)

check("Mirana takes one early point in Leap", function()
	local lv = {leap = 0, solar_flare = 0}
	local up = {leap = true, solar_flare = false}
	local plates = {SOUV = {}}
	chunk(cut("function plates.skill_open(", "\nlocal function nearest_npc("), {plates = plates, run = {train_blocked = {}}, fight = {has_relic = no}, Entity = {GetIndex = function(a) return a end},
		NPC = {GetAbility = function(_, n) return n:match("^mirana_([a-z_]+)$") end}, Ability = {IsHidden = no, GetLevel = function(a) return lv[a:gsub("_dc$", "")] end, CanBeUpgraded = function(a) return up[a:gsub("_dc$", "")] end}})
	local function go(l) return (plates.skill_open("H", "mirana", l, 10)) end
	assert(go(2) == nil and (go(3) or ""):find("leap"), "no early Leap")
	up.solar_flare = true
	assert(go(6) == nil, "the ultimate comes first")
	up.solar_flare, lv.leap = false, 1
	assert(go(4) == nil, "only one point")
end)

check("Pugna is ignored while her ward is hunted", function()
	local line = assert(src:match("\n(\tif prio_chase and prio_chase%.name == \"npc_dota_pugna_nether_ward\"[^\n]+)"), "no rule") .. "\nreturn target"
	local pugna, sven = {name = "npc_dota_pugna_automaton"}, {name = "npc_dota_sven_automaton"}
	assert(chunk(line, {prio_chase = {name = "npc_dota_pugna_nether_ward"}, target = sven, boss_tgt = sven}) == sven, "negative: another boss")
	assert(chunk(line, {prio_chase = {name = "npc_dota_pugna_nether_ward"}, target = pugna, boss_tgt = pugna}) == nil)
	assert(chunk(line, {prio_chase = {name = "npc_dota_lich_ice_spire"}, target = pugna, boss_tgt = pugna}) == pugna)
	assert(chunk(line, {target = pugna, boss_tgt = pugna}) == pugna)
end)

assert(#failed == 0, "\n" .. table.concat(failed, "\n"))
print("OK " .. count)
