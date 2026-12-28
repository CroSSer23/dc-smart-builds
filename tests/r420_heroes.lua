local f = assert(io.open(assert(arg[1]), "rb"))
local src = f:read("a"):gsub("\r\n", "\n")
f:close()
local function span(first, last, from)
	local i = assert(src:find(first, from or 1, true), first)
	local j = assert(src:find(last, i + #first, true), last)
	return i, j
end
local function fragment(first, last, env, tail, head)
	local i, j = span(first, last)
	return assert(load((head or "") .. src:sub(i, j - 1) .. (tail or ""), "r420", "t", setmetatable(env, {__index = _G})))()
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
local function near(a, b) return math.abs(a - b) < 1 end

local POS = {}
local MODS = {}
local function unit(name, x, y, vx, vy, extra)
	POS[name] = {x = x, y = y, z = 0}
	local u = {npc = name, x = x, y = y, vx = vx or 0, vy = vy or 0, hp = 500, hull = 24, visible = true}
	for k, v in pairs(extra or {}) do u[k] = v end
	return u
end

local function inv_env(o)
	local casts = {}
	local lines = {}
	local env = {
		GameRules = {GetGameTime = function() return 10 end},
		origin = function(e) local p = POS[e] return p.x, p.y end,
		dist = d2, special = function(_, keys) return o.special and o.special[keys[1]] or 0 end,
		mark = function() end, inv_record_cast = function() end, invoker_mem = {cast_at = {}, cd_until = {}, fail_until = {}, meteor_at = -99, tornado_at = -99},
		inv_is_invis = no, inv_count_forged = function() return {} end, inv_orb_info = function() return nil, {Q = 1, W = 1, E = 1} end,
		inv_valid_ab = yes, inv_latency = function() return 0.05 end, inv_has_cataclysm = no, inv_has_quas_scepter = no,
		inv_clamp_pos = function(_, _, x, y) return {x = x, y = y, z = 0} end,
		inv_safe_cast_pos = function(_, ab, pos) casts[#casts + 1] = {ab, pos} return true end,
		attack_damage = function(e) return o.dmg and o.dmg[e] or 50 end,
		disabled = no, Vector = function(x, y, z) return {x = x, y = y, z = z or 0} end,
		__require = function() return {} end,
		Heroes = {InRadius = function() return o.allies or {} end},
		Enum = {ModifierState = {MODIFIER_STATE_DISARMED = 1, MODIFIER_STATE_INVULNERABLE = 2, MODIFIER_STATE_UNTARGETABLE = 3, MODIFIER_STATE_OUT_OF_GAME = 4},
			TeamType = {TEAM_FRIEND = 1}},
		Entity = {GetAbsOrigin = function(e) return POS[e] end, IsEntity = yes, IsAlive = yes, IsDormant = no,
			IsSameTeam = function(_, b) return b ~= "enemy_hero" end, GetTeamNum = function() return 2 end, GetHealth = function() return 500 end},
		Entities = {Contains = yes},
		NPC = {GetCastRangeBonus = zero, IsIllusion = no, IsStunned = no,
			HasState = function(e, s) return o.states and o.states[e] == s end,
			HasModifier = function(e, m) return MODS[e] and MODS[e][m] ~= nil end,
			GetModifier = function(e, m) return MODS[e] and MODS[e][m] end,
			GetAttacksPerSecond = function(e) return o.aps and o.aps[e] or 1 end,
			GetAttackRange = function(e) return o.range and o.range[e] or 150 end, GetAttackRangeBonus = zero, GetCurrentLevel = function() return 10 end},
		Modifier = {GetDieTime = function(m) return m.die end},
		Ability = {GetCastRange = function() return o.cast_range or 0 end, GetCastPoint = function() return 0.05 end,
			CastTarget = function(ab, tgt) casts[#casts + 1] = {ab, tgt} return true end,
			CastPosition = function(ab, pos) casts[#casts + 1] = {ab, pos} return true end,
			GetLevelSpecialValueFor = function() return 0 end},
		fight = {brawl = false, cast_route_ok = yes, reflecting = no, has_relic = no, volley_target = yes,
			heroes = function() return o.heroes or {} end,
			expected_health = function(_, hp) return hp end,
			nearest = function(_, _, us) return us[1] end,
			best_line = function(_, _, us, _, _, _, _, focus)
				lines[#lines + 1] = {n = #us, focus = focus}
				if #us == 0 then return nil, nil, 0, 0 end
				return us[1].x, us[1].y, 3, #us
			end,
			best_circle = function(_, _, us)
				lines[#lines + 1] = {n = #us, circle = true}
				if #us == 0 then return nil, nil, 0, 0 end
				return us[1].x, us[1].y, 3, #us
			end},
	}
	local a = src:find("local function inv_count_forged(hero)", 1, true)
	local b = select(2, src:find("\nend\n", a, true)) + 1
	local c = src:find("local function inv_can_prepare(", b, true)
	local fn = assert(load(src:sub(b, c - 1) .. "\nreturn inv_eval_cast", "inv", "t", setmetatable(env, {__index = _G})))()
	return fn, casts, lines
end

local function hero_at(x, y) POS.hero = {x = x, y = y, z = 0} end

check("Alacrity goes to the ally who can hit the focus", function()
	hero_at(0, 0)
	MODS = {}
	POS.ally = {x = 200, y = 0, z = 0}
	local focus = unit("boss", 300, 0)
	local fn, casts = inv_env({heroes = {"hero", "ally", "enemy_hero"}, allies = {"ally"}, dmg = {hero = 60, ally = 200}, aps = {hero = 0.8, ally = 1.6}, range = {ally = 600}})
	local ok = fn("hero", "invoker_alacrity", "alac", {units = {focus}, focus = focus, tag = "t"}, true)
	assert(ok and casts[1] and casts[1][2] == "ally", "Alacrity not given to the stronger ally: " .. tostring(casts[1] and casts[1][2]))
	fn, casts = inv_env({heroes = {"hero", "ally"}, allies = {"ally"}, dmg = {hero = 60, ally = 200}, aps = {ally = 1.6}, range = {ally = 600}, states = {ally = 1}})
	ok = fn("hero", "invoker_alacrity", "alac", {units = {focus}, focus = focus, tag = "t"}, true)
	assert(ok and casts[1][2] == "hero", "negative: a disarmed ally must not get Alacrity")
	MODS = {ally = {modifier_invoker_alacrity_dc = {die = 20}}}
	fn, casts = inv_env({heroes = {"hero", "ally"}, allies = {"ally"}, dmg = {hero = 60, ally = 200}, range = {ally = 600}})
	ok = fn("hero", "invoker_alacrity", "alac", {units = {focus}, focus = focus, tag = "t"}, true)
	assert(ok and casts[1][2] == "hero", "negative: an ally already under the _dc buff must be skipped")
	MODS = {}
	POS.ally = {x = 2000, y = 0, z = 0}
	fn, casts = inv_env({heroes = {"hero", "ally"}, allies = {}, dmg = {hero = 60, ally = 200}, range = {ally = 600}})
	ok = fn("hero", "invoker_alacrity", "alac", {units = {focus}, focus = focus, tag = "t"}, true)
	assert(ok and casts[1][2] == "hero", "negative: an out-of-range ally must not get Alacrity")
end)

check("Sun Strike skips a unit still lifted by Tornado at impact", function()
	hero_at(0, 0)
	local u = unit("e1", 500, 0)
	MODS = {e1 = {modifier_invoker_tornado = {die = 14}}}
	local fn, casts = inv_env({})
	local ok = fn("hero", "invoker_sun_strike", "ss", {units = {u}, big = true, tag = "t"}, true)
	assert(not ok and #casts == 0, "Sun Strike aimed at a lifted unit")
	MODS = {e1 = {modifier_invoker_tornado = {die = 10.5}}}
	fn, casts = inv_env({})
	ok = fn("hero", "invoker_sun_strike", "ss", {units = {u}, big = true, tag = "t"}, true)
	assert(ok and #casts == 1, "negative: a unit that lands before impact must still be struck")
end)

check("Chaos Meteor ignores lifted units and rolls in front of a stationary target", function()
	hero_at(0, 0)
	local a = unit("e1", 600, 0)
	local b = unit("e2", 650, 50)
	MODS = {e2 = {modifier_invoker_tornado_dc = {die = 13}}}
	local fn, casts, lines = inv_env({cast_range = 700})
	local ok = fn("hero", "invoker_chaos_meteor", "cm", {units = {a, b}, focus = b, big = true, tag = "t"}, true)
	assert(ok and lines[1].n == 1 and lines[1].focus == nil, "lifted unit kept in the meteor line or focus bias kept")
	assert(casts[1] and near(casts[1][2].x, 435) and near(casts[1][2].y, 0), "meteor not started short of a stationary target: " .. tostring(casts[1] and casts[1][2].x))
	MODS = {}
	fn, casts, lines = inv_env({cast_range = 700})
	ok = fn("hero", "invoker_chaos_meteor", "cm", {units = {a, b}, focus = b, big = true, tag = "t"}, true)
	assert(ok and lines[1].n == 2 and lines[1].focus == b and near(casts[1][2].x, 600), "negative: pack aim changed without lifts")
	local m = unit("e3", 600, 0, 300, 0)
	fn, casts = inv_env({cast_range = 700})
	ok = fn("hero", "invoker_chaos_meteor", "cm", {units = {m}, big = true, tag = "t"}, true)
	assert(ok and near(casts[1][2].x, 600), "negative: a moving single target keeps the line aim")
end)

check("Deafening Blast drops units lifted when the wave arrives", function()
	hero_at(0, 0)
	local close = unit("e1", 300, 0)
	local far = unit("e2", 900, 0)
	MODS = {e1 = {modifier_invoker_tornado = {die = 10.5}}, e2 = {modifier_invoker_tornado = {die = 10.5}}}
	local fn, casts, lines = inv_env({cast_range = 1000})
	local ok = fn("hero", "invoker_deafening_blast", "db", {units = {close, far}, focus = close, big = true, tag = "t"}, true)
	assert(ok and lines[1].n == 1 and lines[1].focus == nil, "lifted unit kept in the blast line: n=" .. tostring(lines[1] and lines[1].n))
	assert(casts[1] and casts[1][2].x == 900, "blast not aimed at the grounded unit")
	MODS = {}
	fn, casts, lines = inv_env({cast_range = 1000})
	ok = fn("hero", "invoker_deafening_blast", "db", {units = {close, far}, focus = close, big = true, tag = "t"}, true)
	assert(ok and lines[1].n == 2 and lines[1].focus == close, "negative: blast changed without lifts")
end)

local function hb_env(o)
	local cast = {}
	local hb = {}
	local env = {hb = hb, origin = function() return 0, 0 end, dist = d2, has = function(flags, bit) return flags % (bit * 2) >= bit end,
		B_NO_TARGET = 4, B_PASSIVE = 2, rd = {shared = {}}, special = zero,
		GameRules = {GetGameTime = function() return 10 end}, Entity = {GetHealth = function() return 100 end, GetMaxHealth = function() return 100 end},
		NPC = {GetMana = function() return 200 end, HasModifier = no},
		fight = {has_relic = function(_, r) return o.relic == r end, elite = no,
			can_strike = function(_, u) return o.strike and o.strike[u.npc] end,
			volley_target = yes}}
	fragment("function hb.contact(ctx, radius, delay)", "function fight.contact_targets(", env)
	hb.find_ab = function(_, names) return o.abs[names[1]] or o.abs[names[2]] end
	hb.has_mod = function(_, m) return o.mods and o.mods[m] end
	hb.ready_ok = yes
	hb.ab_beh = function(ab) return o.beh and o.beh[ab] or 4 end
	hb.cast_nt = function(ab) cast[#cast + 1] = ab return true end
	hb.enemies_in = function(units, x, y, r) local n = 0 for _, u in ipairs(units) do if d2(x, y, u.x, u.y) <= r then n = n + 1 end end return n end
	hb.ursa_shock = function() return false end
	return env, cast
end

local function ursa(o, ctx)
	local env, cast = hb_env(o)
	fragment("function hb.ursa(hero, ctx, allow_fn)", "function hb.ursa_shock(", env)
	ctx.hero = "hero"
	env.hb.ursa("hero", ctx)
	return cast[1]
end

local function ring(n, r)
	local us = {}
	for i = 1, n do us[i] = unit("m" .. i, r * math.cos(i), r * math.sin(i)) end
	return us
end

check("Ursa enrages when surrounded and respects the _dc buff", function()
	local abs = {ursa_enrage_dc = "enr"}
	assert(ursa({abs = abs}, {hp = 0.7, units = ring(3, 300)}) == "enr", "no Enrage with three melee on a 70% Ursa")
	assert(ursa({abs = abs}, {hp = 0.7, units = ring(3, 300), dodge_only = true}) == nil, "negative: pressured Enrage in dodge-only")
	assert(ursa({abs = abs}, {hp = 0.8, units = ring(3, 300)}) == nil, "negative: pressured Enrage above 72%")
	assert(ursa({abs = abs}, {hp = 0.4, units = ring(1, 300)}) == "enr", "control: low hp Enrage lost")
	assert(ursa({abs = abs, mods = {modifier_ursa_enrage_dc = true}}, {hp = 0.4, units = ring(1, 300)}) == nil, "Enrage recast under modifier_ursa_enrage_dc")
end)

check("Ursa Bear Scout Fury Swipes only when active", function()
	local u = ring(2, 500)
	assert(ursa({abs = {ursa_fury_swipes_dc = "fs"}, relic = "bear_scouts_sash", beh = {fs = 4}}, {hp = 1, units = u}) == "fs", "control: active swipes lost")
	assert(ursa({abs = {ursa_fury_swipes_dc = "fs"}, relic = "bear_scouts_sash", beh = {fs = 2}}, {hp = 1, units = u}) == nil, "cast a passive Fury Swipes")
	assert(ursa({abs = {ursa_fury_swipes_dc = "fs"}, relic = "bear_scouts_sash", beh = {fs = 6}}, {hp = 1, units = u}) == nil, "cast a no-target passive Fury Swipes")
end)

check("Ursa Overpower winds up on approach", function()
	local abs = {ursa_overpower = "op"}
	assert(ursa({abs = abs}, {hp = 1, units = {unit("a", 700, 0, -320, 0)}}) == "op", "no Overpower for a target closing in")
	assert(ursa({abs = abs}, {hp = 1, units = {unit("a", 700, 0, 320, 0)}}) == nil, "negative: Overpower on a retreating target")
	assert(ursa({abs = abs, strike = {a = true}}, {hp = 1, units = {unit("a", 700, 0)}}) == "op", "no Overpower for a strikeable target")
	assert(ursa({abs = abs}, {hp = 1, units = {unit("a", 300, 0)}}) == "op", "control: contact Overpower lost")
	assert(ursa({abs = abs, mods = {modifier_ursa_overpower_dc = true}}, {hp = 1, units = {unit("a", 300, 0)}}) == nil, "Overpower recast under the _dc buff")
end)

local function muerta(o, ctx)
	local env, cast = hb_env(o)
	env.Entities = {Contains = yes}
	env.Entity = {IsAlive = yes}
	env.NPC.IsAttacking = no
	env.fighting_range = function() return 700 end
	env.precious_ok = yes
	env.fight.boss_target = yes
	env.hb.rlc = no
	ctx.hero = "hero"
	local fn = fragment("\tlocal ult = hb.find_ab(hero, {\"muerta_pierce_the_veil_dc\"", "\tlocal call = hb.find_ab(hero, {\"muerta_the_calling\"}", env,
		"return false\nend", "return function(hero, ctx, allow_fn, units, hx, hy)\n")
	fn("hero", ctx, nil, ctx.units, 0, 0)
	return cast[1]
end

check("Muerta keeps Pierce the Veil out of dodge-only and active veil", function()
	local abs = {muerta_pierce_the_veil_dc = "veil"}
	local s = {b = true}
	local u = {unit("b", 400, 0)}
	assert(muerta({abs = abs, strike = s}, {hp = 1, boss_fight = true, units = u}) == "veil", "control: boss Pierce the Veil lost")
	assert(muerta({abs = abs, strike = s}, {hp = 1, boss_fight = true, units = u, dodge_only = true}) == nil, "Pierce the Veil cast in dodge-only")
	assert(muerta({abs = abs, strike = s, mods = {modifier_muerta_pierce_the_veil_buff = true}}, {hp = 1, boss_fight = true, units = u}) == nil, "Pierce the Veil recast while veiled")
	assert(muerta({abs = abs, strike = s, mods = {modifier_muerta_pierce_the_veil = true}}, {hp = 1, boss_fight = true, units = u}) == "veil", "the permanent passive modifier blocks Pierce the Veil")
end)

check("combo key blocks during an Umbrella minigame and exposes its menu", function()
	local shared = {}
	local env = {shared = shared, Input = {IsKeyDown = yes},
		ui = {key = {Buttons = function() return 32, 0 end, IsDown = yes}}}
	local down = fragment("function shared.combo_down()", "ui.beats = ", env, "return shared.combo_down", "local combo_blocked = false\n")
	assert(down() == true, "control: combo key not held")
	shared.native_minigame = yes
	assert(down() == false, "combo key active during an Umbrella minigame")
	shared.native_minigame = no
	local d2f = fragment("function shared.combo_down()", "ui.beats = ", env, "return shared.combo_down", "local combo_blocked = false\n")
	assert(d2f() == true, "negative: idle minigame hook blocked the combo")
	local menu = setmetatable({}, {__index = function() return function() return {ForceLocalization = function() end, ToolTip = function() end} end end})
	local PAGES = {fight = {}, group = function() return menu end}
	local ui = fragment("local menu = PAGES.group(PAGES.fight, \"Combo\")", "ui.enable = menu:Find(\"Enable\")", {PAGES = PAGES, S = {}}, "return ui")
	assert(type(ui) == "table" and PAGES.combo_ui == ui, "combo menu not exposed on PAGES.combo_ui")
end)

if #failed > 0 then error(#failed .. " failed:\n" .. table.concat(failed, "\n")) end
