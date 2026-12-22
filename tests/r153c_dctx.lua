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
	return assert(load((head or "") .. src:sub(i, j - 1) .. (tail or ""), "dctx", "t", setmetatable(env, {__index = _G})))()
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

check("dctx producers fill every field", function()
	local sniper, hw, bex, kstop, satanic, shuk, spell = {}, {}, {}, {}, {}, {}, {}
	local function produce(run, items, backstage)
		local env = {dctx = {items = items}, run = run, fight = {sniper_evade = sniper, hw_evade = hw, bex_evade = bex, shukuchi = shuk},
			ext = {kisses_stop = kstop, light_satanic = satanic}, ui = {fight = {Get = yes}},
			backstage_open = function() return backstage end, spell_user_enabled = spell}
		fragment("			dctx.exit_shot = ", "			dctx.mirana_enabled = ", env)
		return env.dctx
	end
	local d = produce({_is_sniper = true}, true, false)
	assert(d.exit_shot == sniper and d.exit_reason == "stop_assassinate" and d.stop_kisses == nil and d.cookie_enabled == nil)
	assert(d.lifesteal == satanic and d.shukuchi == shuk)
	d = produce({_is_bex = true}, nil, false)
	assert(d.exit_shot == bex and d.exit_reason == "stop_shriek" and d.shukuchi == nil)
	d = produce({_is_hoodwink = true}, true, false)
	assert(d.exit_shot == hw and d.exit_reason == nil)
	d = produce({_is_snapfire = true}, true, false)
	assert(d.exit_shot == nil and d.stop_kisses == kstop and d.cookie_enabled == spell)
	d = produce({_is_snapfire = true}, true, true)
	assert(d.lifesteal == nil and d.shukuchi == nil and d.cookie_enabled == nil and d.stop_kisses == kstop)
end)

check("exit shot ends the dodge on danger only", function()
	local calls = 0
	local function run_tick(q, reason)
		local env = {ctx = {exit_shot = function(_, gt, tag) calls = calls + 1 return gt == 5 and tag == "dc_selfplay" end, exit_reason = reason},
			q = q, def = {gt = 5}, D = {commit = {}, pending = {}}, last_move_x = 1, last_move_y = 1}
		return fragment("	if ctx and ctx.exit_shot and (q.outside_safe", "	local track = q.tracking_soon", env, "\nreturn 'walk'"), env
	end
	local r, env = run_tick({danger = 1}, "stop_assassinate")
	assert(r == true and env.D.state == "escape" and env.D.last_reason == "stop_assassinate" and env.D.active == true)
	assert(env.D.commit == nil and env.D.pending == nil and env.last_move_x == nil)
	r, env = run_tick({danger = 0, outside_safe = true})
	assert(r == true and env.D.last_reason == "release_sharpshooter")
	local before = calls
	r, env = run_tick({danger = 0})
	assert(r == "walk" and calls == before and env.D.state == nil)
end)

check("issue_dodge_move fires the exit shot instead of walking", function()
	local players = 0
	local env = {D = {}, Players = {GetLocal = function() players = players + 1 end}, os = os}
	local move = fragment("local function issue_dodge_move(", "local function count_nearby_barrage(", env, "\nreturn issue_dodge_move")
	assert(move("hero", {x = 1, y = 1}, 0, 0, "why", false, {gt = 3}, nil, {}, {exit_shot = yes}) == true and players == 0)
	assert(move("hero", {x = 1, y = 1}, 0, 0, "why", false, {gt = 3}, nil, {}, {exit_shot = no}) == false and players == 1)
end)

check("shukuchi fires when the spotlight outruns the hero", function()
	local cast = 0
	local env = {D = {}, stall_streak = {n = 0, last_t = 0}, TIER_HEAVY = 3, WHEEL_ORDER = {lag = 0.05}, DODGER_TAG = "dc_dodger",
		face_time = function() return 0.1 end, collect_enemies = function() return nil, nil, 0 end, Log = false,
		NPC = {IsStunned = no, HasState = no, IsChannellingAbility = no}, Enum = {ModifierState = {MODIFIER_STATE_ROOTED = 1}},
		Entity = {GetAbsOrigin = function() return {x = 0, y = 0} end}}
	fragment("function D.light_lag(", "function D.cookie_candidate(", env)
	local ctx = {items = true, shukuchi = function(_, tag) cast = cast + 1 return tag == "dc_dodger" end}
	local q = {safe_zone = {x = 300, y = 0, r = 305, vx = 200, vy = 0}}
	assert(env.D.light_lag(q.safe_zone, 0, 0, 250, false) == true)
	assert(env.D.try_shukuchi("hero", {x = 200, y = 0}, 0, 0, {ms = 250}, q, ctx) == true and cast == 1)
	assert(env.D.try_shukuchi("hero", {x = 200, y = 0}, 0, 0, {ms = 550}, q, ctx) == false and cast == 1)
	assert(env.D.try_shukuchi("hero", {x = 200, y = 0}, 0, 0, {ms = 250}, q, {items = true}) == false)
	q.safe_zone.vx = 0
	assert(env.D.try_shukuchi("hero", {x = 200, y = 0}, 0, 0, {ms = 250}, q, ctx) == false and cast == 1)
end)

check("cookie save holds and fires inside the dodger", function()
	local saves = 0
	local function run_block(ctx, D, extra)
		local env = {ctx = ctx, D = D, rush_door = false, def = {gt = 5}, track = nil, spot_sz = nil, q = {}, ctx_reason = "ok",
			NPC = {IsChannellingAbility = no}, HAZ = {active_list = function() return {1} end}, hpos = {}, live_lat = 0.05}
		for k, v in pairs(extra or {}) do env[k] = v end
		D.cookie_save = function() saves = saves + 1 return true end
		return fragment("	if ctx and ctx.cookie_enabled and not rush_door then", "	local finishing_commit = false", env, "\nreturn 'walk'")
	end
	local D = {cookie_until = 6}
	assert(run_block({cookie_enabled = yes}, D) == true and D.state == "escape" and D.active == true and saves == 0)
	assert(run_block({cookie_enabled = yes}, {}) == true and saves == 1)
	assert(run_block({cookie_enabled = yes}, {}, {spot_sz = {}}) == "walk" and saves == 1)
	assert(run_block({}, {cookie_until = 6}) == "walk" and saves == 1)
end)

check("spotlight stops kisses and marks the light window", function()
	local function run_block(D, ctx)
		local env = {spot_sz = {x = 0, y = 0}, D = D, ctx = ctx, def = {gt = 5}, hero = "hero", last_move_x = 1}
		return fragment("	if spot_sz and D.recentering and ctx and ctx.exit_shot", "	if q.danger <= 0 and not q.outside_safe and can_walk then", env, "\nreturn 'walk'"), env
	end
	local D = {recentering = true}
	local r, env = run_block(D, {stop_kisses = yes})
	assert(r == true and D.last_reason == "spotlight_stop_kisses" and D.issued_step == true and D.light_until == 5.4 and env.last_move_x == nil)
	D = {recentering = true}
	r = run_block(D, {exit_shot = yes, exit_reason = "stop_shriek"})
	assert(r == true and D.last_reason == "stop_shriek" and D.state == "escape")
	D = {recentering = false}
	r = run_block(D, {stop_kisses = yes, exit_shot = yes})
	assert(r == "walk" and D.light_until == 5.4 and D.last_reason == nil)
end)

check("satanic swing inside a calm spotlight", function()
	local hits = 0
	local function run_block(q, D)
		local env = {spot_sz = {x = 0, y = 0}, ctx = {lifesteal = function() hits = hits + 1 return true end}, track = nil, q = q, D = D,
			hx = 0, hy = 0, hpos = {}, def = {gt = 5}, ctx_reason = "ok", hero = "hero", NPC = {IsChannellingAbility = no}}
		D.light_attack_ok = yes
		return fragment("	if spot_sz and ctx and ctx.lifesteal", "	if q.danger <= 0 and not q.outside_safe and not q.spread and not spotlight_drift then", env, "\nreturn 'walk'")
	end
	local D = {}
	assert(run_block({danger = 0}, D) == true and D.state == "lifesteal" and D.last_reason == "spotlight_satanic" and hits == 1)
	D = {}
	assert(run_block({danger = 1}, D) == "walk" and D.state == nil and hits == 1)
	D = {moving_light = true, recentering = true}
	assert(run_block({danger = 0}, D) == "walk" and hits == 1)
end)

check("light satanic attacks only well inside the light", function()
	local orders, steps = {}, 0
	local target = {npc = "enemy", x = 300, y = 0, hp = 100}
	local env = {ext = {in_main_slots = yes, kisses_active = no, satanic_step = function() steps = steps + 1 end, swing_note = function() end},
		NPC = {HasModifier = no, GetItem = function() return "satanic" end, GetMana = function() return 100 end, HasState = no, IsStunned = no,
			IsChannellingAbility = no, GetAttackRange = function() return 600 end, GetAttackRangeBonus = zero, IsRanged = yes, GetHullRadius = function() return 24 end, GetUnitName = function(n) return n end, IsBoss = no},
		Ability = {IsCastable = yes}, Enum = {ModifierState = {}}, hp_frac = function() return 0.4 end, ui = {items = {Get = yes}},
		fight = {item_buff_active = no, largo_active = no, kk_ship_pending = no, enemies = function() return {target} end, dist = d2},
		shared = {}, spot = {point_hazard = zero}, TAG = "dc_selfplay", Entity = {IsAlive = yes, IsDormant = no}, clear_line = yes,
		Vector = function(x, y, z) return {x = x, y = y, z = z} end, attack_point = function() return 0.3 end, face_time = function() return 0.1 end,
		attack_interval = function() return 1 end, run = {}, ORDER = {DOTA_UNIT_ORDER_ATTACK_TARGET = 4}, set_task = function() end,
		order = function(kind, npc) orders[#orders + 1] = npc return true, nil, false end}
	fragment("function ext.light_satanic(hero, pos, t, light)", "function ext.jam_breakout(", env)
	fragment("function ext.swing_order(", "function ext.swing_note(", env)
	local light = {x = 0, y = 0, r = 305, vx = 0, vy = 0}
	assert(env.ext.light_satanic("hero", {x = 0, y = 0}, 5, light) == true and orders[1] == "enemy" and steps == 1 and env.run.swing.target == "enemy")
	env.run = {}
	assert(env.ext.light_satanic("hero", {x = 250, y = 0}, 6, light) == false and #orders == 1)
	env.shared.dc_dodger_pending = {}
	assert(env.ext.light_satanic("hero", {x = 0, y = 0}, 7, light) == false and #orders == 1)
end)

check("combat spell gate blocks snapfire during cookie guard and light", function()
	local dd = {}
	local names = {kisses = "snapfire_mortimer_kisses_dc", cookie = "snapfire_firesnap_cookie_dc", other = "snapfire_lil_shredder", scatter = "snapfire_scatterblast_dc"}
	local env = {PILOT = {spell_ok = yes}, run = {_is_snapfire = true, _dodger = dd}, now = function() return 10 end, ext = {}, spot = {}, shared = {},
		Heroes = {GetLocal = function() return "hero" end}, NPC = {HasModifier = no}, Ability = {GetName = function(ab) return names[ab] end},
		spell_user_enabled = no}
	fragment("function PILOT.combat_spell_ok(ab)", "function ext.light_satanic(", env)
	local ok = env.PILOT.combat_spell_ok
	assert(ok("cookie") and ok("kisses") and ok("other"))
	dd.running, dd.cookie_guard = true, 10.1
	assert(not ok("cookie") and ok("kisses"))
	dd.running, dd.light_until = false, 10.3
	assert(ok("cookie") and not ok("kisses") and ok("other"))
	dd.light_until, env.ext.satanic_t = nil, 9.8
	assert(not ok("cookie") and not ok("scatter") and not ok("kisses") and ok("other"))
end)

check("dodger reset clears cookie and light state", function()
	local D = {cookie_guard = 1, cookie_until = 2, cookie_poll = 3, light_until = 4}
	fragment("function D.reset()", "function D.set_preview(on)", {D = D, shared = {}})
	D.reset()
	assert(D.cookie_guard == nil and D.cookie_until == nil and D.cookie_poll == nil and D.light_until == nil and D.state == "idle")
end)

check("selfplay yields to cookie, exit shots and lifesteal after a dodge", function()
	local function run_block(dd)
		return fragment("					if dd.last_reason == \"stop_mirana\" or (dd.cm_until", "					if ui.fight:Get() and t >= (run.next_dodge_cast or 0)", {dd = dd, t = 5, shared = {}}, "\nreturn 'cast'")
	end
	assert(run_block({last_reason = "stop_shriek"}) == nil)
	assert(run_block({last_reason = "spotlight_stop_kisses"}) == nil)
	assert(run_block({last_reason = "cookie_self", cookie_until = 6}) == nil)
	assert(run_block({last_reason = "cookie_self", cookie_until = 4}) == "cast")
	assert(run_block({last_reason = "move"}) == "cast")
	assert(fragment("					if dd.state == \"lifesteal\" then return end", "					if dd.last_reason == \"stop_mirana\" then", {dd = {state = "lifesteal"}}, "\nreturn 'go'") == nil)
end)

check("wind ally waits for the dodger and throttles per owner", function()
	local lookups = 0
	local rd = {shared = {}}
	local alive = true
	local env = {rd = rd, Entity = {IsAlive = function() return alive end}, NPC = {GetItem = function() lookups = lookups + 1 end}}
	local wind = fragment("function fight.wind_ally(hero, t, tag, push)", "\nend\n", env, "\nend\nreturn fight.wind_ally", "local fight = {}\n")
	assert(wind("a", 1) == false and lookups == 1 and rd.wind_owner == "a")
	assert(wind("a", 1.05) == false and lookups == 1)
	assert(wind("b", 1.05) == false and lookups == 2)
	rd.shared.dc_dodger_pending = {}
	assert(wind("c", 2) == false and lookups == 2)
	rd.shared.dc_dodger_pending, alive = nil, false
	assert(wind("c", 2) == false and lookups == 2)
	alive = true
	assert(wind("c", 2) == false and lookups == 3)
end)

assert(#failed == 0, "\n" .. table.concat(failed, "\n"))
print("r153c dctx OK")
