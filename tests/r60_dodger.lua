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

local STATE = {MODIFIER_STATE_INVULNERABLE = 8, MODIFIER_STATE_UNTARGETABLE = 21, MODIFIER_STATE_OUT_OF_GAME = 31, MODIFIER_STATE_MAGIC_IMMUNE = 9,
	MODIFIER_STATE_SILENCED = 3, MODIFIER_STATE_MUTED = 4, MODIFIER_STATE_HEXED = 6, MODIFIER_STATE_ROOTED = 0, MODIFIER_STATE_DISARMED = 1}

local function squad()
	local w = {T = 100, casts = {}, items = {}, units = {}}
	local function unit(id, x, y, o)
		local u = {id = id, name = "npc_" .. id, x = x, y = y, team = 2, hp = 1000, max = 1000, states = {}, mods = {}, fx = 1, fy = 0, hero = true}
		for k, v in pairs(o or {}) do u[k] = v end
		w.units[#w.units + 1] = u
		return u
	end
	w.unit = unit
	local ids, n = {}, 0
	local function index(e)
		if not ids[e] then n = n + 1 ids[e] = n end
		return ids[e]
	end
	local hero = unit("hero", 0, 0)
	w.hero = hero
	local env = {
		GlobalVars = {GetFrameCount = function() return math.floor(w.T * 1000) end},
		os = {clock = function() return w.T end, time = os.time, date = os.date},
		GameRules = mock({GetGameTime = function() return w.T end, IsPaused = no}),
		Engine = mock({GetLevelNameShort = function() return "dark_carnival" end}),
		Entities = mock({Contains = yes}),
		Entity = mock({
			IsEntity = function(e) return type(e) == "table" end, IsNPC = function(e) return e.max ~= nil end, IsAbility = function(e) return e.item == true end,
			IsHero = function(e) return e.hero == true end,
			IsAlive = function(e) return (e.hp or 0) > 0 end, IsDormant = no,
			GetIndex = index, GetTeamNum = function(e) return e.team end, IsSameTeam = function(a, b) return a.team == b.team end,
			GetAbsOrigin = function(e) return {x = e.x, y = e.y, z = 0} end,
			GetRotation = function(e) return {GetForward = function() return {x = e.fx, y = e.fy, z = 0} end} end,
			GetHealth = function(e) return e.hp end, GetMaxHealth = function(e) return e.max end,
			GetField = function(e, key) if key == "m_iCurrentCharges" then return e.charges or 0 end end,
		}),
		NPC = mock({
			HasState = function(u, st) return u.states[st] == true end, HasModifier = function(u, m) return u.mods[m] == true end,
			IsStunned = function(u) return u.stunned == true end, IsChannellingAbility = no, IsIllusion = no, IsWaitingToSpawn = no,
			IsHero = function(u) return u.hero == true end, IsBoss = function(u) return u.boss == true end, IsAncient = no, IsVisible = yes, IsRanged = no,
			IsRunning = function(u) return u.run == true end, IsAttacking = function(u) return u.attacking == true end,
			GetMoveSpeed = function() return 300 end, GetHullRadius = function() return 24 end, GetMana = function() return 800 end,
			GetMaxMana = function() return 1000 end, GetUnitName = function(u) return u.name end, GetAttackRange = function(u) return u.range or 150 end,
			GetMinDamage = function(u) return u.dmg or 10 end, GetCastRangeBonus = function() return 0 end,
			GetTimeToFacePosition = function() return 0 end,
			GetItemByIndex = function(_, slot) return w.items[slot + 1] end,
			GetItem = function(_, name) for _, it in ipairs(w.items) do if it.name == name then return it end end end,
		}),
		NPCs = mock({GetAll = function() return w.units end, InRadius = function(p, r)
			local out = {}
			for _, u in ipairs(w.units) do if (u.x - p.x) ^ 2 + (u.y - p.y) ^ 2 <= r * r then out[#out + 1] = u end end
			return out
		end}),
		Heroes = mock({GetLocal = function() return hero end, GetAll = function()
			local out = {}
			for _, u in ipairs(w.units) do if u.hero then out[#out + 1] = u end end
			return out
		end}),
		Ability = mock({
			GetName = function(it) return it.name end, GetLevel = function() return 1 end, IsPassive = no, IsHidden = no, IsActivated = yes,
			GetBehavior = function(it) return it.beh or 4 end, IsCastable = function(it) return w.T >= (it.ready or 0) end,
			GetCooldown = function(it) return math.max(0, (it.ready or 0) - w.T) end, GetCastRange = function() return 900 end,
			GetCastPoint = function() return 0 end, GetTargetTeam = function(it) return it.team or 0 end,
			GetLevelSpecialValueFor = function(it, key) return it.special and it.special[key] or 0 end,
			CastNoTarget = function(it) w.casts[#w.casts + 1] = it.name it.ready = w.T + 30 return true end,
			CastTarget = function(it, target) w.casts[#w.casts + 1] = it.name .. ">" .. target.id it.ready = w.T + 30 return true end,
		}),
		Modifier = mock({}), Player = mock({}), Players = mock({GetLocal = function() return "player" end}),
		Vector = function(x, y, z) return {x = x or 0, y = y or 0, z = z or 0} end, Color = function(...) return {...} end,
		Enum = setmetatable({ModifierState = STATE, TeamType = {TEAM_ENEMY = 0, TEAM_BOTH = 1, TEAM_FRIEND = 2}}, {__index = function() return {} end}),
	}
	setmetatable(env, {__index = _G})
	local at = assert(src:find("local __modules = {}", 1, true))
	local req = assert(load(src:sub(1, at - 1) .. "\nreturn __require", "r60 saves", "t", env))()
	w.shared, w.HAZ, w.D, w.fight = req("assets.dc_shared"), req("assets.dc_hazard"), req("assets.dc_dodger"), req("assets.dc_fight")
	w.shared.nav_grid_ok = yes
	function w.item(name, o)
		local it = {item = true, name = name}
		for k, v in pairs(o or {}) do it[k] = v end
		w.items[#w.items + 1] = it
		return it
	end
	function w.hazard(h)
		h.id, h.t, h.dt, h.z = "h" .. #w.HAZ.active_list(), h.t or 2, h.dt or "magic", 0
		local list = w.HAZ.active_list()
		list[#list + 1] = h
		return h
	end
	function w.wheel(x, y, ux, uy)
		return w.hazard({layer = "lin", sh = "capsule", wheel = true, t = 3, dt = "pure", dmax = 900, x = x, y = y, vx = ux * 600, vy = uy * 600, ux = ux, uy = uy,
			spd = 600, dist = 2500, w = 70, t0 = w.T, t_exp = w.T + 4, exact_tti = true, label = "wheel"})
	end
	function w.save(o) w.T = w.T + 0.1 return w.fight.reactive_defense_tick(hero, "dc_selfplay", false, o or {items = true}) end
	return w
end

local WIND = {items = true, ally_wind = true}

local function lift(o)
	local w = squad()
	w.item("item_wind_waker", {beh = 8, team = o.team})
	local ally = w.unit("ally", 300, 0, o.ally)
	for k, v in pairs(o.hero or {}) do w.hero[k] = v end
	w.wheel(300, o.gap or 160, 0, -1)
	if o.own then w.wheel(0, -o.own, 0, 1) end
	w.T = w.T + 0.01
	w.fight.reactive_defense_tick(w.hero, "dc_selfplay", false, WIND)
	return w.casts[1], ally
end

check("Wind Waker lifts a teammate running into a wheel in time", function()
	local lead = squad().D.cyclone_window({item = true, name = "item_wind_waker"}, true)
	local gap = 94 + 900 * (lead - 0.01)
	assert(lift({gap = gap, ally = {run = true, fx = 0, fy = 1}}) == "item_wind_waker>ally", "waited for the standing-still contact")
	assert(lift({gap = gap}) == nil, "control: a standing teammate still has time")
	gap = 94 + 600 * 0.11
	assert(lift({gap = gap, ally = {run = true, fx = 0, fy = -1}}) == nil, "lifted a teammate outrunning the wheel")
	assert(lift({gap = gap}) == "item_wind_waker>ally", "control: a standing teammate is lifted")
end)

check("Wind Waker stays for a hero who runs into his own wheel", function()
	local own = 94 + 600 * 1.1
	assert(lift({own = own, hero = {run = true, fx = 0, fy = -1}}) == nil, "spent on a teammate with an own wheel ahead")
	assert(lift({own = own}) == "item_wind_waker>ally", "control: a far wheel does not hold the item for a standing hero")
end)

check("Wind Waker is not aimed at an untargetable teammate or by a hero who is out of the game", function()
	assert(lift({ally = {states = {[STATE.MODIFIER_STATE_UNTARGETABLE] = true}}}) == nil, "untargetable teammate")
	assert(lift({hero = {mods = {modifier_eul_cyclone = true}}}) == nil, "hero in the air")
	assert(lift({team = 2}) == nil, "item that takes enemies only")
	assert(lift({team = 1}) == "item_wind_waker>ally", "control")
end)

local function foe(w, id, x, y, o)
	local e = w.unit(id, x, y, {team = 3, hero = false, fx = -1})
	for k, v in pairs(o or {}) do e[k] = v end
	return e
end

check("a pure barrier waits until the wheel is about to hit", function()
	local w = squad()
	w.item("item_dc_arcanists_armor")
	w.wheel(94 + 600 * 0.9, 0, -1, 0)
	w.save()
	assert(#w.casts == 0, "spent 0.8 s before the hit")
	for _ = 1, 4 do w.save() end
	assert(w.casts[1] == "item_dc_arcanists_armor", "control: never cast")
end)

check("a second aura of the same kind is kept while the first one runs", function()
	local w = squad()
	w.item("item_crimson_guard", {special = {duration = 7}})
	w.item("item_dc_vermillion_robe", {special = {duration = 7}})
	foe(w, "bruiser", 100, 0, {attacking = true, boss = true, dmg = 200})
	for _ = 1, 20 do w.save() end
	assert(#w.casts == 1, "both auras spent together: " .. table.concat(w.casts, ","))
	for _ = 1, 60 do w.save() end
	assert(#w.casts == 2, "control: the second aura is used after the first")
end)

check("a team barrier covers a teammate anywhere in its radius", function()
	local function run(x)
		local w = squad()
		w.item("item_dc_arcanists_armor", {special = {barrier_radius = 1200}})
		w.unit("ally", x, 0)
		w.wheel(x, 94 + 600 * 0.5, 0, -1)
		w.save()
		return w.casts[1]
	end
	assert(run(1100) == "item_dc_arcanists_armor", "teammate at 1100 ignored")
	assert(run(1300) == nil, "control: out of radius")
end)

check("Vermillion Robe burns a pack, Crimson Guard waits for attacks", function()
	local function run(name)
		local w = squad()
		w.item(name)
		for i = 1, 3 do foe(w, "pack" .. i, 700, i * 60) end
		w.save()
		return w.casts[1]
	end
	assert(run("item_dc_vermillion_robe") == "item_dc_vermillion_robe", "pack ignored")
	assert(run("item_crimson_guard") == nil, "control: no attack to block")
end)

local function hurt(items, x, tag)
	local w = squad()
	w.hero.hp = 250
	for _, name in ipairs(items) do w.item(name) end
	foe(w, "bruiser", x, 0)
	w.T = w.T + 0.1
	w.fight.reactive_defense_tick(w.hero, tag or "dc_selfplay", false, {items = true})
	return w.casts[1]
end

check("panic leaves attack and magic auras to their own threat check", function()
	assert(hurt({"item_crimson_guard", "item_pipe", "item_mekansm"}, 300) == "item_mekansm", "aura spent with nothing to block")
	assert(hurt({"item_crimson_guard", "item_mekansm"}, 300, "manual") == "item_crimson_guard", "control: outside autoplay the panic cast stays")
end)

check("panic Bloodstone needs an enemy in reach", function()
	assert(hurt({"item_bloodstone"}, 900) == nil, "spent on a far enemy")
	assert(hurt({"item_bloodstone"}, 400) == "item_bloodstone", "control")
end)

check("a reactive cast on a teammate waits for a pending dodge", function()
	local function run(pending)
		local w = squad()
		w.item("item_lotus_orb", {beh = 8})
		w.unit("ally", 300, 0, {stunned = true})
		foe(w, "bruiser", 500, 0)
		w.shared.dc_dodger_pending = pending
		w.save()
		return w.casts[1]
	end
	assert(run({free_window = 0}) == nil, "cast delayed the dodge")
	assert(run(nil) == "item_lotus_orb>ally", "control")
end)

local function finale()
	local w = {T = 100, zones = {}, world = {}, names = {boss = "npc_dota_boss_cogliacci", double = "npc_dota_boss_cogliacci"}, pos = {hero = {x = 0, y = 0}}, dormant = {}}
	local V = {}
	V.__index = V
	V.__sub = function(a, b) return setmetatable({x = a.x - b.x, y = a.y - b.y, z = 0}, V) end
	function V:Length2D() return math.sqrt(self.x ^ 2 + self.y ^ 2) end
	local function vec(x, y, z) return setmetatable({x = x, y = y, z = z or 0}, V) end
	w.run = {encounter = "combat_15_cogliacci", stage_start_at = 90}
	w.fight = {world = function() return w.world end, room_boss = function(name, room) return room == "combat_15_cogliacci" and name == "npc_dota_boss_cogliacci" end,
		dist = function(ax, ay, bx, by) return math.sqrt((ax - bx) ^ 2 + (ay - by) ^ 2) end}
	local env = {run = w.run, shared = {}, fight = w.fight, ext = {}, now = function() return w.T end, wants = no, plates = {grid_ok = no},
		ui = {spotlight = {Get = yes}}, Vector = vec, Enum = {ModifierState = {MODIFIER_STATE_INVULNERABLE = 8}},
		__require = function() return {KV_ABILITIES = {}, safe_zones = function() return w.zones end} end,
		Entities = {Contains = function(e) return e ~= nil end},
		Entity = {IsEntity = yes, IsAlive = yes, IsDormant = function(e) return w.dormant[e] == true end, IsSameTeam = no, GetTeamNum = function(e) return e == "hero" and 2 or 3 end,
			GetAbsOrigin = function(e) return vec(w.pos[e].x, w.pos[e].y) end, GetMaxHealth = function() return 1000 end},
		NPC = {GetUnitName = function(e) return w.names[e] end, HasState = no, IsVisible = yes, IsHero = no, IsBoss = yes, IsAncient = no, GetAbility = noop, GetModifiers = noop,
			HasModifier = no},
		Ability = {}, Modifier = {}}
	env.spot = fragment("local spot = {\n	boss = nil", "local function cog_wheel_signal(hero)", env, "\nreturn spot")
	fragment("function spot.hook_dist(", "function spot.landing_imminent(", env)
	fragment("function spot.is_bad_target(", "function spot.snap_walkable(", env)
	w.spot, w.vec = env.spot, vec
	return w
end

check("the finale light comes from the hazard tracker, not from the middle of the stage", function()
	local w = finale()
	w.spot.on_particle_create({index = 5, fullName = "particles/dark_carnival/cogliacci_spotlight_arena.vpcf"})
	w.spot.on_particle_update({index = 5, controlPoint = 0, position = {x = 0, y = 0, z = 0}})
	w.spot.scan("hero", w.T)
	assert(not w.spot.active, "the stage centre was taken for a light")
	w.zones = {{x = 900, y = 0, z = 0, r = 305, vx = 40, vy = 0}}
	w.spot.scan("hero", w.T)
	assert(w.spot.active and w.spot.best == w.zones[1], "tracked light ignored")
	w.zones = {}
	w.spot.on_particle_create({index = 6, fullName = "particles/dark_carnival/cogliacci_spotlight_lightshaft.vpcf"})
	w.spot.on_particle_update({index = 6, controlPoint = 0, position = {x = 300, y = 0, z = 0}})
	w.spot.scan("hero", w.T)
	assert(w.spot.active and w.spot.best.x == 300, "control: the light shaft is still a fallback")
end)

check("a reused particle index drops the old spotlight hook", function()
	local w = finale()
	w.spot.hooks[7] = {t0 = 99, ends = 110}
	w.spot.on_particle_create({index = 8, fullName = "particles/other.vpcf"})
	assert(w.spot.hooks[7], "control: another index keeps the hook")
	w.spot.on_particle_create({index = 7, fullName = "particles/other.vpcf"})
	assert(w.spot.hooks[7] == nil, "stale hook")
end)

check("the boss search follows the room and the nearest boss", function()
	local w = finale()
	w.world, w.pos.boss, w.pos.double = {"boss", "double"}, {x = 500, y = 0}, {x = 900, y = 0}
	local pos = w.vec(0, 0)
	assert(w.spot.find_any_boss("hero", pos) == "boss", "setup")
	w.pos.boss.x, w.T = 3000, w.T + 0.1
	assert(w.spot.find_any_boss("hero", pos) == "boss", "control: a fresh result is reused")
	w.T = w.T + 0.6
	assert(w.spot.find_any_boss("hero", pos) == "double", "a far boss was kept for good")
	w.run.encounter = "shop"
	assert(w.spot.find_any_boss("hero", pos) == nil, "a boss of the last room was kept")
end)

check("a hidden boss is looked up again", function()
	local w = finale()
	w.world, w.pos.boss, w.pos.double = {"boss", "double"}, {x = 500, y = 0}, {x = 900, y = 0}
	w.spot.scan("hero", w.T)
	assert(w.spot.boss == "boss", "setup")
	w.dormant.boss, w.T = true, w.T + 1
	w.spot.scan("hero", w.T)
	assert(w.spot.boss == "double", "the dormant boss was kept")
end)

check("an object that must be destroyed is a target even off the walk grid", function()
	local w = finale()
	local pos = w.vec(0, 0)
	local good, any = w.spot.filter_reachable(pos, {{npc = "ward", x = 700, y = 0, prio_destroy = true}}, w.T, "hero")
	assert(any == true and good[1].npc == "ward", "ward dropped as unreachable")
	good, any = w.spot.filter_reachable(pos, {{npc = "creep", x = 700, y = 0}}, w.T, "hero")
	assert(any == false and #good == 0, "control: an unreachable creep stays out")
end)

check("a dodge step forgets the orders and the shot it interrupted", function()
	local env = {run = {recent_dispatch = {}, redirect_move = {}, largo_walk = {}, breakout = {}, last_shot = 1, anim = {t = 1, point = 0.4}, nav_stick = {}}, shared = {}, ext = {}}
	fragment("function ext.dodge_step(t, issued)", "function ext.release_dodge()", env)
	env.ext.dodge_step(1.2, true)
	local r = env.run
	assert(not r.recent_dispatch and not r.redirect_move and not r.largo_walk and not r.breakout, "old order kept")
	assert(not r.last_shot, "a cancelled windup counts as a shot")
	env.ext.resume_after_dodge(1.3)
	assert(not r.nav_stick, "old route corner kept")
	r.last_shot, r.anim = 1, {t = 1, point = 0.4}
	env.ext.dodge_step(1.5, true)
	assert(r.last_shot == 1, "control: a released shot keeps its cooldown")
end)

if #failed > 0 then error(table.concat(failed, "\n")) end
print("r60 dodger OK")
