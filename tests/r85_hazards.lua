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

local LICH_SHOTS = {
	{"particles/units/heroes/lich_icicle.vpcf", "lich_icicle", true},
	{"particles/dark_carnival/icicle_bomb_shard.vpcf", "icicle_bomb", false},
	{"particles/dark_carnival/chain_frost_linear.vpcf", "chain_frost", false},
}
for _, c in ipairs(LICH_SHOTS) do
	check("U1 flying " .. c[2] .. " stays guarded through register_linear and blocks attack", function()
		local B = boot()
		local target = B.unit({name = "npc_dota_dark_carnival_clown", idx = 2, x = 80, y = 0, team = 3})
		local lich = B.unit({name = "npc_dota_lich_automaton", idx = 3, x = 2000, y = 0, team = 3})
		B.shoot(7, c[1], lich, vec(700, 0), -1200, 0)
		local rows = B.rows(function(h) return h.layer == "lin" end)
		assert(#rows == 1, "rows " .. #rows)
		local h = rows[1]
		assert(h.guarded == true and h.sh == "capsule", c[2] .. " lost guarded")
		if c[2] ~= "chain_frost" then assert(h.ice_shot == true, c[2] .. " ice_shot") end
		assert((h.ice_aim == true) == c[3], c[2] .. " ice_aim " .. tostring(h.ice_aim))
		assert(B.attack(target) == "block", c[2] .. " attack in range allowed")
	end)
end

check("U1 flying hex_shockwave and tendrils stay guarded", function()
	local B = boot()
	local shaman = B.unit({name = "npc_dota_dark_carnival_frog_shaman", idx = 4, x = 900, y = 0, team = 3})
	local frog = B.unit({name = "npc_dota_dark_carnival_stun_frog", idx = 5, x = 0, y = 900, team = 3})
	B.shoot(8, "particles/dark_carnival/hex_shockwave.vpcf", shaman, vec(900, 0), -900, 0, 1000)
	B.shoot(9, "particles/dark_carnival/frogmen_arm_of_the_deep_projectile.vpcf", frog, vec(0, 900), 0, -400, 600)
	local hex = B.rows(function(h) return h.layer == "lin" and h.ability_name == "dark_carnival_frog_shaman_fish_hex" end)
	local tend = B.rows(function(h) return h.layer == "lin" and h.ability_name == "dark_carnival_frogmen_tendrils_of_the_deep" end)
	assert(#hex == 1 and hex[1].guarded == true, "hex not guarded")
	assert(#tend == 1 and tend[1].guarded == true and tend[1].frog_fan == true, "tendrils not guarded")
end)

check("U1 control: unguarded linear keeps attack in range", function()
	local B = boot()
	local target = B.unit({name = "npc_dota_dark_carnival_clown", idx = 2, x = 80, y = 0, team = 3})
	B.shoot(7, "particles/dark_carnival/dungeon_pugna_blast.vpcf", nil, vec(700, 0), -1200, 0)
	local rows = B.rows(function(h) return h.layer == "lin" end)
	assert(#rows == 1 and not rows[1].guarded, "control row guarded")
	assert(B.attack(target) == "allow", "control attack blocked")
end)

local LANES = {
	{"npc_dota_dark_carnival_bubble_frog", "dark_carnival_bubble_cannon", "bubble_lane:"},
	{"npc_dota_jester_archer", "jester_arrow_barrage", "archer:"},
	{"npc_dota_ranged_clown_flamethrower", "dark_carnival_flamethrower", "flame:"},
}
for i, c in ipairs(LANES) do
	check("R3.2 " .. c[2] .. " threat exists during wind-up before channel", function()
		local B = boot()
		local npc, ab = B.caster(c[1], 10 + i, 600, 0, c[2])
		B.animate(npc)
		local id = c[3] .. npc.idx
		local rows = B.rows(function(h) return h.id == id end)
		assert(#rows == 1, c[2] .. " no wind-up threat")
		assert(rows[1].t_hit > B.T.now and rows[1].guarded == true, c[2] .. " wind-up timing")
		ab.phase, ab.ch, npc.channel = false, true, true
		B.step(0.05)
		B.animate(npc)
		rows = B.rows(function(h) return h.source_idx == npc.idx end)
		assert(#rows == 1 and rows[1].id == id and rows[1].t_hit == 0, c[2] .. " channel duplicated or not live")
	end)
end

check("R3.2 tendrils fan wind-up then single projectile without duplicates", function()
	local B = boot()
	local frog = B.caster("npc_dota_dark_carnival_stun_frog", 20, 600, 0, "dark_carnival_frogmen_tendrils_of_the_deep")
	local t0 = B.T.now
	B.animate(frog)
	local fan = B.rows(function(h) return h.tendril end)
	assert(#fan == 3, "fan lanes " .. #fan)
	local co = math.cos(math.rad(17))
	local seen = {}
	for _, h in ipairs(fan) do
		assert(h.frog_fan and h.guarded and h.windup and h.label == "tendrils_windup" and h.dmax == 240, "fan row fields")
		assert(math.abs(h.launch - (t0 + 0.75)) < 1e-6 and h.t_hit == h.launch, "launch")
		local dot = h.ux * -1 + h.uy * 0
		seen[#seen + 1] = dot
		assert(math.abs(dot - 1) < 1e-6 or math.abs(dot - co) < 1e-6, "fan angle " .. dot)
	end
	B.T.now = t0 + 0.6
	B.shoot(30, "particles/dark_carnival/frogmen_arm_of_the_deep_projectile.vpcf", frog, vec(600, 0), -400, 0, 600)
	assert(#B.rows(function(h) return h.tendril end) == 0, "wind-up kept after projectile")
	local shots = B.rows(function(h) return h.source_idx == frog.idx end)
	assert(#shots == 1 and shots[1].layer == "lin" and shots[1].frog_fan and shots[1].guarded, "projectile row")
	B.animate(frog)
	assert(#B.rows(function(h) return h.tendril end) == 0, "wind-up re-added right after shot")
end)

check("R3.2 hex wind-up is one lane and hands off to the projectile", function()
	local B = boot()
	local shaman = B.caster("npc_dota_dark_carnival_frog_shaman", 21, 0, 700, "dark_carnival_frog_shaman_fish_hex", 0, -1)
	B.animate(shaman)
	local lanes = B.rows(function(h) return h.tendril end)
	assert(#lanes == 1 and lanes[1].label == "hex_windup" and lanes[1].dmax == 300 and not lanes[1].frog_fan, "hex wind-up")
	B.shoot(31, "particles/dark_carnival/hex_shockwave.vpcf", shaman, vec(0, 700), 0, -900, 1000)
	assert(#B.rows(function(h) return h.tendril end) == 0, "hex wind-up kept")
	assert(#B.rows(function(h) return h.source_idx == shaman.idx end) == 1, "hex duplicate")
end)

check("R3.2 control: unrelated projectile keeps tendrils wind-up", function()
	local B = boot()
	local frog = B.caster("npc_dota_dark_carnival_stun_frog", 22, 600, 0, "dark_carnival_frogmen_tendrils_of_the_deep")
	B.animate(frog)
	B.shoot(32, "particles/dark_carnival/dungeon_pugna_blast.vpcf", nil, vec(600, 0), -1200, 0)
	assert(#B.rows(function(h) return h.tendril end) == 3, "unrelated shot cleared wind-up")
end)

local MARKER = "particles/dark_carnival/calldown_marker.vpcf"
local ICE = "particles/dark_carnival/icicle_bomb_projectile.vpcf"
local function marker_rows(B) return B.rows(function(h) return h.x and math.abs(h.x - 300) < 1 and h.layer ~= "lin" end) end

check("R3.3 lone Lich-room marker becomes lethal icicle warning", function()
	local B = boot()
	B.shared.boss_active_name = "npc_dota_lich_automaton"
	B.pt(50, MARKER)
	B.cp(50, 0, 300, 0)
	B.cp(50, 1, 275, 0)
	B.step()
	local rows = marker_rows(B)
	assert(#rows == 1, "rows " .. #rows)
	local h = rows[1]
	assert(h.r == 655 and h.dmax == 1350 and h.guarded == true and h.t == B.H.TIER_LETHAL and h.icicle_warning == true, "marker " .. tostring(h.r) .. " " .. tostring(h.dmax))
	assert(h.ability_name == "dark_carnival_lich_automaton_icicle_bomb", "ability")
end)

check("R3.3 marker then icicle projectile merge", function()
	local B = boot()
	B.shared.boss_active_name = "npc_dota_lich_automaton"
	B.pt(51, MARKER)
	B.cp(51, 0, 300, 0)
	B.cp(51, 1, 275, 0)
	B.pt(52, ICE)
	B.cp(52, 5, 300, 0)
	B.step()
	local rows = marker_rows(B)
	assert(#rows == 1, "rows " .. #rows)
	assert(rows[1].r == 655 and rows[1].guarded == true and rows[1].dmax == 1350 and rows[1].t == B.H.TIER_LETHAL, "merged marker")
end)

check("R3.3 icicle projectile then marker merge", function()
	local B = boot()
	B.shared.boss_active_name = "npc_dota_lich_automaton"
	B.pt(53, ICE)
	B.cp(53, 5, 300, 0)
	B.pt(54, MARKER)
	B.cp(54, 0, 300, 0)
	B.cp(54, 1, 275, 0)
	B.step()
	local rows = marker_rows(B)
	assert(#rows == 1, "rows " .. #rows)
	assert(rows[1].r == 655 and rows[1].guarded == true and rows[1].icicle_warning == true and rows[1].dmax == 1350, "merged marker r " .. tostring(rows[1].r))
end)

check("R3.3 control: marker outside Lich room and other radius stay ordinary", function()
	local B = boot()
	B.pt(55, MARKER)
	B.cp(55, 0, 300, 0)
	B.cp(55, 1, 275, 0)
	B.step()
	local rows = marker_rows(B)
	assert(#rows == 1 and rows[1].r == 275 and rows[1].dmax == 1200 and not rows[1].guarded and rows[1].t == B.H.TIER_HEAVY, "plain marker changed")
	local L = boot()
	L.shared.boss_active_name = "npc_dota_lich_automaton"
	L.pt(56, MARKER)
	L.cp(56, 0, 300, 0)
	L.cp(56, 1, 400, 0)
	L.step()
	rows = marker_rows(L)
	assert(#rows == 1 and rows[1].r == 400 and not rows[1].guarded, "lich 400 marker changed")
end)

check("R6 KV_ABILITIES entries hold the corrected values", function()
	local KV = boot().H.KV_ABILITIES
	local want = {
		dark_carnival_cosmic_jelly_acid_burst = {t = 2, dur = 5},
		dark_carnival_morphling_automaton_dark_seer_ion_shell = {t = 3},
		dark_carnival_nyx_assassin_impale = {d = 750},
		dark_carnival_primal_beast_pulverize = {ch = 4},
		dark_carnival_sven_automaton_storm_hammer = {sh = "circle", t = 3, dmax = 1090},
		dark_carnival_tidehunter_automaton_anchor_smash = {cp = 0, no_lazy = true},
		dark_carnival_undead_tusk_walrus_kick = {sh = "circle", r = 150, t = 3, dmax = 1900, offset = 150, ang = false},
		dark_carnival_undying_clown_zombie_bite = {sh = "circle", r = 165, offset = 150, ang = false},
		giga_frog_rock_throw = {dmax = 4000},
	}
	for name, fields in pairs(want) do
		local kv = assert(KV[name], name)
		for k, v in pairs(fields) do
			if v == false then assert(kv[k] == nil, name .. "." .. k .. " present")
			else assert(kv[k] == v, name .. "." .. k .. "=" .. tostring(kv[k])) end
		end
	end
end)

check("R6 walrus kick and zombie bite register offset circles", function()
	local B = boot()
	local tusk = B.caster("npc_dota_dark_carnival_undead_tusk", 60, 400, 0, "dark_carnival_undead_tusk_walrus_kick")
	local t0 = B.T.now
	B.animate(tusk)
	local k = B.rows(function(h) return h.source_idx == 60 end)
	assert(#k == 1 and k[1].sh == "circle" and k[1].kick == true and k[1].guarded == true, "kick row")
	assert(k[1].x == 250 and k[1].r == 175 and math.abs(k[1].t_hit - (t0 + 1)) < 1e-6 and k[1].dmax == 1900, "kick geometry")
	local zombie = B.caster("npc_dota_undying_clown", 61, 0, 400, "dark_carnival_undying_clown_zombie_bite", 0, 0)
	B.animate(zombie)
	local b = B.rows(function(h) return h.source_idx == 61 end)
	assert(#b == 1 and b[1].bite == true and b[1].x == 0 and b[1].y == 400 and b[1].r == 340, "bite without facing")
end)

check("R6 control: other cone casts stay cones", function()
	local B = boot()
	local s = B.caster("npc_dota_dark_carnival_frog_shaman", 62, 400, 0, "dark_carnival_frog_shaman_swing")
	B.animate(s)
	local rows = B.rows(function(h) return h.source_idx == 62 end)
	assert(#rows == 1 and rows[1].sh == "cone", "swing changed")
end)

check("R6 anchor smash cp0 no_lazy disables exact timing", function()
	local B = boot()
	local tide = B.caster("npc_dota_tidehunter_automaton", 63, 400, 0, "dark_carnival_tidehunter_automaton_anchor_smash")
	local t0 = B.T.now
	B.animate(tide)
	local rows = B.rows(function(h) return h.source_idx == 63 and h.ability_name == "dark_carnival_tidehunter_automaton_anchor_smash" end)
	assert(#rows == 1 and rows[1].exact_tti == false and math.abs(rows[1].t_hit - (t0 + 1.45)) < 1e-6, "anchor timing")
	local donkey = B.caster("npc_dota_mecha_donkey", 64, 0, 400, "dark_carnival_mecha_donkey_explosion")
	B.animate(donkey)
	rows = B.rows(function(h) return h.source_idx == 64 end)
	assert(#rows == 1 and rows[1].exact_tti == true, "control pbaoe lost exact timing")
end)

local LICH = "npc_dota_lich_automaton"
check("V Lich icicle wind-up is guarded and blocks attack before the shard flies", function()
	local B = boot()
	local target = B.unit({name = "npc_dota_dark_carnival_clown", idx = 2, x = 80, y = 0, team = 3})
	local lich = B.caster(LICH, 40, 600, 0, "dark_carnival_lich_automaton_icicle")
	local t0 = B.T.now
	B.animate(lich)
	local rows = B.rows(function(h) return h.id == "cast:40" end)
	assert(#rows == 1, "no Lich wind-up row")
	local h = rows[1]
	assert(h.ice_aim == true and h.guarded == true and h.ice_direct == true and h.windup == true, "icicle wind-up not guarded")
	assert(math.abs(h.launch - (t0 + 0.8)) < 1e-6 and h.ox == 600 and h.dist == 2500, "icicle wind-up launch/origin/range")
	assert(B.attack(target) == "block", "attack allowed inside the icicle wind-up lane")
end)

check("V Lich bomb, Chain Frost and Gush wind-ups keep the lane shape", function()
	local B = boot()
	B.animate((B.caster(LICH, 41, 600, 0, "dark_carnival_lich_automaton_icicle_bomb")))
	B.animate((B.caster(LICH, 42, 0, 600, "dark_carnival_lich_automaton_chain_frost_linear", 0, -1)))
	B.animate((B.caster("npc_dota_tidehunter_automaton", 43, -600, 0, "dark_carnival_tidehunter_automaton_gush", 1, 0)))
	local bomb = B.rows(function(h) return h.id == "cast:41" end)[1]
	local chain = B.rows(function(h) return h.id == "cast:42" end)[1]
	local gush = B.rows(function(h) return h.id == "cast:43" end)[1]
	assert(bomb and bomb.ice_aim and bomb.guarded and bomb.w >= 275 and not bomb.windup, "bomb wind-up")
	assert(chain and chain.ice_aim and chain.guarded and chain.chain_frost and chain.dist == 3000 and chain.w >= 107, "chain frost wind-up")
	assert(gush and gush.gush and gush.guarded and not gush.ice_aim, "gush wind-up")
end)

check("V control: other cast capsules stay unguarded", function()
	local B = boot()
	B.animate((B.caster("npc_dota_monkey_king", 44, 600, 0, "dark_carnival_monkey_king_boundless_strike")))
	local h = B.rows(function(x) return x.id == "cast:44" end)[1]
	assert(h and not h.guarded and not h.ice_aim and not h.windup, "control capsule changed")
end)

check("V unnamed Lich projectiles are classified by speed", function()
	local B = boot()
	local lich = B.unit({name = LICH, idx = 50, x = 2000, y = 0, team = 3})
	B.shoot(60, "", lich, vec(700, 0), -700, 0)
	local chain = B.rows(function(h) return h.layer == "lin" and h.handle == 60 end)[1]
	assert(chain and chain.chain_frost and chain.guarded, "unnamed 700 speed Lich shot not Chain Frost")
	local B2 = boot()
	local caster = B2.caster(LICH, 51, 600, 0, "dark_carnival_lich_automaton_icicle")
	B2.animate(caster)
	B2.shoot(61, "", caster, vec(620, 0), -1200, 0)
	local ice = B2.rows(function(h) return h.layer == "lin" and h.handle == 61 end)[1]
	assert(ice and ice.ice_aim and ice.guarded, "unnamed icicle after a direct wind-up not classified")
end)

check("V control: unnamed projectiles without a Lich context stay unclassified", function()
	local B = boot()
	local lich = B.unit({name = LICH, idx = 52, x = 2000, y = 0, team = 3})
	local other = B.unit({name = "npc_dota_dark_carnival_clown", idx = 53, x = 0, y = 2000, team = 3})
	B.shoot(62, "", lich, vec(700, 0), -1200, 0)
	B.shoot(63, "", other, vec(0, 700), 0, -700)
	for _, h in ipairs(B.rows(function(x) return x.layer == "lin" end)) do
		assert(not h.guarded and not h.chain_frost and not h.ice_aim, "unrelated unnamed shot classified")
	end
end)

check("V Morphling Fortune's End and Aether Remnant casts make no fake forward lane", function()
	for i, ab in ipairs({"dark_carnival_morphling_automaton_oracle_fortunes_end", "dark_carnival_morphling_automaton_void_spirit_aether_remnant"}) do
		local B = boot()
		B.animate((B.caster("npc_dota_morphling_automaton", 70 + i, 600, 0, ab)))
		assert(#B.rows(function(h) return h.id == "cast:" .. (70 + i) end) == 0, ab .. " registered a facing capsule")
	end
end)

check("V icicle warning attached to the targeted hero is kept in the Lich room", function()
	local B = boot()
	B.shared.boss_active_name = LICH
	B.H.on_particle_create({index = 90, fullName = ICE, entity = B.hero})
	B.cp(90, 5, 300, 0)
	B.step()
	assert(#marker_rows(B) == 1, "icicle warning on the target dropped")
	local C = boot()
	C.H.on_particle_create({index = 91, fullName = ICE, entity = C.hero})
	C.cp(91, 5, 300, 0)
	C.step()
	assert(#marker_rows(C) == 0, "control: ally-owned icicle outside the Lich room kept")
end)

if #failed > 0 then error(#failed .. " failed:\n" .. table.concat(failed, "\n"), 0) end
print("r85_hazards ok")
