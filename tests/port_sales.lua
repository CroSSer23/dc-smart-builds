local f = assert(io.open(assert(arg[1]), "rb"))
local src = f:read("a"):gsub("\r\n", "\n")
f:close()
local function fragment(first, last, env, tail)
	local i = assert(src:find(first, 1, true), first)
	local j = assert(src:find(last, i + #first, true), last)
	return assert(load(src:sub(i, j - 1) .. (tail or ""), "sales", "t", setmetatable(env, {__index = _G})))()
end

local function yes() return true end
local function no() return false end
local function zero() return 0 end
local hero, victim = {}, {idx = 17}
local slots, orders, accepted = {}, 0, true
local buyer, build = {visit = 1, skip = {}}, {}
local shop = {state = {}, counts = {}, offers = {{item = "item_heart", slot = 1, parts = {}, cost = 5300, mult = 1.2}}}
local B = {
	max_items_cap = zero, owned_cap_count = zero, free_total_slots = zero,
	NEVER_BUY = {}, EARLY_JUNK = {}, excluded = no, count_owned = zero,
	item_cost = function(id, price) return id == "item_heart" and 5300 or price end, part_panel_valid = no,
	read_grid = function() return {cells = {}} end,
	owned_boot_branch = function() end, is_cap_item = yes, is_wrong_boot_sibling = no,
	has_finished_parent_of = function() end, is_raw_component = yes,
	plan_allows = yes, spend_allowed = yes, route_blocked = no, target_relic = no, purchase_block = no, plan_keep = no, is_late_shop = no,
	next_unowned_part = function(o) return o.parts[1] end, game_mode = function() end,
	AUG = {read_affix_manager = function() return {}, {}, {[17] = 0}, {} end}
}
fragment("function B.all_parts_buyable(", "function B.slots_can_fit(", {
	B = B, ITEM_IDS = {item_reaver = 53, item_ring_of_tarrasque = 279, item_recipe_heart = 113}
})
fragment("function B.card_part_counts(", "function B.send_lock_item(", {B = B})
fragment("function B.sale_present(", "function B.underbuilt(", {
	B = B, buyer = buyer, shop = shop, build = build, ui = {}, ITEM_DATA = {}, hero_key = function() return "ursa" end,
	Heroes = {GetLocal = function() return hero end}, Players = {GetLocal = yes},
	Entity = {IsEntity = function(e) return e and not e.invalid end, IsAlive = yes,
		GetIndex = function(e) assert(not e.invalid) return e.idx end},
	NPC = {GetItemByIndex = function(_, i) return slots[i] end},
	Ability = {GetName = function() return "old" end}, Item = {GetCost = function() return 900 end},
	Enum = {}, Vector = zero, Log = {Write = yes},
	Player = {PrepareUnitOrders = function() orders = orders + 1 return accepted end}
})

slots[0] = victim
local offer = shop.offers[1]
assert(not B.try_swap_weak_slot(8000, false, 0) and orders == 0)
offer.parts = {
	{item = "item_reaver", index = 0, price = 2800},
	{item = "item_ring_of_tarrasque", index = 1, price = 1700},
	{item = "item_recipe_heart", index = 2, price = 800, recipe = true}
}
assert(B.all_parts_buyable(offer))
assert(not B.try_swap_weak_slot(8000, false, 0) and orders == 0)
offer.parts[1].owned = true
offer.cost = 2500
local owned, real, missing, non_recipe = B.card_part_counts(offer)
assert(owned == 1 and real == 1 and missing == 2 and non_recipe == 1)
assert(B.try_swap_weak_slot(8000, false, 0))
buyer.skip["item_heart:1"] = true
build.OnUnitInventoryUpdated(hero)
slots[0] = nil
assert(B.settle_swap(0.11) and not buyer.swaps)
assert(B.settle_swap(0.15) and not buyer.swaps)
slots[16] = {idx = 17}
assert(B.settle_swap(0.22) and not buyer.sale.absent)
slots[16] = {invalid = true}
assert(B.settle_swap(0.33) and not buyer.sale.absent)
slots[16] = nil
assert(B.settle_swap(0.44) and not buyer.swaps)
assert(not B.settle_swap(0.55) and buyer.swaps == 1 and not buyer.skip["item_heart:1"])
assert(not B.settle_swap(0.7) and buyer.swaps == 1)

slots[0] = victim
assert(B.try_swap_weak_slot(8000, false, 4))
assert(not B.settle_swap(5.7) and buyer.sale_blocked and buyer.swaps == 1)
assert(not B.try_swap_weak_slot(8000, false, 7) and orders == 2)
buyer.visit, buyer.sale_blocked, accepted = 2, nil, false
victim.idx = 0
assert(not B.try_swap_weak_slot(8000, false, 8) and orders == 2)
victim.idx = 17
assert(not B.try_swap_weak_slot(8000, false, 9) and orders == 3)
assert(buyer.sale_blocked and not buyer.sale)
assert(not B.try_swap_weak_slot(8000, false, 11) and orders == 3)
buyer.visit, buyer.sale_blocked, buyer.swaps, accepted = 3, nil, 0, true
assert(B.try_swap_weak_slot(8000, false, 12))
slots[0] = nil
assert(B.settle_swap(12.11) and B.settle_swap(12.22) and buyer.swaps == 0)
assert(not B.settle_swap(12.36) and buyer.swaps == 1)
slots[0] = victim
assert(B.try_swap_weak_slot(8000, false, 16))
assert(not B.settle_swap(15) and buyer.sale_blocked and not buyer.sale)

local function panel(id, parent, hidden)
	return {GetID = function() return id end, GetParent = function() return parent end, hidden = hidden}
end
local hud = panel("DotaHud")
local root = panel("CustomUIRoot", hud)
local stale = panel("ShopFrame", panel("CustomUIRoot", hud, true))
local parent = panel("Container", root)
local live = panel("ShopFrame", parent)
local grid = panel("BasicItemsContainer", root, true)
local calls, now = 0, 0
local env = {
	os = {clock = function() return now end},
	B = {_pvalid = function(p) return p ~= nil and not p.invalid end,
		_pvis = function(p) return not p.hidden end,
		_pfind = function(_, id)
			if id == "CustomUIRoot" then return root end
			if id == "BasicItemsContainer" then return grid end
			return stale
		end},
	Panorama = {GetPanelByName = function() return hud end},
	XHelpers = {XPanorama = {GetPanelsByPath = function(_, path, recursive)
		calls = calls + 1
		assert(path == "DotaHud/CustomUIRoot/ShopFrame" and recursive == false)
		return {{invalid = true}, panel("ShopFrame", hud), panel("Other", root),
			panel("ShopFrame", panel("CustomUIRoot", hud, true)), stale, live}
	end}}
}
local find = fragment("local cached = {}\nlocal function find(id, prefer_custom)", "local function each_child(", env, "return find")
assert(find("ShopFrame", true) == live and calls == 1)
local previous = live
parent.hidden = true
live = panel("ShopFrame", root)
now = 0.249
assert(find("ShopFrame", true) == previous and calls == 1)
now = 0.25
assert(find("ShopFrame", true) == live and calls == 2)
now = 0.50
assert(find("ShopFrame", true) == live and calls == 2)
env.XHelpers.XPanorama.GetPanelsByPath = error
assert(find("BasicItemsContainer", true) == grid)
local closed = grid
grid = nil
now = 0.75
assert(find("BasicItemsContainer", true) == closed)
closed.invalid = true
assert(find("BasicItemsContainer", true) == nil)
