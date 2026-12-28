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
	local W = {t = 100, clock = 50, frame = 1, orders = {}, units = {}, picked = {}, enabled = true}
	local hero = {name = "npc_dota_hero_" .. key, x = 0, y = 0, hp = 2000, max = 2000, mana = 900, team = 2, hero = true, id = 1, mods = {}, relics = {}, abs = {}, range = 600}
	W.hero = hero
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
	local function order(kind, ab, at) W.orders[#W.orders + 1] = {kind = kind, name = ab.name, at = at} return true end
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
		Heroes = api({GetLocal = function() return hero end, GetAll = function() return {hero} end}),
		Players = api({GetLocal = function() return {} end}),
		Player = api({PrepareUnitOrders = function(_, kind) W.orders[#W.orders + 1] = {kind = "order", name = kind} return true end}),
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
		o.name = o.name or "npc_dota_giant_melee_clown"
		if o.elite then o.mods.modifier_dark_carnival_elite = true end
		W.units[#W.units + 1] = o
		return o
	end
	function W.step(dt)
		W.t, W.clock, W.frame = W.t + (dt or 0.2), W.clock + (dt or 0.2), W.frame + 1
	end
	function W.context(tag, dodge)
		W.step()
		local units = W.fight.enemies(hero, vec(0, 0), 3200)
		local valid = {}
		for _, u in ipairs(units) do if not u.attack_only then valid[#valid + 1] = u end end
		local ctx = W.fight.context(hero, valid, valid[1], tag, false, units)
		if dodge then ctx.dodge_only, ctx.kiting = true, true end
		return ctx
	end
	local mods = {}
	env.__modules, env.__require, env.__tipwrap = mods, require_asset, wrap
	assert(load((cut('__modules[#__modules + 1] = {"sniper", (function()', "\nend)()}")) .. "\nend)()}", "manual_finisher", "t", env))()
	W.module = mods[1][2]
	function W.tick(dt)
		local before = #W.orders
		W.step(dt)
		W.module.OnUpdate()
		return W.orders[before + 1], #W.orders - before
	end
	return W
end

local ward = "npc_dota_pugna_nether_ward"
local function guarded(key, hp, d)
	local W = world(key)
	W.hero.hp = hp
	W.unit({x = 500, hp = 2000})
	W.ward = W.unit({name = ward, x = d or 400, hp = 16, max = 16})
	return W
end

check("combo spell stays silent when the ward answer would kill", function()
	for _, tag in ipairs({"dc_combo", "dc_sniper", "dc_selfplay"}) do
		local W = guarded("lina", 190)
		local nova = W.ability("test_nova", bits.NO_TARGET, 150, 0, {radius = 900})
		assert(W.fight.cast_spell(nova, W.context(tag)) ~= true and #W.orders == 0, tag .. " cast_spell")
		assert(W.fight.cast_window(nova, W.context(tag)) == false, tag .. " cast_window")
	end
end)

check("combo spell goes out when the answer is survivable, dead, far or free", function()
	local cases = {{hp = 1200}, {hp = 190, dead = true}, {hp = 190, far = 1500}, {hp = 190, cost = 0}}
	for i, c in ipairs(cases) do
		local W = guarded("lina", c.hp, c.far)
		W.ward.dead = c.dead
		local nova = W.ability("test_nova", bits.NO_TARGET, c.cost or 150, 0, {radius = 900})
		assert(W.fight.cast_window(nova, W.context("dc_combo")) == true, "window case " .. i)
		assert(W.fight.cast_spell(nova, W.context("dc_combo")) == true and #W.orders == 1, "spell case " .. i)
	end
end)

check("hero rotation in combo respects a lethal ward answer", function()
	for _, hp in ipairs({190, 1400}) do
		local W = guarded("windrunner", hp)
		W.ability("windrunner_windrun", bits.NO_TARGET, 150)
		local cast = W.fight.hero_brain_step(W.hero, W.context("dc_combo"))
		assert(cast == (hp == 1400), "rotation at " .. hp)
	end
end)

local function dodge_pass(name, hp, d, cost)
	local W = guarded("mirana", hp, d)
	W.ability(name, bits.NO_TARGET, cost or 100, 0, {radius = 900})
	local on, off = {Get = function() return true end}, {Get = function() return false end}
	W.shared.dc_brain_only_ui = off
	local env = setmetatable({fight = W.fight, ui = {items = off, fight = on}, spell_user_enabled = function() return true end,
		allowed_item = function() return true end, has_flag = function(v, b) return v & b ~= 0 end, NO_TARGET = bits.NO_TARGET,
		IMMEDIATE = 2048, log = function() end}, {__index = W.env})
	local body = cut("function fight.defensive_pass(hero, ctx)", "function PILOT.cog_hit(")
	assert(load(body, "defensive_pass", "t", env))()
	W.hero.abs[name].cp = 0
	W.fight.defensive_pass(W.hero, W.context("dc_selfplay", true))
	return #W.orders
end

check("dodging near the ward keeps damage buffs back", function()
	assert(dodge_pass("mirana_celestial_quiver", 1900) == 0, "quiver near ward")
	assert(dodge_pass("mirana_celestial_quiver", 1900, 1500) == 1, "quiver far from ward")
	assert(dodge_pass("test_nova", 1900) == 1, "defence near ward")
	assert(dodge_pass("test_nova", 160) == 0, "lethal defence near ward")
	assert(dodge_pass("mirana_celestial_quiver", 1900, nil, 0) == 1, "free buff near ward")
end)

check("every dodge gate holds the three expendable buffs", function()
	for _, name in ipairs({"gyrocopter_flak_cannon", "mirana_celestial_quiver_dc", "snapfire_lil_shredder"}) do
		local W = guarded("snapfire", 1900)
		local ab = W.ability(name, bits.NO_TARGET, 100, 0, {radius = 900})
		assert(W.fight.cast_window(ab, W.context("dc_selfplay", true)) == false, name)
		W.ward.dead = true
		assert(W.fight.cast_window(ab, W.context("dc_selfplay", true)) == true, name .. " without a ward")
	end
end)

local function sniper(o)
	local W = world("sniper")
	W.relic("training_scope")
	W.ability("sniper_assassinate", bits.UNIT, 100, 3000, {damage = 600, projectile_speed = 2500}, 2)
	W.target = W.unit(o)
	return W
end

check("Assassinate accepts a captain known only by its elite marker", function()
	local W = sniper({x = 1500, hp = 300, elite = true})
	local o, n = W.tick()
	assert(o and n == 1 and o.name == "sniper_assassinate" and o.at == W.target, "no shot at the captain")
end)

check("Assassinate keeps its old captains and skips the rest", function()
	assert(sniper({x = 1500, hp = 300, considered = true}).tick(), "considered hero")
	assert(sniper({x = 1500, hp = 300, name = "npc_dota_clown_captain"}).tick(), "named captain")
	assert(sniper({x = 1500, hp = 300, name = "npc_dota_clown_captain", ancient = true}).tick(), "named captain with the ancient flag")
	assert(sniper({x = 1500, hp = 300, ancient = true}).tick() == nil, "nameless ancient")
	for _, o in ipairs({{x = 1500, hp = 300}, {x = 1500, hp = 300, elite = true, boss = true}, {x = 1500, hp = 1200, elite = true},
		{x = 1500, hp = 300, elite = true, name = "npc_dota_test_automaton"}}) do
		assert(sniper(o).tick() == nil, "unwanted shot")
	end
	local W = sniper({x = 1500, hp = 300, considered = true})
	W.enabled = false
	assert(W.tick() == nil, "switch off")
end)

local function bot_sniper(o)
	local W = world("sniper")
	W.hero.hp = o.hp or 2000
	W.danger = o.danger
	if o.relic then W.relic(o.relic) end
	W.ability("sniper_assassinate_dc", bits.UNIT, 100, 3000, {damage = o.damage or 400, projectile_speed = 2500}, 2)
	W.ability("sniper_take_aim_dc", bits.NO_TARGET, 50, 0, {active_attack_range_bonus = 300})
	for _, u in ipairs(o) do W.unit(u) end
	local ok = W.fight.hero_brain_step(W.hero, W.context("dc_selfplay"), W.fight.spell_ok or function(ab) return W.fight.spell_on(ab.name) end)
	return ok and W.orders[1].name or nil, W
end

check("Sniper fires Assassinate without Training Scope when it is safe and worth the aim", function()
	local shot, W = bot_sniper({{x = 1500, hp = 1800, elite = true}})
	assert(shot == "sniper_assassinate_dc", "healthy elite out of attack range: " .. tostring(shot))
	assert(W.orders[1].at == W.units[1], "wrong target")
	assert(bot_sniper({{x = 1500, hp = 1800}}) ~= "sniper_assassinate_dc", "wasted on a creep")
	assert(bot_sniper({hp = 1200, {x = 1500, hp = 1800, elite = true}}) ~= "sniper_assassinate_dc", "aimed while hurt")
	assert(bot_sniper({danger = 1, {x = 1500, hp = 1800, elite = true}}) ~= "sniper_assassinate_dc", "aimed in danger")
	assert(bot_sniper({{x = 1500, hp = 1800, elite = true}, {x = 300, hp = 900}}) ~= "sniper_assassinate_dc", "aimed with an enemy close")
	assert(bot_sniper({damage = 20, {x = 1500, hp = 1800, elite = true}, {x = 550, hp = 900}}) ~= "sniper_assassinate_dc", "aim costs more than the attacks")
	assert(bot_sniper({relic = "training_scope", {x = 1500, hp = 1800, elite = true}}) ~= "sniper_assassinate_dc", "Training Scope keeps the shot for a kill")
	assert(bot_sniper({relic = "training_scope", {x = 1500, hp = 300, elite = true}}) == "sniper_assassinate_dc", "Training Scope kill")
end)

check("Training Scope: the shot is kept for captains", function()
	local function shot(o)
		local W = world("sniper")
		W.hero.hp = o.hp or 2000
		W.relic("training_scope")
		W.ability("sniper_assassinate_dc", bits.UNIT, 100, 3000, {damage = 400, projectile_speed = 2500}, o.cp or 2)
		W.env.NPC.GetMinDamage = function() return 300 end
		for _, u in ipairs(o) do W.unit(u) end
		local ctx = W.context("dc_selfplay")
		ctx.stage_test = function(npc) return npc.boss == true end
		for _, u in ipairs(ctx.units) do
			if u.npc == W.units[1] then
				ctx.focus = u
				if o.rate then u.track = {npc = u.npc, hp_t = W.t, hp_seen = u.npc.hp, hp_rate = o.rate} end
			end
		end
		W.fight.sniper_autocast(W.hero, ctx)
		return W.orders[1] and W.orders[1].at, W
	end
	local function boss(x) return {x = x, hp = 20000, max = 20000, boss = true, name = "npc_dota_boss_test"} end
	assert(shot({boss(550)}) == nil, "a boss in attack range is better attacked")
	local at, W = shot({boss(1500)})
	assert(at == W.units[1], "a boss out of attack range is still shot")
	assert(shot({hp = 1000, boss(1500)}) == nil, "boss while hurt")
	assert(shot({boss(1500), {x = 1200, hp = 1900, elite = true}}) == nil, "a captain nearby keeps the shot")
	at, W = shot({boss(1500), {x = 1200, hp = 300, elite = true}})
	assert(at == W.units[2], "captain finish comes first")
	at, W = shot({rate = 150, {x = 550, hp = 300, elite = true}})
	assert(at == W.units[1], "own attacks do not block the finish")
	at, W = shot({cp = 0.5, boss(550)})
	assert(at == W.units[1], "a quick aim pays on a boss in attack range")
	at, W = shot({cp = 0.5, {x = 1200, hp = 1900, elite = true}})
	assert(at == W.units[1], "a quick aim is used on a healthy captain")
	assert(shot({cp = 0.5, boss(1500), {x = 1200, hp = 900, elite = true}}) == nil, "kept while a captain is nearly dead")
	assert(shot({rate = 5000, {x = 550, hp = 300, elite = true}}) == nil, "allies will kill it first")
end)

check("Sniper keeps aiming at a healthy elite and stops when the target is gone", function()
	local _, W = bot_sniper({{x = 1500, hp = 1800, elite = true}})
	local ult = W.hero.abs.sniper_assassinate_dc
	W.env.Ability.IsInAbilityPhase = function(a) return a == ult end
	W.step(0.2)
	assert(W.fight.sniper_recheck(W.hero, W.t, "dc_selfplay") == false, "dropped a good shot")
	W.units[1].dead, W.units[1].hp = true, 0
	W.step(0.2)
	assert(W.fight.sniper_recheck(W.hero, W.t, "dc_selfplay") == true, "aims at a dead target")
end)

check("Sniper uses Take Aim by default when nobody is close", function()
	assert(bot_sniper({{x = 700, hp = 900}, {x = 760, y = 100, hp = 900}}) == "sniper_take_aim_dc", "no Take Aim on a pack at range")
	assert(bot_sniper({{x = 700, hp = 900}, {x = 380, hp = 900}}) ~= "sniper_take_aim_dc", "Take Aim next to a melee enemy")
	assert(bot_sniper({hp = 1200, {x = 700, hp = 900}, {x = 760, hp = 900}}) ~= "sniper_take_aim_dc", "Take Aim while hurt")
	assert(bot_sniper({danger = 1, {x = 700, hp = 900}, {x = 760, hp = 900}}) ~= "sniper_take_aim_dc", "Take Aim in danger")
end)

check("autoplay arrow goes to the killable captain, not to the pack", function()
	local W = world("mirana")
	W.relic("moonlit_fletching")
	W.ability("mirana_arrow", bits.POINT, 100, 3000, {arrow_speed = 900, arrow_range = 3000, arrow_width = 115, damage = 300, arrow_bonus_damage = 150})
	local captain = W.unit({x = 0, y = 900, hp = 100, elite = true})
	W.unit({x = 900, hp = 2000, elite = true})
	W.unit({x = 1000, hp = 2000, elite = true})
	assert(W.fight.hero_brain_step(W.hero, W.context("dc_selfplay")) == true)
	assert(W.orders[1].at.y > 800, "arrow aimed at the pack")
	W = world("mirana")
	W.relic("moonlit_fletching")
	W.ability("mirana_arrow", bits.POINT, 100, 3000, {arrow_speed = 900, arrow_range = 3000, arrow_width = 115, damage = 300, arrow_bonus_damage = 150})
	W.unit({x = 0, y = 900, hp = 1000, elite = true})
	W.unit({x = 900, hp = 2000, elite = true})
	W.unit({x = 1000, hp = 2000, elite = true})
	assert(W.fight.hero_brain_step(W.hero, W.context("dc_selfplay")) == true)
	assert(W.orders[1].at.y < 100, "healthy captain stole the arrow")
end)

check("autoplay Sharpshooter executes an elite", function()
	for _, elite in ipairs({true, false}) do
		local W = world("hoodwink")
		W.relic("squirrel_scope")
		W.ability("hoodwink_sharpshooter", bits.POINT, 100, 3000, {max_damage = 550, arrow_range = 3000, arrow_speed = 2200})
		W.unit({x = 1500, hp = 300, elite = elite or nil})
		assert(W.fight.hero_brain_step(W.hero, W.context("dc_selfplay")) == elite, "elite " .. tostring(elite))
	end
end)

check("arena counts an elite as a captain", function()
	for _, elite in ipairs({true, false}) do
		local W = world("legion_commander")
		W.ability("legion_commander_gladiators_unite", bits.POINT, 100, 500, {radius = 625, duration = 12})
		for i = 1, 4 do W.unit({x = 150 + 50 * i, y = 40 * i, hp = 1500, elite = elite and i == 4 or nil}) end
		assert(W.fight.hero_brain_step(W.hero, W.context("dc_selfplay")) == elite, "elite " .. tostring(elite))
	end
end)

check("Overwhelming Odds leans to the group with an elite", function()
	for _, side in ipairs({1, -1}) do
		local W = world("legion_commander")
		W.ability("legion_commander_overwhelming_odds", bits.POINT, 100, 1000, {radius = 300})
		for i = 1, 2 do
			W.unit({x = 100 * i, y = 600, hp = 1500, elite = side == 1 and i == 1 or nil})
			W.unit({x = 100 * i, y = -600, hp = 1500, elite = side == -1 and i == 1 or nil})
		end
		assert(W.fight.hero_brain_step(W.hero, W.context("dc_selfplay")) == true, "no cast")
		assert(W.orders[1].at.y * side > 0, "wrong group " .. side)
	end
end)

local kits = {
	axe = {x = 400, hp = 280, tough = 900, spell = "axe_culling_blade_dc", make = function(W)
		W.ability("axe_culling_blade_dc", bits.POINT, 100, 500, {captain_execute_pct = 15, damage = 200, radius = 250, leap_speed = 1050})
	end},
	windrunner = {x = 1500, hp = 200, tough = 320, relic = "behemoths_sinew", spell = "windrunner_powershot", make = function(W)
		W.ability("windrunner_powershot", bits.POINT | bits.CHANNEL, 100, 3000, {powershot_damage = 400, arrow_speed = 3000, arrow_range = 3000, arrow_width = 125})
	end},
	mirana = {x = 1500, hp = 200, tough = 400, relic = "moonlit_fletching", spell = "mirana_arrow", make = function(W)
		W.ability("mirana_arrow", bits.POINT, 100, 3000, {arrow_speed = 900, arrow_range = 3000, arrow_width = 115, damage = 300, arrow_bonus_damage = 150})
	end},
	hoodwink = {x = 1500, hp = 300, tough = 420, relic = "squirrel_scope", spell = "hoodwink_sharpshooter", make = function(W)
		W.ability("hoodwink_sharpshooter", bits.POINT, 100, 3000, {max_damage = 550, arrow_range = 3000, arrow_speed = 2200, max_charge_time = 3, misfire_time = 5, base_power = 0.2})
	end},
}
local function finisher(key, change)
	local kit = kits[key]
	local W = world(key)
	W.picked[key] = true
	if kit.relic then W.relic(kit.relic) end
	kit.make(W)
	W.target = W.unit({x = kit.x, hp = kit.hp, elite = true})
	if change then change(W, kit) end
	return W, kit
end

for key in pairs(kits) do
	check(key .. " finishes a killable captain", function()
		local W, kit = finisher(key)
		local o, n = W.tick()
		assert(o and n == 1 and o.kind == "point" and o.name == kit.spell, "no finisher")
		assert(math.abs(o.at.x - kit.x) < 60 and math.abs(o.at.y) < 1, "aimed elsewhere")
	end)
	check(key .. " holds the finisher otherwise", function()
		local st = "MODIFIER_STATE_MAGIC_IMMUNE"
		local cases = {
			["switched off"] = function(W) W.picked[key] = nil end,
			["too healthy"] = function(W, kit) W.target.hp = kit.tough end,
			["ordinary creep"] = function(W) W.target.mods = {} end,
			["boss"] = function(W) W.target.boss = true end,
			["counterspell"] = function(W) W.target.mods.modifier_dark_carnival_elite_shell_counterspell = true end,
			["barrier"] = function(W) W.target.barrier = 700 end,
			["magic immune"] = function(W) W.target.states = {[W.env.Enum.ModifierState[st]] = true} end,
			["stunned"] = function(W) W.hero.stunned = true end,
			["silenced"] = function(W) W.hero.silenced = true end,
			["autoplay"] = function(W) W.shared.sp_on = true end,
			["dodge window"] = function(W) W.shared.dodge_until = W.t + 5 end,
			["lethal ward"] = function(W) W.unit({name = ward, x = 700, y = 700, hp = 16, max = 16}) W.hero.hp, W.hero.max = 160, 200 end,
		}
		if kits[key].relic then cases["no souvenir"] = function(W) W.hero.relics = {} end end
		for name, change in pairs(cases) do
			local o = finisher(key, change).tick()
			assert(o == nil, name)
		end
	end)
end

check("arrow waits while a creep stands in front of the captain", function()
	assert(finisher("mirana", function(W) W.unit({x = 700, hp = 2000}) end).tick() == nil, "blocked arrow")
	assert(finisher("mirana", function(W) W.unit({x = 700, y = 600, hp = 2000}) end).tick(), "clear arrow")
end)

check("Powershot counts the damage lost on units in front", function()
	assert(finisher("windrunner", function(W) W.unit({x = 700, hp = 2000}) W.target.hp = 260 end).tick() == nil, "weakened shot")
	assert(finisher("windrunner", function(W) W.unit({x = 700, y = 600, hp = 2000}) W.target.hp = 260 end).tick(), "clear shot")
end)

check("the finisher releases its own Sharpshooter charge and casts nothing else", function()
	local W = finisher("hoodwink", function(W)
		W.ability("hoodwink_acorn_shot", bits.POINT, 50, 1000)
		W.ability("hoodwink_scurry", bits.NO_TARGET, 50)
		W.unit({x = 900, y = 900, hp = 2000})
		W.unit({x = 1000, y = 900, hp = 2000})
	end)
	assert(W.tick(), "no charge")
	W.ability("hoodwink_sharpshooter_release", bits.NO_TARGET, 0)
	W.hero.abs.hoodwink_sharpshooter.cooling = true
	W.hero.mods.modifier_hoodwink_sharpshooter_windup = true
	local released
	for _ = 1, 40 do
		local o = W.tick(0.1)
		if o and o.name == "hoodwink_sharpshooter_release" then released = true break end
	end
	assert(released, "charge never released")
	for _, o in ipairs(W.orders) do assert(o.name ~= "hoodwink_acorn_shot" and o.name ~= "hoodwink_scurry", "side cast " .. tostring(o.name)) end
end)

check("every finisher accepts captains known by hero status or by name", function()
	for key in pairs(kits) do
		for i, mark in ipairs({{considered = true}, {name = "npc_dota_clown_captain"}, {name = "npc_dota_clown_captain", ancient = true},
			{considered = true, boss = true}, {ancient = true}}) do
			local W, kit = finisher(key, function(W)
				W.target.mods = {}
				for k, v in pairs(mark) do W.target[k] = v end
			end)
			local o = W.tick()
			assert((o ~= nil and o.name == kit.spell) == (i <= 3), key .. " case " .. i)
		end
	end
end)

check("autoplay Culling Blade executes a captain known by hero status", function()
	for _, considered in ipairs({true, false}) do
		local W = world("axe")
		kits.axe.make(W)
		W.unit({x = 400, hp = 280, considered = considered})
		assert(W.fight.hero_brain_step(W.hero, W.context("dc_selfplay")) == considered, "considered " .. tostring(considered))
	end
end)

check("autoplay Culling Blade waits when the captain regenerates out of the kill", function()
	for _, regen in ipairs({0, 50}) do
		local W = world("axe")
		kits.axe.make(W)
		local target = W.unit({x = 400, hp = 299, elite = true})
		W.env.NPC.GetHealthRegen = function(n) return n == target and regen or 0 end
		W.fight.hero_brain_step(W.hero, W.context("dc_selfplay"))
		assert(#W.orders == (regen == 0 and 1 or 0), "regen " .. regen .. ": " .. #W.orders .. " orders")
	end
end)

local function charge(delay, change)
	local W = finisher("hoodwink")
	local ss = W.hero.abs.hoodwink_sharpshooter
	W.env.Ability.IsInAbilityPhase = function(a) return a.phase == true end
	assert(W.tick(), "no charge")
	local t0, rel, start = W.t, nil, nil
	ss.cooling = true
	for _ = 1, 100 do
		local age = W.t - t0
		ss.phase = age >= delay - 0.2 and not start
		if not start and age >= delay then
			start, ss.phase = W.t, false
			rel = W.ability("hoodwink_sharpshooter_release", bits.NO_TARGET, 0)
			W.hero.mods.modifier_hoodwink_sharpshooter_windup = true
			W.env.NPC.GetModifier = function(_, m) return m end
			W.env.Modifier.GetCreationTime = function() return start end
		end
		if start and change then change(W, W.t - start) end
		local o = W.tick(0.05)
		if o and rel and o.name == rel.name then return W.t - start end
	end
end

check("a creep walking up does not cut a captain finisher charge short", function()
	local function creep(W, age) if age >= 1 and #W.units == 1 then W.unit({x = -330, hp = 2000}) end end
	local held = charge(0.2, creep)
	assert(held and held >= 2.9, "released after " .. tostring(held))
	held = charge(0.2, function(W, age) if age >= 1 then W.hero.hp = 600 end end)
	assert(held and held < 1.3, "low health ignored " .. tostring(held))
	held = charge(0.2, function(W, age) if age >= 1 then W.danger = 1 end end)
	assert(held and held < 1.3, "danger ignored " .. tostring(held))
end)

check("autoplay Sharpshooter still releases when a creep walks up", function()
	local W = world("hoodwink")
	W.relic("squirrel_scope")
	kits.hoodwink.make(W)
	W.unit({x = 1500, hp = 400, elite = true})
	assert(W.fight.hero_brain_step(W.hero, W.context("dc_selfplay")) == true, "no charge")
	W.ability("hoodwink_sharpshooter_release", bits.NO_TARGET, 0)
	W.hero.mods.modifier_hoodwink_sharpshooter_windup = true
	W.unit({x = -330, hp = 2000})
	W.step(0.5)
	W.fight.hw_charge(W.hero, W.t, "dc_selfplay", function() return false end, W.shared.danger_at)
	assert(W.orders[#W.orders].name == "hoodwink_sharpshooter_release", "held at the creep")
end)

check("a slow cast start keeps control of the charge", function()
	for _, delay in ipairs({0.3, 0.8, 1.1}) do
		local held = charge(delay)
		assert(held and held >= 2.4 and held <= 3.3, "delay " .. delay .. " released after " .. tostring(held))
	end
end)

check("a cancelled order drops the charge", function()
	local W = finisher("hoodwink")
	W.env.Ability.IsInAbilityPhase = function() return false end
	assert(W.tick(), "no charge")
	W.target.hp = 2000
	W.tick(1.3)
	assert(W.fight.hw_charge(W.hero, W.t, "dc_sniper", function() return false end, W.shared.danger_at) == false, "still tracked")
end)

check("menu keeps every captain finisher in one list, only Sniper on, in both languages", function()
	for _, language in ipairs({"en", "ru"}) do
		local W = world("axe", language)
		local w = assert(rawget(W.menu, "Finish Captains"), "no option")
		assert(#w.list == 5 and w.list[1][1] == "sniper" and w.list[1][3] == true, "hero list")
		for i = 2, 5 do assert(kits[w.list[i][1]] and w.list[i][3] == false, w.list[i][1]) end
		assert(W.menu["Assassinate Captains"].default == true, "Sniper default changed")
		assert(W.menu["group:Captains"] == (language == "ru" and "Капитаны" or "Captains"), "title")
	end
end)

check("Sniper's saved captain switch moves into the list and stays in step", function()
	local first, last = "\tlocal before = PAGES.group(PAGES.fight, \"Sniper\")\n", "\nlocal TAG = \"dc_sniper\"\n"
	for _, on in ipairs({true, false}) do
		local shown, groups, finish = {}, {}, {value = {mirana = true}, ids = {"axe", "windrunner", "mirana", "hoodwink"}}
		local saved = {value = on, Get = function(w) return w.value end, Set = function(w, v) w.value = v end, Visible = function(_, v) shown.switch = v end}
		for _, k in ipairs({"Icon", "ForceLocalization", "ToolTip"}) do finish[k] = function() end end
		function finish.List(w) return w.ids end
		function finish.Update(w, rows) w.ids, w.value = {}, {} for i, r in ipairs(rows) do w.ids[i], w.value[r[1]] = r[1], r[3] end end
		function finish.Get(w, id) return w.value[id] == true end
		function finish.Set(w, id, v) w.value[id] = v if w.cb then w.cb(w) end end
		function finish.SetCallback(w, cb) w.cb = cb end
		groups.Sniper = {Find = function() end, Switch = function() return saved end, Visible = function(_, v) shown.group = v end}
		groups.Captains = {ForceLocalization = function() end, Find = function() return finish end}
		assert(load("do\n" .. cut(first, last), "menu", "t", setmetatable({PAGES = {group = function(_, name) return groups[name] end, brief = function() end}, ui = {}, S = {finish_tip = ""}, __tipwrap = function(v) return v end}, {__index = _G})))()
		assert(#finish.ids == 5 and finish:Get("mirana") and not finish:Get("axe"), "an older list lost its heroes")
		assert(finish:Get("sniper") == on, "saved choice lost")
		assert(shown.switch == false and shown.group == false, "the old switch is still shown")
		finish:Set("sniper", not on)
		assert(saved.value == not on, "the choice is not saved")
	end
end)

assert(#failed == 0, "\n" .. table.concat(failed, "\n"))
print("fights OK")
