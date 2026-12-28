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
	return assert(load((head or "") .. src:sub(i, j - 1) .. (tail or ""), "shop", "t", setmetatable(env, {__index = _G})))()
end
local failed = {}
local function check(name, fn)
	local ok, err = pcall(fn)
	if ok then print("ok   " .. name) else print("FAIL " .. name) failed[#failed + 1] = name .. ": " .. tostring(err) end
end
local function yes() return true end
local function no() return false end
local function zero() return 0 end
local function none() return nil end
local function toggle(v) return {Get = function() return v end} end
local LOG = {Write = function() end}

check("item 7: want_life_priority uses sliders 2/4, the visit floor and unreadable hearts", function()
	local B = {current_round = function() return 6 end}
	local pre = false
	B.is_pre_boss_shop = function() return pre end
	local ui = {max_lives = toggle(true), boss_lives = toggle(true), hearts_regular = toggle(2), hearts_boss = toggle(4)}
	local env = {B = B, ui = ui, dialog = {opened = 7}, Log = LOG, __require = function() return {} end}
	fragment("function B.want_life_priority(", "function B.life_urgent(", env)
	assert(B.want_life_priority({price = 500, filled = 1, total = 4, raw_total = 4}) == true, "regular shop 1/2 heart not wanted")
	assert(B.want_life_priority({price = 500, filled = 2, total = 4, raw_total = 4}) == false, "negative: 2/2 still wanted")
	assert(B.want_life_priority({price = 500, filled = 1, total = 0, raw_total = 0}) == false, "negative: unreadable hearts bought")
	B._life_visit_id, B._life_visit_floor = 7, 2
	assert(B.want_life_priority({price = 500, filled = 1, total = 4, raw_total = 4}) == false, "visit floor ignored")
	B._life_visit_floor = 0
	pre = true
	assert(B.want_life_priority({price = 500, filled = 3, total = 4, raw_total = 4}) == true, "boss shop target 4 ignored")
	ui.max_lives = toggle(false)
	assert(B.want_life_priority({price = 500, filled = 3, total = 4, raw_total = 4}) == true, "lives only before boss ignored")
	pre = false
	assert(B.want_life_priority({price = 500, filled = 0, total = 4, raw_total = 4}) == false, "negative: lives off outside a boss shop")
end)

check("item 7: slider defaults, boss-only switch and life worth", function()
	assert(src:find('life_gear:Slider("Hearts Regular", 0, 4, 2, "%d")', 1, true), "regular default is not 2")
	assert(src:find('life_gear:Slider("Hearts Boss", 0, 4, 4, "%d")', 1, true), "boss default is not 4")
	assert(src:find('ab_menu:Switch("Lives Only Before Boss", true', 1, true), "boss-only switch default is not on")
	local urgent = true
	local env = {B = {life_urgent = function() return urgent end}, S = {why_life = "%d/%d"}}
	local life_option = fragment("local function life_option(life)", "function B.craft_option(", env, "\nreturn life_option")
	local life = life_option({price = 600, filled = 1, total = 4})
	assert(life.worth() == 50000, "wanted life not prioritised")
	urgent = false
	assert(life.worth() == 0, "negative: unwanted life still has worth")
end)

check("item 7: is_pre_boss_shop counts the final shop", function()
	local final = true
	local env = {B = {current_round = function() return 11 end, is_final_shop = function() return final end},
		__require = function() return {run_stage = "combat_11"} end}
	fragment("function B.is_pre_boss_shop()", "function B.boss_lives_only()", env)
	assert(env.B.is_pre_boss_shop() == true, "final shop is not a pre-boss shop")
	final = false
	assert(env.B.is_pre_boss_shop() == false, "negative: ordinary round 11 counted")
end)

check("item 7: settle_life confirms a heart and keeps buying, a failed heart blocks lives", function()
	local measured
	local buyer = {visit = 3, key = "life:0", gold = 1000, skip = {}, misses = 4}
	local shop = {}
	local B = {wr_end = function() end, read_lives = function(c) c.measured_hearts = measured return c end}
	local env = {B = B, buyer = buyer, shop = shop, Log = LOG}
	fragment("function B.settle_life(", "do\n\tlocal family = {", env)
	buyer.life_job = {sent = 0, visit = 3, filled = 1, before = 1000, price = 500}
	measured = 2
	assert(B.settle_life(0.1, 500, nil) == true and buyer.life_job ~= nil, "receipt settled before the heart could appear")
	assert(B.settle_life(1.0, 500, nil) == true)
	assert(buyer.life_job == nil and not buyer.life_blocked and not buyer.skip["life:0"] and B._life_visit_floor == 2, "confirmed heart blocked further lives")
	buyer.key, buyer.gold = "life:0", 1000
	buyer.life_job = {sent = 0, visit = 3, filled = 2, before = 1000, price = 500}
	measured = 2
	assert(B.settle_life(3.0, 500, nil) == true)
	assert(buyer.life_blocked == true and buyer.skip["life:0"] == true, "negative: unconfirmed heart not blocked")
	assert(B.settle_life(4.0, 500, nil) == false, "settled without a job")
end)

check("item 8: final surplus buys a measured heart above the target", function()
	local ui = {final_hearts = toggle(true), max_lives = toggle(true), boss_lives = toggle(false), hearts_boss = toggle(4)}
	local fresh = {price = 500, filled = 3, raw_total = 4}
	local env
	env = {B = {read_lives = function(c) c.life, c.measured_hearts = fresh, fresh.filled return c end},
		ui = ui, buyer = {skip = {}}}
	fragment("function B.final_life(", "function B.settle_life(", env)
	local function run() return env.B.final_life({price = 500, filled = 3}, 900) end
	assert(run() == fresh, "final surplus heart not bought")
	ui.final_hearts = toggle(false)
	assert(run() == nil, "negative: switch off still buys")
	ui.final_hearts = toggle(true)
	ui.hearts_boss = toggle(0)
	assert(run() == fresh, "target 0 stops the final surplus")
	env.buyer.life_blocked = true
	assert(run() == nil, "negative: blocked lives still bought")
	env.buyer.life_blocked = nil
	assert(env.B.final_life({price = 500, filled = 3}, 400) == nil, "negative: life bought without the gold")
	assert(env.B.final_life(nil, 900) == nil, "negative: life bought without an offer")
	fresh.filled = 4
	assert(run() == nil, "negative: bought past the last heart slot")
end)

check("item 4: manual pins are kept and saved for, bot pins are not", function()
	local manual = true
	local ui = {manual_pin = {Get = function() return manual end}}
	local shop = {offers = {}, counts = {}, state = {}}
	local B = {NEVER_BUY = {}, excluded = no, purchase_block = no, count_owned = zero, all_parts_buyable = yes, slots_can_fit = yes,
		card_part_counts = zero, effective_owned_parts = zero, owned_pair_upgrade = none, cap_allows = yes}
	local env = {B = B, ui = ui, shop = shop, buyer = {skip = {}}, pick_key = function(o) return o.item .. ":" .. o.slot end}
	fragment("function B.keep_pin(o)", "function B.pinned_start(", env)
	local card = {item = "item_heart", slot = 1, cost = 5000, pinned = true, manual_pin = true}
	shop.offers = {card}
	assert(B.manual_choice(6000, false) == card, "affordable manual pin not bought")
	local pick, save = B.manual_choice(3000, false)
	assert(pick == nil and save == card, "manual pin not saved for")
	assert(select(2, B.manual_choice(3000, true)) == nil, "negative: final shop saves for a manual pin")
	card.manual_pin = false
	assert(B.manual_choice(6000, false) == nil, "negative: bot pin treated as manual")
	card.manual_pin, manual = true, false
	assert(B.manual_choice(6000, false) == nil and B.keep_pin(card) == false, "negative: switch off still keeps the pin")
end)

check("item 4: card reader marks manual pins and remember_pin keeps bot pins across a reload", function()
	local store = {}
	local B = {bot_pins = {item_heart = true}}
	local env = {B = B, GameRules = {GetMatchID = function() return 42 end},
		Config = {ReadString = function(_, k, d) return store[k] or d end, WriteString = function(_, k, v) store[k] = v end}}
	fragment("function B.remember_pin(", "function B.keep_pin(o)", env)
	local mark = fragment("\t\t\t\tif not pend then B.remember_pin(i, offer.pinned and offer.item) end",
		"\t\t\t\toffers[#offers + 1] = card_option(", env, "\nend", "return function(offer, i, pend)\n")
	local bot = {item = "item_heart", pinned = true}
	mark(bot, 2, nil)
	assert(bot.manual_pin == false and store.auto_pin_2 == "42/item_heart", "bot pin not remembered")
	local user = {item = "item_satanic", pinned = true}
	mark(user, 3, nil)
	assert(user.manual_pin == true and (store.auto_pin_3 or "") == "", "user pin not manual")
	B.bot_pins, B.pin_seen, B.pin_match = {}, nil, nil
	local again = {item = "item_heart", pinned = true}
	mark(again, 2, nil)
	assert(again.manual_pin == false and B.bot_pins.item_heart, "reload turned a bot pin into a manual pin")
end)

local function reroll_env(o)
	o = o or {}
	local buyer = {skip = {}, rerolls = o.paid or 0, free_rerolls = 0}
	local shop = {offers = o.offers or {}, counts = {}, state = o.state or {empty_sockets = 0, free = 2}, specials = {reroll_ready = true,
		reroll = o.cost or 0, reroll_panel = {IsValid = yes}, crafts = {}, scrolls = {}}, strategy = o.strategy or {}}
	local B = {NEVER_BUY = {}, is_final_shop = function() return o.final == true end, roll_enabled = yes, owned_cap_count = function() return 3 end,
		max_items_cap = function() return 6 end, build_phase = function() return o.phase or "items" end, inv_signature = none,
		card_part_counts = zero, effective_owned_parts = zero, owned_pair_upgrade = none, cap_allows = yes, all_parts_buyable = yes,
		slots_can_fit = yes, underbuilt = function() return o.underbuilt == true end, count_owned = zero, plan_allows = yes, route_blocked = no,
		plan_rank = function(_, c) return c.rank or 0 end, life_urgent = no, excluded = no, is_banned_item = no, wanted = no, target_relic = no,
		scroll_fits = yes, sword_redundant = no}
	local ui = {auto_reroll = toggle(true), roll_payment = toggle(o.payment or 2)}
	local env = {B = B, buyer = buyer, shop = shop, ui = ui, Log = LOG, ACH = {relic_mode = no}}
	fragment("function B.already_owned(o)", "function B.search_before_purchase(", env)
	fragment("function B.can_reroll(", "function B.trigger_reroll(", env)
	return B
end

check("item 5: a free reroll never discards a good unpinned card", function()
	local good = {item = "item_heart", cost = 9000, mult = 1.2}
	local B = reroll_env({offers = {good, {item = "item_bfury", cost = 9000, mult = 0.5}}, cost = 0, payment = 2, state = {empty_sockets = 2, free = 2}})
	assert(B.can_reroll(3000, nil, false) == false, "free reroll rolled away a strong card")
	good.mult = 0.6
	assert(B.can_reroll(3000, nil, false) == true, "negative: weak shop not rolled for free")
end)

check("item 5: free search keeps plan cards and route-blocked cards are not kept", function()
	local card = {item = "item_heart", mult = 0.5, rank = 3}
	local B = reroll_env({offers = {card}})
	assert(B.free_search_ok({scrolls = {}}, {}, false, true) == false, "planned card discarded by a free search")
	card.rank = 0
	assert(B.free_search_ok({scrolls = {}}, {}, false, true) == true, "negative: unplanned card kept")
end)

check("item 6: paid reroll thresholds", function()
	local B = reroll_env({cost = 300, state = {empty_sockets = 2, free = 2}, offers = {{item = "item_heart", pinned = true, cost = 1000}}})
	assert(B.can_reroll(3400, nil, false) == false, "all-pinned shop rerolled below 3600")
	B = reroll_env({cost = 300, phase = "affixes", state = {empty_sockets = 2, free = 2},
		offers = {{item = "item_heart", pinned = true, cost = 1000}, {item = "item_satanic", pinned = true, cost = 1000}, {item = "item_bfury", mult = 0.4}}})
	assert(B.can_reroll(3000, nil, false) == false, "scroll hunt below 3200 with two pins")
	assert(B.can_reroll(3300, nil, false) == true, "negative: scroll hunt at 3300 blocked")
	B = reroll_env({cost = 300, offers = {{item = "item_heart", mult = 0.4}, {item = "item_bfury", mult = 0.4}},
		strategy = {six = {reserve = 0, finish = {amount = 4000}}}})
	assert(B.can_reroll(4200, nil, false) == false, "finish reserve ignored")
end)

check("item 9: final_step buys the best fitting scroll and waits on a placement", function()
	local buyer = {skip = {}}
	local emp = 1
	local shop = {state = {}, specials = {scrolls = {
		{index = 0, price = 400, aug = {worth = 900, fit = "ok"}},
		{index = 1, price = 300, aug = {worth = 1200, fit = "ok"}},
		{index = 2, price = 200, aug = {worth = 5000, fit = "ok"}, is_curse = true}}}}
	local env = {B = {grid_empty_sockets = function() return emp end, scroll_fits = yes, final_loose = no}, buyer = buyer, shop = shop,
		Heroes = {GetLocal = function() return 1 end}, Entity = {IsAlive = yes}, __require = function() return {} end}
	fragment("function B.final_step(", "\nend\n", env, "\nend\n")
	local key = function(p) return "s" .. p.index end
	local busy, best = env.B.final_step(0, 1000, key)
	assert(not busy and best == shop.specials.scrolls[2], "best final scroll not picked")
	emp = 0
	assert(select(2, env.B.final_step(0, 1000, key)) == nil, "negative: bought a scroll with no free socket")
	emp, buyer.socket = 1, {}
	assert(env.B.final_step(0, 1000, key) == true, "placement in flight not awaited")
end)

check("item 12: protect_part locks a conflicting partner and releases only its own locks", function()
	local orders, locked = {}, {}
	local inv = {item_yasha = "Y"}
	local protect = true
	local env = {B = {core_part_of = function() return "item_kaya_and_sange" end}, ui = {protect = {Get = function() return protect end}},
		Heroes = {GetLocal = function() return "hero" end}, NPC = {GetItem = function(_, n) return inv[n] end},
		Players = {GetLocal = function() return "p" end}, Vector = function() return 0 end, Entity = {IsEntity = yes},
		Enum = {UnitOrder = {DOTA_UNIT_ORDER_SET_ITEM_COMBINE_LOCK = 32}, PlayerOrderIssuer = {DOTA_ORDER_ISSUER_PASSED_UNIT_ONLY = 3}},
		Item = {IsCombineLocked = function(it) return locked[it] == true end},
		Player = {PrepareUnitOrders = function(_, _, lock, _, it) orders[#orders + 1] = it .. lock locked[it] = lock == 1 return true end}}
	fragment("do\n\tlocal family = {", "B.ROUTE_RANGED_ONLY", env)
	local B = env.B
	assert(B.protect_part({item = "item_kaya"}, nil, nil, {}) == false and orders[1] == "Y1", "conflicting Yasha not locked")
	B.unlock_parts(true)
	assert(orders[2] == "Y0", "own lock not released")
	orders, locked = {}, {Y = true}
	B.held_locks.Y = nil
	assert(B.protect_part({item = "item_kaya"}, nil, nil, {}) == true and #orders == 0, "negative: manual lock touched")
	B.unlock_parts(true)
	assert(#orders == 0, "negative: manual lock released")
	protect, locked = false, {}
	assert(B.protect_part({item = "item_kaya"}, nil, nil, {}) == true and #orders == 0, "negative: switch off still locks")
	assert(not src:find("function B.unlock_reserved_parts", 1, true), "bulk unlock of every combine lock still present")
end)

check("item 13: route_skip rejects off-role parts, keeps wanted ones, Trident guards removed", function()
	local bias = {hero = "ursa"}
	local wanted = {}
	local words = {}
	local B = {ROUTE_ATTACK_ONLY = "maelstrom", ROUTE_SPELL_ONLY = "kaya", build_bias = function() return bias end,
		hero_route = function() return {weight = 0.5} end, keep_pin = no, target_relic = no,
		wanted = function(id) return wanted[id] == true end}
	function B.word_set(text)
		if not words[text] then
			words[text] = {}
			for w in text:gmatch("%S+") do words[text]["item_" .. w] = true end
		end
		return words[text]
	end
	local env = {B = B, plan = function() return {} end}
	fragment("B.ROUTE_RANGED_ONLY", "function B.plan_allows(", env)
	assert(B.route_skip({item = "item_hydras_breath"}) == true, "melee hero kept a ranged-only item")
	wanted.item_hydras_breath = true
	assert(B.route_skip({item = "item_hydras_breath"}) == false, "negative: wanted item skipped")
	bias = {hero = "lina", caster = true}
	assert(B.route_skip({item = "item_maelstrom"}) == true, "caster kept an attack-only item")
	assert(B.route_skip({item = "item_heart"}) == false, "negative: neutral item skipped")
	assert(B.route_blocked({}, {item = "item_maelstrom"}, {}) == true)
	assert(not src:find("B.eats_reserved(", 1, true) and not src:find("B.dual_blocks_trident(", 1, true), "Trident reservation guards remain")
end)

local function spare_env(ids, locks)
	local hero, part, parent = {id = "hero"}, {id = "part"}, {id = "parent"}
	local names = {[part] = "item_ogre_axe", [parent] = "item_black_king_bar"}
	local env = {orders = 0}
	local buyer = {visit = 1}
	local B = {spare_part = yes, same_item = function(a, b) return a == b end, extract_locks = locks,
		read_grid = function() return {cells = {{slot = 3, sockets = {{index = 0, empty = true}}}}} end,
		AUG = {read_affix_manager = function() return {}, {}, {[41] = 1}, ids end}, game_mode = none}
	env.B, env.buyer, env.ui, env.shop = B, buyer, {sell_weak = toggle(true)}, {}
	env.Heroes = {GetLocal = function() return hero end}
	env.Players = {GetLocal = yes}
	env.Entity = {IsEntity = yes, IsAlive = yes, GetIndex = function(e) return e == part and 41 or 7 end, GetOwner = function(e) return e.owner end}
	env.Entities, env.Abilities = {Contains = yes}, {GetAll = function() return {} end}
	env.NPC = {GetItemByIndex = function(_, i) return i == 0 and parent or i == 3 and part or nil end}
	env.Ability = {GetName = function(e) return names[e] end}
	env.Enum, env.Vector, env.Log = {}, zero, LOG
	env.Player = {PrepareUnitOrders = function() env.orders = env.orders + 1 return true end}
	fragment("function B.sell_spare_part(", "function B.can_start_part(", env)
	buyer.direct_parts = {[41] = {hero = hero, item = part, idx = 41, name = "item_ogre_axe", parent = "item_black_king_bar", visit = 1}}
	return env
end

check("item 11: spare part is kept while the affix manager still sees an affix or an extract lock", function()
	local env = spare_env({[41] = {[0] = 77}})
	assert(not env.B.sell_spare_part(1) and env.orders == 0, "sold a part whose affix the grid had not drawn yet")
	env = spare_env({}, {[41] = {item_idx = 41, aff_idx = 5}})
	assert(not env.B.sell_spare_part(1) and env.orders == 0, "sold a part held by an extract lock")
	env = spare_env({})
	assert(env.B.sell_spare_part(1) and env.orders == 1, "control: empty spare part not sold")
end)

check("item 11: spare_part keeps a target relic part and manual pins", function()
	local relic = false
	local B = {same_count = function(c, id) return c[id] or 0 end, wanted = no, target_relic = function() return relic end,
		target_relic_part = no, same_item = function(a, b) return a == b end, is_part_of = function(a, b) return b == "item_bkb2" end}
	local env = {B = B, shop = {picked = {}}, plan = function() return {items = {}} end}
	fragment("function B.spare_part(", "function B.sell_spare_part(", env)
	local row = {name = "item_ogre_axe", parent = "item_black_king_bar"}
	local c = {six = {slots = {}}}
	local counts = {item_ogre_axe = 1, item_black_king_bar = 1}
	assert(B.spare_part(row, c, counts, {}) == true, "control: spare part not sellable")
	relic = true
	assert(B.spare_part(row, c, counts, {}) == false, "sold a target relic part")
	relic = false
	assert(B.spare_part(row, c, counts, {{item = "item_bkb2", manual_pin = true}}) == false, "sold a part of a manual pin")
	env.shop.picked = {{live = {item = "item_bkb2"}}}
	assert(B.spare_part(row, c, counts, {}) == false, "sold a part of a picked live card")
end)

local function swap_env(o)
	local items = o.items
	local costs = o.costs
	local env = {orders = 0, clicks = 0}
	local buyer = {skip = {}, visit = 1}
	local shop = {state = {free = 0}, counts = {}, offers = o.offers, specials = {crafts = o.crafts or {}, offers = o.lto or {}}, strategy = {}}
	local B = {is_late_shop = no, max_items_cap = function() return 6 end, owned_cap_count = function() return 6 end, free_total_slots = zero,
		plan_allows = yes, spend_allowed = yes, route_blocked = no, NEVER_BUY = {}, EARLY_JUNK = {}, count_owned = zero, target_relic = no,
		owned_boot_branch = none, item_cost = function(id, price) return costs[id] or price end, purchase_block = no, excluded = no,
		all_parts_buyable = yes, card_part_counts = function() return 0, 0, 1, 1 end, next_unowned_part = function(c) return c.parts[1] end,
		AUG = {read_affix_manager = function() return {}, {}, o.counts, o.ids end}, game_mode = none,
		read_grid = function() return {cells = o.cells} end, current_round = function() return 9 end, is_cap_item = yes,
		is_part_of = no, plan_keep = no, is_wrong_boot_sibling = no, has_finished_parent_of = none, is_raw_component = yes,
		run_shop_script = function() env.clicks = env.clicks + 1 return true end, BUY_ROW_JS = "", send_lock_item = yes, orb_on = no}
	env.B, env.buyer, env.shop = B, buyer, shop
	env.ui = {sell_weak = toggle(true)}
	env.hero_key = function() return "axe" end
	env.ITEM_DATA = {}
	env.Heroes = {GetLocal = function() return "hero" end}
	env.Players = {GetLocal = yes}
	env.Entity = {IsEntity = yes, IsAlive = yes, GetIndex = function(e) return e.idx end}
	env.NPC = {GetItemByIndex = function(_, i) return items[i] end}
	env.Ability = {GetName = function(e) return e.name end}
	env.Item = {GetCost = function(e) return costs[e.name] end}
	env.Enum, env.Vector, env.Log = {}, zero, LOG
	env.affix_set = function() return {} end
	env.Player = {PrepareUnitOrders = function() env.orders = env.orders + 1 return true end}
	if src:find("function B.extract_destination(", 1, true) then fragment("function B.extract_destination(", "function B.extract_step(", env) end
	fragment("function B.try_swap_weak_slot(", "function build.OnUnitInventoryUpdated(", env)
	return env
end

check("item 10: final shop swaps a 2600g raw item for a 4200g card at mult 1.0", function()
	local function make()
		return swap_env({items = {[0] = {name = "item_victim", idx = 17}}, costs = {item_victim = 2600, item_card = 4200},
			offers = {{item = "item_card", slot = 1, cost = 4200, mult = 1.0, parts = {{item = "item_part"}}}},
			cells = {{slot = 0, sockets = {{index = 0, empty = true}}}}, counts = {[17] = 1}, ids = {}})
	end
	local env = make()
	assert(env.B.try_swap_weak_slot(5000, true, 10) == true and env.orders == 1 and env.buyer.sale.nm == "item_victim", "final swap not made")
	env = make()
	assert(not env.B.try_swap_weak_slot(5000, false, 10) and env.orders == 0, "negative: non-final shop swapped below 6500")
	env = make()
	env.shop.specials.crafts = {{item = "item_x", cost = 100}}
	assert(not env.B.try_swap_weak_slot(5000, true, 10) and env.orders == 0, "negative: swapped while a craft was ready")
end)

check("item 10: a valuable affix is extracted before the sale, never sold without a safe extraction", function()
	local function make(lto)
		return swap_env({items = {[0] = {name = "item_victim", idx = 17}, [2] = {name = "item_dest", idx = 30}},
			costs = {item_victim = 900, item_card = 5300, item_dest = 5000},
			offers = {{item = "item_card", slot = 1, cost = 5300, mult = 1.2, parts = {{item = "item_part"}}}},
			cells = {{slot = 0, sockets = {{index = 0, empty = false, rarity = 4}}}, {slot = 2, sockets = {{index = 0, empty = true}}}},
			counts = {[17] = 1, [30] = 1}, ids = {[17] = {[0] = 555}}, lto = lto})
	end
	local env = make({{item = "item_dark_carnival_socket_tool_extract", price = 300, panel = {IsValid = yes}}})
	assert(env.B.try_swap_weak_slot(9500, false, 10) == true and env.orders == 0 and env.clicks == 1, "Extract Tool not bought first")
	assert(env.buyer.tool_job and env.buyer.tool_job.extract_slot == 0 and env.buyer.tool_job.aff_idx == 555, "extract job not set")
	assert(env.B.extract_locks[17] and env.B.extract_locks[17].aff_idx == 555, "extract lock not set")
	env = make({})
	assert(not env.B.try_swap_weak_slot(9500, false, 10) and env.orders == 0, "negative: sold an item with a valuable affix")
end)

local function tool_env(manager, sockets, rarity_paid)
	local host = {}
	local B = {AUG = {read_affix_manager = manager, curse_id = function(r) return type(r) == "string" and r:find("curse", 1, true) ~= nil end,
		classify = function(_, raw) return (raw or ""):find("extra_charge", 1, true) and "extra_charge" or ((raw or ""):find("curse", 1, true) and "curse" or "other") end},
		game_mode = none, keep_score = zero, block_auto_affix = no, is_other_hero_ability = no, owned_cap_count = function() return 6 end,
		is_final_shop = no, tool_revision = 1}
	local env = {B = B, ui = {cleanse = toggle(true)}, buyer = {cleanse_paid = rarity_paid},
		Heroes = {GetLocal = function() return "hero" end}, NPC = {GetItemByIndex = function(_, i) return i == 0 and host or nil end},
		Entities = {Contains = yes}, Ability = {GetName = function() return "item_blink" end}, Entity = {GetIndex = function() return 7 end},
		augment_worth = function() return 100, false, false end,
		read_grid = function() return {cells = {{slot = 0, sockets = sockets}}} end}
	fragment("function B.cleanse_target(", "function B.prepare_tool(pick)", env)
	return B
end

check("item 19: socket tools use affix-manager ids, special floor, S-tier boost and copy/upgrade constants", function()
	local function mgr() return {[7] = {[0] = "item_dark_carnival_affix_extra_charge"}}, {}, {[7] = 2}, {[7] = {[0] = 900}} end
	local B = tool_env(mgr, {{index = 0, empty = false, rarity = 3, ability = ""}, {index = 1, empty = true}})
	local v = B.socket_value("item_dark_carnival_socket_tool_duplicate", {}, {}, {})
	assert(math.abs(v - 2525 * 1.15 * 1.35) < 0.01, "duplicate value " .. tostring(v))
	v = B.socket_value("item_dark_carnival_socket_tool_upgrade", {}, {}, {})
	assert(math.abs(v - 2198 * 1.15 * 1.35) < 0.01, "upgrade value " .. tostring(v))
	B = tool_env(mgr, {{index = 0, empty = false, rarity = 8, ability = ""}, {index = 1, empty = true}})
	assert(B.socket_value("item_dark_carnival_socket_tool_upgrade", {}, {}, {}) == 0, "negative: upgraded a rarity 8 affix")
	local function cursed() return {[7] = {[0] = "item_dark_carnival_affix_curse_x"}}, {}, {[7] = 2}, {[7] = {[0] = 900}} end
	B = tool_env(cursed, {{index = 0, empty = false, rarity = 3, ability = ""}, {index = 1, empty = true}})
	assert(B.socket_value("item_dark_carnival_socket_tool_duplicate", {}, {}, {}) == 0, "negative: duplicated a curse")
end)

check("item 20: cleanser target and click are keyed by the affix id", function()
	local id = 901
	local function mgr() return {[7] = {[1] = "item_dark_carnival_affix_curse_item_gold_cost"}}, {}, {[7] = 2}, {[7] = {[1] = id}} end
	local panel = {IsValid = yes, IsVisible = yes}
	local B = tool_env(mgr, {{index = 0, empty = true}, {index = 1, empty = false, rarity = -1, panel = panel}}, {[900] = true})
	local job = B.cleanse_target({})
	assert(job and job.key == 901 and job.affix == 901 and job.index == 1 and job.priority == 5, "new curse in a paid socket not targeted")
	assert(B.tool_panel(job) == panel, "cleanser click not found")
	id = 902
	assert(B.tool_panel(job) == nil, "negative: clicked after the curse id changed")
	id = 901
	B = tool_env(mgr, {}, {[901] = true})
	assert(B.cleanse_target({}) == nil, "negative: paid curse targeted again")
end)

check("item 18: room profile feeds pressure, dry and the hero role into souvenir fit", function()
	local B = {current_round = function() return 6 end}
	local env = {B = B, Heroes = {GetLocal = function() return "hero" end}, Entity = {GetIndex = function() return 5 end}}
	fragment("function B.room_profile(prof)", "function build.OnEntityHurt(", env)
	local prof = {}
	B.room = {idx = 5, stage = "combat_6", n = 10, low = 0, dry = 3, deaths = 0, peak = 0.2}
	B.room_profile(prof)
	assert(prof.dry == true and prof.pressure == false, "dry room not detected")
	B.room.deaths = 1
	B.room_profile(prof)
	assert(prof.pressure == true, "death not counted as pressure")
	B.room.stage = "combat_2"
	B.room_profile(prof)
	assert(prof.pressure == false and prof.dry == false, "negative: stale room used")
	assert(src:find("\tB.room_profile(prof)\n\tfor _, entry in ipairs(specials.crafts", 1, true), "shop plan does not read the room profile")
	local hk = "axe"
	local SB = {skip_souvenir = no, held_relics = function() return {} end, kunkka_sabre = no, item_rules_on = yes, RELIC_ROLE = {},
		run_vector = function() return {} end, current_round = function() return 5 end}
	local senv = {B = SB, Heroes = {GetLocal = function() return "hero" end}, Hero = {GetPrimaryAttribute = function() return 2 end},
		ATTRIBUTE = {[0] = "str", [1] = "agi", [2] = "int"}, hero_key = function() return hk end, strip_dc = function(s) return s end}
	fragment("B.pve_profiles = {", "function B.shop_mode()", senv)
	fragment("function B.souvenir_fit(key, prof)", "\nend\n", senv, "\nend\n")
	assert(SB.souvenir_fit("old_pebble", {attacker = false}) == 1.08, "frontline hero role ignored")
	hk = "lina"
	assert(SB.souvenir_fit("old_pebble", {attacker = false}) == 0.90, "negative: ranged hero given the frontline fit")
end)

local function panel(id, o)
	o = o or {}
	local p = {children = o.children or {}, text = o.text, relic = o.relic, classes = o.classes or {}}
	function p:GetID() return id end
	function p:IsVisible() return true end
	function p:IsValid() return true end
	function p:GetPanelType() return o.type or "Panel" end
	function p:HasClass(c) return self.classes[c] == true end
	return p
end

check("item 2: Crumpy never reads a trade or upgrade card as a souvenir pick", function()
	local function each_child(p, fn)
		for _, c in ipairs(p.children) do
			if fn(c) ~= false then each_child(c, fn) end
		end
	end
	local B = {room_profile = none, souvenir_fit = function() return 1 end, bp_souv = none, kunkka_sabre = no, block_auto_card = no}
	local env = {B = B, each_child = each_child, text_of = function(p) return p.text end, upper = string.upper,
		stats_view = function() return {} end, hero_profile = function() return {} end, ACH = {souvenir_mode = no},
		card_souvenir = function(p) return p.relic end, SOUVENIR_TIER = {gatling_core = "S", moon_glaive = "C"},
		TIER_POINTS = {S = 5, C = 1}, souvenir_stats = none, read_augment = none, augment_worth = zero}
	local best = fragment("B.SOUVENIR_REWARDS = {", "\nlocal function option_panel(", env, "\nreturn best_souvenir")
	local trade = panel("EventOption0", {relic = "gatling_core", children = {panel("t", {text = "Trade your Gatling Core"})}})
	local plain = panel("EventOption1", {relic = "moon_glaive"})
	local dlg = panel("dlg", {children = {trade, plain}})
	assert(best(dlg, "npc_dc_crumpy") == "moon_glaive", "Crumpy trade card picked")
	assert(best(dlg, "npc_dc_door_prize") == "gatling_core", "control: door prize best souvenir")
	assert(B.souvenir_reward_kind(trade) == -1)
	local legend = panel("EventOption2", {children = {panel("l", {text = "Legendary Souvenir Augment"})}})
	assert(B.souvenir_reward_kind(legend) == 2, "legendary upgrade not classified")
	legend.classes.Disabled = true
	assert(B.souvenir_reward_kind(legend) == nil, "negative: disabled upgrade classified")
end)

check("send_purchase refuses route-blocked, plan-rejected, ally-aura and partial-aura picks before any click", function()
	local sent, logs = {}, {}
	local route, plan, block, partial = false, true, {}, true
	local B = {plan_allows = function() return plan end, spend_allowed = yes, route_blocked = function() return route end,
		purchase_block = function(name, refresh) assert(refresh == true, "purchase_block not refreshed") return block[name] end,
		allow_partial_aura = function() return partial end, protect_part = yes,
		wr_begin = function() end, wr_end = function() end, next_unowned_part = none, count_owned = zero,
		wr_dispatch = function(pick) sent[#sent + 1] = pick.item return true, {item = pick.item}, 1 end}
	local env = {B = B, ui = {protect = toggle(false)}, shop = {strategy = {}, counts = {}, money = 900}, buyer = {},
		Log = {Write = function(s) logs[#logs + 1] = s end}}
	local send = fragment("local function send_purchase(pick, way, forced_part)", "\nend\n", env, "\nend\nreturn send_purchase")
	assert(send({item = "item_trident_part", kind = "card"}, 1) == true and #sent == 1, "control: clean pick not dispatched")
	route = true
	assert(send({item = "item_trident_part", kind = "card", manual_pin = true}, 1) == false and #sent == 1, "route-blocked manual pin was bought")
	route, plan = false, false
	assert(send({item = "item_x", kind = "card"}, 1) == false and #sent == 1, "plan-rejected pick was bought")
	plan, block = true, {item_pipe = "ally_aura"}
	assert(send({item = "item_pipe", kind = "card"}, 1) == false and #sent == 1, "ally aura pick was bought")
	assert(#logs == 1 and logs[1]:find("item_pipe", 1, true), "ally_aura cancel not logged")
	block = {item_ring = "user_ban"}
	assert(send({item = "item_vladmir", kind = "card"}, 1, {item = "item_ring"}) == false and #sent == 1, "blocked forced part was bought")
	assert(#logs == 1, "negative: a non-aura block logged as ally_aura")
	block, partial = {}, false
	assert(send({item = "item_vladmir", kind = "part"}, 1) == false and #sent == 1, "partial aura part was bought")
	assert(send({item = "item_vladmir", kind = "card"}, 1) == true and #sent == 2, "negative: allow_partial_aura gated a full card")
end)

check("purchase_block reports ally_aura from a refreshed team scan", function()
	local scans = {}
	local has = {}
	local B = {AURA_FAMILY = {item_vladmir = "vladmir", item_pipe = "pipe"}, largo_crit = no, excluded = no, kunkka_sabre = no, item_rules_on = yes,
		skip_souvenir = no, count_owned = zero, safe_slippers = yes,
		scan_ally_auras = function(refresh) scans[#scans + 1] = refresh return has end}
	local env = {B = B, hero_key = function() return "sven" end, strip_dc = function(s) return s end}
	fragment("function B.aura_family(name)", "\nfunction B.is_banned_item(", env)
	assert(B.purchase_block("item_pipe", true) == nil and scans[1] == true, "control: free aura blocked")
	has = {pipe = true}
	assert(B.purchase_block("item_pipe", true) == "ally_aura", "ally pipe not reported")
	assert(B.purchase_block("item_dc_pipe") == "ally_aura", "dc variant not normalised")
	assert(B.purchase_block("item_vladmir") == nil, "negative: other family blocked")
	has = {vladmir = true}
	B.count_owned = function(n) return n == "item_lifesteal" and 1 or 0 end
	assert(B.purchase_block("item_dc_craft_3") == "unverified_aura", "unverified craft aura not blocked")
	assert(B.purchase_block("item_harpoon") == nil, "negative: non-aura item blocked")
end)


check("item 7: a final-shop scroll whose placement timed out blocks a second scroll purchase", function()
	local function run(state_landed)
		local B = {socket_move = {job = {final = true}, idx = 77, affix = "scroll", item = "host", index = 1, until_t = 5, emp0 = 1, rev0 = 0},
			live_affix = function() return "scroll" end, grid_empty_sockets = function() return state_landed and 0 or 1 end,
			prune_socket_queue = function() end, slotted_affixes = {}, tool_revision = 0, same_augment = no}
		local buyer = {skip = {}}
		local env = {B = B, buyer = buyer, Log = LOG, os = {clock = function() return 6 end},
			Heroes = {GetLocal = function() return "hero" end}, Entities = {Contains = yes},
			Entity = {Get = function() return "scroll" end, GetOwner = function() return state_landed and "host" or "hero" end, GetIndex = function() return 3 end},
			NPC = {GetItemByIndex = function() return nil end}, Ability = {GetName = function() return "item_host" end},
			read_grid = function() return {cells = {}} end, selfplay_on = no, grid_open = no}
		fragment("function B.final_missed(", "function B.grid_empty_sockets(", env)
		B.check_socket_moves(6)
		local scroll = {index = 2, price = 300, aug = {worth = 50, fit = "good"}}
		local shop = {specials = {scrolls = {scroll}}, state = {}}
		local fenv = {B = B, buyer = buyer, shop = shop, Heroes = {GetLocal = function() return "hero" end},
			Entity = {IsAlive = yes}, grid_open = function() return B.open_grid end, __require = function() return {} end}
		B.grid_empty_sockets, B.scroll_fits, B.final_loose = function() return (B.free or 1) - (B.filled_socks and next(B.filled_socks) and not state_landed and 1 or 0) end, yes, no
		fragment("function B.final_step(t, money, key)", "\nend\n", fenv, "\nend\n")
		local busy, pick = B.final_step(7, 1000, function(p) return "s" .. p.index end)
		return B, busy, pick
	end
	local B, busy, pick = run(false)
	assert(B.final_unplaced and B.final_unplaced.idx == 77, "an unconfirmed final placement was not remembered")
	assert(not busy and pick == nil, "a second scroll was bought while the first paid scroll is unplaced")
	local key = function(p) return "s" .. p.index end
	B.free = 2
	busy, pick = B.final_step(7.2, 1000, key)
	assert(pick and pick.index == 2, "one missed placement stopped purchases for the other free sockets")
	B.open_grid = true
	busy, pick = B.final_step(7.2, 1000, key)
	assert(pick == nil, "an open grid shows the held socket again, it stays kept")
	B.open_grid = nil
	busy, pick = B.final_step(30, 1000, key)
	assert(pick == nil, "the socket stays kept after its hold ends")
	local first = B.final_unplaced
	B.final_unplaced.idx, B.final_unplaced.hidden, B.filled_socks = nil, nil, nil
	B.free = 1
	busy, pick = B.final_step(7.3, 1000, key)
	assert(pick == nil, "the only socket is kept for a paid scroll that is not placed")
	B.free = 2
	busy, pick = B.final_step(7.4, 1000, key)
	assert(pick and pick.index == 2, "a second free socket was not used")
	B.final_missed("second", 78, 7.4)
	busy, pick = B.final_step(7.4, 1000, key)
	assert(B.final_unplaced.n == 2 and pick == nil, "two unplaced scrolls keep two sockets")
	B.final_placed()
	assert(B.final_unplaced.n == 1, "one landed scroll frees one reserve")
	busy, pick = B.final_step(7.4, 1000, key)
	assert(pick and pick.index == 2)
	B.final_unplaced = first
	B.final_unplaced.idx, B.free = 77, 1
	B.slotted_affixes[77] = true
	busy, pick = B.final_step(7.5, 1000, function(p) return "s" .. p.index end)
	assert(pick and pick.index == 2 and B.final_unplaced == nil, "control: the scroll was not offered once the unplaced one landed")
	B, busy, pick = run(true)
	assert(B.final_unplaced == nil and pick and pick.index == 2, "negative: a landed placement blocked the next scroll")
	B.final_unplaced = {idx = 77, hero = "hero", at = 1}
	busy, pick = B.final_step(40, 1000, function(p) return "s" .. p.index end)
	assert(pick and B.final_unplaced == nil, "negative: a stale unplaced marker past 35 s still blocked the scroll")
end)

check("item 7: checkout runs the final step before the chest and shop reads while a final scroll is pending", function()
	local head = "\tlocal cur_sig = B.inv_signature()\n\tlocal final_s = B.is_final_shop()\n"
	local i = assert(src:find(head, 1, true))
	local j = i + #head
	local k = src:find("\n", j, true)
	local line = src:sub(j, k - 1)
	assert(line:find("if final_s and (buyer.socket or B.socket_move or B.final_unplaced) and B.final_step(t, money, pick_key) then return end", 1, true),
		"no early final step right after final_s: " .. line)
end)


check("item 8: Crumpy takes the souvenir augment upgrade when the held meta souvenirs outweigh a weak new one", function()
	local function panel(id, kind, relic)
		return {kind = kind, relic = relic, IsValid = yes, IsVisible = yes, GetID = function() return id end, kids = {}}
	end
	local prof = {bias = {confidence = 1, meta = {relics = {"a_rel", "b_rel"}}, held = {a_rel = true, b_rel = true}}}
	local B = {room_profile = function() end, skip_souvenir = no, kunkka_sabre = no, bp_souv = none, block_auto_card = no,
		souvenir_fit = function() return 1 end}
	B.souvenir_reward_kind = function(p) return p.kind end
	local env = {B = B, TIER_POINTS = {S = 6, A = 4, B = 2, C = 1}, SOUVENIR_TIER = {weak_rel = "C", strong_rel = "S"},
		stats_view = function() return {} end, hero_profile = function() return prof end,
		ACH = {souvenir_mode = no}, souvenir_stats = none, read_augment = none, augment_worth = zero,
		card_souvenir = function(p) return p.relic end,
		each_child = function(parent, fn) for _, c in ipairs(parent.kids or {}) do fn(c) end end}
	local best = fragment("function B.meta_rank(prof, key)", "\nlocal function option_panel(", env, "\nreturn best_souvenir")
	local up = panel("EventOption1", 2)
	local weak = panel("EventOption2", nil, "weak_rel")
	local dlg = {kids = {up, weak}}
	local relic, points, card, rarity = best(dlg, "npc_dota_crumpy")
	assert(relic == nil and points == nil and card == up and rarity == 2, "Crumpy ignored a legendary augment upgrade for the held meta souvenirs")
	assert(B.meta_rank(prof, "b_rel") == 2 and B.meta_rank(prof, "x") == nil, "meta_rank does not read the meta route order")
	dlg.kids = {up, panel("EventOption3", nil, "a_rel")}
	relic, points, card, rarity = best(dlg, "npc_dota_crumpy")
	assert(relic == "a_rel" and card ~= up and rarity == nil, "negative: the top meta souvenir lost to the upgrade")
	dlg.kids = {up, weak}
	relic, points, card, rarity = best(dlg, "npc_dota_door_prize")
	assert(relic == "weak_rel" and rarity == nil, "negative: a non-Crumpy dialog took the upgrade")
	prof.bias = nil
	relic, points, card, rarity = best({kids = {up, weak}}, "npc_dota_crumpy")
	assert(relic == "weak_rel" and rarity == nil, "negative: no meta route still preferred the upgrade")
	assert(B.prefer_augment(nil, 2) == false, "negative: prefer_augment without profile")
end)

assert(#failed == 0, "\n" .. table.concat(failed, "\n"))
print("r420e shop OK")
