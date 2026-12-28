local f = assert(io.open(assert(arg[1]), "rb"))
local src = f:read("a"):gsub("\r\n", "\n")
f:close()
local function cut(a, b, env)
	local i = assert(src:find(a, 1, true), a)
	local j = assert(src:find(b, i + #a, true), b)
	return assert(load(src:sub(i, j - 1), "s", "t", setmetatable(env, {__index = _G})))()
end
local yes, no = function() return true end, function() return false end
local bits = {NO_TARGET = 4, UNIT = 8, POINT = 16}
local now, relics, casts = 100, {}, {}
local function has(flags, bit) return flags & bit ~= 0 end
local function dist(ax, ay, bx, by) return math.sqrt((ax - bx) ^ 2 + (ay - by) ^ 2) end
local function own(...)
	relics = {}
	for _, name in ipairs({...}) do relics[name] = true end
end
local function enemy(x, y, o)
	local u = {x = x, y = y or 0, vx = 0, vy = 0, hp = 500, hull = 24, weight = 1, mods = {}, name = "npc_dota_clown"}
	for k, v in pairs(o or {}) do u[k] = v end
	u.npc = u
	return u
end
local states = setmetatable({}, {__index = function(_, k) return k end})
local function world()
	local hero = {x = 0, y = 0, mana = 900, str = 60}
	local E = {hero = hero, has = has, dist = dist, B_POINT = bits.POINT, B_UNIT = bits.UNIT, B_NO_TARGET = bits.NO_TARGET,
		TEAM_ENEMY_BIT = 2, TEAM_FRIENDLY_BIT = 1, SILENCED = "silenced", origin = function(n) return n.x, n.y end,
		Vector = function(x, y, z) return {x = x, y = y, z = z} end, precious_ok = yes, attack_damage = function() return 100 end,
		fighting_range = function() return 600 end, rd = {shared = {}}, Enum = {ModifierState = states, TargetTeam = {DOTA_UNIT_TARGET_TEAM_FRIENDLY = 1}},
		GameRules = {GetGameTime = function() return now end},
		special = function(ab, keys)
			for _, k in ipairs(keys) do if ab.values and ab.values[k] then return ab.values[k] end end
			return 0
		end,
		Entities = {Contains = yes},
		Entity = {IsAlive = function(n) return not n.dead end, IsDormant = no, IsNPC = function(n) return not n.thing end,
			GetHealth = function(n) return n.hp end, GetAbsOrigin = function(n) return n.ox and {x = n.ox, y = n.oy, z = 0} or {x = n.x, y = n.y, z = 0} end},
		NPC = {IsStunned = no, HasState = no, IsChannellingAbility = no, HasModifier = function(n, m) return n.mods ~= nil and n.mods[m] == true end,
			GetModifiers = function() return {} end, GetAttackRange = function() return 150 end, GetAttackRangeBonus = function() return 0 end,
			GetCastRangeBonus = function() return 0 end, GetMoveSpeed = function() return 300 end, GetMana = function(n) return n.mana end,
			GetMaxMana = function() return 1000 end, IsHero = function(n) return n.hero == true end, IsRunning = no},
		Ability = {GetCastPoint = function(a) return a.cp or 0.3 end, GetCooldown = function(a) return a.cd or 0 end, GetLevel = function() return 1 end,
			GetManaCost = function() return 50 end, GetCurrentCharges = function(a) return a.charges or 0 end, IsHidden = function(a) return a.hidden == true end,
			GetBehavior = function(a) return a.flags end, GetName = function(a) return a.name end, GetCastRange = function(a) return a.range or 0 end,
			GetTargetTeam = function(a) return a.team or 0 end, CastNoTarget = function(a) casts[#casts + 1] = {ab = a.name} return true end}}
	local fight, hb = {}, {DISPATCH = {}}
	E.fight, E.hb, E.Hero = fight, hb, {GetStrengthTotal = function(n) return n.str end}
	function fight.has_relic(_, name) return relics[name] == true end
	function fight.elite(u) return u.elite == true or u.big == true end
	fight.captain, fight.dist, fight.boss_target, fight.boss_available = fight.elite, dist, yes, function(u) return u.gone ~= true end
	fight.i3_unit_intent, fight.heroes, fight.cast_window = function() end, function() return {} end, yes
	function fight.order_mana() return hero.mana end
	function fight.nearest(x, y, units)
		local best
		for _, u in ipairs(units) do if not best or dist(x, y, u.x, u.y) < dist(x, y, best.x, best.y) then best = u end end
		return best
	end
	function fight.best_circle(_, _, units, r, reach)
		local bx, by, best = nil, nil, 0
		for _, c in ipairs(units) do
			local n = 0
			for _, u in ipairs(units) do if dist(c.x, c.y, u.x, u.y) <= r then n = n + 1 end end
			if n > best and dist(0, 0, c.x, c.y) <= reach then bx, by, best = c.x, c.y, n end
		end
		return bx, by, best, best
	end
	fight.best_line = function() end
	function hb.find_ab(h, names, allow)
		for _, name in ipairs(names) do
			local ab = h[name]
			if ab and not (allow and allow(ab) == false) then return ab end
		end
	end
	function hb.ready_ok(_, ab) return (ab.cd or 0) <= 0 end
	hb.valid_ab, hb.unsafe = function(ab) return ab ~= nil end, no
	function hb.ab_beh(ab) return ab.flags or 0 end
	function hb.ab_range(_, ab, fallback) return ab.range or fallback end
	function hb.radius(ab, fallback) return ab.radius or fallback end
	function hb.kv(ab, key, fallback) return ab.values and ab.values[key] or fallback end
	function hb.has_mod(n, m) return n.mods ~= nil and n.mods[m] == true end
	function hb.enemies_in(units, x, y, r)
		local n = 0
		for _, u in ipairs(units) do if dist(x, y, u.x, u.y) <= r then n = n + 1 end end
		return n
	end
	function hb.future_hits(units, x, y, r) return hb.enemies_in(units, x, y, r), 0 end
	function hb.cast_pos(ab, x, y) casts[#casts + 1] = {ab = ab.name, x = x, y = y} return true, 0.3, false end
	function hb.cast_nt(ab) casts[#casts + 1] = {ab = ab.name} return true, 0.3, false end
	function hb.cast_tgt(ab, target) casts[#casts + 1] = {ab = ab.name, target = target} return true, 0.3, false end
	return E, hero, fight, hb
end
local function last() return casts[#casts] end

do
	local E, hero, fight, hb = world()
	cut("function hb.arc_warden(hero, ctx, allow_fn)", "\nfunction ", E)
	local clones = {}
	hero.arc_warden_tempest_double_dc = {name = "double", flags = bits.NO_TARGET}
	hb.aw_find_clones = function() return clones end
	hb.aw_ready, hb.aw_peel_t = yes, false
	setmetatable(hb, {__index = function() return function() end end})
	setmetatable(fight, {__index = function() return function() end end})
	local function summon(d, n, o)
		casts = {}
		local units = {}
		for i = 1, n do units[i] = enemy(d + i, 0) end
		local ctx = {units = units, hp = 1, mana = 1}
		for k, v in pairs(o or {}) do ctx[k] = v end
		hb.arc_warden(hero, ctx)
		return casts[1] ~= nil and casts[1].ab == "double"
	end
	own()
	assert(summon(1500, 1), "the usual range needs no relic")
	assert(not summon(1700, 3), "no relic keeps the usual range")
	own("attunement_core")
	assert(summon(1700, 3), "Attunement Core summons from further away")
	assert(not summon(1850, 3) and not summon(1700, 2) and not summon(1700, 3, {kiting = true}), "too far, too few or kiting")
	clones = {{}}
	assert(not summon(1700, 3), "a living double")
end

do
	local E, hero, fight, hb = world()
	local hw_fn = {live = yes, doomed = no, value = function(ab, k, d) return ab.values[k] or d end, projected = function(u) return u.x, u.y end}
	E.hw_fn = hw_fn
	hb.can_channel, hb.ahead = yes, function() return 0 end
	hb.magic_hit = function(_, _, raw) return raw end
	hb.magic_finish = function(_, u, raw) return u.hp + (u.barrier or 0) <= raw end
	fight.captain_prey = function(u) return u.elite == true and not u.bulwark end
	cut("function hw_fn.captain(u)", "function hw_fn.memory(", E)
	local function shoot(o, lens, values)
		casts = {}
		return hw_fn.shoot(hero, {units = {enemy(1500, 0, o)}, hp = 1}, {}, {name = "scope", values = values or {max_damage = 550}}, now, lens) == true
	end
	assert(shoot({elite = true, hp = 300}, true), "a killable captain is shot")
	assert(shoot({elite = true, hp = 300}, true, {}), "damage falls back to the level value")
	assert(not shoot({elite = true, hp = 300, barrier = 400}, true), "a barrier saves the captain")
	assert(not shoot({elite = true, hp = 300, bulwark = true}, true), "a bulwark saves the captain")
	assert(not shoot({elite = true, hp = 300}, false) and not shoot({hp = 300}, true), "no relic or no captain")
	assert(shoot({elite = true, big = true, hp = 9000}, true), "a big target is shot as before")
end

do
	local E, hero, fight, hb = world()
	cut("function hb.kk_charges(ab)", "function hb.kunkka(", E)
	cut("function hb.kunkka(", "\nfunction ", E)
	local tor = {name = "torrent", range = 1300, radius = 250, cp = 0.4}
	local ship = {name = "ship", range = 1000}
	local function step(units, o)
		casts, hb.ship, hb.kk_pending = {}, nil, nil
		local ctx = {units = units, hp = 1, mana = 1, tag = "dc_selfplay"}
		for k, v in pairs(o or {}) do ctx[k] = v end
		hb.kunkka(hero, ctx)
		return casts[1] and casts[1].ab, ctx
	end
	hero.kunkka_torrent_dc, hero.kunkka_ghostship_dc = tor, ship
	local pair = {enemy(500, 0), enemy(560, 0)}
	own()
	assert(step(pair) == "torrent", "two small targets get Torrent only")
	own("captains_wheel")
	assert(step(pair) == "ship", "Captain's Wheel sends the ship at two targets")
	assert(step({enemy(500, 0)}) == "torrent", "one target is not enough")
	E.precious_ok = no
	assert(step(pair) == "torrent", "the ultimate is still kept for a fight worth it")
	E.precious_ok = yes

	hero.kunkka_ghostship_dc = nil
	local line = {enemy(400, 0, {weight = 0.5}), enemy(900, 0)}
	line[1], line[2] = line[2], line[1]
	own()
	assert(step(line, {mana = 0.2}) == nil, "low mana holds a one target Torrent")
	own("tiny_boat")
	local ab, ctx = step(line, {mana = 0.2})
	assert(ab == "torrent" and ctx.aim_log:find("boat", 1, true), "Tiny Boat hits another enemy on the way")
	assert(step({enemy(900, 0), enemy(400, 300)}, {mana = 0.2}) == nil, "nobody on the way")
	assert(step({enemy(900, 0)}, {mana = 0.2}) == nil, "a lone enemy")

	hero.kunkka_tidebringer = {name = "tide", charges = 1}
	local group = {enemy(150, 0), enemy(300, 0), enemy(350, 0)}
	own()
	assert(fight.cleave_score(fight.tide_cone(hero, 0.3), group, group[1], 0, 0) == 14, "usual cleave weight")
	own("claddish_cutlass")
	assert(fight.cleave_score(fight.tide_cone(hero, 0.3), group, group[1], 0, 0) == 20, "Claddish Cutlass cleave weight")

	own()
	hero.kunkka_ghostship_dc = ship
	local boss = enemy(700, 0, {big = true, caster_boss = true})
	local function solo(cd, o, charges)
		tor.cd, tor.charges = cd, charges
		local fields = {boss_fight = true, boss_u = boss}
		for k, v in pairs(o or {}) do fields[k] = v or nil end
		if o and o.boss_fight == false then fields.boss_fight = nil end
		local name, c = step({boss}, fields)
		tor.cd, tor.charges = 0, 0
		return name == "ship", c
	end
	local sent, c = solo(8)
	assert(sent and c.aim_log:find("solo boss", 1, true) and not hb.ship, "the ship goes alone when Torrent is far away")
	assert(not solo(3) and not solo(8, nil, 1), "Torrent is nearly back or has a charge")
	assert(not solo(8, {kiting = true}) and not solo(8, {boss_fight = false}) and not solo(8, {wave_left = 2}), "kiting, no boss fight or no time")
	boss.gone = true
	assert(not solo(8), "the boss is not available")
	boss.gone, boss.x = nil, 1400
	assert(not solo(8), "the boss is out of range")
	boss.x = 700
	hero.kunkka_torrent_dc = nil
	assert(solo(0), "Torrent is not learned")
	hero.mana, hero.kunkka_torrent_dc = 60, tor
	assert(not solo(0), "little mana is no reason to send the ship alone")
end

do
	local E, hero, fight, hb = world()
	local mem, singing, songs, logs, allies = {}, false, {}, {}, {}
	local ult = {name = "ult", flags = bits.NO_TARGET}
	local song = {name = "song", flags = bits.NO_TARGET}
	local frog, croak
	E.largo_mem, E.RADIUS_KEYS = mem, {"radius"}
	E.largo_kit = function() return ult, song, nil, nil, frog, nil, croak end
	E.largo_is_singing, E.performing = function() return singing end, function() return singing end
	E.song_state, E.mark, E.largo_strum_on_beat = function() end, function() end, no
	E.ready = function(_, ab) return (ab.cd or 0) <= 0 end
	E.support = function() return {near = 1, min = 1, hurt = 0, allies = allies, target = {}} end
	E.largo_switch_ult = function(_, _, _, on) songs[#songs + 1] = on return true end
	E.largo_log = function(fmt, ...) logs[#logs + 1] = string.format(fmt, ...) end
	fight.engage_radius, fight.boss_spell_ok = {largo = 900}, yes
	fight.cast_route_ok = yes
	fight.i3_cast_point = function(ab, x, y) casts[#casts + 1] = {ab = ab.name, x = x, y = y} return true end
	fight.target_order = function(_, ab, target) casts[#casts + 1] = {ab = ab.name, target = target} return true end
	cut("function fight.largo_metronome(", "function fight.largo_beat_tick(", E)
	local function step(units, o)
		casts, songs, logs = {}, {}, {}
		for k in pairs(mem) do mem[k] = nil end
		mem.last_toggle, mem.song_since, mem.last_strum_at = 0, now - 5, now - 0.2
		local ctx = {units = units, hp = 1, mana = 0.8, wheels = false, physical_only = false, tag = "dc_selfplay"}
		for k, v in pairs(o or {}) do ctx[k] = v end
		fight.largo_step(hero, ctx)
		return songs[1]
	end
	local function creep(x) return enemy(x, 0, {hits_to_kill = 1}) end
	own()
	assert(step({creep(300)}) == nil, "no song for one enemy")
	own("stomping_metronome")
	assert(step({creep(300)}) == true and logs[1]:find("metronome", 1, true), "Stomping Metronome sings at one enemy")
	assert(step({creep(700)}) == nil and step({creep(300)}, {mana = 0.3}) == nil and step({creep(300)}, {last_hit = true}) == nil, "far, dry or last hit")
	singing = true
	assert(step({creep(300)}) == nil and step({creep(500)}) == nil, "the song goes on against the last enemy")
	assert(step({creep(300)}, {mana = 0.3}) == nil, "mana spent on the song does not end it at once")
	assert(step({creep(300)}, {mana = 0.1}) == false, "too little mana ends the song")
	assert(step({creep(300)}, {exit_rush = true}) == false, "the song does not hold him on the way out")
	assert(step({creep(800)}) == false, "an enemy out of reach ends the song")
	own()
	assert(step({creep(300)}) == false, "without the relic the last enemy is attacked")
	singing = false

	frog = {name = "frog", flags = bits.POINT, range = 950}
	hero.str = 90
	step({creep(300)})
	assert(#casts == 0, "no Frogstomp at one enemy")
	own("frogling_flippers")
	step({creep(300)})
	assert(casts[1].ab == "frog" and logs[2]:find("flippers", 1, true), "Frogling Flippers stomp one enemy")
	step({creep(300)}, {mana = 0.4})
	assert(#casts == 0, "low mana")
	hero.str = 70
	step({creep(300)})
	assert(#casts == 0, "not enough strength")

	frog, ult.cd = nil, 5
	croak = {name = "croak", flags = bits.UNIT, team = 1, range = 800}
	local lone, busy = enemy(0, 400), enemy(500, 0)
	allies = {{npc = lone, x = 0, y = 400, d = 400}, {npc = busy, x = 500, y = 0, d = 500}}
	local pack = {creep(700), creep(720), creep(740), enemy(0, 550, {hits_to_kill = 1})}
	own()
	step(pack)
	assert(#casts == 0, "no Croak for an ordinary pack")
	own("swan_song_score")
	step(pack)
	assert(casts[1].ab == "croak" and casts[1].target == busy, "Swan Song Score goes to the ally in the crowd")
	step({pack[1], pack[2]})
	assert(#casts == 0, "two enemies are not a pack")
	own()
	pack[1].hits_to_kill = 9
	step(pack)
	assert(casts[1].target == lone, "without the relic the nearest ally is chosen")
end

do
	local E, hero, fight, hb = world()
	hb.hero_forward = function() return 1, 0 end
	local blocked
	fight.safe_dash = function(ctx, x, y) return not ctx.no_dash and not (blocked and blocked(x, y)) end
	cut("function hb.mr_flight(leap)", "function hb.mr_leap(", E)
	local leap = {name = "leap", flags = bits.NO_TARGET, charges = 2}
	hero.mirana_leap_dc = leap
	local crowd = {enemy(-150, 0), enemy(-100, 100)}
	local function flee(units, o)
		casts, hb.leap_t = {}, nil
		local ctx = {units = units, hp = 0.5, mana = 1}
		for k, v in pairs(o or {}) do ctx[k] = v end
		return hb.mr_escape(hero, ctx, nil, units, 0, 0), ctx
	end
	local ok, ctx = flee(crowd)
	assert(ok and last().ab == "leap" and not last().x and ctx.aim_log:find("leap away", 1, true), "leaps along the facing")
	assert(not flee({crowd[1]}) and not flee(crowd, {hp = 0.6}), "one enemy or healthy")
	assert(not flee(crowd, {no_dash = true}) and not flee(crowd, {exit_rush = true}) and not flee(crowd, {spotlight = true}), "leap is forbidden")
	assert(not flee({crowd[1], crowd[2], enemy(700, 0)}), "an enemy stands on the landing point")
	assert(not flee({crowd[1], crowd[2], enemy(1100, 0, {vx = -800})}), "an enemy arrives at the landing point")
	leap.charges = 1
	assert(not flee(crowd) and flee(crowd, {hp = 0.2}), "the last charge is kept until health is critical")
	leap.charges = 2
	blocked = function(x) return x > 0 end
	assert(not flee(crowd), "an unsafe landing")
	leap.flags = bits.POINT
	blocked = function(x) return x > 500 end
	assert(flee(crowd) and last().x and last().x < 500 and dist(last().x, last().y, -150, 0) > 300, "a point leap picks another side")
	E.rd.shared.dodge_until = now + 1
	assert(not flee(crowd), "a dodge is running")
end
do
	local at = assert(src:find("hb.mr_escape(hero, ctx, allow_fn, units, hx, hy)", 1, true))
	assert(at < assert(src:find('local flare = hb.find_ab(hero, {"mirana_solar_flare_dc"', 1, true)), "the escape comes first")
end

do
	local E, hero, fight, hb = world()
	local zones, place = {}, nil
	hb.tech_afford, hb.active_zones = yes, function() return zones end
	hb.place = function(_, ab, x, y) place = {x = x, y = y} return true, 0.3, false end
	cut("function fight.note_spawn(npc)", "function hb.tech_jump(", E)
	local mine = {name = "mine", range = 450, charges = 2}
	local function born(o, age)
		local u = enemy(300, 0, o)
		u.ox, u.oy = o and o.ox or 300, o and o.oy or 0
		now = now - (age or 0)
		fight.note_spawn(u)
		now = now + (age or 0)
		u.x = u.x + 500
		return u
	end
	local function lay(units, o)
		place = nil
		local ctx = {units = units}
		for k, v in pairs(o or {}) do ctx[k] = v end
		return hb.tech_spawn_mine(hero, ctx, mine, 1, 900, 1000, now) == true, ctx
	end
	local function fresh(age, o)
		hb.spawns = nil
		return {born(o, age), born(o, age)}
	end
	local two = fresh(1)
	local ok, ctx = lay(two)
	assert(ok and place.x == 300 and place.y == 0 and ctx.aim_log:find("spawn point", 1, true), "a spare mine on the common spawn point")
	assert(not lay({two[1]}), "only one of them is still there")
	mine.charges = 1
	assert(not lay(two), "the last charge is kept")
	mine.charges = 2
	assert(not lay(two, {last_hit = true}) and not lay(two, {boss_fight = true}), "last hit or a boss fight")
	zones = {{x = 400, y = 0}}
	assert(not lay(two), "a mine is already there")
	zones = {}
	local feet = fresh(1, {ox = 60})
	own()
	assert(lay(feet), "a spawn point at his feet")
	own("bombastic_ordnance")
	assert(not lay(feet) and lay(fresh(1)), "Bombastic Ordnance keeps mines away from his feet")
	own()
	assert(not lay(fresh(3)), "spawned too long ago")
	assert(not lay(fresh(1, {ox = 900})), "out of range")
	assert(not lay(fresh(1, {hero = true})), "heroes do not count")
	hb.spawns = nil
	assert(not lay({born(nil, 1), born({oy = 300}, 1)}), "different points")
	assert(not lay(fresh(1, {ox = 0, oy = 0, x = -200})), "a position seen too late is not a spawn point")
	assert(lay(fresh(0.1, {ox = 0, oy = 0, x = -200})) and place.x == 300, "a position read right after the spawn")
	hb.spawns = nil
	fight.note_spawn({thing = true})
	assert(not hb.spawns, "only units are remembered")
	for _ = 1, 200 do born() end
	assert(#hb.spawns <= 64, "the memory is bounded")
	local seen, run = 0, {}
	local selfplay = {}
	cut("function selfplay.OnEntityCreate(", "function selfplay.OnEntityDestroy(", {selfplay = selfplay, run = run, fight = {note_spawn = function() seen = seen + 1 end}})
	selfplay.OnEntityCreate({})
	run._is_techies = true
	selfplay.OnEntityCreate({})
	assert(seen == 1, "spawns are remembered for Techies only")
end

do
	local E, hero, fight, hb = world()
	cut("function hb.windrunner(hero, ctx, allow_fn)", "\nfunction ", E)
	setmetatable(hb, {__index = function() return function() end end})
	setmetatable(fight, {__index = function() return function() end end})
	hero.windrunner_focusfire_cancel_dc = {name = "cancel", flags = bits.NO_TARGET}
	local function cancels(x, boss)
		casts = {}
		local u = enemy(x, 0)
		hb.windrunner(hero, {units = {u}, focus = u, hp = 1, mana = 1, boss_fight = boss})
		return casts[1] ~= nil and casts[1].ab == "cancel"
	end
	assert(cancels(1500), "nobody in range ends Focus Fire")
	assert(not cancels(1500, true), "a boss out of range for a moment does not")
	assert(not cancels(500), "an enemy in range")
end

do
	local E, hero, _, hb = world()
	cut("function hb.vn_plagued(npc, gland)", "function hb.venomancer(", E)
	local plague = {name = "plague", range = 850}
	local function pick(mod)
		local u = enemy(400, 0, {big = true})
		if mod then u.mods["modifier_venomancer_noxious_plague" .. mod] = true end
		return hb.vn_plague(hero, {units = {u}}, plague, {u}) == u
	end
	own()
	assert(pick() and pick("") and pick("_dc"), "a spread plague does not block a new one")
	assert(not pick("_primary") and not pick("_primary_dc"), "the main plague is not repeated")
	own("spiteblood_gland")
	assert(pick() and not pick("") and not pick("_dc") and not pick("_primary_dc"), "Spiteblood Gland skips any plague")
end

print("combo ranged OK")
