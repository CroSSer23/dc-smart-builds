local f = assert(io.open(assert(arg[1]), "rb"))
local src = f:read("a"):gsub("\r\n", "\n")
f:close()
local function fragment(first, last, env, tail)
	local i = assert(src:find(first, 1, true), first)
	local j = assert(src:find(last, i + #first, true), last)
	return assert(load(src:sub(i, j - 1) .. (tail or ""), "r153_shop", "t", setmetatable(env, {__index = _G})))()
end
local function yes() return true end
local function no() return false end
local function zero() return 0 end
local function none() return nil end
local function opt(v) return {Get = function() return v end} end
local failed, passed = {}, 0
local function case(name, fn)
	local ok, err = pcall(fn)
	if ok then passed = passed + 1 else failed[#failed + 1] = name .. ": " .. tostring(err) end
	print((ok and "ok   " or "FAIL ") .. name)
end

case("spare part sale waits for confirmed empty sockets", function()
	local hero, part, parent = {id = "hero"}, {id = "part"}, {id = "parent"}
	local names = {[part] = "item_ogre_axe", [parent] = "item_black_king_bar"}
	local orders, cell, affixes = 0, nil, {}
	local buyer = {visit = 1}
	local B = {
		spare_part = yes, same_item = function(a, b) return a == b end,
		read_grid = function() return {cells = {cell}} end,
		AUG = {read_affix_manager = function() return {}, {}, {[41] = 2}, {} end}, game_mode = none
	}
	fragment("function B.sell_spare_part(", "function B.can_start_part(", {
		B = B, buyer = buyer, ui = {sell_weak = opt(true)}, shop = {},
		Heroes = {GetLocal = function() return hero end}, Players = {GetLocal = yes},
		Entity = {IsEntity = yes, IsAlive = yes, GetIndex = function(e) return e == part and 41 or 7 end,
			GetOwner = function(e) return e.owner end},
		Entities = {Contains = yes}, Abilities = {GetAll = function() return affixes end},
		NPC = {GetItemByIndex = function(_, i) return i == 0 and parent or i == 3 and part or nil end},
		Ability = {GetName = function(e) return names[e] or e.name end},
		Enum = {}, Vector = zero, Log = {Write = yes},
		Player = {PrepareUnitOrders = function() orders = orders + 1 return true end}
	})
	local function try(c)
		cell, buyer.sale, buyer.sale_blocked = c, nil, nil
		buyer.direct_parts = {[41] = {hero = hero, item = part, idx = 41, name = "item_ogre_axe", parent = "item_black_king_bar", visit = 1}}
		local before = orders
		local sold = B.sell_spare_part(1)
		assert(sold == (orders > before))
		return sold
	end
	assert(not try({slot = 3}), "missing sockets field")
	assert(not try({slot = 3, sockets = {}}), "empty list from hidden panel")
	assert(not try({slot = 3, sockets = {{index = 0, empty = false}}}), "occupied socket")
	affixes = {{name = "item_dark_carnival_affix_lifesteal", owner = part}}
	assert(not try({slot = 3, sockets = {{index = 0, empty = true}}}), "panel empty but affix attached")
	affixes = {{name = "item_dark_carnival_affix_lifesteal", owner = parent}}
	assert(try({slot = 3, sockets = {{index = 0, empty = true}, {index = 1, empty = true}}}), "confirmed empty")
	assert(orders == 1)
end)

local function card(item, extra)
	local o = {item = item, slot = 0, mult = 1, cost = 1500, parts_sum = 1500,
		parts = {{item = "item_lifesteal", index = 0, owned = true, price = 900}, {item = "item_recipe_" .. item, index = 1, recipe = true, price = 600}}}
	for k, v in pairs(extra or {}) do o[k] = v end
	return o
end

case("pinned or started fallback purchase honours defer", function()
	local shop = {offers = {}, counts = {}}
	local env = {
		shop = shop, money = 5000, buyer = {skip = {}, crafted_items = {}}, Log = {Write = yes},
		pick_key = function(o) return o.item .. ":" .. o.slot end,
		B = {NEVER_BUY = {}, excluded = no, count_owned = zero, effective_owned_parts = zero, owned_pair_upgrade = none,
			cap_allows = yes, all_parts_buyable = yes, slots_can_fit = yes, owned_cap_count = zero, max_items_cap = function() return 6 end,
			plan_allows = yes, purchase_block = no, route_blocked = no, already_owned = no, spend_allowed = yes, meta_grade = zero}
	}
	local run = function() env.pick = nil fragment("\tif not pick then\n\t\tlocal best_pin, best_pm", "\n\tlocal last_life = want_max_life", env) return env.pick end
	env.B.card_part_counts = fragment("function B.card_part_counts(", "function B.send_lock_item(", {B = {}}, "return B.card_part_counts")
	local vlad = card("item_vladmir", {defer = "covered"})
	shop.offers[1] = vlad
	assert(run() == nil, "covered Vladmir bought through fallback")
	vlad.defer, vlad.pinned = "user_ban", true
	assert(run() == nil, "banned pinned card bought through fallback")
	vlad.defer = nil
	assert(run() == vlad)
end)

case("partial craft honours defer", function()
	local shop = {offers = {}, counts = {}}
	local B = {free_total_slots = function() return 3 end, max_items_cap = function() return 6 end, owned_cap_count = function() return 2 end,
		is_final_shop = no, count_owned = zero, excluded = no, item_cost = function(_, c) return c end, NEVER_BUY = {},
		is_cap_item = yes, is_raw_component = no, part_priority = zero,
		plan_allows = yes, already_owned = no, partial_useful = yes, spend_allowed = yes, purchase_block = no, allow_partial_aura = yes,
		next_unowned_part = function(o) for _, p in ipairs(o.parts) do if not p.owned then return p end end end}
	B.card_part_counts = fragment("function B.card_part_counts(", "function B.send_lock_item(", {B = {}}, "return B.card_part_counts")
	fragment("function B.can_start_part(", "function B.slot_aug_worth(", {B = B, shop = shop, buyer = {skip = {}, crafted_items = {}}, ITEM_DATA = {}, ui = {}})
	local o = card("item_satanic", {cost = 5000, parts_sum = 5000, defer = "covered"})
	o.parts[2] = {item = "item_reaver", index = 1, price = 2800}
	o.parts[3] = {item = "item_recipe_satanic", index = 2, recipe = true, price = 1300}
	shop.offers[1] = o
	assert(B.pick_partial_craft(3000) == nil, "covered Satanic started through partial craft")
	o.defer = nil
	local got, part = B.pick_partial_craft(3000)
	assert(got == o and part.item == "item_reaver")
end)

case("reroll budget is based on gold at shop entry", function()
	local buyer = {reroll_spent = 400, rerolls = 1}
	local shop = {money = 8000}
	local env = {force_read_shop = yes, shop = shop, gold = function() return shop.money end, log_shop_plan = yes, buyer = buyer, t = 0}
	fragment("\tforce_read_shop(t)\n\tmoney = shop.money or gold()", "\n\tlocal cur_sig = B.inv_signature()", env)
	assert(env.money == 8000 and buyer.visit_money == 8000, "visit_money not recorded at entry")
	shop.money = 2000
	fragment("\tforce_read_shop(t)\n\tmoney = shop.money or gold()", "\n\tlocal cur_sig = B.inv_signature()", env)
	assert(buyer.visit_money == 8000)
	local final = true
	local B = {current_round = function() return 12 end, is_final_shop = function() return final end}
	fragment("function B.roll_enabled(", "function B.free_search_ok(", {B = B, buyer = buyer,
		ui = {auto_reroll = opt(true), roll_round = opt(1), roll_gold = opt(0), roll_payment = opt(2), roll_reserve = opt(0)}})
	assert(B.roll_enabled(500, 2000), "final budget computed from post-purchase gold")
	assert(not B.roll_enabled(1700, 2000))
	final = false
	assert(B.roll_enabled(700, 2000) and not B.roll_enabled(800, 2000))
end)

case("signature augment keeps a card out of search rerolls", function()
	local B = {roll_enabled = yes, underbuilt = yes, is_cap_item = yes, wanted = no, path_step = none, plan_index = none,
		bp_plan = function() return {items = {}} end}
	fragment("function B.search_before_purchase(", "function B.can_reroll(", {B = B, TOOL_GOLD = {}, ITEM_DATA = {},
		ui = {roll_priority = opt(2)}, buyer = {crafted_items = {}},
		shop = {strategy = {}, picked = {}, specials = {reroll_ready = true, reroll = 0, reroll_panel = {IsValid = yes}}}})
	local p = {item = "item_heart", kind = "offer", cost = 3000}
	assert(B.search_before_purchase(p, 4000))
	p.signature_aug = true
	assert(not B.search_before_purchase(p, 4000), "reroll searched past a signature augment")
end)

case("signature augment producers", function()
	local worth = {}
	local function aw(aug) return worth[aug][1], worth[aug][2], false end
	local offer = {item = "item_heart", signature_aug = true}
	local env = {offer = offer, augment_worth = aw, owned_rows = {}}
	local function card_run(list)
		offer.augments = list
		fragment("\tlocal aug_pos, aug_neg, has_great_aug, best_fit = 0, 0, false, nil\n", "\toffer.cost, offer.aug_total, offer.aug_fit = cost, aug_pos + aug_neg, best_fit", env)
		return offer.signature_aug
	end
	local r4, main, weak, curse = {rarity = 4}, {rarity = 1}, {rarity = 2}, {rarity = 5}
	worth[r4], worth[main], worth[weak], worth[curse] = {300, false}, {200, true}, {200, false}, {-100, true}
	assert(not card_run({weak}), "stale card flag kept")
	assert(card_run({weak, r4}), "rarity 4 card augment")
	assert(card_run({main}), "main ability card augment")
	assert(not card_run({curse}))
	local entry = {signature_aug = true}
	local lenv = {entry = entry, item = "item_heart", augment_worth = aw, aug_pos = 0, aug_neg = 0, has_great_aug = false}
	local function lto_run(list)
		entry.augments = list
		fragment("\t\tentry.signature_aug = nil\n", "\t\tentry.worth = function(state)\n", lenv)
		return entry.signature_aug
	end
	assert(not lto_run({weak}), "stale offer flag kept")
	assert(lto_run({main}), "main ability limited offer augment")
end)

case("signature augment card is not discounted as an alternative", function()
	local B = {wanted = no, is_cap_item = yes}
	fragment("function B.plan_gain(", "function B.strict_allows(", {B = B, ITEM_DATA = {item_heart = {}}, TOOL_GOLD = {}})
	local c = {six = {by = {}, path = {}, open = {}, visits = 1, reserve = 0}, plan = {}}
	assert(B.plan_gain({item = "item_heart"}, 1000, nil, c, {money = 0}) < 1000)
	assert(B.plan_gain({item = "item_heart", signature_aug = true}, 1000, nil, c, {money = 0}) == 1000, "signature card discounted")
end)

case("conflicting pins are released before new ones", function()
	local calls = {}
	local shop = {counts = {}, money = 1000, strategy = {six = {sustain_pair = true}}}
	local buyer = {pin_tries = {}, crafted_items = {}}
	local B = {bot_pins = {}, NEVER_BUY = {}, excluded = no, is_final_shop = no, count_owned = zero, effective_owned_parts = zero,
		owned_boot_branch = none, is_wrong_boot_sibling = no, allow_partial_aura = yes, core_part_of = none,
		owned_pair_upgrade = none, cap_allows = yes, target_relic_part = none, prism_step = no, priority_part = none,
		pin_affixes_ok = yes, is_raw_component = no, REPEAT_CRAFT = {}, already_owned = no, flexible_covered = no, plan_allows = yes,
		wind_step = no, trident_part = none, plan_rank = zero, wanted = no}
	function B.keep_pin(o) return o.pinned == true and not B.bot_pins[o.item] end
	B.card_part_counts = fragment("function B.card_part_counts(", "function B.send_lock_item(", {B = {}}, "return B.card_part_counts")
	function B.send_lock_item(slot, item, want)
		calls[#calls + 1] = item .. (want and "+" or "-")
		B.bot_pins[item] = want or nil
		return true
	end
	local env = {B = B, shop = shop, buyer = buyer, ui = {auto_pin = opt(true), manual_pin = opt(true)}, ITEM_DATA = {}, ACH = {is_target_relic = no},
		Log = {Write = yes}, os = {clock = zero}}
	fragment("function B.pin_group(", "function B.review_shop_pins(", env)
	fragment("function B.manage_pins(", "function B.direct_parts(", env)
	local function run()
		buyer.pin_next = nil
		local n = #calls
		B.manage_pins(shop.money)
		return calls[n + 1]
	end
	local sat = card("item_satanic", {slot = 1, cost = 5000, mult = 1.2, pinned = true})
	sat.parts[1].owned = false
	local vlad = card("item_vladmir", {slot = 2, cost = 5000, mult = 1.2, pinned = true})
	B.bot_pins.item_satanic = true
	shop.offers = {sat, vlad}
	assert(run() == "item_satanic-", "bot Satanic kept beside manual Vladmir")
	assert(run() == nil and vlad.pinned)
	local rist = card("item_ristuls_devotion", {slot = 0, cost = 5000, mult = 1.3, pinned = true})
	sat.pinned, B.bot_pins = true, {item_satanic = true, item_ristuls_devotion = true}
	buyer.pin_tries = {["slot:1:item_satanic:1"] = 1}
	shop.offers = {rist, sat}
	assert(run() == "item_satanic-", "two bot pins of one group kept")
	sat.pinned, rist.pinned, rist.is_core = true, false, true
	B.bot_pins, buyer.pin_tries = {item_satanic = true}, {}
	assert(run() == "item_satanic-", "new pin placed before the conflicting one was released")
	assert(run() == "item_ristuls_devotion+" and rist.pinned and not sat.pinned)
	assert(run() == nil)
end)

case("hero plans match the expected builds", function()
	local plan = fragment("local HERO_PLAN = {", "\nreturn HERO_PLAN", {}, "\nreturn HERO_PLAN")
	local want = {
		bex = {"item_dc_boots_of_bearing", "item_ultimate_scepter", "item_octarine_core", "item_kaya_and_sange", "item_shivas_guard", "item_bloodstone", "item_dc_spell_prism", "item_dc_timeless_relic", "item_aghanims_shard"},
		crystal_maiden = {"item_dc_boots_of_bearing", "item_ultimate_scepter", "item_octarine_core", "item_kaya_and_sange", "item_shivas_guard", "item_bloodstone", "item_dc_timeless_relic", "item_wand_of_the_brine", "item_dc_telescope", "item_dc_spell_prism", "item_aghanims_shard"},
		dark_seer = {"item_dc_boots_of_bearing", "item_ultimate_scepter", "item_shivas_guard", "item_octarine_core", "item_ristuls_devotion", "item_kaya_and_sange", "item_bloodstone", "item_dc_spell_prism", "item_dc_timeless_relic", "item_dc_giants_ring"},
		dazzle = {"item_dc_boots_of_bearing", "item_ultimate_scepter", "item_octarine_core", "item_shivas_guard", "item_bloodstone", "item_dc_spell_prism", "item_dc_timeless_relic", "item_aghanims_shard"},
		hoodwink = {"item_treads_of_ermacor", "item_greater_crit", "item_mjollnir", "item_hydras_breath", "item_satanic", "item_butterfly", "item_watchers_gaze", "item_dc_ballista", "item_yasha_and_kaya", "item_desolator"},
		invoker = {"item_dc_boots_of_bearing", "item_ultimate_scepter", "item_octarine_core", "item_bloodstone", "item_shivas_guard", "item_kaya_and_sange", "item_aghanims_shard", "item_dc_spell_prism", "item_dc_timeless_relic"},
		keeper_of_the_light = {"item_dc_boots_of_bearing", "item_octarine_core", "item_ultimate_scepter", "item_kaya_and_sange", "item_shivas_guard", "item_bloodstone", "item_dc_spell_prism", "item_dc_timeless_relic", "item_aghanims_shard"},
		largo = {"item_guardian_greaves", "item_ultimate_scepter", "item_kaya_and_sange", "item_ristuls_devotion", "item_shivas_guard", "item_bloodstone", "item_octarine_core", "item_dc_timeless_relic", "item_dc_giants_ring"},
		muerta = {"item_treads_of_ermacor", "item_greater_crit", "item_mjollnir", "item_hydras_breath", "item_satanic", "item_devastator", "item_dc_ballista", "item_slippers_of_the_abyss", "item_yasha_and_kaya", "item_swift_blink"},
		oracle = {"item_dc_boots_of_bearing", "item_ultimate_scepter", "item_octarine_core", "item_kaya_and_sange", "item_shivas_guard", "item_bloodstone", "item_dc_spell_prism", "item_dc_timeless_relic", "item_aghanims_shard"},
		shredder = {"item_guardian_greaves", "item_kaya_and_sange", "item_ultimate_scepter", "item_shivas_guard", "item_bloodstone", "item_octarine_core", "item_eternal_shroud", "item_ristuls_devotion", "item_dc_timeless_relic", "item_dc_spell_prism", "item_dc_giants_ring", "item_dc_havoc_hammer"},
		techies = {"item_dc_boots_of_bearing", "item_ultimate_scepter", "item_octarine_core", "item_bloodstone", "item_shivas_guard", "item_dc_spell_prism", "item_dc_trident", "item_kaya_and_sange", "item_wand_of_the_brine", "item_dc_timeless_relic"},
		venomancer = {"item_dc_boots_of_bearing", "item_ultimate_scepter", "item_octarine_core", "item_bloodstone", "item_shivas_guard", "item_hydras_breath", "item_devastator", "item_dc_trident", "item_dc_spell_prism", "item_dc_timeless_relic", "item_wand_of_the_brine", "item_aghanims_shard"},
	}
	for hero, items in pairs(want) do
		assert(table.concat(plan[hero].items, " ") == table.concat(items, " "), hero)
	end
	assert(table.concat(plan.shredder.abilities, " ") == "whirling_death reactive_armor chakram timber_chain", "shredder abilities")
end)

print(string.format("%d passed, %d failed", passed, #failed))
assert(#failed == 0, table.concat(failed, "\n"))
