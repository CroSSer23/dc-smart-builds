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
	return assert(load((head or "") .. src:sub(i, j - 1) .. (tail or ""), "producers", "t", setmetatable(env, {__index = _G})))()
end
local function fn(name, env)
	return fragment("function " .. name .. "(", "\nend\n", env, "\nend\nreturn " .. name)
end
local failed = {}
local function check(name, body)
	local ok, err = pcall(body)
	if not ok then failed[#failed + 1] = name .. ": " .. tostring(err) end
end
local function yes() return true end
local function no() return false end
local function zero() return 0 end
local V = {}
V.__index = V
V.__sub = function(a, b) return setmetatable({x = a.x - b.x, y = a.y - b.y, z = 0}, V) end
function V:Length2D() return math.sqrt(self.x * self.x + self.y * self.y) end
local function vec(x, y, z) return setmetatable({x = x, y = y, z = z or 0}, V) end

local function stub_env(over)
	local H = {escape = {sample_motion = function() end}, LS_RAGE_MODS = {"rage"}, ls_rage = yes, ls_flank = no}
	local ab = {level = 1, cd = 0, length = 0, phase = false}
	local hero = {ranged = true, range = 550, hp = 900}
	local env = {H = H, active = {}, cast_seen = {}, TIER_HEAVY = 2, TIER_LETHAL = 3, hero_z = 0,
		KV_ABILITIES = {giga_clown_jump_smash = {r = 375}, dark_carnival_undead_tusk_bone_ball = {t = 3, dt = "magic", cp = 0.1, dly = 1.5, dmax = 638}},
		Enum = {ModifierState = {MODIFIER_STATE_SILENCED = 1, MODIFIER_STATE_HEXED = 2}},
		ent_forward = function() return 1, 0, true end,
		Entity = {GetHealth = function() return hero.hp end, GetMaxHealth = function() return 1000 end},
		NPC = {IsRunning = yes, IsStunned = no, HasState = no, IsChannellingAbility = no, GetMoveSpeed = function() return 320 end,
			GetAbility = function() return ab end, IsRanged = function() return hero.ranged end,
			GetAttackRange = function() return hero.range end, GetAttackRangeBonus = zero,
			HasModifier = function() return hero.rage end, GetModifier = function() return {} end},
		Ability = {GetLevel = function(a) return a.level end, IsHidden = no, IsInAbilityPhase = function(a) return a.phase end,
			GetCooldown = function(a) return a.cd end, GetCooldownLength = function(a) return a.length end}}
	for k, v in pairs(over or {}) do env[k] = v end
	return env, H, ab, hero
end
local function load_all(env)
	for _, n in ipairs({"clown_jump", "giant_ready", "clown_ready", "flop_ready", "track_flop", "sven_ready", "swipe_reach", "tusk_windup"}) do
		env.H[n] = fn("H." .. n, env)
	end
	return env.H
end

check("giant_ready marks the smash start range for a ranged hero and yields to a real landing", function()
	local env = stub_env()
	local H = load_all(env)
	H.giant_ready("me", "npc", 5, vec(0, 0), vec(400, 0), 10, false)
	local h = env.active["smash_ready:5"]
	assert(h and h.smash_ready and h.r == 435 and h.precaution and h.t_exp == 10.18, "no smash_ready row")
	env.active["landing:1"] = {landing = "smash", source_idx = 5, t_exp = 11}
	H.giant_ready("me", "npc", 5, vec(0, 0), vec(400, 0), 10, false)
	assert(env.active["smash_ready:5"] == nil, "negative: a real smash landing kept the ready ring")
	env.active["landing:1"] = nil
	H.giant_ready("me", "npc", 5, vec(0, 0), vec(400, 0), 10, true)
	assert(env.active["smash_ready:5"] == nil, "negative: a casting giant kept the ready ring")
end)

check("clown_ready marks the jump circle and turns a fresh cooldown into the Jump Smash landing", function()
	local env, _, ab = stub_env()
	local H = load_all(env)
	H.clown_ready("me", "npc", 6, vec(0, 0), vec(300, 0), 10, false)
	local h = env.active["jump_ready:6"]
	assert(h and h.jump_ready and h.r == 387 and math.abs(h.t_hit - 10.54) < 1e-9, "no jump_ready row")
	ab.cd, ab.length = 1.0, 1.5
	H.clown_ready("me", "npc", 6, vec(0, 0), vec(300, 0), 10, false)
	local j = env.active["clown_jump:6"]
	assert(j and j.landing == "smash" and j.r == 375 and math.abs(j.t_hit - 10.5) < 1e-9 and math.abs(j.t0 - 9.5) < 1e-9, "a fresh Jump Smash cooldown made no landing")
	assert(env.active["jump_ready:6"] == nil, "the ready ring survived the jump")
	env.active["clown_jump:6"] = nil
	ab.length = 2.5
	H.clown_ready("me", "npc", 6, vec(0, 0), vec(300, 0), 10, false)
	assert(env.active["clown_jump:6"] == nil and env.active["jump_ready:6"] == nil, "negative: an old cooldown made a landing")
end)

check("flop_ready leads the first Belly Flop hop and track_flop forecasts both landings", function()
	local env = stub_env()
	local H = load_all(env)
	H.flop_ready("npc", 7, vec(0, 0), vec(500, 0), 10)
	local h = env.active["flop_ready:7"]
	assert(h and h.flop_ready and math.abs(h.x - 438.4) < 1e-6 and h.r == 372 and math.abs(h.t_hit - 10.78) < 1e-9, "no flop_ready row")
	H.flop_ready("npc", 7, vec(0, 0), vec(-500, 0), 10)
	assert(env.active["flop_ready:7"] == nil, "negative: a seal facing away made a flop_ready row")
	env.active["cast:7"] = {t_hit = 10.1}
	H.track_flop("npc", 7, vec(0, 0), 10, true)
	local n, s, c = env.active["flop_next:7"], env.active["flop_second:7"], env.active["cast:7"]
	assert(n and n.landing == "flop" and n.x == 400 and math.abs(n.t_hit - (10.1 + 400 / 550)) < 1e-9, "no first landing")
	assert(s and s.x == 750, "no follow-up landing")
	assert(c.flop and c.guarded and c.dist == 750 and c.spd == 550, "the cast row was not aimed")
end)

check("sven_ready marks the Cleaving Strike cone ahead and skips a hero behind", function()
	local env = stub_env()
	local H = load_all(env)
	H.sven_ready("me", "npc", 8, vec(0, 0), vec(400, 0), 10, false)
	local h = env.active["cleave_ready:8"]
	assert(h and h.cleave_ready and h.sh == "cone" and math.abs(h.r - 569.6) < 1e-6 and h.ang == 1.23, "no cleave_ready cone")
	H.sven_ready("me", "npc", 8, vec(0, 0), vec(-400, 0), 10, false)
	assert(env.active["cleave_ready:8"] == nil, "negative: a hero behind got a cleave cone")
	H.sven_ready("me", "npc", 8, vec(0, 0), vec(400, 0), 10, true)
	assert(env.active["cleave_ready:8"] == nil, "negative: a casting Sven kept the ready cone")
end)

check("swipe_reach follows a raging Life Stealer and clears for a healthy melee hero", function()
	local env, _, _, hero = stub_env()
	local H = load_all(env)
	hero.rage, hero.ranged = true, false
	H.swipe_reach("me", "npc", 9, vec(0, 0), vec(300, 0), 10)
	local h = env.active["swipe_reach:9"]
	assert(h and h.swipe_reach and h.sh == "moving_unit" and h.r == 552 and h.label == "rage_swipe" and h.lead == 0.43, "no rage swipe row")
	hero.rage = false
	H.swipe_reach("me", "npc", 9, vec(0, 0), vec(300, 0), 10.05)
	assert(env.active["swipe_reach:9"] == nil, "negative: a calm Life Stealer kept a swipe row for a healthy melee hero")
end)

check("tusk_windup marks the Bone Ball windup at the caster", function()
	local env, _, ab = stub_env()
	local H = load_all(env)
	ab.phase = true
	H.tusk_windup("npc", 11, vec(0, 0), 10)
	local h = env.active["tusk_windup:11"]
	assert(h and h.bone_windup and h.r == 368 and math.abs(h.t_hit - 11.6) < 1e-9 and math.abs(h.t_exp - 10.23) < 1e-9, "no bone windup row")
	ab.phase = false
	H.tusk_windup("npc", 11, vec(0, 0), 10)
	assert(env.active["tusk_windup:11"] == nil, "negative: an idle Tusk kept a windup row")
end)

check("scan_casts_and_units calls the boss ready producers and the Belly Flop tracker", function()
	local calls = {}
	local H = setmetatable({escape = setmetatable({}, {__index = function() return function() end end})}, {__index = function(_, k)
		return function(...) calls[#calls + 1] = k; return false end
	end})
	local units = {}
	for i, n in ipairs({"npc_dota_dark_carnival_undead_tusk", "npc_dota_life_stealer_automaton", "npc_dota_giant_melee_clown",
		"npc_dota_giga_melee_clown", "npc_dota_sven_automaton", "npc_dota_dark_carnival_undead_ogre_seal"}) do
		units[i] = {idx = 20 + i, name = n, p = vec(i * 10, 0)}
	end
	local falsy = setmetatable({}, {__index = function() return function() return false end end})
	local env = setmetatable({H = H, active = {}, cast_seen = {}, moving_ents = {}, hero_team = 2, hero_z = 0, shared = {}, next_prune_t = 99,
		Enum = {TeamType = {TEAM_ENEMY = 1}}, NPC = falsy, Modifier = falsy, Ability = falsy,
		NPCs = {InRadius = function() return units end},
		Entity = {IsEntity = yes, IsAlive = yes, IsDormant = no, GetIndex = function(u) return u.idx end, GetAbsOrigin = function(u) return u.p end},
		safe_uname = function(u) return u.name end, is_ally_npc = no, slot_abilities = function() return {} end,
		match_moving_spec = function() return nil end},
		{__index = function(_, k) local g = _G[k]; if g ~= nil then return g end; return function() return false end end})
	local scan = fragment("local function scan_casts_and_units(", "\nend\n", env, "\nend\nreturn scan_casts_and_units")
	scan({p = vec(0, 0)}, 10)
	local seen = {}
	for _, k in ipairs(calls) do seen[k] = true end
	for _, k in ipairs({"tusk_windup", "swipe_reach", "giant_ready", "clown_ready", "sven_ready", "flop_ready"}) do
		assert(seen[k], "scan did not call H." .. k)
	end
	assert(not seen.track_flop, "negative: an idle seal was tracked as flopping")
end)


check("on_modifier_create turns the Jump Smash modifier into a landing with its die time", function()
	local jumps = {}
	local mods = {}
	local env = {H = {clown_jump = function(npc, idx, p, t, start, impact) jumps[#jumps + 1] = {idx, start, impact} end},
		shared = {}, hero_ref = "me", carriers = {}, eliteByMod = {}, active = {}, gt_now = function() return 10 end,
		safe_uname = function(u) return u.name end, is_ally_npc = no,
		Modifier = {GetName = function(m) return m.name end, GetDieTime = function(m) return m.die end},
		Entity = {GetIndex = function(u) return u.idx end, GetAbsOrigin = function(u) return vec(0, 0) end}}
	local create = fn("H.on_modifier_create", env)
	local clown = {name = "npc_dota_giga_melee_clown", idx = 4}
	create(clown, {name = "modifier_giga_clown_jump_smash", die = 11})
	assert(#jumps == 1 and jumps[1][1] == 4 and jumps[1][2] == 10 and jumps[1][3] == 11, "the Jump Smash modifier made no landing")
	create(clown, {name = "modifier_giga_clown_jump_smash_cooldown", die = 11})
	create(clown, {name = "modifier_giga_clown_jump_smash", die = 13})
	assert(#jumps == 1, "negative: a cooldown or far die time made a landing")
end)


check("an elite carrier death places the blast and shock rows and keeps an older carrier's row", function()
	local env = {H = {}, active = {}, carriers = {}, eliteByMod = {m_blast = "explosive", m_shock = "shock"}, shared = {}, hero_team = 2,
		landing_seq = 0, TIER_HEAVY = 2, TIER_LETHAL = 3, gt_now = function() return 10 end,
		Entity = {IsEntity = yes, GetTeamNum = function() return 3 end, GetAbsOrigin = function() return vec(5, 6) end},
		NPC = {GetModifiers = function(u) return u.mods end}, Modifier = {GetName = function(m) return m end}}
	env.H.death_key = fn("H.death_key", env)
	local death = fragment("local function elite_death(", "\nend\n", env, "\nend\nreturn elite_death")
	local a = {mods = {"m_blast", "m_shock"}}
	death(a, 3)
	local b, s = env.active["elite:blast:3"], env.active["elite:shock:3"]
	assert(b and b.t == 2 and b.dt == "none" and b.hp_pct == 40 and b.t_hit == 11.5 and b.layer == "think", "blast row has wrong values")
	assert(s and s.sh == "donut" and s.t0 == 11 and s.t_hit == 0 and s.band == 0 and s.dmax == 34 and math.abs(s.t_exp - (11 + 550 / 467 + 0.1)) < 1e-9, "shock row has wrong values")
	local other = {mods = {"m_blast"}}
	death(other, 3)
	assert(env.active["elite:blast:3"].owner == other and env.active["death:1"] == b, "negative: a second carrier on the same index replaced the first row")
end)


check("clown_volley needs two independent ranged shots crossing the hero within half a second", function()
	local list = {}
	local env = {H = {}, active_list = list, eval_one = function(h) return true, h.tti end}
	local volley = fn("H.clown_volley", env)
	list[1] = {ranged_shot = true, source_idx = 1, tti = 0.6}
	list[2] = {ranged_shot = true, source_idx = 2, tti = 0.9}
	assert(volley(0, 0, 10, 24) == true, "two clowns firing together were not a volley")
	list[2].source_idx = 1
	assert(volley(0, 0, 10, 24) == false, "negative: one clown counted twice")
	list[2].source_idx, list[2].tti = 2, 1.2
	assert(volley(0, 0, 10, 24) == false, "negative: shots 0.6 s apart counted as a volley")
end)

assert(#failed == 0, "\n" .. table.concat(failed, "\n"))
print("r420e producers OK")
