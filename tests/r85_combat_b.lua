local f = assert(io.open(assert(arg[1]), "rb"))
local src = f:read("a"):gsub("\r\n", "\n")
f:close()
local function span(first, last)
	local i = assert(src:find(first, 1, true), first)
	local j = assert(src:find(last, i + #first, true), last)
	return i, j
end
local function cut(first, last)
	local i, j = span(first, last)
	return src:sub(i, j - 1)
end
local function fragment(first, last, env, tail, head)
	return assert(load((head or "") .. cut(first, last) .. (tail or ""), "r85b", "t", env))()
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
local function toggle(v) return {Get = function() return v end} end
local function vec(x, y, z) return {x = x, y = y, z = z or 0} end
local function env_of(t) return setmetatable(t, {__index = _G}) end

local function game_api(o)
	local mods = o.mods or {}
	return {
		Engine = {IsInGame = yes, GetLevelNameShort = function() return "camp" end},
		Entities = {Contains = function(e) return e ~= nil end},
		Entity = {
			GetIndex = function(e) return o.index and o.index[e] or 1 end,
			GetHealth = function(e) return (o.hp or {})[e] or 1000 end,
			GetMaxHealth = function(e) return (o.max or {})[e] or 1000 end,
			IsAlive = yes, IsEntity = yes, IsDormant = no,
			GetTeamNum = function() return 2 end,
			GetAbsOrigin = function() return vec(0, 0) end,
		},
		NPC = {
			GetUnitName = function(e) return (o.names or {})[e] or "npc_dota_creature" end,
			IsRanged = yes, IsAttacking = no, HasState = no,
			HasModifier = function(e, name)
				for _, m in ipairs(mods[e] or {}) do if m == name then return true end end
				return false
			end,
			GetModifiers = function(e) return mods[e] or {} end,
			GetMinDamage = function() return o.min_dmg or 50 end, GetBonusDamage = zero,
			GetTrueDamage = function() return 20 end, GetTrueMaximumDamage = function() return 20 end,
			GetAttacksPerSecond = function() return 0.6 end, GetAttackAnimPoint = function() return 0.4 end,
			GetAttackRange = function() return 100 end, GetAttackRangeBonus = zero,
			GetMoveSpeed = function() return 300 end, GetHullRadius = function() return 24 end,
			GetArmorDamageMultiplier = function() return 1 end,
			GetTimeToFace = function(_, e) return (o.face or {})[e] or 0.05 end,
		},
		Modifier = {GetName = function(m) return m end},
		Heroes = {InRadius = function() return {} end},
		Enum = {TeamType = {TEAM_FRIEND = 1}, ModifierState = {MODIFIER_STATE_INVULNERABLE = 1, MODIFIER_STATE_ATTACK_IMMUNE = 2, MODIFIER_STATE_OUT_OF_GAME = 3}},
		Vector = vec,
	}
end

local function load_pilot(env)
	fragment("\nPILOT = {\n", "function spot.guard_eggs(units, pos, hp)", env)
	fragment("function PILOT.pressure(tm, u, d, t)", "function PILOT.rescue_time(", env)
	return env.PILOT
end

local function elite_env(o)
	local env = env_of(game_api(o))
	env.now = function() return 50 end
	env.run, env.fight, env.spot, env.ext, env.ui = {}, {brawl = false, dist = d2}, {}, {}, {ported_extra = toggle(true)}
	env.hp_frac = function() return 1 end
	env.clear_line = yes
	load_pilot(env)
	env.face_time = fragment("local function face_time(hero, target)", "\nlocal PILOT\n", env, "\nreturn face_time")
	fragment("function ext.elite_finish(hero, units, pos, range)", "function spot.can_interrupt_drain(", env)
	return env
end

check("U10 elite finish accepts u.elite with the base modifier_dark_carnival_elite", function()
	local base = {npc = "base", x = 100, y = 0, hp = 60, elite = true, max_hp = 1000}
	local env = elite_env({mods = {base = {"modifier_dark_carnival_elite"}}, hp = {base = 60}, index = {base = 7}})
	assert(env.ext.elite_finish("hero", {base}, vec(0, 0), 200) == base, "low elite with the base modifier is not finished")
	assert(env.PILOT.unit_stat("base", 50).elite == true, "unit_stat misses the base elite modifier")
	local flagged = {npc = "flag", x = 100, y = 0, hp = 60, elite = true}
	local env2 = elite_env({hp = {flag = 60}})
	assert(env2.ext.elite_finish("hero", {flagged}, vec(0, 0), 200) == flagged, "u.elite flag ignored")
	local nil_flag = {npc = "raw", x = 100, y = 0, hp = 60}
	local env3 = elite_env({mods = {raw = {"modifier_dark_carnival_elite"}}, hp = {raw = 60}})
	assert(env3.ext.elite_finish("hero", {nil_flag}, vec(0, 0), 200) == nil_flag, "unit without the flag but with the base modifier ignored")
end)

check("U10 elite finish rejects u.elite == false and plain or healthy mobs", function()
	local off = {npc = "off", x = 100, y = 0, hp = 60, elite = false}
	local env = elite_env({mods = {off = {"modifier_dark_carnival_elite_explosive"}}, hp = {off = 60}})
	assert(env.ext.elite_finish("hero", {off}, vec(0, 0), 200) == nil, "negative: u.elite == false must not be finished (u.elite~=false)")
	local plain = {npc = "plain", x = 100, y = 0, hp = 60}
	local env2 = elite_env({hp = {plain = 60}})
	assert(env2.ext.elite_finish("hero", {plain}, vec(0, 0), 200) == nil, "control: non elite finished")
	assert(env2.PILOT.unit_stat("plain", 50).elite == false, "control: plain unit marked elite")
	local healthy = {npc = "fat", x = 100, y = 0, hp = 900, elite = true}
	local env3 = elite_env({hp = {fat = 900}})
	assert(env3.ext.elite_finish("hero", {healthy}, vec(0, 0), 200) == nil, "control: healthy elite finished")
end)

check("U10 elite finish adds face_time to the cost", function()
	local behind = {npc = "behind", x = 100, y = 0, hp = 100, elite = true}
	local ahead = {npc = "ahead", x = -100, y = 0, hp = 140, elite = true}
	local o = {mods = {behind = {"modifier_dark_carnival_elite_shock"}, ahead = {"modifier_dark_carnival_elite_shock"}},
		hp = {behind = 100, ahead = 140}, index = {behind = 1, ahead = 2}, min_dmg = 100, face = {behind = 1.5, ahead = 0.05}}
	local env = elite_env(o)
	assert(env.ext.elite_finish("hero", {behind, ahead}, vec(0, 0), 200) == ahead, "turn time ignored: picked the elite behind the hero")
	o.face = {behind = 0.05, ahead = 0.05}
	local env2 = elite_env(o)
	assert(env2.ext.elite_finish("hero", {behind, ahead}, vec(0, 0), 200) == behind, "control: equal turn keeps the lower hp elite")
end)

local function spear_env(o)
	local env = env_of(game_api(o))
	local t = 20
	env.now = function() return t end
	env.run = {}
	env.hb = {}
	env.ui = {chicken = toggle(false), ported_extra = toggle(true)}
	env.fight = {brawl = false, dist = d2, has_relic = function(_, name) return name == "juxtapose" and o.relic ~= false end,
		sniper_flak_target = function() end, enemies = function() return {} end}
	env.TEAM = {priority_target = function() return o.prio end, covered = no, target_score = zero}
	env.wants = no
	env.spot = {is_boss_unit = no, is_bad_target = no}
	env.clear_line = yes
	env.hp_frac = function() return 1 end
	env.attack_interval = function() return 1.0 end
	env.ext = {}
	load_pilot(env)
	fragment("\tfunction fight.spear_order(", "\tlocal function spear_victim(", env)
	fragment("function ext.swing_note(hero, npc, t)", "function ext.tide_swing(", env)
	local pick = fragment("local function target_in_range(hero, units, hx, hy, range, z, no_box, shot_time)", "\n\nfunction spot.largo_position(", env, "\nreturn target_in_range")
	return env, pick, function(v) t = v end
end

local function mobs(a_hp, b_hp)
	local a = {npc = "a", name = "npc_dota_creature_a", x = 300, y = 0, hp = a_hp, hull = 24}
	local b = {npc = "b", name = "npc_dota_creature_b", x = 0, y = 300, hp = b_hp, hull = 24}
	return a, b
end

check("U9 Azwraith hero keeps the remembered spear_focus (+1.25)", function()
	local a, b = mobs(400, 300)
	local o = {index = {hero = 1, a = 2, b = 3}, hp = {a = 400, b = 300}}
	local env, pick, set_t = spear_env(o)
	set_t(20)
	assert(pick("hero", {a, b}, 0, 0, 600) == b, "baseline: cheaper mob should win without a spear")
	env.ext.swing_note("hero", "a", 20)
	set_t(20.4)
	assert(env.fight.spear_focus("hero", 20.4) == "a", "swing did not arm the spear")
	assert(pick("hero", {a, b}, 0, 0, 600) == a, "hero ignores its spear_focus and switches targets")
	set_t(21.4)
	assert(pick("hero", {a, b}, 0, 0, 600) == b, "control: expired spear still pins the target")
	local s1, s2 = mobs(90, 60)
	local o1 = {index = {hero = 1, a = 2, b = 3}, hp = {a = 90, b = 60}}
	local env1, pick1, set1 = spear_env(o1)
	env1.ext.swing_note("hero", "a", 20)
	set1(20.3)
	assert(pick1("hero", {s1, s2}, 0, 0, 600) == s2, "negative: spear bonus on a mob below two hits")
	local a2, b2 = mobs(400, 300)
	local o2 = {index = {hero = 1, a = 2, b = 3}, hp = {a = 400, b = 300}, relic = false}
	local env2, pick2, set2 = spear_env(o2)
	env2.ext.swing_note("hero", "a", 20)
	set2(20.3)
	assert(pick2("hero", {a2, b2}, 0, 0, 600) == b2, "negative: spear without Juxtapose")
	local o3 = {index = {hero = 1, a = 2, b = 3}, hp = {a = 400, b = 300}, prio = b2}
	local env3, pick3, set3 = spear_env(o3)
	env3.ext.swing_note("hero", "a", 20)
	set3(20.3)
	assert(pick3("hero", {a2, b2}, 0, 0, 600) == b2, "negative: spear beats a different team priority target")
end)

check("V U9 spear focus never lifts a mob over a higher priority tier boss/hero bonuses", function()
	local a = {npc = "a", name = "npc_dota_creature_a", x = 300, y = 0, hp = 400, hull = 24}
	local big = {npc = "big", name = "npc_dota_creature_big", x = 0, y = 300, hp = 3000, hull = 24, big = true}
	local o = {index = {hero = 1, a = 2, big = 3}, hp = {a = 400, big = 3000}}
	local env, pick, set_t = spear_env(o)
	env.wants = function(w) return w == "DefeatBoss" end
	set_t(20)
	assert(pick("hero", {a, big}, 0, 0, 600) == big, "baseline: DefeatBoss big unit should outrank a creep")
	env.ext.swing_note("hero", "a", 20)
	set_t(20.3)
	assert(env.fight.spear_focus("hero", 20.3) == "a", "spear not armed")
	assert(pick("hero", {a, big}, 0, 0, 600) == big, "spear creep outranked the DefeatBoss big unit")
	local env2, pick2, set2 = spear_env(o)
	env2.wants = function(w) return w == "DefeatBoss" end
	env2.ext.swing_note("hero", "big", 20)
	set2(20.3)
	assert(pick2("hero", {a, big}, 0, 0, 600) == big, "control: spear on the big unit lost it")
end)

local function finish_gate(o)
	local elite = {npc = "elite"}
	local env = env_of({run = {guard_zone = o.guard, minigame = o.minigame}, fight = {brawl = false},
		wants = function(w) return w == "DefeatBoss" and o.boss == true end,
		spot = {active = false, drain_target = function() end},
		shared = {dc_spotlight_active = o.spot, dc_dodger_pending = o.dodge},
		ui = {ported_extra = toggle(true)}, ext = {elite_finish = function() return elite end}})
	local fn = fragment("	local finish = not (", "	local shot_time = ", env, "\nreturn finish end",
		"return function(hero, units, pos, range, t, goal, pull, exit_rush, door_left)\n")
	return fn("hero", {}, vec(0, 0), 150, 10, o.goal, o.pull, false, o.door) == elite
end

check("V U10 elite finish uses the wave gate", function()
	assert(finish_gate({}), "control: open field skips the elite finish")
	assert(finish_gate({goal = vec(1, 1), pull = 1.0}), "weak goal pull blocks the elite finish")
	assert(not finish_gate({goal = vec(1, 1), pull = 1.4}), "strong goal pull still finishes")
	for _, k in ipairs({"door", "guard", "minigame", "spot", "dodge", "boss"}) do
		assert(not finish_gate({[k] = k == "door" and 2 or true}), "elite finish allowed with " .. k)
	end
end)

local function snap_env(o)
	local casts, ctxs = {}, {}
	local t = 100
	local BLAST = {name = "snapfire_scatterblast", cp = o.cp or 0.30}
	local env = env_of({})
	env.now = function() return t end
	env.GameRules = {GetGameTime = function() return t end}
	env.Entities = {Contains = yes}
	env.Entity = {IsAlive = yes, GetHealth = function() return 500 end, GetAbsOrigin = function() return vec(0, 0) end}
	env.NPC = {GetUnitName = function() return "npc_dota_hero_snapfire" end, HasState = no, HasModifier = no, IsAttacking = no, IsRunning = no}
	env.Ability = {GetCastPoint = function(ab) return ab.cp end, GetName = function(ab) return ab.name end}
	env.Enum = {ModifierState = {MODIFIER_STATE_TETHERED = 7}}
	env.SILENCED, env.TAG = 99, "dc_selfplay"
	env.HERO_PLAN = {}
	env.hero_key = function() return "snapfire" end
	env.STATS = {read_difficulty = zero}
	env.ui = {items = toggle(false)}
	env.wants = no
	env.phase_left, env.backstage_open = function() end, no
	env.log = function() end
	env.spell_user_enabled = yes
	env.special = zero
	env.ready = function() return o.q_ready ~= false end
	env.origin = function() return 0, 0 end
	env.attack_interval = function() return o.spa or 1.0 end
	env.run = {snap_physical = true, anim = {t = t - (o.spa or 1.0) + o.left, point = 0.2}}
	env.shared = {}
	env.spot = {active = false, point_hazard = zero, landing_safe = yes, boss_context = function() end}
	env.PILOT = {combat_spell_ok = yes, brain_item_ok = yes}
	env.ext = {enabled = yes, pt_on_cast = function() end, boss_attack_safe = no}
	env.hb = {DISPATCH = {}, has_mod = no, rlc = no,
		find_ab = function(_, names) if names[1] == "snapfire_scatterblast" then return BLAST end end,
		ab_range = function() return 800 end,
		blast_cone = function() return 300, 0, 2 end,
		cast_pos = function(ab, x, y, ctx) casts[#casts + 1] = {ab = ab, ctx = ctx} return true, ab.cp, false end}
	env.fight = {nothl_recent = no, nothl_on = no, origin = function() return 0, 0 end, engage_radius = {}, dist = d2,
		nearest = function(_, _, list) return list[1] end, micro_summons = function() end, kk_ship_pending = no,
		combo_order = function() return {} end, ensure_autocasts = function() end, i3_ctx = function() end,
		sf_ok = yes, hold_damage = no, cast_delay = function() return 0.2 end,
		context = function(_, valid, focus) local c = {units = valid, focus = focus, hp = o.hp} ctxs[#ctxs + 1] = c return c end}
	fragment("function hb.ready_ok(hero, ab, ctx)", "function hb.ab_beh(ab)", env)
	fragment("function fight.hero_brain_step(hero, ctx, allow_fn)", "\ndo\n", env)
	fragment("function hb.kisses(hero, ctx, units, allow_fn)", "function hb.tech_afford(", env)
	env.hb.DISPATCH.snapfire = env.hb.snapfire
	fragment("function fight.pick_focus(hero, units, hx, hy, intended)", "function ext.swing_order(", env)
	local target = {npc = "mob", x = 300, y = 0, hp = 500, hull = 24}
	env.hero, env.t, env.hp, env.target, env.units = "hero", t, o.hp, target, {target}
	env.exit_rush, env.kiting_now, env.close_melee, env.trapped = false, false, 0, false
	env.hx, env.hy, env.pos, env.ranged = 0, 0, vec(0, 0), true
	local attack_cast = fragment("\tlocal cast_max_cp = exit_rush and 0.22", "\n\tif run._is_largo and fight.largo_active(hero) then", env, "\nreturn attack_cast")
	local spa = o.spa or 1.0
	local ready = t >= env.run.anim.t + spa - 0.05
	return attack_cast(nil, nil, nil, ready), casts, ctxs, ready
end

check("U8 Snapfire keeps Scatterblast for the next shot (max_cp = left - 0.15)", function()
	assert(src:find("\tif (not shield and attack_cast(nil, tide, volley, ready)) or pending_attack then return true end", 1, true), "movement call site moved")
	local fired, casts, ctxs, ready = snap_env({hp = 0.80, left = 0.20})
	assert(not ready, "setup: shot is 0.20 s away")
	assert(#casts == 0 and not fired, "Scatterblast cast 0.20 s before the next shot")
	assert(ctxs[1] and math.abs((ctxs[1].max_cast_point or 9) - 0.05) < 1e-9 and ctxs[1].snap_shot == true, "max_cp not clamped to the shot window")
	local _, casts2, ctxs2 = snap_env({hp = 0.80, left = 0.40})
	assert(#casts2 == 0 and math.abs((ctxs2[1].max_cast_point or 9) - 0.25) < 1e-9 and not ctxs2[1].snap_shot,
		"0.30 s Scatterblast fits 0.40 s before the shot")
end)

check("U8 clamp only applies to the Snapfire physical window", function()
	local _, casts = snap_env({hp = 0.80, left = 0.60})
	assert(#casts == 1 and math.abs((casts[1].ctx.max_cast_point or 9) - 0.45) < 1e-9, "control: Scatterblast blocked with a 0.45 s window")
	local _, casts2, ctxs2 = snap_env({hp = 0.50, left = 0.20})
	assert(#casts2 == 1 and ctxs2[1].max_cast_point == nil, "negative: clamp applied below the 58% snap gate")
	local _, casts3, ctxs3, ready3 = snap_env({hp = 0.80, left = 0.04})
	assert(ready3 and #casts3 == 0 and ctxs3[1].snap_shot == true and ctxs3[1].max_cast_point == nil, "control: ready shot keeps snap_shot without a clamp")
end)

if #failed > 0 then error("r85 combat_b failed:\n" .. table.concat(failed, "\n")) end
print("r85 combat_b: snap shot window, spear focus, elite finish OK")
