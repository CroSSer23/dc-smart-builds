local f = assert(io.open(assert(arg[1]), "rb"))
local src = f:read("a"):gsub("\r\n", "\n")
f:close()
local function cut(first, last)
	local i = assert(src:find(first, 1, true), first)
	local j = assert(src:find(last, i + #first, true), last)
	return src:sub(i, j - 1)
end
local failed = {}
local function check(name, fn)
	local ok, err = pcall(fn)
	if not ok then failed[#failed + 1] = name .. ": " .. tostring(err) end
end

local CHUNK = "local __loaders, __loaded = {}, {}\nlocal function __require(name)\n\tlocal m = __loaded[name]\n\tif m == nil then\n\t\tm = assert(__loaders[name], name)()\n\t\t__loaded[name] = m\n\tend\n\treturn m\nend\n"
	.. "__loaders['assets.dc_fight'] = function() return setmetatable({}, {__index = function() return function() return nil end end}) end\n"
	.. cut('__loaders["assets.dc_shared"] = function()', '__loaders["assets.dc_net"] = function()')
	.. cut('__loaders["assets.dc_escape"] = function()', '__modules[#__modules + 1] = {"hazard"')
	.. "return __require"

local nils = {__index = function() return function() return nil end end}
local function mock(t) return setmetatable(t, nils) end

local function world()
	local w = {T = 100, pos = {}, alive = {}, orders = {}, hero = {id = "hero"}, lich = {id = "lich"}}
	local pos, alive, hero = w.pos, w.alive, w.hero
	local env = {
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
			HasState = function() return false end, HasModifier = function() return false end,
			IsStunned = function() return false end, IsChannellingAbility = function() return false end,
			IsRunning = function() return false end, IsAttacking = function() return false end,
			GetMoveSpeed = function() return 300 end,
		}),
		NPCs = mock({InRadius = function(p, r)
			local out = {}
			for e, q in pairs(pos) do
				if e ~= hero and (q.x - p.x) ^ 2 + (q.y - p.y) ^ 2 <= r * r then out[#out + 1] = e end
			end
			return out
		end}),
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
	local req = assert(load(CHUNK, "r85_lich", "t", env))()
	req("assets.dc_shared").nav_grid_ok = function() return true end
	w.HAZ, w.D = req("assets.dc_hazard"), req("assets.dc_dodger")
	pos[hero], alive[hero] = {x = 0, y = 0}, true
	alive[w.lich] = true
	function w.tick() return w.D.tick(hero, {diff = 3, encounter = "lich_automaton"}) end
	function w.new_orders(n) local out = {} for i = n + 1, #w.orders do out[#out + 1] = w.orders[i] end return out end
	return w
end

local function gaze(w, lx, ly, left)
	w.pos[w.lich] = {x = lx, y = ly}
	w.HAZ.gaze_at, w.HAZ.gaze_source = w.T + left, w.lich
end

check("R3.1 D.tick retreats from Impending Gaze when it is the only threat", function()
	local w = world()
	gaze(w, 1200, 0, 0.5)
	assert(#w.HAZ.active_list() == 0 and #w.HAZ.safe_zones() == 0, "setup: no hazards")
	local took = w.tick()
	assert(took == true and w.D.state == "step" and w.D.last_reason == "lich_impending_gaze",
		"Gaze in 0.5 s with Lich at 1200 left the hero idle: " .. tostring(took) .. " " .. tostring(w.D.state) .. " " .. tostring(w.D.last_reason))
	assert(#w.orders == 1 and w.orders[1].kind == 1 and w.orders[1].x < -100 and math.abs(w.orders[1].y) < 1,
		"retreat order did not lead away from the Lich")
end)

check("R3.1 control: no Gaze step once the pull window ended or is still far", function()
	local w = world()
	gaze(w, 1200, 0, -0.2)
	assert(w.tick() == false and w.D.state == "clear" and #w.orders == 0, "stepped 0.2 s after the pull")
	w = world()
	gaze(w, 1200, 0, 2.0)
	assert(w.tick() == false and w.D.state == "clear" and #w.orders == 0, "stepped 2 s before the pull")
	w = world()
	gaze(w, 1800, 0, 0.5)
	assert(w.tick() == false and #w.orders == 0, "stepped from a Lich beyond 1700")
end)

local function left_chain_lane()
	local w = world()
	w.pos[w.lich] = {x = 1200, y = 0}
	local list = w.HAZ.active_list()
	list[#list + 1] = {id = "cf", layer = "cast", sh = "capsule", chain_frost = true, t = w.HAZ.TIER_LETHAL, dt = "magic",
		dmax = 1550, x = 0, y = -1000, z = 0, ux = 0, uy = 1, dist = 3000, w = 75, spd = 700, src_ent = w.lich,
		exact_tti = false, t0 = w.T, t_hit = w.T + 0.6, t_exp = w.T + 0.45, label = "chain_frost",
		ability_name = "dark_carnival_lich_automaton_chain_frost_linear", source_idx = 7}
	assert(w.tick() == true and w.D.last_reason == "chain_frost", "setup: Chain Frost lane was not dodged")
	local exit = assert(w.D.chain_exit, "setup: dodge did not record chain_exit")
	assert(math.abs(exit.until_t - (w.T + 0.68)) < 1e-9, "setup: chain_exit window")
	local o = assert(w.orders[#w.orders], "setup: no dodge order")
	assert(o.x < -100, "setup: dodge did not leave the lane to -x")
	list[1] = {id = "far", layer = "cast", sh = "circle", x = 5000, y = 5000, z = 0, r = 200, t = w.HAZ.TIER_CHIP,
		dt = "magic", dmax = 50, t0 = w.T, t_hit = w.T + 5, t_exp = w.T + 9, exact_tti = false, label = "far"}
	w.pos[w.hero] = {x = o.x, y = o.y}
	return w, o
end

check("R3.4 Gaze retreat does not step back into a Chain Frost lane left 0.3 s ago", function()
	local w, o = left_chain_lane()
	w.T = w.T + 0.3
	gaze(w, o.x - 1200, 0, 0.5)
	local n = #w.orders
	w.tick()
	for _, order in ipairs(w.new_orders(n)) do
		assert(order.x <= o.x + 1, string.format("Gaze retreat walked back toward the lane: %.0f -> %.0f", o.x, order.x))
	end
	assert(w.D.last_reason ~= "lich_impending_gaze", "Gaze step was taken through the recently left lane")
	assert(w.D.chain_exit, "chain_exit dropped inside its 0.68 s window")
end)

check("R3.4 control: the Gaze retreat crosses the old lane after chain_exit expires", function()
	local w, o = left_chain_lane()
	w.T = w.T + 0.75
	gaze(w, o.x - 1200, 0, 0.5)
	local n = #w.orders
	assert(w.tick() == true and w.D.last_reason == "lich_impending_gaze", "no Gaze step after the record expired")
	local moved = w.new_orders(n)
	assert(#moved == 1 and moved[1].x > o.x + 100, "expired record still blocked the retreat")
end)

assert(#failed == 0, "\n" .. table.concat(failed, "\n"))
print("r85 lich OK")
