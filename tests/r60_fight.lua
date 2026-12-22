local f = assert(io.open(assert(arg[1]), "rb"))
local src = f:read("a"):gsub("\r\n", "\n")
f:close()
local function cut(first, last, from)
	local i = assert(src:find(first, from or 1, true), first)
	local j = assert(src:find(last, i + #first, true), last)
	return src:sub(i, j - 1), j
end
local failed = {}
local function check(name, fn)
	local ok, err = pcall(fn)
	if not ok then failed[#failed + 1] = name .. ": " .. tostring(err) end
end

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

local bits = {HIDDEN = 1, PASSIVE = 2, NO_TARGET = 4, UNIT = 8, POINT = 16, CHANNEL = 128}

local function world(key, language)
	local W = {t = 100, clock = 50, frame = 1, orders = {}, units = {}, picked = {}, heroes = {}, enabled = true}
	local hero = {name = "npc_dota_hero_" .. key, x = 0, y = 0, hp = 2000, max = 2000, mana = 900, team = 2, hero = true, id = 1, mods = {}, relics = {}, abs = {}, range = 600}
	W.hero, W.heroes[1] = hero, hero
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
	enum.AbilityBehavior = {DOTA_ABILITY_BEHAVIOR_NO_TARGET = 4, DOTA_ABILITY_BEHAVIOR_UNIT_TARGET = 8, DOTA_ABILITY_BEHAVIOR_POINT = 16,
		DOTA_ABILITY_BEHAVIOR_CHANNELLED = 128, DOTA_ABILITY_BEHAVIOR_PASSIVE = 2, DOTA_ABILITY_BEHAVIOR_HIDDEN = 1}
	local function widget(name, default, list)
		local w = api({name = name, default = default, list = list})
		function w.Get(_, id)
			if id == "sniper" or name == "Assassinate Captains" then return W.enabled end
			if id then return W.picked[id] == true end
			return default
		end
		return w
	end
	W.menu = {}
	local function group(page, name)
		return api({page = page, name = name,
			Switch = function(_, id, default) W.menu[id] = widget(id, default) return W.menu[id] end,
			MultiSelect = function(_, id, list) W.menu[id] = widget(id, nil, list) return W.menu[id] end,
			ForceLocalization = function(_, text) W.menu["group:" .. name] = text end})
	end
	local function order(kind, ab, at) if W.refuse then return false end W.orders[#W.orders + 1] = {kind = kind, name = ab.name, at = at} return true end
	local env = {
		Enum = enum, Vector = vec, Log = false, Color = function() return {} end, Render = api({}), Input = api({}),
		os = setmetatable({clock = function() return W.clock end}, {__index = os}),
		Menu = api({Create = function(_, _, _, page, name) return group(page, name) end,
			Find = function(_, _, _, _, _, id)
				if id == "Language" and language then return {List = function() return {language} end, Get = function() return 0 end} end
			end}),
		Engine = api({GetLevelNameShort = function() return "camp" end}),
		GlobalVars = api({GetFrameCount = function() return W.frame end}),
		GameRules = api({GetGameTime = function() return W.t end}),
		Heroes = api({GetLocal = function() return hero end, GetAll = function() return W.heroes end}),
		Players = api({GetLocal = function() return {} end}),
		Player = api({PrepareUnitOrders = function(_, kind) if W.refuse then return false end W.orders[#W.orders + 1] = {kind = "order", name = kind} return true end}),
		NPCs = api({GetAll = function() return W.units end}),
		Entities = api({Contains = function(n) return n ~= nil end, GetAll = function() return W.units end}),
		Entity = api({IsEntity = function(n) return n ~= nil end, IsAlive = function(n) return not n.dead end, IsNPC = function(n) return n.abs == nil and n.kind == nil or n.abs ~= nil end,
			IsAbility = function(n) return n.kind == "ability" end, IsDormant = function() return false end,
			GetHealth = function(n) return n.hp end, GetMaxHealth = function(n) return n.max end, GetIndex = function(n) return n.id end,
			GetAbsOrigin = function(n) return vec(n.x, n.y) end, GetTeamNum = function(n) return n.team end,
			IsSameTeam = function(a, b) return a.team == b.team end}),
		Modifier = api({GetName = function(m) return m end}),
		NPC = api({GetUnitName = function(n) return n.name end, IsHero = function(n) return n.hero == true end,
			IsBoss = function(n) return n.boss == true end, IsAncient = function(n) return n.ancient == true end, IsVisible = function() return true end,
			IsConsideredHero = function(n) return n.considered == true end,
			HasModifier = function(n, m) return n.mods ~= nil and n.mods[m] == true end,
			GetModifiers = function(n) local out = {} for m in pairs(n.mods or {}) do out[#out + 1] = m end return out end,
			HasState = function(n, s) return n.states ~= nil and n.states[s] == true end,
			IsStunned = function(n) return n.stunned == true end, IsSilenced = function(n) return n.silenced == true end,
			GetItem = function(n, item) return n.relics and n.relics[item] and {kind = "item", id = 900} or nil end,
			GetAbility = function(n, name) return n.abs and n.abs[name] end,
			GetAbilityByIndex = function(n, i) return n.abs and n.abs.list and n.abs.list[i + 1] end,
			GetBarriers = function(n) return n.barrier and {magic = {current = n.barrier}, all = {current = 0}, physical = {current = 0}} or {} end,
			GetMagicalArmorValue = function() return 0.25 end, GetPhysicalArmorValue = function() return 0 end,
			GetMana = function(n) return n.mana end, GetMaxMana = function() return 1000 end,
			GetAttackRange = function(n) return n.range or 150 end, GetAttackRangeBonus = function() return 0 end, GetCastRangeBonus = function() return 0 end,
			GetMinDamage = function() return 50 end, GetBonusDamage = function() return 0 end,
			IsAttacking = function(n) return n.attacking == true end, IsIllusion = function() return false end,
			GetHullRadius = function() return 24 end, GetHealthRegen = function() return 0 end}),
		Ability = api({GetName = function(a) return a.name end, GetLevel = function() return 1 end, GetManaCost = function(a) return a.cost end,
			GetCastPoint = function(a) return a.cp or 0.1 end, GetCastRange = function(a) return a.range or 0 end,
			GetBehavior = function(a) return a.flags end, IsHidden = function(a) return a.hidden == true end,
			IsCastable = function(a, mana) return mana >= a.cost and not a.cooling end, GetCooldown = function(a) return a.cooling and 5 or 0 end,
			IsActivated = function() return true end, IsUltimate = function() return false end, GetDamage = function() return 0 end,
			GetLevelSpecialValueFor = function(a, k) return a.values and a.values[k] or 0 end,
			CastPosition = function(a, p) return order("point", a, p) end, CastNoTarget = function(a) return order("self", a) end,
			CastTarget = function(a, n) return order("unit", a, n) end}),
	}
	env._G = env
	setmetatable(env, {__index = _G})
	local head = src:sub(1, assert(src:find("local __modules = {}", 1, true)) - 1)
	local require_asset, wrap = assert(load(head .. "\nreturn __require, __tipwrap", "pilot", "t", env))()
	W.fight, W.shared, W.dodger = require_asset("assets.dc_fight"), require_asset("assets.dc_shared"), require_asset("assets.dc_dodger")
	W.env, W.require = env, require_asset
	W.dodger.can_cast_at = function() return true end
	W.shared.danger_at = function() return W.danger or 0 end
	W.shared.globe_active = function() return false end
	W.shared.cog_wheels = function() return false end
	W.hazard = require_asset("assets.dc_hazard")
	W.hazard.finale_channel_unsafe = function() return false end
	W.hazard.wheel_unresolved = function() return false end
	function W.ability(name, flags, cost, range, values, cp)
		local ab = {kind = "ability", name = name, flags = flags, cost = cost, range = range, values = values, cp = cp, id = 500 + #(hero.abs.list or {})}
		hero.abs.list = hero.abs.list or {}
		hero.abs.list[#hero.abs.list + 1] = ab
		hero.abs[name] = ab
		return ab
	end
	function W.relic(name) hero.relics["item_dark_carnival_relic_" .. name] = true end
	function W.unit(o)
		o.id, o.team, o.mods, o.y, o.max = 10 + #W.units, 3, o.mods or {}, o.y or 0, o.max or 2000
		o.hp = o.hp or 1500
		o.name = o.name or "npc_dota_giant_melee_clown"
		if o.elite then o.mods.modifier_dark_carnival_elite = true end
		W.units[#W.units + 1] = o
		return o
	end
	function W.step(dt)
		W.t, W.clock, W.frame = W.t + (dt or 0.2), W.clock + (dt or 0.2), W.frame + 1
	end
	function W.item(name, flags, range, values)
		W.items = (W.items or 0) + 1
		return {kind = "item", name = name, flags = flags, cost = 0, range = range or 0, values = values, cp = 0, id = 700 + W.items}
	end
	function W.context(o)
		W.step(1)
		local units = W.fight.enemies(hero, vec(0, 0), 3200)
		local ctx = W.fight.context(hero, units, nil, "dc_combo", false, units)
		for k, v in pairs(o or {}) do ctx[k] = v end
		return ctx
	end
	function W.row(ctx, npc)
		for _, u in ipairs(ctx.units) do if u.npc == npc then return u end end
	end
	return W
end

local function last(W) return W.orders[#W.orders] end

check("a copied main target gives the hex to the next big one", function()
	for _, copy in ipairs({true, false}) do
		local W = world("lina")
		local a, b = W.unit({x = 300, boss = true}), W.unit({x = 400, boss = true})
		local ctx = W.context()
		ctx.focus = W.row(ctx, a)
		ctx.focus.decoy = copy
		assert(W.fight.use_item(W.item("item_sheepstick", bits.UNIT, 700), ctx) == true, "hex held")
		assert(last(W).at == (copy and b or a), "hex target")
	end
end)

check("single target items skip hidden, copied, immune and untouchable targets", function()
	for _, flag in ipairs({"decoy", "immune", "attack_only", "prio_destroy", "none"}) do
		local W = world("lina")
		local a = W.unit({x = 300, boss = true})
		local ctx = W.context()
		ctx.focus = W.row(ctx, a)
		ctx.focus[flag] = true
		local cast = W.fight.use_item(W.item("item_sheepstick", bits.UNIT, 700), ctx)
		assert(cast == (flag == "none"), flag)
	end
end)

check("a refused order is not counted as an item use", function()
	for _, row in ipairs({{"item_sheepstick", bits.UNIT, 700}, {"item_shivas_guard", bits.NO_TARGET, 0, {blast_radius = 900}}}) do
		local W = world("lina")
		for i = 1, 4 do W.unit({x = 200 + i * 20, boss = true}) end
		local ctx = W.context({big = true})
		ctx.focus = ctx.units[1]
		local item = W.item(row[1], row[2], row[3], row[4])
		W.refuse = true
		assert(W.fight.use_item(item, ctx) ~= true, row[1] .. " reported a refused order")
		W.refuse = false
		assert(W.fight.use_item(item, ctx) == true and #W.orders == 1, row[1] .. " locked after a refusal")
	end
end)

check("an item with a cast point waits while the dodge window is too short", function()
	for _, window in ipairs({0.05, 5}) do
		local W = world("lina")
		local a = W.unit({x = 300, boss = true})
		local ctx = W.context({free_window = window})
		ctx.focus = W.row(ctx, a)
		local item = W.item("item_sheepstick", bits.UNIT, 700)
		item.cp = 0.4
		assert((W.fight.use_item(item, ctx) == true) == (window == 5), "window " .. window)
	end
end)

check("midas keeps its real reach and skips units a spell cannot touch", function()
	for _, c in ipairs({{x = 600, ok = true}, {x = 700, ok = false}, {x = 500, ok = false, flag = "immune"}, {x = 500, ok = false, flag = "decoy"}}) do
		local W = world("lina")
		local a = W.unit({x = c.x})
		local ctx = W.context()
		if c.flag then W.row(ctx, a)[c.flag] = true end
		assert((W.fight.use_item(W.item("item_hand_of_midas", bits.UNIT, 600), ctx) == true) == c.ok, c.x .. " " .. tostring(c.flag))
	end
end)

check("a reserved boss item is not spent on other targets", function()
	for _, boss_fight in ipairs({true, false}) do
		local W = world("lina")
		local a = W.unit({x = 300, elite = true, hp = 1900})
		local ctx = W.context({boss_fight = boss_fight})
		ctx.boss_u = nil
		ctx.focus = W.row(ctx, a)
		ctx.focus.big = true
		ctx.focus.name = "npc_dota_giant_melee_clown"
		assert((W.fight.use_item(W.item("item_dagon", bits.UNIT, 700), ctx) == true) == not boss_fight, tostring(boss_fight))
	end
end)

check("mask of madness stays off near the end of a wave, a dodge and leaving targets", function()
	local cases = {{ok = true}, {o = {wave_left = 5}}, {o = {wave_left = 30}, ok = true}, {o = {dodge_pending = true}}, {o = {skip_solar = true}},
		{o = {last_hit = true}}, {flag = "decoy"}, {vx = 900}}
	for i, c in ipairs(cases) do
		local W = world("ursa")
		W.hero.range = 150
		for k = 1, 4 do W.unit({x = 90 + k * 10, y = k * 5, hp = 1900}) end
		local ctx = W.context(c.o)
		ctx.hp = 1
		for _, u in ipairs(ctx.units) do
			u.vx, u.vy = c.vx or 0, 0
			if c.flag then u[c.flag] = true end
		end
		assert((W.fight.can_berserk(W.hero, ctx) == true) == (c.ok == true), "case " .. i)
	end
end)

check("static charge waits out a dodge and a spotlight", function()
	for _, o in ipairs({{}, {dodge_pending = true}, {spotlight = true}}) do
		local W = world("ursa")
		W.unit({x = 100, attacking = true})
		local ctx = W.context(o)
		local cast = W.fight.use_item(W.item("item_mjollnir", bits.UNIT, 800), ctx) == true
		assert(cast == (next(o) == nil), tostring(next(o)))
	end
end)

check("the best single target weighs its neighbours against the current focus", function()
	local W = world("lina")
	local lone = W.unit({x = 300})
	for i = 1, 5 do W.unit({x = -300, y = i * 10}) end
	local ctx = W.context()
	local focus = W.row(ctx, lone)
	assert(W.fight.best_unit(0, 0, ctx.units, 900, 0, focus, false) == focus, "focus without splash")
	assert(W.fight.best_unit(0, 0, ctx.units, 900, 300, focus, false).x == -300, "splash ignored")
	focus.decoy = true
	assert(W.fight.best_unit(0, 0, {focus}, 900, 0, focus, false) == nil, "copy picked")
end)

check("areas and lines do not count hidden units and copies", function()
	for _, flag in ipairs({"decoy", "none"}) do
		local W = world("lina")
		W.unit({x = 300}) W.unit({x = 340})
		local ctx = W.context()
		for _, u in ipairs(ctx.units) do u[flag] = true end
		local _, _, _, circle = W.fight.best_circle(0, 0, ctx.units, 200, 900, 0)
		local _, _, _, line = W.fight.best_line(0, 0, ctx.units, 120, 900, 0, 0)
		local want = flag == "none" and 2 or 0
		assert((circle or 0) == want and (line or 0) == want, flag .. " " .. tostring(circle) .. " " .. tostring(line))
	end
end)

check("a line shot is never aimed past its length", function()
	local W = world("lina")
	W.unit({x = 640})
	W.unit({x = 200})
	local ctx = W.context()
	local x, y = W.fight.best_line(0, 0, ctx.units, 120, 600, 0, 0)
	assert(x and math.sqrt(x * x + y * y) <= 600.5, "aim " .. tostring(x))
end)

check("a dodge may use walking boots without a distant target", function()
	for _, dodging in ipairs({true, false}) do
		local W = world("lina")
		local a = W.unit({x = 200})
		local ctx = W.context({dodge_only = dodging})
		ctx.focus = W.row(ctx, a)
		assert((W.fight.use_item(W.item("item_phase_boots", bits.NO_TARGET), ctx) == true) == dodging, tostring(dodging))
	end
end)

check("a refused stop order does not delay the next attempt", function()
	local W = world("snapfire")
	W.env.NPC.IsChannellingAbility = function() return true end
	W.refuse = true
	W.step(1)
	assert(W.fight.check_channel_stop(W.hero, "dc_combo", false, function() return 1 end) ~= true, "refusal reported as a stop")
	W.refuse = false
	assert(W.fight.check_channel_stop(W.hero, "dc_combo", false, function() return 1 end) == true and #W.orders == 1, "second try")
end)

check("marks and transformations stay out of the generic spell list", function()
	local W = world("lina")
	for _, name in ipairs({"kunkka_x_marks_the_spot", "techies_suicide_launch", "monkey_king_tree_dance", "test_nova"}) do
		W.ability(name, bits.NO_TARGET, 0, 0, {radius = 900})
	end
	local out = W.fight.hero_spells(W.hero)
	assert(#out == 1 and out[1].name == "test_nova", "listed " .. #out)
end)

check("grapple and saws are described by how they are aimed", function()
	local W = world("marci")
	local grab = W.fight.spell_info(W.ability("marci_grapple", bits.UNIT, 0))
	assert(grab and grab.kind == "unit" and grab.range == 175, "grapple")
	local saw = W.fight.spell_info(W.ability("shredder_chakram", bits.POINT, 0))
	assert(saw and saw.kind == "ground" and saw.radius >= 200 and saw.range == 1200, "saw")
	local nova = W.fight.spell_info(W.ability("test_nova", bits.NO_TARGET, 0, 0, {radius = 900}))
	assert(nova and nova.kind == "around" and nova.radius == 900, "nova")
end)

check("health history marks when a unit was first seen", function()
	local W = world("lina")
	local track = {}
	W.fight.sample_health(track, 900, 1000, 10)
	W.fight.sample_health(track, 800, 1000, 10.3)
	assert(track.hp_observed == 10 and track.hp_rate > 0, "first sight")
	W.fight.sample_health(track, 700, 1000, 13)
	assert(track.hp_observed == 13 and track.hp_rate == 0, "seen again")
end)

check("item memory is dropped with the rest of the fight state", function()
	local W = world("ursa")
	W.fight._receipts.a, W.shared.static_watch, W.shared.static_hits = {}, 500, {{}}
	W.fight.forget()
	assert(next(W.fight._receipts) == nil and W.shared.static_watch == nil and W.shared.static_hits == nil)
end)

assert(#failed == 0, "\n" .. table.concat(failed, "\n"))
print("item targeting, order refusals, target filters and fight memory OK")
