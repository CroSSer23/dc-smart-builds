local f = assert(io.open(assert(arg[1]), "rb"))
local src = f:read("a"):gsub("\r\n", "\n")
f:close()
local function cut(a, b, env, tail)
	local i = assert(src:find(a, 1, true), a)
	local j = assert(src:find(b, i + #a, true), b)
	return assert(load(src:sub(i, j - 1) .. (tail or ""), "s", "t", setmetatable(env, {__index = _G})))()
end
local failed, count = {}, 0
local function check(n, fn)
	count = count + 1
	local ok, e = pcall(fn)
	if not ok then failed[#failed + 1] = n .. ": " .. tostring(e) end
end
local function yes() return true end
local function no() return false end
local DATA = {item_greater_crit = {c = 5100}, item_mjollnir = {c = 5500, act = true}, item_satanic = {c = 5050, act = true}, item_boots = {c = 500}}

check("crit items keep sockets for passive amplifiers", function()
	local B = {curse_id = no, kunkka_sabre = no, socket_host = yes, augment_relic = function() end, affix_name = function(a) return a and a.ability end,
		stats_view = function() end}
	local env = {B = B, ITEM_DATA = DATA, hero_profile = function() end, augment_worth = function() return 450 end}
	cut("B.AUG = B.AUG or {}", "\nend\n", env, "\nend\n")
	cut("function B.kind_score(", "\nlocal function socket_advice(", env)
	local s = {{index = 0, empty = true}, {index = 1, empty = true}, {index = 2, empty = true}}
	local function score(id, host, keep) return B.socket_score(keep, {ability = id, rarity = 3, lines = {}}, s, s[2], host, true) end
	local stat, all = "item_dark_carnival_affix_item_stat_bonus", "item_dark_carnival_affix_support_all"
	assert(score("muerta_gunslinger", "item_greater_crit", 7000) < score("muerta_gunslinger", "item_boots", 200), "ability augment went into the crit item")
	assert(score("muerta_gunslinger", "item_greater_crit", 7000), "a lone free crit socket must stay usable")
	s[1].empty, s[1].ability = false, all
	assert(score("muerta_gunslinger", "item_greater_crit", 7000) < score("muerta_gunslinger", "item_boots", 200), "amplified crit item took an ability augment")
	s[1].empty, s[1].ability = true, nil
	assert(score(stat, "item_greater_crit", 5000) > score(stat, "item_mjollnir", 12500), "passive amplifier missed the crit item")
	assert(score(all, "item_greater_crit", 5000) > score(all, "item_mjollnir", 12500), "augment amplifier missed the crit item")
	local d = B.AUG.npc_decision
	assert(d("doozy", nil, "muerta", 5, false, {best_active_score = 98, best_active_item = "item_satanic", crit_open = true, best_amp_item_sockets = 0, best_amp_item_worth = 0}) == "doozy_universal_amplifier")
	assert(d("doozy", nil, "muerta", 5, false, {best_active_score = 98, best_active_item = "item_satanic", best_amp_item_sockets = 0, best_amp_item_worth = 0}) == "doozy_item_extra_charge")
end)

check("purple passive amplifier is bought for a crit item", function()
	local B = {inactive_affix = no, affix_name = function(a) return a.ability end, clamp = function(x, a, b) return math.max(a, math.min(b, x)) end}
	local worth = cut("local function augment_worth(", "\nlocal function", {B = B, ITEM_DATA = DATA, LEVEL_GOLD = {300, 500, 800, 1200}, line_factor = function() return 1 end,
		item_worth = function() return 100, 100, 100 end, STATS = {match_augment = function() end}}, "\nreturn augment_worth")
	local function price(rarity, counts, empty)
		local w, _, top = worth({ability = "item_dark_carnival_affix_item_stat_bonus", rarity = rarity, lines = {"75%"}, scroll_price = 1400}, nil, nil, nil,
			{equipped = {{name = "item_x", cost = 1}}, counts = counts, empty_sockets = empty})
		return w, top
	end
	local w, top = price(4, {item_greater_crit = 1}, 1)
	assert(w >= 2100 and top, "not prioritised")
	for _, c in ipairs({{3, {item_greater_crit = 1}, 1}, {4, {}, 1}, {4, {item_greater_crit = 1}, 0}}) do
		local w2, top2 = price(c[1], c[2], c[3])
		assert(w2 < 2100 and not top2, "prioritised without a reason")
	end
end)

local COST = {item_null_talisman = 505, item_mask_of_madness = 1900, item_ogre_axe = 1000}
local function swap(o)
	local sold
	local card = {item = o.card or "item_ultimate_scepter", slot = 1, cost = o.cost or 4200, mult = 1.1, pinned = o.pinned ~= false,
		parts = {{item = "item_blade_of_alacrity", index = 0, price = o.cost or 4200}}}
	local offers = {card}
	if o.extra then offers[2] = o.extra end
	local shop, cells, counts = {state = {}, counts = {}, offers = offers}, {}, {}
	for slot, it in pairs(o.items) do
		it.id = slot + 10
		shop.counts[it.nm] = 1
		local sockets = {}
		for i = 1, it.filled or 0 do sockets[i] = {index = i - 1, empty = false, rarity = it.rarity or 3} end
		cells[#cells + 1] = {slot = slot, sockets = sockets}
		counts[it.id] = it.filled or 0
	end
	local B = {max_items_cap = function() return 6 end, owned_cap_count = function() return 6 end, free_total_slots = function() return 0 end,
		NEVER_BUY = {}, EARLY_JUNK = {item_null_talisman = true}, count_owned = function() return 0 end,
		item_cost = function(id, p) return id == card.item and o.full or COST[id] or p end,
		read_grid = function() return {cells = cells} end, owned_boot_branch = function() end, is_cap_item = yes,
		is_wrong_boot_sibling = no, is_raw_component = function(n) return n == "item_ogre_axe" end, plan_allows = yes, spend_allowed = yes, route_blocked = no, target_relic = no,
		purchase_block = no, plan_keep = no, is_late_shop = yes, next_unowned_part = function(c) return c.parts[1] end, game_mode = function() end,
		current_round = function() return 13 end, all_parts_buyable = yes, card_part_counts = function() return 0, 0, 1, 1 end,
		AUG = {read_affix_manager = function() return {}, {}, counts, {} end}}
	cut("function B.try_swap_weak_slot(", "\nfunction build.OnUnitInventoryUpdated(", {B = B, buyer = {visit = 1, skip = {}}, shop = shop, build = {}, ui = {}, ITEM_DATA = {},
		hero_key = function() return "muerta" end, Heroes = {GetLocal = function() return "hero" end}, Players = {GetLocal = yes},
		Entity = {IsEntity = yes, IsAlive = yes, GetIndex = function(it) return it.id end},
		NPC = {GetItemByIndex = function(_, i) return o.items[i] end}, Ability = {GetName = function(it) return it.nm end},
		Item = {GetCost = function(it) return COST[it.nm] end}, Enum = {}, Vector = function() end, Log = {Write = function() end},
		ACH = o.relics and {relic_mode = yes} or nil,
		Player = {PrepareUnitOrders = function(_, _, _, _, it) sold = it.nm return true end}})
	B.try_swap_weak_slot(o.gold or 5588, o.final ~= false, 1)
	return sold
end
local function null(filled, rarity) return {nm = "item_null_talisman", filled = filled, rarity = rarity} end
local function axe() return {nm = "item_ogre_axe"} end

check("the last shop trades a starter item for a real one", function()
	local N = "item_null_talisman"
	assert(swap({items = {[0] = null(1, 3)}}) == N, "rare augment kept Null Talisman")
	assert(swap({items = {[0] = null(2, 2)}}) == N, "two augments kept Null Talisman")
	assert(swap({items = {[0] = null(1)}, card = "item_dragon_x", cost = 2850, gold = 2900}) == N, "leftover gold not spent on a mid item")
	assert(not swap({items = {[0] = null(1, 6)}}), "top augment thrown away")
	assert(not swap({items = {[0] = null(1, 3)}, final = false, gold = 7000}), "sold before the last shop")
	assert(not swap({items = {[0] = null(1, 3)}, pinned = false}), "sold for a card that is not held")
end)

check("the trade never touches the backpack or other items", function()
	assert(not swap({items = {[7] = null(0)}, card = "item_dragon_x", cost = 2600, gold = 2700}), "backpack item sold without freeing a slot")
	assert(not swap({items = {[0] = {nm = "item_mask_of_madness"}}, card = "item_dragon_x", cost = 2850, gold = 9000}), "real item sold for a mid item")
	assert(swap({items = {[0] = null(1), [1] = axe()}, cost = 2900, full = 4200, gold = 3000}) == "item_null_talisman", "wrong item sold")
	assert(not swap({items = {[0] = null(3), [1] = axe()}, cost = 2900, full = 4200, gold = 3000}), "raw part sold below 4000 gold")
	assert(not swap({items = {[1] = axe()}, cost = 2900, full = 4200, gold = 3000, relics = true}), "relic mode sold a raw part below 4000 gold")
	assert(swap({items = {[0] = null(1, 6), [1] = axe()}, gold = 5000}) == "item_ogre_axe", "a top augment blocked the usual swap")
	assert(swap({items = {[0] = null(3), [1] = axe()}, gold = 6000, extra = {item = "item_core_x", slot = 2, cost = 2600, mult = 1.1, is_core = true, pinned = true,
		parts = {{item = "item_y", index = 0, price = 2600}}}}) == "item_ogre_axe", "a mid core card blocked the usual swap")
end)
assert(#failed == 0, "\n" .. table.concat(failed, "\n"))
print("OK " .. count)
