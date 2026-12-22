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
local function optional(first, last, env, tail)
	if src:find(first, 1, true) then return fragment(first, last, env, tail) end
end
local function aug_lib(env)
	local gm = env.B.game_mode
	if src:find("B.AUG = B.AUG or {}", 1, true) then fragment("B.AUG = B.AUG or {}", "\nend\n", env, "\nend\n") end
	env.B.game_mode = gm or env.B.game_mode
end
local failed = {}
local function check(name, fn)
	local ok, err = pcall(fn)
	if not ok then failed[#failed + 1] = name .. ": " .. tostring(err) end
end
local function yes() return true end
local function no() return false end
local function toggle(v) return {Get = function() return v end} end

local ITEM_DATA = {
	item_treads_of_ermacor = {c = 5400, act = true, boots = true},
	item_black_king_bar = {c = 4050, act = true},
	item_greater_crit = {c = 5100},
	item_echo_sabre = {c = 2700},
}
local PROF = {w = {}, effect = {}}
local EC, AB = "item_extra_charge", "item_active_bonus"

local function shop_env(kunkka)
	local B = {NEVER_BUY = {}, EARLY_JUNK = {}, SEMI_COMPONENTS = {}, kunkka_sabre = function() return kunkka == true end,
		core_part_of = function() end, is_raw_component = no, plan_index = function() end,
		item_cost = function(n, fb) return ITEM_DATA[n] and ITEM_DATA[n].c or fb or 1500 end,
		clamp = function(x, a, b) return math.max(a, math.min(b, x)) end, orb_on = no, orb_affix = function() end,
		inactive_affix = no, scroll_s_tier = no, augment_relic = function() end, build_phase = function() return "affixes" end,
		max_items_cap = function() return 6 end, owned_cap_count = function() return 6 end, is_final_shop = no,
		socket_host = function(n) return n ~= "item_branches" end}
	B.affix_name = function(a)
		local ab = a and a.ability
		return ab and ("item_dark_carnival_affix_" .. ab:gsub("^item_dark_carnival_affix_", "")) or nil
	end
	local env = {B = B, ITEM_DATA = ITEM_DATA}
	B.is_banned_item = function(name) return B.NEVER_BUY[name] == true end
	B.block_auto_card, B.is_late_shop, B.curse_id, B.game_mode = no, no, no, function() end
	aug_lib(env)
	fragment("B.TOGGLE_ONLY_ACT = {", "\nfunction B.keep_score(", env)
	fragment("function B.charge_room(state", "\nend\n", env, "\nend\n")
	optional("function B.scroll_fits(entry, state)", "\nend\n", env, "\nend\n")
	env.augment_worth = function() return 1000, false, false end
	B.keep_score = function(name) return name == "item_black_king_bar" and 9000 or 5000 end
	local make = fragment("local function scroll_option(entry, prof, v, init_state)", "\nlocal function lto_option(", env, "\nreturn scroll_option")
	local function scroll(id, extra)
		local e = {price = 900, kind = "scroll", index = 2, aug = {ability = id, rarity = 2, lines = {}}}
		for k, val in pairs(extra or {}) do e[k] = val end
		return make(e, PROF, nil, nil)
	end
	return env, B, scroll
end

local function eq(name, cost, slot) return {name = name, cost = cost or ITEM_DATA[name].c, slot = slot} end

local function inv_env(items, cells, kunkka)
	local env, B = shop_env(kunkka)
	local hero = {}
	B.count_equipped = function() end
	B.inv_signature = function() return "sig" end
	B.read_grid = function() return cells and {cells = cells} or nil end
	B.build_mult = function() return 1 end
	B.is_semi_component = no
	B.SURVIVAL = {}
	env.Heroes = {GetLocal = function() return hero end}
	env.NPC = {GetItemByIndex = function(_, slot) return items[slot] end}
	env.Ability = {GetName = function(it) return it end}
	env.Entity = {GetIndex = function(it) return it end}
	env.Item = {GetCost = function(it) return ITEM_DATA[it] and ITEM_DATA[it].c or 1500 end}
	env.item_worth = function(name) return ITEM_DATA[name] and ITEM_DATA[name].c or 1500 end
	env.inventory_state = fragment("local function inventory_state(prof, v)", "\nlocal function slot_tax(", env, "\nreturn inventory_state")
	return env, B
end

local FULL = {{index = 0, empty = false, ability = "item_dark_carnival_affix_mana"}}
local OPEN = {{index = 0, empty = true}}

check("item 4: full active BKB and one ordinary free socket give no Extra Charge room", function()
	local env, B = inv_env({[0] = "item_black_king_bar", [1] = "item_greater_crit"},
		{{slot = 0, sockets = FULL}, {slot = 1, sockets = OPEN}})
	local _, _, scroll = shop_env()
	local st = env.inventory_state(PROF, nil)
	st.money = 9000
	assert(st.empty_sockets == 1, "control: ordinary free socket not counted " .. tostring(st.empty_sockets))
	assert(st.charge_sockets == 0, "BKB without a free socket reported charge sockets " .. tostring(st.charge_sockets))
	assert(B.charge_room(st, "item_dark_carnival_affix_" .. EC) == 0, "charge room counted the BKB item instead of its sockets")
	assert(scroll(EC).worth(st) == -9999, "Extra Charge scroll allowed without a compatible free socket")
	assert(scroll(AB).worth(st) == -9999, "Active Bonus scroll allowed without a compatible free socket")
	assert(scroll("item_dark_carnival_affix_mana").worth(st) > 0, "control: ordinary scroll must still fit the free socket")
end)

check("item 4 control: a free socket in the active BKB allows Extra Charge once", function()
	local env, B = inv_env({[0] = "item_black_king_bar", [1] = "item_greater_crit"},
		{{slot = 0, sockets = {{index = 0, empty = false, ability = "x"}, {index = 1, empty = true}}}, {slot = 1, sockets = OPEN}})
	local _, _, scroll = shop_env()
	local st = env.inventory_state(PROF, nil)
	st.money = 9000
	assert(st.charge_sockets == 1 and st.empty_sockets == 2, "charge sockets " .. tostring(st.charge_sockets))
	local c = scroll(EC)
	assert(c.worth(st) > 0, "Extra Charge blocked with a free BKB socket")
	c.apply(st)
	assert(c.host == "item_black_king_bar", "Extra Charge planned away from BKB: " .. tostring(c.host))
	assert(scroll(EC).worth(st) == -9999, "second Extra Charge allowed after the only BKB socket was planned")
	assert(scroll("item_dark_carnival_affix_mana").worth(st) > 0, "control: ordinary socket still free")
end)

check("item 4: ordinary scroll taking the last free socket closes the charge room", function()
	local _, B, scroll = shop_env()
	local st = {equipped = {eq("item_black_king_bar")}, empty_sockets = 1, charge_sockets = 1, money = 9000}
	assert(B.charge_room(st, "item_dark_carnival_affix_" .. EC) == 1, "control: one BKB socket")
	scroll("item_dark_carnival_affix_mana").apply(st)
	assert(B.charge_room(st, "item_dark_carnival_affix_" .. EC) == 0, "charge room outlived the last empty socket")
end)

check("item 4: unknown grid and counts fail closed", function()
	local env, B = inv_env({[0] = "item_black_king_bar"}, nil)
	local st = env.inventory_state(PROF, nil)
	assert(st.charge_sockets == 0, "unknown grid kept charge sockets unknown: " .. tostring(st.charge_sockets))
	assert(B.charge_room(st, "item_dark_carnival_affix_" .. EC) == 0, "active item counted without a socket snapshot")
end)

check("item 4: Kunkka sabre socket is only for Extra Charge", function()
	local env, B = inv_env({[0] = "item_echo_sabre", [1] = "item_greater_crit"},
		{{slot = 0, sockets = OPEN}, {slot = 1, sockets = OPEN}}, true)
	local _, _, scroll = shop_env(true)
	local st = env.inventory_state(PROF, nil)
	st.money = 9000
	assert(st.sabre_socket == 1 and st.charge_sockets == 0, "sabre socket " .. tostring(st.sabre_socket))
	assert(B.charge_room(st, "item_dark_carnival_affix_" .. EC) == 1, "Extra Charge got no sabre room")
	assert(B.charge_room(st, "item_dark_carnival_affix_" .. AB) == 0, "negative: Active Bonus got the sabre room")
	local c = scroll(EC)
	assert(c.worth(st) == 1000, "Extra Charge with an open sabre socket valued wrong (w): " .. tostring(c.worth(st)))
	c.apply(st)
	assert(st.sabre_socket == 0 and (st.charge_used or 0) == 0, "Extra Charge did not take the sabre socket")
	assert(c.host == "item_echo_sabre", "Extra Charge planned away from the sabre")
	env, B = inv_env({[0] = "item_echo_sabre", [1] = "item_greater_crit"},
		{{slot = 0, sockets = {{index = 0, empty = true}, {index = 1, empty = false}}}, {slot = 1, sockets = OPEN}}, true)
	st = env.inventory_state(PROF, nil)
	assert(st.sabre_socket == 0, "negative: sabre with an unresolved affix offered a charge socket")
	env, B = inv_env({[0] = "item_echo_sabre"}, {{slot = 0, sockets = OPEN}}, false)
	st = env.inventory_state(PROF, nil)
	assert(st.sabre_socket == 0, "negative: sabre counted without the Kunkka option")
end)

check("item 4: open sabre socket reserves the last free socket from other scrolls", function()
	local _, _, scroll = shop_env(true)
	local st = {equipped = {eq("item_echo_sabre"), eq("item_greater_crit")}, empty_sockets = 1, charge_sockets = 0, sabre_socket = 1, money = 9000}
	assert(scroll("item_dark_carnival_affix_mana").worth(st) == -9999, "ordinary scroll took the sabre's last socket")
	st.empty_sockets = 2
	assert(scroll("item_dark_carnival_affix_mana").worth(st) > 0, "control: second free socket allowed")
end)

local function dispatch_env(state)
	local sent = {}
	local env = {B = {run_shop_script = no, is_final_shop = no}, buyer = {}, shop = {prof = PROF, view = nil},
		net = {send = function(name, args) sent[#sent + 1] = {name = name, args = args} return true end},
		affix_set = function() return {} end, Log = {Write = function() end},
		inventory_state = function() return state end, TOOL_GOLD = {}, ITEM_IDS = {}}
	local _, B2 = shop_env()
	env.B.charge_room, env.B.scroll_fits, env.B.affix_name = B2.charge_room, B2.scroll_fits, B2.affix_name
	env.B.TOGGLE_ONLY_ACT, env.B.kunkka_sabre = B2.TOGGLE_ONLY_ACT, B2.kunkka_sabre
	env.ITEM_DATA = ITEM_DATA
	fragment("function B.wr_dispatch(pick, way, forced_part)", "\nend\n", env, "\nend\n")
	return env.B.wr_dispatch, sent, env
end

check("item 4: compatibility is rechecked right before paying for the scroll", function()
	local _, _, scroll = shop_env()
	local full = {equipped = {eq("item_black_king_bar", nil, 0), eq("item_greater_crit", nil, 1)}, empty_sockets = 1, charge_sockets = 0}
	local pick = scroll(EC)
	local dispatch, sent = dispatch_env(full)
	local ok = dispatch(pick, 1)
	assert(not ok and #sent == 0, "Extra Charge paid although the grid now has no compatible socket")
	local open = {equipped = {eq("item_black_king_bar", nil, 0)}, empty_sockets = 1, charge_sockets = 1}
	dispatch, sent = dispatch_env(open)
	ok = dispatch(pick, 1)
	assert(ok and #sent == 1 and sent[1].name == "dark_carnival_purchase_enchantment_scroll", "control: compatible socket must buy")
	dispatch, sent = dispatch_env(full)
	ok = dispatch(scroll("item_dark_carnival_affix_mana"), 1)
	assert(ok and #sent == 1, "control: ordinary scroll needs no active socket")
end)

local function sales_env(st, scrolls)
	local _, B2 = shop_env()
	local env = {B = {roll_enabled = yes, underbuilt = yes, scroll_fits = B2.scroll_fits, charge_room = B2.charge_room,
		affix_name = B2.affix_name, TOGGLE_ONLY_ACT = B2.TOGGLE_ONLY_ACT, kunkka_sabre = B2.kunkka_sabre,
		NEVER_BUY = {}, count_owned = function() return 1 end, path_step = no, plan_index = no, is_cap_item = yes, wanted = no,
		bp_plan = function() return {items = {}} end, excluded = no, is_banned_item = no, already_owned = yes, target_relic = no,
		plan_allows = yes, route_blocked = no, plan_rank = function() return 0 end},
		ITEM_DATA = ITEM_DATA, TOOL_GOLD = {}, buyer = {},
		ui = {roll_priority = toggle(2)},
		shop = {strategy = {}, state = st, offers = {{item = "item_greater_crit", pinned = false}},
			specials = {reroll_ready = true, reroll = 300, reroll_panel = {IsValid = yes}, scrolls = scrolls}}}
	fragment("function B.free_search_ok(sp, st, can_socket, search_build)", "\nend\n", env, "\nend\n")
	fragment("function B.search_before_purchase(p, money)", "\nend\n", env, "\nend\n")
	return env.B, env.shop
end

check("item 5: Extra Charge classification keeps the card from a search reroll", function()
	local _, _, scroll = shop_env()
	local ec = scroll(EC)
	assert(ec.extra_charge == true and ec.needs_active == true, "Extra Charge scroll not classified as extra_charge")
	local plain = scroll("item_dark_carnival_affix_mana")
	assert(not plain.extra_charge, "negative: ordinary scroll flagged as extra charge")
	assert(not scroll(AB).extra_charge, "negative: Active Bonus flagged as extra charge")
	local B = sales_env({equipped = {}}, {})
	assert(B.search_before_purchase(plain, 4000) == true, "control: ordinary unpinned scroll should be searched past")
	assert(B.search_before_purchase(ec, 4000) == false, "reroll chosen over an Extra Charge scroll")
end)

check("item 5: free search keeps a fitting sabre Extra Charge and ignores scrolls that do not fit", function()
	local _, _, scroll = shop_env(true)
	local st = {equipped = {eq("item_echo_sabre"), eq("item_greater_crit")}, empty_sockets = 2, charge_sockets = 0, sabre_socket = 1}
	local B, shop = sales_env(st, {scroll(EC)})
	assert(B.free_search_ok(shop.specials, st, true, true) == false, "free reroll would discard the sabre Extra Charge")
	st.sabre_socket = 0
	assert(B.free_search_ok(shop.specials, st, true, true) == true, "control: Extra Charge without a socket should not block the search")
	local top = scroll(AB, {})
	top.top_scroll = true
	B, shop = sales_env(st, {top})
	assert(B.free_search_ok(shop.specials, st, true, true) == true, "top Active Bonus without a compatible socket blocked the search")
	local ok_top = scroll("item_dark_carnival_affix_mana")
	ok_top.top_scroll = true
	B, shop = sales_env(st, {ok_top})
	assert(B.free_search_ok(shop.specials, st, true, true) == false, "control: fitting top scroll must block the search")
end)

check("item 4: augment pin ignores an Extra Charge that cannot be socketed", function()
	local _, B2, scroll = shop_env()
	local env = {B = B2}
	local pin = fragment("\t\tlocal want_aug_pin, all_weak_or_curse = false, true\n", "\t\tlocal apk = ", env,
		"\nreturn want_aug_pin end", "return function(sp, st, money, emp)\n")
	local sc = scroll(EC)
	sc.top_scroll = true
	local full = {equipped = {eq("item_black_king_bar")}, empty_sockets = 1, charge_sockets = 0}
	assert(pin({scrolls = {sc}}, full, 100, 1) == false, "pinned an Extra Charge with no compatible socket")
	full.charge_sockets = 1
	assert(pin({scrolls = {sc}}, full, 100, 1) == true, "control: fitting Extra Charge should be pinned")
end)

check("item 4+5 end to end: classify, keep, then buy the card", function()
	local env = inv_env({[0] = "item_black_king_bar", [1] = "item_greater_crit"},
		{{slot = 0, sockets = {{index = 0, empty = true}}}, {slot = 1, sockets = OPEN}})
	local st = env.inventory_state(PROF, nil)
	st.money = 4000
	local _, _, mk = shop_env()
	local card = mk(EC)
	assert(card.extra_charge and card.worth(st) > 0, "classified card not worth buying with a free BKB socket")
	local SB = sales_env(st, {card})
	assert(SB.search_before_purchase(card, 4000) == false, "kept card replaced by a reroll")
	local dispatch, sent = dispatch_env(st)
	assert(dispatch(card, 1) and #sent == 1 and sent[1].args[1][2] == 2, "kept Extra Charge card not purchased")
	env = inv_env({[0] = "item_black_king_bar", [1] = "item_greater_crit"}, {{slot = 0, sockets = FULL}, {slot = 1, sockets = OPEN}})
	local now = env.inventory_state(PROF, nil)
	dispatch, sent = dispatch_env(now)
	assert(not dispatch(card, 1) and #sent == 0, "card bought after its BKB socket was filled")
end)

if #failed > 0 then error(table.concat(failed, "\n"), 0) end
