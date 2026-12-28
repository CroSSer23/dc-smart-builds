local path = assert(arg[1], "bundle path")
local f = assert(io.open(path, "rb"))
local src = f:read("a"):gsub("\r\n", "\n")
f:close()

local function cut(first, last)
	local a = assert(src:find(first, 1, true), "no " .. first)
	return src:sub(a, assert(src:find(last, a + #first, true), "no " .. last) - 1)
end
local function yes() return true end
local function no() return false end

local function world(o)
	local w = {casts = 0, orders = {}, clock = 1, phased = false}
	local units = {}
	for _, p in ipairs(o.mobs) do units[#units + 1] = {npc = {x = p[1], y = p[2]}, x = p[1], y = p[2], immune = p[3]} end
	local env = setmetatable({}, {__index = _G})
	env.fight = {volley_target = yes, elite = no, enemies = function()
		local list = {}
		for _, u in ipairs(units) do list[#list + 1] = u end
		for _, p in ipairs(o.late or {}) do list[#list + 1] = {npc = {x = p[1], y = p[2]}, x = p[1], y = p[2]} end
		return list
	end}
	env.rd, env.shared, env.ext, env.run = {shared = {}}, {}, {}, {on = true}
	env.special = function(_, keys) return keys[1] == "phase_duration" and (o.phase or 0) or keys[1] == "first_ring_distance_offset" and o.ring or 0 end
	env.origin = function(n) if n == "hero" then return 0, 0 end return n.x, n.y end
	env.dist = function(a, b, c, d) return math.sqrt((a - c) ^ 2 + (b - d) ^ 2) end
	env.GameRules = {GetGameTime = function() return w.clock end}
	env.Entity = {IsAlive = yes, IsDormant = no, GetAbsOrigin = function() return {x = 0, y = 0, z = 0} end}
	env.Entities, env.Vector = {Contains = yes}, function(x, y, z) return {x = x, y = y, z = z} end
	env.Ability = {GetCastPoint = function() return 0.2 end}
	env.NPC = {GetMana = function() return 500 end, HasModifier = function() return w.phased end}
	env.ui, env.spot, env.PILOT = {fight = {Get = yes}}, {point_hazard = function() return 0 end}, {yielding = no}
	env.wants, env.hp_frac = no, function() return w.phased and o.later or o.hp end
	w.log = {}
	env.log = function(...) w.log[#w.log + 1] = table.concat({...}, " ") end
	env.plates = {tree_blocked_pt = no, blink_safe = function(d) return not o.blocked or not o.blocked(d.x, d.y) end}
	env.clear_line, env.ORDER = yes, {DOTA_UNIT_ORDER_MOVE_TO_POSITION = 1}
	env.order = function(_, _, p) w.orders[#w.orders + 1] = p return true end
	env.hb = {hero_forward = function() return 1, 0 end, rlc = function(_, k) return o.relic == k end, ready_ok = yes,
		find_ab = function(_, names) return names[1] == "void_spirit_dissimilate" and "dis" or nil end,
		radius = function(_, r) return r end, ab_range = function() return 0 end,
		cast_nt = function() w.casts = w.casts + 1 return o.accept ~= false end}
	local function near(x, y, r)
		local n = 0
		for _, u in ipairs(units) do if (u.x - x) ^ 2 + (u.y - y) ^ 2 <= r * r then n = n + 1 end end
		return n
	end
	env.hb.enemies_in = function(_, x, y, r) return near(x, y, r) end
	env.hb.contact = function(_, r) return near(0, 0, r), o.elite == true end
	assert(load(cut("function hb.vs_pulled(", "function hb.slark(") .. cut("function ext.void_phase_tick", "local function selfplay_on_update_body"),
		"void", "t", env))()
	env.hb.void_ring = o.known_ring
	local ctx = {hero = "hero", tag = "dc_selfplay", hp = o.hp, mana = 1, kiting = o.kiting, trapped = o.trapped, units = units}
	for k, v in pairs(o.ctx or {}) do ctx[k] = v end
	w.cast = env.hb.void_spirit("hero", ctx, nil)
	w.plan, w.phased = env.fight.void_phase, true
	local len = o.length or 1.1
	for i = 0, math.floor(len / 0.05) do
		w.clock = 1 + i * 0.05
		if env.fight.void_phase then env.ext.void_phase_tick("hero", w.clock) end
	end
	return w
end

local crowd = {{60, 0}, {90, 60}, {80, -70}, {500, 40}, {520, -60}, {260, 440}}

local passed = 0
local function check(name, fn)
	local ok, err = pcall(fn)
	assert(ok, name .. ": " .. tostring(err))
	passed = passed + 1
end

check("a hurt hero leaves through the emptiest portal", function()
	for _, o in ipairs({{hp = 0.3}, {hp = 0.9, kiting = true}, {hp = 0.9, trapped = true}, {hp = 0.6}}) do
		o.mobs = crowd
		local w = world(o)
		assert(w.cast and w.casts == 1 and w.plan and w.plan.flee, "no escape plan")
		assert(#w.orders == 1, "portal orders " .. #w.orders)
		assert(w.orders[1].x < -200, "leaves toward the pack at " .. w.orders[1].x)
	end
end)
check("a portal under a hazard is not chosen", function()
	local w = world({hp = 0.3, mobs = crowd, blocked = function(x) return x < 0 end})
	assert(#w.orders == 1 and w.orders[1].x > 0 and w.orders[1].y < 0, "wrong portal")
end)
check("no useful portal keeps the hero in place", function()
	assert(#world({hp = 0.3, mobs = crowd, blocked = yes}).orders == 0, "steps into a hazard")
	local ring = {{40, 0}}
	for i = 0, 5 do
		local a = i * math.pi / 3
		ring[#ring + 1] = {520 * math.cos(a), 520 * math.sin(a)}
	end
	assert(#world({hp = 0.3, mobs = ring}).orders == 0, "swaps one enemy for another")
end)
check("a big crowd still gets an escape", function()
	local mobs = {}
	for i = 1, 40 do mobs[i] = {60 + i * 3, (i % 9 - 4) * 30} end
	local w = world({hp = 0.4, mobs = mobs})
	assert(#w.orders == 1 and w.orders[1].x < 0, "stays in the crowd")
end)
check("the longer relic phase also picks a portal", function()
	local w = world({hp = 0.3, mobs = crowd, relic = "rift_aid_kit", length = 2.6})
	assert(#w.orders == 1 and w.orders[1].x < 0, "relic phase has no exit")
end)
check("a healthy hero moves onto the larger pack", function()
	local w = world({hp = 1, elite = true, mobs = {{100, 0}, {520, 0}, {480, 160}, {480, -160}}})
	assert(w.casts == 1 and w.plan and not w.plan.flee, "no attack plan")
	assert(#w.orders == 1 and w.orders[1].x == 520, "stays on the smaller pack")
end)
check("a hero hurt during the phase leaves the pack", function()
	local w = world({hp = 0.9, later = 0.5, elite = true, mobs = crowd})
	assert(w.casts == 1 and #w.orders == 1 and w.orders[1].x < -200, "the plan was dropped after the hit")
	assert(w.log[#w.log]:find("sent flee", 1, true), w.log[#w.log])
end)
check("a failed read keeps the last known ring", function()
	local function reach(o)
		o.hp, o.mobs = 0.3, crowd
		local w = world(o)
		return math.floor(math.sqrt(w.orders[1].x ^ 2 + w.orders[1].y ^ 2) + 0.5)
	end
	assert(reach({}) == 520 and reach({ring = 570}) == 570 and reach({known_ring = 570}) == 570 and reach({ring = 520, known_ring = 570}) == 520)
end)
check("a healthy hero on the best spot stays there", function()
	local w = world({hp = 1, mobs = {{100, 0}, {120, 50}, {110, -60}, {90, 80}}})
	assert(w.casts == 1 and #w.orders == 0, "leaves its targets")
end)
check("magic immune enemies are avoided too", function()
	local mobs = {{40, 0}, {60, 40}, {50, -40}}
	for _, p in ipairs({{-520, 0}, {-540, 60}, {-540, -60}, {-600, 0}}) do mobs[#mobs + 1] = {p[1], p[2], true} end
	local w = world({hp = 0.3, mobs = mobs})
	assert(#w.orders == 1 and w.orders[1].x > -400, "lands among immune enemies")
	w = world({hp = 0.3, mobs = {{40, 0, true}, {60, 40, true}, {50, -40, true}}})
	assert(w.plan and #w.orders == 1, "immune crowd gives no escape")
end)
check("enemies that came during the phase count", function()
	local w = world({hp = 0.3, mobs = {{40, 0}, {60, 40}, {50, -40}}, late = {{-520, 0}, {-540, 60}, {-540, -60}, {-600, 0}}, relic = "rift_aid_kit", length = 2.6})
	assert(#w.orders == 1 and w.orders[1].x > -400, "lands in the new wave")
end)
check("a pinned hero defending himself still gets an exit", function()
	local w = world({hp = 0.9, trapped = true, mobs = crowd, ctx = {no_dash = true, local_defense = true}})
	assert(w.plan and #w.orders == 1, "pinned hero has no exit")
end)
check("rejected casts and forbidden dashes leave no plan", function()
	assert(world({hp = 0.3, mobs = crowd, accept = false}).plan == nil, "plan after a rejected cast")
	assert(world({hp = 0.3, mobs = crowd, ctx = {no_dash = true}}).plan == nil, "plan while dashes are off")
end)

print("Void Spirit portals: " .. passed .. " checks OK")
