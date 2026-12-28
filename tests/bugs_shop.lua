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

local function stash(w, cards)
	w.shown, w.no_click = {}, true
	w.B.OPEN_LOOSE_AUG_JS = "open __DC_IDX__ skip[__DC_SKIP__]"
	local run = w.env.Engine.RunScript
	w.env.Engine.RunScript = function(js, p)
		if not js:find("^open") then
			w.touched = w.touched or (js == "click" or js == "cell") and p
			return run(js, p)
		end
		w.opens[#w.opens + 1] = w.now
		local list, skip = {}, {}
		for pos in (js:match("skip%[([%d,]*)%]") or ""):gmatch("%d+") do skip[tonumber(pos)] = true end
		for i, card in ipairs(cards) do if not skip[i - 1] then list[#list + 1] = card end end
		if #list == 0 then return true end
		local card = list[tonumber(js:match("^open (%d+)")) % #list + 1]
		w.shown[#w.shown + 1] = card.ability
		w.show(card)
		w.open, w.grid.cls.ShowGrid = true, true
		return true
	end
end
local function prompt(w, card)
	w.show(card)
	w.open, w.grid.cls.ShowGrid = true, true
end
local function times(w, ability)
	local n = 0
	for _, a in ipairs(w.shown) do if a == ability then n = n + 1 end end
	return n
end

check("the prompt tries every own twin before clicking", function()
	local w = world()
	local mail = w.item(0, "item_blade_mail", 10, 3)
	w.fill(mail, 0, w.affix(CALL, 50))
	w.affix(CALL, 60)
	stash(w, {})
	w.server = function(t) if t.affix == 60 then w.accept(t) end end
	prompt(w, CARD)
	w.run(16)
	assert(not w.touched, "clicked before both twins were sent")
	assert(w.count(50) == 1 and w.count(60) == 1 and not mail.gear[3].cls.EmptySocket, "sends " .. w.count(50) .. "/" .. w.count(60))
end)

check("the prompt never moves a teammate's twin", function()
	local w = world()
	w.item(0, "item_blade_mail", 10, 3)
	w.affix(TONKO, 40, 5)
	w.affix(TONKO, 50, 3)
	stash(w, {})
	w.server = w.accept
	prompt(w, {ability = "event_npc_tonko_aoe_bonus", lines = {"+10 AoE"}})
	w.run(16)
	assert(w.count(40) == 0 and w.count(50) == 1, "sends " .. w.count(40) .. "/" .. w.count(50))
	w = world()
	local mate = w.ent("npc_dota_hero_lina", 7)
	w.env.Heroes.GetAll = function() return {w.hero, mate} end
	w.item(0, "item_blade_mail", 10, 3)
	w.affix(TONKO, 40)
	w.affix(TONKO, 50)
	stash(w, {})
	prompt(w, {ability = "event_npc_tonko_aoe_bonus", lines = {"+10 AoE"}})
	w.run(16)
	assert(#w.sent == 0, "an augment of an unknown owner was sent")
end)

check("a new augment is opened after the earlier ones used up their tries", function()
	local w = world()
	w.item(0, "item_blade_mail", 10, 3)
	local cards = {}
	for i = 1, 3 do cards[i] = {ability = "event_npc_tonko_aoe_bonus", title = "Cursed " .. i, lines = {"+12% Cooldown"}} end
	stash(w, cards)
	local function scan(sec)
		for _ = 1, sec / 10 do
			w.B.tray_next = 0
			if not w.open and not w.B.socket_move then w.B.open_loose_ui("tray", w.now) end
			w.run(10)
		end
	end
	scan(120)
	assert(#w.shown == 3, "opened " .. #w.shown)
	cards[4] = CARD
	w.affix(CALL, 50)
	w.server = w.accept
	w.B.loose_fail = {[50] = w.now + 1000}
	scan(60)
	assert(#w.shown == 4 and w.shown[4] == CARD.ability, "the new augment was not opened, " .. #w.shown)
end)

check("a bought scroll with a new twin nearby is placed by message", function()
	local w = world()
	w.item(0, "item_blade_mail", 10, 3)
	local job = {before = {}, until_t = 2.8, aug = {ability = "axe_berserkers_call_radius", lines = {}}}
	w.env.buyer.socket = job
	w.affix(CALL, 50)
	w.affix(CALL, 60)
	stash(w, {})
	w.server = function(t) if t.affix == 60 then w.accept(t) end end
	w.run(14)
	assert(w.count(50) == 1 and w.count(60) == 1 and #w.opens == 0, "sends " .. #w.sent .. " opens " .. #w.opens)
	assert(w.logged("confirmed on item_blade_mail") == 1 and not w.env.buyer.socket, "not confirmed")
end)

check("an unanswered prompt writes one full line", function()
	local w = world()
	local mail = w.item(0, "item_blade_mail", 10, 1)
	mail.gear[1].id = "Gear0"
	mail.gear[1].GetClassList = function() return {"Socket", "EmptySocket"} end
	w.affix(CALL, 50)
	stash(w, {})
	local card = {title = "Call", ability = CARD.ability, lines = CARD.lines}
	prompt(w, card)
	w.run(40)
	local line, n = nil, 0
	for _, s in ipairs(w.log) do if s:find("prompt unanswered", 1, true) and s:find("title=", 1, true) then line, n = s, n + 1 end end
	assert(n == 1, "full lines " .. n)
	for _, part in ipairs({"title=Call", "ability=axe_berserkers_call_radius", "candidates=1", "usable(id:misses)=50:3", "tried=50", "item=item_blade_mail", "socket=0", "Panel#Gear0[Socket EmptySocket]"}) do
		assert(line:find(part, 1, true), part .. " missing in " .. line)
	end
end)

check("a failed or cursed augment waits for the next shop or a new socket", function()
	local w = world()
	w.env.SHOPKEEPER = "keeper"
	w.item(0, "item_blade_mail", 10, 2)
	w.affix(CALL, 50)
	stash(w, {{ability = "event_npc_tonko_aoe_bonus", lines = {"+12% Cooldown"}}, CARD})
	local open = w.B.open_loose_ui
	local function scan(sec)
		for i = 1, sec / 10 do
			w.B.last_inv_sig = "changed" .. i
			w.B.tray_next = 0
			if not w.open and not w.B.socket_move then open(w.logged("(1/3)") == 0 and "loose#50" or "tray@" .. i, w.now) end
			w.run(10)
		end
	end
	scan(400)
	assert(times(w, "event_npc_tonko_aoe_bonus") == 1, "cursed opened " .. times(w, "event_npc_tonko_aoe_bonus"))
	assert(times(w, CARD.ability) == 1, "failed opened " .. times(w, CARD.ability))
	w.item(1, "item_heart", 11, 1)
	scan(200)
	assert(times(w, "event_npc_tonko_aoe_bonus") == 1, "cursed opened again after a new item")
	assert(times(w, CARD.ability) == 2, "no second try after a new item, " .. times(w, CARD.ability))
	w.env.dialog = {npc = "keeper", opened = w.now}
	scan(200)
	assert(times(w, "event_npc_tonko_aoe_bonus") == 2 and times(w, CARD.ability) == 3, "the next shop did not allow one more try")
end)

check("a confirmed socket is remembered without the affix manager", function()
	local function placed(sockets)
		local w = world()
		local mail = w.item(0, "item_blade_mail", 10, sockets)
		w.affix(CALL, 50)
		w.server = w.accept
		w.run(10)
		assert(#w.sent == 1 and w.sent[1].dest_socket == 0 and not w.mgr, "first augment not placed")
		mail.gear[1].cls.EmptySocket, mail.gear[1].kids = true, {}
		return w, mail
	end
	local w = placed(2)
	w.run(320)
	w.affix(CALL, 60)
	w.run(10)
	assert(#w.sent == 2 and w.sent[2].dest_socket == 1, "the twin went into socket " .. tostring(w.sent[2] and w.sent[2].dest_socket))
	w = placed(2)
	w.affix(CALL, 60)
	stash(w, {})
	prompt(w, CARD)
	w.run(3)
	assert(#w.sent == 2 and w.sent[2].dest_socket == 1, "the open window ignored the record")
	w = placed(1)
	w.run(320)
	w.affix(CALL, 60)
	w.run(90)
	assert(w.count(60) >= 1, "a free socket stayed blocked")
	w = placed(1)
	local loose = w.ents[50]
	w.inv[8] = loose
	w.B.filled_socks = nil
	assert(w.env.read_grid(true).cells[1].sockets[1].empty, "the record outlived its augment")
	w = placed(1)
	w.ents[10] = nil
	w.item(0, "item_blade_mail", 10, 1)
	w.B.filled_socks = nil
	assert(w.env.read_grid(true).cells[1].sockets[1].empty, "the record outlived its item")
end)

local AOE = {ability = "event_npc_tonko_aoe_bonus", lines = {"+10 AoE"}}
local CURSED = {ability = "event_npc_tonko_aoe_bonus", lines = {"+12% Cooldown"}}

check("an augment of an unknown owner opened from the stash is sent by message", function()
	local w = world()
	w.item(0, "item_blade_mail", 10, 3)
	w.affix(TONKO, 40)
	stash(w, {AOE})
	w.server = w.accept
	w.run(60)
	assert(w.count(40) == 1 and #w.opens == 1 and w.logged("confirmed on item_blade_mail") == 1, "sends " .. #w.sent .. " opens " .. #w.opens)
	w.run(100)
	w.affix(TONKO, 50)
	prompt(w, AOE)
	w.run(16)
	assert(w.count(40) == 1 and w.count(50) == 1, "the landed twin was moved again, sends " .. w.count(40) .. "/" .. w.count(50))
	w = world()
	local mate = w.ent("npc_dota_hero_lina", 7)
	w.env.Heroes.GetAll = function() return {w.hero, mate} end
	w.item(0, "item_blade_mail", 10, 3)
	w.affix(TONKO, 40)
	w.affix(TONKO, 50)
	stash(w, {AOE})
	w.run(60)
	assert(#w.shown > 0 and #w.sent == 0, "an ambiguous augment was sent")
	assert(w.touched, "an ambiguous augment was not clicked")
	w.touched = nil
	w.affix(TONKO, 60)
	w.B.loose_next, w.B.socket_retry_at = 0, 0
	prompt(w, AOE)
	w.run(16)
	assert(w.touched and #w.sent == 0, "a new ambiguous augment was not clicked")
end)

check("an augment given up or taken out of its socket is sent from the prompt again", function()
	local w = world()
	w.item(0, "item_blade_mail", 10, 1)
	w.affix(CALL, 50)
	w.run(1500)
	assert(w.count(50) == 6, "sends " .. w.count(50))
	stash(w, {})
	w.server = w.accept
	prompt(w, CARD)
	w.run(16)
	assert(w.count(50) == 7 and w.logged("confirmed on item_blade_mail") == 1, "the given up augment was not sent")
	w.run(100)
	local gear = w.inv[0].gear[1]
	gear.cls.EmptySocket, gear.kids = true, {}
	w.run(400)
	prompt(w, CARD)
	w.run(16)
	assert(w.count(50) == 8, "the augment taken out was not sent, sends " .. w.count(50))
end)

check("a failed twin is not sent again after another card", function()
	local w = world()
	w.item(0, "item_blade_mail", 10, 3)
	w.affix(CALL, 50)
	w.B.loose_fail = {[50] = 1e9}
	stash(w, {})
	w.run(1)
	w.B.loose_fail = {}
	prompt(w, CARD)
	w.run(40)
	assert(w.logged("prompt unanswered") == 1 and w.count(50) >= 1, "the first prompt did not fail")
	w.B.loose_next, w.B.socket_retry_at = 0, 0
	prompt(w, CURSED)
	w.run(4)
	prompt(w, AOE)
	w.run(40)
	w.B.loose_next, w.B.socket_retry_at, w.B.loose_fail = 0, 0, {}
	local sends = w.count(50)
	prompt(w, CARD)
	w.run(3)
	assert(not w.open and w.count(50) == sends, "sends " .. sends .. " then " .. w.count(50))
end)

check("a failed prompt does not stop a newly received twin", function()
	for _, own in ipairs({true, false}) do
		local w = world()
		w.item(0, "item_blade_mail", 10, 3)
		local name, card, pid = own and CALL or TONKO, own and CARD or AOE, not own and 3 or nil
		w.affix(name, 50, pid)
		stash(w, {})
		prompt(w, card)
		w.run(40)
		assert(w.logged("prompt unanswered") >= 1 and not w.open, "the first prompt did not fail")
		w.B.loose_next, w.B.socket_retry_at = 0, 0
		local sends = w.count(50)
		prompt(w, card)
		w.run(3)
		assert(not w.open and w.count(50) == sends, "an idle window stayed open")
		w.affix(name, 60, pid)
		w.B.loose_next, w.B.socket_retry_at = 0, 0
		w.server = function(t) if t.affix == 60 then w.accept(t) end end
		prompt(w, card)
		w.run(3)
		assert(w.count(60) == 1 and w.count(50) == sends, "sends " .. w.count(50) .. "/" .. w.count(60))
	end
end)

check("a failed prompt has tried every usable twin", function()
	local w = world()
	w.item(0, "item_blade_mail", 10, 6)
	for idx = 50, 54 do w.affix(CALL, idx) end
	stash(w, {})
	w.server = function(t) if t.affix == 54 then w.accept(t) end end
	prompt(w, CARD)
	w.run(40)
	assert(w.count(54) == 1 and not w.touched, "the last twin was not sent, sends " .. #w.sent)
end)

check("a good card is placed after a cursed one of the same ability", function()
	local w = world()
	w.item(0, "item_blade_mail", 10, 3)
	stash(w, {})
	prompt(w, CURSED)
	w.run(10)
	assert(not w.open and #w.sent == 0, "the cursed card was not closed")
	w.affix(TONKO, 40, 3)
	w.server = w.accept
	prompt(w, AOE)
	w.run(9)
	assert(w.count(40) == 1, "sends " .. w.count(40))
end)

check("cursed cards do not use up the stash openings", function()
	local w = world()
	w.item(0, "item_blade_mail", 10, 3)
	local cards = {}
	for i = 1, 4 do cards[i] = CURSED end
	cards[5] = CARD
	stash(w, cards)
	for _ = 1, 30 do
		w.B.tray_next = 0
		if not w.open and not w.B.socket_move then w.B.open_loose_ui("tray", w.now) end
		w.run(10)
	end
	assert(times(w, CARD.ability) == 1 and times(w, CURSED.ability) == 4, "shown " .. times(w, CARD.ability) .. "/" .. times(w, CURSED.ability))
	assert(#w.opens <= 8, "opens " .. #w.opens)
end)

check("a remembered socket is released when nothing else can take the augment", function()
	local function emptied(host, idx, name, sockets)
		local w = world()
		w.env.ITEM_IDS[PRE .. "support_all"] = 4
		local mail = w.item(0, "item_blade_mail", 10, sockets)
		w.item(1, host, 11, 1)
		if host == "item_heart" then w.fill(w.inv[1], 0, w.ent(HUNGER, 90)) end
		w.affix(CALL, 50)
		w.server = w.accept
		w.run(10)
		assert(w.count(50) == 1 and w.sent[1].dest_item == 10, "first augment not placed")
		mail.gear[1].cls.EmptySocket, mail.gear[1].kids = true, {}
		if host == "item_heart" then w.inv[1].gear[1].cls.EmptySocket, w.inv[1].gear[1].kids = true, {} end
		w.run(320)
		w.affix(name, idx, 3)
		return w
	end
	local w = emptied("item_moon_shard", 60, CALL, 1)
	w.run(120)
	assert(w.count(60) == 1, "an empty socket on an unused item blocked the release, sends " .. w.count(60))
	w = emptied("item_heart", 60, PRE .. "support_all", 1)
	w.run(200)
	assert(w.B.sock_memory["10:0"], "the record was dropped for an augment that does not fit it")
	w = emptied("item_heart", 60, PRE .. "support_all", 2)
	w.fill(w.inv[0], 1, w.ent(HUNGER, 91))
	stash(w, {{ability = "support_all", lines = {"+10 AoE"}}})
	w.run(400)
	assert(w.count(60) == 1 and w.sent[2].dest_item == 10 and w.sent[2].dest_socket == 0, "a free socket stayed blocked by one that cannot take the augment")
end)

check("a scroll twin goes into the only free socket after the first is refused", function()
	local w = world()
	w.item(0, "item_blade_mail", 10, 1)
	w.env.buyer.socket = {before = {}, until_t = 2.8, aug = {ability = "axe_berserkers_call_radius", lines = {}}}
	w.affix(CALL, 50)
	w.affix(CALL, 60)
	stash(w, {})
	w.server = function(t) if t.affix == 60 then w.accept(t) end end
	w.run(14)
	assert(w.count(50) == 1 and w.count(60) == 1 and w.logged("confirmed on item_blade_mail") == 1, "sends " .. w.count(50) .. "/" .. w.count(60))
end)

check("an augment for this hero owned by a teammate is never sent", function()
	local w = world()
	w.item(0, "item_blade_mail", 10, 3)
	w.affix(CALL, 50, 7)
	stash(w, {})
	prompt(w, CARD)
	w.run(4)
	assert(w.count(50) == 0, "sent from the prompt")
	w.run(120)
	assert(#w.sent == 0 and #w.opens == 0, "sends " .. #w.sent .. " opens " .. #w.opens)
	w.affix(CALL, 60, 3)
	w.server = w.accept
	w.run(20)
	assert(w.count(60) == 1 and w.count(50) == 0, "the own twin was not placed")
	for pid, want in pairs({[7] = 0, [3] = 1}) do
		w = world()
		w.item(0, "item_blade_mail", 10, 1)
		w.affix(CALL, 50, pid)
		w.manager()
		w.now = 20
		whole(w.env, "function B.final_loose(")
		w.B.final_loose(w.now, w.hero)
		assert(w.count(50) == want, "last shop sends " .. w.count(50) .. " for owner " .. pid)
	end
end)

check("an open socket window without an augment raises no error", function()
	local w = world()
	w.item(0, "item_blade_mail", 10, 2)
	prompt(w, nil)
	local view = w.env.read_grid()
	assert(view and not view.placing and w.env.socket_advice(view, {}) == nil, "advice without an augment")
	assert(view.cells[1].inactive == false, "cell labels were skipped")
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
