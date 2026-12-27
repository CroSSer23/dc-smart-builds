local f = assert(io.open(assert(arg[1]), "rb"))
local src = f:read("a"):gsub("\r\n", "\n")
f:close()
local function span(first, last)
	local i = assert(src:find(first, 1, true), first)
	return i, assert(src:find(last, i + #first - 1, true), last)
end
local function import(env, first, last, tail, head)
	local i, j = span(first, last)
	local body = ("\n" .. src:sub(i, j - 1)):gsub("\nlocal function ", "\nfunction ")
	return assert(load((head or "") .. body .. (tail or ""), "bugs_shop", "t", env))()
end
local function whole(env, first)
	return import(env, first, "\nend\n", "\nend\n")
end
local failed = {}
local function check(name, fn)
	local ok, err = pcall(fn)
	if not ok then failed[#failed + 1] = name .. ": " .. tostring(err) end
end
local function yes() return true end
local function no() return false end
local function none() end

local PRE = "item_dark_carnival_affix_"
local CALL, HUNGER, TONKO = PRE .. "axe_berserkers_call_radius", PRE .. "axe_battle_hunger_duration", PRE .. "event_npc_tonko_aoe_bonus"

local function panel(o)
	o = o or {}
	o.kids, o.cls = o.kids or {}, o.cls or {}
	function o:IsValid() return true end
	function o:IsVisible() return self.hidden ~= true end
	function o:HasClass(c) return self.cls[c] == true end
	function o:GetID() return self.id or "" end
	function o:GetText() return self.text end
	function o:GetPanelType() return self.src and "Image" or "Panel" end
	function o:GetImageSrc() return self.src end
	function o:GetParent() return self.parent end
	function o:GetChildCount() return #self.kids end
	function o:GetChild(i) return self.kids[i + 1] end
	function o:FindChildTraverse(id)
		for _, k in ipairs(self.kids) do
			local hit = k.id == id and k or k:FindChildTraverse(id)
			if hit then return hit end
		end
	end
	for _, k in ipairs(o.kids) do k.parent = o end
	return o
end

local function world()
	local w = {now = 0, ents = {}, inv = {}, affixes = {}, sent = {}, clicks = {}, opens = {}, log = {}, user = {}, open = false}
	local env = setmetatable({}, {__index = _G})
	env._G = env
	local function ent(name, idx, owner)
		local e = {name = name, idx = idx, owner = owner}
		w.ents[idx] = e
		return e
	end
	w.ent = ent
	w.hero, w.gm = ent("npc_dota_hero_axe", 1), ent("gm", 2)
	local grid = panel({id = "InventoryAugmentGrid", kids = {panel({id = "InventoryGrid"}), panel({id = "TitleAugmentDetails", hidden = true})}})
	w.grid = grid
	local row = panel()
	grid.kids[1].kids[1] = row
	env.type = function(v) return w.user[v] and "userdata" or type(v) end
	env.os = {clock = function() return w.now end}
	env.Log = {Write = function(s) w.log[#w.log + 1] = s end}
	env.Heroes = {GetLocal = function() return w.hero end, GetAll = function() return {w.hero} end}
	env.Players = {GetLocal = function() return "me" end}
	env.Player = {GetPlayerID = function() return 3 end}
	env.Entities = {Contains = function(e) return e ~= nil and w.ents[e.idx] == e end}
	env.Entity = {GetIndex = function(e) return e.idx end, Get = function(i) return w.ents[i] end, GetOwner = function(e) return e.owner end,
		IsAlive = yes, GetField = function(e, k)
			if e == w.gm and k == "m_hAffixManager" then return w.mgr and 4 or 0 end
			if e == w.mgr then return w.mgr[k] end
		end}
	env.Ability = {GetName = function(e) return e.name end}
	env.Abilities = {GetAll = function() return w.affixes end}
	env.Item = {IsRecipe = no, GetPlayerOwnerID = function(e) return e.pid or -1 end}
	env.NPC = {GetItemByIndex = function(_, s) return w.inv[s] end, GetUnitName = function(e) return e.name end, GetAbilityByIndex = none}
	env.Panorama = {GetPanelByName = function() return "hud" end}
	env.Config = {WriteString = none}
	env.__require = function() return {} end
	env.net = {send = function(_, kv)
		local t = {at = w.now}
		for _, x in ipairs(kv) do t[x[1]] = x[2] end
		w.sent[#w.sent + 1] = t
		if w.server then w.server(t) end
		return true
	end}
	env.HERO_PLAN, env.ITEM_DATA, env.ITEM_IDS = {axe = {}}, {}, {[CALL] = 1, [HUNGER] = 2, [TONKO] = 3}
	env.GEAR_RARITY, env.RARITY = {}, {Common = 1, ["Обычная"] = 1}
	env.sockets, env.buyer = {}, {}
	env.selfplay_on, env.shop_open, env.hero_key = yes, no, function() return "axe" end
	env.hero_profile, env.item_by_title, env.inventory_state = function() return {} end, none, none
	env.plan = function() return {} end
	env.strip_dc = function(s) return s end
	env.augment_worth = function() return 500 end
	env.find = function(id) return id == "InventoryAugmentGrid" and grid or nil end
	local B = {slotted_affixes = {}, stats_view = none, keep_score = function() return 100 end, augment_relic = none, _gm = w.gm,
		current_round = none, block_auto_affix = no, scroll_key = function(x) return x end, false_curse = no, CAP_EXEMPT = {},
		_pvalid = function(p) return p:IsValid() end, _pvis = function(p) return p:IsVisible() end, _pbounds = none,
		_pchild_cnt = function(p) return p:GetChildCount() end, _pchild_at = function(p, i) return p:GetChild(i) end,
		_ptext = function(p) return p:GetText() end, _pclass = function(p, c) return p:HasClass(c) end,
		CLICK_SOCKET_JS = "click", CLICK_CELL_JS = "cell", CLOSE_GRID_JS = "close", HIDE_GRID_JS = "hide", OPEN_LOOSE_AUG_JS = "open __DC_IDX__"}
	env.B, B.AUG = B, {}
	w.B, w.env = B, env
	for _, name in ipairs({"function each_child(", "function text_of(", "function bounds(", "function image_src(", "function upper(", "function read_augment(",
		"function grid_open(", "function read_grid(", "function socket_advice(", "function affix_set("}) do whole(env, "local " .. name) end
	B.read_grid = env.read_grid
	for _, name in ipairs({"socket_score", "is_cap_item", "socket_host", "inv_signature", "loose_aug_js", "open_loose_ui", "schedule_close_grid",
		"close_socket_grid", "tick_close_grid", "affix_name", "same_augment", "local_scroll", "live_affix", "prune_socket_queue"}) do
		whole(env, "function B." .. name .. "(")
	end
	import(env, "B.AUG = B.AUG or {}", "\nend\n", "\nend\n")
	B.kunkka_sabre, B.curse_id = no, no
	for _, name in ipairs({"kind_score", "best_empty_socket"}) do
		if src:find("function B." .. name .. "(", 1, true) then whole(env, "function B." .. name .. "(") end
	end
	import(env, "function B.check_socket_moves(t)", "\nfunction B.try_auto_socket_loose(")
	import(env, "function B.try_auto_socket_loose(", "\nfunction B.cleanse_target(")

	function w.show(card)
		w.card = card
		local d = grid.kids[2]
		d.hidden, d.kids = card == nil, {}
		if not card then return end
		d.kids = {panel({id = "AugmentDetailsRarityLabel", text = "Common"}), panel({cls = {AffixName = true}, text = card.title or ""})}
		if card.ability then d.kids[3] = panel({id = "AugmentDetailsSocket", kids = {panel({id = card.ability})}}) end
		for _, line in ipairs(card.lines or {}) do d.kids[#d.kids + 1] = panel({cls = {AffixBodyLine = true}, text = line}) end
	end
	function w.item(slot, name, idx, n)
		local it = ent(name, idx, w.hero)
		it.gear = {}
		for i = 1, n do it.gear[i] = panel({cls = {EmptySocket = true}, item = it, index = i - 1}) end
		w.inv[slot] = it
		while #row.kids <= slot do row.kids[#row.kids + 1] = panel({kids = {panel({id = "CellSockets"})}}) end
		row.kids[slot + 1].kids[1].kids = it.gear
		return it
	end
	function w.affix(name, idx, pid)
		local e = ent(name, idx)
		e.pid = pid
		w.affixes[#w.affixes + 1] = e
		return e
	end
	function w.fill(it, index, affix, ability)
		local gear = it.gear[index + 1]
		gear.cls.EmptySocket = nil
		gear.kids[1] = panel({id = "AugmentAbilityImage", src = "spellicons/" .. (ability or affix.name:sub(#PRE + 1)) .. ".png"})
		if w.mgr and not w.lag then w.rows[it][index + 1].m_hAffix = affix end
	end
	function w.manager()
		w.mgr, w.rows = ent("mgr", 4), {}
		w.user[w.mgr] = true
		w.mgr.m_vecItemState = {}
		for slot = 0, 5 do
			local it = w.inv[slot]
			if it then
				local socks = {}
				for i = 1, #it.gear do socks[i] = {m_hAffix = -1} end
				w.rows[it] = socks
				table.insert(w.mgr.m_vecItemState, {m_hItem = it, m_vecSocketState = socks})
			end
		end
	end
	function w.accept(t)
		w.fill(w.ents[t.dest_item], t.dest_socket, w.ents[t.affix])
	end
	env.Engine = {RunScript = function(js, p)
		if js:find("^open") then
			w.opens[#w.opens + 1] = w.now
			if w.next_card then
				w.show(w.next_card)
				w.open, grid.cls.ShowGrid = true, true
			end
		elseif js == "close" or js == "hide" then
			w.open, grid.cls.ShowGrid = false, nil
			w.show(nil)
		elseif js == "click" then
			w.clicks[#w.clicks + 1] = w.now
			if not w.no_click then
				w.fill(p.item, p.index, nil, w.card.ability)
				w.next_card = nil
				w.show(nil)
			end
		end
		return true
	end}
	function w.run(sec)
		local stop = w.now + sec
		while w.now < stop do
			w.now = w.now + 0.14
			B.tick_close_grid()
			B.check_socket_moves(w.now)
			if env.buyer.socket then env.socket_step() else B.try_auto_socket_loose(false) end
		end
	end
	function w.logged(text)
		local n = 0
		for _, s in ipairs(w.log) do if s:find(text, 1, true) then n = n + 1 end end
		return n
	end
	function w.count(idx)
		local n = 0
		for _, s in ipairs(w.sent) do if s.affix == idx then n = n + 1 end end
		return n
	end
	return w
end

local w_now
local CARD = {ability = "axe_berserkers_call_radius", lines = {"+80 Radius"}}

check("a starting affix goes into plain boots at once", function()
	local w = world()
	local boots = w.item(0, "item_boots", 10, 1)
	w.affix(CALL, 50)
	w.server = w.accept
	w.run(20)
	assert(#w.sent == 1 and w.sent[1].at < 1 and w.sent[1].dest_item == 10, "sends " .. #w.sent)
	assert(not boots.gear[1].cls.EmptySocket and w.logged("Socket 0 confirmed on item_boots") == 1, "not confirmed")
	w = world()
	w.item(0, "item_moon_shard", 10, 1)
	w.affix(CALL, 50)
	w.run(20)
	assert(#w.sent == 0, "a consumable took the affix")
end)

check("the socket window opened after a refused move is used", function()
	local w = world()
	local mail = w.item(0, "item_blade_mail", 10, 1)
	w.affix(CALL, 50)
	w.next_card = CARD
	w.run(10)
	assert(#w.sent == 1 and w.logged("Opening loose affix UI") == 1, "sends " .. #w.sent)
	assert(#w.clicks == 1 and not mail.gear[1].cls.EmptySocket, "the only free socket was not clicked, clicks " .. #w.clicks)
	w.run(60)
	assert(#w.sent == 1 and #w.clicks == 1, "placed affix handled again")
end)

check("a refused move retries on one shared hold", function()
	local w = world()
	w.item(0, "item_blade_mail", 10, 1)
	w.affix(CALL, 50)
	w.server = function(t) if #w.sent >= 2 then w.accept(t) end end
	w.run(20)
	assert(#w.sent == 1, "resent while the hold was running")
	w.run(15)
	assert(#w.sent == 2, "no second send within 35 s, sends " .. #w.sent)
	assert(w.logged("confirmed on item_blade_mail") == 1, "second send not confirmed")
end)

check("a server that always refuses gets six sends", function()
	local w = world()
	w.item(0, "item_blade_mail", 10, 1)
	w.affix(CALL, 50)
	w.run(1500)
	assert(#w.sent == 6, "sends " .. #w.sent)
	for i = 2, 6 do assert(w.sent[i].at - w.sent[i - 1].at >= 20, "sends too close") end
end)

check("manager rows given as tables hide socketed affixes", function()
	local w = world()
	local mail = w.item(0, "item_blade_mail", 10, 1)
	w.item(1, "item_heart", 11, 1)
	local old = w.affix(CALL, 50)
	w.affix(HUNGER, 60)
	w.manager()
	w.fill(mail, 0, old, "axe_icon")
	w.server = w.accept
	w.run(120)
	assert(w.count(50) == 0, "socketed affix sent")
	assert(w.count(60) == 1 and w.sent[1].dest_item == 11, "loose affix not sent once")
	assert(w.logged("item state type: table") == 1, "manager type not logged once")
end)

check("a socket the game reports as taken is never used again", function()
	local function stale(t)
		w_now.rows[w_now.ents[t.dest_item]][t.dest_socket + 1].m_hAffix = w_now.ents[t.affix]
	end
	local w = world()
	w_now = w
	w.item(0, "item_blade_mail", 10, 2)
	local old = w.affix(CALL, 50)
	w.manager()
	w.rows[w.inv[0]][1].m_hAffix = old
	w.affix(CALL, 60)
	w.server = stale
	w.run(40)
	assert(#w.sent == 1 and w.sent[1].affix == 60 and w.sent[1].dest_socket == 1, "the twin went into socket " .. tostring(w.sent[1] and w.sent[1].dest_socket))
	w = world()
	w_now = w
	w.item(0, "item_blade_mail", 10, 3)
	w.manager()
	w.server = stale
	w.affix(CALL, 50)
	w.run(20)
	w.run(320)
	w.affix(CALL, 60)
	w.run(30)
	assert(#w.sent == 2 and w.sent[1].dest_socket ~= w.sent[2].dest_socket, "twins share a socket, sends " .. #w.sent)
	w = world()
	w_now = w
	w.item(0, "item_blade_mail", 10, 1)
	w.manager()
	w.rows[w.inv[0]][1].m_hAffix = w.affix(CALL, 50)
	w.affix(CALL, 60)
	w.next_card = CARD
	w.run(60)
	assert(#w.sent == 0 and #w.clicks == 0, "a full item was overwritten, sends " .. #w.sent .. " clicks " .. #w.clicks)
	w_now = nil
end)

check("an own reward affix is placed directly only with a working manager", function()
	local function case(pid, mgr, socketed, lag)
		local w = world()
		local mail = w.item(0, "item_blade_mail", 10, 2)
		local a = w.affix(TONKO, 50, pid)
		if mgr then w.manager() end
		if socketed then w.fill(mail, 0, a) end
		w.lag, w.server = lag, w.accept
		w.run(200)
		return #w.sent, w.sent[1] and w.sent[1].at, #w.opens
	end
	local n, at = case(3, true)
	assert(n == 1 and at < 1, "own reward sends " .. n)
	assert(case(5, true) == 0, "teammate reward sent")
	assert(case(-1, true) == 0, "ownerless reward sent")
	local sends, _, opens = case(3, false)
	assert(sends == 0 and opens > 0, "own reward without a manager must use the window")
	assert(case(3, true, true) == 0, "socketed reward sent")
	assert(case(3, true, false, true) == 1, "reward resent while the manager lags")
end)

check("an already socketed reward affix leaves the shop scan quiet", function()
	for _, pid in ipairs({3, 5}) do for _, mgr in ipairs({true, false}) do
		local w = world()
		local mail = w.item(0, "item_blade_mail", 10, 2)
		local a = w.affix(TONKO, 50, pid)
		if mgr then w.manager() end
		w.fill(mail, 0, a)
		local n, read = 0, w.env.affix_set
		w.env.affix_set = function(...) n = n + 1 return read(...) end
		w.run(300)
		local tag = "owner " .. pid .. " manager " .. tostring(mgr)
		assert(n <= 60 and #w.B.loose_queue == 0, tag .. " scans " .. n)
		assert(#w.sent == 0 and #w.opens == 0, tag .. " touched the affix")
		w.affix(CALL, 60)
		w.server = w.accept
		w.run(20)
		assert(w.count(60) == 1 and w.count(50) == 0, tag .. " new affix sends " .. w.count(60))
	end end
end)

check("a reward affix taken back out of a socket is placed again", function()
	local w = world()
	local mail = w.item(0, "item_blade_mail", 10, 2)
	local a = w.affix(TONKO, 50, 3)
	w.manager()
	w.fill(mail, 0, a)
	w.run(30)
	w.rows[mail][1].m_hAffix = -1
	mail.gear[1].cls.EmptySocket, mail.gear[1].kids = true, {}
	w.server = w.accept
	w.run(20)
	assert(w.count(50) == 1, "sends " .. w.count(50))
end)

check("a cooldown reduction card is not closed as cursed", function()
	local function case(line)
		local w = world()
		local mail = w.item(0, "item_blade_mail", 10, 2)
		w.affix(CALL, 50)
		w.next_card = CARD
		w.run(12)
		assert(#w.sent == 1 and mail.gear[1].cls.EmptySocket ~= mail.gear[2].cls.EmptySocket, "first affix not placed")
		w.affix(TONKO, 60, 3)
		w.next_card = {title = "Tonko", ability = "event_npc_tonko_aoe_bonus", lines = {line}}
		w.run(80)
		return w.logged("Eldritch"), not mail.gear[1].cls.EmptySocket and not mail.gear[2].cls.EmptySocket
	end
	local cursed, placed = case("+9% Cooldown Reduction")
	assert(cursed == 0 and placed, "cursed closes " .. cursed .. " placed " .. tostring(placed))
	cursed, placed = case("+12% Cooldown")
	assert(cursed > 0 and not placed, "a real penalty was placed")
end)

check("card reading separates reductions from penalties", function()
	local w = world()
	local function rarity(line)
		w.show({title = "Card", lines = {line}})
		return w.env.read_augment(w.grid.kids[2]).rarity
	end
	for _, line in ipairs({"+9% Cooldown Reduction", "+9% к сокращению перезарядки", "+9% к снижению перезарядки", "+9% уменьшение перезарядки", "-12% Cooldown", "+10 Strength"}) do
		assert(rarity(line) == 1, "false curse: " .. line)
	end
	for _, line in ipairs({"+12% Cooldown", "+12% перезарядка", "+10% damage taken", "-5 Strength"}) do
		assert(rarity(line) == -3, "missed curse: " .. line)
	end
end)

check("the orb feature is gone while normal orb use stays", function()
	for _, s in ipairs({"orb_pump", "orb_probe", "OrbPump", "OrbProbe", "Invoker Orb", "Orb Probe", "B.orb_on", "B.orb_affix", "ORB_AFFIX", "cap_orb",
		"orb_slots", "orb_auto", "autotest", "_emp_view", "B.between_rounds", "M.tricks", "PAGES.tricks", "Go to tricks"}) do
		assert(not src:find(s, 1, true), "left over: " .. s)
	end
	for _, s in ipairs({"invoker_auto_orbs", "invoker_minimal_orbs", "Local Test Cheats", "function B.local_cheats_apply("}) do
		assert(src:find(s, 1, true), "missing: " .. s)
	end
end)

check("a quas level affix keeps a normal value with the old switch saved on", function()
	local B = {affix_name = function(a) return PRE .. a.ability end, inactive_affix = no, stats_view = none, plan_index = none,
		clamp = function(x, a, b) return math.max(a, math.min(b, x)) end,
		scroll_s_tier = no, augment_relic = none, core_part_of = none, target_relic_part = none, affix_tier = none, kunkka_sabre = no, is_other_hero_ability = no}
	local env = setmetatable({B = B, ui = {orb_pump = {Get = yes}}, hero_key = function() return "invoker" end, line_gold = function() return 300 end,
		line_factor = function() return 1 end, ability_factor = function() return 1.2, true end, LEVEL_GOLD = {280, 480, 900}, ITEM_DATA = {}, HERO_PLAN = {}, plan = function() return {abilities = {}} end,
		upper = string.upper, STATS = {match_augment = none}, Heroes = {GetLocal = none}, ACH = {}}, {__index = _G})
	env.ITEM_IDS = {}
	if src:find("B.ORB_AFFIX = {", 1, true) then
		import(env, "B.ORB_AFFIX = {", "\n}\n", "\n}\n")
		whole(env, "function B.orb_affix(")
		whole(env, "function B.orb_on(")
	end
	whole(env, "local function augment_worth(")
	local aug = {ability = "invoker_quas_level", rarity = 2, lines = {"+1 Quas Level"}}
	local w = env.augment_worth(aug, nil, {w = {}, effect = {}}, nil, nil)
	assert(w > 0 and w < 10000, "worth " .. tostring(w))
	aug.rarity = -3
	assert(env.augment_worth(aug, nil, {w = {}, effect = {}}, nil, nil) < 0, "cursed affix valued")
end)

local function trainer(o)
	local orders, handles = {}, {}
	local key = o.hero
	local run = {train_blocked = {}, objectives = {}, encounter = ""}
	for i, a in ipairs(o.abilities) do
		handles[i] = {name = key .. "_" .. a[1], ult = a.ult, level = a.level or 0, up = a.up ~= false, idx = 100 + i}
	end
	local hero = {name = "npc_dota_hero_" .. key}
	local order_list = {}
	for i, n in ipairs(o.order) do order_list[i] = key .. "_" .. n end
	local env = setmetatable({run = run, plates = {}, ext = {}, HERO_PLAN = {}, now = function() return 50 end,
		ui = {ported_extra = {Get = function() return o.extra ~= false end}}, fight = {skipped = no, spell_info = none},
		STATS = {view = function() return {data = {skill_order = order_list}} end},
		ORDER = {DOTA_UNIT_ORDER_TRAIN_ABILITY = 11}, Log = {Write = none},
		order = function(kind, _, _, ab) orders[#orders + 1] = {kind, ab.name} end,
		Hero = {GetAbilityPoints = function() return 1 end},
		Modifier = {GetName = function(m) return m end},
		Entity = {GetIndex = function(e) return e.idx end},
		Ability = {GetName = function(a) return a.name end, GetLevel = function(a) return a.level end, IsHidden = no,
			CanBeUpgraded = function(a) return a.up end, IsUltimate = function(a) return a.ult == true end},
		NPC = {GetCurrentLevel = function() return o.level or 1 end, GetUnitName = function(h) return h.name end, GetItem = none,
			GetAbilityByIndex = function(_, i) return handles[i + 1] end,
			GetAbility = function(_, n) for _, a in ipairs(handles) do if a.name == n then return a end end end,
			GetModifiers = function() return {} end,
			HasModifier = function(_, m) return o.relic ~= nil and m == "modifier_item_dark_carnival_relic_" .. o.relic end}}, {__index = _G})
	whole(env, "local function hero_key(hero)")
	import(env, "plates.SOUV = {", "\n}\n", "\n}\n")
	import(env, "function fight.has_relic(", "\nfunction fight.combat_health(")
	import(env, "function plates.skill_open(", "\nlocal function nearest_npc(")
	run.skill_prize = {hero = hero, start = 1, done = true}
	env.level_up(hero)
	return #orders == 1 and orders[1][1] == 11 and orders[1][2] or nil
end

check("souvenir and hero openers come before the statistics order", function()
	local function largo(o)
		o.hero, o.order = "largo", {"frogstomp", "catchy_lick", "croak_of_genius", "amphibian_rhapsody"}
		o.abilities = {{"catchy_lick"}, {"frogstomp"}, {"croak_of_genius"}, {"amphibian_rhapsody", ult = true, up = o.up, level = o.ult_level}}
		return trainer(o)
	end
	local got = largo({relic = "stomping_metronome"})
	assert(got == "largo_amphibian_rhapsody", "Largo opened " .. tostring(got))
	got = largo({up = false})
	assert(got == "largo_frogstomp", "locked ultimate " .. tostring(got))
	got = largo({ult_level = 1, up = false, level = 2})
	assert(got == "largo_frogstomp", "learned ultimate " .. tostring(got))
	got = largo({extra = false})
	assert(got == "largo_frogstomp", "switch off " .. tostring(got))
	local void = {hero = "void_spirit", order = {"aether_remnant", "dissimilate"},
		abilities = {{"aether_remnant"}, {"dissimilate"}, {"resonant_pulse"}, {"astral_step", ult = true}}, relic = "dimensional_blade"}
	got = trainer(void)
	assert(got == "void_spirit_astral_step", "Void Spirit opened " .. tostring(got))
	void.relic = "rift_aid_kit"
	got = trainer(void)
	assert(got == "void_spirit_dissimilate", "Void Spirit support opened " .. tostring(got))
	local sniper = {hero = "sniper", order = {"shrapnel", "headshot"},
		abilities = {{"shrapnel"}, {"headshot"}, {"take_aim"}, {"assassinate", ult = true}}, relic = "training_scope"}
	got = trainer(sniper)
	assert(got == "sniper_assassinate", "Sniper opened " .. tostring(got))
	sniper.relic = "neutral_trinket"
	got = trainer(sniper)
	assert(got == "sniper_shrapnel", "neutral souvenir changed the order: " .. tostring(got))
end)

if #failed > 0 then error("bugs_shop:\n" .. table.concat(failed, "\n"), 0) end
print("bugs_shop ok")
