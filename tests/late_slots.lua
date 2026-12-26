local f = assert(io.open(assert(arg[1]), "rb"))
local src = f:read("a"):gsub("\r\n", "\n")
f:close()
local function cut(a, b)
	local i = assert(src:find(a, 1, true), a)
	local j = assert(src:find(b, i + #a, true), b)
	return src:sub(i, j - 1)
end
local function set(list)
	local t = {}
	for w in list:gmatch("%S+") do t["item_" .. w] = true end
	return t
end
local COST = {item_black_king_bar = 4050, item_assault = 5125, item_shivas_guard = 4500, item_heart = 5300, item_ultimate_scepter = 4200,
	item_octarine_core = 4800, item_radiance = 4700, item_sange = 2100, item_berserkers_sabatons = 4900, item_wraith_band = 505, item_greater_crit = 5100, item_abyssal_blade = 6250, item_hydras_breath = 5900}
local DATA = {}
for id, c in pairs(COST) do DATA[id] = {c = c} end
DATA.item_berserkers_sabatons.boots = true

local function world()
	local B, buyer, ui = {}, {}, {}
	local final = false
	B.STRAT = {physical = set("greater_crit abyssal_blade hydras_breath"), spell = set("octarine_core"), defense = set("black_king_bar shivas_guard heart sange"),
		melee_only = set("abyssal_blade"), ranged_only = set("hydras_breath")}
	B.NEVER_BUY, B.EARLY_JUNK = {}, {item_wraith_band = true}
	B.item_cost = function(id, d) return COST[id] or d end
	B.is_semi_component = function(id) return id == "item_sange" end
	B.same_count = function(t, id) return t and t[id] or 0 end
	B.same_item = function(a, b) return a == b end
	local no = function() return false end
	for _, k in ipairs({"strat_unsupported", "route_blocked", "sustain_conflict", "keep_pin", "wanted", "is_part_of", "target_relic"}) do B[k] = no end
	B.meta_grade = function(c, o) return c.six.meta[o.item] or 0 end
	B.is_final_shop = function() return final end
	B.current_round = function() return 13 end
	local on = function(v) return {Get = function() return v end} end
	ui.auto_reroll, ui.roll_round, ui.roll_gold, ui.roll_payment, ui.roll_reserve = on(true), on(1), on(0), on(2), on(1000)
	local env = setmetatable({B = B, buyer = buyer, ui = ui, strip_dc = function(k) return k end, hero_key = function() return "gyrocopter" end, ITEM_DATA = DATA, TOOL_GOLD = {}, shop = {counts = {}}}, {__index = _G})
	local code = cut("function B.plan_allows(", "function B.needs_copy(") .. cut("function B.roll_enabled(", "function B.already_owned(") .. cut("function B.plan_keep(", "function B.route_replaceable(")
	assert(load(code, "late", "t", env))()
	return B, buyer, function(v) final = v end
end
local B, buyer, final = world()
assert(B.spare_rank, "late slot rule is missing")

local rule = {core = {"item_ultimate_scepter"}, attack = {"item_assault"}, spell = {"item_octarine_core"}, defense = "item_shivas_guard"}
local spare = B.spare_items(rule, {"shivas_guard", "assault", "octarine_core", "wind_waker"}, true, "phase")
assert(spare.item_assault > spare.item_black_king_bar and spare.item_black_king_bar > spare.item_greater_crit, "hero items rank first")
assert(not spare.item_radiance and not spare.item_sange, "only suitable finished items")
assert(spare.item_berserkers_sabatons, "boots upgrade")

local function ctx(round, next_cost)
	return {round = round, income = 1800, six = {flexible = true, meta = {}, by = {}, path = {}, required = {item_wraith_band = 2}, counts = {},
		spare = spare, visits = 13 - round, next = next_cost and {cost = next_cost} or nil}}
end
local function card(id, more)
	local o = {item = id, cost = COST[id], parts_sum = COST[id]}
	for k, v in pairs(more or {}) do o[k] = v end
	return o
end
local function rank(round, money, free, o, next_cost) return B.spare_rank(ctx(round, next_cost), o, {free = free, money = money, counts = {}}) end
local bkb = card("item_black_king_bar")
assert(rank(13, 18734, 2, bkb), "last shop, 18 734 gold, two free slots")
assert(rank(11, 13809, 2, bkb, 5000), "13 809 gold, two free slots")
assert(rank(13, 4050, 1, bkb), "last shop spends everything")
assert(not rank(9, 18000, 2, bkb), "too early")
assert(not rank(11, 6000, 2, bkb, 5600), "gold for the next build item is kept")
assert(not rank(11, 8000, 1, bkb), "one slot is kept for the build")
assert(not rank(13, 18000, 0, bkb), "no slot")
assert(rank(13, 9000, 0, card("item_berserkers_sabatons")), "boots need no slot")
assert(not rank(13, 4000, 2, bkb), "not enough gold")
assert(not rank(13, 18000, 2, card("item_black_king_bar", {aug_fit = "curse"})), "cursed")
assert(not rank(13, 18000, 2, card("item_radiance")), "unsuitable")
local far = ctx(13)
far.ranged = true
local full = {free = 2, money = 18000, counts = {}}
assert(not B.spare_rank(far, card("item_abyssal_blade"), full) and B.spare_rank(far, card("item_hydras_breath"), full), "ranged hero")
assert(B.spare_rank(ctx(13), card("item_abyssal_blade"), full) and not B.spare_rank(ctx(13), card("item_hydras_breath"), full), "melee hero")
B.NEVER_BUY.item_black_king_bar = true
assert(not rank(13, 18000, 2, bkb), "banned")
B.NEVER_BUY.item_black_king_bar = nil

local c = ctx(13)
assert(not B.plan_allows(c, bkb, {}), "off-route stays closed by default")
bkb.spare = 1.12
assert(B.plan_allows(c, bkb, {}))
bkb.spare = nil
buyer.active = {item = "item_black_king_bar"}
assert(B.plan_allows(c, bkb, {}) and B.spare_rank(c, card("item_black_king_bar", {cost = 2450, parts_sum = 2450}), {free = 0, money = 3000, counts = {}}),
	"a started item is finished")
c.six.spare = nil
assert(not B.plan_allows(c, bkb, {}) and not B.spare_rank(c, bkb, {free = 2, money = 18000, counts = {}}), "strict build")

buyer.active, buyer.visit_money, buyer.reroll_spent, buyer.rerolls = nil, 18734, 1966, 2
final(true)
assert(B.roll_enabled(1178, 16268), "last shop keeps searching while rich")
assert(B.roll_enabled(1178, 5000) and not B.roll_enabled(1178, 3100), "the old limit holds once gold runs low")
buyer.rerolls = 10
assert(not B.roll_enabled(100, 16268), "ten rolls at most")
buyer.rerolls = 2
final(false)
assert(not B.roll_enabled(1178, 16268), "earlier shops keep their budget")

assert(B.plan_keep(ctx(9), "item_wraith_band", {item_wraith_band = 1}) and not B.plan_keep(ctx(12), "item_wraith_band", {item_wraith_band = 1}),
	"cheap parts give way late")
