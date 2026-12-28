local f = assert(io.open(assert(arg[1]), "rb"))
local src = f:read("a"):gsub("\r\n", "\n")
f:close()
local function cut(a, b, env)
	local i = assert(src:find(a, 1, true), a)
	local j = assert(src:find(b, i + #a, true), b)
	return assert(load(src:sub(i, j - 1), "s", "t", setmetatable(env, {__index = _G})))()
end
local yes, no = function() return true end, function() return false end
local function zero() return 0 end
local function dist(ax, ay, bx, by) return math.sqrt((ax - bx) ^ 2 + (ay - by) ^ 2) end

local function mob(x, y, o)
	local u = {x = x, y = y, vx = 0, vy = 0, hp = 500, hull = 24, visible = true, weight = 1}
	for k, v in pairs(o or {}) do u[k] = v end
	u.npc = u
	return u
end
local function spell(name, o)
	local a = {name = name, cost = 50, cd = 0, cp = 0.1, beh = 16, level = 1, kv = {}}
	for k, v in pairs(o or {}) do a[k] = v end
	return a
end

local function world(abs)
	local W = {t = 100, abs = abs, mods = {}, relics = {}, casts = {}, notes = {}, hp = 1000, max = 1000}
	local hb = {told = nil}
	local hero = {hero_unit = true}
	local env
	env = {hb = hb, dist = dist, B_PASSIVE = 2, B_NO_TARGET = 4, B_UNIT = 8, B_POINT = 16,
		has = function(flags, bit) return flags % (bit * 2) >= bit end,
		origin = function(u) return u.x or 0, u.y or 0 end,
		special = function(ab, keys) for _, k in ipairs(keys) do if ab.kv[k] then return ab.kv[k] end end return 0 end,
		precious_ok = yes, attack_damage = function() return 50 end, fighting_range = function() return 600 end,
		rd = {armlet_toggle_t = -99, shared = {jlog = function(_, key) W.notes[#W.notes + 1] = key end}},
		GameRules = {GetGameTime = function() return W.t end},
		Enum = {ModifierState = {MODIFIER_STATE_DISARMED = 1}},
		Entity = {GetHealth = function(u) return u == hero and W.hp or u.hp end, GetMaxHealth = function(u) return u == hero and W.max or 1000 end,
			IsAlive = yes, IsDormant = no, GetAbsOrigin = function() return {x = 0, y = 0, z = 0} end, GetTeamNum = function() return 2 end},
		Entities = {Contains = yes},
		Modifier = {GetDieTime = function(m) return m.die end},
		NPC = {GetAbility = function(_, n) return W.abs[n] end, GetAbilityByIndex = function(u, i) return u.abs and u.abs[i + 1] end,
			GetMana = function() return W.mana or 1000 end, GetMoveSpeed = function() return 300 end,
			GetAttackRange = function() return 600 end, GetAttackRangeBonus = zero, GetCastRangeBonus = zero,
			GetUnitName = function() return W.name end, HasState = no, IsRunning = no, IsRanged = no,
			HasModifier = function(_, m) return W.mods[m] ~= nil end, GetModifier = function(_, m) return W.mods[m] end,
			IsStunned = function(u) return u.stunned == true end, IsChannellingAbility = function(u) return u.channel == true end},
		Ability = {GetName = function(a) return a.name end, GetCastPoint = function(a) return a.cp end, GetLevel = function(a) return a.level end,
			GetManaCost = function(a) return a.cost end, GetCooldown = function(a) return a.cd end, GetBehavior = function(a) return a.beh end,
			IsHidden = function(a) return a.hidden == true end, IsActivated = function(a) return not a.off end,
			GetCurrentCharges = function(a) return a.charges end, IsInAbilityPhase = function(a) return a.phase == true end},
		__require = function() return {danger_at = zero} end}
	env.fight = {boss_available = no, i3_ctx = function() end, i3_landing_units = function() end, heroes = function() return {} end, sf_ok = yes, hold_damage = no,
		elite = function(u) return u.elite or u.big or u.hero end, volley_target = yes, can_strike = yes, managed_spell = yes,
		has_relic = function(_, r) return W.relics[r] == true end,
		safe_dash = function(ctx) return not ctx.no_dash and not W.blocked end,
		cast_delay = function(a, d) return a and a.cp or d end,
		best_line = function(_, _, units) local u = units[1] if u then return u.x, u.y, #units, #units end end,
		best_circle = function(_, _, units, _, _, _, focus)
			W.focus = focus
			local x, y = 0, 0
			for _, u in ipairs(units) do x, y = x + u.x, y + u.y end
			local r = 0
			x, y = x / #units, y / #units
			for _, u in ipairs(units) do if dist(x, y, u.x, u.y) <= 300 then r = r + 1 end end
			return x, y, r, r
		end}
	cut("function hb.find_ab(", "function hb.ready_ok(", env)
	cut("function hb.enemies_in(", "function hb.best_ally(", env)
	cut("function hb.future_hits(", "\nfunction ", env)
	cut("function hb.contact(", "function fight.contact_targets(", env)
	cut("function hb.unsafe(", "function hb.protected(", env)
	cut("function hb.dashok(", "\nfunction ", env)
	hb.rlc, hb.hero_forward, hb.valid_ab = env.fight.has_relic, function() return 1, 0 end, function(a) return a ~= nil end
	hb.ready_ok = function(_, a) return a.cd <= 0 end
	hb.ab_beh, hb.ab_range, hb.radius = env.Ability.GetBehavior, function(_, a, r) return a.range or r end, function(_, r) return r end
	hb.kvr, hb.has_mod = hb.radius, function(_, m) return W.mods[m] ~= nil end
	hb.fhits, hb.allyok, hb.best_ally, hb.line_hits = hb.future_hits, yes, function() end, function() return 3 end
	cut("function hb.reject(", "function hb.model_turn(", env)
	local function cast(a, x, y, ctx)
		if W.refuse == a.name or ctx.mind and W.name == "slow model" then return hb.reject(a, ctx) end
		W.casts[#W.casts + 1] = {name = a.name, x = x, y = y, log = ctx.aim_log}
		return true, a.cp, false
	end
	hb.cast_nt = function(a, ctx) return cast(a, nil, nil, ctx) end
	hb.cast_tgt = function(a, u, ctx) return cast(a, u, nil, ctx) end
	hb.cast_pos = cast
	hb.place = function(_, a, x, y, ctx) return cast(a, x, y, ctx) end
	hb.cast_vec = function(a, sx, sy, ex, ey, ctx) W.vec = {sx, sy, ex, ey} return cast(a, sx, sy, ctx) end
	W.step = function(fn, units, o)
		local ctx = {hero = hero, units = units, hp = 0.9, mana = 1, danger_fn = zero}
		for k, v in pairs(o or {}) do ctx[k] = v end
		W.casts, W.vec, W.ctx = {}, nil, ctx
		fn(hero, ctx)
		if W.casts[1] then W.casts[1].log = ctx.aim_log end
		return W.casts[1] and W.casts[1].name, W.casts[1]
	end
	return W, env, hb, hero
end
local function noted(W, key)
	for _, k in ipairs(W.notes) do if k == key then return true end end
	return false
end

do
	local REM, DIS, STEP, PULSE = "void_spirit_aether_remnant_dc", "void_spirit_dissimilate_dc", "void_spirit_astral_step_dc", "void_spirit_resonant_pulse_dc"
	local function void(names)
		local abs = {}
		for _, n in ipairs(names) do abs[n] = spell(n) end
		local W, env, hb = world(abs)
		cut("function hb.vs_pulled(", "function hb.slark(", env)
		return W, hb, env
	end
	local across = {mob(600, -170), mob(600, 0), mob(600, 170)}
	local W, hb = void({REM})
	local name, c = W.step(hb.void_spirit, across)
	assert(name == REM and c.log and math.abs(W.vec[4] - W.vec[2]) > math.abs(W.vec[3] - W.vec[1]), "a pack standing across the hero is swept along its line")
	local p = hb.void_pull
	assert(p.x == W.vec[1] and p.y == W.vec[2] and math.abs(p.ny) > math.abs(p.nx), "the stored lane follows the chosen facing")
	W.step(hb.void_spirit, {mob(500, 0), mob(600, 0), mob(700, 0)})
	assert(math.abs(W.vec[2]) < 1 and W.vec[3] > W.vec[1] and not W.casts[1].log, "a pack already in line keeps the straight facing")
	local near = {mob(400, -170), mob(400, 0), mob(400, 170)}
	W, hb = void({REM, DIS})
	name = W.step(hb.void_spirit, near)
	assert(name == REM and math.abs(W.vec[2]) < 1 and math.abs(W.vec[1] - 96) < 1, "a planned Dissimilate keeps the straight Remnant")

	W, hb = void({STEP})
	W.abs[STEP].charges = 1
	local pack = {mob(400, 0), mob(450, 0)}
	assert(not W.step(hb.void_spirit, pack, {hp = 0.75}) and noted(W, "step_reserve"), "the last charge is kept for the escape")
	assert(W.step(hb.void_spirit, pack, {hp = 0.9}) == STEP and W.step(hb.void_spirit, pack, {hp = 0.75, boss_fight = true}) == STEP, "a healthy hero or a boss fight may spend it")
	W.abs[STEP].charges = 2
	assert(W.step(hb.void_spirit, pack, {hp = 0.75}) == STEP, "a spare charge is used")
	W.abs[STEP].charges, W.relics.aether_echoes = 1, true
	assert(W.step(hb.void_spirit, pack, {hp = 0.75}) == STEP and not W.step(hb.void_spirit, pack, {hp = 0.6}), "the relic keeps its old limit")

	W, hb = void({PULSE, STEP})
	local BUFF = "modifier_void_spirit_resonant_pulse_physical_buff"
	W.relics.reverberating_gloves, W.mods[BUFF] = true, {die = 103}
	assert(W.step(hb.void_spirit, pack) == STEP and noted(W, "pulse_hold"), "the buff is not refreshed early and other spells go on")
	assert(W.step(hb.void_spirit, pack, {hp = 0.5}) == PULSE, "a hurt hero takes the shield")
	W.mods[BUFF] = {die = -1}
	assert(W.step(hb.void_spirit, pack) == PULSE, "a buff without an end does not block the spell")
	W.mods[BUFF], W.relics.reverberating_gloves = {die = 103}, nil
	assert(W.step(hb.void_spirit, pack) == PULSE, "without the relic nothing changes")
end

do
	local SG, HAM, SB, CONV = "dawnbreaker_solar_guardian", "dawnbreaker_celestial_hammer", "dawnbreaker_fire_wreath", "dawnbreaker_converge"
	local W, env, hb = world({[HAM] = spell(HAM), [SB] = spell(SB, {cd = 5})})
	cut("function fight.solar_guardian(", "function hb.sb_charging(", env)
	local SPIN = "modifier_dawnbreaker_fire_wreath_caster"
	local pack = {mob(200, 0), mob(220, 0), mob(240, 0)}
	assert(W.step(hb.dawnbreaker, pack) == HAM, "the hammer is thrown as before")
	W.mods[SPIN] = {}
	assert(not W.step(hb.dawnbreaker, pack) and noted(W, "starbreaker_kept"), "no hammer during Starbreaker")
	assert(W.ctx.rejected and W.ctx.rejected[W.abs[HAM]], "the hammer is refused for a model start in the same step too")
	W.mods[SPIN] = nil
	W.abs[SB].cd, W.abs[HAM].hidden, W.abs[CONV] = 0, true, spell(CONV)
	assert(not W.step(hb.dawnbreaker, pack) and noted(W, "hammer_out"), "no Starbreaker while the hammer can be called back")
	W.abs[CONV].hidden = true
	assert(W.step(hb.dawnbreaker, pack) == SB, "Starbreaker is free once Converge is gone")
	W.abs[CONV].hidden, W.abs[HAM].hidden, W.abs[HAM].cd = false, false, 5
	assert(W.step(hb.dawnbreaker, pack) == SB, "a Converge that is always shown does not block Starbreaker")

	local ally = {x = 300, y = 0, hp = 900}
	env.fight.heroes = function() return {ally} end
	env.fight.is_double = no
	W.abs = {[SG] = spell(SG)}
	local crowd = {}
	for i = 1, 7 do crowd[i] = mob(300 + i * 10, 0) end
	assert(W.step(hb.dawnbreaker, crowd) == SG, "a big wave is a Solar Guardian target")
	W.mods[SPIN] = {}
	assert(not W.step(hb.dawnbreaker, crowd), "a wave cast waits for Starbreaker")
	ally.hp = 300
	assert(W.step(hb.dawnbreaker, crowd) == SG, "a dying ally does not wait")
end

do
	local CH, NS = "spirit_breaker_charge_of_darkness_dc", "spirit_breaker_nether_strike_dc"
	local function sb(o)
		local W, env, hb = world({[CH] = spell(CH), [NS] = spell(NS, {cp = 1})})
		cut("function hb.sb_charging(", "function hb.kk_charges(", env)
		W.elite = mob(700, 0, {elite = true})
		for k, v in pairs(o or {}) do W.elite[k] = v end
		return W, hb, env
	end
	local function cut_by(W, hb, o, more)
		local units = {W.elite}
		for i = 1, more or 0 do units[#units + 1] = mob(W.elite.x + 20 * i, 0) end
		local _, c = W.step(hb.spirit_breaker, units, o)
		return c and c.log and c.log:find("interrupt", 1, true) and c.name or nil
	end
	local W, hb = sb({channel = true})
	assert(cut_by(W, hb) == CH, "a channel is cut with Charge")
	assert(not cut_by(W, hb, {boss_fight = true}) and not cut_by(W, hb, {kiting = true}) and not cut_by(W, hb, {exit_rush = true})
		and not cut_by(W, hb, {wave_left = 5}) and not cut_by(W, hb, nil, 7), "not in a boss fight, while leaving, at the wave end or into a crowd")
	W.blocked = true
	assert(not cut_by(W, hb), "not over dangerous ground")
	W, hb = sb({channel = true})
	assert(cut_by(W, hb, {hp = 0.45}) == NS, "a hurt hero uses Nether Strike on a channel")
	W.elite.x = 300
	assert(cut_by(W, hb) == NS, "a close channel is cut with Nether Strike")
	W.elite.x, W.refuse = 700, CH
	assert(cut_by(W, hb) == NS, "a refused Charge leaves the channel to Nether Strike")
	W.refuse, W.name = nil, "slow model"
	assert(cut_by(W, hb, {mind = {}}) == CH and W.ctx.mind, "an interrupt does not wait for the model")
	W.name = nil
	local env
	W, hb, env = sb({channel = true, big = true, name = "boss"})
	env.fight.is_dc_boss_name = function(n) return n == "boss" end
	assert(not cut_by(W, hb), "a boss is no wave elite")
	W, hb, env = sb({channel = true})
	env.fight.i3_landing_units = function()
		local far = {}
		for i = 1, 7 do far[i] = mob(1000, i) end
		return far
	end
	assert(not cut_by(W, hb), "a crowd beyond the fight range counts at the landing")
	W, hb = sb()
	W.elite.abs, W.refuse = {spell("long", {cp = 2.5, phase = true})}, CH
	W.abs.spirit_breaker_bulldoze_dc = spell("spirit_breaker_bulldoze_dc", {beh = 4})
	local _, bull = W.step(hb.spirit_breaker, {W.elite, mob(300, 0)})
	assert(bull.name == "spirit_breaker_bulldoze_dc" and not bull.log, "a refused interrupt leaves no trace on the next spell")
	W, hb = sb()
	assert(not cut_by(W, hb), "an idle elite is no interrupt target")
	W, hb = sb({abs = {spell("long", {cp = 2.5, phase = true})}})
	assert(cut_by(W, hb) == CH, "a long wind up is cut")
	assert(not cut_by(W, hb, {hp = 0.45}), "Nether Strike is too slow for a wind up")
	W, hb = sb({abs = {spell("long", {cp = 2.5, phase = true})}})
	hb.sb_casting(W.elite, 100)
	hb.sb_casting(W.elite, 100.3)
	hb.sb_casting(W.elite, 100.6)
	W.t = 100.9
	assert(not cut_by(W, hb), "a wind up that ends before the Charge lands is left alone")
	W, hb = sb({abs = {spell("short", {cp = 0.5, phase = true})}})
	assert(not cut_by(W, hb), "a short wind up is left alone")
	W, hb = sb({channel = true, stunned = true})
	assert(not cut_by(W, hb), "a stunned elite is left alone")
end

do
	local ENR = "ursa_enrage_dc"
	local function ursa()
		local W, env, hb = world({[ENR] = spell(ENR)})
		cut("function hb.ursa(", "function hb.troll_warlord(", env)
		return W, hb, env
	end
	local one = {mob(200, 0)}
	local function run(W, hb, list, units, o)
		local got
		for _, hp in ipairs(list) do
			W.hp = hp
			local c = {hp = hp / W.max}
			for k, v in pairs(o or {}) do c[k] = v end
			got = W.step(hb.ursa, units or one, c)
			if got then return got end
			W.t = W.t + 0.5
		end
	end
	local W, hb = ursa()
	assert(run(W, hb, {1000, 890, 780}) == ENR and W.casts[1].log:find("lost=22", 1, true), "fast damage above the old limits brings Enrage")
	W, hb = ursa()
	assert(run(W, hb, {1000, 890, 990, 880}) == ENR, "healing between hits does not hide the damage")
	W, hb = ursa()
	assert(not run(W, hb, {1000, 970, 940, 910, 880, 850, 820, 790}), "slow damage does not")
	W, hb = ursa()
	assert(not run(W, hb, {1000, 890, 780}, {mob(900, 0)}), "nobody in contact")
	W, hb = ursa()
	assert(not run(W, hb, {1000, 780}, one, {dodge_only = true}), "not while dodging")
	local env
	W, hb, env = ursa()
	run(W, hb, {1000})
	env.rd.armlet_toggle_t = W.t
	assert(not run(W, hb, {600}), "health lost with the armlet is not damage")
	W, hb = ursa()
	run(W, hb, {1000})
	W.max = 1100
	assert(not run(W, hb, {780}), "a change of maximum health is not damage")
	W, hb = ursa()
	run(W, hb, {1000})
	W.t = W.t + 5
	assert(not run(W, hb, {700}), "an old sample is not recent damage")
end

do
	local W, env, _, hero = world({})
	cut("function fight.can_berserk(", "function fight.safe_moving_item(", env)
	local ctx = {units = {mob(400, 0, {hits_to_kill = 9})}, hp = 0.9, mana = 1, danger_fn = zero}
	local function mask(name, abs, t)
		W.name, W.abs, W.t = "npc_dota_hero_" .. name, abs, t or 100
		env.fight.berserk_wait = nil
		return env.fight.can_berserk(hero, ctx)
	end
	for _, key in ipairs({"sniper_take_aim", "sniper_shrapnel", "sniper_assassinate"}) do
		assert(not mask("sniper", {[key .. "_dc"] = spell(key)}), key .. " comes before the mask")
		assert(mask("sniper", {[key] = spell(key, {cd = 3})}), key .. " on cooldown leaves the mask free")
	end
	assert(mask("sniper", {sniper_headshot = spell("h", {beh = 2})}) and mask("sniper", {sniper_shrapnel = spell("s", {hidden = true})})
		and mask("sniper", {sniper_shrapnel = spell("s", {cost = 5000})}), "passive, hidden or unaffordable spells do not count")
	assert(not mask("sniper", {sniper_shrapnel = spell("s")}))
	W.t = 106
	assert(env.fight.can_berserk(hero, ctx), "a spell nobody casts does not hold the mask forever")
	local veil = "muerta_pierce_the_veil"
	assert(not mask("muerta", {[veil] = spell(veil)}) and not mask("muerta", {[veil] = spell(veil, {cd = 4})}), "the mask must not silence Pierce the Veil")
	assert(mask("muerta", {[veil] = spell(veil, {cd = 30})}) and mask("ursa", {sniper_take_aim = spell("x")}))
end

do
	local COOK = "snapfire_firesnap_cookie"
	local W, env, hb = world({[COOK] = spell(COOK)})
	cut("function hb.sf_hop(", "function hb.tech_afford(mana, cap, ab, risk, valuable)", env)
	hb.kisses = no
	local function hop(units, o)
		local c = {hp = 0.6, kiting = true, snap_volley = true}
		for k, v in pairs(o or {}) do c[k] = v end
		local name = W.step(hb.snapfire, units, c)
		return name == COOK
	end
	local crowd = {mob(-100, 0), mob(-150, 60), mob(-150, -60)}
	assert(hop(crowd) and W.casts[1].log:find("hop out crowd=3", 1, true), "leaves the crowd even during a Shredder volley")
	assert(hop(crowd, {kiting = false, trapped = true}) and not hop(crowd, {kiting = false}), "only when leaving or trapped")
	assert(not hop(crowd, {hp = 0.8}) and not hop(crowd, {no_dash = true}) and not hop(crowd, {dodge_pending = true}), "not when healthy or dodging")
	assert(not hop({crowd[1], crowd[2]}), "two enemies are no crowd")
	local function with(...)
		local out = {table.unpack(crowd)}
		for _, u in ipairs({...}) do out[#out + 1] = u end
		return out
	end
	assert(hop(with(mob(500, 0))) and not hop(with(mob(500, 0), mob(450, 50))), "one enemy at the landing is the limit")
	assert(not hop(with(mob(800, 0, {elite = true}))), "not next to an elite")
	assert(not hop(with(mob(900, 0, {vx = -600}), mob(900, 50, {vx = -600}))), "enemies running to the landing count")
	W.blocked = true
	assert(not hop(crowd), "not onto dangerous ground")
end

do
	local VAC = "dark_seer_vacuum_dc"
	local W, env, hb = world({[VAC] = spell(VAC)})
	cut("function hb.ds_carriers(", "hb.DISPATCH.", env)
	local function units(elite)
		return {mob(300, 0, {elite = elite}), mob(320, 0), mob(340, 0), mob(320, 700, {vx = 0, vy = -900}), mob(320, 720, {vx = 0, vy = -900})}
	end
	env.fight.best_circle = function(_, _, _, _, _, _, focus) W.focus = focus return 320, 0, 3, 3 end
	local who = mob(300, 0)
	assert(W.step(hb.dark_seer, units(), {focus = who}) == VAC and W.focus == who, "without the relic nothing waits")
	W.relics.quantum_knuckles = true
	assert(not W.step(hb.dark_seer, units(), {focus = who}) and W.focus == nil and noted(W, "vacuum_wait"), "with the relic Vacuum waits for the runners")
	W.t = 101.2
	assert(W.step(hb.dark_seer, units()) == VAC, "the wait is short")
	W.t = 110
	assert(W.step(hb.dark_seer, units(true), {focus = who}) == VAC and W.focus == who, "an elite is pulled at once")
	assert(W.step(hb.dark_seer, units(), {trapped = true}) == VAC, "a trapped hero does not wait")
	assert(W.step(hb.dark_seer, {mob(300, 0), mob(320, 0), mob(340, 0)}) == VAC, "nobody else is coming")
end

print("front combos OK")
