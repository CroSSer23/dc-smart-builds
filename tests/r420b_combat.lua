local f = assert(io.open(assert(arg[1]), "rb"))
local src = f:read("a"):gsub("\r\n", "\n")
f:close()
local function span(first, last, from)
	local i = assert(src:find(first, from or 1, true), first)
	local j = assert(src:find(last, i + #first, true), last)
	return i, j
end
local function fragment(first, last, env, tail, head)
	local i, j = span(first, last)
	return assert(load((head or "") .. src:sub(i, j - 1) .. (tail or ""), "r420b", "t", setmetatable(env, {__index = _G})))()
end
local function whole(first, env)
	local i, j = span(first, "\nend\n")
	return assert(load(src:sub(i, j + 4), "r420b", "t", setmetatable(env, {__index = _G})))()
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
local function toggle(v) return {Get = function() return v end} end
local function loose(t)
	return setmetatable(t or {}, {__index = function() return no end})
end
local function vec(x, y) return {x = x, y = y, z = 0} end

local ULT, PASSIVE = {id = "ult", range = 600}, {id = "q"}
local POS = {hero = vec(0, 0), boss = vec(500, 0), far = vec(1400, 0)}

local function refresh_env(mana)
	local env = {
		fight = {order_mana = function() return mana or 1000 end, is_ab = yes,
			boss_available = function(u) return u ~= nil and u.ok == true end},
		Entities = {Contains = yes},
		NPC = {GetAbilityByIndex = function(_, i) if i == 0 then return PASSIVE elseif i == 5 then return ULT end end,
			GetMana = function() return mana or 1000 end, GetCastRangeBonus = zero, GetAttackRange = function() return 150 end, GetAttackRangeBonus = zero},
		Ability = {IsUltimate = function(ab) return ab == ULT end, GetLevel = function() return 1 end, IsHidden = no,
			IsActivated = yes, GetCooldown = function(ab) return ab == ULT and 60 or 0 end,
			GetManaCost = function(ab) return ab == ULT and 300 or 200 end,
			GetCastRange = function(ab) return ab.range or 0 end},
		Entity = {GetAbsOrigin = function(u) return POS[u] end},
		spell_user_enabled = yes, PILOT = {}, run = {encounter = "combat_7_clockwerk_automaton"},
		wants = function(o) return o == "DefeatBoss" end,
		spot = {},
	}
	env.fight.room_boss = function(name) return name == "npc_dota_clockwerk_automaton" end
	env.fight.stage_name = function(name) return name ~= nil and name:find("_automaton$") ~= nil end
	env.fight.live_target = yes
	env.fight.brawl = false
	env.fight.set_combo_boss = function(ctx)
		ctx.boss_fight, ctx.boss_u = true, nil
		for _, u in ipairs(ctx.units) do if u.ok then ctx.boss_u = u end end
	end
	local worth = fragment("function fight.refresh_followup(ctx, ab)", "function fight.boss_item(", env, "\nreturn refresh_worth")
	fragment("PILOT.spell_ok = spell_user_enabled", "function fight_step(", env)
	return worth, env
end

check("Refresher needs a follow-up ult the user allows", function()
	local worth = refresh_env()
	assert(worth("hero", "refresher", {hero = "hero", units = {}, allow_spell = yes}) == true, "control: allowed ult refused")
	assert(worth("hero", "refresher", {hero = "hero", units = {}, allow_spell = function(ab) return ab ~= ULT end, enabled = function(ab) return ab ~= ULT end}) == false,
		"Refresher spent while the follow-up ult is switched off in the spell list")
	assert(worth("hero", "refresher", {hero = "hero", units = {}, kiting = true, allow_spell = yes}) == true,
		"outside a boss fight kiting does not hold Refresher")
	local poor = refresh_env(400)
	assert(poor("hero", "refresher", {hero = "hero", units = {}, allow_spell = yes}) == false, "negative: no mana for the ult after Refresher")
end)

check("Refresher in a boss room needs a live boss in ult range", function()
	local worth, env = refresh_env()
	local ctx = {hero = "hero", units = {}, allow_spell = yes}
	env.spot.boss_context(ctx)
	assert(ctx.boss_fight == true and ctx.boss_u == nil, "fixture: boss room without a boss")
	assert(worth("hero", "refresher", ctx) == false, "Refresher spent in boss mode while the boss is missing")
	local boss = {name = "npc_dota_clockwerk_automaton", npc = "boss", x = 500, y = 0, ok = true}
	ctx = {hero = "hero", units = {boss}, allow_spell = yes}
	env.spot.boss_context(ctx)
	assert(ctx.boss_u == boss and ctx.refresh_boss, "boss context must carry the follow-up check")
	assert(worth("hero", "refresher", ctx) == true, "control: boss in ult range refused")
	ctx.kiting = true
	assert(worth("hero", "refresher", ctx) == false, "Refresher spent on a boss while kiting")
	local far = {name = "npc_dota_clockwerk_automaton", npc = "far", x = 1400, y = 0, ok = true}
	ctx = {hero = "hero", units = {far}, allow_spell = yes}
	env.spot.boss_context(ctx)
	assert(worth("hero", "refresher", ctx) == false, "Refresher spent with the boss outside ult range")
	ctx = {hero = "hero", units = {boss}, allow_spell = yes, free_window = 0}
	env.spot.boss_context(ctx)
	assert(worth("hero", "refresher", ctx) == false, "Refresher spent inside a dodge free window")
	boss.immune = true
	ctx = {hero = "hero", units = {boss}, allow_spell = yes}
	env.spot.boss_context(ctx)
	assert(worth("hero", "refresher", ctx) == false, "Refresher spent on a spell-immune boss")
end)

local function dodge_ctx(units, hp)
	local seen
	local env = {
		Entity = {IsAlive = yes, GetAbsOrigin = function() return vec(0, 0) end},
		NPC = loose({GetUnitName = function() return "npc_dota_hero_invoker" end}),
		fight = loose({engage_radius = {}, dist = d2, enemies = function() return units end,
			nearest = function(x, y, list)
				local best, pick = math.huge, nil
				for _, u in ipairs(list) do local d = d2(x, y, u.x, u.y) if d < best then best, pick = d, u end end
				return pick
			end,
			context = function(hero, list, focus, tag, push, attack)
				return {hero = hero, units = list, focus = focus, tag = tag, attack_units = attack, hp = hp}
			end,
			invoker_step = function(_, ctx) seen = ctx return "invoke" end}),
		shared = {}, run = {}, plates = {find_roshan = function() end}, size_up = function() end,
		now = function() return 10 end, hp_frac = function() return hp end, HERO_PLAN = {},
		hero_key = function() return "invoker" end, STATS = {read_difficulty = function() return 2 end},
		spot = {boss_context = function() end}, ext = {enabled = no}, TAG = "dc_selfplay",
		ui = setmetatable({}, {__index = function() return toggle(true) end}), spell_user_enabled = yes,
	}
	fragment("function fight.pick_focus(", "function fight_step(", env)
	local dodge = fragment("local function dodge_cast(hero)", "function sustain(hero)", env, "\nreturn dodge_cast")
	dodge("hero")
	return seen
end

local function ghost_walk(ctx)
	local env = {inv_is_invis = no, origin = function() return 0, 0 end, dist = d2,
		Entity = {GetAbsOrigin = function() return vec(0, 0) end}, NPC = {GetCastRangeBonus = zero},
		GameRules = {GetGameTime = function() return 10 end},
		fight = {nearest = function(x, y, list)
			local best, pick = math.huge, nil
			for _, u in ipairs(list) do local d = d2(x, y, u.x, u.y) if d < best then best, pick = d, u end end
			return pick
		end}}
	local i, j = span("local function inv_eval_cast(hero, canon, ab, ctx, do_cast)", "\nend\n")
	local eval = assert(load(src:sub(i, j + 4) .. "return inv_eval_cast", "r420b", "t", setmetatable(env, {__index = _G})))()
	return eval("hero", "invoker_ghost_walk", nil, ctx, false)
end

check("Invoker dodge ignores attack-only objects for Ghost Walk", function()
	local ward = {npc = "ward", name = "npc_dota_pugna_nether_ward", x = 300, y = 0, hp = 4, attack_only = true}
	local ctx = dodge_ctx({ward}, 0.25)
	assert(ctx, "fixture: dodge path never reached Invoker")
	for _, u in ipairs(ctx.units) do assert(not u.attack_only, "attack-only object in the dodge spell list") end
	assert(ctx.attack_units and #ctx.attack_units == 1, "the ward must stay priced for Nether Ward response")
	assert(ghost_walk(ctx) == false, "Ghost Walk triggered by a lone attack-only object at 300")
	local mob = {npc = "mob", name = "npc_dota_creep", x = 300, y = 0, hp = 200}
	ctx = dodge_ctx({ward, mob}, 0.25)
	assert(#ctx.units == 1 and ctx.units[1] == mob and ctx.focus == mob, "control: real enemy lost from the dodge list")
	assert(ghost_walk(ctx) == true, "control: Ghost Walk refused with a real enemy at 300 and 25% HP")
	ctx = dodge_ctx({mob}, 0.5)
	assert(ghost_walk(ctx) == false, "negative: Ghost Walk above 30% HP")
	local gone = {npc = "gone", x = 200, y = 0, hp = 50, visible = false}
	local decoy = {npc = "decoy", x = 250, y = 0, hp = 50, decoy = true}
	ctx = dodge_ctx({gone, decoy}, 0.2)
	assert(#ctx.units == 0 and ghost_walk(ctx) == false, "invisible or decoy units drove Ghost Walk")
end)

local function boss_world(room, objectives, opts)
	local S = {run_stage = room}
	local env = {
		_wc = {}, cur_frame = function() return 1 end, origin = function() return 0, 0 end, dist = d2,
		special = zero, has = no, INVULNERABLE = 1, OUT_OF_GAME = 2, UNTARGETABLE = 3,
		__require = function() return S end,
		Players = {GetLocal = function() return "player" end},
		Entity = {GetHealth = function() return 1000 end, GetMaxHealth = function() return 1000 end,
			GetAbsOrigin = function() return vec(0, 0) end, IsAlive = yes, IsDormant = no, IsEntity = yes},
		Entities = {Contains = yes},
		NPC = loose({GetMana = function() return 100 end, GetMaxMana = function() return 100 end,
			GetUnitName = function() return "" end, IsVisible = yes}),
		GameRules = {GetGameTime = function() return 10 end},
		Enum = {ModifierState = {}},
		spell_user_enabled = yes, PILOT = {}, spot = {},
		run = {encounter = room}, wants = function(o) return objectives[o] == true end,
	}
	env.fight = {engage_radius = {}, opt_on = no, ward_radius = function() return 600 end, brawl = false, DC_BOSS_NAMES = {}}
	whole("function fight.stage_name(name)", env)
	fragment("function fight.room_boss(name, room)", "function fight.boss_direct_damage(", env)
	local i = assert(src:find("function fight.engagement(ctx)", 1, true))
	local _, j = span("function fight.context(", "\nend\n", i)
	assert(load(src:sub(i, j + 4), "r420b", "t", setmetatable(env, {__index = _G})))()
	fragment("PILOT.spell_ok = spell_user_enabled", "function fight_step(", env)
	local mob = {npc = "mob", name = "npc_dota_creep_badguys_melee", x = 300, y = 0, hp = 300, big = true}
	local ctx = env.fight.context("hero", {mob}, mob, "dc_selfplay", false)
	ctx.exit_rush = opts and opts.exit_rush
	env.spot.boss_context(ctx)
	return ctx, env
end

check("Survive and exit rush keep boss mode off in an automaton room", function()
	local ctx = boss_world("combat_7_clockwerk_automaton", {Survive = true})
	assert(not ctx.boss_fight and ctx.boss_u == nil, "boss mode on during Survive with no reachable boss")
	ctx = boss_world("combat_7_clockwerk_automaton", {DefeatBoss = true}, {exit_rush = true})
	assert(not ctx.boss_fight, "boss mode on during an exit rush")
	ctx = boss_world("combat_7_clockwerk_automaton", {DefeatBoss = true})
	assert(ctx.boss_fight == true and ctx.boss_u == nil, "control: boss room with a pending boss objective")
	local env
	ctx, env = boss_world("combat_3_frogs", {})
	assert(not ctx.boss_fight, "negative: ordinary room")
	local plain = env.fight.context("hero", {}, nil, "dc_selfplay", false)
	assert(plain.boss_fight == nil, "a bare selfplay context must not decide boss mode before the exclusions")
end)

check("Arc Warden clone keeps boss gating", function()
	local calls = {}
	local S = {run = {encounter = "combat_7_clockwerk_automaton", objectives = {Survive = false}}}
	local env = {
		rd = {shared = S}, hb = {clone_micro_t = -99, summon_micro_t = -99, arc_warden_micro_clone = function(_, ctx) return ctx end},
		golem = {}, Players = {GetLocal = function() return "player" end},
		GameRules = {GetGameTime = function() return 10 end}, Entities = {Contains = yes},
		NPC = {GetUnitName = function() return "npc_dota_hero_arc_warden" end, GetMana = function() return 100 end, GetMaxMana = function() return 100 end},
		Entity = {GetAbsOrigin = function() return vec(0, 0) end, IsAlive = yes, GetHealth = function() return 100 end, GetMaxHealth = function() return 100 end},
		fight = {enemies = function() return {} end, pick_summon_focus = function() end, summon_ui = {enable = toggle(true)},
			context = function() return {} end,
			set_combo_boss = function(ctx, cached, objective, room) calls[#calls + 1] = {objective, room} ctx.boss_fight = true end},
	}
	env.fight.micro_summons = function(h, ctx) return env.hb.arc_warden_micro_clone(h, ctx) end
	fragment("\tfunction fight.micro_summons_tick(", "\nend\n", env)
	local ctx = env.fight.micro_summons_tick("hero", "dc_selfplay", false, nil, true, S.run, yes, yes)
	assert(#calls == 0 and not ctx.boss_fight, "clone boss mode during Survive")
	S.run.objectives = {DefeatBoss = false}
	env.hb.aw_tick_t = nil
	env.GameRules.GetGameTime = function() return 11 end
	ctx = env.fight.micro_summons_tick("hero", "dc_selfplay", false, nil, true, S.run, yes, yes)
	assert(#calls == 1 and calls[1][1] == true and calls[1][2] == "combat_7_clockwerk_automaton" and ctx.boss_fight,
		"clone lost boss mode with a pending boss objective")
	S.run.in_airlock = true
	env.GameRules.GetGameTime = function() return 12 end
	ctx = env.fight.micro_summons_tick("hero", "dc_selfplay", false, nil, true, S.run, yes, yes)
	assert(#calls == 1 and not ctx.boss_fight, "clone boss mode in the airlock")
end)

check("Forge Spirits get Pilot orders only while Self-Play runs", function()
	local function tick(sp)
		local orders = {}
		local spirit = "spirit"
		local env = {
			hb = {summon_micro_t = -99, summon_target = {}}, golem = {is = no, refresh = function() end, reset = function() end},
			GameRules = {GetGameTime = function() return 5 end}, Players = {GetLocal = function() return "player" end},
			Player = {GetPlayerID = zero, AttackTarget = function(_, u, target) orders[#orders + 1] = {u, target} return true end},
			Entity = {GetAbsOrigin = function(u) return u == spirit and vec(100, 0) or vec(0, 0) end, GetIndex = function(u) return u == spirit and 7 or 8 end},
			NPC = {GetUnitName = function(u) return u == spirit and "npc_dota_invoker_forged_spirit" or "npc_dota_hero_invoker" end, IsAttacking = no, IsIllusion = no},
			origin = function(u) return u == spirit and 100 or 0, 0 end, dist = d2, spear_victim = function() end,
			fight = {world = function() return {"hero", spirit} end, is_my_summon = function(_, u) return u == spirit end,
				enemies = function() return {{npc = "mob", x = 200, y = 0}} end, summon_ui = {enable = toggle(true), focus = toggle(0)},
				pick_summon_focus = function(_, _, list) return list[1] end, spear_focus = function() end},
		}
		fragment("\tfunction fight.micro_summons(hero, ctx)", "\tfunction fight.micro_summons_tick(", env)
		local i = assert(src:find("\tif not run.on or not in_mode() then", 1, true), "Self-Play gate")
		local first = src:find("fight.micro_summons_tick(hero, TAG", 1, true)
		local again = first and src:find("fight.micro_summons_tick(hero, TAG", first + 1, true)
		local owner_ok = first ~= nil and again == nil and first > i and not src:find("function minions.OnUpdate", 1, true)
		if sp and owner_ok then env.fight.micro_summons("hero", {player = "player", units = {}, tag = "dc_selfplay"}) end
		return orders, owner_ok
	end
	local off, owner_ok = tick(false)
	assert(#off == 0 and owner_ok, "Pilot ordered summons with Self-Play off; the summons controller only runs inside Self-Play")
	local on = tick(true)
	assert(#on == 1 and on[1][1] == "spirit" and on[1][2] == "mob", "control: Self-Play on must command Forge Spirits")
end)

check("Forge Spirits: the real Self-Play gate stops the summon tick, and the brain call sits in fight_step only", function()
	local function run_update(on, mode)
		local orders, ticks = {}, 0
		local spirit = "spirit"
		local fight = {world = function() return {"hero", spirit} end, is_my_summon = function(_, u) return u == spirit end,
			enemies = function() return {{npc = "mob", x = 200, y = 0}} end, summon_ui = {enable = toggle(true), focus = toggle(0)},
			pick_summon_focus = function(_, _, list) return list[1] end, spear_focus = function() end}
		local env = {
			hb = {summon_micro_t = -99, summon_target = {}}, golem = {is = no, refresh = function() end, reset = function() end, pulse = function() end},
			GameRules = {GetGameTime = function() return 5 end}, Players = {GetLocal = function() return "player" end},
			Player = {GetPlayerID = zero, AttackTarget = function(_, u, target) orders[#orders + 1] = {u, target} return true end},
			Entity = {GetAbsOrigin = function(u) return u == spirit and vec(100, 0) or vec(0, 0) end, GetIndex = function(u) return u == spirit and 7 or 8 end,
				IsAlive = yes, GetHealth = function() return 900 end, GetMaxHealth = function() return 1000 end},
			NPC = {GetUnitName = function(u) return u == spirit and "npc_dota_invoker_forged_spirit" or "npc_dota_hero_invoker" end, IsAttacking = no, IsIllusion = no,
				GetMana = function() return 100 end, GetMaxMana = function() return 100 end},
			origin = function(u) return u == spirit and 100 or 0, 0 end, dist = d2, spear_victim = function() end, rd = {shared = {}},
			fight = fight,
		}
		fragment("\tfunction fight.micro_summons(hero, ctx)", "\tfunction fight.micro_summons_tick(", env)
		fragment("\tfunction fight.micro_summons_tick(", "\n\tend\n", env, "\n\tend\n")
		local real_tick = fight.micro_summons_tick
		fight.micro_summons_tick = function(...) ticks = ticks + 1 return real_tick(...) end
		local uenv = {run = {on = on}, in_mode = function() return mode end, fight = fight, plates = {interact = {cancel = function() end}},
			ext = {release_dodge = function() end, chg_dodger = function() end}, set_task = function() end,
			combo_held = no, ui = {fight = toggle(true), items = toggle(true)}, shared = {}, TAG = "dc_selfplay", PILOT = {}}
		local i = assert(src:find("\tif not run.on or not in_mode() then", 1, true))
		local j = assert(src:find("\tlocal hero = Heroes.GetLocal()", i, true))
		local a = assert(src:find("\tif not combo_held() and ui.fight:Get() and not run.in_airlock then\n\t\tfight.micro_summons_tick(", 1, true), "summon tick call")
		local b = assert(src:find("\text.pt_tick(hero)", a, true))
		local body = "return function()\n" .. src:sub(i, j - 1) .. "\tlocal hero = 'hero'\n" .. src:sub(a, b - 1) .. "end\n"
		assert(load(body, "gate", "t", setmetatable(uenv, {__index = _G})))()()
		return orders, ticks
	end
	local o, n = run_update(false, true)
	assert(#o == 0 and n == 0, "Self-Play paused still ticked summons")
	o, n = run_update(true, false)
	assert(#o == 0 and n == 0, "outside the Dark Carnival mode the summon tick ran")
	o, n = run_update(true, true)
	assert(n == 1 and #o == 1 and o[1][1] == "spirit" and o[1][2] == "mob", "control: Self-Play on must command Forge Spirits")
	local fs = assert(src:find("\nfunction fight_step(hero, units, on_the_move, no_attack, opts)", 1, true), "fight_step")
	local fe = assert(src:find("\nend\n", fs + 10, true))
	local calls, inside = 0, 0
	local k = src:find("fight.micro_summons(hero, ctx)", 1, true)
	while k do
		if src:sub(k - 9, k - 1) ~= "function " then
			calls = calls + 1
			if k > fs and k < fe then inside = inside + 1 end
		end
		k = src:find("fight.micro_summons(hero, ctx)", k + 1, true)
	end
	assert(calls == 2 and inside == 1, "micro_summons call sites " .. calls .. "/" .. inside)
	assert(src:find("\nlocal fight_step\n", 1, true) or src:find("local fight_step,", 1, true) or src:find(", fight_step\n", 1, true), "fight_step is not a selfplay-local")
	assert(not src:find("minions[^\n]*fight_step") and not src:find("fight_step[^\n]*minions"), "fight_step reachable from team/minions")
end)

if #failed > 0 then error(#failed .. " failed:\n" .. table.concat(failed, "\n")) end
print("r420b combat: refresher follow-up, boss refresher range, Invoker dodge filter, boss exclusions, AW clone gating, Forge Spirits gating OK")
