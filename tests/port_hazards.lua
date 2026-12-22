local file = assert(io.open(assert(arg[1]), "rb"))
local src = file:read("a"):gsub("\r\n", "\n")
file:close()
local function extract(first, last, env)
	local start = assert(src:find(first, 1, true), first)
	local stop = assert(src:find(last, start + #first, true), last)
	local code = src:sub(start, stop - 1)
	assert(load(code, first, "t", setmetatable(env, {__index = _G})))()
end

local H, D, events = {}, {}, {}
local unit, other = {}, {}
local env = {H = H, HAZ = H, D = D, shared = {}, Entity = {
	IsEntity = function(e) return e == unit or e == other end
}}
extract("function H.linear_missing(data)", "function H.on_linear_create(data)", env)
local obj = {handle = 15, source = unit, origin = {x = 2, y = 3}, velocity = {x = 300, y = 0}}
env.LinearProjectilesManager = {get_by_handle = function(_, id)
	assert(id == 15)
	return obj
end}
local data = {handle = 15, source = unit, origin = {x = 7, y = 4}}
local full = H.linear_missing(data)
assert(full.origin == data.origin and full.velocity == obj.velocity and not data.velocity)
local partial = {handle = 15, velocity = obj.velocity}
assert(H.linear_missing(partial).origin == obj.origin and not partial.origin)
assert(H.linear_missing(partial).source == unit and not partial.source)
local geometry = {handle = 15, origin = obj.origin, velocity = obj.velocity}
assert(H.linear_missing(geometry).source == unit and not geometry.source)
obj.source = {}
assert(H.linear_missing(partial) == partial)
obj.source = unit
obj.handle = 16
assert(H.linear_missing(data) == data)
obj.handle, obj.source = 15, other
assert(H.linear_missing(data) == data)
obj.source, data.source = false, {}
assert(H.linear_missing(data) == data)
obj.source, data.source, obj.velocity.x = unit, unit, math.huge
assert(H.linear_missing(data) == data)

do
	local clock, active, poll = 5, {}, {}
	local sim = {
		H={}, shared={}, active=active, Entity=env.Entity, LinearProjectilesManager=env.LinearProjectilesManager,
		LinearProjectiles={GetAll=function() return {poll} end},
		gt_now=function() return clock end,
		match_rule=function(_, name) if name == "classified" then return {w=100} end end,
		short_label=tostring, safe_uname=function() return "" end, is_ally_npc=function() return false end
	}
	sim.Entity.GetIndex = function(e) assert(sim.Entity.IsEntity(e)) return e == unit and 41 or 42 end
	local first = assert(src:find("local linear_seq = 0", 1, true))
	local stop = assert(src:find("local function on_track_proj(", first, true))
	local sync = assert(load(src:sub(first,stop-1) .. "return sync_linear_projectiles", "linear", "t",
		setmetatable(sim, {__index=_G})))()
	obj.velocity.x = 300
	local function classify(x, start, vx, source, destroy, delay)
		sim.H.on_linear_create(geometry)
		assert(active["lin:15"].source_idx == 41 and not active["lin:15"].classified)
		if destroy then sim.H.on_linear_destroy(geometry) end
		poll = {handle=15, name="classified", source=source, start_position=start,
			position={x=x,y=3}, velocity={x=vx,y=0}}
		sync(clock + (delay or 0.05))
		assert(active["lin:15"].classified)
		local idx = active["lin:15"].source_idx
		sim.H.on_linear_destroy(geometry)
		return idx
	end
	assert(classify(17, obj.origin, 300) == 41)
	assert(classify(17, nil, 300) == 41)
	assert(classify(17, obj.origin, 300, other) == 42)
	assert(classify(17, obj.origin, 300, nil, true) == nil)
	assert(classify(17, {x=-200,y=3}, 300) == nil)
	assert(classify(17, obj.origin, -300) == nil)
	assert(classify(900, nil, 300) == nil)
	assert(classify(1802, obj.origin, 300, nil, false, 6) == nil)
	poll = {handle=15, name="unknown", source=unit, start_position=obj.origin,
		position={x=17,y=3}, velocity=obj.velocity}
	sync(clock)
	clock = clock + 0.05
	obj.source = nil
	sim.H.on_linear_create({handle=15, name="classified", origin=obj.origin, velocity=obj.velocity})
	assert(active["lin:15"].classified and active["lin:15"].source_idx == 41)
	poll.source, poll.name, poll.position.x = other, "classified", 32
	sync(clock + 0.05)
	assert(active["lin:15"].source_idx == 42 and active["lin:15"].classified)
	obj.source = unit
end

env.safe_zones = {}
extract("local function contact(rx,ry,", "local function clip_axis(", env)
extract("local def_cache = setmetatable", "local MINIGAME_KEYS", env)
function H.active_list() return events end
local def = {cur_hp = 100, max_hp = 100, gt = 0, hull = 24, grave_rem = 0, eth_rem = 0,
	bkb_rem = 0, bar_all = 0, bar_phys = 0, bar_magic = 0, phys_red = 0, magic_res = 0}
local function shot(idx, dt, damage, target)
	return {layer = target and "trk" or "lin", source_idx = idx, target_ent = target,
		dt = "magic", hp_pct = damage, sh = target and "tracking" or "capsule",
		x = -(dt * 1000 + 100), y = 0, w = 58, spd = 1000, impact = dt, t_hit = dt}
end
local function forecast(...)
	events = {...}
	env.active_list = events
	return D.burst(unit, 3, {x = 0, y = 0}, def, {})
end
local a, b = shot(1, .1, 60), shot(2, .55, 55, unit)
local lethal, hits, eta = forecast(b, a)
assert(lethal and eta == .55 and #hits == 2 and hits[1].h == a)
assert(not forecast(a, shot(2, .551, 60, unit)))
assert(not forecast(a, shot(2, .2, 60, other)))
assert(not forecast(a, shot(nil, .2, 60)))
assert(not forecast(a, shot(1, .3, 60, unit)))
assert(not forecast(shot(1, .3, 90), shot(1, .1, 20), b))
assert(forecast(a, shot(1, .3, 105)))
local cast = shot(3, .2, 60)
cast.layer = "cast"
assert(not forecast(a, cast))
def.bar_magic, def.bar_all = 10, 6
assert(not forecast(b, a))
def.bar_all = 5
assert(forecast(b, a))
def.bkb_rem = .2
assert(not forecast(b, a))
assert(not D.oracle_lethal({}, 3))

def.bkb_rem, def.grave_rem = 0, .25
local early, late = shot(1, .1, 130), shot(2, .25, 1)
early.handle, late.handle = 11, 12
assert(not forecast(early))
assert(not forecast(early, shot(2, .249, 1)))
lethal, hits, eta = forecast(late, early)
assert(lethal and eta == .25 and #hits == 2)
late.source_idx = 1
assert(not forecast(early, late))
assert(not forecast(early, shot(nil, .3, 1)))
assert(not forecast(shot(1, .1, 80), shot(2, .25, 34)))
assert(forecast(shot(1, .1, 80), shot(2, .25, 35)))

local name = "npc_dota_hero_bex_dc"
local mods = {}
env.GameRules = {GetGameTime = function() return 10 end}
env.Enum = {}
env.Entity.GetAbsOrigin = function() return {x=0, y=0} end
env.Entity.IsAlive = env.Entity.IsEntity
env.Entity.IsDormant = function() return false end
env.Entity.GetHealth = function() return 100 end
env.Entity.GetMaxHealth = env.Entity.GetHealth
env.NPC = {
	GetUnitName = function(e) assert(e == unit) return name end,
	GetModifiers = function(e) assert(e == unit) return mods end,
	GetBarriers = function() return {all={current=50}} end,
	GetMagicalArmorValue = function() return 0 end,
	HasModifier = function() return false end
}
env.Modifier = {
	GetName = function(m) return m.name end,
	GetDieTime = function(m) return m.expiry end
}
local function mass(t)
	return {name="modifier_bex_howling_mass_dc", expiry=t}
end
local function bex(...)
	events = {...}
	env.active_list = events
	return D.oracle_lethal(unit, 3)
end
local edge = shot(2, .25, 100)
mods = {mass(10.49), mass(10.35), mass(51), mass(9), mass("bad"), {name="other",expiry=11}}
assert(not bex(shot(2, .249, 100)))
assert(bex(edge))
assert(not bex(shot(1, .05, 30), shot(2, .25, 99)))
assert(not bex(shot(1, .05, 70), shot(2, .25, 79)))
assert(bex(shot(1, .05, 70), shot(2, .25, 80)))
assert(not bex(shot(2, .05, 70), shot(2, .25, 80)))
name = "npc_dota_hero_bex"
assert(bex(edge))
mods = {mass(10.49), mass(50)}
assert(not bex(edge))
mods = {mass(9), mass(51)}
assert(not bex(edge))
name, mods = "npc_dota_hero_axe", {mass(10.49)}
assert(not bex(edge))

env.E = D
extract("function E.fire_tangents(", "function E.field_edges(", env)
local points = {}
local function add(x, y, bonus)
	assert(bonus == 430)
	points[#points + 1] = {x = x, y = y}
end
local function patch(x, expiry)
	return {sh = "zone", burn = true, x = x, y = 0, r = 160, t_exp = expiry}
end
D.fire_tangents({patch(110), patch(260, 10), patch(800)}, 0, 0, 24, 10, add)
assert(#points == 0)
D.fire_tangents({patch(500), patch(300)}, 0, 0, 24, 10, add)
assert(#points == 2 and points[1].y * points[2].y < 0)
for _, p in ipairs(points) do
	local length = math.sqrt(p.x*p.x + p.y*p.y)
	assert(p.x > 0 and math.abs(300 * math.abs(p.y) / length - 200) < 1e-6)
end
print("port_hazards OK")
