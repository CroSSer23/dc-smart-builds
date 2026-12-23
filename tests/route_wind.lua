local f = assert(io.open(assert(arg[1]), "rb"))
local src = f:read("a"):gsub("\r\n", "\n")
f:close()
local function cut(a, b)
	local i = assert(src:find(a, 1, true), a)
	local j = assert(src:find(b, i + #a, true), b)
	return src:sub(i, j - 1)
end
local code = cut("function B.mobility_ok(", "function B.safe_slippers(") .. cut("function B.dyn_bans(", "setmetatable(B.NEVER_BUY")
local function bans(on, build, owned)
	local none = function() return nil end
	local B = {MOBILITY_ITEMS = {}, IMMOBILE_HEROES = {}, path_step = none, smart_step = none, item_stat = none, stats_view = none}
	for _, id in ipairs({"item_blink", "item_cyclone", "item_wind_waker"}) do B.MOBILITY_ITEMS[id] = id end
	B.plan_index = function(id) return build[id] end
	B.count_owned = function(id) return owned and owned[id] or 0 end
	B.current_round = function() return 5 end
	B.match_difficulty = function() return 5 end
	local env = setmetatable({B = B, ui = {mobility = {Get = function() return on end}}, Heroes = {GetLocal = function() return {} end},
		strip_dc = function(k) return k end, hero_key = function() return "spirit_breaker" end, plan = function() return {items = {}} end}, {__index = _G})
	assert(load(code, "wind", "t", env))()
	return B.dyn_bans()
end
local s = bans(false, {item_wind_waker = 4})
assert(not s.item_wind_waker and not s.item_cyclone and s.item_blink, "a build with Wind Waker allows it and its Eul part")
s = bans(false, {item_cyclone = 6})
assert(not s.item_cyclone and s.item_wind_waker)
s = bans(false, {})
assert(s.item_cyclone and s.item_wind_waker and s.item_blink, "outside the build the switch still forbids them")
s = bans(false, {item_wind_waker = 4}, {item_wind_waker = 1})
assert(s.item_cyclone and not s.item_wind_waker, "no Eul after Wind Waker, the owned item keeps its value")
