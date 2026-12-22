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
	return assert(load((head or "") .. src:sub(i, j - 1) .. (tail or ""), "final", "t", setmetatable(env, {__index = _G})))()
end
local function between(first, last)
	local i, j = span(first, last)
	return src:sub(i + #first, j - 1)
end
local function expr(code, env)
	return assert(load("return " .. code, "expr", "t", setmetatable(env, {__index = _G})))()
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
local function has(flags, bit) return flags % (bit * 2) >= bit end

check("boss stage drops far adds after the first 12 s", function()
	local boss, near, far = {big = true, x = 2600, y = 0}, {x = 300, y = 0}, {x = 2000, y = 0}
	local out = fragment("		if is_boss_stage and not is_brawl and #raw_units > 0", "		if is_boss_stage and live_boss and not is_brawl", {
		is_boss_stage = true, is_brawl = false, raw_units = {boss, near, far}, now = function() return 30 end,
		run = {stage_start_at = 0}, pos = {x = 0, y = 0}, fight = {dist = d2}, spot = {is_boss_unit = no},
	}, "\nreturn raw_units")
	assert(#out == 2 and out[1] == boss and out[2] == near, "kept " .. #out)
end)

check("Spark Wraith on a still boss prefers the attack", function()
	local fight = {has_relic = no, has_scepter = no, volley_target = yes}
	local boss = {npc = {}, hp = 1e6, boss_state = {}, vx = 0, vy = 0}
	local specials = {spark_damage_base = 50, second_wraith_damage_pct = 0}
	fragment("function fight.boss_direct_damage(", "function fight.boss_spell_ok(", {
		fight = fight, has = has, B_POINT = 4, special = function(_, keys) return specials[keys[1]] or 0 end,
		Ability = {GetName = function() return "arc_warden_spark_wraith_dc" end, GetBehavior = function() return 4 end},
		NPC = {IsRunning = no, IsChannellingAbility = no, GetCurrentLevel = function() return 20 end, GetArmorDamageMultiplier = function() return 1 end,
			HasState = no, GetAttackRange = function() return 600 end, GetAttackRangeBonus = zero, GetSecondsPerAttack = function() return 1 end,
			GetMinDamage = function() return 400 end, GetBonusDamage = function() return 200 end, GetBaseSpellAmp = zero},
		Entity = {GetAbsOrigin = function(e) return e == "hero" and {x = 0, y = 0} or {x = 300, y = 0} end, GetHealth = function() return 1e6 end},
		Enum = {ModifierState = {}},
	})
	local ctx = {boss_uptime = true, caster = false, units = {boss}, hp = 0.9, hero = "hero", boss_u = boss, focus = boss, next_attack_in = 0}
	assert(fight.attack_preferred(ctx, {}, "arc_warden_spark_wraith", 0.3) == true, "spark wraith ignored")
	boss.closing = true
	assert(fight.attack_preferred(ctx, {}, "arc_warden_spark_wraith", 0.3) == false)
end)

check("hero brain is not muted for 0.3 s after a dodge", function()
	local cond = between("	if not largo_in_song and not is_invoker and not is_bex", " then\n	local hb_fired")
	assert(expr("not largo_in_song and not is_invoker and not is_bex" .. cond,
		{largo_in_song = false, is_invoker = false, is_bex = false, now = function() return 10 end, shared = {dodge_until = 9.9}}) == true)
end)

check("Cogliacci transition keeps the boss room for combo context", function()
	local got = "unset"
	local spot = {boss = "boss"}
	local run = {encounter = "", last_combat_room = "combat_16_cogliacci_transformed"}
	fragment("function spot.boss_context(ctx, uptime, remaining)", "function fight_step(", {
		spot = spot, run = run, wants = no, fight = {brawl = false, set_combo_boss = function(_, _, _, room) got = room end},
	})
	spot.boss_context({})
	assert(got == "combat_16_cogliacci_transformed", "room " .. tostring(got))
	run.last_combat_room = "combat_3_frogs"
	spot.boss_context({})
	assert(got == "", "only Cogliacci rooms carry over")
end)

check("room change records the last combat room", function()
	local env = {run = {encounter = "combat_15_cogliacci"}, prev_enc = "", fight = {}}
	fragment("	if run.encounter ~= prev_enc then\n		fight.void_phase = nil\n", "		run.jr_room(prev_enc, run.encounter)", env, "end")
	assert(env.run.last_combat_room == "combat_15_cogliacci")
	env.run.encounter, env.prev_enc = "", "combat_15_cogliacci"
	fragment("	if run.encounter ~= prev_enc then\n		fight.void_phase = nil\n", "		run.jr_room(prev_enc, run.encounter)", env, "end")
	assert(env.run.last_combat_room == "combat_15_cogliacci")
end)

check("game end clears unpin timer, team goal and last room", function()
	local run = {cm_unpin_after = 900, team_goal = {}, last_combat_room = "combat_15_cogliacci", hand = {}}
	fragment("	run.guard_zone, run.frontline, run.manual_until, run.hand = nil, false, nil, nil\n", "	if run.jr_room then pcall(run.jr_room", {run = run, shared = {}})
	assert(run.cm_unpin_after == nil and run.team_goal == nil and run.last_combat_room == nil and run.hand == nil)
end)

check("CM unpin survives a clock restart", function()
	local cond = between('		if boxed and (NPC.GetUnitName(hero) or ""):find("crystal_maiden", 1, true)', " then\n			run.cm_unpin_after = t + 0.18")
	local env = {boxed = true, t = 5, run = {cm_unpin_after = 900, next_order = 0}, shared = {}, hx = 0, hy = 0,
		spot = {point_hazard = zero, active = false}, fight = {busy = no}}
	assert(expr("true" .. cond, env) == true, "stale unpin timer blocks CM")
	env.run.cm_unpin_after = 5.5
	assert(expr("true" .. cond, env) == false, "fresh unpin timer ignored")
end)

check("solo boss uptime needs a safe boss and no tether or hazard", function()
	local tether, safe, haz = false, true, 0
	local function solo()
		return fragment("		local snap = snap_physical and target ~= nil", "		return fight_step(hero, units, mv, true, {kiting = mv", {
			snap_physical = false, target = {}, hp = 0.9, exit_rush = false, kiting_now = false, trapped = false, is_tethered = tether, shared = {}, run = {},
			spot = {active = false, point_hazard = function() return haz end}, now = zero, hx = 0, hy = 0, units = {{}}, pos = {x = 0, y = 0},
			ranged = true, hero = "hero", ext = {boss_attack_safe = function() return safe end},
			Enum = {ModifierState = {MODIFIER_STATE_TETHERED = 7}}, NPC = {HasState = function(_, s) return s == 7 and tether end},
		}, "\nreturn solo")
	end
	assert(solo() == true)
	tether = true
	assert(not solo(), "tethered")
	tether, safe = false, false
	assert(not solo(), "boss unsafe")
	safe, haz = true, 0.9
	assert(not solo(), "hazard")
end)

local function boss_pick(units)
	return fragment("	local boss_tgt, boss_chase, target_ir = nil, nil, target", "	local cog_add", {
		target = nil, units = units, hx = 0, hy = 0, ranged = false, range = 150, hp = 0.9,
		fight = {dist = d2}, PILOT = {visible = yes}, spot = {is_boss_unit = yes},
	}, "\nreturn boss_tgt")
end
check("boss target is the closest boss, enraged reach first", function()
	local a, b = {big = true, x = 900, y = 0}, {big = true, x = 400, y = 0}
	assert(boss_pick({a, b}) == b, "first boss picked over the closest")
	a.x, a.boss_state = 450, {enraged = true, extra_r = 500}
	b.x = 300
	assert(boss_pick({a, b}) == a, "enraged boss in reach not preferred")
end)

check("non-boss melee reach is capped when counting adjacent", function()
	local out = fragment("	local adjacent = 0\n", "	local tank = not ranged", {
		units = {{reach = 600, threat = 1, x = 400, y = 0}, {reach = 150, threat = 2, x = 100, y = 0}},
		hx = 0, hy = 0, fight = {dist = d2}, ranged = false, boss_fight_mode = false,
	}, "\nreturn adjacent")
	assert(out == 2, "adjacent " .. tostring(out))
end)

check("ranged hero keeps Rage flank distance from a melee boss", function()
	local function stop_for(nearest, d)
		return fragment('		local margin = (nearest.name or ""):find("cogliacci", 1, true)', "		local nvec = Vector(nearest.x", {
			nearest = nearest, d = d, ranged = true, boss_fight_mode = true, range = 350, t = 1, hero = "hero",
			spot = {hold_in_range = function() return "held" end}, run = {},
		}, "\nreturn stop")
	end
	assert(stop_for({hull = 48, boss_prof = {style = "melee"}, rage_flank = true}, 900) == 402)
	assert(stop_for({hull = 48, boss_prof = {style = "melee"}, boss_state = {enraged = true, extra_r = 500}}, 520) == "held")
end)

check("Harpoon treats burn fields as fields", function()
	assert(fragment('	local field = h.sh=="zone"', "	if not field and (eta", {h = {burn = true}}, "\nreturn field"))
end)

check("final shop finishes a started craft at mult 0.60", function()
	local cond = between("				if (o.pinned or started) and not B.route_blocked(shop.strategy, o, shop.counts) and not curse_bad and ", " then\n					local need_gold")
	local env = {o = {mult = 0.65}, started = true, curse_bad = false, final_s = true}
	assert(expr(cond, env), "started craft skipped in final shop")
	env.final_s = false
	assert(not expr(cond, env))
end)

check("group conflict never unpins a started craft or achievement piece", function()
	local code = between("				local conflict = ", "\n				local hard_invalid")
	local env = {bot_pin = true, want_pin = false, group = "g", reserved = {g = true}, m = {started_craft = true}}
	assert(not expr(code, env), "started craft unpinned")
	env.m = {ach_keep = true}
	assert(not expr(code, env), "achievement piece unpinned")
	env.m = {}
	assert(expr(code, env))
end)

check("CM crosses the open door with its own depart", function()
	local calls, walked = {}, nil
	local through = {x = 50, y = 0}
	local r = fragment("\t\tif route.phase == \"cross\" then", "\t\tlocal exit_wp = waypoint(pos, through_pt)", {
		dist_exit = 250, hero = "hero", pos = {x = 0, y = 0}, through_pt = through, t_now = 3, roshan_pos = nil, shared = {},
		route = {phase = "cross", step = 0, depth = -40}, set_task = function() end, skip_door_clip = false,
		run = {_is_cm = true}, carrying_crystal = no, walk_to = function(p) walked = p end, move_to = function(p) walked = p end,
		plates = {door_side_step = no, clear_line_wide = yes,
			cm_depart = function(...) calls[#calls + 1] = {...} return true end},
	}, "\nreturn 'fell'")
	assert(r == true and #calls == 1 and calls[1][2] == through and calls[1][7] == true and walked == nil, "cm_depart not used")
end)

check("config id ignores menu language, stale keys, binds and Shop Debug", function()
	local P = "Miscellaneous/Other/Dark Carnival/"
	local gui = ""
	local json = {
		decode = function(_, s)
			local lua = s:gsub("%[", "{"):gsub("%]", "}"):gsub('("[^"]*")%s*:', "[%1]=")
			return assert(load("return " .. lua, "json", "t", {}))()
		end,
		encode = function(_, v) return tostring(v) end,
	}
	local sh = {}
	fragment("function shared.hash32(", "return shared\nend", {shared = sh})
	local menu = {}
	local env = {
		cfg_label = {Get = function() return "" end}, cfg_logged = {}, cfg_parts = {}, menu = menu, json = json, shared = sh,
		Engine = {GetCheatDirectory = function() return "C:\\u\\" end},
		io = {open = function() return {read = function() return gui end, close = yes} end},
		Log = {Write = function() end},
	}
	local cfg_print = fragment("local CFG_PRIVATE = {", 'local status = group:Find("Run summary")', env, "\nreturn cfg_print")
	local function id(lang, list)
		menu.main, menu.shop = lang == "ru" and "Главная" or "Autoplay", lang == "ru" and "Лавка" or "Shop"
		local out = {}
		for k, v in pairs(list) do out[#out + 1] = '"' .. P .. k .. '": ' .. v end
		table.sort(out)
		gui, env.cfg_text = "{" .. table.concat(out, ", ") .. "}", nil
		local r = cfg_print()
		return r.id, r.n
	end
	local ru, n = id("ru", {["Главная/Pilot/X"] = "true", ["Лавка/Shop Debug/Y"] = "true", ["Главная/Dodger/Dodger Key"] = "5"})
	local en = id("en", {["Autoplay/Pilot/X"] = "true", ["Главная/Pilot/X"] = "false", ["Shop/Shop Debug/Y"] = "false", ["Autoplay/Dodger/Dodger Key"] = "9"})
	assert(n == 1 and ru == en, "ids " .. tostring(ru) .. " " .. tostring(en) .. " n=" .. tostring(n))
	assert(id("en", {["Autoplay/Pilot/X"] = "false"}) ~= en, "value change must change id")
end)

check("one aid target helper, rooted check without the enum", function()
	assert(not src:find("function hb.aid(", 1, true), "second aid helper still present")
	local hb = {enemies_in = zero}
	local me, ally = {x = 0, y = 0, hp = 1}, {x = 300, y = 0, hp = 0.3}
	fragment("function hb.aw_aid_target(", "function hb.aw_cast_flux(", {
		hb = hb, fight = {brawl = false, heroes = function() return {me, ally} end}, dist = d2,
		origin = function(u) return u.x, u.y end, rd = {}, OUT_OF_GAME = 1, HEXED = 2, SILENCED = 3,
		Entities = {Contains = yes},
		Entity = {IsAlive = yes, IsDormant = no, GetTeamNum = function() return 2 end, GetHealth = function(u) return u.hp * 100 end, GetMaxHealth = function() return 100 end},
		NPC = {IsIllusion = no, IsStunned = no, HasState = function(_, s) assert(s ~= nil, "nil modifier state") return false end},
	})
	assert(hb.aw_aid_target(me, {units = {}}, 600, 0.5, true) == ally)
end)

check("stage boss fight ignores the push goal", function()
	local calls = {}
	local function V(x, y) return setmetatable({x = x, y = y}, {__sub = function(a, b) local dx, dy = a.x - b.x, a.y - b.y return {Length2D = function() return math.sqrt(dx * dx + dy * dy) end} end}) end
	fragment("		if #units > 0 and (has_reach or not is_boss_stage) then", "		else\n			run.combat_since = nil", {
		units = {{}}, has_reach = true, is_boss_stage = true, is_brawl = false, exit_priority = false, spot = {active = false, is_stage_boss = yes},
		run = {survive_boss = false}, wants = function(n) return n == "DefeatBoss" end, live_boss = nil, pos = V(0, 0), push_goal = V(2000, 0),
		hero = "hero", now = zero, waypoint = function(_, g) return g end, combat_step = function(...) calls[#calls + 1] = select("#", ...) return true end,
	}, "\n		end\nreturn 'none'")
	assert(#calls == 1 and calls[1] == 2, "boss stage walked to the push goal")
end)

check("Largo takes the healer role", function()
	local team = {SUPPORT_MIN = 10}
	local largo, dazzle, axe = {idx = 1, n = "npc_dota_hero_largo_dc"}, {idx = 2, n = "npc_dota_hero_dazzle"}, {idx = 3, n = "npc_dota_hero_axe"}
	local scores = {dazzle = {SUPPORT_HEAL = 90}, axe = {TANK_AURA = 90}}
	local env = {
		team = team, _role_cache = {}, is_teammate = yes, all_heroes = function() return {largo, dazzle, axe} end,
		Entities = {Contains = yes}, Entity = {IsEntity = yes, GetTeamNum = function() return 2 end, GetIndex = function(e) return e.idx end, GetMaxHealth = function() return 1000 end},
		NPC = {GetUnitName = function(e) return e.n end, IsRanged = function(e) return e ~= axe end}, GlobalVars = {GetFrameCount = function() return 1 end},
	}
	env.norm_hero_name = fragment("local function norm_hero_name(hero_or_name)", "team.hero_key = norm_hero_name", env, "\nreturn norm_hero_name")
	assert(env.norm_hero_name("npc_dota_hero_largo_dc") == "largo")
	team.role_score = function(k, role) return (scores[k] or {})[role] or 0 end
	fragment("function team.roles(hero)", "function team.formation(hero, units)", env)
	local _, _, by_role = team.roles(axe)
	assert(by_role.SUPPORT_HEAL == largo, "healer role went elsewhere")
end)

check("instant brain cast under boss uptime keeps the swing", function()
	local rest = between("		if hb_inst and (", "\n")
	local r = assert(load("if hb_inst and (" .. rest .. "\nreturn 'go'", "inst", "t", setmetatable({hb_inst = true, on_the_move = false, opts = {boss_uptime = true}}, {__index = _G})))()
	assert(r == false, "boss uptime instant cast fell through")
end)

check("flag 128 spells are not instant no-target casts", function()
	local code = between("			local instant_nt = ", "\n")
	assert(expr(code, {cp = 0, flags = 2 + 128, has_flag = function(f, b) return f & b ~= 0 end, NO_TARGET = 2}) == false)
	assert(expr(code, {cp = 0, flags = 2, has_flag = function(f, b) return f & b ~= 0 end, NO_TARGET = 2}) == true)
end)

check("escape casts skip Solar Guardian", function()
	local code = between("\n	ctx.skip_solar = ", "\n")
	assert(expr(code, {opts = {breakout = true}}) == true)
	assert(expr(code, {opts = {}}) == false)
end)

check("live Duel holds the focus", function()
	local tasks = {}
	local env = {fight = {lc_duel_live = yes, lc_duel = {npc = "duelist"}}, ext = {formation_focus = no}, hero = "hero", t = 1, exit_rush = false, shared = {},
		spot = {active = false}, run = {}, set_task = function(a, b) tasks[#tasks + 1] = b end}
	local r = fragment("	if fight.lc_duel_live(hero, t) and not (exit_rush", "	local finish = not (goal", env, "\nreturn 'none'")
	assert(r == true and env.run.focus == "duelist" and tasks[1] == "duel")
	env.exit_rush = true
	assert(fragment("	if fight.lc_duel_live(hero, t) and not (exit_rush", "	local finish = not (goal", env, "\nreturn 'none'") == "none")
end)

check("objects and caster bosses do not count as close melee", function()
	local out = fragment("	local close_melee = 0\n", "	if run.body_trapped_pos and", {
		units = {{prio_destroy = 5, reach = 150, threat = 1, x = 50, y = 0}, {caster_boss = true, reach = 150, threat = 1, x = 50, y = 0},
			{reach = 150, threat = 2, x = 50, y = 0}},
		hx = 0, hy = 0, fight = {dist = d2},
	}, "\nreturn close_melee")
	assert(out == 2, "close_melee " .. tostring(out))
end)

assert(#failed == 0, "\n" .. table.concat(failed, "\n"))
print("r153 final OK")
