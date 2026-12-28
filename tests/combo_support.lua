local f = assert(io.open(assert(arg[1]), "rb"))
local src = f:read("a"):gsub("\r\n", "\n")
f:close()
local function api(t)
	return setmetatable(t, {__index = function(self, key)
		local function none() end
		rawset(self, key, none)
		return none
	end})
end
local V = {}
V.__index = V
function V.__sub(a, b) return setmetatable({x = a.x - b.x, y = a.y - b.y, z = 0}, V) end
function V:Length2D() return math.sqrt(self.x ^ 2 + self.y ^ 2) end
local function vec(x, y, z) return setmetatable({x = x, y = y, z = z or 0}, V) end
local UNIT, POINT, NO_TARGET, CHANNEL = 8, 16, 4, 128
local head = src:sub(1, assert(src:find("local __modules = {}", 1, true)) - 1)

local function world(key)
	local W = {t = 100, frame = 1, orders = {}, all = {}, heroes = {}, logs = {}}
	local enum = setmetatable({}, {__index = function(self, group)
		local n = 0
		local made = setmetatable({}, {__index = function(g, k)
			n = n + 1
			rawset(g, k, n)
			return n
		end})
		rawset(self, group, made)
		return made
	end})
	local function widget(default) return api({Get = function(_, id) return not id and default or nil end}) end
	local function group() return api({Switch = function(_, _, default) return widget(default) end, MultiSelect = function() return widget(nil) end,
		Combo = function(_, _, _, default) return widget(default or 0) end, Slider = function(_, _, _, _, default) return widget(default) end}) end
	local function note(kind, ab, at, who) W.orders[#W.orders + 1] = {kind = kind, name = ab and ab.name, at = at, who = who} return true end
	local env
	env = {
		Enum = enum, Vector = vec, Log = false, Color = function() return {} end, Render = api({}), Input = api({}),
		os = setmetatable({clock = function() return W.t end}, {__index = os}),
		Menu = api({Create = group, Find = function() end}),
		GlobalVars = api({GetFrameCount = function() return W.frame end}), GameRules = api({GetGameTime = function() return W.t end}),
		Heroes = api({GetLocal = function() return W.hero end, GetAll = function() return W.heroes end}),
		Players = api({GetLocal = function() return "player" end}),
		Player = api({GetPlayerID = function() return 0 end,
			PrepareUnitOrders = function(_, kind, target, _, ab, _, who) return note(kind, ab, target, who) end,
			AttackTarget = function(_, who, target) return note("attack", nil, target, who) end}),
		NPCs = api({GetAll = function() return W.all end}),
		Entities = api({Contains = function(n) return n ~= nil end, GetAll = function() return W.all end}),
		Entity = api({IsEntity = function(n) return n ~= nil end, IsAlive = function(n) return not n.dead end, IsNPC = function(n) return n.kind ~= "ability" end,
			IsAbility = function(n) return n.kind == "ability" end, IsDormant = function() return false end, GetOwner = function(n) return n.owner end,
			GetHealth = function(n) return n.hp end, GetMaxHealth = function(n) return n.max end, GetIndex = function(n) return n.id end,
			GetAbsOrigin = function(n) return vec(n.x, n.y) end, GetTeamNum = function(n) return n.team end}),
		Modifier = api({GetName = function(m) return m end}),
		NPC = api({GetUnitName = function(n) return n.name end, IsHero = function(n) return n.hero == true end, IsBoss = function(n) return n.boss == true end,
			IsAncient = function() return false end, IsVisible = function() return true end, IsConsideredHero = function() return false end,
			IsIllusion = function(n) return n.illusion == true end, IsControllableByPlayer = function(n) return n.mine == true end,
			IsStunned = function(n) return n.stunned == true end, IsChannellingAbility = function() return false end, IsAttacking = function() return false end,
			HasModifier = function(n, m) return n.mods[m] == true end, HasState = function(n, s) return n.states ~= nil and n.states[s] == true end,
			GetModifiers = function(n) local out = {} for m in pairs(n.mods) do out[#out + 1] = m end return out end,
			GetAbility = function(n, name) return n.abs[name] end, GetAbilityByIndex = function() end, GetAttackTarget = function(n) return n.victim end,
			GetBarriers = function() return {} end, GetMagicalArmorValue = function() return 0.25 end, GetPhysicalArmorValue = function() return 0 end,
			GetMana = function(n) return n.mana end, GetMaxMana = function() return 1000 end, GetManaRegen = function(n) return n.regen or 0 end,
			GetAttackRange = function() return 500 end, GetAttackRangeBonus = function() return 0 end, GetCastRangeBonus = function() return 0 end,
			GetMinDamage = function() return 50 end, GetBonusDamage = function() return 0 end, GetHullRadius = function() return 24 end}),
		Ability = api({GetName = function(a) return a.name end, GetLevel = function() return 1 end, GetManaCost = function(a) return a.cost end,
			GetCastPoint = function(a) return a.cp or 0.1 end, GetCastRange = function(a) return a.range or 0 end, GetBehavior = function(a) return a.flags end,
			IsHidden = function(a) return a.hidden == true end, IsCastable = function(a, mana) return mana >= a.cost and (a.cd or 0) == 0 end,
			GetCooldown = function(a) return a.cd or 0 end, IsActivated = function() return true end, IsUltimate = function() return false end, GetTargetTeam = function() return 2 end, GetDamage = function() return 0 end,
			GetLevelSpecialValueFor = function(a, k) return a.values and a.values[k] or 0 end,
			CastPosition = function(a, p) return note("point", a, p, a.owner) end, CastNoTarget = function(a) return note("self", a, nil, a.owner) end,
			CastTarget = function(a, n) return note("unit", a, n, a.owner) end}),
	}
	env._G = env
	setmetatable(env, {__index = _G})
	local require_asset = assert(load(head .. "\nreturn __require", "pilot", "t", env))()
	W.env, W.fight, W.shared = env, require_asset("assets.dc_fight"), require_asset("assets.dc_shared")
	W.fight.summon_ui = {enable = {Get = function() return true end}, focus = {Get = function() return 0 end}}
	W.shared.danger_at = function(x, y) return W.danger and W.danger(x, y) or 0 end
	W.shared.jlog = function(...) W.logs[#W.logs + 1] = table.concat({...}, " ", 1, 3) end
	local dodger, hazard = require_asset("assets.dc_dodger"), require_asset("assets.dc_hazard")
	dodger.can_cast_at = function() return true end
	dodger.lethal_impact = function() end
	dodger.oracle_lethal = function() return W.doomed == true end
	hazard.finale_channel_unsafe = function() return false end
	hazard.wheel_unresolved = function() return false end
	local ids = 0
	function W.add(o)
		ids = ids + 1
		o.id, o.x, o.y, o.max, o.mods, o.abs, o.mana = ids, o.x or 0, o.y or 0, o.max or 1000, o.mods or {}, {}, o.mana or 900
		o.hp = o.hp or o.max
		W.all[#W.all + 1] = o
		if o.hero and not o.illusion then W.heroes[#W.heroes + 1] = o end
		return o
	end
	W.hero = W.add({name = "npc_dota_hero_" .. key, hero = true, team = 2, mine = true})
	function W.ally(o) o.name, o.hero, o.team = o.name or "npc_dota_hero_axe", true, 2 return W.add(o) end
	function W.foe(o) o.name, o.team = o.name or "npc_dota_giant_melee_clown", 3 return W.add(o) end
	function W.spell(name, flags, cost, range, values, owner)
		ids = ids + 1
		owner = owner or W.hero
		local ab = {kind = "ability", id = ids, name = name, flags = flags, cost = cost, range = range, values = values, owner = owner}
		owner.abs[name] = ab
		return ab
	end
	function W.step(dt) W.t, W.frame = W.t + (dt or 0.2), W.frame + 1 end
	function W.act(change, idle)
		W.step()
		local units = W.fight.enemies(W.hero, vec(W.hero.x, W.hero.y), 3200)
		local ctx = W.fight.context(W.hero, units, units[1], "dc_selfplay", false, units)
		for k, v in pairs(change or {}) do ctx[k] = v end
		local before = #W.orders
		if idle then W.fight.support_idle(W.hero, ctx) else W.fight.hero_brain_step(W.hero, ctx) end
		return W.orders[before + 1], ctx
	end
	function W.tick(dt)
		W.step(dt)
		local before = #W.orders
		W.fight.micro_summons_tick(W.hero, "dc_selfplay", false, W.shared.danger_at, false, nil, W.allow)
		return W.orders[before + 1], #W.orders - before
	end
	function W.logged(text)
		for _, line in ipairs(W.logs) do if line:find(text, 1, true) then return true end end
		return false
	end
	return W
end

local failed = {}
local function check(name, fn)
	local ok, err = xpcall(fn, debug.traceback)
	if not ok then failed[#failed + 1] = name .. ": " .. tostring(err) end
end

local function kit(W, owner)
	return W.spell("dazzle_shallow_grave", UNIT, 150, 900, nil, owner), W.spell("dazzle_shadow_wave_dc", UNIT, 100, 800, {damage = 100, damage_radius = 185, bounce_radius = 475}, owner),
		W.spell("dazzle_poison_touch", UNIT, 100, 700, nil, owner)
end
local function projected(o)
	o = o or {}
	local W = world("dazzle")
	kit(W)
	local np = W.spell("dazzle_nothl_projection_dc", POINT, 100, 450)
	np.cd = 50
	W.hero.mods.modifier_dazzle_nothl_projection_body_invisible_dc = true
	W.soul = W.add({name = W.hero.name, hero = true, illusion = o.illusion ~= false, mine = o.mine ~= false, team = 2, x = 2000})
	if o.marked ~= false then W.soul.mods.modifier_dazzle_nothl_projection_soul_debuff = true end
	W.soul.grave, W.soul.wave, W.soul.touch = kit(W, W.soul)
	W.fight.nothl = {idx = W.hero.id, at = W.t, ab = np}
	return W
end
local CAST = function(W) return W.env.Enum.UnitOrder.DOTA_UNIT_ORDER_CAST_TARGET end

check("the soul saves, heals, poisons and attacks", function()
	for _, illusion in ipairs({true, false}) do
		local W = projected({illusion = illusion})
		local foe = W.foe({x = 2300})
		local ally = W.ally({x = 2200, hp = 200})
		local o = W.tick()
		assert(o and o.kind == CAST(W) and o.name == "dazzle_shallow_grave" and o.at == ally and o.who == W.soul, "no Grave on the ally")
		assert(W.logged("nothl_act dazzle_shallow_grave"), "the cast is not reported")
		W.soul.grave.cd, ally.mods.modifier_dazzle_shallow_grave = 60, true
		assert(W.tick(0.1) == nil, "an order over the cast point")
		o = W.tick(0.7)
		assert(o and o.name == "dazzle_shadow_wave_dc" and o.at == ally and o.who == W.soul, "no heal")
		W.soul.wave.cd, ally.hp = 10, 1000
		o = W.tick(0.7)
		assert(o and o.name == "dazzle_poison_touch" and o.at == foe and o.who == W.soul, "no Poison Touch")
		W.soul.touch.cd = 10
		o = W.tick(0.7)
		assert(o and o.kind == "attack" and o.at == foe and o.who == W.soul, "no attack")
		for _, sent in ipairs(W.orders) do assert(sent.who == W.soul, "an order for the body") end
	end
end)

check("the soul attacks what is in range before a far boss", function()
	local W = projected()
	W.soul.grave.cd, W.soul.wave.cd, W.soul.touch.cd = 9, 9, 9
	W.foe({x = 3200, boss = true})
	local near = W.foe({x = 2300})
	assert(W.tick().at == near)
	near.states = {[W.env.Enum.ModifierState.MODIFIER_STATE_ATTACK_IMMUNE] = true}
	assert(W.tick(0.5).at.boss, "nothing near can be attacked")
	near.dead = true
	assert(W.tick(0.5).at.boss, "nothing near: the usual choice")
end)

check("an unknown or uncontrolled soul gets no spells", function()
	local W = projected({mine = false})
	W.foe({x = 2300})
	W.ally({x = 2200, hp = 200})
	assert(W.tick() == nil, "not ours to order")
	W = projected({marked = false, illusion = false})
	W.foe({x = 2300})
	W.ally({x = 2200, hp = 200})
	assert(W.tick() == nil, "an unmarked unit")
	W = projected({marked = false})
	W.ally({x = 2200, hp = 200})
	W.foe({x = 2300})
	assert(W.tick().who == W.soul, "a single controlled copy is the soul")
	W = projected({marked = false})
	W.ally({x = 2200, hp = 200})
	W.foe({x = 2300})
	W.add({name = W.hero.name, hero = true, illusion = true, mine = true, team = 2, x = 2000})
	local o = W.tick()
	assert(not (o and o.name), "two copies: no guess")
	W = projected()
	W.ally({x = 2200, hp = 200})
	W.foe({x = 2300})
	W.soul.stunned = true
	W.fight.summon_ui.enable = {Get = function() return false end}
	assert(W.tick() == nil, "a stunned soul")
	W.soul.stunned, W.allow = false, function(ab) return ab.name ~= "dazzle_shallow_grave" end
	assert(W.tick().name ~= "dazzle_shallow_grave", "a spell switched off by the player")
	W = projected()
	W.hero.mods = {}
	W.ally({x = 2200, hp = 200})
	W.foe({x = 2300})
	local last = W.tick()
	assert(not (last and last.name), "the projection is over")
	W = projected()
	assert(W.fight.nothl_on(W.hero), "projecting")
	W.step()
	W.hero.mods = {modifier_item_dark_carnival_relic_nothl_sigil = true}
	assert(not W.fight.nothl_on(W.hero), "the relic alone is not a projection")
end)

check("the body in danger still comes first", function()
	local W = projected()
	W.ally({x = 2200, hp = 100})
	W.foe({x = 2300})
	W.hero.hp = 300
	local o = W.tick()
	assert(o.name == "dazzle_shallow_grave" and o.at == W.hero and o.who == W.soul)
	W = projected()
	local ally = W.ally({x = 2200, hp = 100})
	W.foe({x = 2300})
	W.hero.hp, W.hero.states = 300, {[W.env.Enum.ModifierState.MODIFIER_STATE_INVULNERABLE] = true}
	o = W.tick()
	assert(o.name == "dazzle_shallow_grave" and o.at == ally, "a body that cannot be hurt needs no rescue")
end)

check("Poison Touch goes to the enemy that attacks a hurt ally", function()
	local W = world("dazzle")
	local _, wave = kit(W)
	wave.cd = 10
	W.foe({x = 200}) W.foe({x = 230}) W.foe({x = 260})
	local bully = W.foe({x = -400})
	local ally = W.ally({x = -650, hp = 550})
	local o = W.act()
	assert(o and o.name == "dazzle_poison_touch" and o.at ~= bully, "control: the usual target")
	W.step(3)
	bully.victim = ally
	o = W.act()
	assert(o and o.at == bully, "no peel")
end)

check("mana for Shallow Grave is kept while an ally is in danger", function()
	local function poison(change)
		local W = world("dazzle")
		local grave, wave = kit(W)
		wave.cd = 10
		W.hero.mana = 240
		W.foe({x = 300})
		local ally = W.ally({x = 330, hp = 450})
		if change then change(W, grave, ally) end
		local o, ctx = W.act()
		return o and o.name, W, ctx
	end
	local held, world_held, held_ctx = poison()
	assert(held == nil, "Grave can no longer be paid for")
	local touch = world_held.hero.abs.dazzle_poison_touch
	assert(not world_held.fight.cast_spell(touch, held_ctx), "the common spell loop must keep the mana too")
	held_ctx.rejected = nil
	assert(world_held.fight.cast_spell(touch, held_ctx), "control: the common spell loop can cast it")
	assert(poison(function(W) W.hero.mana = 400 end) == "dazzle_poison_touch", "enough mana for both")
	local _, W, ctx = poison(function(W, _, ally)
		W.hero.abs.dazzle_shadow_wave_dc.cd, ally.x = 0, 850
		W.foe({x = 830})
		W.ally({x = 200, hp = 600})
	end)
	assert(ctx.rejected and ctx.rejected[W.hero.abs.dazzle_poison_touch], "a heal for one ally does not lift the hold for another")
	assert(poison(function(_, grave) grave.cd = 20 end) == "dazzle_poison_touch", "Grave is far from ready")
	assert(poison(function(_, _, ally) ally.hp = 900 end) == "dazzle_poison_touch", "nobody is in danger")
	assert(poison(function(_, _, ally) ally.x = -800 end) == "dazzle_poison_touch", "no pressure on the ally")
	assert(poison(function(W) W.hero.regen = 60 end) == "dazzle_poison_touch", "regeneration covers the gap")
	assert(poison(function(_, _, ally) ally.mods.modifier_dazzle_shallow_grave = true end) == "dazzle_poison_touch", "the ally is already safe")
	assert(poison(function(W) W.hero.abs.dazzle_shadow_wave_dc.cd = 0 end) == "dazzle_shadow_wave_dc", "the heal is exempt")
end)

check("Purifying Flames without cover only on a calm ally that survives them", function()
	local function flames(change, hit)
		local W = world("oracle")
		W.spell("oracle_purifying_flames_dc", UNIT, 80, 850, {damage = 200})
		W.edict = W.spell("oracle_fates_edict_dc", UNIT, 50, 700)
		W.edict.cd = 8
		W.friend = W.ally({x = 300, hp = 400})
		if change then change(W) end
		for i = 1, 12 do
			if hit and i == hit then W.friend.hp = W.friend.hp - 30 end
			local o = W.act(nil, true)
			if o then return o, i, W end
		end
	end
	local o, i, W = flames()
	assert(o and o.name == "oracle_purifying_flames_dc" and o.at == W.friend and i >= 7, "no heal between fights, or too early")
	assert(W.logged("flames_calm"), "the heal is not reported")
	assert(not flames(function(w) w.friend.hp = 260 end), "the first hit would leave too little")
	assert(not flames(function(w) w.friend.hp = 520 end), "not hurt enough")
	assert(not flames(function(w) w.edict.cd = 2 end), "Fate's Edict is almost ready")
	assert(not flames(nil, 6), "the ally was just hit")
	assert(not flames(function(w)
		local act = w.act
		w.act = function(...) w.friend.hp = w.friend.hp - 5 return act(...) end
	end), "a slow burn is damage as well")
	assert(not flames(function(w) w.foe({x = 1000}) w.hero.x = -3000 w.friend.x = -2300 w.all[#w.all].x = -1600 end), "an enemy near the ally")
	assert(not flames(function(w) w.danger = function(x) return x > 200 and 1 or 0 end end), "the ally stands in danger")
	assert(not flames(function(w) w.doomed = true end), "a lethal hit is coming")
	assert(not flames(function(w) w.hero.hp, w.friend.hp = 400, 1000 end), "never on ourselves")
end)

check("Frostbite roots the enemy that attacks a hurt ally", function()
	local W = world("crystal_maiden")
	local frost = W.spell("crystal_maiden_frostbite_dc", UNIT, 100, 600, nil)
	W.spell("crystal_maiden_crystal_nova_dc", POINT, 100, 700, {radius = 425})
	W.foe({x = 300}) W.foe({x = 340}) W.foe({x = 380})
	local bully = W.foe({x = -400})
	local ally = W.ally({x = -500, hp = 400})
	local o = W.act()
	assert(o and o.at ~= bully, "control: the usual spell")
	W.step(3)
	bully.victim = ally
	o = W.act()
	assert(o and o.name == frost.name and o.at == bully, "no peel")
	W.step(3)
	assert(W.act({breakout = true}) == nil, "breaking out of a pack is not the time to help")
	W.step(3)
	bully.mods.modifier_crystal_maiden_frostbite_dc = true
	o = W.act()
	assert(o and o.at ~= bully, "already rooted")
	W.step(3)
	bully.mods = {modifier_dark_carnival_elite_shell_counterspell = true}
	o = W.act()
	assert(o and o.at ~= bully, "a reflecting shell must not stop the other spells")
	frost.flags = POINT
	bully.mods = {}
	W.step(3)
	o = W.act()
	assert(o.name == frost.name and o.at.x < 0, "the aimed version goes the same way")
end)

check("Freezing Field waits for a big enemy that is leaving", function()
	local function field(speed, change)
		local W = world("crystal_maiden")
		W.spell("crystal_maiden_freezing_field_dc", NO_TARGET | CHANNEL, 200, 0, {radius = 810})
		local boss = W.foe({x = 500 - speed * 1.2, boss = true, max = 9000})
		if change then change(W) end
		W.act({hp = 0.1})
		for _ = 1, 6 do
			boss.x = boss.x + speed * 0.2
			W.act({hp = 0.1})
		end
		boss.x = boss.x + speed * 0.2
		return W.act({hp = 0.9}), W
	end
	local o = field(0)
	assert(o and o.name == "crystal_maiden_freezing_field_dc", "a boss that stays")
	local gone, W = field(230)
	assert(not gone and W.logged("field_hold"), "a boss that walks out")
	assert(field(230, function(w) for i = 1, 5 do w.foe({x = 100 * i, y = 100}) end end), "a crowd is enough")
	assert(field(230, function(w) w.hero.mods.modifier_item_ultimate_scepter = true end), "with the scepter the field follows")
end)

check("Blinding Light pushes enemies off us and off a hurt ally first", function()
	local function light(place, ctx, change)
		local W = world("keeper_of_the_light")
		W.spell("keeper_of_the_light_blinding_light", POINT, 100, 600, {radius = 500})
		W.spell("keeper_of_the_light_chakra_magic_dc", UNIT, 50, 900, {mana_restore = 200})
		W.hero.mana = 300
		W.friend = W.ally({x = 550, mana = 100})
		for _, x in ipairs(place) do W.foe({x = x}) end
		if change then change(W) end
		local o = W.act(ctx)
		return o.name:find("blinding", 1, true) and o.at.x or nil
	end
	assert(light({-200, 150}) == 0, "two enemies on us")
	assert(not light({-200}), "one enemy and we are fine")
	assert(light({-200}, {kiting = true}) == 0 and light({-200}, {trapped = true}) == 0 and light({-200}, {hp = 0.5}) == 0, "one enemy and we are in trouble")
	assert(not light({-350}, {kiting = true}), "not in contact")
	assert(light({700, 800}, nil, function(W) W.friend.hp = 500 end) == 550, "two enemies on a hurt ally")
	assert(not light({700, 800}), "a healthy ally")
	assert(light({700}, nil, function(W) W.friend.hp = 350 end) == 550 and not light({700}, nil, function(W) W.friend.hp = 500 end), "one enemy on a dying ally only")
	assert(not light({-200, 150}, nil, function(W)
		W.friend.hp = 500
		W.hero.mods.modifier_item_dark_carnival_relic_sanctified_shroud = true
	end), "the shroud keeps its own rule")
	assert(not light({-200, 150}, {dodge_only = true}), "not in the middle of a dodge")
end)

assert(#failed == 0, table.concat(failed, "\n"))
print("combo support OK")
