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
check("bought scroll is not picked again", function()
	local buyer = {skip = {}, scroll_buys = {s1 = {n = 1, price = 300}}}
	local scrolls = {{index = 0, price = 400, aug = {worth = 900}}, {index = 1, price = 300, aug = {worth = 1200}}}
	local B = {grid_empty_sockets = function() return 5 end, scroll_fits = function() return true end, final_loose = function() return false end}
	cut("function B.final_step(", "\nend\n", {B = B, buyer = buyer, shop = {state = {}, specials = {scrolls = scrolls}},
		Heroes = {GetLocal = function() return 1 end}, Entity = {IsAlive = function() return true end}, __require = function() return {} end}, "\nend\n")
	local key = function(p) return "s" .. p.index end
	local _, p = B.final_step(0, 1000, key)
	assert(p == scrolls[1], "sold card chosen")
	buyer.scroll_buys = nil
	_, p = B.final_step(0, 1000, key)
	assert(p == scrolls[2], "after a roll the best card wins")
end)
check("menu choices", function()
	local B, ui, seen = {STRAT = {}}, {}, nil
	local w = {ForceLocalization = function() end, ToolTip = function() end, Visible = function() end}
	local DATA = {item_courier = {c = 50}, item_dc_trident = {c = 7000, tex = "dark_carnival_game_mode/dc_trident"}, item_dc_vambrace = {c = 1000}, item_blink = {c = 2250}}
	cut(src:find("B.NOT_SOLD = {}", 1, true) and "B.NOT_SOLD = {}" or "function B.user_rules()", "function B.rule_sets()",
		{B = B, ITEM_DATA = DATA, strip_dc = function(s) return s end, hero_key = function() return "axe" end, item_title = function(s) return s end,
		title_case = function(s) return s end, language_code = "en", __tipwrap = function(s) return s end,
		PAGES = {group = function() return {Find = function() end, MultiSelect = function(_, _, c) seen = c return w end} end}})
	B.user_rules()
	local by = {}
	for _, c in ipairs(seen) do by[c[1]] = c[2] end
	assert(not by.item_courier, "courier listed")
	assert(by.item_dc_trident == "panorama/images/items/dark_carnival_game_mode/dc_trident_png.vtex_c", by.item_dc_trident)
	assert(by.item_dc_vambrace == "panorama/images/items/vambrace_png.vtex_c" and by.item_blink == "panorama/images/items/blink_png.vtex_c", by.item_dc_vambrace)
end)
check("a revive before a closed gate stays in front of it", function()
	local function dist(x, y, u, v) return math.sqrt((x - u) ^ 2 + (y - v) ^ 2) end
	local RING = {}
	for k = 0, 15 do RING[#RING + 1] = k * math.pi / 8 end
	local function pick(open)
		local env = setmetatable({RING = RING, shared = {blocked_at = function() return false end},
			closed_cost = function() return 0 end, backstage_open = function() return open end,
			exit_spot = function() return {x = -7575, y = -5120} end,
			GridNav = {IsTraversable = function() return true end},
			Vector = function(x, y, z) return {x = x, y = y, z = z} end,
			fight = {dist = dist, enemies = function() return {} end}}, {__index = _G})
		local fn = cut("local function revive_spot(", "function ext.revive_pending(", env, "\nreturn revive_spot")
		return fn({}, {x = -8340, y = -5104, z = 0}, {160, 340, 560, 820, 1150}, {x = -8180, y = -5104}, 95)
	end
	local p = pick(false)
	assert(math.max(math.abs(p.x + 7575), math.abs(p.y + 5120)) >= 640, "revived inside the closed gate")
	assert(p.x <= -8192, "past the gate line")
	p = pick(true)
	assert(dist(p.x, p.y, -7575, -5120) < 690, "open gate must stay allowed")
end)
check("the souvenir dealer gives an augment when the first souvenir is in focus", function()
	assert(src:find('ab_menu:Switch("Focus First Souvenir", false', 1, true), "must be off by default")
	local line = assert(src:match("\n\t(if upgrade and %(%(ui and ui%.souvenir_focus.-then)\n"))
	local function takes(on, held)
		return assert(load("local ui, B, upgrade = ...\n" .. line .. " return true end return false"))({souvenir_focus = {Get = function() return on end}},
			{held_relics = function() return held and {x = 1} or {} end, prefer_augment = function() return false end}, true)
	end
	assert(takes(true, true) and not takes(true, false) and not takes(false, true))
end)
assert(#failed == 0, "\n" .. table.concat(failed, "\n"))
print("OK " .. count)
