local f = assert(io.open(assert(arg[1]), "rb"))
local src = f:read("a"):gsub("\r\n", "\n")
f:close()
local function span(first, last)
	local i = assert(src:find(first, 1, true), first)
	local j = assert(src:find(last, i + #first - 1, true), last)
	return i, j
end
local function fragment(first, last, env, tail, head)
	local i, j = span(first, last)
	return assert(load((head or "") .. src:sub(i, j - 1) .. (tail or ""), "r60", "t", setmetatable(env, {__index = _G})))()
end
local function import(env, first, last, tail, head)
	local i, j = span(first, last)
	local body = ("\n" .. src:sub(i, j - 1)):gsub("\nlocal function ", "\nfunction ")
	return assert(load((head or "") .. body .. (tail or ""), "r60", "t", env))()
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

local function extraction(pid, mode)
	local w = world()
	local mail = w.item(0, "item_blade_mail", 10, 2)
	local a = w.affix(TONKO, 50, pid)
	w.manager()
	if pid == 3 then w.server = w.accept else w.fill(mail, 0, a) end
	w.run(40)
	local first = w.count(50)
	assert(not mail.gear[1].cls.EmptySocket, "control: affix never landed")
	assert(first == (pid == 3 and 1 or 0), "sends before extraction " .. first)
	w.server = w.accept
	if mode == "out" then
		w.rows[mail][1].m_hAffix = -1
		mail.gear[1].cls.EmptySocket, mail.gear[1].kids = true, {}
	elseif mode == "blind" then
		w.mgr.m_vecItemState = {}
		mail.gear[1].cls.EmptySocket, mail.gear[1].kids = true, {}
	elseif mode == "gone" then
		w.inv[0] = nil
		w.ents[10] = nil
		w.item(0, "item_heart", 11, 1)
		w.mgr.m_vecItemState = {{m_hItem = w.inv[0], m_vecSocketState = {{m_hAffix = -1}}}}
	elseif mode == "moved" then
		local heart = w.item(1, "item_heart", 11, 2)
		w.rows[heart] = {{m_hAffix = a}, {m_hAffix = -1}}
		table.insert(w.mgr.m_vecItemState, {m_hItem = heart, m_vecSocketState = w.rows[heart]})
		w.rows[mail][1].m_hAffix = -1
		mail.gear[1].cls.EmptySocket, mail.gear[1].kids = true, {}
		heart.gear[1].cls.EmptySocket = nil
	end
	w.run(360)
	return w.count(50) - first, w
end

check("an auto-placed reward affix taken out of its socket is placed again", function()
	local again, w = extraction(3, "out")
	assert(again == 1, "sends after extraction " .. again)
	assert(w.rows[w.inv[0]][1].m_hAffix ~= -1 or w.rows[w.inv[0]][2].m_hAffix ~= -1, "affix not back in a socket")
end)

check("a foreign reward affix taken out of an own item is placed again", function()
	for _, pid in ipairs({5, -1}) do
		local again = extraction(pid, "out")
		assert(again == 1, "owner " .. pid .. " sends after extraction " .. again)
	end
end)

check("an affix taken out right after it landed is placed again, the second time too", function()
	local function out(w)
		w.rows[w.inv[0]][1].m_hAffix = -1
		local gear = w.inv[0].gear[1]
		gear.cls.EmptySocket, gear.kids = true, {}
	end
	for _, wait in ipairs({0.6, 2, 5}) do
		local w = world()
		w.item(0, "item_blade_mail", 10, 2)
		w.affix(TONKO, 50, 3)
		w.manager()
		w.server = w.accept
		w.run(0.5)
		assert(w.count(50) == 1, "control: first placement " .. w.count(50))
		out(w)
		w.run(60)
		assert(w.count(50) == 2, "taken out at once: sends " .. w.count(50))
		out(w)
		local sent = w.count(50)
		while w.count(50) == sent and w.now < 200 do w.run(0.14) end
		w.run(wait)
		out(w)
		w.run(60)
		assert(w.count(50) == 4, "taken out " .. wait .. " s after the new placement: sends " .. w.count(50))
		w.run(120)
		assert(w.count(50) == 4, "control: a landed affix was sent again " .. w.count(50))
	end
end)

check("a manager that has not caught up with a landed affix does not trigger a second placement", function()
	local w = world()
	local mail = w.item(0, "item_blade_mail", 10, 2)
	local a = w.affix(TONKO, 50, 3)
	w.manager()
	w.server, w.lag = w.accept, true
	w.run(9)
	assert(w.count(50) == 1, "sent while the manager lags " .. w.count(50))
	w.rows[mail][1].m_hAffix = a
	w.run(60)
	assert(w.count(50) == 1, "sent after the manager caught up " .. w.count(50))
end)

check("a socketed affix is never sent again", function()
	for _, pid in ipairs({3, 5}) do
		for _, mode in ipairs({"stay", "blind", "moved", "gone"}) do
			local again = extraction(pid, mode)
			assert(again == 0, mode .. " owner " .. pid .. " sends " .. again)
		end
	end
end)

local function cut(first, last)
	local i, j = span(first, last)
	return src:sub(i, j - 1)
end
local REAL_DATA = assert(load(cut("local ITEM_DATA = {", "local SHARD_OF = {") .. "return ITEM_DATA", "data", "t", {}))()
local VENO = {skill = "venomancer_snakekiss", n = 1011, boots = "dc_boots_of_bearing",
	core = {"octarine_core", "wind_waker", "dc_trident", "ultimate_scepter", "dc_trickster_cloak", "dc_spell_prism"},
	open = {"wind_lace", "ring_of_regen", "fluffy_hat"}}

local function route_kit(opts)
	opts = opts or {}
	local hero = {}
	local now = 0
	local shared = {round_num = opts.round or 10}
	local ui = {adaptive = {Get = function() return opts.adaptive ~= false end}, shop_mode = {Get = function() return opts.mode or 0 end},
		protect = {Get = no}}
	local B = {NEVER_BUY = {}, EARLY_JUNK = {}, wanted = no, wanted_list = function() return {} end, excluded = no,
		purchase_block = no, keep_pin = no, target_relic = no, is_banned_item = no, held_relics = function() return {} end,
		owned_affixes = function() return {} end, learned_spells = function() return {} end, paid_toward = function() return 0 end,
		all_parts = function() return {} end, pve_profiles = {}, boss_hint = function() end,
		item_cost = function(n, fb) return REAL_DATA[n] and REAL_DATA[n].c or fb or 0 end,
		clamp = function(x, a, b) return math.max(a, math.min(b, x)) end, count_owned = function() return 0 end}
	local env = {B = B, item_worth = function() return 1000 end, ACH = {is_target_relic = no}, ITEM_DATA = REAL_DATA, TOOL_GOLD = {}, ui = ui, os = {clock = function() return now end},
		hero_key = function() return opts.hero or "venomancer" end, ATTRIBUTE = {}, Hero = {GetPrimaryAttribute = function() end}, strip_dc = function(n) return (n:gsub("_dc$", "")) end,
		plan = function() return {bp_route = opts.route or VENO, confidence = 1, items = {}} end,
		Heroes = {GetLocal = function() return hero end, GetAll = function() return {hero} end},
		Entities = {Contains = function(e) return e ~= nil end},
		Engine = {IsInGame = yes, GetLevelNameShort = function() return "camp" end},
		__require = function(name)
			if name == "assets.dc_shared" then return shared end
			if name == "assets.dc_fight" then return {entities = function() return {} end, ITEMS = {}} end
			return {}
		end,
		NPC = {GetMaxMana = function() return 1000 end, GetMana = function() return 1000 end, GetModifiers = function() return {} end,
			GetItemByIndex = function() end, IsIllusion = no, IsRanged = yes, GetUnitName = function() return "npc_dota_hero_venomancer" end},
		Entity = {GetHealth = function() return 1000 end, GetMaxHealth = function() return 1000 end, GetTeamNum = function() return 2 end,
			IsAlive = yes, GetIndex = function(e) return e and e.idx end, GetField = function() end, GetClassName = function() end},
		SOUVENIR_TIER = {}}
	fragment("B.SKILL_AXES_DEFAULT = {", "function B.hw_mult(", env)
	B.skill_axes = function() return {} end
	B.owned_affixes, B.learned_spells = function() return {} end, function() return {} end
	fragment("B.SEMI_COMPONENTS = {", "function B.plan_index(", env)
	fragment("B.BOOT_SIBLING_BRANCH = {", "function B.pair_upgrade_info(", env)
	fragment("function B.item_set(list)", "\n}\n", env, "\n}\n")
	fragment("B.ROUTE_RANGED_ONLY = B.word_set(", "function B.count_owned(item_name)", env)
	fragment("function B.sustain_conflict(", "function B.plan_gain(", env)
	fragment("function B.shop_mode()", "\nend\n", env, "\nend\n")
	fragment("function B.strategy_prepare(", "\nend\n", env, "\nend\n")
	fragment("function B.current_round()", "\nfunction B.max_items_cap()", env)
	fragment("function B.shop_context(round_num)", "\nend\n", env, "\nend\n")
	fragment("B.SWORDS = {", "function B.dazzle_crit(", env)
	fragment("function B.card_part_counts(", "function B.send_lock_item(", env)
	fragment("function B.already_owned(", "\nend\n", env, "\nend\n")
	return env, B, shared
end

local MODES = {current = 0, strict = 1, adaptive = 2, survival = 3}

local function prepare(mode, counts, opts)
	opts = opts or {}
	opts.mode, opts.round = MODES[mode], opts.round or 8
	local env, B = route_kit(opts)
	B.is_final_shop, B.is_late_shop, B.is_pre_boss_shop = no, no, no
	B.shop_budget = function() return 2000 end
	B.build_phase = function() return "upgrade" end
	B.shop_coverage = function() return {} end
	B.shop_adjust = function() return 1 end
	B.max_items_cap, B.owned_cap_count = function() return 6 end, function(st) return 6 - (st.free or 0) end
	B.is_cap_item, B.all_parts_buyable, B.allow_partial_aura, B.pin_affixes_ok = yes, yes, yes, yes
	B.path_step, B.core_part_of = none, none
	B.TEAM_AURAS, B.SYNERGY_ITEMS, B.item_stat = {}, {}, none
	B.run_vector = function() return {spell = 0, phys = 0} end
	B.strat_metrics, B.strat_estimate = none, function() return {mana = 0} end
	B.life_urgent, B.drain_block = no, no
	B.next_unowned_part = function(o) for _, p in ipairs(o.parts or {}) do if not p.owned then return p end end end
	B.can_start_part = no
	env.Player, env.Item, env.Log = {}, {}, {Write = none}
	env.shop = {counts = counts, money = opts.money or 5000, specials = {}}
	env.buyer = {skip = {}, crafted_items = {}}
	B.item_set = B.item_set or B.word_set
	for _, name in ipairs({"strict_allows", "strategy_veto", "strategy_bonus", "strategy_score", "save_ok", "strat_unsupported", "strat_can_drain", "late_fill", "adaptive_gain", "plan_gain"}) do
		if src:find("function B." .. name .. "(", 1, true) then fragment("function B." .. name .. "(", "\nend\n", env, "\nend\n") end
	end
	if src:find("function B.route_floor(", 1, true) then
		fragment("function B.route_floor(", "\nend\n", env, "\nend\n")
		fragment("function B.route_profile(", "\nfunction B.strat_unsupported(", env)
		if src:find("function B.parts_fit(", 1, true) then fragment("function B.parts_fit(", "\nend\n", env, "\nend\n") end
		fragment("function B.save_delay(", "\nend\n", env, "\nend\n")
		fragment("function B.finish_value(", "local function plan_shop(", env)
	end
	fragment("function B.route_boot(", "function B.pin_group(", env)
	fragment("function B.best_pair(", "\nend\n", env, "\nend\n")
	env.pcall = function(fn, ...)
		local out = table.pack(pcall(fn, ...))
		assert(out[1], out[2])
		return table.unpack(out, 1, out.n)
	end
	local plan_shop = fragment("local function plan_shop(options, money, inventory, prof)", "\nend\n", env, "\nend\nreturn plan_shop")
	return env, B, plan_shop
end

local function offer(id, cost, extra)
	local o = {item = id, slot = 1, cost = cost, parts = {{item = id, index = 0, price = cost}}, mult = 1, worth = function() return cost * 1.1 end,
		apply = function(st) st.counts[id] = (st.counts[id] or 0) + 1 st.free = st.free - 1 end}
	for k, v in pairs(extra or {}) do o[k] = v end
	return o
end

local function buy(mode, owned, options, opts)
	opts = opts or {}
	local counts = {}
	local equipped = {}
	for _, id in ipairs(owned) do
		counts[id] = (counts[id] or 0) + 1
		equipped[#equipped + 1] = {name = id, cost = 2000}
	end
	local env, B, plan_shop = prepare(mode, counts, opts)
	local money = opts.money or 5000
	local picked = plan_shop(options, money, {counts = counts, equipped = equipped, free = opts.free or 3, bp_free = 3, real_items = #owned}, {attacker = opts.attacker})
	local names = {}
	for i, o in ipairs(picked) do names[i] = o.item end
	return names, env.shop.strategy, env, B
end

local function order(env, B, pick)
	local sent = {}
	B.wr_begin, B.wr_end = none, none
	B.wr_dispatch = function(p) sent[#sent + 1] = p.item return true end
	fragment("local function send_purchase(pick, way, forced_part)", "\nfunction B.click_craft_panel(", env, "\nreturn send_purchase")(pick, 1)
	return sent
end

local function has(list, id)
	for _, v in ipairs(list) do if v == id then return true end end
	return false
end

check("strict caster completes Trident with Yasha from plan to order", function()
	local names, c, env, B = buy("strict", {"item_kaya", "item_sange"}, {offer("item_yasha", 2100)})
	assert(has(names, "item_yasha"), "Yasha not picked by the plan")
	assert(c.six and c.six.flexible and c.six.meta.item_dc_trident == 2, "strict plan left no route")
	local sent = order(env, B, {item = "item_yasha", kind = "card", cost = 2100})
	assert(sent[1] == "item_yasha", "order for Yasha refused")
end)

check("strict keeps swords covered by a finished pair and items off the route out", function()
	local names = buy("strict", {"item_kaya", "item_sange_and_yasha"}, {offer("item_yasha", 2100), offer("item_desolator", 3500)})
	assert(#names == 0, "bought " .. table.concat(names, " "))
	local _, _, env, B = buy("survival", {"item_kaya", "item_sange"}, {})
	assert(#order(env, B, {item = "item_yasha", kind = "card", cost = 2100}) == 0, "Yasha ordered outside the route modes")
end)

check("strict and adaptive accept the route pair of swords for Trident", function()
	for _, mode in ipairs({"strict", "adaptive"}) do
		for _, pair in ipairs({"item_kaya_and_sange", "item_sange_and_yasha", "item_yasha_and_kaya"}) do
			local _, c = buy(mode, {pair}, {})
			local missing = {item_kaya_and_sange = "item_yasha", item_sange_and_yasha = "item_kaya", item_yasha_and_kaya = "item_sange"}
			assert(c.six.required[pair] == 1 and c.six.required[missing[pair]] == 1, mode .. " " .. pair .. " does not ask for " .. missing[pair])
			for _, single in pairs(missing) do
				if single ~= missing[pair] then assert(not c.six.required[single], mode .. " " .. pair .. " asks again for " .. single) end
			end
		end
	end
end)

check("a flexible plan refuses strong items outside the route", function()
	for _, mode in ipairs({"strict", "adaptive"}) do
		local names = buy(mode, {}, {offer("item_heart", 5000, {worth = function() return 20000 end}), offer("item_octarine_core", 4900)}, {money = 5000})
		assert(has(names, "item_octarine_core") and not has(names, "item_heart"), mode .. " bought " .. table.concat(names, " "))
	end
	local names = buy("survival", {}, {offer("item_heart", 5000, {worth = function() return 20000 end})}, {money = 5200})
	assert(has(names, "item_heart"), "control: survival refused Heart")
end)

check("gold for a ready route recipe is not spent on a side purchase", function()
	local craft = function() return offer("item_octarine_core", 1500, {kind = "craft", slot = nil, index = 1, parts = {{item = "item_soul_booster", owned = true}}, defer = nil}) end
	local side = function() return offer("item_wind_waker", 3000, {worth = function() return 60000 end}) end
	local _, c, _, B = buy("strict", {"item_soul_booster"}, {craft(), side()}, {money = 3200})
	assert(c.six.finish and c.six.finish.id == "item_octarine_core" and c.six.finish.amount == 1500, "no reserve for the ready recipe")
	assert(B.spend_allowed(c, {item = "item_wind_waker", cost = 3000}, 3200, nil, {}) == false, "side purchase may take the reserve")
	assert(B.spend_allowed(c, {item = "item_wind_waker", cost = 1700}, 3200, nil, {}) == true, "control: purchase that leaves the reserve refused")
	assert(B.spend_allowed(c, {item = "item_octarine_core", cost = 1500}, 3200, nil, {}) == true, "control: the recipe itself refused")
	local names = buy("strict", {"item_soul_booster"}, {craft(), side()}, {money = 3200})
	assert(names[1] == "item_octarine_core", "first purchase " .. tostring(names[1]))
end)

check("hybrid route items stay allowed for a pure caster only in route modes", function()
	local core = {"octarine_core", "monkey_king_bar", "wind_waker"}
	for mode, expected in pairs({strict = false, adaptive = false, survival = true}) do
		local env, B = route_kit({mode = MODES[mode], route = {skill = "x", n = 1, boots = "dc_boots_of_bearing", core = core, open = {}}})
		assert(B.route_skip({item = "item_monkey_king_bar"}) == expected, mode .. " hybrid core item")
		assert(B.route_skip({item = "item_desolator"}) == true, mode .. " control: off-route attack item")
	end
end)

local function pins(mode, owned, offers, opts)
	opts = opts or {}
	local _, c, env, B = buy(mode, owned, {}, opts)
	local sent = {}
	env.ui.auto_pin, env.ui.manual_pin = {Get = yes}, {Get = yes}
	B.effective_owned_parts, B.owned_boot_branch, B.is_wrong_boot_sibling, B.owned_pair_upgrade = function() return 0 end, none, no, none
	B.cap_allows, B.target_relic_part, B.REPEAT_CRAFT, B.bot_pins = yes, none, {}, {}
	B.is_final_shop = opts.final and yes or no
	B.keep_pin = function(o) return o.pinned == true and not B.bot_pins[o.item] end
	B.send_lock_item = function(_, id, want) sent[#sent + 1] = id .. (want and "+" or "-") return true end
	env.Log = {Write = none}
	fragment("function B.pin_affixes_ok(", "\nend\n", env, "\nend\n")
	fragment("function B.pin_group(", "function B.review_shop_pins(", env)
	fragment("function B.manage_pins(", "function B.direct_parts(", env)
	env.shop.offers, env.shop.strategy, env.shop.money = offers, c, opts.money or 1000
	for i, o in ipairs(offers) do
		o.slot = i
		if o.bot then B.bot_pins[o.item] = true end
	end
	B.manage_pins(env.shop.money)
	return sent
end

check("route steps are pinned for the next visit and off-route cards are not", function()
	for _, mode in ipairs({"strict", "adaptive"}) do
		local got = pins(mode, {"item_kaya", "item_sange"}, {offer("item_yasha", 2100)})
		assert(got[1] == "item_yasha+", mode .. " last Trident sword not pinned")
		got = pins(mode, {}, {offer("item_heart", 5200, {is_core = true, mult = 1.4})})
		assert(#got == 0, mode .. " pinned an off-route card")
	end
	local got = pins("survival", {}, {offer("item_heart", 5200, {is_core = true, mult = 1.4})})
	assert(got[1] == "item_heart+", "control: core card not pinned outside the route modes")
end)

check("cards the player unpinned take no auto-pin place", function()
	local function core(id, mult, released) return offer(id, 5200, {is_core = true, mult = mult, released = released}) end
	local got = pins("survival", {}, {core("item_heart", 1.5, true), core("item_shivas_guard", 1.5, true), core("item_desolator", 1.0)})
	assert(#got == 1 and got[1] == "item_desolator+", "sent " .. table.concat(got, " "))
end)

check("the last shop does not keep cards that cannot be paid", function()
	local core = function(extra) return offer("item_octarine_core", 5200, extra or {is_core = true, mult = 1.4}) end
	assert(#pins("strict", {}, {core()}, {final = true}) == 0, "unaffordable card pinned in the last shop")
	assert(pins("strict", {}, {core({is_core = true, mult = 1.4, pinned = true, bot = true})}, {final = true})[1] == "item_octarine_core-", "own pin kept in the last shop")
	assert(#pins("strict", {}, {core({is_core = true, mult = 1.4, pinned = true})}, {final = true}) == 0, "manual pin removed")
	assert(pins("strict", {}, {core()})[1] == "item_octarine_core+", "control: route card not pinned before the last shop")
end)

local function mult(mode, id, opts)
	opts = opts or {}
	local _, c, env, B = buy(mode, opts.owned or {}, {}, opts)
	local prof = {attacker = opts.attacker}
	if B.route_profile then B.route_profile(c, prof) end
	B.best_t3_boot_wr, B.plan_index, B.smart_step, B.game_mode = none, none, none, none
	B.dazzle_crit, B.SUPPORT_AURA, B.SURVIVAL = no, B.SUPPORT_AURA or {}, {}
	B.team_aura_wanted, B.scan_ally_auras = no, function() return {} end
	B.team_aura_adjust = function(_, m, t, core) return m, t, core end
	B.ehp_survival_boost = function(_, m, t) return m, t end
	B.run_synergy_mult = function(_, m) return m end
	B.route_mult = function(_, m, t) return m, t end
	B.history_mult = B.route_mult
	B.owned_pair_upgrade, B.owned_boot_branch, B.phase_sub_branch, B.is_wrong_boot_sibling = none, none, none, no
	fragment("function B.build_mult(", "\nend\n", env, "\nend\n")
	return B.build_mult(id, nil, env.shop.counts, 6, 0, prof, nil)
end

check("route items keep a working value without statistics", function()
	for _, mode in ipairs({"strict", "adaptive"}) do
		local m, tag = mult(mode, "item_dc_trickster_cloak")
		assert(m >= 1.08, mode .. " route item " .. tostring(m) .. " " .. tostring(tag))
		assert(mult(mode, "item_desolator") < 1.08, mode .. " control: off-route item raised")
	end
	assert(mult("survival", "item_dc_trickster_cloak") < 1.08, "control: value raised outside the route modes")
end)

check("a route plan weighs what the hero lacks", function()
	local function score(id, opts)
		local _, c, env, B = buy("strict", {}, {}, opts)
		if not B.utility_bonus then return 0 end
		c.dry = opts.dry
		return B.strategy_bonus(offer(id, 4900), 4000, nil, c, {counts = {}, equipped = {}, free = 5, money = 6000}, {attacker = false})
	end
	assert(score("item_octarine_core", {dry = true}) > score("item_octarine_core", {dry = false}) + 700, "mana shortage ignored")
	assert(score("item_heart", {dry = true}) == score("item_heart", {dry = false}), "control: mana shortage raised an item without mana")
end)
local function never(...) return ... end
local function clamp(x, a, b) return math.max(a, math.min(b, x)) end
local function same_count(c, id) return c and c[id] or 0 end

local function auras(opts)
	local hero, ally = {id = "hero"}, {id = "ally", item = opts.ally}
	local B = {AURA_FAMILY = {item_vladmir = "vladmir", item_ristuls_devotion = "vladmir", item_pipe = "pipe"}, held_relics = function() return {} end, item_rules_on = yes,
		same_count = same_count, owned_boot_branch = none, current_round = function() return opts.round or 8 end,
		TEAM = {roles = function() return opts.role or "TANK_AURA", nil, {} end}, augment_relic = none, RELIC_ROLE = {}, SURVIVAL = {item_heart = true}}
	local env = {B = B, STATS = {read_difficulty = function() return opts.difficulty or 1 end}, os = {clock = function() return 0 end},
		Heroes = {GetLocal = function() return hero end, GetAll = function() return opts.alone and {hero} or {hero, ally} end},
		Entity = {IsEntity = yes, GetTeamNum = function() return 2 end}, Entities = {Contains = yes},
		NPC = {IsIllusion = no, IsRanged = no, HasModifier = no, GetItemByIndex = function(e, slot) return slot == 0 and e.item or nil end},
		Ability = {GetName = function(it) return it end}, __require = function() return {is_double = function() return opts.double == true end} end}
	fragment("function B.aura_family(name)", "\nend\n", env, "\nend\n")
	fragment("B.TEAM_AURAS = {", "B.SYNERGY_ITEMS = {", env)
	fragment("function B.match_difficulty()", "function B.run_vector()", env)
	return B
end

check("an ally aura of the same family is not bought again", function()
	local B = auras({ally = "item_vladmir"})
	local m, tag = B.team_aura_adjust("item_ristuls_devotion", 1.2, "x", true, nil, {}, {})
	assert(m == 0 and tag == "ally_aura", "duplicate family kept value " .. tostring(m))
	assert(auras({ally = "item_vladmir", double = true}).team_aura_adjust("item_ristuls_devotion", 1.2, "x", true, nil, {}, {}) == 1.2, "copy of a hero counted as an ally")
	assert(auras({ally = "item_blink"}).team_aura_adjust("item_ristuls_devotion", 1.2, "x", true, nil, {}, {}) == 1.2, "control: value changed without an ally aura")
end)

check("boss debuff auras are wanted from round eight on any difficulty", function()
	assert(auras({round = 8}).team_aura_wanted("item_assault", {attacker = true}, {}), "armour aura not wanted")
	assert(not auras({round = 7}).team_aura_wanted("item_assault", {attacker = true}, {}), "control: wanted too early")
	assert(not auras({round = 8, alone = true}).team_aura_wanted("item_assault", {attacker = true}, {}), "control: wanted without a team")
	assert(not auras({round = 9, difficulty = 3}).team_aura_wanted("item_pipe", {attacker = true}, {}), "attacker takes a support aura")
	assert(auras({round = 9, difficulty = 3}).team_aura_wanted("item_pipe", {attacker = false}, {}), "control: support does not take the aura")
end)

local function crafts(caps)
	local B = {owned_cap_count = function() return caps or 4 end, smart_step = none, NEVER_BUY = {}, EARLY_JUNK = {}, SUPPORT_AURA = {}, count_owned = function() return 0 end,
		same_count = same_count}
	local env = {B = B, ACH = {is_target_relic = no}, slot_change = function() return 100, nil, nil, nil, nil, nil, 1.1, "x", true, 2 end}
	fragment("function B.craft_option(", "\nend\n", env, "\nend\n")
	if src:find("function B.parts_fit(", 1, true) then fragment("function B.parts_fit(", "\nend\n", env, "\nend\n") end
	return B
end

check("a ready craft is worth more than its recipe price", function()
	for _, entry in ipairs({{item = "item_heart", price = 3000, consumed = {"a", "b"}}, {unknown_craft = true, price = 3000}}) do
		assert(crafts().craft_option(entry, {}, nil, {}).worth({}) > 3000 * 1.35, (entry.item or "unknown") .. " craft worth less than its price")
	end
	assert(crafts().craft_option({item = "item_heart", price = 0, consumed = {"a", "b"}}, {}, nil, {}).worth({}) == 1750, "control: free craft value changed")
end)

check("a full card needs room for every missing part", function()
	local B = crafts()
	assert(B.parts_fit, "no room check for card parts")
	local three = {parts = {{item = "a"}, {item = "b"}, {item = "c"}, {recipe = true}}}
	assert(not B.parts_fit(three, {free = 1, bp_free = 1, counts = {}}), "three parts fit two cells")
	assert(B.parts_fit(three, {free = 2, bp_free = 1, counts = {}}), "control: three parts refused in three cells")
	assert(B.parts_fit({parts = {{item = "a", owned = true}, {item = "b"}}}, {free = 0, bp_free = 0, counts = {a = 1}}), "last part refused in a full bag")
end)

local function limited(opts)
	local B = {clamp = clamp, bp_souv = function() return opts.rank end, held_relics = function() return {} end, souvenir_fit = function() return 1 end,
		souvenir_conflict = no, block_auto_card = function() return opts.block end, plan_index = none}
	local env = {B = B, ACH = {souvenir_mode = no, has_souvenir = no}, S = {why_tier = "%s"}, SOUVENIR_TIER = {idol = opts.tier}, plan = function() return {confidence = 1} end,
		TOOL_GOLD = {}, augment_worth = function() return opts.affix or 0 end}
	local i = src:find("local TIER_GOLD = {", 1, true)
	env.TIER_GOLD = load(src:sub(i, src:find("}", i, true)) .. " return TIER_GOLD")()
	local make = fragment("local function lto_option(", "function B.item_set(list)", env, "return lto_option")
	local e = make({item = "item_dark_carnival_relic_idol", price = opts.price or 3000, augments = opts.block ~= nil and {{ability = "x"}} or nil}, {}, opts.view, true)
	return e.worth({relics = {}}), e
end

check("souvenir value follows its tier, statistics and affixes", function()
	local s, e = limited({tier = "S", price = 5000})
	assert(s >= 5000 * 1.45 and e.is_good_souvenir == true, "best souvenir worth " .. s)
	assert(limited({tier = "S", price = 5000, block = true}) == -9999, "souvenir with a blocked affix kept")
	assert(limited({tier = "S", price = 5000, block = false}) >= 7250, "control: harmless affix lowered the souvenir")
	local view = function(wr, n) return {data = {wr = 0.5}, souvenirs = {idol = {wr = wr, n = n}}} end
	assert(limited({tier = "C", price = 1000, view = view(0.7, 6)}) > limited({tier = "C", price = 1000}), "six proven games ignored")
	assert(limited({tier = "S", price = 5000, view = view(0.3, 40)}) < 5000, "control: losing souvenir kept its floor")
end)

local function pair_env(hero, counts, blocked)
	local B = {build_bias = none, wanted = no, purchase_block = function(id) return blocked and blocked[id] end, same_count = same_count,
		owned_boot_branch = function() return "phase" end, has_finished_parent_of = no, is_raw_component = no, item_cost = function() return 2000 end,
		SUPPORT_AURA = {}, NEVER_BUY = {}, EARLY_JUNK = {}, count_owned = function() return 0 end, plan_index = none, path_step = none, smart_step = none,
		REMOVED_742 = {}, route_skip = no, same_item = function(a, b) return a == b end, recipe_parts = function(id) return REAL_DATA[id].parts end, is_part_of = no}
	local env = {B = B, hero_key = function() return hero end, strip_dc = never, ITEM_DATA = REAL_DATA, plan = function() return {items = {}} end}
	if src:find("function B.caster_pair(", 1, true) then fragment("function B.caster_pair(", "\nend\n", env, "\nend\n") end
	fragment("function B.owned_boots(", "\nfunction B.owned_pair_upgrade(", env)
	fragment("function B.phase_sub_branch(", "\nend\n", env, "\nend\n")
	return B
end

check("a caster pairs a single sword with its magic sibling", function()
	local got = pair_env("oracle").pair_upgrade_info("item_kaya", {item_sange = 1, item_yasha = 1})
	assert(got == "item_kaya_and_sange", "caster pair " .. tostring(got))
	local B = pair_env("oracle")
	assert(B.pair_upgrade_info("item_sange", {item_yasha = 1}) == nil, "caster takes an attack pair")
	assert(pair_env("juggernaut").pair_upgrade_info("item_sange", {item_yasha = 1}) == "item_sange_and_yasha", "control: attacker pair lost")
end)

check("a card counts as owned when a finished pair covers it", function()
	local B = {sword_redundant = function(id) return id == "item_yasha" end, count_owned = function() return 0 end}
	fragment("function B.already_owned(", "\nend\n", {B = B, shop = {counts = {}}}, "\nend\n")
	assert(B.already_owned({item = "item_yasha"}), "covered sword still wanted")
	assert(not B.already_owned({item = "item_kaya"}), "control: free sword counted as owned")
end)

local function partial(opts)
	local o = {item = "item_heart", slot = 0, cost = 5000, mult = opts.mult or 0.9, gain = 0, parts = {{item = "a", index = 0, price = 1500, owned = opts.owned}, {item = "b", index = 1, price = 1400}, {item = "r", index = 2, price = 2100, recipe = true}}}
	for k, v in pairs(opts.card or {}) do o[k] = v end
	local offers = {o}
	for i = 1, opts.pins or 0 do offers[#offers + 1] = {item = "p" .. i, slot = i, pinned = true} end
	local B = {free_total_slots = function() return 3 end, max_items_cap = function() return 6 end, owned_cap_count = function() return 2 end,
		is_final_shop = opts.final and yes or no, count_owned = function() return 0 end, excluded = no, item_cost = function(_, c) return c end, NEVER_BUY = {},
		is_cap_item = yes, is_raw_component = no, part_priority = function() return 0 end, plan_allows = yes, already_owned = no, partial_useful = yes, spend_allowed = yes,
		purchase_block = function() return opts.block end, allow_partial_aura = yes, pinned_start = no,
		next_unowned_part = function(c) for _, p in ipairs(c.parts) do if not p.owned then return p end end end}
	fragment("function B.card_part_counts(", "function B.send_lock_item(", {B = B})
	fragment("function B.can_start_part(", "function B.sale_present(", {B = B, shop = {offers = offers, counts = {}, state = {free = opts.free or 2}},
		buyer = {skip = {}, crafted_items = {}}, ITEM_DATA = {}, ui = {auto_pin = {Get = yes}}})
	return (B.pick_partial_craft(3000))
end

check("a card is started by parts only with room, a free pin and a reason", function()
	local core = {is_core = true, part_net = 100}
	assert(partial({card = core}), "control: core card not started")
	assert(not partial({card = {is_core = true, part_net = -100}}), "part without value started a card")
	assert(not partial({card = core, pins = 3}), "card started with every pin taken")
	assert(not partial({card = core, block = "user_ban"}), "blocked card started")
	assert(not partial({card = core, final = true, free = 0}), "part bought in the last shop without an active slot")
	assert(partial({mult = 0.3, card = {is_ach_relic = true}}), "wanted relic not started by parts")
	assert(not partial({mult = 0.3}), "control: weak card started")
end)

check("reroll price is read only when its labels agree", function()
	local B = {}
	assert(src:find("function B.roll_price(", 1, true), "labels are not checked")
	fragment("function B.roll_price(", "\nend\n", {B = B, upper = function(t) return t:upper() end, is_number = function(t) return t:match("^%d+$") ~= nil end, number_of = tonumber}, "\nend\n")
	local price, left = B.roll_price({"Reroll", "Free (2)"})
	assert(price == 0 and left == 2, "free reroll not read")
	assert(B.roll_price({"150"}) == 150, "control: price not read")
	assert(B.roll_price({"150", "200"}) == nil and B.roll_price({"Free (0)"}) == nil and B.roll_price({"Free", "200"}) == nil, "conflicting labels accepted")
	assert(B.roll_price({"Reroll"}) == nil, "missing price accepted")
end)

check("reroll is not pressed after its price changed", function()
	local shown, sent = 100, 0
	local panel = {IsValid = yes}
	local B = {read_reroll = function(s) s.reroll, s.reroll_ready, s.reroll_panel = shown, true, panel end, roll_enabled = yes, run_shop_script = function() sent = sent + 1 return true end}
	fragment("function B.trigger_reroll(", "\nend\n", {B = B, gold = function() return 5000 end, shop = {specials = {reroll_panel = panel}}, Panorama = {}}, "\nend\n")
	assert(B.trigger_reroll(1, 100) and sent == 1, "control: unchanged reroll refused")
	shown = 250
	assert(not B.trigger_reroll(1, 100) and sent == 1, "pressed at a new price")
end)

local function moon(opts)
	local B = {NEVER_BUY = {}, owned_cap_count = function() return opts.cap or 6 end, max_items_cap = function() return 6 end, has_pending_upgrades = no,
		is_final_shop = opts.final and yes or no, same_count = same_count}
	local hero = {}
	setmetatable(B, {__index = function() return none end})
	local env = {B = B, gold = function() return opts.gold end, Heroes = {GetLocal = function() return hero end}, NPC = {HasModifier = function() return opts.consumed == true end},
		ITEM_DATA = {}, ACH = {is_target_relic = no}, hero_key = function() return "sven" end, strip_dc = never, plan = function() return {items = {}} end}
	local i = src:find('if name == "item_moon_shard" then\n\t\tlocal hero', 1, true)
	assert(i, "no late rule for Moon Shard")
	local j = src:find("\n\tend\n", i, true)
	return assert(load("local name, counts, v = 'item_moon_shard', {}, nil\n" .. src:sub(i, j) .. "\tend\nreturn 1", "moon", "t", setmetatable(env, {__index = _G})))()
end

check("Moon Shard waits for a full build and spare gold", function()
	assert(moon({gold = 9500}) == 1, "control: full build with gold refused")
	assert(moon({gold = 8000}) == 0.25 and moon({gold = 9500, cap = 5}) == 0.25, "bought too early")
	assert(moon({gold = 6000, final = true}) == 1 and moon({gold = 5000, final = true}) == 0.25, "last shop price limit")
	assert(moon({gold = 20000, consumed = true}) == 0.15, "bought again after it was consumed")
end)

local function dismiss(cards, explicit)
	local panels = {}
	for i, card in ipairs(cards) do
		panels[i] = {GetID = function() return "EventOption" .. (i - 1) end, IsVisible = yes, card = card, IsValid = yes, HasClass = no, GetPanelType = function() return "Panel" end}
	end
	local B = {}
	local env = {B = B, each_child = function(p, fn) if p.root then for _, c in ipairs(panels) do fn(c) end elseif p.card then fn({text = p.card, GetPanelType = function() return "Label" end, HasClass = no, IsVisible = yes, GetID = function() return "" end}) end end,
		text_of = function(p) return p.text end, upper = function(t) return t:upper() end, item_by_title = none, card_souvenir = function(p) return p.card:find("souvenir", 1, true) end}
	fragment("function B.safe_dismiss_index(", "\nend\n", env, "\nend\n")
	return B.safe_dismiss_index({root = true, IsValid = yes}, explicit)
end

check("a dialog with only refused souvenirs is left and not taken", function()
	assert(dismiss({"souvenir a", "souvenir b"}, true) == -1, "refused souvenir taken")
	assert(dismiss({"souvenir a", "Leave"}, true) == 1, "explicit leave option not used")
	assert(dismiss({"gift a", "gift b"}) == 0, "control: harmless dialog changed")
end)

check("unknown balance after a purchase is waited for before the shop is closed", function()
	local i = src:find('B.last_gold_src == "none" and (buyer.gold', 1, true)
	assert(i, "missing balance is taken as zero gold")
	local a = i
	while src:sub(a, a) ~= "\n" do a = a - 1 end
	local stop = src:find("\n\tbuyer.missing_balance = nil\n", a, true)
	local code = "local t, money = ...\n" .. src:sub(a, stop) .. "\tbuyer.missing_balance = nil\nreturn 'go'"
	local closed = 0
	local buyer = {gold = 3000}
	local env = {buyer = buyer, B = {last_gold_src = "none", wr_end = none}, finish_shopping = function() closed = closed + 1 end}
	local run = assert(load(code, "balance", "t", env))
	assert(run(0, 0) == nil and closed == 0 and buyer.gold == 3000, "closed at once")
	assert(run(2, 0) == nil and closed == 0)
	assert(run(2.5, 500) == "go" and buyer.missing_balance == nil, "control: found balance not used")
	run(3, 0)
	assert(run(5.9, 0) == nil and closed == 1 and buyer.gold == nil, "waited forever")
	buyer.gold, env.B.last_gold_src = 3000, "label"
	assert(run(6, 0) == "go", "control: a real zero balance waited")
end)

check("a charge affix goes only into an item with an active ability", function()
	local function placed(items)
		local w = world()
		w.env.ITEM_DATA = REAL_DATA
		for slot, name in ipairs(items) do w.item(slot - 1, name, 9 + slot, 2) end
		w.affix(PRE .. "item_extra_charge", 50, 3)
		w.affix(PRE .. "item_stat_bonus", 51, 3)
		w.manager()
		w.server = w.accept
		w.run(60)
		local host
		for _, s in ipairs(w.sent) do if s.affix == 50 then host = s.dest_item end end
		return host, w.count(51)
	end
	local host, other = placed({"item_heart"})
	assert(host == nil, "charge affix sent into a passive item")
	assert(other >= 1, "affix waiting behind the charge affix not placed")
	assert(placed({"item_heart", "item_black_king_bar"}) == 11, "control: active item not chosen")
end)

check("the last shop places own loose affixes before a new scroll is bought", function()
	local function last(pid, busy)
		local w = world()
		local env, B = w.env, w.B
		w.item(0, "item_heart", 10, 2)
		w.affix(PRE .. "item_stat_bonus", 51, pid)
		w.manager()
		env.shop_open = yes
		w.now = 20
		env.shop = {specials = {scrolls = {{index = 0, price = 300, aug = {worth = 900, fit = "ok"}}}}, state = {}}
		B.scroll_fits, env.buyer.skip = yes, {}
		if src:find("function B.final_loose(", 1, true) then whole(env, "function B.final_loose(") end
		whole(env, "function B.final_step(")
		local wait, pick = B.final_step(w.now, 1000, function(o) return "s" .. o.index end)
		return w.count(51), wait, pick
	end
	local sent, wait = last(3)
	assert(sent == 1 and wait == true, "own loose affix left outside in the last shop")
	local foreign, _, pick = last(5)
	assert(foreign == 0 and pick, "control: foreign affix placed or scroll refused")
end)

check("parts of every recipe variant count toward a wanted relic", function()
	local B = {RECIPE_VARIANTS = {item_dc_apex = {item_eagle = {"item_dc_vambrace", "item_eagle", "item_recipe_dc_apex"}}}}
	fragment("function B.relic_part_map(", "\nend\n", {B = B, ACH = {RELIC_ITEMS = {item_dc_apex = true}}, ITEM_DATA = {item_dc_apex = {parts = {"item_dc_vambrace", "item_reaver", "item_recipe_dc_apex"}}}}, "\nend\n")
	local map = B.relic_part_map()
	assert(map.item_reaver and #map.item_dc_vambrace == 1, "control: basic recipe lost")
	assert(map.item_eagle and map.item_eagle[1] == "item_dc_apex", "variant part ignored")
end)

check("the first boots of a route plan follow the build and the offers", function()
	local env, B = route_kit({hero = "sniper"})
	B.pve_profiles = {sniper = {"carry", "power_treads"}}
	if src:find("function B.opening_boot(", 1, true) then fragment("function B.opening_boot(", "\nend\n", env, "\nend\n") end
	assert(B.opening_boot, "no choice of the first boots")
	B.same_item = function(a, b) return a == b end
	local view = {data = {games = 100, build_path = {{item = "item_phase_boots", share = 0.6}}}}
	local card = {{item = "item_phase_boots", cost = 1400}}
	assert(B.opening_boot({attack = true, view = view}, {}, card, 2000) == "item_phase_boots", "popular boots ignored")
	assert(B.opening_boot({attack = true, view = view}, {}, card, 1000) == "item_power_treads", "control: boots without gold chosen")
	assert(B.opening_boot({attack = true, view = view}, {}, {}, 2000) == "item_power_treads", "control: boots without an offer chosen")
	assert(B.opening_boot({attack = false}, {dry = true}, {{item = "item_arcane_boots", cost = 1400}}, 2000) == "item_arcane_boots", "dry caster without mana boots")
end)

check("shorter cooldowns are valued by the main skill of the hero", function()
	local _, B = route_kit({})
	fragment("function B.strat_output(", "\nend\n", {B = B}, "\nend\n")
	local function out(kit)
		local m = {hp = 2000, armor = 10, incoming = 0, regen = 0, mana = 500, cycle = 0, magic = 100, aps = 1, atk = 100, group = "wave5", crits = {}, chain = 0, kit = kit or {}, range = 600, speed = 300}
		setmetatable(m, {__index = function() return 0 end})
		return B.strat_output(m, {crowd = true}, {cdr = 20}, 0, 1), B.strat_output(m, {crowd = true}, {}, 0, 1)
	end
	local fast, slow = out({ursa_earthshock = {cd = 6}, oracle_purifying_flames = {cd = 3, heal = 200}})
	assert(fast.shock and fast.shock > slow.shock and fast.healing > slow.healing, "cooldown does not change skill output")
	assert(out(nil).shock == nil, "control: skill output without a skill")
end)

check("Ursa takes affix cards of his skills on a route plan", function()
	local function floor(id, cost, extra, hero, money)
		local _, c, env, B = buy("strict", {}, {}, {hero = hero or "ursa", round = 6, money = money or 5000, route = {skill = "x", n = 1000, boots = "dc_boots_of_bearing", core = {"octarine_core"}, open = {}}})
		if not B.route_floor then return nil end
		if src:find("function B.offer_affix(", 1, true) then fragment("function B.offer_affix(", "\nend\n", env, "\nend\n") end
		return (B.route_floor(offer(id, cost, extra), 100, nil, c, {counts = {}, free = 4, money = money or 5000}))
	end
	local swipes = {augments = {{ability = "item_dark_carnival_affix_ursa_fury_swipes_damage", worth = 300}}}
	assert(floor("item_wraith_band", 505, swipes) == 1145, "affix card for Fury Swipes ignored")
	assert(floor("item_wraith_band", 505) == nil and floor("item_wraith_band", 505, swipes, "sniper") == nil, "control: plain band or another hero raised")
	assert(floor("item_cyclone", 2600, {augments = {{ability = "ursa_enrage", worth = 300}}}) == 3150, "Enrage affix card ignored")
	assert(floor("item_cyclone", 2600, {augments = {{ability = "ursa_enrage", worth = 300}}}, "ursa", 3000) == nil, "control: last gold spent")
end)

check("the last shop starts a card by parts only into an active slot", function()
	local function first(final, free)
		local env, B, plan_shop = prepare("current", {}, {round = final and 13 or 11, money = 3000})
		B.is_final_shop = final and yes or no
		env.item_worth, env.place_purchase = function() return 4000 end, none
		B.can_start_part, B.partial_useful, B.late_mask, B.boot_step = yes, yes, none, none
		B.free_total_slots = function() return 3 end
		local card = offer("item_heart", 5200, {is_core = true, mult = 1.4, worth = function() return 20000 end,
			parts = {{item = "item_reaver", index = 0, price = 2800}, {item = "item_vitality_booster", index = 1, price = 1000}, {item = "item_recipe_heart", index = 2, price = 1400, recipe = true}}})
		local picked = plan_shop({card}, 3000, {counts = {}, equipped = {}, free = free, bp_free = 3, real_items = 0}, {})
		return picked[1] and picked[1].kind
	end
	assert(first(true, 0) == nil, "part bought without an active slot in the last shop")
	assert(first(true, 2) == "part" and first(false, 0) == "part", "control: part refused")
end)
check("an occupied slot is not swapped from the backpack in a fight or while stunned", function()
	local function moved(o)
		local names = {[0] = "item_branches", [1] = "item_a", [2] = "item_b", [3] = "item_c", [4] = "item_d", [5] = "item_e", [6] = "item_heart"}
		if o.free then names[3] = nil end
		local items = {}
		for slot, name in pairs(names) do items[slot] = {name = name, idx = 10 + slot} end
		local sent
		local B = {swap_tried = {}, is_raw_component = no, EARLY_JUNK = {}, stats_view = none, swap_locked = no,
			keep_score = function(n) return n == "item_heart" and 5000 or n == "item_branches" and 50 or 4000 end,
			run_shop_script = function(js) sent = tonumber(js:match("TargetIndex:(%d+)")) return true end}
		local shared = {in_airlock = o.airlock, globe_active = no, cog_wheels = no}
		local env = {B = B, ITEM_DATA = {}, selfplay_on = yes, shop_open = no, hero_profile = none, read_grid = none,
			Engine = {IsInGame = yes, GetLevelNameShort = function() return "camp" end}, os = {clock = function() return 10 end},
			Heroes = {GetLocal = function() return {idx = 1} end}, Entities = {Contains = yes},
			Entity = {GetIndex = function(e) return e.idx end, GetAbsOrigin = function() return {x = 0, y = 0} end},
			Ability = {GetName = function(e) return e.name end}, Item = {IsRecipe = no}, GameRules = {GetGameTime = function() return 10 end},
			NPC = {GetItemByIndex = function(_, i) return items[i] end, IsStunned = function() return o.stunned == true end, IsChannellingAbility = no},
			Panorama = {GetPanelByName = function() return {IsValid = yes} end},
			__require = function(name) return name == "assets.dc_fight" and {enemies = function() return o.foes and {1} or {} end} or shared end}
		fragment("function B.try_swap_backpack(", "\nend\n", env, "\nend\n")
		B.try_swap_backpack()
		return sent
	end
	assert(moved({}) == 0 and moved({foes = true, airlock = true}) == 0, "control: weak slot not swapped in a safe place")
	assert(moved({foes = true}) == nil, "occupied slot swapped in a fight")
	assert(moved({foes = true, free = true}) == 3, "empty slot not filled in a fight")
	assert(moved({stunned = true}) == nil, "swap ordered while stunned")
end)

check("a bought Shard is not wanted again before its modifier appears", function()
	local B = {}
	local env = {B = B, S = {why_have_shard = "have"}, Heroes = {GetLocal = none}, SHARD_OF = {}, hero_key = function() return "axe" end}
	local worth = fragment("local function shard_worth()", "\nend\n", env, "\nend\nreturn shard_worth\n")
	assert(worth() == 1400, "control: Shard without value")
	B.shard_bought_at = 5
	assert(worth() == 0, "Shard wanted twice")
end)
if #failed > 0 then error(table.concat(failed, "\n"), 0) end
