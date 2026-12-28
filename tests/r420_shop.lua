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
local function no() return false end

local ITEM_DATA = {
	item_treads_of_ermacor = {c = 5400, act = true, boots = true},
	item_power_treads = {c = 1400, act = true, boots = true},
	item_black_king_bar = {c = 4050, act = true},
	item_greater_crit = {c = 5100},
	item_cheap = {c = 2000},
}

local function shop_env()
	local B = {NEVER_BUY = {}, EARLY_JUNK = {}, SEMI_COMPONENTS = {}, kunkka_sabre = no, core_part_of = function() end,
		is_raw_component = no, plan_index = function() end, item_cost = function(n) return ITEM_DATA[n] and ITEM_DATA[n].c or 1500 end,
		clamp = function(x, a, b) return math.max(a, math.min(b, x)) end, autotest = false, orb_on = no, orb_affix = function() end,
		inactive_affix = no, scroll_s_tier = no, augment_relic = function() end, build_phase = function() return "affixes" end,
		max_items_cap = function() return 6 end, owned_cap_count = function() return 6 end, is_final_shop = no}
	B.affix_name = function(a)
		local ab = a and a.ability
		return ab and ("item_dark_carnival_affix_" .. ab:gsub("^item_dark_carnival_affix_", "")) or nil
	end
	local env = {B = B, ITEM_DATA = ITEM_DATA, STATS = {}, LEVEL_GOLD = {280, 450, 700, 1000, 1400},
		line_factor = function() return 1 end, line_gold = function() return 0 end,
		item_worth = function(name) local c = ITEM_DATA[name] and ITEM_DATA[name].c or 1500 return c, c * 0.4, c * 0.5 end}
	B.is_banned_item = function(name) return B.NEVER_BUY[name] == true end
	B.block_auto_card, B.is_late_shop, B.curse_id = no, no, no
	aug_lib(env)
	fragment("B.TOGGLE_ONLY_ACT = {", "\nfunction B.is_other_hero_ability(", env)
	fragment("function B.charge_room(state", "\nend\n", env, "\nend\n")
	fragment("function B.scroll_fits(entry, state)", "\nend\n", env, "\nend\n")
	env.augment_worth = fragment("local function augment_worth(aug, host, prof, v, state)", "\nB.augment_worth_raw = augment_worth", env, "\nreturn augment_worth")
	return env, B
end
local PROF = {w = {}, effect = {}}

check("Ermacor keeps an Active Bonus but not an extra charge", function()
	local _, B = shop_env()
	local bonus = {ability = "item_active_bonus", lines = {}}
	local charge = {ability = "item_extra_charge", lines = {}}
	local plain = B.keep_score("item_treads_of_ermacor", PROF, nil, nil)
	assert(B.keep_score("item_black_king_bar", PROF, nil, bonus) > B.keep_score("item_black_king_bar", PROF, nil, nil), "control: BKB lost its active bonus fit")
	assert(B.keep_score("item_treads_of_ermacor", PROF, nil, bonus) > plain, "Ermacor rejected an Item Active Bonus")
	assert(B.keep_score("item_treads_of_ermacor", PROF, nil, charge) < plain, "negative: Ermacor accepted an extra charge")
	assert(B.keep_score("item_power_treads", PROF, nil, bonus) < B.keep_score("item_power_treads", PROF, nil, nil), "negative: Power Treads accepted an active bonus")
end)

check("Active Bonus worth counts Ermacor as host", function()
	local env = shop_env()
	local function aug(id) return {ability = id, rarity = 3, lines = {"+50%"}} end
	local w = env.augment_worth(aug("item_active_bonus"), "item_treads_of_ermacor", PROF, nil, nil)
	assert(w and w > 0, "Active Bonus on Ermacor valued at zero")
	w = env.augment_worth(aug("item_active_bonus"), nil, PROF, nil, {equipped = {{name = "item_treads_of_ermacor", cost = 5400}}})
	assert(w and w > 0, "Ermacor in the inventory ignored as Active Bonus host")
	w = env.augment_worth(aug("item_extra_charge"), "item_treads_of_ermacor", PROF, nil, nil)
	assert(w == 0, "negative: extra charge on Ermacor valued")
	w = env.augment_worth(aug("item_extra_charge"), nil, PROF, nil, {equipped = {{name = "item_treads_of_ermacor", cost = 5400}}})
	assert(w == 0, "negative: extra charge counted Ermacor")
	w = env.augment_worth(aug("item_active_bonus"), "item_power_treads", PROF, nil, nil)
	assert(w == 0, "negative: Power Treads valued as Active Bonus host")
end)

local function scroll_env()
	local env, B = shop_env()
	env.augment_worth = function() return 1000, false, false end
	B.keep_score = function(name) return name == "item_treads_of_ermacor" and 9000 or 5000 end
	local make = fragment("local function scroll_option(entry, prof, v, init_state)", "\nlocal function lto_option(", env, "\nreturn scroll_option")
	return function(id) return make({price = 900, aug = {ability = id, rarity = 2, lines = {}}}, PROF, nil, nil) end, B
end

check("Active Bonus scroll fits Ermacor and leaves the active host for a charge", function()
	local scroll, B = scroll_env()
	local st = {equipped = {{name = "item_treads_of_ermacor", cost = 5400}}, empty_sockets = 3, ermacor_sockets = 1, charge_sockets = 0, money = 9000}
	assert(B.charge_room(st, "item_dark_carnival_affix_item_active_bonus") == 1, "Ermacor gave no Active Bonus room")
	assert(B.charge_room(st, "item_dark_carnival_affix_item_extra_charge") <= 0, "negative: Ermacor gave extra charge room")
	assert(scroll("item_active_bonus").worth(st) > 0, "Active Bonus scroll blocked with only Ermacor")
	assert(scroll("item_extra_charge").worth(st) == -9999, "negative: extra charge scroll allowed with only Ermacor")
	st = {equipped = {{name = "item_treads_of_ermacor", cost = 5400}, {name = "item_black_king_bar", cost = 4050}}, empty_sockets = 3, ermacor_sockets = 1, charge_sockets = 1, money = 9000}
	local bonus = scroll("item_active_bonus")
	bonus.apply(st)
	assert(bonus.host == "item_treads_of_ermacor", "Active Bonus planned away from Ermacor: " .. tostring(bonus.host))
	assert((st.ermacor_used or 0) == 1 and (st.charge_used or 0) == 0, "Active Bonus used the BKB room instead of Ermacor")
	assert(scroll("item_extra_charge").worth(st) > 0, "extra charge blocked after the Active Bonus took Ermacor")
	assert(scroll("item_active_bonus").worth(st) > 0, "control: BKB room still open for a second bonus")
	scroll("item_active_bonus").apply(st)
	assert(st.charge_used == 1 and scroll("item_extra_charge").worth(st) == -9999, "control: second bonus must take the BKB room")
end)

check("Ermacor room counts its free sockets, not the item", function()
	local _, B = shop_env()
	local AB = "item_dark_carnival_affix_item_active_bonus"
	local st = {equipped = {{name = "item_treads_of_ermacor", cost = 5400}}, empty_sockets = 2, ermacor_sockets = 0}
	assert(B.charge_room(st, AB) == 0, "full Ermacor still offered an Active Bonus")
	st.ermacor_sockets = nil
	assert(B.charge_room(st, AB) == 0, "unknown Ermacor sockets fell back to the item (fails closed)")
	st.ermacor_sockets = 2
	assert(B.charge_room(st, AB) == 2, "two free Ermacor sockets must give two Active Bonus rooms")
	st.ermacor_used = 1
	assert(B.charge_room(st, AB) == 1, "used Ermacor room counted again")
	st.ermacor_used = 2
	assert(B.charge_room(st, AB) == 0, "used Ermacor room counted again")
	local env = {B = {socket_host = function(n) return n ~= "item_branches" end, orb_on = no, game_mode = function() end, curse_id = no,
		kunkka_sabre = no, active_affix = function(n, id) return n == "item_treads_of_ermacor" and id:find("active_bonus", 1, true) ~= nil end},
		state = {empty_sockets = 0}, ITEM_DATA = ITEM_DATA, Entity = {GetIndex = function(it) return it == "erm" and 1 or 2 end},
		hero = "hero", NPC = {GetItemByIndex = function(_, slot) return ({[0] = "erm", [1] = "bkb"})[slot] end},
		Ability = {GetName = function(it) return it == "erm" and "item_treads_of_ermacor" or "item_black_king_bar" end}}
	aug_lib(env)
	local fn = fragment("\t\tlocal by, _, counts, ids = B.AUG.read_affix_manager(B.game_mode())\n", "\tend\n\tlocal seen = {}\n", env, "\nend", "return function(gview)\n")
	fn({cells = {{slot = 0, sockets = {{index = 0, empty = false}, {index = 1, empty = true}}}, {slot = 1, sockets = {{index = 0, empty = true}, {index = 1, empty = true}}}}})
	assert(env.state.empty_sockets == 3 and env.state.ermacor_sockets == 1, "Ermacor sockets " .. tostring(env.state.ermacor_sockets))
	env.state = {empty_sockets = 0}
	fn(nil)
	assert(env.state.ermacor_sockets == 0, "unknown grid must report zero Ermacor sockets")
end)

local function socket_env()
	local env, B = shop_env()
	env.SOUVENIR_TIER = {gatling_core = "A", moon_glaive = "B"}
	env.ITEM_IDS = {}
	fragment("function B.augment_relic(id)", "\nfunction B.held_relics(", env)
	B.kunkka_sabre, B.curse_id = no, no
	fragment("function B.kind_score(", "\nlocal function socket_advice(", env)
	ITEM_DATA.item_big = {c = 5000}
	return B
end
local function sock(i, ability, rarity)
	return {index = i, empty = ability == nil, ability = ability, rarity = rarity or (ability and 2 or nil)}
end

check("souvenir augments group on one expensive item", function()
	local B = socket_env()
	local aug = {ability = "relic_gatling_core_damage"}
	local function score(sockets, host, eq) return B.socket_score(1000, aug, sockets, sockets[2], host, eq) - B.socket_score(1000, aug, sockets, sockets[2]) end
	assert(score({sock(0, "relic_gatling_core_attack_speed"), sock(1), sock(2)}, "item_big", true) == 1800, "matching souvenir host not preferred")
	assert(score({sock(0), sock(1), sock(2)}, "item_big", true) == 800, "empty 3-socket host not reserved for the souvenir")
	assert(score({sock(0, "support_all"), sock(1), sock(2)}, "item_big", true) == 800, "amplifier must not count as foreign")
	assert(score({sock(0, "relic_moon_glaive_damage"), sock(1), sock(2)}, "item_big", true) == 0, "negative: mixed souvenir host grouped")
	assert(score({sock(0, "relic_gatling_core_attack_speed", -1), sock(1), sock(2)}, "item_big", true) == 0, "negative: cursed socket grouped")
	assert(score({sock(0, "ursa_fury_swipes"), sock(1), sock(2)}, "item_big", true) == 0, "negative: skill augment host grouped")
	assert(score({sock(0, "relic_gatling_core_attack_speed"), sock(1), sock(2)}, "item_cheap", true) == 0, "negative: cheap host grouped")
	assert(score({sock(0, "relic_gatling_core_attack_speed"), sock(1), sock(2)}, "item_big", false) == 0, "negative: backpack host grouped")
	assert(score({sock(0, "relic_gatling_core_attack_speed"), sock(1)}, "item_big", true) == 0, "negative: 2-socket host grouped")
	local plain = {ability = "ursa_fury_swipes"}
	local s = {sock(0), sock(1), sock(2)}
	assert(B.socket_score(1000, plain, s, s[2], "item_big", true) == B.socket_score(1000, plain, s, s[2]), "negative: skill augment got the souvenir bonus")
end)

local function scroll_env2(items, before)
	local env = {hero_key = function() return "ursa" end, B = {affix_name = function() end}, NPC = {GetItemByIndex = function(_, i) return items[i] end},
		Ability = {GetName = function(it) return it.name end}, Entity = {GetIndex = function(it) return it.id end}}
	env.upper = fragment("local function upper(text)", "\nlocal ITEM_IDS = __require(\"assets.dc_item_ids\")", env, "\nreturn upper")
	fragment("function B.same_augment(a, b)", "\nfunction B.live_affix(", env)
	return function(lines) return env.B.local_scroll("hero", {ability = "ursa_fury_swipes", lines = lines}, before or {}) end
end
local DPS = {name = "item_dark_carnival_affix_ursa_fury_swipes_dc_damage_per_stack", id = 1}
local MAX = {name = "item_dark_carnival_affix_ursa_fury_swipes_dc_max_swipe_stack", id = 2}

check("paid skill scroll is told apart from another variant by its stat", function()
	local pick = scroll_env2({[0] = DPS, [1] = MAX})
	assert(pick({"+12 <font color='#fff'>Max Stack</font>"}) == MAX, "Max Stack scroll not identified")
	assert(pick({"+5 урон за эффект"}) == DPS, "Russian damage per stack scroll not identified")
	assert(pick({"+12 Max Stack", "+5 Damage per Stack"}) == nil, "negative: compound text picked a variant")
	assert(pick({}) == nil, "negative: scroll without text picked a variant")
	assert(pick({"+10% Attack Speed"}) == nil, "negative: unknown stat picked a variant")
	pick = scroll_env2({[0] = DPS, [1] = {name = "item_dark_carnival_affix_ursa_fury_swipes_dc_mystery_bonus", id = 3}})
	assert(pick({"+5 Damage per Stack"}) == nil, "negative: unrecognised variant must stay pending")
	pick = scroll_env2({[0] = DPS, [1] = {name = "item_dark_carnival_affix_sniper_shrapnel_damage", id = 4}})
	assert(pick({"+5 Damage per Stack"}) == nil, "negative: other skill must stay pending")
	pick = scroll_env2({[0] = DPS, [1] = MAX}, {[2] = true})
	assert(pick({"+12 Max Stack"}) == DPS, "control: a single new affix is the receipt")
end)

check("shop settings are exposed for the quick start panel", function()
	local shared = {}
	local menu = setmetatable({}, {__index = function() return function() end end})
	local env = {PAGES = {shop = {}, group = function() return menu end}, __require = function(name) return name == "assets.dc_shared" and shared or {} end}
	local ui = fragment("local BP = __require(\"assets.dc_bp\")", "\ndo\n\tui.enable = menu:Find(\"Enable\")", env, "\nreturn ui")
	assert(type(ui) == "table" and env.PAGES.shop_ui == ui, "shop ui table not exposed on PAGES.shop_ui")
end)

if #failed > 0 then error(table.concat(failed, "\n"), 0) end
