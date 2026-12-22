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
	env = {B = {last_shop_check = no, read_lives = function(c) c.life, c.measured_hearts = fresh, fresh.filled return c end},
		ui = ui, buyer = {skip = {}}, life_key = "life:0", t = 0, money = 900, final_s = true}
	local function run()
		env.pick, env.life = nil, {price = 500, filled = 3}
		fragment("\tif not pick and final_s then\n\t\tif B.last_shop_check(t, money, true) then return end",
			"\n\tif not pick then\n\t\tlocal why = shop.save_target", env, "", "")
		return env.pick
	end
	assert(run() == fresh, "final surplus heart not bought")
	ui.final_hearts = toggle(false)
	assert(run() == nil, "negative: switch off still buys")
	ui.final_hearts = toggle(true)
	fresh.filled = 4
	assert(run() == nil, "negative: bought past the last heart slot")
end)

check("item 4: manual pins are kept and saved for, bot pins are not", function()
	local manual = true
	local ui = {manual_pin = {Get = function() return manual end}}
	local shop = {offers = {}, counts = {}, state = {}}
	local B = {NEVER_BUY = {}, purchase_block = no, count_owned = zero, all_parts_buyable = yes, slots_can_fit = yes,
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
		scroll_fits = yes}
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
	local env = {B = {grid_empty_sockets = function() return emp end, scroll_fits = yes}, buyer = buyer, shop = shop,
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
	local env = {B = B}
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

assert(#failed == 0, "\n" .. table.concat(failed, "\n"))
print("r420e shop OK")
