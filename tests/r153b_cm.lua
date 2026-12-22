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
	return assert(load((head or "") .. src:sub(i, j - 1) .. (tail or ""), "cm", "t", setmetatable(env, {__index = _G})))()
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
local function vec(x, y, z) return {x = x, y = y, z = z or 0} end
local function getter(v) return {Get = function() return v end} end

check("dodge context gets the CM field and Clone producers", function()
	local cancel, mode, escape, allow = function() end, function() end, function() end, function() end
	local function build(is_cm, fight_on, backstage)
		local env = {dctx = {}, ui = {items = getter(true), fight = getter(fight_on)}, run = {_is_cm = is_cm},
			fight = {cm_cancel = cancel, cm_field_mode = mode, cm_escape = escape},
			backstage_open = function() return backstage end, spell_user_enabled = allow}
		fragment("\t\t\tdctx.items = ui.items:Get()\n", "\t\t\tdctx.encounter = run.encounter", env)
		return env.dctx
	end
	local d = build(true, true, false)
	assert(d.stop_field == cancel and d.cm_mode == mode and d.cm_enabled == allow and d.cm_escape == escape, "CM producers missing")
	d = build(true, true, true)
	assert(d.stop_field == cancel and d.cm_mode == mode and d.cm_enabled == nil and d.cm_escape == nil, "backstage keeps Clone saves")
	d = build(false, true, false)
	assert(d.stop_field == nil and d.cm_mode == nil and d.cm_enabled == nil and d.cm_escape == nil, "non-CM got CM producers")
end)

check("a dodge step drops an unconfirmed Freezing Field plan", function()
	local cleared
	local env = {fight = {cm_field_active = no, cm_clear_field = function(t, i) cleared = {t, i} end},
		run = {_is_cm = true}, dd = {issued_step = true}, hero = "cm", t = 7}
	fragment("\t\t\t\t\tfight.void_phase = nil\n", "\t\t\t\t\tlocal shot_out", env)
	assert(cleared and cleared[1] == 7 and cleared[2] == true, "field plan kept after a dodge step")
	cleared = nil
	env.dd.issued_step = false
	fragment("\t\t\t\t\tfight.void_phase = nil\n", "\t\t\t\t\tlocal shot_out", env)
	assert(cleared == nil, "cleared without a step")
end)

check("no cast while stepping during the Clone hop or the field stop", function()
	local env = {dd = {cm_until = 10.3, last_reason = "cm_clone_dodge"}, t = 10, shared = {}}
	local gate = fragment("\t\t\t\t\tif dd.last_reason == \"stop_mirana\" or (dd.cm_until", "\t\t\t\t\tif ui.fight:Get() and t >= (run.next_dodge_cast", env, "return 'cast'\nend", "return function()\n")
	assert(gate() == nil, "cast during Clone hop")
	env.dd = {last_reason = "stop_freezing_field"}
	assert(gate() == nil, "cast during field stop")
	env.dd = {cm_until = 9.9, last_reason = "slam"}
	assert(gate() == "cast", "plain step lost cast-while-stepping")
end)

local ab = {name = "clone"}
local function dodger_env()
	local env
	env = {
		D = {ward_fatal = no}, TIER_HEAVY = 2, stall_streak = {n = 0, x = 0, y = 0, last_t = 0}, last_escape_t = 0,
		can_cast_ab = yes, collect_enemies = function() return {}, {} end, tick_scan = {},
		collect_wheels = function() return {}, {}, nil, nil end,
		HAZ = {is_meteor = no, query = function() return {danger = 0} end, eval_segment = function() return {end_danger = 0} end, landing_in_light = yes},
		check_walkable = function() return true, true end, segment_bodyblocked = no, dead_end_penalty = zero, wheel_future_risk = zero,
		RAY_N = 4, RAY_COS = {1, 0, -1, 0}, RAY_SIN = {0, 1, 0, -1}, escape_sent = {},
		mark_sent = function(a) env.marked = a end, DODGER_TAG = "dc_dodger", COL_ESC = "esc", Vector = vec, Log = false,
		NPC = {GetAbility = function(_, n) return n == "crystal_maiden_crystal_clone" and ab or nil end, GetMana = function() return 500 end,
			IsChannellingAbility = no, HasState = no},
		Ability = {GetLevel = function() return 1 end, IsHidden = no, GetCastPoint = zero, GetCooldown = zero, IsInAbilityPhase = no,
			GetLevelSpecialValueFor = function(_, k) return k == "hop_distance" and 275 or 0.3 end},
		Entity = {GetIndex = function() return 41 end, IsAbility = yes},
		Enum = {ModifierState = {MODIFIER_STATE_SILENCED = 1}},
	}
	env.cookie_value = fragment("local function cookie_value(", "local function astral_limits(", env, "\nreturn cookie_value")
	fragment("function D.end_field(hero, ctx, q)", "\nreturn D\nend", env)
	return env
end

check("Crystal Clone hops CM out of a heavy hit", function()
	local env = dodger_env()
	local sent
	local ctx = {cm_enabled = yes, cm_escape = function(...) sent = {...} return true end}
	local q = {primary = {t = 2, sh = "circle", x = 0, y = 0, label = "slam"}, min_tti = 0.6, count = 1}
	local def = {gt = 100, hull = 24}
	assert(env.D.cm_evade("cm", vec(0, 0), def, q, ctx, 0.05) == true, "no Clone escape")
	assert(sent[2] == ab and sent[4] == "dc_dodger" and math.abs(sent[5] - 0.38) < 1e-9 and sent[6] == ctx.cm_enabled, "wrong escape call")
	assert(math.abs(math.sqrt(sent[3].x ^ 2 + sent[3].y ^ 2) - 275) < 1e-6, "hop length")
	assert(math.abs(env.D.cm_until - 100.38) < 1e-9 and env.D.last_reason == "cm_clone_dodge" and env.marked == ab)
	assert(math.abs(env.D.cm_probe.check - 100.17) < 1e-9 and env.D.state == "escape" and env.D.issued_step == true)
	env = dodger_env()
	sent = nil
	assert(env.D.cm_evade("cm", vec(0, 0), def, q, ctx, 0.05, {safe = true, x = 0, y = 0}, 0.1) == false and sent == nil, "hopped although the walk is in time")
	ctx.cm_enabled = no
	assert(env.D.cm_evade("cm", vec(0, 0), def, q, ctx, 0.05) == false and sent == nil, "hopped with Clone disabled")
	ctx.cm_enabled = yes
	ctx.cm_escape = no
	assert(env.D.cm_evade("cm", vec(0, 0), def, q, ctx, 0.05) == false and env.escape_sent[41] ~= nil, "rejected order not throttled")
end)

check("clone probe and field stop", function()
	local env = dodger_env()
	env.D.cm_probe = {ab = ab, x = 0, y = 0, check = 100.17}
	assert(env.D.clone_failed(100.2, 0, 0) == true, "unmoved hop with no cooldown is not a failure")
	assert(env.D.clone_failed(100.1, 0, 0) == false, "probe checked early")
	assert(env.D.clone_failed(100.2, 100, 0) == false, "moved hero flagged as failed")
	env.Ability.GetCooldown = function() return 5 end
	assert(env.D.clone_failed(100.2, 0, 0) == false, "cooldown started yet flagged")
	local args
	local ctx = {stop_field = function(...) args = {...} return true end}
	assert(env.D.end_field("cm", ctx, {primary = {label = "slam"}, min_tti = 0.2}) == true)
	assert(args[1] == "cm" and args[2] == "dc_selfplay" and args[3] == false and env.D.last_reason == "stop_freezing_field" and env.D.active == true)
	env = dodger_env()
	assert(env.D.end_field("cm", {}, {}) == false and env.D.last_reason == nil, "stopped without a producer")
end)

check("dodger holds while the Clone hop is in flight", function()
	local function gate(failed_probe, rush)
		local env = {D = {cm_until = 100.3, clone_failed = function() return failed_probe end}, def = {gt = 100}, hx = 0, hy = 0,
			ctx = {cm_enabled = yes, cm_escape = yes}, can_walk = true, ctx_reason = "ok", rush_door = rush}
		local r = fragment("\tif D.cm_until then\n", "\tlocal q = HAZ.query(hx, hy, def.gt, filter_fn, 0, hero, nil, samples, true)", env, "\nreturn cm")
		return r, env.D
	end
	local r, D = gate(false, false)
	assert(r == true and D.active == true and D.state == "escape", "hop interrupted")
	r, D = gate(true, false)
	assert(r and D.cm_until == nil and D.active == nil, "failed hop still holds")
	r = gate(true, true)
	assert(not r, "Clone escape allowed while rushing the door")
end)

check("Freezing Field is stopped before a dodge; a Scepter field is not kept as a channel", function()
	local stopped
	local function run_block(mobile, steer)
		stopped = nil
		local env = {ctx = {cm_mode = function() return mobile, steer end}, hero = "cm", q = {}, def = {},
			should_break_channel = yes, D = {field_walk = {}, end_field = function() stopped = true return true end}}
		local tag, m, s = fragment("\tlocal mobile_field, steering = false, false\n", "\tif not mobile_field and (NPC.IsChannellingAbility(hero)", env,
			"\nreturn 'kept', mobile_field, steering")
		return tag, m, s, env.D
	end
	local r, _, _, D = run_block(false, false)
	assert(r == true and stopped and D.field_walk == nil, "channelled field not stopped")
	local tag, m, s = run_block(true, true)
	assert(tag == "kept" and m == true and s == true and not stopped, "mobile field stopped too early")
end)

check("steered field: Clone, Harpoon with the probed walk, then stop", function()
	local calls
	local function ladder(mobile, field_walk, min_tti)
		calls = {}
		local best = {x = 50, y = 0, safe = true}
		local env = {q = {danger = 1, primary = {label = "slam"}, min_tti = min_tti}, finishing_commit = false, predictive_intercept = false,
			best_pt = best, mobile_field = mobile, steering = mobile, should_break_channel = yes, def = {gt = 100}, hx = 0, hy = 0,
			t_reach = 0.2, live_lat = 0.05, cm = true, items_allowed = true, can_walk = true, rush_door = false, ctx_reason = "ok",
			hero = "cm", hpos = vec(0, 0), ctx = {},
			D = {field_walk = field_walk,
				cm_evade = function(_, _, _, _, _, _, w) calls.clone = w or "nil" return false end,
				harpoon_escape = function(_, _, _, _, _, w) calls.harpoon = w or "nil" return false end,
				end_field = function() calls.stop = true return true end, force_escape = no, wheel_lift = no}}
		return fragment("\tif q.danger > 0 and not finishing_commit and not predictive_intercept then\n\t\tlocal walk, blocked",
			"\tlocal t_escape = t_reach + margin_s", env, "\nreturn 'none'"), best
	end
	local r = ladder(true, {x = 0, y = 0, t = 99.7, h = "slam"}, 0.9)
	assert(r == true and calls.clone == "nil" and calls.harpoon == "nil" and calls.stop, "blocked steered field not released")
	local best
	r, best = ladder(true, {x = 0, y = 0, t = 99.9, h = "slam"}, 0.9)
	assert(r == "none" and calls.harpoon == best and not calls.stop, "walkable steered field stopped")
	r, best = ladder(false, nil, 0.1)
	assert(r == "none" and calls.harpoon == best and not calls.stop, "plain hero lost the Harpoon walk")
end)

check("CM fight context: gate clock, finale volley and Lich hold", function()
	local haz = {finale_channel_unsafe = yes, lich_channel_unsafe = yes}
	local function build(gate, clock, scepter, is_cm)
		local env = {run = {_is_cm = is_cm, cm_gate = gate, encounter = "r"}, now = function() return clock end, ctx = {}, hero = "cm",
			__require = function() return haz end, fight = {has_scepter = function() return scepter end}}
		fragment("\tif run._is_cm then\n\t\tlocal gate, haz = run.cm_gate", "\tif hkl:find(\"mirana\", 1, true) then", env)
		return env.ctx
	end
	local c = build({at = 10, room = "r", left = 9}, 10.2, false, true)
	assert(c.cm_gate_left == 9 and c.finale_volley == true and c.hold_field == true, "CM producers missing")
	c = build({at = 10, room = "r", left = 9}, 11, true, true)
	assert(c.cm_gate_left == nil and c.finale_volley == true and c.hold_field == nil, "stale gate or Scepter Lich hold")
	c = build({at = 10, room = "x", left = 9}, 10.2, false, false)
	assert(c.cm_gate_left == nil and c.finale_volley == nil and c.hold_field == nil, "non-CM got CM producers")
end)

check("survival records the CM gate clock", function()
	local function gate(left, d)
		local env = {run = {_is_cm = true, encounter = "r", cm_gate = "old"}, left = left, d = d, t_fl = 50}
		fragment("\t\t\tif run._is_cm then\n\t\t\t\trun.cm_gate =", "\t\t\tif flood_raw then", env, nil, "")
		return env.run.cm_gate
	end
	local g = gate(10, 1500)
	assert(g and g.at == 50 and g.room == "r" and g.left == 10, "gate clock missing")
	assert(gate(20, 1500) == nil and gate(10, 3000) == nil, "gate kept outside the window")
end)

check("Clone escape order with a defensive Nova follow-up", function()
	local cast, mana, active = nil, 1000, false
	local env
	env = {fight = {cm_field_active = function() return active end, has_scepter = no}, ready = yes, mark = function(a) env.marked = a end,
		watch_clone = function(...) env.watched = {...} end, hb = {find_ab = function() return "nova" end, cm_clone = "stale"}, NOVA = {},
		value = function(_, _, fb) return fb end,
		NPC = {GetMana = function() return mana end}, Ability = {GetManaCost = function(a) return a == "nova" and 100 or 70 end,
			CastPosition = function(...) cast = {...} return true end},
		Entity = {GetAbsOrigin = function() return vec(5, 6) end}, GameRules = {GetGameTime = function() return 10 end}}
	fragment("\tfunction fight.cm_escape(", "\tfunction fight.cm_mount(", env)
	local pt = vec(280, 6)
	assert(env.fight.cm_escape("cm", "clone", pt, "dc_dodger", 0.38, "allow") == true)
	assert(cast[1] == "clone" and cast[2] == pt and cast[6] == "dc_dodger" and env.marked == "clone" and env.watched[6] == true)
	local c = env.hb.cm_clone
	assert(c and c.defensive and c.x == 5 and math.abs(c.at - 10.38) < 1e-9 and math.abs(c.expires - 11.03) < 1e-9 and c.radius == 425)
	mana, cast = 100, nil
	assert(env.fight.cm_escape("cm", "clone", pt, "t", 0.38) == true and env.hb.cm_clone == nil, "Nova follow-up without mana")
	active, cast = true, nil
	assert(env.fight.cm_escape("cm", "clone", pt, "t", 0.38) == false and cast == nil, "hop during a channelled field")
end)

check("field course and drive", function()
	local env = {hb = {}, fight = {}, Entity = {IsAlive = yes, GetHealth = function() return 900 end, GetMaxHealth = function() return 1000 end},
		dist = function(ax, ay, bx, by) return math.sqrt((ax - bx) ^ 2 + (ay - by) ^ 2) end}
	fragment("\tfunction fight.cm_course(", "\tlocal function open_field(", env)
	local units = {{npc = 1, x = 600, y = 0}, {npc = 2, x = 650, y = 40}}
	local c = env.fight.cm_course("cm", vec(0, 0), units, 5, nil, yes)
	assert(c and c.hits == 2 and c.ux > 0.5 and c.t == 5, "course ignores the pack")
	assert(env.fight.cm_course("cm", vec(0, 0), units, 5, nil, no) == nil, "unsafe course returned")
	local alt = env.fight.cm_course("cm", vec(0, 0), units, 5, nil, function(x, y) return not (x == c.x and y == c.y) end)
	assert(alt and alt.score <= c.score and not (alt.x == c.x and alt.y == c.y), "safe filter ignored")
	assert(env.fight.cm_course("cm", vec(0, 0), {{npc = 1, x = 600, y = 0, decoy = true}}, 5, nil, yes) == nil, "decoy steered the field")
	env.hb.cm_field = {arctic = true, x = 0, y = 0, tx = 100, ty = 0, updated = 0, speed = 400}
	env.fight.cm_driven({t = 0.125, x = 500, y = 0})
	local f = env.hb.cm_field
	assert(f.x == 50 and f.tx == 500 and f.driven_at == 0.125 and f.updated == 0.125, "drive not tracked")
end)

check("unicycle cycle steers through cm_course and records the drive", function()
	local course, driven, ordered
	local function step(pick)
		course, driven, ordered = nil, nil, nil
		local env = {run = {cm_cycle = {start = 9, auto = true, seen = true}, encounter = "combat_1", jl = function() end},
			NPC = {HasModifier = yes, HasState = no}, plates = {}, ext = {}, ui = {items = getter(true)}, hp_frac = function() return 0.9 end,
			shared = {}, backstage_open = no, Entity = {GetAbsOrigin = function() return vec(0, 0) end}, Vector = vec,
			GridNav = {IsTraversable = yes}, clear_line = yes, set_task = function() end, log = function() end,
			ORDER = {DOTA_UNIT_ORDER_MOVE_TO_POSITION = 1, DOTA_UNIT_ORDER_STOP = 2}, Enum = {ModifierState = {}},
			order = function(_, _, p) ordered = p return true end,
			fight = {has_relic = no, enemies = function() return {{npc = 1, x = 600, y = 0, hp = 1}} end,
				cm_course = function(_, p, units, t, last, safe)
					course = {p = p, units = units, t = t, last = last, safe = safe(410, 0)}
					return pick
				end,
				cm_driven = function(c) driven = c end}}
		fragment("function plates.cm_cycle(hero, t)", "function selfplay.OnUpdate()", env)
		return env.plates.cm_cycle("cm", 10), env.run.cm_cycle
	end
	local pick = {x = 410, y = 0, ux = 1, uy = 0, t = 10, hits = 1, score = 1}
	local r, cyc = step(pick)
	assert(course and course.t == 10 and course.safe == true and #course.units == 1, "cm_course not used")
	assert(r == true and ordered and ordered.x == 410 and driven == pick and cyc.last == pick, "drive not recorded")
	r = step(nil)
	assert(r == false and ordered == nil and driven == nil, "moved without a course")
end)

assert(#failed == 0, "\n" .. table.concat(failed, "\n"))
print("r153b cm OK")
