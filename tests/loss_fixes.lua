local f = assert(io.open(assert(arg[1]), "rb"))
local src = f:read("a"):gsub("\r\n", "\n")
f:close()
local function cut(a, b, env, tail)
	local i = assert(src:find(a, 1, true), a)
	local j = assert(src:find(b, i + #a, true), b)
	return assert(load(src:sub(i, j - 1) .. (tail or ""), "s", "t", setmetatable(env, {__index = _G})))()
end
local yes, no = function() return true end, function() return false end

local spot = {is_bad_target = function(n) return n == "unreachable" end}
local box = {name = "npc_dota_cogliacci_summon_box", x = 300, y = 0}
box.npc = box
local run, PILOT, race, eta, ttk = {jl = no}, {}, false, 15, 253
cut("function PILOT.coffin_ok(", "function PILOT.yielding(", {PILOT = PILOT, run = run, spot = spot, ui = {save_coffins = {Get = yes}},
	Entities = {Contains = yes}, Entity = {IsAlive = yes, IsDormant = no, GetHealth = function() return 25000 end}, Enum = {ModifierState = {}},
	NPC = {HasModifier = yes, HasState = no, GetMinDamage = function() return 100 end, GetBonusDamage = function() return 0 end},
	fight = {dist = function(ax, ay, bx, by) return math.sqrt((ax - bx) ^ 2 + (ay - by) ^ 2) end}})
PILOT.boss_race = function() return race, ttk, {x = 0, y = 0} end
PILOT.rescue_time = function() return eta, 1 end
local seen = {}
local function coffin(e, k, focus)
	eta, ttk, run.focus = e, k, focus and box or nil
	return PILOT.coffin_ok({}, 0, 0, box, seen, 0)
end
assert(coffin(15, 253), "a long boss fight leaves time for a rescue")
assert(not coffin(15, 20), "the boss dies first")
assert(coffin(7, 8), "a quick rescue as before")
assert(not coffin(35, 253) and coffin(35, 253, true), "a started rescue is finished")
assert(not coffin(45, 999, true), "too long")
seen = {{npc = "vessel", prio_destroy = true, x = 900, y = 0}}
assert(not coffin(15, 253) and coffin(7, 8), "a priority target comes before a long rescue")
seen[1].npc = "unreachable"
assert(coffin(15, 253), "an unreachable one does not block it")
seen = {}
local _, far = coffin(25, 253)
local _, near = coffin(25, 253, true)
assert(near <= far / 2, "the started coffin is kept")
race = true
assert(not coffin(15, 253), "the boss is almost dead")

local ORDER = {DOTA_UNIT_ORDER_MOVE_TO_POSITION = 1, DOTA_UNIT_ORDER_CAST_TARGET = 6, DOTA_UNIT_ORDER_CAST_NO_TARGET = 8, DOTA_UNIT_ORDER_CAST_TOGGLE = 9}
local hero, fired, mouse = {}, 0, false
local ext = {enabled = yes, dodge_ids = {}, block_orders = {}, yield_orders = {[1] = true, [6] = true, [8] = true, [9] = true}, move_orders = {[1] = true},
	own_tags = {}, last_manual_prep = -10, safe_no_dodge = no, cb_hits = 0, yield_s = function() return 0.35 end, trigger = function() fired = fired + 1 end}
cut("function ext.on_order(src, data)", "local function ext_clear_line(", {ext = ext, run = {on = true}, shared = {}, in_mode = yes, ORDER = ORDER, TAG = "own",
	ui = {enable = {Get = yes}, yield_manual = {Get = yes}, manual_dodge = {Get = no}}, Heroes = {GetLocal = function() return hero end}, Players = {GetLocal = no},
	Entity = {IsAlive = yes, IsEntity = no, GetHealth = function() return 1 end, GetMaxHealth = function() return 1 end}, now = function() return 50 end,
	Input = {IsKeyDown = function() return mouse end}, Enum = {ButtonCode = {}}, fight = {manual_chakram = no}})
local function yields(src_name, ord, id)
	local before = fired
	ext.on_order(src_name, {order = ord, npc = hero, identifier = id or "", position = {x = 1, y = 1}})
	return fired > before
end
assert(not yields("added", 8) and not yields("added", 9), "an unnamed instant cast does not stop the bot")
assert(yields("added", 1) and yields("added", 6), "an unnamed move or aimed cast still does")
assert(yields("prep", 8), "an instant cast from another script is still respected before it is sent")
mouse = true
assert(yields("added", 8), "the player's own cast still counts")

local late, owned, B = true, 6, {}
local shop = {counts = {}, state = {}, money = 1000, offers = {}}
local wanted, required = {}, {}
local none = function() return false end
for _, k in ipairs({"keep_pin", "sustain_conflict", "spare_started", "route_blocked"}) do B[k] = none end
B.same_item = function(a, b) return a == b end
B.is_part_of = function(a, b) return a == "item_echo_sabre" and b == "item_pinned" end
B.meta_grade = function() return 0 end
B.wanted = function(id) return wanted[id] == true end
B.same_count = function(t, id) return t and t[id] or 0 end
B.is_late_shop = function() return late end
B.owned_cap_count = function() return owned end
B.max_items_cap = function() return 6 end
cut("function B.plan_allows(", "B.BOOT_UPGRADE", {B = B, TOOL_GOLD = {}, ITEM_DATA = {item_dc_force_boots = {boots = true}}, shop = shop})
local function allowed(id, parts, counts, kind, cost, mult)
	return B.plan_allows({six = {flexible = true, by = {}, path = {}, required = required}}, {item = id, kind = kind or "craft", consumed = parts, cost = cost, mult = mult}, counts or {})
end
local parts = {"item_dragon_lance", "item_echo_sabre"}
assert(allowed("item_harpoon", parts), "two loose parts become one item")
assert(not allowed("item_harpoon", parts, nil, "offer") and not allowed("item_harpoon", {parts[1]}), "only real two-part crafts")
assert(not allowed("item_harpoon", parts, {item_harpoon = 1}) and not allowed("item_dc_force_boots", parts), "no second copy or boots")
assert(allowed("item_harpoon", parts, nil, nil, 900) and not allowed("item_harpoon", parts, nil, nil, 1100), "nothing is saved for an off-plan craft")
assert(not allowed("item_harpoon", parts, nil, nil, 0, 0), "a banned item stays banned")
shop.offers = {{item = "item_pinned", pinned = true}}
assert(not allowed("item_harpoon", parts), "a part of a pinned card is kept")
shop.offers = {}
required = {item_echo_sabre = 1}
assert(not allowed("item_harpoon", parts), "a part of the plan is kept")
required, wanted = {}, {item_dragon_lance = true}
assert(not allowed("item_harpoon", parts), "a part chosen by the player is kept")
wanted, owned = {}, 5
assert(not allowed("item_harpoon", parts), "a free slot keeps the plan strict")
owned, late = 6, false
assert(not allowed("item_harpoon", parts), "early shops keep the plan strict")

local rescue = assert(src:match("\n(\tif mult < min_mult and %(used_n or 0%) >= 2 and .-\n\tend\n)"))
local env = {B = {is_late_shop = function() return late end, same_count = B.same_count, EARLY_JUNK = {}, NEVER_BUY = {}}, state = {counts = {}}, item = "item_yasha", min_mult = 0.68, used_n = 2}
local function lifted(cost, counts, start)
	env.mult, env.consumed_max_c, env.state.counts = start or 0.25, cost, counts or {}
	assert(load(rescue, "r", "t", env))()
	return env.mult == 0.68
end
assert(lifted(2000) and not lifted(900), "cheap parts wait for the late shops")
late = true
assert(lifted(900) and not lifted(900, {item_yasha = 1}) and not lifted(900, nil, 0), "late shops merge cheap parts once")
print("loss fixes OK")
