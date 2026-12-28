local f = assert(io.open(assert(arg[1]), "rb"))
local src = f:read("a"):gsub("\r\n", "\n")
f:close()
local function text(a, b)
	local i = assert(src:find(a, 1, true), a)
	local j = assert(src:find(b, i + #a, true), b)
	return src:sub(i, j - 1)
end
local yes, no = function() return true end, function() return false end
local NT, UNIT, POINT, TOGGLE = 4, 8, 16, 512
local S, hb, fight, env

local function world()
	S = {t = 50, x = 0, y = 0, mana = 1000, max = 1000, relic = {}, ab = {}, cast = nil, targets = {}, rows = {}, logs = 0, state = {}, face = {1, 0}, ctx = {}}
	hb, fight = {DISPATCH = {}}, {}
	local function send(kind) return function(a, p, q, c)
		S.cast = {kind = kind, name = a.name, a = p, b = q}
		if a.fail then S.cast = nil return false end
		return true, 0.1, false
	end end
	hb.find_ab = function(_, names) for _, n in ipairs(names) do if S.ab[n] then return S.ab[n] end end end
	hb.ready_ok = function(_, a) return a ~= nil and a.off ~= true and S.mana >= (a.cost or 0), 0.1 end
	hb.ab_beh = function(a) return a.beh or 0 end
	hb.ab_range = function(_, a, d) return a.range or d end
	hb.radius = function(a, d) return a.radius or d end
	hb.cast_nt, hb.cast_tgt, hb.cast_pos = send("nt"), send("unit"), send("pos")
	hb.has_mod, hb.unsafe = function(_, m) return S.relic[m:match("relic_(.+)$") or m] == true end, no
	hb.protected, hb.lethal = no, no
	hb.reject = function(a) S.rejected[a.name] = true return false end
	hb.support_rows = function() return S.rows end
	hb.hero_forward = function() if S.face then return S.face[1], S.face[2] end end
	fight.i3_ctx = function(c) return c end
	fight.has_relic = function(_, k) return S.relic[k] == true end
	hb.rlc = fight.has_relic
	fight.volley_target = function(u) return u.visible ~= false end
	fight.expected_health = function(_, hp) return hp end
	fight.elite = function(u) return u.big == true end
	fight.captain = fight.elite
	fight.heroes = function() return S.heroes or {} end
	fight.order_mana = function() return S.mana end
	fight.cast_delay = function() return 0.1 end
	fight.safe_dash, fight.can_heal, fight.boss_available, fight.boss_target = yes, yes, yes, yes
	fight.is_double, fight.live_target = no, yes
	fight.can_strike = function(_, u) return u.x * u.x + u.y * u.y <= 200 * 200 end
	fight.nearest = function(_, _, units) local best for _, u in ipairs(units) do if not best or u.x ^ 2 + u.y ^ 2 < best.x ^ 2 + best.y ^ 2 then best = u end end return best end
	env = setmetatable({hb = hb, fight = fight, mark = no, precious_ok = yes, B_NO_TARGET = NT, B_UNIT = UNIT, B_POINT = POINT, B_TOGGLE = TOGGLE, B_PASSIVE = 2, OUT_OF_GAME = 1,
		log = function() S.logs = S.logs + 1 end, dist = function(a, b, c, d) return math.sqrt((a - c) ^ 2 + (b - d) ^ 2) end, attack_damage = function() return 100 end,
		origin = function(u) if type(u) == "table" then return u.x, u.y end return S.x, S.y end, has = function(v, bit) return v % (bit * 2) >= bit end,
		special = function(a, keys) for _, k in ipairs(keys) do if a[k] then return a[k] end end return 0 end, ready = function(_, a) return a.off ~= true and S.mana >= (a.cost or 0) end,
		Vector = function(x, y, z) return {x = x, y = y, z = z} end, GameRules = {GetGameTime = function() return S.t end}, Enum = {ModifierState = {MODIFIER_STATE_DISARMED = "disarmed"}},
		Entities = {Contains = yes},
		Entity = {GetHealth = function(u) return type(u) == "table" and u.hp or 500 end, GetMaxHealth = function() return 1000 end, GetIndex = function(u) return u end, GetTeamNum = function() return 2 end,
			GetAbsOrigin = function() return {x = 0, y = 0, z = 0} end, IsAlive = yes, IsDormant = no},
		NPC = {HasState = function(u, s) return S.state[s] == true and u == "me" end, HasModifier = no, GetAttackTarget = function(u) return S.targets[u] end, IsBoss = function(u) return S.boss == u end, IsIllusion = no,
			IsStunned = no, GetMana = function() return S.mana end, GetMaxMana = function() return S.max end, GetCastRangeBonus = function() return 0 end, GetAttackRange = function() return 150 end},
		Ability = {GetName = function(a) return a.name end, GetManaCost = function(a) return a.cost or 0 end, GetLevel = function() return 3 end, GetCastPoint = function() return 0.1 end, GetToggleState = function(a) return a.on == true end}}, {__index = _G})
	local function put(a, b, tail) return assert(load(text(a, b) .. (tail or ""), a, "t", env))() end
	put("local function circle_score(", "function fight.best_line(")
	put("function fight.best_line(", "function fight.nearest(")
	put("function hb.enemies_in(", "function hb.best_ally(")
	put("function hb.future_hits(", "function hb.intercept(")
	put("function hb.facing_hits(", "function hb.cast_pos(")
	put("function fight.contact_targets(", "function hb.active_zones(")
	put("function hb.ally_threat(", "function hb.urgent_lethal(")
	return put
end
local function ability(name, more)
	local a = {name = name}
	for k, v in pairs(more or {}) do a[k] = v end
	S.ab[name] = a
	return a
end
local serial = 0
local function unit(x, y, more)
	serial = serial + 1
	local u = {npc = "u" .. serial, x = x, y = y, vx = 0, vy = 0, hull = 0, weight = 1, hp = 500, reach = 150}
	for k, v in pairs(more or {}) do u[k] = v end
	return u
end
local function context(units, more)
	local c = {hero = "me", units = units, hp = 0.9, mana = 0.9}
	for k, v in pairs(more or {}) do c[k] = v end
	return c
end
local function ring(x, y, r, n)
	local out = {}
	for i = 1, n do out[i] = unit(x + r * math.cos(i * 2 * math.pi / n), y + r * math.sin(i * 2 * math.pi / n)) end
	return out
end
local function add(a, b) for _, u in ipairs(b) do a[#a + 1] = u end return a end

do
	local put = world()
	env.boss_unit, env.leap_ok = no, yes
	put("function hb.axe_landing(", "function fight.axe_escape(")
	local landing = put("local function cull_landing(", "\tfunction hb.axe(hero", "\nreturn cull_landing")
	local execute = put("local function cull_execute(", "function fight.finish_axe(", "\nreturn cull_execute")
	local function jump(hp, stay, more)
		local prey = {unit(400, 0), unit(410, 0), unit(400, 10)}
		local units = add(add({}, prey), stay)
		return landing("me", context(units, {hp = hp}), 500, 250, more or prey, 1050)
	end
	assert(jump(0.45, {}), "a clean landing is taken at low health")
	assert(jump(0.65, ring(400, 0, 260, 4)) and not jump(0.55, ring(400, 0, 260, 4)), "the number left around the landing depends on health")
	assert(jump(0.9, ring(400, 0, 260, 6)) and not jump(0.9, ring(400, 0, 260, 7)), "a large crowd is refused at full health")
	assert(not jump(0.65, {unit(420, 0, {big = true}), unit(430, 0, {big = true})}), "elites count more")
	local here = add({unit(60, 0), unit(70, 0), unit(60, 20)}, {unit(0, 100, {big = true}), unit(0, -100, {big = true})})
	assert(landing("me", context(here, {hp = 0.45}), 500, 250, {here[1], here[2], here[3]}, 1050), "a hop that is not worse than standing still")
	local dying = unit(400, 0, {name = "npc_captain", big = true, hp = 100, npc = {hp = 100}})
	S.ab.cull = {captain_execute_pct = 15, damage = 200}
	local _, _, why = execute("me", context(add({dying}, ring(400, 0, 260, 9)), {hp = 0.45}), S.ab.cull, 500, 250, 50)
	assert(why == "execute", "an execute ignores the crowd")
end

do
	local put = world()
	put("function hb.mars_bulwark(", "function fight.solar_guardian(")
	local bul = ability("mars_bulwark_dc", {beh = TOGGLE})
	env.Ability.Toggle = function(a) a.on = not a.on end
	S.relic.legion_standard = true
	local function shield(units, more)
		S.t = S.t + 5
		return hb.mars_bulwark("me", context(units, more)) and bul.on
	end
	local one, three = {unit(300, 0)}, {unit(300, 0), unit(300, 50), unit(300, -50)}
	assert(shield(one) == true, "one enemy is enough while the cost is unknown")
	assert(not shield(one) and hb.bul_costs == false and bul.on, "a free shield stays up")
	S.state.disarmed = true
	assert(shield(one) == false and not bul.on, "it is lowered when it stops attacks for one enemy")
	S.state.disarmed = false
	assert(not shield(one) and not bul.on, "one enemy is not worth it any more")
	S.t, hb.bul_t, bul.on = S.t + 1, S.t + 1, true
	hb.mars_bulwark("me", context(three))
	assert(hb.bul_costs == true, "the first moment after raising it teaches nothing")
	bul.on = false
	assert(shield({unit(600, 0), unit(600, 50), unit(600, -50)}) == false and not bul.on, "a loose group neither")
	assert(shield(three) and bul.on, "a tight group is")
	S.state.disarmed = true
	shield({three[1], three[2]})
	assert(bul.on, "two of the three keep it up")
	bul.on, S.state.disarmed = false, false
	S.rows = {{unit = "ally", hp = 0.4, d = 150, x = 150, y = 0}}
	assert(shield({three[1], three[2]}) and bul.on, "two enemies next to a hurt ally")
	bul.on, S.rows = false, {}
	assert(not shield({three[1], three[2]}), "two enemies without one")
	assert(shield(one, {hp = 0.45}) and bul.on, "low health keeps the old rule")
	bul.on = false
	assert(shield(one, {boss_fight = true}) and bul.on, "a boss fight keeps the old rule")
	bul.on, S.relic.legion_standard = false, nil
	assert(not shield(three), "no shield without the relic")

	S.ab = {}
	ability("mars_spear_dc", {range = 1100})
	local function spear(units) S.cast = nil hb.mars("me", context(units)) return S.cast and S.cast.name == "mars_spear_dc" end
	local far = {unit(500, 0), unit(1000, 300), unit(1000, -300)}
	assert(not spear(far), "one target on the line")
	S.relic.boomstick = true
	assert(spear(far), "the explosion at the end reaches three")
	assert(not spear({unit(500, 0), unit(100, 500), unit(100, -500)}), "nobody at the end of the line")
end

do
	local put = world()
	hb.lc_stage_boss = no
	put("function hb.lc_arena_plan(", "function hb.legion(")
	local ult = {name = "ult", radius = 400, range = 500, permanent_bonus_damage_max = 4}
	local units = add(ring(180, 0, 60, 5), {unit(-330, 0), unit(-330, 40)})
	local worth
	fight.best_circle = function(_, _, group, _, _, _, _, _, _, allowed) worth = {allowed(0, 0, #group), allowed(80, 0, #group), allowed(10, 0, #group)} end
	local plan = hb.lc_arena_plan("me", context(units), ult, 50, 0.1)
	assert(worth[1] == true and plan.x == 10, "without the relic the search is unchanged")
	S.relic.commanders_warhorn = true
	plan = hb.lc_arena_plan("me", context(units), ult, 50, 0.1)
	assert(plan.x == 0 and plan.count == 7 and worth[1] == false, "the most rewarding centre, not the last or first valid one")
	S.rows = {{unit = "me", x = 0, y = 0}, {unit = "ally", x = 420, y = 0}}
	plan = hb.lc_arena_plan("me", context(ring(180, 0, 60, 6)), ult, 50, 0.1)
	assert(plan.x == 80, "an ally inside decides between equal centres")

	put("function hb.legion_rescue(", "function hb.lc_cluster(")
	hb.LC_PRESS = {"legion_commander_press_the_attack_dc", "legion_commander_press_the_attack"}
	ability("legion_commander_press_the_attack_dc", {beh = UNIT, range = 700, cost = 100})
	S.x, S.relic = 0, {}
	local function mate(hp, drop, cc) local m = {x = 100, y = 0, hp = hp * 1000, cc = cc or 0} S.heroes[#S.heroes + 1] = m S.rows[#S.rows + 1] = {unit = m, drop = drop} return m end
	fight.press_target = function(_, u) return type(u) == "table" and u.cc or 0 end
	env.Entity.GetHealth = function(u) return type(u) == "table" and u.hp or 1000 end
	local function press(build, more)
		S.cast, S.heroes, S.rows = nil, {}, {}
		local want = build()
		hb.legion_rescue("me", context({unit(900, 0)}, more))
		return S.cast and S.cast.a == want, S.cast
	end
	assert(press(function() mate(0.5, 0) return mate(0.6, 0.1) end), "the ally being hit comes before one that is only lower")
	assert(press(function() mate(0.4, 0.1) return mate(0.24, 0) end), "25% health stays on top")
	assert(press(function() mate(0.3, 0.6) return mate(0.95, 0, 2) end), "control removal stays on top")
	assert(press(function() return mate(0.8, 0.1) end), "an ally at 80% under fire is helped")
	assert(not select(2, press(function() mate(0.8, 0) end)) and not select(2, press(function() mate(0.9, 0.1) end)), "not a calm or nearly full one")
	assert(not select(2, press(function() mate(0.8, 0.1) end, {mana = 0.2})), "not with little mana")
	S.heroes, S.rows = {}, {}
	local press_ab, looks, rows = S.ab.legion_commander_press_the_attack_dc, 0, hb.support_rows
	hb.support_rows = function(...) looks = looks + 1 return rows(...) end
	press_ab.off = true
	hb.legion_rescue("me", context({unit(900, 0)}))
	assert(looks == 1, "hits are watched while the spell recharges")
	hb.support_rows, press_ab.off, press_ab.fail = rows, nil, true
	mate(0.5, 0.1)
	local missed = context({unit(900, 0)})
	assert(not hb.legion_rescue("me", missed) and missed.aim_log == nil, "a refused cast leaves no note")
end

do
	local put = world()
	put("function hb.mc_allies(", "function fight.marci_pending(")
	hb.allyok = yes
	local grab = ability("marci_grapple_dc", {range = 175})
	local ally = {x = 250, y = 0, hp = 500}
	local row = {unit = ally, hp = 0.5, x = 250, y = 0}
	S.heroes, S.rows = {ally}, {row}
	local foe = unit(120, 0)
	local function dispose() S.cast = nil local c = context({foe}) hb.mc_grapple("me", c, grab) return S.cast and S.cast.a == foe.npc, c.aim_log end
	assert(not dispose(), "a single enemy that threatens nobody")
	S.targets[foe.npc] = ally
	local ok, note = dispose()
	assert(ok and note:find("saves=ally", 1, true), "an enemy attacking a hurt ally")
	ally.x, row.x = -200, -200
	assert(not dispose(), "not thrown closer to the ally it attacks")
	ally.x, row.x, foe.x = 250, 250, 260
	assert(not dispose(), "out of grab range")
	foe.x, S.boss = 120, foe.npc
	assert(not dispose(), "never a boss")
	S.boss = nil
	S.heroes[2] = {x = -250, y = 0, hp = 300}
	assert(not dispose(), "not onto another weak ally")
end

do
	local put = world()
	fight.troll_trance, fight.troll_commit, fight.can_drain = no, no, no
	put("function hb.troll_warlord(", "fight.sh_saws = {}")
	local trance = ability("troll_warlord_battle_trance_dc", {cost = 200})
	ability("troll_warlord_whirling_axes_melee_dc", {cost = 100, radius = 450})
	ability("troll_warlord_whirling_axes_ranged_dc", {cost = 100, range = 950})
	local pair = {unit(150, 0), unit(150, 30)}
	local function axes(units, mana, more)
		S.cast, S.mana, S.rejected = nil, mana, {}
		local c = context(units, more)
		c.focus = units[1]
		hb.troll_warlord("me", c)
		return S.cast ~= nil
	end
	assert(axes(pair, 250) and not axes(pair, 250, {hp = 0.6}) and not axes(pair, 250, {trapped = true}), "mana is kept for the ultimate in danger")
	axes(pair, 250, {hp = 0.6})
	assert(S.rejected.troll_warlord_whirling_axes_melee_dc and S.rejected.troll_warlord_whirling_axes_ranged_dc, "nothing else may spend that mana either")
	axes(pair, 250)
	assert(not next(S.rejected), "no hold without danger")
	assert(axes(pair, 300, {hp = 0.6}) and axes(pair, 150, {hp = 0.6}), "enough for both, or not enough for the ultimate anyway")
	trance.off = true
	assert(axes(pair, 250, {hp = 0.6}), "nothing to keep while it is not ready")
	trance.off = nil
	local one = {pair[1]}
	assert(not axes(one, 900), "keeps hitting a single target")
	S.relic.berserkers_kit = true
	assert(axes(one, 900) and S.cast.name:find("melee"), "the relic makes the axes worth it")
	assert(not axes(one, 900, {mana = 0.3}) and not axes(one, 900, {dodge_pending = true}), "not with little mana or a dodge ahead")
	assert(not axes(one, 250, {hp = 0.6}), "the ultimate still comes first")
end

do
	local put = world()
	put("function hb.kez_ult_contact(", "function hb.mc_allies(")
	local echo = ability("kez_echo_slash", {beh = POINT})
	local function kez(units, more) S.cast = nil hb.kez("me", context(units, more)) return S.cast end
	local ahead, behind = {unit(300, 0), unit(300, 40)}, {unit(-300, 0), unit(-300, 40)}
	assert(kez(behind).kind == "pos" and S.logs == 1 and kez(ahead).kind == "pos" and S.logs == 1, "a point spell is aimed as before and logged once")
	echo.beh = NT
	assert(kez(ahead).kind == "nt" and S.logs == 2, "no target when enemies are ahead")
	assert(not kez(behind), "not with the back to them")
	assert(not kez({unit(300, 0, {decoy = true})}), "a decoy does not count")
	assert(kez({ahead[1]}) and not kez({ahead[1]}, {mana = 0.1}), "a single enemy only with spare mana")
	echo.fail = true
	local refused = context(ahead)
	hb.kez("me", refused)
	assert(refused.aim_log == nil, "a refused cast leaves no note")
	echo.fail = nil
	echo.beh = NT + POINT
	assert(kez(behind).kind == "pos", "both kinds: aimed")
	echo.beh, S.face = NT, nil
	assert(kez(behind).kind == "pos", "unknown facing: as before")

	S.ab, S.face = {}, {1, 0}
	ability("kez_shodo_sai", {beh = POINT})
	local idle, foe = unit(100, 0), unit(0, 200)
	assert(not kez({idle, foe}, {hp = 0.3}), "nobody is attacking")
	S.targets[foe.npc] = "me"
	assert(kez({idle, foe}, {hp = 0.3}).b == 200, "an emergency works without the relic")
	assert(not kez({idle, foe}, {hp = 0.5}), "but only in an emergency")
	assert(not kez({idle, foe}, {hp = 0.3, exit_rush = true}) and not kez({idle, foe}, {hp = 0.3, dodge_pending = true}), "not while leaving or before a dodge")
	S.relic.adepts_talon = true
	assert(kez({idle, foe}, {hp = 0.5}).b == 200, "it faces the attacker, not the closest enemy")
	S.targets = {}
	assert(kez({idle, foe}, {hp = 0.5}).a == 100, "without a known attacker the closest one")
	fight.hurt_by = {[foe.npc] = 49}
	assert(kez({idle, foe}, {hp = 0.5}).b == 200, "a recent hit counts")
	fight.hurt_by[foe.npc] = 40
	assert(kez({idle, foe}, {hp = 0.5}).a == 100, "an old hit does not")
	foe.y = 900
	S.targets[foe.npc] = "me"
	assert(kez({idle, foe}, {hp = 0.5}).a == 100, "a distant attacker does not")
end

do
	local put = world()
	fight.sh_saws = {}
	put("function hb.sh_saw_target(", "function fight.manual_chakram(")
	for _, n in ipairs({"shredder_chakram", "shredder_chakram_2", "shredder_twisted_chakram"}) do ability(n, {cost = 50, range = 1200}) end
	local pack = {unit(300, 0), unit(300, 30), unit(300, -30)}
	local function step(mana, more) S.cast, S.mana = nil, mana hb.timber("me", context(pack, more)) return S.cast and S.cast.name end
	assert(step(300) == "shredder_chakram", "normal saws first without the relic")
	S.relic.warped_saw = true
	assert(step(300) == "shredder_twisted_chakram" and step(900) == "shredder_chakram", "the twisted saw first while mana is low")
	S.ab.shredder_twisted_chakram.off = true
	assert(step(300) == "shredder_chakram", "a normal one when it is not ready")

	ability("shredder_timber_chain_dc", {cost = 60})
	local spin = ability("shredder_whirling_death_dc", {cost = 50, radius = 400})
	local tries, open = 0, true
	hb.sh_chain = function(_, _, ab, escape)
		tries = tries + 1
		if not open then return false end
		return hb.cast_pos(ab, escape and -1 or 1, 0)
	end
	assert(step(900) == spin.name and tries == 0, "the chain stays last without the relic")
	S.relic.whirlwind_rig = true
	assert(step(900) == "shredder_timber_chain_dc" and S.cast.a == 1, "with it the chain opens")
	assert(step(900, {hp = 0.5}) == spin.name and step(900, {kiting = true}) == spin.name and step(900, {no_dash = true}) == spin.name, "not hurt, kiting or held")
	open, tries = false, 0
	assert(step(900) == spin.name and tries == 1, "no good landing: the usual order")
end
print("combo melee OK")
