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
	return assert(load((head or "") .. src:sub(i, j - 1) .. (tail or ""), "r60", "t", setmetatable(env, {__index = _G})))()
end
local function between(first, last)
	local i, j = span(first, last)
	return src:sub(i + #first, j - 1)
end
local failed = {}
local function check(name, fn)
	local ok, err = pcall(fn)
	if not ok then failed[#failed + 1] = name .. ": " .. tostring(err) end
end
local function noop() end
local function yes() return true end
local function no() return false end

local CARNIVAL = "Miscellaneous|Other|Dark Carnival|Main|Dodger|Enable Dodger"
local GLOBAL = "General|Main|Dodger|Main|General|Enable"

local function umbrella(opt)
	opt = opt or {}
	local clock = {t = opt.t or 100}
	local events, logs, cfg = {}, {}, {["dc_pilot.umb_dodge_held"] = opt.held}
	local function widget(name, v)
		local w = {v = v, sets = {}, refuse = false, throws = false}
		function w:Get() return self.v end
		function w:Set(x)
			self.sets[#self.sets + 1] = x
			events[#events + 1] = name .. ":" .. tostring(x)
			if self.throws then error("menu rebuilt") end
			if self.refuse then return false end
			self.v = x
			return true
		end
		return w
	end
	local wid = {carnival = widget("carnival", opt.carnival), global = widget("global", opt.global), main = widget("main", true)}
	local paths = {[CARNIVAL] = opt.carnival ~= nil and wid.carnival or nil, [GLOBAL] = opt.global ~= nil and wid.global or nil,
		["Miscellaneous|Other|Dark Carnival|Main|General|Enable Dark Carnival"] = wid.main}
	local D = {}
	D.reset = function() D.running = false end
	local hud = {HasClass = no, GetClassList = function() return {"combat_3_frogs"} end}
	local env
	env = {
		ext = {umb_next_poll = 0, cb_dodger_next = 0}, run = {}, shared = {}, D = D,
		ui = {umb_status = {ForceLocalization = noop, Visible = noop},
			umb_back = {SetCallback = function(self, fn) self.cb = fn end},
			manual_saves = {Get = no}},
		ORDER = {}, language_code = "en", log = noop,
		Menu = {Find = function(...) return paths[table.concat({...}, "|")] end},
		Config = {
			ReadInt = function(a, b, d) if opt.unreadable then return d end local v = cfg[a .. "." .. b] if v == nil then return d end return v end,
			WriteInt = function(a, b, v)
				if opt.refuse_write == "error" then error("config locked") end
				if opt.refuse_write == "silent" then return true end
				if opt.refuse_write then return false end
				cfg[a .. "." .. b] = v
				return true
			end,
		},
		Log = {Write = function(s) logs[#logs + 1] = s end},
		os = setmetatable({clock = function() return clock.t end}, {__index = os}),
		in_mode = yes, combo_held = no,
		Heroes = {GetLocal = function() return "hero" end}, Entity = {IsAlive = yes},
		GameRules = {GetGameState = function() return 5 end, IsPaused = no},
		Enum = {GameState = {DOTA_GAMERULES_STATE_GAME_IN_PROGRESS = 5}},
		hud_panel = function() return hud end,
		STATS = {read_difficulty = function() return 3 end},
		NPC = {GetAttackRange = function() return 600 end, GetAttackRangeBonus = function() return 0 end},
		__require = function(name) assert(name == "assets.dc_dodger", name) return D end,
		tick_scan = {}, clear_motion = noop, gt_now = function() return clock.t end,
		check_context = function() return true, true, "" end,
		fight = {largo_results = noop, void_phase = nil}, plates = {interact = {cancel = noop}}, set_task = noop,
	}
	env.shared.dodger_custom = function() return opt.custom ~= false end
	fragment("function ext.probe_umbrella()", "function ext.dodge_step(t, issued)", env)
	assert(load(between("\tif spent > (run.think_ms or 0) then run.think_ms = spent end\nend\n", "function plates.cm_cycle(hero, t)"),
		"r60y", "t", env))()
	fragment("function D.tick(hero, ctx)", "\tif not can_walk then clear_motion() end\n", env,
		"\tevents[#events + 1] = 'moves'\n\tD.reached_moves = true\n\treturn true\nend\n")
	env.events = events
	env.ext.release_dodge = function() env.ext.custom_live = false end
	local body = fragment("local function selfplay_on_update_body()\n", "\trun._ui_en = true\n", env, "end\nreturn selfplay_on_update_body")
	env.ui.enable = {Get = function() return opt.autoplay == true end}
	env.ui.manual_dodge = {Get = function() return opt.manual == true end}
	return {env = env, ext = env.ext, D = D, w = wid, paths = paths, widget = widget, opt = opt, cfg = cfg, logs = logs, events = events, clock = clock, body = body,
		manual = function() env.run._manual_dctx = env.run._manual_dctx or {} env.ext.manual_dodge() end}
end

local function step(u, dt, fn)
	u.clock.t = u.clock.t + dt
	fn()
end

local function swap(u, path, key, value)
	local w = u.widget(key .. "2", value)
	u.paths[path], u.w[key .. "2"] = w, w
	return w
end

check("a rebuilt Umbrella menu gives the custom dodger new switches to turn off before it steers", function()
	local u = umbrella({carnival = true, global = true})
	u.manual()
	assert(u.w.carnival.v == false and u.w.global.v == false and u.D.reached_moves, "setup")
	local c, g = swap(u, CARNIVAL, "carnival", true), swap(u, GLOBAL, "global", true)
	u.D.reached_moves = nil
	step(u, 0.3, u.manual)
	assert(c.v == false and g.v == false, "both dodgers steer after the menu was rebuilt")
	assert(u.D.reached_moves and u.cfg["dc_pilot.umb_dodge_held"] == 3, "takeover")
	c.refuse, c.v = true, true
	u.D.reached_moves = nil
	step(u, 0.3, u.manual)
	assert(c.v == true and not u.D.reached_moves and u.D.last_reason == "umbrella", "steered next to a live Umbrella dodger")
end)

check("a switch that moved to another menu path is taken over on the next checks", function()
	local u = umbrella({carnival = true, global = false})
	u.manual()
	u.paths[CARNIVAL] = nil
	local w = u.widget("moved", true)
	u.paths["Miscellaneous|Dark Carnival|||Dodger|Enable Dodger"] = w
	for _ = 1, 3 do step(u, 0.3, u.manual) end
	assert(w.v == false, "the moved switch stayed on")
end)

check("restore goes to the switch that is in the menu now", function()
	local u = umbrella({carnival = true, global = false})
	u.manual()
	local w = swap(u, CARNIVAL, "carnival", false)
	step(u, 0.1, u.ext.release_manual)
	assert(w.v == true, "restore went to a dead widget")
	assert(#u.w.carnival.sets == 1, "the dead widget was toggled again")
	assert(not u.ext.chg_off and u.cfg["dc_pilot.umb_dodge_held"] == 0, "record")
end)

check("control: a switch that left the menu keeps its record until it is back", function()
	local u = umbrella({carnival = true, global = false})
	u.manual()
	u.paths[CARNIVAL] = nil
	for _ = 1, 10 do step(u, 0.3, u.body) end
	assert(u.cfg["dc_pilot.umb_dodge_held"] == 1 and u.ext.chg_off, "record dropped with the switch gone")
	local w = swap(u, CARNIVAL, "carnival", false)
	for _ = 1, 20 do step(u, 0.3, u.body) end
	assert(w.v == true and u.cfg["dc_pilot.umb_dodge_held"] == 0, "switch not restored after it came back")
end)

check("control: an untouched menu is not toggled again", function()
	local u = umbrella({carnival = true, global = true})
	for _ = 1, 20 do step(u, 0.3, u.manual) end
	assert(#u.w.carnival.sets == 1 and #u.w.global.sets == 1, "switch toggled repeatedly")
end)

for _, mode in ipairs({true, "silent", "error"}) do
	check("a refused clear of the held record is repeated until it reads back, mode " .. tostring(mode), function()
		local u = umbrella({carnival = true, global = true})
		u.manual()
		assert(u.cfg["dc_pilot.umb_dodge_held"] == 3, "setup")
		u.opt.refuse_write = mode
		step(u, 0.1, u.ext.release_manual)
		assert(u.w.carnival.v == true and u.w.global.v == true, "switches not restored")
		assert(u.cfg["dc_pilot.umb_dodge_held"] == 3, "mock")
		u.w.carnival.v, u.w.global.v = false, false
		local sets = #u.w.carnival.sets + #u.w.global.sets
		u.opt.refuse_write = nil
		for _ = 1, 30 do step(u, 0.1, u.body) end
		assert(u.cfg["dc_pilot.umb_dodge_held"] == 0, "stale record survives: " .. tostring(u.cfg["dc_pilot.umb_dodge_held"]))
		assert(#u.w.carnival.sets + #u.w.global.sets == sets, "clearing the record touched the user's switches")
		local r = umbrella({carnival = false, global = false, held = u.cfg["dc_pilot.umb_dodge_held"]})
		for _ = 1, 10 do step(r, 0.1, r.body) end
		assert(r.w.carnival.v == false and r.w.global.v == false, "restart turned on what the user switched off")
	end)
end

check("control: a refused clear is retried at a low rate and never toggles a switch", function()
	local u = umbrella({carnival = true, global = false})
	u.manual()
	u.opt.refuse_write = true
	step(u, 0.1, u.ext.release_manual)
	local writes = 0
	local write = u.env.Config.WriteInt
	u.env.Config.WriteInt = function(...) writes = writes + 1 return write(...) end
	for _ = 1, 100 do step(u, 0.1, u.body) end
	assert(writes >= 5 and writes <= 30, "retry cadence " .. writes)
	assert(#u.w.carnival.sets == 2 and #u.w.global.sets == 0, "toggled")
end)

check("control: old held records of one switch still restore that switch only", function()
	for held, key in pairs({[1] = "carnival", [2] = "global"}) do
		local u = umbrella({carnival = false, global = false, held = held})
		for _ = 1, 5 do step(u, 0.1, u.body) end
		assert(u.w[key].v == true, key .. " not restored")
		assert(#u.w[key == "carnival" and "global" or "carnival"].sets == 0, "wrong switch for " .. held)
		assert(u.cfg["dc_pilot.umb_dodge_held"] == 0, "record")
	end
end)

local function cut(first, last)
	local i, j = span(first, last)
	return src:sub(i, j - 1)
end

local CHUNK = "local __loaders, __loaded = {}, {}\nlocal function __require(name)\n\tlocal m = __loaded[name]\n\tif m == nil then\n\t\tm = assert(__loaders[name], name)()\n\t\t__loaded[name] = m\n\tend\n\treturn m\nend\n"
	.. "__loaders['assets.dc_fight'] = function() return setmetatable({has_relic = function(_, key) return relics[key] == true end}, {__index = function() return function() return nil end end}) end\n"
	.. cut('__loaders["assets.dc_shared"] = function()', '__loaders["assets.dc_net"] = function()')
	.. cut('__loaders["assets.dc_escape"] = function()', '__modules[#__modules + 1] = {"hazard"')
	.. "return __require"

local nils = {__index = function() return function() return nil end end}
local function mock(t) return setmetatable(t, nils) end

local function arena()
	local w = {T = 100, pos = {}, alive = {}, orders = {}, relics = {}, mods = {}, ms = 300, hero = {id = "hero"}, lich = {id = "lich"}}
	local pos, alive, hero = w.pos, w.alive, w.hero
	local env = {
		relics = w.relics,
		GlobalVars = {GetFrameCount = function() return w.frame end},
		os = {clock = function() return w.T end, time = os.time, date = os.date},
		GameRules = mock({GetGameTime = function() return w.T end, IsPaused = function() return false end}),
		Engine = mock({GetLevelNameShort = function() return "dark_carnival" end}),
		Entity = mock({
			IsEntity = function(e) return pos[e] ~= nil end,
			IsAlive = function(e) return alive[e] == true end,
			IsDormant = function() return false end,
			GetAbsOrigin = function(e) local p = pos[e] return p and {x = p.x, y = p.y, z = 0} end,
			GetTeamNum = function(e) return e == hero and 2 or 3 end,
			GetHealth = function() return 1000 end, GetMaxHealth = function() return 1000 end,
		}),
		NPC = mock({
			HasState = function() return false end, HasModifier = function(_, m) return w.mods[m] == true end,
			IsStunned = function() return false end, IsChannellingAbility = function() return false end,
			IsRunning = function() return false end, IsAttacking = function() return false end,
			GetMoveSpeed = function() return w.ms end,
		}),
		NPCs = mock({InRadius = function(p, r)
			local out = {}
			for e, q in pairs(pos) do
				if e ~= hero and (q.x - p.x) ^ 2 + (q.y - p.y) ^ 2 <= r * r then out[#out + 1] = e end
			end
			return out
		end}),
		Modifier = mock({}),
		Players = mock({GetLocal = function() return "player" end}),
		Player = mock({PrepareUnitOrders = function(_, kind, _, dest)
			w.orders[#w.orders + 1] = {kind = kind, x = dest and dest.x, y = dest and dest.y, t = w.T}
			return true
		end}),
		Vector = function(x, y, z) return {x = x or 0, y = y or 0, z = z or 0} end,
		Color = function(...) return {...} end,
		Enum = {
			UnitOrder = {DOTA_UNIT_ORDER_MOVE_TO_POSITION = 1, DOTA_UNIT_ORDER_ATTACK_MOVE = 3, DOTA_UNIT_ORDER_ATTACK_TARGET = 4,
				DOTA_UNIT_ORDER_HOLD_POSITION = 10, DOTA_UNIT_ORDER_STOP = 21},
			PlayerOrderIssuer = {DOTA_ORDER_ISSUER_PASSED_UNIT_ONLY = 3},
			TeamType = {TEAM_ENEMY = 1, TEAM_FRIEND = 0, TEAM_BOTH = 2},
			ModifierState = {},
		},
	}
	setmetatable(env, {__index = _G})
	local req = assert(load(CHUNK, "r60", "t", env))()
	req("assets.dc_shared").nav_grid_ok = function() return true end
	w.HAZ, w.D = req("assets.dc_hazard"), req("assets.dc_dodger")
	pos[hero], alive[hero] = {x = 0, y = 0}, true
	alive[w.lich] = true
	function w.tick() return w.D.tick(hero, {diff = 3, encounter = "combat_wheels"}) end
	function w.new_orders(n) local out = {} for i = n + 1, #w.orders do out[#out + 1] = w.orders[i] end return out end
	return w
end

local function speeds(w)
	local seen = {}
	local eval = w.HAZ.eval_segment
	w.HAZ.eval_segment = function(x, y, x1, y1, t, ms, filter, turn, wheels, ...)
		seen[#seen + 1] = {ms = ms, other = wheels and wheels.other_ms}
		return eval(x, y, x1, y1, t, ms, filter, turn, wheels, ...)
	end
	w.D.filter_order(w.hero, 1, nil, {x = 400, y = 0, z = 0}, 3, {})
	w.HAZ.eval_segment = eval
	return assert(seen[1], "path was not evaluated")
end

local function swing(relic)
	local w = arena()
	w.relics.oyo_malt_draught = relic
	w.ms = 300
	for _ = 1, 10 do w.T = w.T + 0.1 w.tick() end
	w.ms = 400
	for _ = 1, 10 do w.T = w.T + 0.1 w.tick() end
	return w
end

check("Oyo Malt Draught: a dodge is planned for the slow half of the speed swing", function()
	local w = swing(true)
	local s = speeds(w)
	assert(math.abs(s.ms - 300) < 0.01 and s.other == 400, "planned at " .. tostring(s.ms) .. "/" .. tostring(s.other))
	w.D.oracle_lethal("ally", 3)
	w.T = w.T + 2.5
	s = speeds(w)
	assert(s.ms == 400 and s.other == nil, "an old swing still slows the plan")
end)

check("control: a speed change without the souvenir, or too large for it, keeps the live speed", function()
	local s = speeds(swing(false))
	assert(s.ms == 400 and s.other == nil, "slowed without the souvenir")
	local w = arena()
	w.relics.oyo_malt_draught = true
	w.tick()
	w.ms, w.T = 550, w.T + 0.1
	s = speeds(w)
	assert(s.ms == 550 and s.other == nil, "haste taken for the swing")
end)

check("a frozen frame counter does not freeze the hero snapshot", function()
	local w = arena()
	w.frame = 7
	assert(speeds(w).ms == 300, "setup")
	w.ms, w.T = 450, w.T + 1
	assert(speeds(w).ms == 450, "stale snapshot reused")
	w.ms = 500
	assert(speeds(w).ms == 450, "control: one frame at one time is one snapshot")
end)

check("Eul flight forgets the step planned before the lift", function()
	local w = arena()
	w.mods.modifier_eul_cyclone = true
	w.D.commit, w.D.volley_path, w.D.last_escape_step = {x = 1, y = 1}, {x = 1, y = 1}, {x = 1, y = 1}
	local up, name = w.D.air_tick(w.hero, w.T)
	assert(up == true and name == "Eul" and w.D.commit == nil, "setup")
	assert(w.D.volley_path == nil and w.D.last_escape_step == nil, "a step from the ground survived the flight")
end)

local function between_wheels(expires)
	local w = arena()
	local list = w.HAZ.active_list()
	list[#list + 1] = {id = "row", layer = "lin", sh = "capsule", wheel = true, t = w.HAZ.TIER_LETHAL, dt = "phys", dmax = 900,
		x = -300, y = -420, z = 0, vx = 600, vy = 0, ux = 1, uy = 0, spd = 600, dist = 2500, w = 70, t0 = w.T, t_exp = w.T + 4,
		exact_tti = false, label = "wheel"}
	w.D.intent = "fight"
	w.D.commit = {x = 0, y = 20, z = 0, sent = true, started = w.T - 0.4, set_t = w.T - 0.4, stall_t = w.T, remaining = 20, initial_dist = 160,
		start_x = 0, start_y = -140, wheel = true, obs_gt = w.T - 0.03, obs_x = 0, obs_y = -4, hero = w.hero, stage = "combat_wheels",
		continuation = {x = 90, y = 160, z = 0, ft = 0.05, expires = w.T + expires}}
	return w, w.tick()
end

check("the second leg of a two-step wheel crossing is walked as planned", function()
	local w, took = between_wheels(0.3)
	local o = w.orders[#w.orders]
	assert(took == true and o and o.kind == 1, "the crossing stopped at its waypoint: " .. tostring(took) .. " " .. tostring(w.D.last_reason))
	assert(math.abs(o.x - 90) < 1 and math.abs(o.y - 160) < 1, "went to " .. o.x .. "," .. o.y)
end)

check("control: an expired second leg is not walked", function()
	local w = between_wheels(-0.1)
	local o = w.orders[#w.orders]
	assert(not o or math.abs(o.x - 90) > 1 or math.abs(o.y - 160) > 1, "walked an expired leg")
end)

local function boxed_lane(relic)
	local w = arena()
	w.relics.spectral_prowlers = relic
	for i, p in ipairs({{-110, 0}, {-95, 55}, {-95, -55}, {-55, 95}, {-55, -95}, {0, 110}, {0, -110}, {110, 0}, {95, 55}, {95, -55}, {55, 95}, {55, -95}}) do
		local id = "body" .. i
		w.pos[id], w.alive[id] = {x = p[1], y = p[2]}, true
	end
	local list = w.HAZ.active_list()
	list[#list + 1] = {id = "cf", layer = "cast", sh = "capsule", chain_frost = true, t = w.HAZ.TIER_LETHAL, dt = "magic",
		dmax = 1550, x = 0, y = -1000, z = 0, ux = 0, uy = 1, dist = 3000, w = 75, spd = 700,
		exact_tti = false, t0 = w.T, t_hit = w.T + 0.6, t_exp = w.T + 0.9, label = "chain_frost"}
	w.tick()
	return w.orders[#w.orders]
end

check("Spectral Prowlers walks out of a ring of bodies", function()
	local o = boxed_lane(true)
	assert(o and o.kind == 1 and math.abs(o.x) > 105, "treated as body-blocked: " .. tostring(o and o.x))
end)

check("control: without Spectral Prowlers the ring stays closed", function()
	local o = boxed_lane(false)
	assert(not o or math.abs(o.x) <= 105, "walked through bodies to " .. tostring(o and o.x))
end)

if #failed > 0 then error(table.concat(failed, "\n")) end
print("r60 dodger OK")
