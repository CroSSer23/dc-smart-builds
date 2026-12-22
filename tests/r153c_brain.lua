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
	return assert(load((head or "") .. src:sub(i, j - 1) .. (tail or ""), "r153c", "t", setmetatable(env, {__index = _G})))()
end
local failed = {}
local function check(name, fn)
	local ok, err = pcall(fn)
	if not ok then failed[#failed + 1] = name .. ": " .. tostring(err) end
end
local function yes() return true end
local function no() return false end
local function zero() return 0 end
local function loose(t)
	return setmetatable(t or {}, {__index = function() return no end})
end
local function toggle(v) return {Get = function() return v end} end
local function vec(x, y)
	return setmetatable({x = x, y = y, z = 0}, {__sub = function(a, b) return vec(a.x - b.x, a.y - b.y) end,
		__index = {Length2D = function(s) return math.sqrt(s.x * s.x + s.y * s.y) end}})
end
local MS = {MODIFIER_STATE_COMMAND_RESTRICTED = 1, MODIFIER_STATE_FEARED = 2, MODIFIER_STATE_TAUNTED = 3,
	MODIFIER_STATE_MUTED = 4, MODIFIER_STATE_DISARMED = 5}

local function selfplay_ext(env)
	local ext = env.ext
	pcall(fragment, "function ext.control_locked(hero)", "function shared.box_items_allowed(t)", env)
	pcall(fragment, "function spot.cog_room()", "function spot.publish_boss(t)", env)
	pcall(fragment, "function shared.box_items_allowed(t)", "function ext.reactive_tick(", env)
	pcall(fragment, "function ext.reactive_tick(", "ext.DIFF_TABLE = {", env)
	return ext
end

local function brain_env(o)
	local log = {}
	local hero = "hero"
	local env = {
		hero = hero, t = 10, yld = false, cog_after = false, TAG = "dc_selfplay", spell_user_enabled = yes,
		run = {encounter = o.encounter or "combat_3_jugg", next_order = 0, on = true}, shared = {run_stage = o.encounter or "combat_3_jugg"},
		spot = {active = false}, PILOT = {}, STATS = {read_difficulty = function() return 1 end},
		ui = setmetatable({}, {__index = function() return toggle(true) end}),
		fight = loose({brawl = false, reactive_defense_tick = function(_, _, _, ro) log[#log + 1] = "rd" log.ro = ro return o.rd_hit == true end,
			guard_step = function() log[#log + 1] = "guard" return o.guard == true end}),
		set_task = function(task, why) log.task, log.why = task, why end,
		order = function() return true end, ORDER = {}, dodge_cast = function() log[#log + 1] = "cast" end,
		wants = no, backstage_open = no, combo_held = no, hp_frac = function() return 1 end, plates = {exit_dodge_ctx = function() end},
		Entity = {IsEntity = no, IsAlive = yes, GetAbsOrigin = function() return vec(0, 0) end,
			GetHealth = function() return 1000 end, GetMaxHealth = function() return 1000 end},
		NPC = {IsStunned = function() return o.stunned == true end, HasState = no, IsRunning = function() return o.running == true end,
			GetAttackRange = function() return 150 end, GetAttackRangeBonus = zero},
		Enum = {ModifierState = MS},
	}
	env.ext = loose({custom_live = true, enabled = yes})
	env.dd = {tick = function() log[#log + 1] = "dd" return o.took == true end, last_reason = o.reason or "clear", issued_step = false}
	env.run._dodger, env.run._dctx = env.dd, {}
	env.dctx = env.run._dctx
	selfplay_ext(env)
	if not rawget(env.ext, "control_locked") then env.ext.control_locked = function(h) return env.NPC.IsStunned(h) end end
	return env, log
end

check("control lock holds the brain while the dodger reports disabled", function()
	local env, log = brain_env({stunned = true, reason = "disabled"})
	local out = fragment("\t\t\tlocal took = dd.tick(hero, dctx)\n", "\t\tend\n\t\text.port_clock(t)", env, "return 'go'\nend", "return function()\n")()
	assert(out == nil, "brain fell through: " .. tostring(out))
	assert(log.task == "dodge" and log.why == "control" and env.run.next_think == 10 and env.run.swing == nil, "control hold state")
end)

check("negative: free hero with disabled reason is not held", function()
	local env = brain_env({stunned = false, reason = "disabled"})
	local out = fragment("\t\t\tlocal took = dd.tick(hero, dctx)\n", "\t\tend\n\t\text.port_clock(t)", env, "return 'go'\nend", "return function()\n")()
	assert(out == "go", "held without a lock")
end)

check("guard item runs after a dodge step hold instead of the dodge cast", function()
	local env, log = brain_env({took = true, running = true, guard = true, reason = "projectile"})
	env.run.next_dodge_cast, env.run._was_dc_dodge = 0, true
	fragment("\t\t\tlocal took = dd.tick(hero, dctx)\n", "\t\tend\n\t\text.port_clock(t)", env, "return 'go'\nend", "return function()\n")()
	local seen = table.concat(log, ",")
	assert(seen:find("guard", 1, true) and not seen:find("cast", 1, true), "order " .. seen)
	assert(math.abs(env.run.next_dodge_cast - 10.16) < 1e-9, "next_dodge_cast " .. tostring(env.run.next_dodge_cast))
end)

check("negative: no guard item falls back to the dodge cast", function()
	local env, log = brain_env({took = true, running = true, guard = false, reason = "projectile"})
	env.run.next_dodge_cast, env.run._was_dc_dodge = 0, true
	fragment("\t\t\tlocal took = dd.tick(hero, dctx)\n", "\t\tend\n\t\text.port_clock(t)", env, "return 'go'\nend", "return function()\n")()
	assert(table.concat(log, ","):find("cast", 1, true), "dodge cast skipped")
end)

check("fight.guard_step reuses rd.guard_step and its self gates", function()
	local calls = {}
	local env = {rd = {scan_inv = function() return "inv" end, guard_step = function(h, inv, units, t, push, tag) calls[#calls + 1] = {inv, units, t, push, tag} return true end},
		fight = {busy = no, enemies = function(_, _, r) return {radius = r} end},
		NPC = {IsStunned = no, HasState = no}, Entity = {GetAbsOrigin = function() return vec(0, 0) end},
		MUTED = 1, HEXED = 2, INVULNERABLE = 3, OUT_OF_GAME = 4}
	fragment("function fight.guard_step(hero, t, tag, push)", "function rd.sample(", env)
	assert(env.fight.guard_step("hero", 5, "tag", true) == true and calls[1][1] == "inv" and calls[1][2].radius == 1150 and calls[1][4] == true)
	env.NPC.IsStunned = yes
	assert(env.fight.guard_step("hero", 5, "tag", true) == false and #calls == 1, "stunned hero guarded")
end)

local function grapple_env(busy)
	local env = {D = {yield_manual = no}, __require = function() return {busy = function() return busy end, cancel = function() end} end}
	return env
end

check("dodger holds while a grapple or harpoon escape is in flight", function()
	local env = grapple_env(true)
	local out = fragment("\tif D.yield_manual(hero, ctx, def) then", "\tif def.manual_roshan and D.commit", env, "return 'go'\nend", "return function(hero, ctx, def)\n")("hero", {}, {gt = 1})
	assert(out == true and env.D.active == true and env.D.state == "escape", "grapple not held: " .. tostring(out))
end)

check("negative: no grapple lets the dodger plan", function()
	local env = grapple_env(false)
	local out = fragment("\tif D.yield_manual(hero, ctx, def) then", "\tif def.manual_roshan and D.commit", env, "return 'go'\nend", "return function(hero, ctx, def)\n")("hero", {}, {gt = 1})
	assert(out == "go")
end)

local function spotlight_env(hp)
	local cast = {}
	local env = {t = 20, hero = "hero", point = 0.3, TAG = "dc_selfplay", run = {}, shared = {},
		hit = {npc = "boss"}, set_task = function() end, ORDER = {}, face_time = zero,
		ui = {items = toggle(true)}, hp_frac = function() return hp end, log = function() end,
		Enum = {ModifierState = MS},
		NPC = {HasModifier = no, IsStunned = no, HasState = no, GetItem = function() return "satanic" end, GetMana = function() return 500 end},
		Ability = {IsCastable = yes, CastNoTarget = function(it) cast[#cast + 1] = it return true end}}
	env.ext = {enabled = yes, in_main_slots = yes}
	env.order = function(_, target) env.ext.last_cmd = {target = target, t = env.t} return true, nil, false end
	env.ext.swing_order = function(_, npc) return env.order(nil, npc) end
	env.ext.swing_note = function() end
	pcall(fragment, "function ext.satanic_step(hero, t, target)", "function ext.jam_breakout(", env)
	return env, cast
end

check("spotlight attack on a hurt hero pairs Satanic", function()
	local env, cast = spotlight_env(0.5)
	fragment("\t\tif hit then\n\t\t\tset_task(\"fight\")\n", "\t\tif dd.recentering then", env, "return 'go'\nend", "return function()\n")()
	assert(cast[1] == "satanic", "no lifesteal cast")
end)

check("negative: healthy hero in spotlight keeps Satanic", function()
	local env, cast = spotlight_env(0.9)
	fragment("\t\tif hit then\n\t\t\tset_task(\"fight\")\n", "\t\tif dd.recentering then", env, "return 'go'\nend", "return function()\n")()
	assert(#cast == 0)
end)

local function box_env(stage, d)
	local cast = {}
	local box = "box"
	local pos = {hero = vec(0, 0), box = vec(d, 0)}
	local env = {MUTED = 1, HEXED = 2, INVULNERABLE = 3, OUT_OF_GAME = 4, log = function() end,
		rd = {shared = {run_stage = stage}, item_ready = function() return true, 8 end,
			cast_item = function(_, it, beh, target) cast[#cast + 1] = {it, target} return true end},
		Entity = {IsAlive = yes, IsDormant = no, GetIndex = function(u) return u == box and 7 or 1 end,
			GetAbsOrigin = function(u) return pos[u] end, GetTeamNum = function() return 2 end},
		NPC = {HasModifier = no, IsStunned = no, HasState = no, IsChannellingAbility = no, IsIllusion = no, GetModifiers = function() return {} end,
			GetUnitName = function(u) return u == box and "npc_dota_cogliacci_summon_box" or "hero" end,
			GetItemByIndex = function(_, slot) return slot == 0 and "eul" or nil end, GetMana = function() return 500 end},
		Ability = {GetName = function(it) return it == "eul" and "item_cyclone" or "" end},
		NPCs = {InRadius = function() return {box} end}, Heroes = {InRadius = function() return {} end},
		Enum = {ModifierState = MS, TeamType = {TEAM_ENEMY = 1, TEAM_FRIEND = 2}}}
	env.fight = {}
	fragment("\nrd.box = {samples = {}}\n", "function rd.shukuchi_ready(", env)
	return env, cast
end

check("Cogliacci box in reach lifts the hero with Eul's", function()
	local env, cast = box_env("combat_15_cogliacci", 150)
	assert(env.fight.box_self_save("hero", 30, true, "tag", true) == true, "no box save")
	assert(cast[1] and cast[1][1] == "eul" and cast[1][2] == "hero" and env.rd.shared.cyclone_until == 30.15)
	assert(env.fight.box_self_save("hero", 30.05, true, "tag", true) == true and #cast == 1, "pending save recast")
end)

check("negative: box save stays off when not allowed or outside Cogliacci", function()
	local env, cast = box_env("combat_15_cogliacci", 150)
	assert(env.fight.box_self_save("hero", 30, false, "tag", true) == false and #cast == 0)
	local env2, cast2 = box_env("combat_3_jugg", 150)
	assert(env2.fight.box_self_save("hero", 30, true, "tag", true) == false and #cast2 == 0)
end)

check("brain issues the box cyclone order before reactive saves", function()
	local log = {}
	local env = {hero = "hero", t = 4, alive = true, globe = false, TAG = "dc_selfplay", run = {next_order = 9},
		ui = {box_eul = toggle(true)}, shared = {box_items_allowed = yes}, ext = {enabled = yes, pt_tick = function() end}, combo_held = yes,
		fight = {box_self_save = function(_, _, allowed) log.allowed = allowed return true end},
		set_task = function(task, why) log.task, log.why = task, why end}
	local out = fragment("\tif alive and not globe and fight.box_self_save(", "\tif alive and not globe and not wheels and not combo_held() then", env, "return 'go'\nend", "return function()\n")()
	assert(out == nil and log.allowed == true and log.why == "box_cyclone" and env.run.next_order == 4)
	env.fight.box_self_save = no
	assert(fragment("\tif alive and not globe and fight.box_self_save(", "\tif alive and not globe and not wheels and not combo_held() then", env, "return 'go'\nend", "return function()\n")() == "go")
end)

check("box item gate follows the Cogliacci stage and toggles", function()
	local env = brain_env({encounter = "combat_16_cogliacci_transformed"})
	assert(env.shared.box_items_allowed and env.shared.box_items_allowed(10) == true, "allowed missing")
	env.run.minigame = true
	assert(env.shared.box_items_allowed(10) == false)
	local env2 = brain_env({encounter = "combat_3_jugg"})
	assert(env2.shared.box_items_allowed(10) == false)
end)

local function order_run(encounter)
	local env, log = brain_env({encounter = encounter})
	fragment("\t\tif run._is_techies and ui.fight:Get()", "\t\text.port_clock(t)", env, "return 'go'\nend", "return function()\n")()
	return table.concat(log, ","), log
end

check("Cogliacci rooms run reactive saves after the dodger", function()
	local seen, log = order_run("combat_15_cogliacci")
	assert(seen == "dd,rd", "order " .. seen)
	assert(log.ro.ally_wind == true, "ally wind gate lost")
end)

check("negative: other rooms keep reactive saves before the dodger", function()
	local seen = order_run("combat_3_jugg")
	assert(seen == "rd,dd", "order " .. seen)
end)

assert(#failed == 0, "\n" .. table.concat(failed, "\n"))
print("r153c brain OK")
