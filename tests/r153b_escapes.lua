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
	return assert(load((head or "") .. src:sub(i, j - 1) .. (tail or ""), "escapes", "t", setmetatable(env, {__index = _G})))()
end
local failed = {}
local function check(name, fn)
	local ok, err = pcall(fn)
	if not ok then failed[#failed + 1] = name .. ": " .. tostring(err) end
end
local function yes() return true end
local function no() return false end
local HEAD = "return function()\n"

local function dodger(o)
	local D = {roshan_path = yes, ward_fatal = no}
	local casts, orders = {}, {}
	local env = {
		D = D, TIER_HEAVY = 2, TIER_LETHAL = 3, DODGER_TAG = "dc_dodger", COL_ESC = "esc", ISSUER = 9,
		last_escape_t = 0, stall_streak = {n = 0, last_t = 0}, tick_scan = {}, WHEEL_ORDER = {lag = 0.09},
		shared = {}, casts = casts, orders = orders,
		hero_forward = function() return 1, 0 end, can_cast_ab = yes, mark_sent = function() end,
		check_walkable = function() return true, true end, collect_enemies = function() return {}, {} end,
		segment_bodyblocked = no, auto_latency = function() return 0.05 end, face_time = function() return 0.1 end,
		Vector = function(x, y, z) return {x = x, y = y, z = z} end,
		Enum = {ModifierState = {MODIFIER_STATE_MUTED = 1, MODIFIER_STATE_SILENCED = 2, MODIFIER_STATE_ROOTED = 3}, UnitOrder = {DOTA_UNIT_ORDER_STOP = 21}},
		Entity = {IsAbility = yes, GetHealth = function() return 1000 end, GetAbsOrigin = function() return {x = 0, y = 0, z = 0} end},
		Players = {GetLocal = function() return "player" end},
		Player = {PrepareUnitOrders = function(_, order, _, _, _, issuer) orders[#orders + 1] = {order, issuer} return true end},
		HAZ = {landing_in_light = yes, finale_channel_unsafe = no,
			query = function() return {danger = 0, outside_safe = false} end,
			eval_segment = function() return {end_danger = 0} end,
			wheel_impact = function() return 0.2 end, active_list = function() return {} end},
		Ability = {
			GetLevelSpecialValueFor = function(ab, key) return ab.vals[key] end,
			GetCastPoint = function(ab) return ab.cp or 0 end, IsHidden = no, GetLevel = function() return 1 end,
			IsActivated = yes, IsInAbilityPhase = function(a) return a.phase == true end,
			GetBehavior = function(ab) return ab.beh or 0 end,
			CastTarget = function(ab, target) casts[#casts + 1] = {ab.name, target} return true end,
			CastPosition = function(ab) casts[#casts + 1] = {ab.name, "pos"} return true end,
			CastNoTarget = function(ab) casts[#casts + 1] = {ab.name, "none"} return true end,
		},
	}
	local items, abils, slots = o.items or {}, o.abils or {}, o.slots or {}
	env.NPC = {IsChannellingAbility = no, HasState = no, HasModifier = no, IsRunning = no,
		GetMana = function() return 500 end, GetItem = function(_, n) return items[n] end,
		GetAbility = function(_, n) return abils[n] end, GetItemByIndex = function(_, i) return slots[i] end}
	for k, v in pairs(o.env or {}) do env[k] = v end
	env.cookie_value = fragment("local function cookie_value(", "local function astral_limits(", env, "\nreturn cookie_value")
	fragment("function D.force_escape(", "local burst_samples = {}\nfunction D.tick(hero, ctx)", env)
	return D, env
end
local DEF = {gt = 100, hull = 24, ms = 300}

check("cookie_value reads a positive special value and falls back otherwise", function()
	local cookie, astral = fragment("local function cookie_value(", "local function astral_escape(", {
		Ability = {GetLevelSpecialValueFor = function(ab, key) if ab == "err" then error("boom") end return ab[key] end},
	}, "\nreturn cookie_value, astral_limits")
	assert(cookie({push_length = 700}, "push_length", 600) == 700)
	assert(cookie({push_length = 0}, "push_length", 600) == 600, "zero")
	assert(cookie("err", "push_length", 600) == 600, "error")
	local lo, hi = astral({min_travel_distance = 0, max_travel_distance = 900})
	assert(lo == 200 and hi == 900, "astral limits " .. tostring(lo) .. " " .. tostring(hi))
end)

check("Mirana Leap leaves the ungated forward escape list", function()
	local list = fragment("local forward_escapes = {", "local function cookie_value(", {}, "\nreturn forward_escapes")
	assert(list[1][1] == "item_dc_force_boots" and list[2][1] == "item_force_boots", "force boots stay item slots 1-2")
	for _, e in ipairs(list) do assert(not e[1]:find("mirana", 1, true), "ungated " .. e[1]) end
end)

check("Force Staff pushes out of a heavy hit and holds the flight", function()
	local staff = {name = "item_force_staff", vals = {push_length = 600, push_time = 0.5}}
	local D, env = dodger({items = {item_force_staff = staff}})
	local q = {primary = {t = 2, sh = "circle"}, min_tti = 0.7, count = 1, danger = 1}
	assert(D.force_escape("hero", {x = 0, y = 0, z = 0}, DEF, q, 0.05, {safe = false}, 1) == true, "no push")
	assert(env.casts[1][1] == "item_force_staff" and env.casts[1][2] == "hero", "not self cast")
	assert(D.last_reason == "force_staff" and math.abs(D.cm_until - 100.59) < 1e-6, "cm_until " .. tostring(D.cm_until))
	assert(D.force_next and D.force_next > 100.8)
end)

check("Force Staff stays home when walking is safe or the landing is hit", function()
	local staff = {name = "item_force_staff", vals = {push_length = 600, push_time = 0.5}}
	local q = {primary = {t = 2, sh = "circle"}, min_tti = 0.7, count = 1, danger = 1}
	local D, env = dodger({items = {item_force_staff = staff}})
	assert(D.force_escape("hero", {x = 0, y = 0, z = 0}, DEF, q, 0.05, {safe = true}, 0.2) == false, "walk was safe")
	D, env = dodger({items = {item_force_staff = staff}})
	env.HAZ.query = function(x) return {danger = x > 500 and 1 or 0} end
	assert(D.force_escape("hero", {x = 0, y = 0, z = 0}, DEF, q, 0.05, nil, nil) == false, "hit landing")
	assert(#env.casts == 0)
	D, env = dodger({})
	assert(D.force_escape("hero", {x = 0, y = 0, z = 0}, DEF, q, 0.05, nil, nil) == false, "no staff")
end)

check("Mirana stop interrupts her own cast only when a heavy hit is close", function()
	local arrow = {name = "mirana_arrow", phase = true}
	local D, env = dodger({abils = {mirana_arrow = arrow}})
	local q = {primary = {t = 2, bounce = true}, danger = 1, min_tti = 0.5, max_tier = 2}
	assert(D.mirana_stop("hero", q, DEF) == true, "no stop")
	assert(env.orders[1][1] == 21 and env.orders[1][2] == 9 and D.last_reason == "stop_mirana")
	assert(D.mirana_stop("hero", q, {gt = 100.1}) == false, "debounce")
	D, env = dodger({abils = {mirana_arrow = {name = "mirana_arrow", phase = false}}})
	assert(D.mirana_stop("hero", q, DEF) == false and #env.orders == 0, "stopped an idle Mirana")
	D, env = dodger({abils = {mirana_arrow = arrow}})
	assert(D.mirana_stop("hero", {primary = q.primary, danger = 1, min_tti = 2, max_tier = 2}, DEF) == false, "far hit")
end)

check("Mirana Leap escapes only when the spell toggle allows it", function()
	local leap = {name = "mirana_leap_dc", vals = {leap_distance = 650, leap_speed = 1300}}
	local q = {primary = {t = 2, sh = "circle"}, min_tti = 0.8, count = 1, danger = 1}
	local D, env = dodger({abils = {mirana_leap_dc = leap}})
	assert(D.mirana_escape("hero", {x = 0, y = 0, z = 0}, DEF, q, 0.05, nil, nil, yes) == true, "no leap")
	assert(env.casts[1][1] == "mirana_leap_dc" and D.last_reason == "mirana_leap" and D.last_mirana == 100)
	assert(math.abs(D.cm_until - 100.585) < 1e-6)
	D, env = dodger({abils = {mirana_leap_dc = leap}})
	assert(D.mirana_escape("hero", {x = 0, y = 0, z = 0}, DEF, q, 0.05, nil, nil, no) == false and #env.casts == 0, "toggle off")
	assert(D.mirana_escape("hero", {x = 0, y = 0, z = 0}, DEF, q, 0.05, nil, nil, nil) == false, "no allow fn")
end)

check("Eul self cyclone lifts out of a wheel inside the cast window", function()
	local eul = {name = "item_cyclone"}
	local D, env = dodger({items = {item_cyclone = eul}, slots = {[0] = eul}})
	assert(D.wheel_lift("hero", {x = 0, y = 0, z = 0}, DEF, {wheel_count = 1}, nil) == true, "no lift")
	assert(env.casts[1][1] == "item_cyclone" and env.casts[1][2] == "hero" and D.last_reason == "Eul")
	assert(math.abs(D.cyclone_until - 100.15) < 1e-6 and env.shared.cyclone_until == D.cyclone_until)
	D, env = dodger({items = {item_cyclone = eul}, slots = {[0] = eul}})
	assert(D.wheel_lift("hero", {x = 0, y = 0, z = 0}, DEF, {wheel_count = 0}, nil) == false, "no wheel")
	env.HAZ.wheel_impact = function() return 0.5 end
	assert(D.wheel_lift("hero", {x = 0, y = 0, z = 0}, DEF, {wheel_count = 1}, nil) == false, "too early")
	assert(#env.casts == 0 and not D.cyclone_attempted)
end)

check("wheel pressure sees an incoming wheel only", function()
	local D, env = dodger({})
	local wheel = {wheel = true, x = 1000, y = 0, vx = -600, vy = 0, t0 = 100, dist = 2000, spd = 600}
	env.HAZ.active_list = function() return {wheel} end
	assert(D.wheel_pressure({x = 0, y = 0}, 100) == true, "incoming")
	wheel.vx = 600
	assert(D.wheel_pressure({x = 0, y = 0}, 100) == false, "outgoing")
end)

check("primal close flags a nearby Trample only with the native dodger", function()
	local D, env = dodger({})
	local beast = {label = "primal_trample", x = 300, y = 0, r = 340, t_exp = 101}
	env.HAZ.active_list = function() return {beast} end
	env.shared.dc_dodger_native_active = true
	assert(D.primal_close("hero", 100) == true, "close trample")
	beast.x = 600
	assert(D.primal_close("hero", 100) == false, "far trample")
	beast.x = 300
	env.shared.dc_dodger_native_active = false
	assert(D.primal_close("hero", 100) == false, "inactive dodger")
end)

check("tick holds a cyclone and a push flight, then queries again", function()
	local env = {D = {clone_failed = no}, shared = {}, def = {gt = 100}}
	local gate = fragment("\tif D.cyclone_until then\n\t\tif def.gt < D.cyclone_until", "\tlocal q = HAZ.query(hx, hy, def.gt, filter_fn, 0, hero, nil, samples, true)", env, "return 'query'\nend", HEAD)
	env.D.cm_until = 100.4
	assert(gate() == true and env.D.state == "escape", "flight not held")
	env.def.gt = 101
	assert(gate() == "query" and env.D.cm_until == nil, "stale hold kept")
	env.D.cyclone_until, env.shared.cyclone_until, env.def.gt = 100.1, 100.1, 100
	assert(gate() == true)
	env.def.gt = 100.2
	assert(gate() == "query" and env.D.cyclone_until == nil and env.shared.cyclone_until == nil)
end)

check("tick runs the Mirana stop only with the Mirana context", function()
	local called = 0
	local env = {D = {mirana_stop = function() called = called + 1 return true end}, ctx = {mirana_enabled = yes}, can_walk = true}
	local stop = fragment("\tif ctx and ctx.mirana_enabled and can_walk and D.mirana_stop(", "\tlocal track = q.tracking_soon", env, "return 'go'\nend", HEAD)
	assert(stop() == true and called == 1)
	env.ctx.mirana_enabled = nil
	assert(stop() == "go" and called == 1, "stop without Mirana context")
end)

check("escape chain tries Leap, Force Staff, Harpoon, then a self cyclone", function()
	local seq, win = {}, nil
	local function rec(n) return function() seq[#seq + 1] = n return win == n end end
	local env = {q = {danger = 1}, finishing_commit = false, predictive_intercept = false, ctx = {mirana_enabled = yes},
		can_walk = true, rush_door = false, ctx_reason = "ok", items_allowed = true,
		D = {mirana_escape = rec("leap"), force_escape = rec("force"), harpoon_escape = rec("harpoon"), wheel_lift = rec("lift")}}
	local chain = fragment("\tif q.danger > 0 and not finishing_commit and not predictive_intercept then\n",
		"\tlocal t_escape = t_reach + margin_s", env, "return 'walk'\nend", HEAD)
	assert(chain() == "walk" and table.concat(seq, ",") == "leap,force,harpoon,lift", table.concat(seq, ","))
	seq, win = {}, "force"
	assert(chain() == true and table.concat(seq, ",") == "leap,force")
	seq, win, env.rush_door = {}, nil, true
	assert(chain() == "walk" and table.concat(seq, ",") == "lift", "door rush " .. table.concat(seq, ","))
	seq, env.rush_door, env.items_allowed, env.ctx.mirana_enabled = {}, false, false, nil
	assert(chain() == "walk" and #seq == 0, "items off " .. table.concat(seq, ","))
end)

check("a denied step against a wheel falls back to a self cyclone", function()
	local env = {D = {active = false, wheel_lift = yes}, q = {danger = 1}, items_allowed = true, NPC = {IsRunning = no}}
	local fallback = fragment("\t\t\tif not D.active and q.danger > 0 and items_allowed and not D.cyclone_attempted", "\t\t\treturn D.active\n", env, "return 'none'\nend", HEAD)
	assert(fallback() == true)
	env.NPC.IsRunning = yes
	assert(fallback() == "none", "running hero lifted")
end)

check("D.reset clears the escape timers", function()
	local D = {force_next = 1, cm_until = 2, mirana_stopped = 3, last_mirana = 4, cyclone_attempted = true, cyclone_until = 5}
	local shared = {cyclone_until = 5}
	fragment("function D.reset()", "function D.set_preview(on)", {D = D, shared = shared})
	D.reset()
	assert(D.force_next == nil and D.cm_until == nil and D.mirana_stopped == nil and D.last_mirana == nil
		and D.cyclone_attempted == nil and D.cyclone_until == nil and shared.cyclone_until == nil)
	D.cyclone_until, shared.cyclone_until = 5, 7
	D.reset()
	assert(shared.cyclone_until == 7, "foreign cyclone stamp cleared")
end)

check("brain flags Mirana and feeds the dodger Mirana context", function()
	local run = {}
	fragment("\t\trun._is_mirana = ", "\n\tend\n", {run = run, hkl = "npc_dota_hero_mirana"})
	assert(run._is_mirana == true)
	fragment("\t\trun._is_mirana = ", "\n\tend\n", {run = run, hkl = "npc_dota_hero_axe"})
	assert(run._is_mirana == false)
	local fight_on, open = true, false
	local function allow() return true end
	local env = {dctx = {}, run = {_is_mirana = true}, ui = {fight = {Get = function() return fight_on end}},
		backstage_open = function() return open end, spell_user_enabled = allow}
	fragment("\t\t\tdctx.mirana_enabled = ", "\n\t\t\tlocal door = (run.backstage_since", env)
	assert(env.dctx.mirana_enabled == allow, "no Mirana context")
	open = true
	fragment("\t\t\tdctx.mirana_enabled = ", "\n\t\t\tlocal door = (run.backstage_since", env)
	assert(env.dctx.mirana_enabled == nil, "backstage")
	open, env.run._is_mirana = false, false
	fragment("\t\t\tdctx.mirana_enabled = ", "\n\t\t\tlocal door = (run.backstage_since", env)
	assert(env.dctx.mirana_enabled == nil, "not Mirana")
end)

check("brain waits out a self cyclone order", function()
	local env = {t = 100, shared = {cyclone_until = 100.1}}
	local gate = fragment("\tif shared.cyclone_until and shared.cyclone_until - t > 0.16", "\tif alive and not globe and not combo_held() and ui.fight:Get()", env, "return 'tick'\nend", HEAD)
	assert(gate() == nil, "brain ran during the cyclone")
	env.shared.cyclone_until = 100.5
	assert(gate() == "tick" and env.shared.cyclone_until == nil, "stale stamp kept")
	local tasks = {}
	local env2 = {t = 100, run = {}, dd = {cyclone_until = 100.15, last_reason = "Eul"}, set_task = function(a, b) tasks[#tasks + 1] = a .. ":" .. b end}
	local took = fragment("\t\t\t\t\tif dd.cyclone_until and t < dd.cyclone_until then\n", "\t\t\t\t\tlocal shot_out", env2, "return 'rest'\nend", HEAD)
	assert(took() == nil and env2.run._was_dc_dodge == true and tasks[1] == "dodge:Eul" and env2.run.next_order == 100)
	env2.dd.cyclone_until = nil
	assert(took() == "rest")
end)

check("no cast while stepping after a Mirana stop or during a push flight", function()
	local env = {t = 100, dd = {last_reason = "stop_mirana"}, shared = {}}
	local gate = fragment("\t\t\t\t\tif dd.last_reason == \"stop_mirana\" or (dd.cm_until", "\t\t\t\t\tif ui.fight:Get() and t >= (run.next_dodge_cast", env, "return 'cast'\nend", HEAD)
	assert(gate() == nil)
	env.dd = {last_reason = "force_staff", cm_until = 100.3}
	assert(gate() == nil)
	env.dd.cm_until = 99
	assert(gate() == "cast", "dodge cast blocked")
end)

check("primal close caps the cast point and drops dashes", function()
	local env = {ctx = {dodge_pending = false}, opts = {chain_escape = true}, hero = "hero", now = function() return 100 end,
		run = {_dodger = {primal_close = yes}}}
	fragment("\tif run._dodger and run._dodger.primal_close", "\tlocal hkl = hero_key(hero):lower()", env)
	assert(env.ctx.max_cast_point == 0.12 and env.ctx.no_dash and env.ctx.kiting and env.ctx.chain_escape == false)
	env.ctx, env.run._dodger.primal_close = {dodge_pending = false}, no
	fragment("\tif run._dodger and run._dodger.primal_close", "\tlocal hkl = hero_key(hero):lower()", env)
	assert(env.ctx.max_cast_point == nil and env.ctx.chain_escape == true, "far beast throttled the hero")
end)

check("Largo and Venomancer read wheel pressure", function()
	local pressure = true
	local env = {ctx = {}, hkl = "npc_dota_hero_venomancer", hero = "hero", now = function() return 100 end,
		shared = {dc_dodger_native_active = true}, run = {_dodger = {wheel_pressure = function() return pressure end}},
		Entity = {GetAbsOrigin = function() return {x = 0, y = 0} end}}
	local first = "\tif hkl:find(\"largo\", 1, true) or hkl:find(\"venomancer\", 1, true) then\n"
	fragment(first, "\tlocal largo_state, largo_cp\n", env)
	assert(env.ctx.wheels == true)
	pressure = false
	fragment(first, "\tlocal largo_state, largo_cp\n", env)
	assert(env.ctx.wheels == nil, "clear wheels must leave the cog fallback")
	env.ctx, env.hkl, pressure = {wheels = "unset"}, "npc_dota_hero_axe", true
	fragment(first, "\tlocal largo_state, largo_cp\n", env)
	assert(env.ctx.wheels == "unset")
end)

check("offers and scrolls record their augment credit", function()
	local env = {mult = 1.1, has_great_aug = true, offer = {}, aug_pos = 1000}
	local credit = fragment("\t\tlocal aug_scale\n\t\tif mult >= 1.05 then", "\t\treturn gain + commit_bonus + offer.aug_credit", env, "return offer.aug_credit\nend", HEAD)
	assert(math.abs(credit() - 1200) < 1e-6)
	env.mult, env.has_great_aug = 0.5, false
	assert(math.abs(credit() - 150) < 1e-6)
	local lto = {mult = 1.1, has_great_aug = false, entry = {}, aug_pos = 500}
	local credit2 = fragment("\t\t\tlocal aug_scale = mult >= 1.05", "\t\t\treturn gain + ach_b + entry.aug_credit", lto, "return entry.aug_credit\nend", HEAD)
	assert(credit2() == 500)
end)

check("strategy discounts augment credit on off-plan items", function()
	local B = {is_cap_item = yes, item_cost = function() return 2000 end, path_step = function() return nil end,
		STRAT = {defense = {}, mana_branch = {}, clear = {}, physical = {}}, strat_can_drain = no, late_fill = no,
		same_item = no, clamp = function(v) return v end}
	fragment("function B.strategy_bonus(", "function B.strategy_score(", {B = B, ITEM_DATA = {item_x = {s = {}}}, TOOL_GOLD = {}})
	local function c() return {eq = {}, need = {}, plan = {}, view = {}, round = 5} end
	local o = {item = "item_x", cost = 2000, kind = "offer", aug_credit = 1000}
	assert(B.strategy_bonus(o, 5000, nil, c(), {free = 0}) == 4280, "credit not discounted")
	o.signature_aug = true
	assert(B.strategy_bonus(o, 5000, nil, c(), {free = 0}) == 4800, "signature")
	local planned = c()
	planned.plan.item_x = true
	assert(B.strategy_bonus(o, 5000, nil, planned, {free = 0}) == 5000, "planned item discounted")
	o.is_core = true
	assert(B.strategy_bonus(o, 5000, nil, c(), {free = 0}) == 5000, "core item discounted")
end)

assert(#failed == 0, "\n" .. table.concat(failed, "\n"))
print("r153b escapes OK")
