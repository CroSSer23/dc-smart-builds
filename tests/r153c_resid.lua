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
	return assert(load((head or "") .. src:sub(i, j - 1) .. (tail or ""), "resid", "t", setmetatable(env, {__index = _G})))()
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
local HEAD = "return function()\n"
local V = {}
V.__index = V
V.__sub = function(a, b) return setmetatable({x = a.x - b.x, y = a.y - b.y, z = 0}, V) end
function V:Length2D() return math.sqrt(self.x * self.x + self.y * self.y) end
local function vec(x, y) return setmetatable({x = x, y = y, z = 0}, V) end

local function wind(o)
	local casts, logs = {}, {}
	local rd = {shared = {}, ROOTED = 9, item_ready = function() return true, 8 end,
		cast_item = function(_, _, _, target) casts[#casts + 1] = target return true end}
	local P = {hero = vec(0, 0), ally = vec(300, 0)}
	local env = {rd = rd, has = function(flags, bit) return flags % (bit * 2) >= bit end, B_UNIT = 8, MUTED = 1, HEXED = 2, INVULNERABLE = 3, OUT_OF_GAME = 4,
		dist = d2, log = function(...) logs[#logs + 1] = {...} end,
		Entity = {IsAlive = yes, IsDormant = no, GetAbsOrigin = function(u) return P[u] end, GetTeamNum = function() return 2 end,
			GetHealth = function() return 500 end, GetMaxHealth = function() return 1000 end, GetIndex = function() return 5 end},
		NPC = {GetItem = function() return "ww" end, GetItemByIndex = function(_, i) return i == 0 and "ww" or nil end, IsStunned = no, HasState = no,
			IsIllusion = no, IsChannellingAbility = no, HasModifier = no, GetMoveSpeed = function() return 300 end, IsRunning = no,
			GetHullRadius = function() return 24 end, GetCastRangeBonus = zero, GetMana = function() return 500 end},
		Ability = {GetCastRange = function() return 1100 end},
		fight = {busy = no, cast_delay = zero, heroes = function() return {"hero", "ally"} end,
			box_eta = function(u) local b = o.box and o.box[u] if b then return b[1], nil, nil, b[2] end end},
		__require = function() return {query = function(_, _, _, _, _, unit)
			if unit == "ally" and o.wheel then return {count = 1, min_tti = o.wheel, primary = {wheel = true, ux = 1, uy = 0, x = 300, y = 0, w = 70}} end
			return {count = 0}
		end} end}
	local fn = fragment("function fight.wind_ally(hero, t, tag, push)", "\nend\n", env, "\nend\nreturn fight.wind_ally")
	local r = fn("hero", 10, "tag", false)
	local reason = logs[#logs] and logs[#logs][3]
	return r, casts[1], reason, rd.shared.ally_cyclone_until
end

check("wind ally keeps Wind Waker for a box chasing our hero", function()
	local r, target, why, until_t = wind({wheel = 0.1})
	assert(r == true and target == "ally" and why == "wheel" and until_t and until_t > 10, "control: wheel lift lost")
	r, target = wind({wheel = 0.1, box = {hero = {0.8, true}}})
	assert(r == false and target == nil, "spent Wind Waker on an ally while a box is 0.8 s away")
	r, target = wind({wheel = 0.1, box = {hero = {nil, true}}})
	assert(r == false and target == nil, "spent Wind Waker while a box watches the hero")
	r, target = wind({wheel = 0.1, box = {hero = {1.5, true}}})
	assert(r == true and target == "ally", "negative: a far box must not reserve the item")
end)

check("wind ally lifts an ally about to be grabbed by a box", function()
	local r, target, why = wind({box = {ally = {0.1, true}}})
	assert(r == true and target == "ally" and why == "box", "box grab ignored: " .. tostring(why))
	r, target = wind({box = {ally = {0, true}}})
	assert(r == false and target == nil, "unmeasured box at eta 0 lifted the ally")
	r, target = wind({box = {ally = {0.5, true}}})
	assert(r == false and target == nil, "box beyond the cast window lifted the ally")
end)

local function pt_env(extra)
	local pts = {}
	local env = {run = {next_order = 0, encounter = "r", _is_techies = true, _is_cm = true}, shared = {}, spot = {active = false}, TAG = "dc_selfplay",
		hero_restricted = no, PILOT = {}, plates = {}, ui = {fight = toggle(true)}, hp_frac = function() return 1 end, log = function() end,
		ext = {enabled = yes, pt_on_cast = function(h, cp) pts[#pts + 1] = {h, cp} end},
		Entity = {IsAlive = yes}, Enum = {ModifierState = {MODIFIER_STATE_ROOTED = 1}},
		NPC = {GetUnitName = function() return "npc_dota_hero_arc_warden" end, IsStunned = no, IsChannellingAbility = no, HasState = no}}
	env.fight = {brawl = false, busy = no, spell_silenced = no, context = function() return {} end}
	for k, v in pairs(extra) do env.fight[k] = v end
	return env, pts
end

check("Arc Warden cover hands the cast point to the treads", function()
	local env, pts = pt_env({aw_peel = function() return true, 0.3 end})
	fragment("function plates.arc_cover(", "function plates.sb_exit_cover(", env)
	assert(env.plates.arc_cover("hero", {}, 5, 2, 0.9, false, false) == true)
	assert(#pts == 1 and pts[1][1] == "hero" and pts[1][2] == 0.3, "no treads cast point")
	env, pts = pt_env({aw_peel = no, aw_overlap = no})
	fragment("function plates.arc_cover(", "function plates.sb_exit_cover(", env)
	assert(env.plates.arc_cover("hero", {}, 5, 2, 0.9, false, false) == false and #pts == 0, "negative: no cast, no treads")
end)

check("Techies depart hands the cast point to the treads", function()
	local env, pts = pt_env({techies_depart = function() return 0.5, 0.4, 0.33 end})
	fragment("function plates.techies_depart(", "function plates.cm_exit_guard(", env)
	assert(env.plates.techies_depart("hero", vec(900, 0), 5) == true)
	assert(#pts == 1 and pts[1][2] == 0.33, "no treads cast point")
	env, pts = pt_env({techies_depart = function() end})
	fragment("function plates.techies_depart(", "function plates.cm_exit_guard(", env)
	assert(env.plates.techies_depart("hero", vec(900, 0), 5) == false and #pts == 0, "negative: no jump, no treads")
end)

check("CM exit run hands its delay to the treads", function()
	local env, pts = pt_env({cm_exit_run = function() return true, 0.25, "blink" end})
	fragment("function plates.cm_depart(", "function plates.grapple_exit(", env)
	assert(env.plates.cm_depart("hero", vec(900, 0), 5, 500, 2) == true)
	assert(#pts == 1 and pts[1][2] == 0.25, "no treads cast point")
	env, pts = pt_env({cm_exit_run = function() return false end})
	fragment("function plates.cm_depart(", "function plates.grapple_exit(", env)
	assert(env.plates.cm_depart("hero", vec(900, 0), 5, 500, 2) == false and #pts == 0, "negative: no exit, no treads")
end)

local MS = {MODIFIER_STATE_COMMAND_RESTRICTED = 1, MODIFIER_STATE_FEARED = 2, MODIFIER_STATE_TAUNTED = 3,
	MODIFIER_STATE_MUTED = 4, MODIFIER_STATE_DISARMED = 5}

local function brain_env(o)
	local log = {}
	local env = {
		hero = "hero", t = 10, yld = false, cog_after = false, TAG = "dc_selfplay", spell_user_enabled = yes,
		run = {encounter = "combat_3_jugg", next_order = 0, on = true, next_dodge_cast = 0, _was_dc_dodge = true},
		shared = {run_stage = "combat_3_jugg"}, spot = {active = false}, PILOT = {},
		ui = setmetatable({}, {__index = function() return toggle(true) end}),
		fight = loose({brawl = false, reactive_defense_tick = function() return false end,
			guard_step = function() log[#log + 1] = "guard" return o.guard == true end}),
		set_task = function(task, why) log.task, log.why = task, why end,
		order = function() return true end, ORDER = {}, dodge_cast = function() log[#log + 1] = "cast" end,
		wants = no, backstage_open = no, combo_held = no, hp_frac = function() return 1 end,
		Entity = {IsEntity = no, IsAlive = yes, GetAbsOrigin = function() return vec(0, 0) end,
			GetHealth = function() return 1000 end, GetMaxHealth = function() return 1000 end},
		NPC = {IsStunned = no, HasState = no, IsRunning = yes},
		Enum = {ModifierState = MS},
	}
	env.ext = loose({custom_live = true, enabled = yes})
	env.dd = {tick = function() log[#log + 1] = "dd" return true end, last_reason = "projectile", issued_step = false}
	env.run._dodger, env.run._dctx = env.dd, {}
	env.dctx = env.run._dctx
	pcall(fragment, "function ext.control_locked(hero)", "function shared.box_items_allowed(t)", env)
	return env, log
end

local function dodge_block(env, log)
	fragment("\t\t\tlocal took = dd.tick(hero, dctx)\n", "\t\tend\n\t\text.port_clock(t)", env, "return 'go'\nend", HEAD)()
	return table.concat(log, ",")
end

check("dodge-step guard items respect state gates", function()
	local env, log = brain_env({guard = true})
	local seen = dodge_block(env, log)
	assert(seen:find("guard", 1, true) and not seen:find("cast", 1, true), "control: guard lost " .. seen)
	local gates = {
		function(e) e.run.dialog = {} end,
		function(e) e.run.in_vestibule = true end,
		function(e) e.run.interaction = {} end,
		function(e) e.fight.brawl = true end,
		function(e) e.run.backstage_since = 1 end,
		function(e) e.run.final_transition = {} end,
		function(e) e.backstage_open = yes end,
		function(e) e.run.manual_until = 11 end,
		function(e) e.NPC.IsStunned = yes end,
		function(e) e.fight.kk_ship_pending = yes end,
	}
	for i, gate in ipairs(gates) do
		env, log = brain_env({guard = true})
		gate(env)
		seen = dodge_block(env, log)
		assert(not seen:find("guard", 1, true), "gate " .. i .. " still cast a guard item: " .. seen)
	end
	env, log = brain_env({guard = true})
	env.run.manual_until = 9
	assert(dodge_block(env, log):find("guard", 1, true), "negative: an expired manual window blocked the guard")
end)

check("no dodge cast while the boss spotlight holds the hero", function()
	local env, log = brain_env({guard = false})
	assert(dodge_block(env, log):find("cast", 1, true), "control: dodge cast lost")
	env, log = brain_env({guard = false})
	env.shared.dc_spotlight_active = true
	assert(not dodge_block(env, log):find("cast", 1, true), "dodge cast inside the spotlight")
end)

check("outpost candidates skip unselectable and out-of-game outposts", function()
	local plain, hidden, gone, done = {}, {state = 5}, {state = 6}, {done = true}
	local probed = {}
	local function pick(ms)
		return fragment("\t\tlocal inc_ops = {}\n", "\t\tlocal free = nil\n", {
			outposts = {plain, hidden, gone, done}, op_done = function(op) return op.done == true end,
			plates = {interact = {deferred = no}}, Enum = {ModifierState = ms},
			NPC = {HasState = function(op, s) probed[#probed + 1] = s return op.state ~= nil and op.state == s end},
		}, "return inc_ops")
	end
	local got = pick({MODIFIER_STATE_UNSELECTABLE = 5, MODIFIER_STATE_OUT_OF_GAME = 6})
	assert(#got == 1 and got[1] == plain, "kept " .. #got)
	probed = {}
	got = pick({MODIFIER_STATE_OUT_OF_GAME = 6})
	assert(#got == 2 and got[1] == plain and got[2] == hidden, "negative: missing UNSELECTABLE enum must not filter")
	for _, s in ipairs(probed) do assert(s ~= nil, "HasState probed with a nil state") end
end)

local function rt_env(cyclone, runx)
	local log = {}
	local env = {ui = setmetatable({}, {__index = function() return toggle(true) end}), shared = {}, TAG = "dc_selfplay", spell_user_enabled = yes,
		run = {next_order = 0, swing = {}, last_move = {}, anim = {}, cog_chase = {}},
		combo_held = no, backstage_open = no,
		ext = {enabled = yes, control_locked = no}, set_task = function(task, why) log.task, log.why = task, why end,
		Entity = {GetHealth = function() return 1000 end, GetMaxHealth = function() return 1000 end}}
	for k, v in pairs(runx or {}) do env.run[k] = v end
	env.fight = {brawl = false, reactive_defense_tick = function(_, _, _, ro)
		log.guard_ok = ro.guard_ok
		if cyclone then env.shared.ally_cyclone_until = 10.3 end
		return true
	end}
	fragment("function ext.reactive_tick(", "function ext.pt_item(hero)", env)
	return env, log
end

check("ally Wind Waker follows with the cyclone order", function()
	local env, log = rt_env(true)
	assert(env.ext.reactive_tick("hero", 10, false, true) == true)
	local r = env.run
	assert(r.swing == nil and r.last_move == nil and r.anim == nil and r.cog_chase == nil, "stale swing or move kept")
	assert(r.next_think == 10 and r.next_order == 10 and log.task == "dodge" and log.why == "wind_ally", "cyclone order state")
	env, log = rt_env(false)
	assert(env.ext.reactive_tick("hero", 10, false, true) == true)
	assert(env.run.swing ~= nil and math.abs(env.run.next_order - 10.1) < 1e-9 and log.why == nil, "negative: a plain save reset the swing")
end)

local function satanic_env()
	local orders = {}
	local P = {enemy = vec(300, 0), dead = vec(300, 0), far = vec(5000, 0)}
	local target = {npc = "enemy", x = 300, y = 0, hp = 100}
	local env = {ext = {in_main_slots = yes, kisses_active = no, satanic_step = function() end, swing_note = function() end},
		NPC = {HasModifier = no, GetItem = function() return "satanic" end, GetMana = function() return 100 end, HasState = no, IsStunned = no,
			IsChannellingAbility = no, GetAttackRange = function() return 600 end, GetAttackRangeBonus = zero, IsRanged = yes,
			GetHullRadius = function() return 24 end, IsAttacking = no, GetUnitName = function(n) return n end, IsBoss = no},
		Ability = {IsCastable = yes}, Enum = {ModifierState = {}}, hp_frac = function() return 0.4 end, ui = {items = toggle(true)},
		fight = {item_buff_active = no, largo_active = no, kk_ship_pending = no, enemies = function() return {target} end, dist = d2},
		shared = {}, spot = {point_hazard = zero}, TAG = "dc_selfplay", clear_line = yes,
		Entity = {IsAlive = function(e) return e ~= "dead" end, IsDormant = no, IsEntity = yes, GetAbsOrigin = function(e) return P[e] end},
		Vector = function(x, y, z) return {x = x, y = y, z = z} end, attack_point = function() return 0.3 end, face_time = function() return 0.1 end,
		attack_interval = function() return 1 end, run = {}, ORDER = {DOTA_UNIT_ORDER_ATTACK_TARGET = 4}, set_task = function() end,
		order = function(_, npc) orders[#orders + 1] = npc return true, nil, false end}
	fragment("function ext.light_satanic(hero, pos, t, light)", "function ext.jam_breakout(", env)
	fragment("function ext.swing_order(", "function ext.swing_note(", env)
	return env, orders
end

check("light Satanic drops a swing on a dead or distant target", function()
	local light = {x = 0, y = 0, r = 305, vx = 0, vy = 0}
	local env, orders = satanic_env()
	env.run.swing = {target = "dead", t = 4.9, in_range = true, release = 6}
	assert(env.ext.light_satanic("hero", vec(0, 0), 5, light) == true and orders[1] == "enemy", "dead swing blocked the Satanic attack")
	env, orders = satanic_env()
	env.run.swing = {target = "far", t = 4.9, in_range = true, release = 6}
	assert(env.ext.light_satanic("hero", vec(0, 0), 5, light) == true and orders[1] == "enemy", "distant swing blocked the Satanic attack")
	env, orders = satanic_env()
	env.run.swing = {target = "enemy", t = 4.9, in_range = true, release = 6}
	assert(env.ext.light_satanic("hero", vec(0, 0), 5.8, light) == true and orders[1] == "enemy", "unacknowledged swing kept")
	env, orders = satanic_env()
	local live = {target = "enemy", t = 4.9, in_range = true, release = 6}
	env.run.swing = live
	assert(env.ext.light_satanic("hero", vec(0, 0), 5, light) == false and #orders == 0 and env.run.swing == live, "negative: live swing interrupted")
	env, orders = satanic_env()
	env.NPC.IsAttacking = yes
	env.run.swing = live
	assert(env.ext.light_satanic("hero", vec(0, 0), 5.8, light) == false and #orders == 0, "negative: attacking hero re-ordered")
end)

local function world()
	local w = {T = 100, custom = true, threat = nil, obj = true, opt = true, tasks = {}, logs = {}}
	w.hero = {name = "npc_dota_hero_axe", x = 0, y = 0, idx = 1, hp = 1000, maxhp = 1000}
	w.run = {encounter = "combat_3_frogs", in_airlock = false, objectives = {}}
	w.plates = {watch_approach = yes}
	w.env = {
		plates = w.plates, run = w.run, now = function() return w.T end, TAG = "tag",
		ORDER = {DOTA_UNIT_ORDER_MOVE_TO_TARGET = 1},
		ui = {objectives = {Get = function() return w.obj end}, optional = {Get = function() return w.opt end}, fight = {Get = yes}},
		spot = {active = false},
		hp_frac = function(h) return h.hp / h.maxhp end,
		fight = {enemies = function() return w.foes or {} end},
		ext = {custom = function() return w.custom end, enabled = yes},
		shared = {hero_spell = function(_, name)
			if name == "ability_dark_carnival_open_chest" or name == "ability_dark_carnival_channel_outpost" then return name end
		end},
		__require = function() return {objective_danger = function() return w.threat end} end,
		__reset_pchan = function() w.reset = true end,
		__hero_channel_like = function(h) return h.chan == true end,
		set_task = function(a, b) w.tasks[#w.tasks + 1] = b or a end,
		log = function(m) w.logs[#w.logs + 1] = m end,
		order = function() return true end,
		order_interact = function() return true end,
		walk_to = function() end,
		attack = function() end,
		outpost_done = function(n) return n.done == true end,
		Entity = {IsAlive = function(e) return e.alive ~= false end, GetAbsOrigin = function(e) return vec(e.x, e.y) end,
			GetIndex = function(e) return e.idx end, GetHealth = function(e) return e.hp or 100 end,
			GetMaxHealth = function(e) return e.maxhp or 100 end, IsSameTeam = no},
		Entities = {Contains = function(e) return e.gone ~= true end},
		NPC = {HasModifier = no, GetModifiers = function(e) return e.mods or {} end, HasState = no,
			IsChannellingAbility = function(e) return e.chan == true end, GetUnitName = function(e) return e.name end,
			GetMana = function() return 100 end},
		Modifier = {GetName = function(m) return m end},
		Enum = {ModifierState = {MODIFIER_STATE_OUT_OF_GAME = 1, MODIFIER_STATE_INVULNERABLE = 2}},
		Ability = {IsCastable = yes, CastTarget = function() return true end},
	}
	fragment("plates.interact = {}\ndo\n", "function spot.party_allies(hero, center, radius)", w.env)
	w.I = w.plates.interact
	w.chest = {name = "npc_dota_dark_carnival_elite_chest", x = 100, y = 0, idx = 7}
	return w
end

check("a chest channel yields to the dodger on danger", function()
	local w = world()
	assert(w.I.chest(w.hero, w.chest) == true)
	assert(w.I.wait(w.hero, 100.3) == true, "control: quiet chest dropped")
	w.threat = "lethal"
	assert(w.I.wait(w.hero, 100.4) == false and w.run.interaction == nil and w.run.chest_watch == nil, "chest kept the hero in a hazard")
	assert(w.I.deferred(w.chest) and w.reset == true and w.logs[#w.logs] == "chest: dodge", "chest not deferred")
end)

check("a losing chest channel hands control back to the saves", function()
	local w = world()
	w.I.chest(w.hero, w.chest)
	w.hero.chan = true
	assert(w.I.wait(w.hero, 100.5) == true, "control: healthy chest channel dropped")
	w.hero.hp = 300
	assert(w.I.wait(w.hero, 100.6) == false and w.run.interaction == nil and w.I.deferred(w.chest), "chest channel kept at 30% HP")
end)

local function hud_gate(next_think)
	local calls = {hud = 0, wait = 0}
	local env = {combo_held = no, ext = {reason = ""}, shared = {}, t = 100, hero = "hero",
		run = {interaction = {}, next_think = next_think}, read_hud = function() calls.hud = calls.hud + 1 end,
		ui = {sideshows = {Get = no}}, side = {detect_kind = function() end}, os = {clock = function() return 0 end},
		__require = function() return {cancel = function() end, busy = no} end,
		plates = {interact = {cancel = function() end, wait = function() calls.wait = calls.wait + 1 return true end}}}
	fragment("\tif t >= (run.next_think or 0) and (not run._was_dc_dodge or os.clock() >= (run._obj_hud_next or 0)) then\n", "\tlocal alive = Entity.IsAlive(hero)\n",
		env, "return 'past'\nend", HEAD)()
	return calls
end

check("interaction wait polls the HUD on the think cadence", function()
	local c = hud_gate(100.05)
	assert(c.wait == 1 and c.hud == 0, "HUD polled before next_think")
	c = hud_gate(99.95)
	assert(c.wait == 1 and c.hud == 1, "negative: HUD poll lost after next_think")
end)

local STR, AGI = 0, 1
local function treads(o)
	local env = {casts = 0, clock = 10, on = true}
	env.ui = {pt_abuse = {Get = function() return env.on end}}
	env.run = {manual_until = o.manual}
	env.shared = {player_driving = function() return o.driving == true end}
	env.ext, env.TAG, env.log = {}, "dc_selfplay", function() end
	env.now = function() return env.clock end
	env.hero_restricted = no
	env.fight = {busy = no}
	env.Enum = {Attributes = {DOTA_ATTRIBUTE_STRENGTH = STR, DOTA_ATTRIBUTE_AGILITY = AGI, DOTA_ATTRIBUTE_INTELLECT = 2, DOTA_ATTRIBUTE_ALL = 3}}
	env.NPC = {GetItem = function(_, n) return n == "item_power_treads" and "pt" or nil end, GetUnitName = function() return "npc_dota_hero_axe" end,
		GetMana = function() return 500 end, IsStunned = no}
	env.PowerTreads = {GetStats = function() return AGI end}
	env.Hero = {GetPrimaryAttribute = function() return STR end}
	env.Ability = {IsCastable = yes, CastNoTarget = function() env.casts = env.casts + 1 return true end}
	env.Entity = {IsAlive = yes}
	fragment("function ext.pt_item(hero)", "ext.DIFF_TABLE = {", env)
	env.ext.pt_tick("hero")
	return env.casts
end

check("treads stay put while the player drives", function()
	assert(treads({}) == 1, "control: treads not restored")
	assert(treads({manual = 11}) == 0, "treads flipped during a manual window")
	assert(treads({driving = true}) == 0, "treads flipped while the player drives")
	assert(treads({manual = 9}) == 1, "negative: an expired manual window blocked the treads")
end)

local function manual_gate(o)
	local s = {reset = 0, cancel = 0, grapple = 0}
	local env = {t = 100, hero = "hero", fight = {void_phase = 1},
		run = {manual_until = o.manual, _dodger = {running = true, reset = function() s.reset = s.reset + 1 end}},
		shared = {player_driving = function() return o.driving == true end},
		set_task = function(name) s.task = name end,
		plates = {interact = {cancel = function() s.cancel = s.cancel + 1 end}},
		__require = function() return {cancel = function() s.grapple = s.grapple + 1 end} end, ext = {book_probe = function() end}}
	s.out = fragment("\tif t < (run.manual_until or 0) or shared.player_driving(hero, t) then\n\t\tfight.void_phase = nil", "\tif t >= (run.next_think or 0) and (not run._was_dc_dodge or os.clock() >= (run._obj_hud_next or 0)) then\n",
		env, "return 'past'\nend", HEAD)()
	s.phase = env.fight.void_phase
	return s
end

check("player control stops the bot and resets the dodger", function()
	local s = manual_gate({})
	assert(s.out == "past" and s.reset == 0 and s.phase == 1, "control: idle player stopped the bot")
	s = manual_gate({manual = 101})
	assert(s.out == nil and s.reset == 1 and s.cancel == 1 and s.grapple == 1 and s.task == "dodge_manual" and s.phase == nil, "manual window did not hand control to the player")
	s = manual_gate({driving = true})
	assert(s.out == nil and s.reset == 1 and s.task == "dodge_manual", "player driving did not stop the bot")
	s = manual_gate({manual = 99})
	assert(s.out == "past", "negative: expired manual window stopped the bot")
end)

check("reactive guard items obey guard_step state gates", function()
	local _, log = rt_env(false)
	assert(log.guard_ok == nil)
	local env
	env, log = rt_env(false)
	env.ext.reactive_tick("hero", 10, false, false)
	assert(log.guard_ok == true, "control: guard items blocked in a plain fight")
	for _, k in ipairs({"in_vestibule", "dialog", "interaction", "backstage_since", "final_transition", "in_airlock", "minigame"}) do
		env, log = rt_env(false, {[k] = 1})
		env.ext.reactive_tick("hero", 10, false, false)
		assert(log.guard_ok == false, "guard items allowed during " .. k)
	end
	env, log = rt_env(false, {manual_until = 11})
	env.ext.reactive_tick("hero", 10, false, false)
	assert(log.guard_ok == false, "guard items allowed while the player drives")
	env, log = rt_env(false, {manual_until = 9})
	env.ext.reactive_tick("hero", 10, false, false)
	assert(log.guard_ok == true, "negative: expired manual window blocked guard items")
end)

assert(#failed == 0, "\n" .. table.concat(failed, "\n"))
print("r153c resid OK")
