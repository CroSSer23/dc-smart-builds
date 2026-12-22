local f = assert(io.open(assert(arg[1]), "rb"))
local src = f:read("a"):gsub("\r\n", "\n")
f:close()
local function span(first, last)
	local i = assert(src:find(first, 1, true), first)
	local j = assert(src:find(last, i + #first, true), last)
	return i, j
end
local function fragment(first, last, env, tail, head)
	local i, j = span(first, last)
	return assert(load((head or "") .. src:sub(i, j - 1) .. (tail or ""), "r85", "t", setmetatable(env, {__index = _G})))()
end
local failed = {}
local function check(name, fn)
	local ok, err = pcall(fn)
	if not ok then failed[#failed + 1] = name .. ": " .. tostring(err) end
end
local function yes() return true end
local function no() return false end

local function scroll_kit(items, cells)
	local DATA = {
		item_treads_of_ermacor = {c = 5400, act = true, boots = true},
		item_black_king_bar = {c = 4050, act = true},
		item_greater_crit = {c = 5100},
	}
	local B = {NEVER_BUY = {}, EARLY_JUNK = {}, SEMI_COMPONENTS = {}, kunkka_sabre = no,
		core_part_of = function() end, is_raw_component = no, plan_index = function() end,
		item_cost = function(n, fb) return DATA[n] and DATA[n].c or fb or 1500 end,
		clamp = function(x, a, b) return math.max(a, math.min(b, x)) end, orb_on = no, orb_affix = function() end,
		inactive_affix = no, scroll_s_tier = no, augment_relic = function() end, build_phase = function() return "affixes" end,
		max_items_cap = function() return 6 end, owned_cap_count = function() return 6 end, is_final_shop = no,
		socket_host = function(n) return n ~= "item_branches" end, block_auto_card = no, is_late_shop = no, curse_id = no,
		game_mode = function() end, count_equipped = function() end, inv_signature = function() return "sig" end,
		read_grid = function() return cells and {cells = cells} or nil end, build_mult = function() return 1 end,
		is_semi_component = no, SURVIVAL = {}}
	B.affix_name = function(a)
		local ab = a and a.ability
		return ab and ("item_dark_carnival_affix_" .. ab:gsub("^item_dark_carnival_affix_", "")) or nil
	end
	B.is_banned_item = function(name) return B.NEVER_BUY[name] == true end
	local hero = {}
	local env = {B = B, ITEM_DATA = DATA, Heroes = {GetLocal = function() return hero end},
		NPC = {GetItemByIndex = function(_, slot) return items[slot] end}, Ability = {GetName = function(it) return it end},
		Entity = {GetIndex = function(it) return it end}, Item = {GetCost = function(it) return DATA[it] and DATA[it].c or 1500 end},
		item_worth = function(name) return DATA[name] and DATA[name].c or 1500 end}
	fragment("B.AUG = B.AUG or {}", "\nend\n", env, "\nend\n")
	B.game_mode = function() end
	fragment("B.TOGGLE_ONLY_ACT = {", "\nfunction B.keep_score(", env)
	fragment("function B.charge_room(state", "\nend\n", env, "\nend\n")
	fragment("function B.scroll_fits(entry, state)", "\nend\n", env, "\nend\n")
	env.augment_worth = function() return 1000, false, false end
	B.keep_score = function(name) return name == "item_treads_of_ermacor" and 9000 or 5000 end
	local make = fragment("local function scroll_option(entry, prof, v, init_state)", "\nlocal function lto_option(", env, "\nreturn scroll_option")
	local inventory_state = fragment("local function inventory_state(prof, v)", "\nlocal function slot_tax(", env, "\nreturn inventory_state")
	local function scroll(id)
		return make({price = 900, kind = "scroll", index = 2, aug = {ability = id, rarity = 2, lines = {}}}, {w = {}, effect = {}}, nil, nil)
	end
	return inventory_state, scroll, B
end

local OPEN2 = {{index = 0, empty = true}, {index = 1, empty = true}}

check("R5c: two free Ermacor sockets take two Active Bonus scrolls through inventory_state", function()
	local inventory_state, scroll = scroll_kit({[0] = "item_treads_of_ermacor", [1] = "item_greater_crit"},
		{{slot = 0, sockets = OPEN2}, {slot = 1, sockets = {{index = 0, empty = false, ability = "x"}}}})
	local st = inventory_state({w = {}, effect = {}}, nil)
	st.money = 9000
	assert(st.ermacor_sockets == 2 and st.empty_sockets == 2 and st.charge_sockets == 0, "grid " .. tostring(st.ermacor_sockets) .. "/" .. tostring(st.empty_sockets))
	assert(scroll("item_extra_charge").worth(st) == -9999, "negative: Extra Charge used Ermacor room")
	local first = scroll("item_active_bonus")
	assert(first.worth(st) > 0, "first Active Bonus refused")
	first.apply(st)
	assert(first.host == "item_treads_of_ermacor" and st.ermacor_used == 1, "first bonus host " .. tostring(first.host))
	local second = scroll("item_active_bonus")
	assert(second.worth(st) > 0, "second Active Bonus refused although Ermacor still has a free socket")
	second.apply(st)
	assert(st.ermacor_used == 2 and st.empty_sockets == 0, "second bonus did not take the second socket")
	assert(scroll("item_active_bonus").worth(st) == -9999, "third Active Bonus allowed without a free socket")
end)

check("R5c control: one free Ermacor socket stays one Active Bonus", function()
	local inventory_state, scroll = scroll_kit({[0] = "item_treads_of_ermacor", [1] = "item_greater_crit"},
		{{slot = 0, sockets = {{index = 0, empty = true}, {index = 1, empty = false, ability = "x"}}}, {slot = 1, sockets = {{index = 0, empty = true}}}})
	local st = inventory_state({w = {}, effect = {}}, nil)
	st.money = 9000
	assert(st.ermacor_sockets == 1 and st.empty_sockets == 2, "grid " .. tostring(st.ermacor_sockets))
	local first = scroll("item_active_bonus")
	assert(first.worth(st) > 0, "control: first Active Bonus refused")
	first.apply(st)
	assert(scroll("item_active_bonus").worth(st) == -9999, "second Active Bonus allowed on a full Ermacor")
	assert(scroll("item_dark_carnival_affix_mana").worth(st) > 0, "control: ordinary socket on the crit item still free")
end)

check("R5c: Ermacor bonus room never outlives the empty sockets", function()
	local inventory_state, scroll, B = scroll_kit({[0] = "item_treads_of_ermacor"}, {{slot = 0, sockets = OPEN2}})
	local st = inventory_state({w = {}, effect = {}}, nil)
	st.money = 9000
	scroll("item_dark_carnival_affix_mana").apply(st)
	assert(st.empty_sockets == 1 and B.charge_room(st, "item_dark_carnival_affix_item_active_bonus") == 1, "room " .. tostring(B.charge_room(st, "item_dark_carnival_affix_item_active_bonus")))
	scroll("item_dark_carnival_affix_mana").apply(st)
	assert(B.charge_room(st, "item_dark_carnival_affix_item_active_bonus") == 0, "Ermacor room outlived the last empty socket")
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
	local env = {B = B, ITEM_DATA = REAL_DATA, TOOL_GOLD = {}, ui = ui, os = {clock = function() return now end},
		hero_key = function() return opts.hero or "venomancer" end, strip_dc = function(n) return (n:gsub("_dc$", "")) end,
		plan = function() return {bp_route = VENO, confidence = 1, items = {}} end,
		Heroes = {GetLocal = function() return hero end, GetAll = function() return {hero} end},
		Entities = {Contains = function(e) return e ~= nil end},
		Engine = {IsInGame = yes, GetLevelNameShort = function() return "camp" end},
		__require = function(name)
			if name == "assets.dc_shared" then return shared end
			if name == "assets.dc_fight" then return {entities = function() return {} end, ITEMS = {}} end
			return {}
		end,
		NPC = {GetMaxMana = function() return 1000 end, GetMana = function() return 1000 end, GetModifiers = function() return {} end,
			GetItemByIndex = function() end, IsIllusion = no},
		Entity = {GetHealth = function() return 1000 end, GetMaxHealth = function() return 1000 end, GetTeamNum = function() return 2 end,
			IsAlive = yes, GetIndex = function(e) return e and e.idx end, GetField = function() end, GetClassName = function() end},
		SOUVENIR_TIER = {}}
	fragment("B.SKILL_AXES_DEFAULT = {", "function B.hw_mult(", env)
	B.skill_axes = function() return {} end
	B.owned_affixes, B.learned_spells = function() return {} end, function() return {} end
	fragment("B.SEMI_COMPONENTS = {", "function B.part_wanted(", env)
	fragment("B.BOOT_SIBLING_BRANCH = {", "function B.pair_upgrade_info(", env)
	fragment("function B.item_set(list)", "\n}\n", env, "\n}\n")
	fragment("B.ROUTE_RANGED_ONLY = B.word_set(", "function B.count_owned(item_name)", env)
	fragment("function B.sustain_conflict(", "function B.plan_gain(", env)
	fragment("function B.shop_mode()", "\nend\n", env, "\nend\n")
	fragment("function B.strategy_prepare(", "\nend\n", env, "\nend\n")
	fragment("function B.current_round()", "\nfunction B.max_items_cap()", env)
	fragment("function B.shop_context(round_num)", "\nend\n", env, "\nend\n")
	return env, B, shared
end

local function finish_six(env)
	return fragment("\tc.six = B.plan_six(c, state, options, money)", "\nend\n", env, "\nend", "return function(c, state, options, money, mode)\n")
end

local function purchase(env, B, counts, c)
	local sent = {}
	local shop = {strategy = c, counts = counts, money = 9000}
	env.shop, env.buyer = shop, {}
	env.Log = {Write = function() end}
	B.allow_partial_aura = yes
	B.wr_begin, B.wr_end = function() end, function() end
	B.next_unowned_part = function() end
	B.wr_dispatch = function(pick) sent[#sent + 1] = pick.item return true end
	local send = fragment("local function send_purchase(pick, way, forced_part)", "\nfunction B.click_craft_panel(", env, "\nreturn send_purchase")
	return function(item, kind)
		local before = #sent
		send({item = item, kind = kind or "card", cost = 2000}, 1)
		return #sent > before
	end
end

local function adaptive_six(env, B, counts, mode_req)
	local state = {counts = counts, equipped = {}}
	local c = {round = 8, edges = {}, mode_req = mode_req}
	finish_six(env)(c, state, {}, 3000, mode_req)
	return c, state
end

check("R5b: adaptive caster finishing Trident buys the last Yasha through plan_six and send_purchase", function()
	local env, B = route_kit()
	local counts = {item_kaya = 1, item_sange = 1}
	local c = adaptive_six(env, B, counts, "adaptive")
	assert(B.build_bias().caster, "control: Venomancer must be a caster")
	assert(B.route_skip({item = "item_yasha"}), "control: Yasha alone is off-route for a caster")
	local buy = purchase(env, B, counts, c)
	assert(buy("item_yasha"), "send_purchase blocked the last Trident Yasha")
	assert(buy("item_yasha", "part"), "send_purchase blocked the last Trident Yasha as a part")
	assert(c.six.flexible and c.six.meta and c.six.meta.item_dc_trident == 2, "plan_six left no Trident meta")
	assert(c.six.required.item_yasha == 1, "Trident Yasha not required by the plan")
	assert(B.trident_part(c, {item = "item_yasha"}, counts) == "finish", "Yasha not marked as the last Trident part")
end)

check("R5b: adaptive caster holds the first Trident sword", function()
	local env, B = route_kit()
	local counts = {item_kaya = 1}
	local c = adaptive_six(env, B, counts, "adaptive")
	assert(purchase(env, B, counts, c)("item_yasha"), "Trident Yasha blocked while Sange is still missing")
	assert(B.trident_part(c, {item = "item_yasha"}, counts) == "hold", "Yasha not held for Trident")
end)

check("R5b control: non-adaptive plan keeps Yasha blocked for a caster", function()
	local env, B = route_kit()
	local counts = {item_kaya = 1, item_sange = 1}
	local c = adaptive_six(env, B, counts, "survival")
	assert(not (c.six and c.six.flexible), "survival plan became flexible")
	assert(not purchase(env, B, counts, c)("item_yasha"), "Yasha bought outside the flexible Trident plan")
end)

check("R5b control: Yasha covered by Sange and Yasha stays blocked", function()
	local env, B = route_kit()
	local counts = {item_kaya = 1, item_sange = 1, item_sange_and_yasha = 1}
	local c = adaptive_six(env, B, counts, "adaptive")
	assert(B.trident_part(c, {item = "item_yasha"}, counts) == nil, "covered Yasha still counted as a Trident part")
	assert(not purchase(env, B, counts, c)("item_yasha"), "second Yasha bought although S&Y covers it")
end)

local function swap_kit(round, mode, hero_name)
	local env, B, shared = route_kit({round = round, mode = mode, hero = hero_name})
	local plan_shop = fragment("local function plan_shop(options, money, inventory, prof)", "\tlocal have = B.shop_coverage(ctx, state)", env,
		"\treturn ctx\nend\nreturn plan_shop")
	local victim = {idx = 31}
	local orders = 0
	local shop = {counts = {item_ogre_axe = 1}, state = {free = 0}, offers = {{item = "item_octarine_core", slot = 2, cost = 4000, mult = 1.2,
		parts = {{item = "item_soul_booster", index = 0, price = 3200}, {item = "item_tiara_of_selemene", owned = true}}}}}
	local buyer = {visit = 1, skip = {}}
	env.shop, env.buyer, env.build = shop, buyer, {}
	env.ACH = nil
	env.Players = {GetLocal = yes}
	env.Ability = {GetName = function(it) return it == victim and "item_ogre_axe" or nil end}
	env.Item = {GetCost = function() return 1000 end}
	env.NPC.GetItemByIndex = function(_, i) return i == 0 and victim or nil end
	env.Entity.IsEntity = function(e) return e ~= nil end
	env.Enum, env.Vector, env.Log = {}, function() return {} end, {Write = function() end}
	env.Player = {PrepareUnitOrders = function() orders = orders + 1 return true end}
	B.max_items_cap, B.owned_cap_count, B.free_total_slots = function() return 6 end, function() return 6 end, function() return 0 end
	B.is_cap_item, B.all_parts_buyable = yes, yes
	B.card_part_counts = function() return 1, 1, 1, 1 end
	B.next_unowned_part = function(o) return o.parts[1] end
	B.read_grid = function() return {cells = {}} end
	B.game_mode = function() end
	B.AUG = {read_affix_manager = function() return {}, {}, {[31] = 0}, {} end}
	B.is_raw_component = function(n) return n == "item_ogre_axe" end
	B.plan_keep = no
	fragment("function B.route_replaceable(", "\nfunction B.extract_destination(", env)
	fragment("function B.try_swap_weak_slot(", "\nfunction build.OnUnitInventoryUpdated(", env)
	env.shop.strategy = plan_shop({}, 4200, {counts = shop.counts, equipped = {}}, {})
	return B, function() return orders end, env
end

check("R5a: late non-final shop swaps a weak slot for a route target at 4200 gold", function()
	local B, orders, env = swap_kit(10, 0)
	assert(B.is_late_shop() and not B.is_final_shop(), "control: round 10 must be a late non-final shop")
	assert(B.try_swap_weak_slot(4200, false, 0), "route swap refused at 4200 gold")
	local ctx = env.shop.strategy
	assert(ctx.targets and ctx.targets.item_octarine_core and ctx.hero == "venomancer", "plan_shop left no route targets")
	assert(orders() == 1 and env.buyer.sale and env.buyer.sale.nm == "item_ogre_axe", "weak slot not sold")
end)

check("R5a: flexible plan targets are its grade-2 route items and slots", function()
	local env, B = route_kit()
	local c, state = adaptive_six(env, B, {item_kaya = 1}, "adaptive")
	B.route_targets(c, state)
	local t = c.targets or {}
	assert(t.item_dc_trident and t.item_octarine_core and t.item_dc_boots_of_bearing, "grade-2 route items missing from targets")
	for _, r in ipairs(c.six.slots) do assert(t[r.id], "slot item missing from targets: " .. r.id) end
	assert(not t.item_yasha and not t.item_sange, "negative: grade-1 Trident parts became targets")
	assert(not t.item_cyclone, "negative: flexible plan kept the non-route Cyclone target")
end)

check("R5a control: before round 10 the 6500 gold floor holds", function()
	local B, orders = swap_kit(9, 0)
	assert(not B.is_late_shop(), "control: round 9 must not be late")
	assert(not B.try_swap_weak_slot(4200, false, 0) and orders() == 0, "early shop swapped below 6500 gold")
end)

check("R5a control: route targets of another hero do not lower the floor", function()
	local B, orders, env = swap_kit(10, 0)
	env.shop.strategy.hero = "lina"
	assert(not B.try_swap_weak_slot(4200, false, 0) and orders() == 0, "stale route targets lowered the swap floor")
end)
if #failed > 0 then error(table.concat(failed, "\n"), 0) end
