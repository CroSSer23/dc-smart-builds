local f = assert(io.open(assert(arg[1]), "rb"))
local src = f:read("a"):gsub("\r\n", "\n")
f:close()
local function fragment(first, last, env)
	local i = assert(src:find(first, 1, true), first)
	local j = assert(src:find(last, i + #first, true), last)
	return assert(load(src:sub(i, j - 1), "charge", "t", setmetatable(env, {__index = _G})))()
end
local function yes() return true end
local function dist(ax, ay, bx, by) return math.sqrt((ax - bx) ^ 2 + (ay - by) ^ 2) end
local CHARGE = "spirit_breaker_charge_of_darkness_dc"
local function world(o)
	o = o or {}
	local hero, chg, W = {hero = true}, {name = CHARGE}, {casts = {}}
	local relics = {}
	for _, r in ipairs(o.relics or {}) do relics[r] = true end
	local hb = {}
	local fight = {i3_ctx = function() end, has_relic = function(_, k) return relics[k] == true end, i3_landing_units = function() end,
		managed_spell = yes, safe_dash = function() return not o.unsafe end, target_ready = function() return o.refuse ~= "ready check" end,
		cast_route_ok = function() return o.refuse ~= "route" end, hittable = yes}
	local function origin(e)
		local x, y = tostring(e):match("^mob(%-?%d+)_(%-?%d+)$")
		return tonumber(x) or 0, tonumber(y) or 0
	end
	local env = {hb = hb, fight = fight, origin = origin, dist = dist, special = function() return 0 end,
		precious_ok = yes, has = function() return false end, B_POINT = 1, B_UNIT = 2, GameRules = {GetGameTime = function() return 100 end},
		mark = function() end, Entities = {Contains = yes},
		Entity = {IsAlive = yes, IsNPC = yes, GetAbsOrigin = function() return {x = 0, y = 0, z = 0} end, GetTeamNum = function(e) return e == hero and 2 or 3 end},
		NPC = {GetMoveSpeed = function() return 400 end, GetMana = function() return o.mana or 1000 end, HasModifier = function() return false end,
			GetCastRangeBonus = function() return 0 end,
			GetAbility = function(_, n) return n == chg.name and not o.absent and chg or nil end},
		Ability = {IsHidden = function() return o.hidden == true end, GetLevel = function() return o.level or 1 end, IsActivated = function() return not o.inactive end,
			GetCastPoint = function() return 0.2 end, CastTarget = function(_, npc) if o.refuse == "game" then return false end W.casts[#W.casts + 1] = npc end, GetName = function(a) return a.name end,
			GetManaCost = function() return 100 end, GetCooldown = function() return o.cooldown or 0 end, GetCastRange = function() return o.range or 0 end}}
	fragment("function hb.find_ab(", "function hb.ready_ok(", env)
	fragment("function hb.ab_range(", "function hb.has_mod(", env)
	fragment("function hb.reject(", "function hb.promised(", env)
	fragment("function hb.enemies_in(", "function hb.best_ally(", env)
	fragment("function hb.line_hits(", "function hb.cast_pos(", env)
	fragment("function hb.sb_charging(", "function hb.kk_charges(", env)
	hb.valid_ab = function(a) return a ~= nil end
	hb.radius = function(_, d) return d end
	hb.has_mod = function() return false end
	hb.ready_ok = function() return (o.cooldown or 0) <= 0 end
	function W.step(units, ctx)
		ctx = ctx or {}
		ctx.hero, ctx.units, ctx.hp = hero, units, ctx.hp or 1
		W.ctx = ctx
		return hb.spirit_breaker(hero, ctx, function() return not o.off end)
	end
	return W
end
local function mob(x, y, t)
	t = t or {}
	t.npc, t.x, t.y, t.hp, t.weight, t.hull = "mob" .. x .. "_" .. y, x, y, 100, 1, 24
	return t
end
local function pack(n)
	local out = {}
	for i = 1, n do out[i] = mob(600 + i * 60, 0) end
	return out
end

assert(world().step(pack(3)) == true, "guard: a plain pack is charged")
assert(world({relics = {"frenzied_whistle"}}).step(pack(4)) == true, "guard: the whistle still charges a good pack")
for name, case in pairs({
	health = {{}, pack(4), {hp = 0.65}},
	["small pack"] = {{}, pack(2), {}},
}) do
	case[1].relics = {"frenzied_whistle"}
	local W = world(case[1])
	assert(W.step(case[2], case[3]) == true and #W.casts == 1, "the whistle must leave one ordinary charge: " .. name)
end
for _, left in ipairs({12, 15, 20}) do
	local late = world({relics = {"frenzied_whistle"}})
	assert(late.step(pack(4), {wave_left = left}) == false and #late.casts == 0, "a repeated charge must not start late in a wave: " .. left)
	assert(late.ctx.charge_gate[1] == "whistle wave end")
	assert(world({relics = {"frenzied_whistle"}, mana = 150}).step(pack(4), {wave_left = left}) == true, "guard: mana for a single charge cannot repeat")
	assert(world().step(pack(4), {wave_left = left}) == true, "guard: no whistle, no wave limit")
end
assert(world({relics = {"frenzied_whistle"}}).step(pack(4), {wave_left = 40}) == true, "guard: enough wave time for the repeats")
local door = world({relics = {"frenzied_whistle"}})
assert(door.step(pack(4), {door_open = true}) == false and door.ctx.charge_gate[1] == "whistle door open", "a repeated charge must not start at the open door")
assert(world().step(pack(4), {door_open = true}) == true, "guard: a single charge is fine at the open door")
local near = pack(4)
for i = 1, 9 do near[#near + 1] = mob(0, 40 * i) end
assert(world({relics = {"frenzied_whistle"}}).step(near) == true, "enemies around the hero stop only the repeated charge")
assert(world({relics = {"frenzied_whistle"}}).step(pack(4), {hp = 0.5}) == false, "guard: a hurt hero keeps the whistle charge")
local spread = {mob(700, 0), mob(760, 0), mob(-700, 700), mob(700, 1100)}
assert(world().step(spread) == true, "guard: two hits are enough without the whistle")
local W = world({relics = {"frenzied_whistle"}})
assert(W.step(spread) == false and #W.casts == 0, "guard: a repeated charge still wants three hits")

local function gate(o, units, ctx)
	local w = world(o)
	assert(w.step(units, ctx) == false)
	return w.ctx.charge_gate and w.ctx.charge_gate[1]
end
local crowd = pack(3)
for i = 1, 9 do crowd[#crowd + 1] = mob(700, 250 + i) end
assert(gate({off = true}, pack(3)) == "switched off")
assert(gate({}, pack(3), {kiting = true}) == "kiting")
assert(gate({}, pack(3), {hp = 0.4}) == "health")
assert(gate({}, {mob(700, 0), mob(0, 900)}) == "few hits")
assert(gate({}, crowd) == "crowded landing")
assert(gate({unsafe = true}, pack(3)) == "unsafe path")
assert(gate({absent = true}, pack(3)) == "no ability")
assert(gate({hidden = true}, pack(3)) == "hidden")
assert(gate({level = 0}, pack(3)) == "not learned")
assert(gate({inactive = true}, pack(3)) == "deactivated")
for _, why in ipairs({"ready check", "route", "game"}) do
	assert(gate({refuse = why}, pack(3)) == "refused by " .. why .. ", cast range 0", why)
end
assert(gate({range = 300}, pack(3)) == "refused by range, cast range 300")
local mind = {slot = {spirit_breaker_charge_of_darkness = 1}, names = {"charge"}, want = {}, held = {}, t = 100}
assert(gate({}, pack(3), {mind = mind}) == "refused by model wait, cast range 0")
assert(gate({}, {mob(200, 0), mob(300, 0), mob(350, 0)}) == "no target in range")
assert(gate({cooldown = 5}, pack(3)) == nil, "a charge on cooldown is not worth a line")
assert(world().step({mob(100, 0), mob(120, 0)}) == false)
local ok = world()
ok.step(pack(3))
assert(ok.ctx.charge_gate == nil, "a cast leaves no reason behind")

local D
D = setmetatable({}, {__index = function() return D end, __call = function() return nil end})
local function trace(fired)
	local lines = {}
	local hero_step = setmetatable({engage_radius = {}, nothl_recent = function() return false end, nothl_on = function() return false end,
		origin = function() return 0, 0 end, dist = dist, nearest = function(_, _, l) return l[1] end, combo_order = function() return {} end,
		context = function(_, l, focus) return {units = l, focus = focus, hp = 0.8} end,
		hero_brain_step = function(_, ctx) ctx.charge_gate = {"switched off"} if fired then return true, 0.1, false end return false, 0, false end},
		{__index = function() return D end})
	local env = setmetatable({fight = hero_step, run = {jl = function(...) lines[#lines + 1] = {...} end}, shared = {}, spot = {boss_context = function() end},
		HERO_PLAN = {}, TAG = "dc_selfplay", hero_key = function() return "spirit_breaker" end, now = function() return 100 end},
		{__index = function(_, k) local v = _G[k] if v ~= nil then return v end return D end})
	local i = assert(src:find("function fight.pick_focus(", 1, true))
	local j = assert(src:find("function fight.defensive_pass(", i, true))
	assert(load(src:sub(i, j - 1), "fight_step", "t", env))()
	env.fight_step({}, pack(3), false, true, {})
	return lines
end
local lines = trace(false)
assert(#lines == 1 and lines[1][1] == "j_charge" and lines[1][2] == 10 and lines[1][3] == "switched off" and lines[1][4]:find("units 3", 1, true), "the trace names the gate")
assert(#trace(true) == 0, "no line when a spell was cast")
print("spirit charge: whistle fallback and rejected charge trace OK")
