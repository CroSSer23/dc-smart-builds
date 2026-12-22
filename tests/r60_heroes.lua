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
		Enum = enum, Vector = vec, Log = false, Color = function() return {} end, Render = api({}), Input = api({IsKeyDown = function() return W.rmb == true end}),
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
			GetHullRadius = function() return 24 end, GetHealthRegen = function(n) return n.regen or 0 end}),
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

local kits = {
	sniper = {x = 1500, hp = 200, tough = 400, relic = "training_scope", spell = "sniper_assassinate", make = function(W)
		W.ability("sniper_assassinate", bits.UNIT, 100, 3000, {damage = 400, projectile_speed = 2500}, 2)
	end},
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

local function manual(W)
	local run, ext = {}, {enabled = function() return true end, custom = function() return true end, dodge_ids = {}, block_orders = {}, yield_orders = {}}
	W.env.Input.IsKeyDown = function() return W.rmb == true end
	local off = {Get = function() return false end}
	local env = setmetatable({run = run, ext = ext, shared = W.shared, now = function() return W.t end, in_mode = function() return true end,
		fight = {manual_chakram = function() end}, ui = {yield_manual = off, enable = off, manual_dodge = off}, TAG = "dc_selfplay",
		ORDER = W.env.Enum.UnitOrder, SHOPKEEPER = ""}, {__index = W.env})
	assert(load((cut("function shared.player_driving(", "local function hero_restricted(")), "driving", "t", env))()
	assert(load((cut("function ext.on_order(src, data)\n", '\tif id == TAG and src == "added" then')) .. "end", "order", "t", env))()
	function W.command()
		ext.on_order("prep", {npc = W.hero, order = W.env.Enum.UnitOrder.DOTA_UNIT_ORDER_MOVE_TO_POSITION, identifier = "", queue = false})
	end
end

for key, kit in pairs(kits) do
	check(key .. " leaves the hero to the player and acts again after release", function()
		local W = finisher(key, manual)
		W.rmb = true
		for _ = 1, 12 do assert(W.tick() == nil, "cast while the button is held") end
		W.rmb = false
		local o = W.tick()
		assert(o and o.name == kit.spell, "no cast after release")

		W = finisher(key, manual)
		W.command()
		for _ = 1, 2 do assert(W.tick() == nil, "cast over a manual order") end
		W.step(0.5)
		o = W.tick()
		assert(o and o.name == kit.spell, "no cast after the manual order ended")
	end)
	if key ~= "sniper" then
		check(key .. " counts health regained before the hit", function()
			local function wounded(regen)
				return function(W)
					local need = {axe = 299, windrunner = 290, mirana = 300, hoodwink = 400}
					W.target.hp, W.target.regen = need[key], regen
				end
			end
			assert(finisher(key, wounded(0)).tick(), "control")
			assert(finisher(key, wounded(50)).tick() == nil, "cast at a target that heals out of range")
		end)
	end
end

check("Culling Blade still lands when the regained health stays under the threshold", function()
	assert(finisher("axe", function(W) W.target.hp, W.target.regen = 270, 50 end).tick(), "over-cautious")
end)

local function wind(change, opts)
	opts = opts or {}
	local W = finisher("hoodwink", function(W)
		manual(W)
		W.env.Entity.GetRotation = function() return {GetForward = function() return vec(W.face or 1, 0) end} end
		if opts.setup then opts.setup(W) end
	end)
	assert(W.tick(), "no charge")
	local start = W.t
	W.hero.abs.hoodwink_sharpshooter.cooling = true
	local rel = W.ability("hoodwink_sharpshooter_release", bits.NO_TARGET, 0)
	W.hero.mods.modifier_hoodwink_sharpshooter_windup = true
	for _ = 1, opts.steps or 70 do
		if change then change(W, W.t - start) end
		local seen = #W.orders
		W.tick(0.05)
		for i = seen + 1, #W.orders do
			if W.orders[i].name == rel.name then return W.t - start, W end
		end
	end
	return nil, W
end

local function killed(W)
	W.target.hp, W.target.dead = 0, true
	table.remove(W.units, 1)
end

check("Sharpshooter charges through a barrier", function()
	local plain = wind(nil, {setup = function(W) W.target.hp = 100 end})
	assert(plain and plain < 1.3, "control " .. tostring(plain))
	local held = wind(nil, {setup = function(W) W.target.hp, W.target.barrier = 100, 260 end})
	assert(held and held >= 2.6, "released into the barrier after " .. tostring(held))
	held = wind(function(W, age) if age >= 0.3 then W.target.barrier = 260 end end, {setup = function(W) W.target.hp = 100 end})
	assert(held and held >= 2.6, "a barrier raised during the charge is ignored " .. tostring(held))
end)

check("Sharpshooter is not turned on a creep after the captain dies", function()
	local function creep(W) W.unit({x = 1500, y = 60, hp = 50}) end
	local held, W = wind(function(W, age) if age >= 0.5 and not W.target.dead then killed(W) creep(W) end end)
	assert(held == nil, "released at the creep after " .. tostring(held))
	for i = 2, #W.orders do assert(W.orders[i].kind ~= "order", "turned to the creep") end
	assert(W.fight.hw_charge(W.hero, W.t, "dc_sniper", function() return false end, W.shared.danger_at) == false, "still holds the hero")
	held = wind(function(W, age) if age >= 0.5 and #W.units == 1 then creep(W) end end)
	assert(held, "control: living captain")
end)

check("Sharpshooter moves to another captain it can kill", function()
	for _, case in ipairs({{hp = 300, fired = true}, {hp = 1500}, {hp = 300, barrier = 400}}) do
		local held = wind(function(W, age)
			if age >= 0.5 and not W.target.dead then
				killed(W)
				W.unit({x = 1500, y = 40, hp = case.hp, barrier = case.barrier, elite = true})
			end
		end)
		assert((held ~= nil) == (case.fired == true), "hp " .. case.hp .. " barrier " .. tostring(case.barrier) .. " " .. tostring(held))
	end
end)

check("Sharpshooter waits for a captain that is out of sight", function()
	local function hide(from, to)
		return function(W, age)
			if #W.units == 1 then W.unit({x = 1500, y = 60, hp = 50}) end
			W.env.NPC.IsVisible = function(n) return n ~= W.target or age < from or age >= to end
		end
	end
	local held = wind(hide(0.3, 99))
	assert(held == nil, "released blindly after " .. tostring(held))
	held = wind(hide(0.3, 3.2), {steps = 90})
	assert(held and held >= 3.2 and held < 3.6, "captain came back " .. tostring(held))
end)

check("a held charge aims again before the shot once the player lets go", function()
	local held, W = wind(function(W, age)
		W.rmb = age >= 0.5 and age < 3.1
		if W.rmb then W.face = -1 W.mark = #W.orders end
		if not W.rmb and W.mark and #W.orders > W.mark then W.face = 1 end
	end, {steps = 90})
	assert(held and held >= 3.1 and W.face == 1, "no turn before the shot " .. tostring(held))
	assert(W.orders[W.mark + 1].kind == "order", "first act is not a turn")
end)

check("the held combo watches a Sharpshooter charge between its own casts", function()
	local W = finisher("hoodwink", function(W)
		W.env.Entity.GetRotation = function() return {GetForward = function() return vec(1, 0) end} end
		W.target.boss, W.target.max = true, 9000
		W.target.hp, W.target.x = 6000, 900
	end)
	W.shared.combo_down = function() return true end
	local function get(v) return {Get = function() return v end} end
	local state = {next_action = 0, next_attack = 0, next_list = math.huge}
	local env = setmetatable({fight = W.fight, shared = W.shared, state = state, combo = {}, in_mode = function() return true end,
		ui = {enable = get(true), beats = get(false), abilities = get(true)}, refresh_abilities = function() end, TAG = "dc_combo"}, {__index = W.env})
	assert(load((cut("function combo.OnUpdate()", "\n\tlocal hx, hy = fight.origin(hero)")) .. "\nend", "combo", "t", env))()
	assert(W.fight.hero_brain_step(W.hero, W.context("dc_combo"), function() return true end), "fixture: no charge")
	W.hero.abs.hoodwink_sharpshooter.cooling = true
	local rel = W.ability("hoodwink_sharpshooter_release", bits.NO_TARGET, 0)
	W.hero.mods.modifier_hoodwink_sharpshooter_windup = true
	state.next_action = W.t + 60
	for _ = 1, 80 do
		W.step(0.05)
		env.combo.OnUpdate()
		if W.orders[#W.orders].name == rel.name then return end
	end
	error("the charge is left alone while the combo waits")
end)

check("dispatcher hands an allowed order back", function()
	local text = src:sub((assert(src:find("local suite = {}\nlocal __names = {}\n", 1, true))))
	local function answer(list)
		local mods = {}
		for i, v in ipairs(list) do mods[i] = {"m" .. i, {OnPrepareUnitOrders = function() if v ~= "none" then return v end end}} end
		local env = setmetatable({__modules = mods, __require = function() return {} end, Log = {Write = function() end}, DC_VERSION = "t"}, {__index = _G})
		return assert(load(text, "dispatch", "t", env))().OnPrepareUnitOrders()
	end
	assert(answer({"none", true}) == true, "allowed")
	assert(answer({true, false, true}) == false, "denied")
	assert(answer({"none"}) == nil, "silent")
end)

local function maiden(o)
	o = o or {}
	local W = world("crystal_maiden")
	local hero = W.hero
	hero.hp, hero.max = 2000, 2000
	hero.mods.modifier_crystal_maiden_freezing_field_dc = true
	if o.scepter ~= false then hero.mods.modifier_item_ultimate_scepter = true end
	if o.coat ~= false then W.relic("arctic_coat") end
	W.nova = W.ability("crystal_maiden_crystal_nova_dc", bits.POINT, 100, 700, {nova_radius = 425}, 0.3)
	W.nova.cooling = o.cooling
	for i = 1, 3 do W.unit({x = 350 + i * 40, hp = 900}) end
	local function get(v) return {Get = function() return v end} end
	local swings = {}
	local run = {_is_cm = true, encounter = "combat_1"}
	local orders = W.env.Enum.UnitOrder
	local env = setmetatable({fight = W.fight, shared = W.shared, run = run, TAG = "dc_selfplay", ORDER = orders,
		ui = {fight = get(true), items = get(true), exp_tactics = get(true)}, spot = {}, log = function() end, set_task = function() end,
		ext = {enabled = function() return false end, control_locked = function() return false end, pt_on_cast = function() end,
			swing_note = function() end, elite_finish = function() end,
			has_relic = function(_, name) return hero.relics["item_dark_carnival_relic_" .. name] == true end},
		PILOT = {combat_spell_ok = function() return o.allowed ~= false end, brain_item_ok = function() return true end},
		plates = {cm_cycle = function() return false end},
		spell_user_enabled = function() return o.allowed ~= false end, attack_point = function() return 0.4 end,
		attack_interval = function() return 1.4 end, face_time = function() return 0.05 end,
		target_in_range = function(_, units) return units[1] end,
		order = function(kind, npc) swings[#swings + 1] = {kind = kind, npc = npc, t = W.t} return true end}, {__index = W.env})
	if src:find("function plates.cm_field_step(", 1, true) then
		assert(load((cut("function plates.cm_field_step(", "function selfplay.OnUpdate()")), "field", "t", env))()
		assert(load((cut("function ext.swing_order(", "function ext.swing_note(")), "swing", "t", env))()
	end
	local body = cut("\t\telseif ui.fight:Get() and (NPC.IsChannellingAbility(hero) or fight.cm_field_active(hero)) then", "\t\tend\n\tend\n\tif alive and not globe")
	local tick = assert(load("return function(hero, t, yld)\nif false then\n" .. body .. "\nend\nreturn 'free'\nend", "tick", "t", env))()
	W.swings, W.run = swings, run
	function W.field(dt, yld)
		W.step(dt or 0.1)
		local before = #W.orders
		local answer = tick(hero, W.t, yld)
		return W.orders[before + 1], answer
	end
	return W
end

check("Freezing Field that follows orders keeps casting and attacking", function()
	local W = maiden()
	local o, answer = W.field()
	assert(o and o.name == "crystal_maiden_crystal_nova_dc", "no Nova during the field")
	assert(answer == nil, "the walk order may cancel the field")
	W.nova.cooling = true
	W.field(0.1)
	assert(#W.swings == 0, "attack over the cast point")
	W.field(0.5)
	assert(#W.swings == 1 and W.swings[1].kind == W.env.Enum.UnitOrder.DOTA_UNIT_ORDER_ATTACK_TARGET, "no attack during the field")
	W.field(0.1)
	assert(#W.swings == 1, "swing repeated before it lands")

	for name, case in pairs({["without the scepter"] = {scepter = false}, ["turned off"] = {allowed = false, cooling = true}}) do
		W = maiden(case)
		assert(W.field() == nil, "cast " .. name)
	end
	W = maiden()
	W.danger = 1
	assert(W.field() == nil and #W.swings == 0, "acts inside danger")
	W = maiden()
	assert(W.field(nil, true) == nil and #W.swings == 0, "acts over the player")
	W = maiden({coat = false})
	o, answer = W.field()
	assert(o == nil and answer == "free", "a field that needs no steering blocks movement")
end)

check("the field is not steered over a cast or a swing", function()
	local function moves(cooling)
		local W = maiden({cooling = true})
		W.hero.mods.modifier_crystal_maiden_freezing_field_dc = nil
		local field = W.ability("crystal_maiden_freezing_field_dc", bits.POINT | bits.CHANNEL, 100, 1200, {radius = 810}, 0.1)
		for i = 1, 4 do W.unit({x = 420, y = i * 30, hp = 900}) end
		W.fight.hero_brain_step(W.hero, W.context("dc_selfplay"), function() return true end)
		assert(W.orders[1] and W.orders[1].name == field.name, "fixture: no field")
		field.cooling, W.nova.cooling = true, cooling
		W.hero.mods.modifier_crystal_maiden_freezing_field_dc = true
		W.step(0.3)
		W.field(0.02)
		local at
		for _, u in ipairs(W.units) do u.x = 1300 end
		for _ = 1, 40 do
			local first = #W.orders
			W.field(0.05)
			for i = first + 1, #W.orders do if W.orders[i].kind == "order" then at = at or W.t end end
		end
		return at, W
	end
	local at, W = moves(true)
	assert(at and #W.swings > 0, "never steers")
	assert(at >= W.swings[1].t + 0.6, "steered over the swing after " .. (at - W.swings[1].t))
end)

check("Grappling Claw joins a crowd when the landing is safe", function()
	for _, case in ipairs({{near = 1}, {near = 5}, {near = 5, danger = 1}}) do
		local W = world("kez")
		W.ability("kez_grappling_claw", bits.UNIT, 50, 800, {grapple_speed = 1800}, 0.1)
		for i = 1, case.near do W.unit({x = 600, y = i * 30, hp = 900}) end
		W.danger = case.danger
		W.fight.hero_brain_step(W.hero, W.context("dc_selfplay"), function() return true end)
		assert((W.orders[1] ~= nil) == (case.danger == nil), "pack of " .. case.near .. " danger " .. tostring(case.danger))
	end
end)

check("Invoker picks the spell set by the situation in the manual combo", function()
	local W = world("invoker")
	local plan
	local real = W.fight.invoker_plan
	W.fight.invoker_plan = function(ctx) plan = real(ctx) return plan end
	W.unit({x = 500, hp = 300})
	W.fight.invoker_step(W.hero, W.context("dc_combo"), function() return true end)
	assert(plan == W.fight.INVOKER_SMALL_PLAN, "full set on a lone creep")
	W.unit({x = 520, hp = 300})
	W.unit({x = 540, hp = 300})
	W.fight.invoker_step(W.hero, W.context("dc_combo"), function() return true end)
	assert(plan == W.fight.INVOKER_PACK_PLAN, "pack")
	W.units[2], W.units[3] = nil, nil
	W.units[1].mods.modifier_dark_carnival_elite = true
	W.fight.invoker_step(W.hero, W.context("dc_combo"), function() return true end)
	assert(plan == W.fight.INVOKER_ALL_SPELLS, "captain")
end)

check("an enemy that has just hit the hero counts as attacking him", function()
	local function intent(o)
		local W = world("muerta")
		W.env.Entity.GetRotation = function() return {GetForward = function() return vec(1, 0) end} end
		local foe = W.unit({x = 700, hp = 900})
		if o.ally then
			local ally = {name = "npc_dota_hero_lina", x = 900, y = 0, hp = 900, max = 1000, mana = 100, team = 2, hero = true, id = 77, mods = {}, relics = {}, abs = {}}
			W.env.Heroes.GetAll = function() return {W.hero, ally} end
		end
		local env = setmetatable({fight = W.fight, selfplay = {}, now = function() return W.t end,
			run = {_hero_idx = W.hero.id, encounter = "combat_1", pressure_time = function() return math.huge end}}, {__index = W.env})
		assert(load((cut("function selfplay.OnEntityHurt(", "\n\tif not (run._ui_debug or jr) then return end")) .. "\nend", "hurt", "t", env))()
		if o.hit then env.selfplay.OnEntityHurt({target = W.hero, source = foe, damage = 40}) end
		W.step(o.wait or 0.3)
		local u = {npc = foe, x = 700, y = 0, vx = o.away and 200 or 0, vy = 0, hull = 24}
		W.fight.i3_unit_intent({hero = W.hero, units = {u}})
		return u.on_me
	end
	assert(intent({}) == false, "control: looks away")
	assert(intent({hit = true}) == true, "the attacker is ignored")
	assert(intent({hit = true, wait = 2}) == false, "remembered for too long")
	assert(intent({hit = true, ally = true}) == true, "the attacker next to an ally is ignored")
	assert(intent({hit = true, ally = true, away = true}) == false, "left for the ally")
end)

check("a rescue goes to the ally under pressure that can receive it", function()
	local function save(change)
		local W = world("slark")
		W.ability("slark_depth_shroud", bits.POINT, 50, 800, {}, 0.1)
		local function ally(x, hp) return {name = "npc_dota_hero_lina", x = x, y = 0, hp = hp, max = 1000, mana = 100, team = 2, hero = true, id = x, mods = {}, relics = {}, abs = {}, states = {}} end
		local a, b = ally(-300, 400), ally(500, 402)
		W.env.Heroes.GetAll = function() return {W.hero, a, b} end
		for i = 1, 3 do W.unit({x = 500, y = 60 * i, hp = 900}) end
		if change then change(W, a, b) end
		W.fight.hero_brain_step(W.hero, W.context("dc_selfplay"), function() return true end)
		local o = W.orders[1]
		return o and o.at and o.at.x
	end
	assert(save() == 500, "the ally in the pack is left alone")
	assert(save(function(W, _, b) b.states[W.env.Enum.ModifierState.MODIFIER_STATE_OUT_OF_GAME] = true end) == -300, "aims at a banished ally")
	assert(save(function(_, a, b) a.hp, b.x = 700, 820 end) == nil, "aims beyond the range")
	assert(save(function(W) W.units[1], W.units[2], W.units[3] = nil, nil, nil W.unit({x = 0, y = 500, hp = 900}) end) == -300, "control")
end)

assert(#failed == 0, "\n" .. table.concat(failed, "\n"))
print("r60 heroes OK")
