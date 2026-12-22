local f = assert(io.open(assert(arg[1]), "rb"))
local src = f:read("a")
f:close()
local failed = {}
local function check(name, fn)
	local ok, err = pcall(fn)
	if not ok then failed[#failed + 1] = name .. ": " .. tostring(err) end
end

local V = {}
V.__index = V
local function vec(x, y, z)
	if type(x) == "table" then return setmetatable({x = x.x, y = x.y, z = x.z}, V) end
	return setmetatable({x = x or 0, y = y or 0, z = z or 0}, V)
end
V.__add = function(a, b) return vec(a.x + b.x, a.y + b.y, a.z + b.z) end
V.__sub = function(a, b) return vec(a.x - b.x, a.y - b.y, a.z - b.z) end
V.__mul = function(a, b) if type(a) == "number" then a, b = b, a end return vec(a.x * b, a.y * b, a.z * b) end
V.__div = function(a, b) return vec(a.x / b, a.y / b, a.z / b) end
V.__unm = function(a) return vec(-a.x, -a.y, -a.z) end
V.__eq = function(a, b) return a.x == b.x and a.y == b.y and a.z == b.z end
function V:Length2D() return math.sqrt(self.x ^ 2 + self.y ^ 2) end
function V:Length() return math.sqrt(self.x ^ 2 + self.y ^ 2 + self.z ^ 2) end
function V:Distance(o) return (self - o):Length() end
function V:Normalized() local n = self:Length() return n > 0 and self / n or vec() end
function V:Dot(o) return self.x * o.x + self.y * o.y + self.z * o.z end
function V:Get() return self.x, self.y, self.z end

local function panel(id, kind, o, kids)
	o = o or {}
	o.id, o.kind, o.kids, o.cls = id or "", kind or "Panel", kids or {}, o.cls or {}
	o.rect = o.rect or {x = 100, y = 100, w = 200, h = 80}
	function o:IsValid() return true end
	function o:IsVisible() return self.hidden ~= true end
	function o:IsEnabled() return true end
	function o:HasClass(c) return self.cls[c] == true end
	function o:GetClassList() local t = {} for c in pairs(self.cls) do t[#t + 1] = c end return t end
	function o:GetID() return self.id end
	function o:GetText() return self.text or "" end
	function o:GetPanelType() return self.kind end
	function o:GetImageSrc() return self.src or "" end
	function o:GetAttributeString(_, d) return d end
	function o:GetParent() return self.parent end
	function o:GetChildCount() return #self.kids end
	function o:GetChild(i) return self.kids[i + 1] end
	function o:GetBounds() return self.rect end
	function o:FindChildTraverse(want)
		for _, k in ipairs(self.kids) do
			local hit = k.id == want and k or k:FindChildTraverse(want)
			if hit then return hit end
		end
	end
	for _, k in ipairs(o.kids) do k.parent = o end
	return o
end
local function label(text) return panel("", "Label", {text = text}) end
local function card(title, total, parts)
	local rows = {}
	for i, p in ipairs(parts) do rows[i] = panel("", "Panel", nil, {label(p[1]), label(p[2])}) end
	return panel("", "Panel", nil, {label(title), label("ВСЕГО:"), label(total), panel("ItemComponentContainer", "Panel", nil, rows)})
end

local function world(opt)
	local W = {clock = 100, t = 100, frame = 1, scripts = {}, logs = {}, errors = {}, orders = {}, cfg = {}, level = opt.level or "camp"}
	local hero = {name = opt.hero or "npc_dota_hero_sniper", idx = 1, pos = vec(), hp = 898, max = 898, team = 2, hero = true}
	local other = {name = "gm", idx = 2, pos = vec(), hp = 1, max = 1, team = 5}
	W.hero, W.items = hero, {}
	local enum = setmetatable({}, {__index = function(self, group)
		local n = 0
		local made = setmetatable({}, {__index = function(g, k)
			n = n + 1
			local v = group:find("Behavior") and (1 << (n % 40)) or n
			rawset(g, k, v)
			return v
		end})
		rawset(self, group, made)
		return made
	end})
	local widgets = {}
	local function widget(path, value, list)
		local w = {value = value, list = list, path = path, shown = true}
		function w:Get(id) if id and type(self.value) == "table" then return self.value[id] == true end return self.value end
		function w:Set(v) self.value = v return true end
		function w:List() return self.list or {} end
		function w:ListEnabled()
			local t = {}
			for id, on in pairs(type(self.value) == "table" and self.value or {}) do if on == true then t[#t + 1] = id end end
			table.sort(t)
			return t
		end
		function w:Update(rows) self.list = rows end
		function w:IsPressed() return false end
		function w:IsDown() return false end
		function w:SetCallback(fn) self.fn = fn end
		for _, k in ipairs({"ForceLocalization", "ToolTip", "Icon", "Disabled", "Image", "Properties", "MarkAsNew", "Unsafe", "DragAllowed", "HideArrow", "OneItemSelection", "Description"}) do w[k] = function(self) return self end end
		function w:Visible(b) if b == nil then return self.shown end self.shown = b end
		function w:Gear(id) return W.group(path .. "|" .. tostring(id)) end
		function w:Buttons() return 0 end
		return w
	end
	function W.group(path)
		local g = {}
		local function make(kind)
			return function(_, id, a, b)
				local value, list = a, nil
				if kind == "MultiSelect" then
					value, list = {}, {}
					for _, row in ipairs(type(a) == "table" and a or {}) do value[row[1]], list[#list + 1] = row[3] == true, row[1] end
				elseif kind == "MultiCombo" then
					value, list = {}, a
					for _, id in ipairs(b or {}) do value[id] = true end
				elseif kind == "Combo" then
					value, list = b or 0, a
				elseif kind == "Label" or kind == "Button" then
					value = nil
				end
				local key = path .. "|" .. tostring(id)
				widgets[key] = widgets[key] or widget(key, value, list)
				return widgets[key]
			end
		end
		for _, kind in ipairs({"Switch", "MultiSelect", "MultiCombo", "Combo", "Bind", "Label", "Button", "Input", "ColorPicker"}) do g[kind] = make(kind) end
		g.Slider = function(_, id, _, _, default)
			local key = path .. "|" .. tostring(id)
			widgets[key] = widgets[key] or widget(key, default)
			return widgets[key]
		end
		g.Find = function(_, id) return widgets[path .. "|" .. tostring(id)] end
		g.ForceLocalization = function() end
		return g
	end
	W.widgets = widgets
	local function guess(name)
		if name:find("^Is") or name:find("^Has") or name:find("^Can") or name:find("^Owned") then return false end
		if name:find("InRadius") or name:find("All$") or name:find("^GetModifiers") or name:find("Barriers") then return {} end
		if name:find("Modifier$") or name:find("Ability$") or name:find("Item$") or name:find("Target$") or name:find("Owner") or name:find("Caster") or name:find("Data$") or name:find("Field") then return nil end
		if name:find("Name") then return "" end
		if name:find("^Get") then return 0 end
	end
	local function api(name, t)
		return setmetatable(t or {}, {__index = function(self, key)
			local function auto() return guess(key) end
			rawset(self, key, auto)
			return auto
		end})
	end
	local function log(s)
		s = tostring(s)
		W.logs[#W.logs + 1] = s
		if s:find("Error in", 1, true) then W.errors[#W.errors + 1] = s end
	end
	local env = {
		Enum = enum, Vector = vec, Angle = vec, Vec2 = function(x, y) return vec(x, y) end,
		Color = function(r, g, b, a) return setmetatable({r = r, g = g, b = b, a = a}, {__index = function() return function(self) return self end end}) end,
		Log = {Write = log}, print = log,
		os = setmetatable({clock = function() return W.clock end, time = function() return 1790000000 + math.floor(W.clock) end}, {__index = os}),
		io = {open = function() return nil end},
		Config = {
			ReadString = function(s, k, d) local v = W.cfg[s .. "/" .. k] if v == nil then return d end return tostring(v) end,
			ReadInt = function(s, k, d) return tonumber(W.cfg[s .. "/" .. k]) or d end,
			WriteString = function(s, k, v) W.cfg[s .. "/" .. k] = v return true end,
			WriteInt = function(s, k, v) W.cfg[s .. "/" .. k] = v return true end,
		},
		Menu = api("Menu", {
			Create = function(...) return W.group(table.concat({...}, "|")) end,
			Find = function(...) return widgets[table.concat({...}, "|")] end,
			Style = function() return nil end, Opened = function() return false end,
		}),
		Engine = api("Engine", {
			IsInGame = function() return true end, GetLevelNameShort = function() return W.level end, GetCheatDirectory = function() return "C:/cheat" end,
			RunScript = function(js, p) W.scripts[#W.scripts + 1] = {js = js, panel = p} return true end,
		}),
		GlobalVars = api("GlobalVars", {GetFrameCount = function() return W.frame end, GetAbsFrameTime = function() return 0.01 end}),
		GameRules = api("GameRules", {GetGameTime = function() return W.t end, GetGameState = function() return enum.GameState.DOTA_GAMERULES_STATE_GAME_IN_PROGRESS end,
			GetMatchID = function() return 77 end, GetLobbyObjectJson = function() return "" end}),
		Heroes = api("Heroes", {GetLocal = function() return hero end, GetAll = function() return {hero} end}),
		Players = api("Players", {GetLocal = function() return {} end}),
		Entities = api("Entities", {Contains = function(e) return e ~= nil end}),
		Entity = api("Entity", {
			IsEntity = function(e) return type(e) == "table" and e.idx ~= nil end, IsAlive = function(e) return e.hp ~= nil and e.hp > 0 end,
			GetIndex = function(e) return e.idx end, GetAbsOrigin = function(e) return vec(e.pos) end, GetHealth = function(e) return e.hp end, GetMaxHealth = function(e) return e.max end,
			GetTeamNum = function(e) return e.team end, IsSameTeam = function(a, b) return a.team == b.team end, GetRotation = function() return vec() end, IsHero = function(e) return e.hero == true end,
			IsNPC = function(e) return e.hero == true end, GetUnitName = function(e) return e.name end, GetUnitDesignerName = function(e) return e.name end, GetClassName = function(e) return e.name end,
			GetOwner = function(e) return e.owner end, GetField = function() return nil end, Get = function() return nil end, IsAbility = function(e) return e.item == true end,
		}),
		NPC = api("NPC", {GetUnitName = function(e) return e.name end, IsHero = function(e) return e.hero == true end, IsRanged = function() return true end,
			GetItemByIndex = function(_, i) return W.items[i] end, GetMana = function() return 453 end, GetMaxMana = function() return 453 end, GetMoveSpeed = function() return 300 end,
			GetAttackRange = function() return 550 end, GetHullRadius = function() return 24 end, GetCurrentLevel = function() return 6 end, GetArmorDamageMultiplier = function() return 1 end,
			GetMagicalArmorDamageMultiplier = function() return 1 end, GetAttacksPerSecond = function() return 1 end, GetSecondsPerAttack = function() return 1 end, IsVisible = function() return true end}),
		Ability = api("Ability", {GetName = function(a) return a.name end}),
		Input = api("Input", {IsKeyDown = function() return false end, GetCursorPos = function() return 0, 0 end}),
		Render = api("Render", {ScreenSize = function() return vec(1920, 1080) end, TextSize = function() return vec(50, 12) end, WorldToScreen = function() return vec(), false end, LoadFont = function() return 1 end}),
		GridNav = api("GridNav", {IsTraversable = function() return true end, IsTraversableFromTo = function() return true end}),
		Panorama = api("Panorama", {GetPanelByName = function(name) if name == "DotaHud" then return W.hud end end}),
		HTTP = api("HTTP", {Request = function() return true end}),
		require = function(name)
			if name == "protobuf" then return api("protobuf") end
			return {encode = function() return "{}" end, decode = function() return {} end}
		end,
	}
	for _, name in ipairs({"Abilities", "Chat", "Event", "FogOfWar", "GameLocalizer", "Hero", "Humanizer", "Item", "LinearProjectiles", "Localizer", "MiniMap", "Modifier", "Modifiers", "NPCs", "NetChannel",
		"Particle", "PhysicalItem", "PhysicalItems", "Player", "Rune", "Runes", "Steam", "Tree", "Trees", "TempTrees", "UIPanel", "World", "GameCoordinator", "Protobuf", "Renderer"}) do env[name] = env[name] or api(name) end
	env.Humanizer.OrdersCanBeCastedThisTick = function() return 8 end
	env.Humanizer.IsSafeToCastOrder = function() return true end
	env.JSON = {encode = function() return "{}" end, decode = function() return {} end}
	env._G = env
	for _, name in ipairs({"string", "table", "math", "utf8", "coroutine", "debug", "assert", "error", "ipairs", "next", "pairs", "pcall", "rawequal", "rawget", "rawlen", "rawset", "select", "setmetatable", "getmetatable", "tonumber", "tostring", "type", "xpcall", "collectgarbage"}) do env[name] = _G[name] end
	W.env = env
	W.suite = assert(load(src, "carnival_pilot", "t", env))()
	function W.call(name, ...) if W.suite[name] then return W.suite[name](...) end end
	function W.tick(n)
		for _ = 1, n or 1 do
			W.clock, W.t, W.frame = W.clock + 0.1, W.t + 0.1, W.frame + 1
			W.call("OnUpdate")
			W.call("OnUpdateEx")
			W.call("OnFrame")
			W.call("OnDraw")
		end
	end
	function W.clean()
		local seen, out = {}, {}
		for _, e in ipairs(W.errors) do if not seen[e] then seen[e], out[#out + 1] = true, e end end
		assert(#out == 0, table.concat(out, "\n  "))
	end
	return W
end

local function shop_hud(o)
	return panel("DotaHud", "Panel", nil, {
		panel("CustomUIRoot", "Panel", {cls = {ShopIsOpen = true}}, {
			panel("ShopFrame", "Panel", nil, {
				panel("BasicItemsContainer", "Panel", nil, {
					card("Dragon Lance", "2 576", {{"Blade of Alacrity", "1 545"}, {"Belt of Strength", "464"}}),
					card("Perseverance", "1 957", {{"Ring of Health", "721"}, {"Void Stone", "1 236"}}),
					card("Desolator", "3 803", {{"Mithril Hammer", "1 906"}, {"Mithril Hammer", "1 648"}, {"Orb of Blight", "249"}}),
				}),
				panel("EnchantmentScrollsContainer", "Panel", nil, {}),
				panel("LimitedTimeOffersContainer", "Panel", nil, {}),
				panel("RerollItem", "Button", nil, {label("Заменить товары:"), label(o.reroll or "БЕСПЛАТНО (2)")}),
				o.life or panel("NoLife"),
				panel("PlayerGold", "Label", {text = o.gold or "2 306"}),
			}),
		}),
		o.portraits or panel("NoPortraits"),
	})
end

local function hearts(n, class, inner)
	local t = {}
	for i = 1, 3 do t[i] = panel("", "Panel", {cls = {[class] = true, Missing = not inner and i > n or nil}}, inner and {panel("", "Panel", {cls = {ShopLifeHeartFilled = true}})} or {}) end
	return t
end
_G.whole_world, _G.whole_shop = world, shop_hud

check("every callback runs in the camp without a script error", function()
	local W = world({})
	W.hud = panel("DotaHud")
	W.tick(60)
	W.clean()
end)

check("every callback runs outside the event without a script error", function()
	local W = world({level = "dota"})
	W.hud = panel("DotaHud")
	W.tick(60)
	W.clean()
end)

for _, reroll in ipairs({"БЕСПЛАТНО (2)", "FREE (1)", "150"}) do
	check("an open shop with the reroll button " .. reroll .. " is read and bought from", function()
		local W = world({})
		W.hud = shop_hud({reroll = reroll})
		local enable = W.widgets["Miscellaneous|Other|Dark Carnival|Autoplay|Self-Play|Enable"]
		assert(enable, "no Self-Play switch")
		enable.value = true
		W.tick(120)
		W.clean()
		assert(#W.scripts > 0, "nothing was pressed in the shop")
	end)
end

for _, have in ipairs({0, 2, 3}) do
	check("the last shop with " .. have .. " of 3 lives buys the missing ones before rerolling", function()
		local W = world({})
		local kids = hearts(3, "ShopLifeHeart", true)
		kids[4] = label("800")
		local top = hearts(have, "LifeHeart")
		W.hud = shop_hud({reroll = "190", gold = "2 538", life = panel("LifeItem", "Button", nil, kids),
			portraits = panel("PlayerPortraits", "Panel", nil, {panel("", "Panel", {cls = {LocalPlayer = true}}, top)})})
		W.hud:FindChildTraverse("BasicItemsContainer").kids = {card("Desolator", "9 803", {{"Mithril Hammer", "3 906"}, {"Mithril Hammer", "3 648"}, {"Orb of Blight", "2 649"}})}
		W.widgets["Miscellaneous|Other|Dark Carnival|Autoplay|Self-Play|Enable"].value = true
		local seen = 0
		for path, w in pairs(W.widgets) do
			if path:find("|Hearts Boss", 1, true) or path:find("|Hearts Regular", 1, true) then w.value, seen = 0, seen + 1 end
		end
		assert(seen == 2, "life targets not found: " .. seen)
		local gm = {name = "CDOTA_DarkCarnival_GameMode", idx = 3, pos = vec(), hp = 1, max = 1, team = 5}
		W.env.Entities.GetAll = function() return {W.hero, gm} end
		local field = W.env.Entity.GetField
		W.env.Entity.GetField = function(e, k) if e == gm and k == "m_nCurrentRoundNumber" then return 13 end return field(e, k) end
		local gold, lives, order, money = 2538, have, {}, W.hud:FindChildTraverse("PlayerGold")
		local run = W.env.Engine.RunScript
		W.env.NetChannel.SendNetMessage = function(_, msg)
			if msg:find("dark_carnival_purchase_life", 1, true) and gold >= 800 and lives < 3 then
				gold, lives = gold - 800, lives + 1
				top[lives].cls.Missing, order[#order + 1] = nil, "life"
				money.text = tostring(gold)
			end
			return true
		end
		W.env.Engine.RunScript = function(js, p)
			run(js, p)
			while p and p.id ~= "RerollItem" do p = p.parent end
			if p and gold >= 190 then
				gold, order[#order + 1] = gold - 190, "reroll"
				money.text = tostring(gold)
			end
			return true
		end
		W.tick(300)
		W.clean()
		local read
		for _, l in ipairs(W.logs) do read = read or l:match("Life read: filled (%d)/3") end
		assert(read == tostring(have), "shop reads " .. tostring(read) .. " lives")
		assert(lives == 3, "left with " .. lives .. " lives: " .. table.concat(order, " "))
		for n = 1, 3 - have do assert(order[n] == "life", "spent on something else first: " .. table.concat(order, " ")) end
	end)
end

check("the status window follows Umbrella's dodger switch without searching the menu every frame", function()
	local W = world({})
	local page = "Miscellaneous|Other|Dark Carnival|Main|Dodger|"
	local on, finds, pressed, drawn = false, 0, false, {}
	local function switch() return {Get = function() return on end, Set = function(_, v) on = v end} end
	W.widgets[page .. "Enable Dodger"] = switch()
	local find = W.env.Menu.Find
	W.env.Menu.Find = function(...)
		if select(6, ...) == "Enable Dodger" then finds = finds + 1 end
		return find(...)
	end
	W.env.Render.Text = function(_, _, s) drawn[s] = true end
	local key
	for path, w in pairs(W.widgets) do if path:find("|Dodger Key", 1, true) then key = w end end
	key.IsPressed = function() return pressed end
	W.tick(10)
	local function frame()
		W.clock, drawn = W.clock + 0.01, {}
		W.call("OnFrame")
		return drawn["Dodger on"] and "on" or drawn["Dodger off"] and "off" or nil
	end
	for _ = 1, 60 do frame() end
	assert(frame() == "off", "a switched off dodger is not shown")
	finds = 0
	for _ = 1, 100 do frame() end
	assert(finds > 0 and finds <= 12, "menu searches in 100 frames: " .. finds)
	pressed = true
	assert(frame() == "on" and on, "the key does not show the new state at once")
	pressed = false
	W.widgets[page .. "Enable Dodger"] = switch()
	on = false
	for _ = 1, 60 do frame() end
	assert(frame() == "off", "a rebuilt switch is not read")
	W.widgets[page .. "Enable Dodger"] = nil
	for _ = 1, 60 do frame() end
	assert(frame() == nil, "a removed switch is still shown")
	W.clean()
end)

assert(#failed == 0, "\n" .. table.concat(failed, "\n"))
print("whole bundle: camp, menu and shop run without errors OK")
