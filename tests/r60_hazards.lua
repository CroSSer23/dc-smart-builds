local f = assert(io.open(assert(arg[1]), "rb"))
local src = f:read("a"):gsub("\r\n", "\n")
f:close()
local function cut(first, last)
	local i = assert(src:find(first, 1, true), first)
	return src:sub(i, assert(src:find(last, i + #first, true), last) - 1)
end
local chunk = "local __loaders, __loaded = {}, {}\nlocal function __require(name)\n local m = __loaded[name]\n if m == nil then m = assert(__loaders[name], name)() __loaded[name] = m end\n return m\nend\n"
	.. cut('__loaders["assets.dc_shared"]', '__loaders["assets.dc_net"]')
	.. cut('__loaders["assets.dc_escape"]', "local __modules = {}")
	.. "\nreturn __require"
local failed = {}
local function check(name, fn)
	local ok, err = pcall(fn)
	if not ok then failed[#failed + 1] = name .. ": " .. tostring(err) end
end
local function stub()
	return setmetatable({}, {__index = function(t, k) local fn = function() return nil end rawset(t, k, fn) return fn end})
end
local V = {}
V.__index = V
local function vec(x, y, z) return setmetatable({x = x, y = y, z = z or 0}, V) end
V.__sub = function(a, b) return vec(a.x - b.x, a.y - b.y, (a.z or 0) - (b.z or 0)) end
V.__add = function(a, b) return vec(a.x + b.x, a.y + b.y, (a.z or 0) + (b.z or 0)) end
function V:Length2D() return math.sqrt(self.x ^ 2 + self.y ^ 2) end
function V:Length() return math.sqrt(self.x ^ 2 + self.y ^ 2 + (self.z or 0) ^ 2) end
function V:Normalized() local l = self:Length2D() return vec(self.x / l, self.y / l, 0) end

local function boot()
	local T = {now = 100}
	local ents = {}
	local env = {}
	local B = {T = T, env = env}
	function B.unit(o) o.__ent = true; ents[#ents + 1] = o; return o end
	env.Vector = vec
	env.GameRules = setmetatable({GetGameTime = function() return T.now end}, getmetatable(stub()))
	env.Engine = setmetatable({GetLevelNameShort = function() return "dc_room" end, IsInGame = function() return true end}, getmetatable(stub()))
	env.Entity = setmetatable({
		IsEntity = function(e) return type(e) == "table" and e.__ent == true end,
		IsAbility = function(e) return type(e) == "table" and e.__ab == true end,
		GetIndex = function(e) return e.idx end,
		GetAbsOrigin = function(e) return vec(e.x, e.y, e.z or 0) end,
		IsAlive = function(e) return not e.dead end,
		GetTeamNum = function(e) return e.team or 3 end,
		IsSameTeam = function(a, b) return (a.team or 3) == (b.team or 3) end,
		GetHealth = function(e) return e.hp or 1000 end,
		GetMaxHealth = function(e) return e.maxhp or 1000 end,
		IsHero = function(e) return e.hero == true end,
		IsNPC = function() return true end,
		IsDormant = function() return false end,
		GetRotation = function(e) return {GetForward = function() return vec(e.fx or 1, e.fy or 0) end} end,
	}, getmetatable(stub()))
	env.NPC = setmetatable({
		GetUnitName = function(e) return e.name end,
		HasModifier = function(e, m) return e.mods and e.mods[m] or false end,
		GetModifiers = function() return {} end,
		GetHullRadius = function() return 24 end,
		GetMoveSpeed = function() return 320 end,
		GetAttackRange = function() return 150 end,
		GetAttackRangeBonus = function() return 0 end,
		IsRanged = function() return false end,
		HasState = function() return false end,
		IsChannellingAbility = function(e) return e.channel == true end,
		GetAbility = function() return nil end,
		GetItem = function() return nil end,
		GetAbilityByIndex = function(e, slot) return e.abs and e.abs[slot] end,
		IsStunned = function() return false end,
		IsRooted = function() return false end,
	}, getmetatable(stub()))
	env.Ability = setmetatable({
		GetName = function(a) return a.name end,
		IsPassive = function() return false end,
		IsInAbilityPhase = function(a) return a.phase == true end,
		IsChannelling = function(a) return a.ch == true end,
		GetLevel = function() return 1 end,
		GetCooldown = function() return 0 end,
		IsHidden = function() return false end,
	}, getmetatable(stub()))
	env.Heroes = {GetLocal = function() return T.hero end, GetAll = function() return {T.hero} end}
	env.Players = stub()
	env.NPCs = {GetAll = function() return ents end, InRadius = function() return ents end}
	env.Entities = setmetatable({Contains = function() return true end}, getmetatable(stub()))
	env.Enum = setmetatable({}, {__index = function(t, k) local s = setmetatable({}, {__index = function(t2, k2) local n = #k2 rawset(t2, k2, n) return n end}) rawset(t, k, s) return s end})
	env.Color = function(...) return {...} end
	env.Log = {Write = function() end}
	env.Menu, env.Render = stub(), stub()
	env.Modifier, env.Particle, env.Abilities, env.Trees, env.GridNav, env.World = stub(), stub(), stub(), stub(), stub(), stub()
	env.Config = {ReadString = function(_, _, d) return d end, ReadInt = function(_, _, d) return d end, WriteString = function() end, WriteInt = function() end}
	setmetatable(env, {__index = _G})
	local req = assert(load(chunk, "bundle", "t", env))()
	B.H, B.D, B.shared = req("assets.dc_hazard"), req("assets.dc_dodger"), req("assets.dc_shared")
	B.hero = B.unit({name = "npc_dota_hero_axe", idx = 1, x = 0, y = 0, team = 2, hero = true})
	T.hero = B.hero
	B.H.tick(B.hero)
	function B.step(dt) T.now = T.now + (dt or 0.01) B.H.tick(B.hero) end
	function B.rows(pred)
		local out = {}
		for _, h in ipairs(B.H.active_list()) do if pred(h) then out[#out + 1] = h end end
		return out
	end
	function B.attack(target)
		return (B.D.filter_order_core(B.hero, env.Enum.UnitOrder.DOTA_UNIT_ORDER_ATTACK_TARGET, target, nil, 3, {}))
	end
	function B.shoot(handle, name, src, origin, vx, vy, distance)
		B.H.on_linear_create({handle = handle, origin = origin, velocity = vec(vx, vy), source = src, fullName = name, distance = distance or 2500})
		B.step()
	end
	function B.caster(name, idx, x, y, ability, fx, fy)
		local ab = {__ab = true, name = ability, phase = true}
		local npc = B.unit({name = name, idx = idx, x = x, y = y, team = 3, fx = fx or -1, fy = fy or 0, abs = {[0] = ab}})
		return npc, ab
	end
	function B.animate(npc) B.H.on_unit_animation({unit = npc}) B.H.tick(B.hero) end
	function B.pt(index, name) B.H.on_particle_create({index = index, fullName = name}) end
	function B.cp(index, cp, x, y, z) B.H.on_particle_update({index = index, controlPoint = cp, position = vec(x, y, z or 0)}) end
	return B
end

local LICH = "npc_dota_lich_automaton"
local ICICLE = "dark_carnival_lich_automaton_icicle"
local MORPH = "dark_carnival_morphling_automaton_"
local MARKER = "particles/dark_carnival/calldown_marker.vpcf"
local SHARD = "particles/dark_carnival/icicle_bomb_shard.vpcf"
local function one(B, pred, what)
	local rows = B.rows(pred)
	assert(#rows == 1, what .. ": rows " .. #rows)
	return rows[1]
end
local function lin(h) return h.layer == "lin" and not h.predicted end
local function by(idx) return function(h) return h.source_idx == idx end end
local function near(a, b, eps) return a and math.abs(a - b) <= (eps or 1e-6) end

local function wind_up(steps, x)
	local B = boot()
	local lich, ab = B.caster(LICH, 40, x or 600, 0, ICICLE)
	B.animate(lich)
	for _ = 1, steps do B.step(0.1) B.animate(lich) end
	return B, lich, ab
end
local function finish(B, npc, ab)
	ab.phase = false
	B.H.on_unit_animation_end({unit = npc})
end

check("1.3 unnamed icicle after the end of the wind-up stays guarded and named", function()
	local B, lich, ab = wind_up(8)
	local target = B.unit({name = "npc_dota_dark_carnival_clown", idx = 2, x = 80, y = 0, team = 3})
	finish(B, lich, ab)
	B.step(0.02)
	local lane = one(B, by(40), "lane between the wind-up and the projectile")
	assert(lane.guarded and lane.ice_aim and lane.ability_name == ICICLE and lane.ux == -1, "released lane fields")
	assert(B.attack(target) == "block", "attack allowed while the released icicle is in flight")
	B.shoot(7, "", lich, vec(580, 0), -1200, 0)
	local h = one(B, by(40), "projectile")
	assert(h.layer == "lin" and h.guarded and h.ice_aim, "projectile lost its identity: " .. tostring(h.label))
	assert(h.ability_name == ICICLE, "projectile ability " .. tostring(h.ability_name))
	assert(B.attack(target) == "block", "attack allowed in front of the projectile")
end)

check("1.3 projectile before the end of the wind-up leaves a single threat", function()
	local B, lich, ab = wind_up(8)
	B.shoot(8, "", lich, vec(600, 0), -1200, 0)
	finish(B, lich, ab)
	B.step(0.02)
	local h = one(B, by(40), "projectile only")
	assert(h.layer == "lin" and h.guarded and h.ice_aim and h.ability_name == ICICLE, "projectile identity")
end)

check("1.3 a wind-up that ends without an event still links the projectile", function()
	local B, lich, ab = wind_up(8)
	ab.phase = false
	B.step(0.06)
	B.shoot(9, "", lich, vec(560, 0), -1200, 0)
	local h = one(B, by(40), "projectile after a missed end event")
	assert(h.layer == "lin" and h.guarded and h.ice_aim and h.ability_name == ICICLE, "projectile identity")
end)

check("1.3 control: interrupted wind-up, foreign source and far start get no icicle identity", function()
	local B, lich, ab = wind_up(3)
	finish(B, lich, ab)
	B.step(0.02)
	assert(#B.rows(by(40)) == 0, "interrupted wind-up left a lane")
	B.shoot(10, "", lich, vec(580, 0), -1200, 0)
	assert(not one(B, lin, "late shot").ice_aim, "shot after an interrupt became an icicle")
	local C, l2, a2 = wind_up(8)
	local other = C.unit({name = "npc_dota_dark_carnival_clown", idx = 41, x = 600, y = 0, team = 3})
	finish(C, l2, a2)
	C.shoot(11, "", other, vec(580, 0), -1200, 0)
	assert(not one(C, lin, "foreign shot").ice_aim, "foreign shot took the lane")
	assert(#C.rows(by(40)) == 1, "foreign shot removed the lane")
	local E, l3, a3 = wind_up(8)
	finish(E, l3, a3)
	E.shoot(12, "", l3, vec(0, 900), -1200, 0)
	assert(not one(E, lin, "far shot").ice_aim, "shot from another place took the lane")
	for _ = 1, 30 do E.step(0.1) end
	assert(#E.rows(function(h) return h.layer == "predict" end) == 0, "released lane never expired")
end)

check("1.3 a named icicle without a source retires the lane only along its direction", function()
	local B, lich, ab = wind_up(8)
	finish(B, lich, ab)
	B.shoot(13, "particles/units/heroes/lich_icicle.vpcf", nil, vec(600, 0), 0, 1200)
	assert(#B.rows(function(h) return h.layer == "predict" end) == 1, "crossing icicle removed the lane")
	B.shoot(14, "particles/units/heroes/lich_icicle.vpcf", nil, vec(600, 0), -1200, 0)
	assert(#B.rows(function(h) return h.layer == "predict" end) == 0, "matching icicle kept the lane")
end)

local function bomb_marker()
	local B = boot()
	B.shared.boss_active_name = LICH
	B.pt(50, MARKER)
	B.cp(50, 0, 300, 0)
	B.cp(50, 1, 275, 0)
	B.step()
	return B
end
local function spot(h) return h.x and math.abs(h.x - 300) < 1 and math.abs(h.y) < 1 and h.sh == "circle" end

check("2.1 the warning shrinks to 275 and ends a quarter second after the burst", function()
	local B = bomb_marker()
	assert(one(B, spot, "warning").r == 655, "warning radius before the burst")
	B.step(0.5)
	B.shoot(60, SHARD, nil, vec(300, 0), 1200, 0, 1500)
	local h = one(B, spot, "burst")
	assert(h.r == 275 and h.icicle_burst == true and h.t_exp <= B.T.now + 0.25, "burst radius " .. tostring(h.r))
	assert(B.H.query(700, 300, B.T.now).count == 0 or not spot(B.H.query(700, 300, B.T.now).primary), "old radius still dangerous")
	B.step(0.3)
	assert(#B.rows(spot) == 0, "burst circle outlived the explosion")
end)

check("2.1 shards that were not reported are predicted on the eight rays", function()
	local B = bomb_marker()
	B.step(0.5)
	B.shoot(61, SHARD, nil, vec(300, 0), 1200, 0, 1500)
	B.step(0.01)
	local rays = B.rows(function(h) return h.label == "ice_spread" end)
	assert(#rays == 7, "predicted rays " .. #rays)
	B.shoot(62, SHARD, nil, vec(300, 0), 0, 1200, 1500)
	assert(#B.rows(function(h) return h.label == "ice_spread" end) == 6, "reported ray kept its prediction")
end)

check("2.1 control: a far or slow projectile does not confirm the burst", function()
	local B = bomb_marker()
	B.step(0.5)
	B.shoot(63, SHARD, nil, vec(900, 400), 1200, 0, 1500)
	B.shoot(64, SHARD, nil, vec(300, 0), 700, 0, 1500)
	assert(one(B, spot, "warning").r == 655, "unrelated projectile confirmed the burst")
end)

local WINDUPS = {
	{"npc_dota_dark_carnival_nyx_assassin", "dark_carnival_nyx_assassin_impale", 0.4, "impale_aim", -500},
	{"npc_dota_ranged_clown", "ranged_clown_attack", 0.8, "clown_windup", -950},
}
for i, c in ipairs(WINDUPS) do
	check("2.2 " .. c[2] .. " warns during the wind-up and hands off to the projectile", function()
		local B = boot()
		local npc, ab = B.caster(c[1], 70 + i, 600, 0, c[2])
		local t0 = B.T.now
		B.animate(npc)
		B.step(0.05)
		local h = one(B, by(npc.idx), "wind-up")
		assert(h.label == c[4] and h.guarded and h.windup and near(h.launch, t0 + c[3], 0.06), "wind-up " .. tostring(h.label) .. " " .. tostring(h.launch - t0))
		assert(h.ux == -1 and h.uy == 0 and h.x == 600, "wind-up axis")
		assert(B.H.query(200, 0, B.T.now).count == 1 and B.H.query(200, 400, B.T.now).count == 0, "wind-up lane contact")
		while B.T.now < t0 + c[3] - 0.011 do B.step(0.05) B.animate(npc) end
		ab.phase = false
		B.shoot(80 + i, "", npc, vec(600, 0), c[5], 0, 750)
		local shot = one(B, by(npc.idx), "projectile only")
		assert(shot.layer == "lin" and shot.guarded and shot.ability_name == c[2], "projectile identity " .. tostring(shot.ability_name))
		ab.phase = true
		B.animate(npc)
		one(B, by(npc.idx), "wind-up came back right after the shot")
	end)
	check("2.2 " .. c[2] .. " warning disappears when the cast is cancelled", function()
		local B = boot()
		local npc, ab = B.caster(c[1], 90 + i, 600, 0, c[2])
		B.animate(npc)
		assert(#B.rows(by(npc.idx)) == 1, "no wind-up")
		ab.phase = false
		B.H.on_unit_animation_end({unit = npc})
		B.step(0.02)
		assert(#B.rows(by(npc.idx)) == 0, "cancelled wind-up kept")
		ab.phase = true
		B.animate(npc)
		assert(#B.rows(by(npc.idx)) == 1, "no second wind-up")
		ab.phase = false
		for _ = 1, 6 do B.step(0.05) end
		assert(#B.rows(by(npc.idx)) == 0, "lost end event kept the wind-up")
	end)
end

check("2.2 control: unknown facing gives no wind-up lane", function()
	local B = boot()
	for i, c in ipairs(WINDUPS) do
		B.animate((B.caster(c[1], 100 + i, 600, 0, c[2], 0, 0)))
		assert(#B.rows(by(100 + i)) == 0, c[2] .. " guessed a direction")
	end
end)

check("Sven hammer aim turns into the marked landing", function()
	local B = boot()
	B.shared.boss_active_name = "npc_dota_sven_automaton"
	local sven = B.caster("npc_dota_sven_automaton", 110, 900, 0, "dark_carnival_sven_automaton_storm_hammer")
	local t0 = B.T.now
	B.animate(sven)
	local aim = one(B, function(h) return h.label == "hammer_aim" end, "aim")
	assert(aim.guarded and math.abs(aim.x) < 1e-6 and aim.precaution, "aim point " .. aim.x)
	B.step(0.05)
	B.H.on_particle_create({index = 111, fullName = MARKER, position = vec(300, 0)})
	B.cp(111, 0, 300, 0)
	B.cp(111, 1, 275, 0)
	B.step()
	local h = one(B, function(x) return x.label == "storm_hammer" end, "landing")
	assert(h.guarded and h.t == B.H.TIER_LETHAL and h.dmax == 1090 and h.source_idx == 110 and h.t_hit > t0 + 0.3, "landing fields")
	assert(#B.rows(function(x) return x.label == "hammer_aim" end) == 0, "aim kept after the mark")
	B.H.on_particle_destroy({index = 111})
	B.step()
	assert(#B.rows(function(x) return x.hammer end) == 1, "landing lost when its particle ended early")
	local C = boot()
	C.pt(112, MARKER)
	C.cp(112, 0, 300, 0)
	C.cp(112, 1, 275, 0)
	C.step()
	assert(#C.rows(function(x) return x.label == "storm_hammer" end) == 0, "control: marker of another room became a hammer")
end)

check("Sven, Life Stealer and shaman swings expire with the strike", function()
	for i, c in ipairs({
		{"npc_dota_sven_automaton", "dark_carnival_sven_automaton_cleaving_strike", 10},
		{"npc_dota_life_stealer_automaton", "dark_carnival_life_stealer_automaton_swipe", 28},
		{"npc_dota_dark_carnival_frog_shaman", "dark_carnival_frog_shaman_swing", 115},
	}) do
		local B = boot()
		B.animate((B.caster(c[1], 120 + i, 300, 0, c[2])))
		local h = one(B, function(x) return x.id == "cast:" .. (120 + i) end, c[2])
		assert(h.sh == "cone" and h.guarded and h.sweep_pad == c[3] and h.t_exp <= B.T.now + 0.3001, c[2] .. " cone")
	end
	local B = boot()
	B.animate((B.caster("npc_dota_dark_carnival_clown", 129, 300, 0, "dark_carnival_flamethrower")))
	assert(#B.rows(function(x) return x.sweep_pad and x.guarded and x.sh == "cone" end) == 0, "control cone")
end)

check("Sven cleave wave warns before release and yields to the projectile", function()
	local B = boot()
	local sven, ab = B.caster("npc_dota_sven_automaton", 130, 600, 0, "dark_carnival_sven_automaton_cleave_wave")
	local t0 = B.T.now
	B.animate(sven)
	local h = one(B, function(x) return x.id == "cast:130" end, "wave wind-up")
	assert(h.sven_wave and h.windup and h.guarded and near(h.launch, t0 + 0.5) and h.w == 164, "wave wind-up fields")
	for _ = 1, 9 do B.step(0.05) B.animate(sven) end
	ab.phase = false
	B.shoot(131, "particles/dark_carnival/sven_cleave_wave.vpcf", sven, vec(600, 0), -1200, 0, 5000)
	assert(#B.rows(function(x) return x.sven_wave end) == 0, "wind-up kept after the wave")
	assert(one(B, lin, "wave").guarded, "wave not guarded")
end)

check("Ravage holds a close circle until the wave starts", function()
	local B = boot()
	local tide, ab = B.caster("npc_dota_tidehunter_automaton", 140, 500, 0, "dark_carnival_tidehunter_automaton_ravage")
	B.animate(tide)
	local h = one(B, function(x) return x.ravage end, "ravage")
	assert(h.sh == "circle" and h.r == 680 and h.t_hit == h.t0 and h.t0 > B.T.now + 1, "ravage before the wave")
	local start = h.t0
	while B.T.now <= start do B.step(0.05) B.animate(tide) end
	h = one(B, function(x) return x.ravage end, "ravage wave")
	assert(h.sh == "donut" and near(h.t0, start) and h.r > 680, "ravage wave")
	ab.phase = false
	B.H.on_unit_animation_end({unit = tide})
	B.step()
	assert(#B.rows(function(x) return x.ravage end) == 1, "wave lost at the end of the animation")
	local C = boot()
	local t2, a2 = C.caster("npc_dota_tidehunter_automaton", 141, 500, 0, "dark_carnival_tidehunter_automaton_ravage")
	C.animate(t2)
	a2.phase = false
	C.H.on_unit_animation_end({unit = t2})
	C.step()
	assert(#C.rows(function(x) return x.ravage end) == 0, "control: cancelled ravage kept")
end)

check("Morphling Sharpshooter charge keeps an aimed lane until the shot", function()
	local B = boot()
	local aim = "modifier_" .. MORPH .. "morph_hoodwink_sharpshooter_aim"
	local wind = "modifier_" .. MORPH .. "sharpshooter_windup"
	local boss = B.unit({name = "npc_dota_morphling_automaton", idx = 150, x = 900, y = 0, team = 3, fx = -1, fy = 0, mods = {[wind] = true}})
	B.step(0.06)
	local h = one(B, function(x) return x.hw_aim end, "charge lane")
	assert(h.windup and h.t == B.H.TIER_LETHAL and h.source_idx == 150 and h.ux == -1, "charge lane fields")
	boss.fx, boss.fy = 0, 1
	B.step(0.06)
	assert(one(B, function(x) return x.hw_aim end, "charge lane").uy == 1, "lane does not follow the aim")
	boss.mods = {[aim] = true}
	B.step(0.06)
	assert(#B.rows(function(x) return x.hw_aim end) == 1, "lane lost during the aim")
	boss.mods = {}
	B.step(0.06)
	assert(#B.rows(function(x) return x.hw_aim end) == 0, "lane kept after the charge")
	local C = boot()
	C.unit({name = "npc_dota_dark_carnival_clown", idx = 151, x = 900, y = 0, team = 3, fx = -1, fy = 0, mods = {[wind] = true}})
	C.step(0.06)
	assert(#C.rows(function(x) return x.hw_aim end) == 0, "control: another unit got the lane")
end)

check("Morphling dropping a copied form cancels its unfinished casts", function()
	local B = boot()
	local boss, ab = B.caster("npc_dota_morphling_automaton", 160, 600, 0, MORPH .. "kez_raptor_dance")
	B.animate(boss)
	assert(#B.rows(by(160)) == 1, "no form cast")
	B.H.on_start_sound({name = "Hero_Morphling.ReplicateEnd", source = boss})
	ab.phase = false
	B.step(0.01)
	assert(#B.rows(by(160)) == 0, "cast of the dropped form kept")
	local C = boot()
	local other = C.caster("npc_dota_morphling_automaton", 161, 600, 0, MORPH .. "kez_raptor_dance")
	C.animate(other)
	C.H.on_start_sound({name = "Hero_Morphling.ReplicateStart", source = other})
	assert(#C.rows(by(161)) == 1, "control: another sound cancelled the cast")
end)

check("Morphling repeated strikes stay dangerous after the first hit", function()
	local B = boot()
	local boss, ab = B.caster("npc_dota_morphling_automaton", 162, 300, 0, MORPH .. "kez_raptor_dance")
	B.animate(boss)
	local h = one(B, by(162), "series")
	local hit, last = h.t_hit, h.series_until
	assert(last and last > hit + 0.7, "series end")
	while B.T.now < hit do B.step(0.05) if B.T.now < hit then B.animate(boss) end end
	ab.phase = false
	B.H.on_unit_animation_end({unit = boss})
	boss.x = 260
	B.step(0.3)
	h = one(B, by(162), "series after the first hit")
	assert(h.x == 260 and near(h.t_exp, last), "series does not follow the caster")
	boss.dead = true
	B.step(0.05)
	assert(#B.rows(by(162)) == 0, "dead caster kept the series")
end)

check("Morphling Earthshock marker takes its delay from the cast", function()
	local B = boot()
	B.shared.boss_active_name = "npc_dota_morphling_automaton"
	local boss = B.caster("npc_dota_morphling_automaton", 163, 900, 0, MORPH .. "ursa_earthshock")
	local r = B.H.KV_ABILITIES[MORPH .. "ursa_earthshock"].r
	B.animate(boss)
	B.H.on_particle_create({index = 164, fullName = MARKER, position = vec(300, 0)})
	B.cp(164, 0, 300, 0)
	B.cp(164, 1, r, 0)
	B.step()
	local h = one(B, function(x) return x.label == "morph_earthshock" end, "marker")
	assert(h.guarded and h.source_idx == 163 and h.t_hit > B.T.now + 1.2 and h.t_hit < B.T.now + 1.6, "marker timing")
	local C = boot()
	C.shared.boss_active_name = "npc_dota_morphling_automaton"
	C.pt(165, MARKER)
	C.cp(165, 0, 300, 0)
	C.cp(165, 1, r, 0)
	C.step()
	assert(#C.rows(function(x) return x.label == "morph_earthshock" end) == 0, "control: marker without the cast")
end)

check("Dragon Slave leaves burning ground behind the wave", function()
	local B = boot()
	local boss = B.unit({name = "npc_dota_morphling_automaton", idx = 170, x = 900, y = 0, team = 3})
	B.shoot(171, "particles/dark_carnival/morphling_dragon_slave.vpcf", boss, vec(900, 0), -1200, 0, 1200)
	for _ = 1, 5 do B.step(0.1) end
	local fire = B.rows(function(x) return x.layer == "ground" and x.label == "dragon_slave_trail" end)
	assert(#fire >= 4, "burning patches " .. #fire)
	for _, h in ipairs(fire) do assert(h.sh == "zone" and h.x <= 901 and h.x >= 200 and h.t_exp > B.T.now, "patch outside the travelled part") end
	assert(B.H.query(700, 0, B.T.now).count >= 1, "ground behind the wave counted as safe")
	local C = boot()
	local w = C.unit({name = "npc_dota_morphling_automaton", idx = 172, x = 900, y = 0, team = 3})
	C.shoot(173, "particles/dark_carnival/dungeon_pugna_blast.vpcf", w, vec(900, 0), -1200, 0, 1200)
	for _ = 1, 5 do C.step(0.1) end
	assert(#C.rows(function(x) return x.layer == "ground" end) == 0, "control: another wave burned the ground")
end)

check("Unnamed Morphling wave at 400 speed is a Tidal Wave", function()
	local B = boot()
	local boss = B.unit({name = "npc_dota_morphling_automaton", idx = 174, x = 900, y = 0, team = 3})
	B.shoot(175, "", boss, vec(900, 0), -400, 0, 2000)
	assert(one(B, lin, "wave").ability_name == MORPH .. "tidal_wave", "wave stayed unclassified")
	local C = boot()
	local clown = C.unit({name = "npc_dota_dark_carnival_clown", idx = 176, x = 900, y = 0, team = 3})
	C.shoot(177, "", clown, vec(900, 0), -400, 0, 2000)
	assert(one(C, lin, "other").ability_name ~= MORPH .. "tidal_wave", "control: foreign wave classified")
end)

check("Bone ball follows its measured path", function()
	local B = boot()
	B.H.on_particle_create({index = 180, fullName = "particles/dark_carnival/undead_bone_ball.vpcf", position = vec(400, 0)})
	B.cp(180, 0, 400, 0)
	B.step(0.05)
	for i = 1, 6 do
		B.cp(180, 0, 400 - 15 * i, 0)
		B.step(0.05)
	end
	local h = one(B, function(x) return x.rolling end, "ball")
	assert(h.sh == "moving_unit" and h.vx < -200 and h.vx >= -351 and near(h.vy, 0), "ball speed " .. tostring(h.vx))
	assert(h.r >= 220 and h.x == 310, "ball centre")
	assert(B.H.query(2000, 2000, B.T.now).count == 0, "control: ball reaches the whole room")
end)

check("Infested enemy covers the blast plus the hull and is not delayed to its timer", function()
	local B = boot()
	B.shared.boss_active_name = "npc_dota_life_stealer_automaton"
	B.env.NPC.GetModifiers = function(e) return e.idx == 190 and {{n = "modifier_dark_carnival_life_stealer_automaton_infest"}} or {} end
	B.env.Modifier.GetName = function(m) return m.n end
	B.env.Modifier.GetDieTime = function() return B.T.now + 3 end
	B.unit({name = "npc_dota_dark_carnival_clown", idx = 190, x = 510, y = 0, team = 3})
	B.unit({name = "npc_dota_dark_carnival_clown", idx = 191, x = -510, y = 0, team = 3})
	B.step(0.06)
	local h = one(B, function(x) return x.label == "ls_infest" end, "host")
	assert(h.r == 505 and h.exact_tti == false and h.x == 510, "host circle " .. h.r)
end)

local WHEEL = "particles/dark_carnival/cogliacci_wheel_projectile_linear.vpcf"
local function wheel_wave(gap, seen)
	local B = boot()
	for i = 1, 8 do
		B.pt(200 + i, WHEEL)
		B.cp(200 + i, 0, 100 * i, 800)
	end
	local start = B.T.now + 0.5
	for i = 1, seen do
		B.T.now = start + (i - 1) * gap
		B.cp(200 + i, 1, 0, -800)
	end
	B.step(0)
	return B, start, one(B, function(x) return x.sh == "wheel_proj" and x.x == 800 end, "waiting wheel")
end

check("Spinning wheel launches are paced by the measured releases", function()
	for _, gap in ipairs({0.03, 0.06, 0.08}) do
		local B, start, h = wheel_wave(gap, 3)
		local lane = assert(B.H.wheel_forecast(h, B.T.now), "no forecast")
		assert(near(lane.t0, start + 7 * gap, 1e-3), "gap " .. gap .. " forecast at " .. (lane.t0 - start))
	end
	local B, _, h = wheel_wave(0.06, 1)
	assert(not B.H.wheel_forecast(h, B.T.now), "control: one release gave a forecast")
end)

check("Riding and stomping bosses win over a passive reach circle", function()
	local B = boot()
	local list = B.H.active_list()
	local boss = B.unit({name = "npc_dota_creature_primal_beast", idx = 210, x = 100, y = 0, team = 3})
	local grab = {id = "a", layer = "guard", sh = "zone", x = 0, y = 0, r = 400, t = 3, t0 = 100, t_hit = 0, t_exp = 999, dmax = 0, pulverize = true, precaution = true, src_ent = boss}
	local stomp = {id = "b", layer = "guard", sh = "circle", x = 0, y = 0, r = 400, t = 3, t0 = 100, t_hit = 100.4, t_exp = 999, dmax = 500, trample = true, src_ent = boss}
	list[1], list[2] = grab, stomp
	local q = B.H.query(0, 0, 100)
	assert(q.primary == stomp and q.min_tti == 0, "stomp is not the steering threat")
	list[1], list[2] = grab, nil
	assert(B.H.query(0, 0, 100).primary == grab, "control: lone reach circle")
	local ring = {id = "c", layer = "pt", sh = "zone", x = 0, y = 0, r = 400, t = 3, t0 = 100, t_hit = 0, t_exp = 999, dmax = 0, wheel_ring = true}
	local saw = {id = "d", layer = "lin", sh = "capsule", x = 200, y = 0, ux = -1, uy = 0, vx = -800, vy = 0, spd = 800, dist = 900, w = 70, t = 3, t0 = 100, t_hit = 0, t_exp = 999, dmax = 0, wheel = true}
	list[1], list[2] = ring, saw
	assert(B.H.query(0, 0, 100).primary == saw, "live wheel is not the steering threat")
	saw.x = 700
	assert(B.H.query(0, 0, 100).primary == ring, "control: distant wheel replaced the ring")
end)

check("Leaving the room clears every remembered cast", function()
	local B, lich, ab = wind_up(8)
	finish(B, lich, ab)
	B.H.last_hammer = {idx = 1, t = B.T.now}
	B.shared.in_airlock = true
	B.step(0.01)
	assert(#B.H.active_list() == 0 and B.H.last_hammer == nil and next(B.H.ice_index) == nil, "state kept in the airlock")
	B.shared.in_airlock = false
	B.step(0.01)
	B.shoot(220, "", lich, vec(580, 0), -1200, 0)
	assert(not one(B, lin, "shot").ice_aim, "lane of the previous room linked a new shot")
end)

check("A late death or end event of a recycled index keeps the new unit", function()
	local B = boot()
	local shield = {["modifier_lich_frost_shield"] = true}
	B.shared.boss_active_name = LICH
	local new = B.unit({name = "npc_dota_dark_carnival_clown", idx = 230, x = 300, y = 0, team = 3, mods = shield})
	B.step(0.06)
	assert(#B.rows(function(h) return h.id == "unit:230" end) == 1, "no shield aura")
	B.H.on_npc_dying({__ent = true, name = "npc_dota_dark_carnival_clown", idx = 230, x = 0, y = 0, team = 3, dead = true})
	B.T.now = B.T.now + 0.01
	B.H.tick(B.hero)
	assert(#B.rows(function(h) return h.id == "unit:230" end) == 1, "stale death removed the new carrier")
	new.dead = true
	B.H.on_npc_dying(new)
	B.step(0.01)
	assert(#B.rows(function(h) return h.id == "unit:230" end) == 0, "control: real death kept the aura")
end)

if #failed > 0 then error(#failed .. " failed:\n" .. table.concat(failed, "\n"), 0) end
print("r60_hazards ok")
