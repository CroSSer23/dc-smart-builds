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
	return assert(load((head or "") .. src:sub(i, j - 1) .. (tail or ""), "movement", "t", setmetatable(env, {__index = _G})))()
end
local failed = {}
local function check(name, fn)
	local ok, err = pcall(fn)
	if not ok then failed[#failed + 1] = name .. ": " .. tostring(err) end
end
local function yes() return true end
local function no() return false end
local function vec(x, y) return {x = x, y = y, z = 0} end

check("precaution zones run without a menu toggle", function()
	local calls = {}
	local function spy(tag) return function() calls[#calls + 1] = tag end end
	local env = {carriers = {npc = true}, shared = {},
		H = {siphon_reach = spy("siphon"), kidnap_reach = spy("kidnap"), finale_clearance = spy("finale"), elite_threat = spy("elite")}}
	fragment("function H.precaution(hero, npc, idx, p, un_s, hpos, t, npcs)", "\nend\n", env, "\nend\n")
	env.H.precaution("hero", "npc", 1, vec(0, 0), "npc_dota_dark_carnival_death_prophet", vec(450, 0), 10, {})
	assert(calls[1] == "siphon", "siphon range skipped with the default config")
	env.H.precaution("hero", "npc", 1, vec(0, 0), "npc_dota_dark_carnival_broodmother", vec(450, 0), 10, {})
	env.H.precaution("hero", "npc", 1, vec(0, 0), "npc_dota_boss_cogliacci", vec(450, 0), 10, {})
	assert(calls[2] == "kidnap" and calls[3] == "finale", "kidnap or Cogliacci clearance skipped")
	env.H.precaution("hero", "npc", 1, vec(0, 0), "npc_dota_other", vec(450, 0), 10, {})
	assert(#calls == 3, "negative: another unit produced a precaution zone")
	assert(not src:find("dc_precaution_ui", 1, true), "precaution zones still read a menu toggle")
	assert(src:find("\n\tH.infest_party(hero, t)\n", 1, true), "infest party zones still gated")
end)

local function infest_env(host)
	local active = {}
	local mods = {hero = {}, ally = {}}
	mods[host] = {"modifier_dark_carnival_life_stealer_automaton_infest"}
	local env = {active = active, hero_team = 2, TIER_LETHAL = 3, shared = {run_stage = "room"},
		Enum = {ModifierState = {MODIFIER_STATE_OUT_OF_GAME = 7}},
		Heroes = {GetAll = function() return {"hero", "ally"} end},
		Entity = {IsEntity = yes, IsAlive = yes, IsDormant = no, GetTeamNum = function() return 2 end,
			GetAbsOrigin = function() return vec(300, 0) end, GetIndex = function(u) return u == "ally" and 4 or 1 end},
		NPC = {IsIllusion = no, HasState = no, GetModifiers = function(u) return mods[u] or {} end},
		Modifier = {GetName = function(m) return m end}, H = {}}
	fragment("function H.infest_mod(l)", "\nend\n", env, "\nend\n")
	fragment("function H.infest_host(u)", "\nend\n", env, "\nend\n")
	fragment("function H.infest_party(hero, t)", "\nend\n", env, "\nend\n")
	return env.H, active
end

check("infest zones follow an infested ally", function()
	local H, active = infest_env("ally")
	H.infest_party("hero", 10)
	local z = assert(active["infest_party:4"], "no zone around an infested ally")
	assert(z.label == "ls_infest_ally" and z.self_host == false and z.dt == "magic" and z.dmax == 750 and not z.precaution, "ally host zone shape")
	H, active = infest_env("hero")
	H.infest_party("hero", 10)
	z = assert(active["infest_party:4"], "control: host hero has no exclusion zone")
	assert(z.label == "ls_infest_self" and z.self_host == true and z.dt == "none", "self host zone shape")
	H, active = infest_env("none")
	H.infest_party("hero", 10)
	assert(next(active) == nil, "negative: zones without an infest host")
end)

local WPAD = 34
local function risk_fn()
	return fragment("local function wheel_future_risk(", "\nlocal function stall_lane(", {WHEEL_HORIZON = 3.3,
		HAZ = {WHEEL_PAD = WPAD, forecast_crossing = no}}, "\nreturn wheel_future_risk")
end

check("wheel safe radius uses the +64 pad", function()
	local risk = risk_fn()
	local lane = {{x = -500, y = 0, vx = 865, vy = 0, spd = 865, t0 = 100, dist = 3000, w = 70}}
	assert(risk(0, 70 + 24 + WPAD + 40, 100, 100, 24, lane, {}) > 0, "a point inside the margin scored safe")
	assert(risk(0, 70 + 24 + WPAD + 70, 100, 100, 24, lane, {}) == 0, "negative: a point beyond the pad scored risky")
end)

local function wheels_fn(list)
	return fragment("local function collect_wheels(", "\nlocal function wheel_future_risk(", {
		HAZ = {active_list = function() return list end, wheel_forecast = function(h) return {forecast = h} end}}, "\nreturn collect_wheels")
end

check("collect_wheels counts landing circles only on request and drops expired wheels", function()
	local circle = {wheel = true, x = 0, y = 0, sh = "circle"}
	local fly = {wheel = true, x = 0, y = 0, sh = "capsule", vx = 865, vy = 0, spd = 865}
	local old = {wheel = true, x = 0, y = 0, sh = "capsule", vx = 865, vy = 0, spd = 865, t_exp = 9}
	local cw = wheels_fn({circle, fly, old})
	local flying, spawning = cw(10)
	assert(#spawning == 0, "a landing circle counted as a live lane during normal scoring")
	assert(#flying == 1 and flying[1] == fly, "an expired wheel stayed in the flying list")
	flying, spawning = cw(10, true)
	assert(#spawning == 1 and spawning[1] == circle and #flying == 2, "control: landing circles missing on request")
	assert(src:find("local lanes,spawns=collect_wheels(def.gt,true)", 1, true), "wheel Blink ignores landing circles")
	assert(src:find("local flying, spawns, ax, ay = collect_wheels(def.gt, true)", 1, true), "Crystal Clone ignores landing circles")
end)

local function escape(o)
	local casts, D = {}, {ward_fatal = no, forecast_veto = no, roshan_path = yes}
	D.cyclone_self = function(_, _, ab) if ab then casts[#casts + 1] = {"cyclone", ab.name} return true end return false end
	local items, abils = o.items or {}, o.abils or {}
	local land_opts = {}
	local env = {
		D = D, TIER_LETHAL = 3, DODGER_TAG = "dc_dodger", last_escape_t = 0, WHEEL_HORIZON = 3.30,
		shared = {item_buff_active = function(_, ab) return o.buff and o.buff[ab.name] end},
		can_cast_ab = function(ab) return ab ~= nil end, mark_sent = function() end,
		hero_forward = function() return -1, 0 end, check_walkable = function() return true, true end,
		auto_latency = function() return 0.03 end, face_time = function() return 0 end,
		Vector = function(x, y, z) return {x = x, y = y, z = z} end,
		__require = function() return {cast_delay = function() return 0 end, note_blink = function() end} end,
		collect_wheels = function(_, landing) land_opts.landing = landing return {}, {} end,
		wheel_future_risk = function() return 0 end,
		Enum = {ModifierState = {MODIFIER_STATE_ROOTED = 3, MODIFIER_STATE_SILENCED = 2}},
		Entity = {IsAbility = function(ab) return type(ab) == "table" end},
		HAZ = {eval_segment = function(x0, y0, x1, y1, t, ms, filter, turn, opts)
			if opts and opts.hull then land_opts.hull = opts.hull end
			return {end_danger = 0} end},
		NPC = {GetMana = function() return 500 end, HasState = no, GetCastRangeBonus = function() return 0 end,
			GetItem = function(_, n) return items[n] end, GetAbility = function(_, n) return abils[n] end},
		Ability = {
			GetLevelSpecialValueFor = function(ab, key) return ab.vals and ab.vals[key] end,
			GetCastRange = function(ab) return ab.range or 0 end, GetCurrentCharges = function() return 1 end,
			IsActivated = yes, IsHidden = no, GetCastPoint = function() return 0 end,
			CastPosition = function(ab, p) casts[#casts + 1] = {ab.name, p.x, p.y} return true end,
			CastNoTarget = function(ab) casts[#casts + 1] = {ab.name} return true end,
			CastTarget = function(ab) casts[#casts + 1] = {ab.name} return true end,
		},
	}
	local try = fragment("local forward_escapes = {", "\nlocal function humanizer_ready(", env, "\nreturn try_defensive_escape")
	return try, casts, land_opts
end
local DEF = {gt = 100, hull = 24, ms = 300, hp_frac = 1}

check("Wind Waker uses cyclone_self and never lifts against wheels", function()
	local ww = {item_wind_waker = {name = "item_wind_waker"}}
	local try, casts = escape({items = ww})
	local ok = try("hero", vec(0, 0), DEF, {min_tti = 0.15, max_tier = 3, primary = {t = 3, wheel = true, predicted = true}}, nil, true)
	assert(ok == false and #casts == 0, "Wind Waker lifted into a wheel barrage")
	try, casts = escape({items = ww})
	ok = try("hero", vec(0, 0), DEF, {min_tti = 0.15, max_tier = 3, primary = {t = 3, wheel_warning = true}}, nil, true)
	assert(ok == false and #casts == 0, "Wind Waker lifted against a wheel warning")
	try, casts = escape({items = ww})
	local name
	ok, name = try("hero", vec(0, 0), DEF, {min_tti = 0.15, max_tier = 3, primary = {t = 3, dt = "pure"}}, nil, true)
	assert(ok == true and name == "WindWaker" and casts[1][1] == "cyclone", "control: Wind Waker bypassed cyclone_self")
end)

check("precaution-only threats keep mobility home unless outside the light", function()
	local manta = {item_manta = {name = "item_manta"}}
	local try, casts = escape({items = manta})
	local ok = try("hero", vec(0, 0), DEF, {min_tti = 0.05, max_tier = 2, precaution_only = true, primary = {t = 2}}, nil, true)
	assert(ok == false and #casts == 0, "precaution-only query fired Manta")
	try, casts = escape({items = manta})
	ok = try("hero", vec(0, 0), DEF, {min_tti = 0.05, max_tier = 2, precaution_only = true, outside_safe = true, primary = {t = 2}}, nil, true)
	assert(ok == true and casts[1][1] == "item_manta", "control: outside the light mobility refused")
end)

check("Astral Step falls back to cast range and tests the landing with the hero hull", function()
	local astral = {name = "void_spirit_astral_step", range = 1000, vals = {min_travel_distance = 200}}
	local try, casts, land = escape({abils = {void_spirit_astral_step = astral}})
	local def = {gt = 100, hull = 31, ms = 300, hp_frac = 1}
	local ok, name = try("hero", {x = 0, y = 0, z = 0}, def, {min_tti = 0.3, max_tier = 3, primary = {t = 3}}, {x = 900, y = 0, z = 0}, false)
	assert(ok == true and name == "void_spirit_astral_step" and casts[1][2] == 900, "Astral Step capped at 800 without a cookie")
	assert(land.hull == 31, "landing not checked with the hero hull")
	try, casts = escape({abils = {void_spirit_astral_step = {name = "void_spirit_astral_step", range = 700, vals = {min_travel_distance = 200}}}})
	ok = try("hero", {x = 0, y = 0, z = 0}, def, {min_tti = 0.3, max_tier = 3, primary = {t = 3}}, {x = 900, y = 0, z = 0}, false)
	assert(ok == false and #casts == 0, "negative: Astral Step beyond its cast range")
end)

check("wheel Blink collects landing circles and skips an item buff", function()
	local WQ = {min_tti = 0.2, max_tier = 3, primary = {t = 3, wheel = true, ux = 1, uy = 0, spd = 865, w = 70}}
	local blink = {item_blink = {name = "item_blink", range = 1200}}
	local try, casts, land = escape({items = blink})
	assert(try("hero", vec(0, 0), DEF, WQ, nil, true) == true and casts[1][1] == "item_blink", "control: wheel Blink missing")
	assert(land.landing == true, "wheel Blink scored without landing circles")
	try, casts = escape({items = blink, buff = {item_blink = true}})
	assert(try("hero", vec(0, 0), DEF, WQ, nil, true) == false and #casts == 0, "item recast while its buff is active")
end)

check("Spirit Siphon zone refreshes from damage ticks", function()
	local active = {}
	local env = {active = active, TIER_LETHAL = 3, H = {}}
	fragment("function H.siphon(src, idx, p, t, hit)", "\nend\n", env, "\nend\n")
	env.H.siphon("dp", 5, vec(0, 0), 10, true)
	local z = assert(active["drain:5"])
	assert(z.siphon and z.break_tether and math.abs(z.t_exp - 10.42) < 1e-9, "damage tick did not hold the tether 0.42 s")
	env.H.siphon("dp", 5, vec(0, 0), 10.2, false)
	assert(math.abs(z.t_exp - 10.42) < 1e-9, "modifier scan shortened a confirmed tick")
	env.H.siphon("dp", 5, vec(0, 0), 11, false)
	assert(active["drain:5"] ~= z and math.abs(active["drain:5"].t_exp - 11.12) < 1e-9, "negative: an expired tether was reused")
end)

local function hurt_env(o)
	local calls = {}
	local env = {hero_ref = "hero", shared = {}, next_scan_t = 5,
		gt_now = function() return 20 end, is_ally_npc = no,
		safe_uname = function(u) return u == "dp" and "npc_dota_dark_carnival_death_prophet" or "npc_dota_boss_cogliacci" end,
		Ability = {GetName = function(a) return a end},
		Entity = {IsEntity = yes, IsAlive = yes, GetIndex = function() return 9 end,
			GetAbsOrigin = function(u) return u == "hero" and vec(0, 0) or vec(o.dist or 300, 0) end},
		H = {repeated_hit = no, cov_add = function() end,
			siphon = function(src, idx, p, t, hit) calls[#calls + 1] = {"siphon", hit} end,
			finale_clearance = function(hero, npc, idx, p, t, spell, hit) calls[#calls + 1] = {"finale", spell, hit} end},
		seen_hits = {}, KV_ABILITIES = {}, CAST_SKIP = {}, __require = function() return nil end,
		MORPH = "dark_carnival_morphling_automaton_"}
	fragment("function H.hurt_hooks(data, name, t)", "\nend\n", env, "\nend\n")
	fragment("function H.on_entity_hurt(data)", "\nend\n", env, "\nend\n")
	return env, calls
end

check("hurt events refresh Siphon and extend the Cogliacci clearance", function()
	local env, calls = hurt_env({})
	env.H.on_entity_hurt({target = "hero", source = "dp", ability = "dark_carnival_death_prophet_spirit_siphon", damage = 25})
	assert(calls[1] and calls[1][1] == "siphon" and calls[1][2] == true and env.next_scan_t == 0, "a small Siphon tick did not refresh the tether")
	env, calls = hurt_env({dist = 900})
	env.H.on_entity_hurt({target = "hero", source = "dp", ability = "dark_carnival_death_prophet_spirit_siphon", damage = 25})
	assert(#calls == 0, "negative: a far Death Prophet refreshed the tether")
	env, calls = hurt_env({})
	env.H.on_entity_hurt({target = "hero", source = "cog", ability = "dark_carnival_cogliacci_bounce_attack", damage = 300})
	assert(calls[1] and calls[1][1] == "finale" and calls[1][2] == "dark_carnival_cogliacci_bounce_attack" and calls[1][3] == true, "Bounce hit did not reach the finale clearance")
end)

local function finale_env()
	local active = {}
	local env = {active = active, active_list = {}, H = {boss_drop = function() end}, World = nil,
		NPC = {GetAbility = function() return "ab" end, IsRanged = no, GetAttackRange = function() return 150 end},
		Ability = {IsInAbilityPhase = no, IsChannelling = no}}
	fragment("function H.finale_clearance(", "\nend\n", env, "\nend\n")
	return env.H, active
end

check("Cogliacci clearance keeps a 3.2 s tail after a Bounce hit", function()
	local H, active = finale_env()
	H.finale_clearance("hero", "cog", 3, vec(0, 0), 50, "dark_carnival_cogliacci_bounce_attack", true)
	local h = assert(active["cog_center:3"], "hit produced no clearance")
	assert(math.abs(h.t_exp - 53.2) < 1e-9, "Bounce hit tail " .. tostring(h.t_exp))
	H, active = finale_env()
	H.finale_clearance("hero", "cog", 3, vec(0, 0), 50, "dark_carnival_cogliacci_wheel_of_wonder", true)
	assert(math.abs(active["cog_center:3"].t_exp - 51.15) < 1e-9, "Wheel hit tail")
	H, active = finale_env()
	H.finale_clearance("hero", "cog", 3, vec(0, 0), 50)
	assert(active["cog_center:3"] == nil, "negative: an idle boss produced a clearance")
end)

local function kidnap_env()
	local active = {}
	local E = {}
	local env = {active = active, TIER_HEAVY = 2, H = {escape = E}, E = E,
		Enum = {ModifierState = {MODIFIER_STATE_SILENCED = 1}},
		Entity = {IsAbility = yes, GetHealth = function() return 100 end, GetMaxHealth = function() return 1000 end},
		NPC = {GetAbility = function() return "kid" end, IsStunned = no, HasState = no, IsRanged = yes, GetAttackRange = function() return 600 end},
		Ability = {GetLevel = function() return 1 end, GetCooldown = function() return 0 end}}
	fragment("function E.sample_motion(h,p,t)", "\nend\n", env, "\nend\n")
	fragment("function H.kidnap_reach(hero, npc, idx, p, hpos, t, npcs)", "\nend\n", env, "\nend\n")
	return env.H, active, env
end

check("the Kidnap ring appears early enough to walk out", function()
	local H, active, env = kidnap_env()
	env.Ability.GetCooldown = function() return 0.8 end
	H.kidnap_reach("hero", "brood", 2, vec(0, 0), vec(400, 0), 10, {})
	assert(active["kidnap:2"], "no ring 0.8 s before Kidnap")
	env.Ability.GetCooldown = function() return 1.2 end
	H.kidnap_reach("hero", "brood", 2, vec(0, 0), vec(400, 0), 10.1, {})
	assert(active["kidnap:2"] == nil, "negative: ring while Kidnap is far away")
end)

check("Kidnap reach leads a walking Broodmother", function()
	local H, active = kidnap_env()
	H.kidnap_reach("hero", "brood", 2, vec(0, 0), vec(400, 0), 10, {})
	H.kidnap_reach("hero", "brood", 2, vec(30, 0), vec(400, 0), 10.1, {})
	local h = assert(active["kidnap:2"])
	assert(h.sh == "moving_unit" and h.lead == 0.34 and h.kidnap, "kidnap ring is static")
	assert(math.abs(h.vx - 300) < 1e-6 and h.r == 288 and h.t0 == 10.1, "kidnap motion " .. tostring(h.vx))
	H.kidnap_reach("hero", "brood", 2, vec(30, 0), vec(400, 0), 11, {})
	assert(active["kidnap:2"] ~= h and active["kidnap:2"].vx == 0, "negative: an expired ring kept the old motion")
end)

local function stall_fn(dirs)
	return fragment("local function stall_lane(", "\nlocal function find_best_escape(", {stall_dirs = dirs}, "\nreturn stall_lane")
end

check("stall_lane returns the heading dot and the back flag", function()
	local lane = stall_fn({{x = 0, y = 0, ux = 1, uy = 0, until_t = 99}})
	local dot, back = lane(0, 0, 70, 71.4, 100, 1)
	assert(type(dot) == "number" and math.abs(dot - 0.7) < 1e-9 and back == false, "dot " .. tostring(dot))
	assert(lane(0, 0, -100, 0, 100, 1) == 0, "negative: an opposite heading reported a stall")
	local far = stall_fn({{x = 300, y = 0, ux = 1, uy = 0, until_t = 99}})
	local d2, b2 = far(0, 0, 500, 0, 500, 1)
	assert(d2 == 0 and b2 == true, "route back through a stalled bottleneck not flagged")
end)

local function stall_block(dot, back, o)
	o = o or {}
	local env = {stall_dirs = {1}, dist = 100, hx = 0, hy = 0, dx = 100, dy = 0, clock_now = 1,
		stall_lane = function() return dot, back end, spot_sz = false, q = {primary = {}}, is_wheel = false,
		spray = o.spray, stall_streak = {n = o.streak or 0}, stall_urgent = o.urgent, urgent = o.urgent}
	return fragment("\t\t\tlocal stalled = false\n", "\n\t\t\tif def.tethered and not tether_anchor", env,
		"\nreturn sc, rank, strictly_safe, stalled\nend", "return function(rank)\nlocal sc, strictly_safe = 0, true\n")(o.rank or 3)
end

check("stalled headings use the rank caps", function()
	local sc, rank, safe, stalled = stall_block(0.7, false)
	assert(sc == -4200 and rank == 1.5 and safe == true and stalled == true, "partial stall rank " .. tostring(rank))
	sc, rank, safe = stall_block(0.95, false)
	assert(rank == 2.67 and safe == false, "straight stall rank " .. tostring(rank))
	sc, rank = stall_block(0.95, false, {spray = true, streak = 2})
	assert(rank == 1.45, "spray stall rank " .. tostring(rank))
	sc, rank = stall_block(0.7, false, {urgent = true, rank = 2.9})
	assert(rank == 2.9, "urgent escape lost its rank")
	sc, rank = stall_block(0, true)
	assert(sc == -650 and rank == 3, "back route cost " .. tostring(sc))
	sc = stall_block(0, true, {urgent = true})
	assert(sc == 0, "negative: urgent escape paid the back cost")
end)

local function move_env(o)
	local orders = {}
	local env = {HAZ = {}, D = {roshan_path = yes, try_shukuchi = no, commit = o.commit, note_escape = function() end, watch_volley = function() end, lane_volley = function() end},
		Players = {GetLocal = function() return "player" end}, last_move_t = os.clock() - 0.1, last_hold = false,
		last_move_x = 100, last_move_y = 0, last_move_defer_t = 0, last_move_log_t = math.huge,
		NPC = {IsRunning = function() return o.running == true end}, humanizer_ready = yes,
		Enum = {UnitOrder = {DOTA_UNIT_ORDER_HOLD_POSITION = 2}}, ORDER_MOVE = 1, ISSUER = 0, DODGER_TAG = "d",
		Vector = function(x, y, z) return {x = x, y = y, z = z} end,
		Player = {PrepareUnitOrders = function(_, kind) orders[#orders + 1] = kind return true end},
		face_time = function() return 0 end}
	local fn = fragment("local function issue_dodge_move(hero, pt, hx, hy, why, hold, def, filter_fn, forecast, ctx)", "\nend\n", env, "\nend\nreturn issue_dodge_move")
	return fn, orders, env
end

check("a stalled dodge move retries once", function()
	local c = {sent = true, stall_t = os.clock() - 1, x = 100, y = 0}
	local fn, orders = move_env({commit = c})
	assert(fn("hero", {x = 100, y = 0, safe = true}, 0, 0, "w", false, {gt = 50}, nil, {primary = {t = 2}}) == true)
	assert(#orders == 1 and c.retried == true, "a lost move was never retried")
	fn, orders = move_env({commit = {sent = true, stall_t = os.clock() - 1}, running = true})
	fn("hero", {x = 100, y = 0, safe = true}, 0, 0, "w", false, {gt = 50}, nil, {primary = {t = 2}})
	assert(#orders == 0, "negative: a running hero got a duplicate order")
	fn, orders = move_env({commit = {sent = true, stall_t = os.clock() - 1}})
	fn("hero", {x = 100, y = 0, safe = true}, 90, 0, "w", false, {gt = 50}, nil, {primary = {t = 2}})
	assert(#orders == 0, "negative: a hero at the destination got a duplicate order")
end)

check("an accepted wheel step stamps wheel_sent for the delay credit", function()
	local c = {stall_t = os.clock()}
	local fn, orders, env = move_env({commit = c})
	env.last_move_x = nil
	fn("hero", {x = 400, y = 0, safe = true}, 0, 0, "w", false, {gt = 50}, nil, {primary = {wheel = true}})
	assert(#orders == 1 and c.sent and c.wheel_sent == 50, "wheel_sent " .. tostring(c.wheel_sent))
	env.last_move_x = nil
	fn("hero", {x = 600, y = 0, safe = true}, 0, 0, "w", false, {gt = 51}, nil, {primary = {t = 2}})
	assert(c.wheel_sent == nil, "negative: a non-wheel step kept wheel_sent")
end)

local function corner_gate()
	return fragment("\t\t\t\t\tlocal deadline=pri.bounce", "\n\t\t\t\t\t\tlocal dst,line", {HAZ = {is_meteor = function(h) return h.meteor end}, meteor = function(h) return h.meteor end,
		RAY_COS = {1}, RAY_SIN = {0}, i = 1}, "\nreturn true\nend\nreturn false\nend",
		"return function(pri, q, t, travel, w_lag, best, best_t_reach)\nlocal length, shortest, dx, dy = 50, math.huge, 10, 0\n")
end

check("circle corner detours keep the timing and detour gates", function()
	local gate = corner_gate()
	assert(gate({bounce = true, eta = 11}, {min_tti = 5}, 10, 0.9, 0.05) == false, "late Bounce corner accepted")
	assert(gate({bounce = true, eta = 11}, {min_tti = 5}, 10, 0.5, 0.05) == true, "control: early Bounce corner refused")
	assert(gate({landing = "smash"}, {min_tti = 0.4}, 10, 0.5, 0.05) == false, "late smash corner accepted")
	assert(gate({burn = true}, {min_tti = 3}, 10, 0.5, 0.05, {}, 0.55) == false, "slow burn detour beat the direct step")
	assert(gate({burn = true}, {min_tti = 3}, 10, 0.3, 0.05, {}, 0.55) == true, "negative: faster burn detour refused")
	assert(src:find("and not (best and (pri.bounce or pri.burn or pri.whip or pri.gaoler or pri.time_field) and best_rank>=2.8)", 1, true),
		"corner search overrides a good direct step")
	assert(src:find("local radius = ((pri.r or 200) + def.hull + 38)*(pri.time_field and 1.414214 or 1)", 1, true), "time field corner radius")
end)

assert(#failed == 0, "\n" .. table.concat(failed, "\n"))
print("r420c movement OK")
