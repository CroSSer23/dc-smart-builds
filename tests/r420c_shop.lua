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
local failed, passed = {}, 0
local function check(name, fn)
	local ok, err = pcall(fn)
	if ok then passed = passed + 1 else failed[#failed + 1] = name .. ": " .. tostring(err) end
	print((ok and "ok   " or "FAIL ") .. name)
end
local function yes() return true end
local function no() return false end

local ITEM_DATA = {
	item_treads_of_ermacor = {c = 5400, act = true, boots = true},
	item_black_king_bar = {c = 4050, act = true},
	item_greater_crit = {c = 5100},
	item_echo_sabre = {c = 2700},
	item_moon_shard = {c = 4000},
	item_harpoon = {c = 4700},
}
local PROF = {w = {}, effect = {}}
local NPC_ID = "npc_dota_dark_carnival_funhouse_event_npc_"

local function aug_lib(env)
	local gm = env.B.game_mode
	fragment("B.AUG = B.AUG or {}", "\nend\n", env, "\nend\n")
	env.B.game_mode = gm or env.B.game_mode
end

local function npc_env(board, opts)
	opts = opts or {}
	local B = {curse_id = no, kunkka_sabre = no, socket_host = yes, match_difficulty = function() return opts.diff or 1 end,
		npc_board_summary = function() return board end}
	local env = {B = B, ITEM_DATA = ITEM_DATA,
		S = {npc_hint = {doozy = "amp", doozy_charge = "charge", tubby_ranged = "gold", tubby_melee = "grow"}},
		stats_view = function() return nil end, hero_key = function() return opts.hero or "dummy" end,
		is_caster = function() return opts.caster == true end,
		Heroes = {GetLocal = function() return "hero" end}, NPC = {IsRanged = function() return opts.ranged == true end}}
	aug_lib(env)
	return fragment("local function npc_choice(npc)", "\nlocal SOUVENIR_BY_TITLE = {", env, "\nreturn npc_choice")
end

local function board(t)
	local out = {empty_eq = 0, filled_eq = 0, has_curse = false, weak_count = 0, god_count = 0,
		best_active_score = 0, best_amp_item_worth = 0, best_amp_item_sockets = 0}
	for k, v in pairs(t or {}) do out[k] = v end
	return out
end

check("item 1: Doozy takes Extra Charge for a strong active host", function()
	local _, key = npc_env(board({best_active_score = 90, best_active_item = "item_black_king_bar"}))(NPC_ID .. "doozy")
	assert(key == "doozy_item_extra_charge", "strong active host kept the amplifier: " .. tostring(key))
	_, key = npc_env(board({best_active_score = 40}))(NPC_ID .. "doozy")
	assert(key == "doozy_universal_amplifier", "control: weak active host must take the amplifier: " .. tostring(key))
	_, key = npc_env(board({best_active_score = 90, best_active_item = "item_black_king_bar", best_amp_item_sockets = 3, best_amp_item_worth = 2500}))(NPC_ID .. "doozy")
	assert(key == "doozy_universal_amplifier", "loaded amplifier stack still took Extra Charge: " .. tostring(key))
	_, key = npc_env(board({best_active_score = 90, best_active_item = "item_echo_sabre", best_amp_item_sockets = 3, best_amp_item_worth = 2500}))(NPC_ID .. "doozy")
	assert(key == "doozy_item_extra_charge", "sabre host must still take Extra Charge: " .. tostring(key))
end)

check("item 2: Tuner walks away from a clean board and rerolls a curse", function()
	local _, key, _, dismiss = npc_env(board({god_count = 1}))(NPC_ID .. "augment_tuner")
	assert(dismiss == true and key == nil, "Tuner rerolled a clean board: " .. tostring(key))
	_, key, _, dismiss = npc_env(board({has_curse = true}))(NPC_ID .. "augment_tuner")
	assert(key == "augment_tuner_reroll" and not dismiss, "Tuner ignored a curse: " .. tostring(key))
	local want
	_, key, want = npc_env(board({best_tune_item = "item_black_king_bar"}))(NPC_ID .. "augment_tuner")
	assert(key == "augment_tuner_reroll" and want == "item_black_king_bar", "Tuner lost its target item " .. tostring(want))
end)

check("item 2: Ditto and Smith pick the board-optimal item card", function()
	local _, key, want = npc_env(board({best_dup_item = "item_black_king_bar"}))(NPC_ID .. "ditto")
	assert(key == "ditto_duplicate" and want == "item_black_king_bar", "Ditto target " .. tostring(want))
	_, key, want = npc_env(board({best_fill_item = "item_greater_crit"}))(NPC_ID .. "augment_smith")
	assert(key == "augment_smith_fill" and want == "item_greater_crit", "Smith target " .. tostring(want))
end)

check("item 2: curse routes the scroll dealer to Cleanse", function()
	local _, key = npc_env(board({has_curse = true}))(NPC_ID .. "scroll_dealer")
	assert(key == "scroll_dealer_cleanse", "cursed board did not cleanse: " .. tostring(key))
	_, key = npc_env(board())(NPC_ID .. "scroll_dealer")
	assert(key == "scroll_dealer_random_affix", "control: clean board takes a random affix: " .. tostring(key))
end)

check("item 2: Tonko, Zappy and Tubby follow the hero profile", function()
	local _, key = npc_env(board(), {caster = true})(NPC_ID .. "tonko")
	assert(key == "tonko_aoe_bonus", "caster Tonko " .. tostring(key))
	_, key = npc_env(board())(NPC_ID .. "tonko")
	assert(key == "tonko_gold", "control: plain attacker Tonko " .. tostring(key))
	_, key = npc_env(board(), {diff = 4})(NPC_ID .. "zappy")
	assert(key == "zappy_magic_resistance", "high difficulty Zappy " .. tostring(key))
	_, key = npc_env(board(), {ranged = true, hero = "axe"})(NPC_ID .. "tubby")
	assert(key == "tubby_gold", "ranged Tubby " .. tostring(key))
	_, key = npc_env(board(), {hero = "axe"})(NPC_ID .. "tubby")
	assert(key == "tubby_grow", "melee tank Tubby " .. tostring(key))
end)

check("item 2: Splashy takes only a +10 primary / -5 secondary trade", function()
	local B = {block_auto_affix = no, curse_id = no, kunkka_sabre = no, socket_host = yes}
	local env = {B = B, ITEM_DATA = ITEM_DATA, upper = string.upper}
	aug_lib(env)
	fragment("function B.splashy_trade(blob)", "\nlocal function augment_worth(", env)
	local swap, gain, loss, small = B.splashy_trade("Splash +10 Strength -5 Agility")
	assert(swap and gain == "str" and loss == "agi" and small, "trade not parsed")
	assert(not B.block_auto_card({title = "Splash", lines = {"+10 Strength -5 Agility"}}), "safe trade blocked")
	assert(B.block_auto_card({title = "Splash", lines = {"+10 Agility -5 Strength"}}), "strength loss allowed")
	assert(B.block_auto_card({ability = "item_dark_carnival_affix_eldritch_rot", rarity = -1, lines = {}}), "curse card allowed")
end)

local function shop_env(kunkka)
	local B = {NEVER_BUY = {}, EARLY_JUNK = {}, SEMI_COMPONENTS = {}, kunkka_sabre = function() return kunkka == true end,
		core_part_of = function() end, is_raw_component = no, plan_index = function() end,
		item_cost = function(n, fb) return ITEM_DATA[n] and ITEM_DATA[n].c or fb or 1500 end,
		clamp = function(x, a, b) return math.max(a, math.min(b, x)) end, orb_on = no, orb_affix = function() end,
		inactive_affix = no, scroll_s_tier = no, augment_relic = function() end, build_phase = function() return "affixes" end,
		max_items_cap = function() return 6 end, owned_cap_count = function() return 6 end, is_final_shop = no,
		socket_host = function(n) return n ~= "item_branches" end, is_late_shop = no, block_auto_card = no, curse_id = no,
		game_mode = function() end}
	B.is_banned_item = function(name) return B.NEVER_BUY[name] == true end
	B.affix_name = function(a)
		local ab = a and a.ability
		return ab and ("item_dark_carnival_affix_" .. ab:gsub("^item_dark_carnival_affix_", "")) or nil
	end
	local env = {B = B, ITEM_DATA = ITEM_DATA, STATS = {}, item_worth = function(name) local c = ITEM_DATA[name] and ITEM_DATA[name].c or 1500 return c, c * 0.4, c * 0.5 end}
	aug_lib(env)
	fragment("B.TOGGLE_ONLY_ACT = {", "\nfunction B.keep_score(", env)
	fragment("function B.charge_room(state", "\nend\n", env, "\nend\n")
	fragment("function B.scroll_fits(entry, state)", "\nend\n", env, "\nend\n")
	B.keep_score = function(name) return name == "item_black_king_bar" and 9000 or 5000 end
	return env, B
end

local function scroll_maker(env, worth, top)
	env.augment_worth = function() return worth or 1000, false, top == true end
	local make = fragment("local function scroll_option(entry, prof, v, init_state)", "\nlocal function lto_option(", env, "\nreturn scroll_option")
	return function(id, extra)
		local e = {price = 900, kind = "scroll", index = 2, aug = {ability = id, rarity = 2, lines = {}}}
		for k, val in pairs(extra or {}) do e[k] = val end
		return make(e, PROF, nil, nil)
	end
end

local function eq(name) return {name = name, cost = ITEM_DATA[name].c} end
local AMP = "item_dark_carnival_affix_support_all"

check("item 3: amplifier needs a neighbouring socket and full known sockets block scrolls", function()
	local env = shop_env()
	local scroll = scroll_maker(env)
	local st = {equipped = {eq("item_greater_crit")}, empty_sockets = 1, amplifier_sockets = 0, money = 9000}
	assert(scroll(AMP).worth(st) == -9999, "amplifier bought without a neighbouring socket")
	st.amplifier_sockets = 1
	assert(scroll(AMP).worth(st) > 0, "control: amplifier with a neighbour must fit")
	local full = {equipped = {eq("item_greater_crit")}, empty_sockets = 0, sockets_known = true, money = 9000}
	assert(scroll("item_dark_carnival_affix_mana").worth(full) == 0, "scroll valued with all known sockets full")
	local amp = scroll(AMP)
	local apply_st = {equipped = {eq("item_greater_crit")}, empty_sockets = 2, amplifier_sockets = 2, money = 9000}
	amp.apply(apply_st)
	assert(apply_st.empty_sockets == 1 and apply_st.amplifier_sockets == 1, "apply did not spend the amplifier socket")
end)

check("item 3: amplifier compatibility is rechecked right before paying", function()
	local env0 = shop_env()
	local scroll = scroll_maker(env0)
	local function dispatch_env(state)
		local sent = {}
		local env = {B = {run_shop_script = no, charge_room = env0.B.charge_room, scroll_fits = env0.B.scroll_fits,
			affix_name = env0.B.affix_name, TOGGLE_ONLY_ACT = env0.B.TOGGLE_ONLY_ACT, kunkka_sabre = no, is_final_shop = no},
			buyer = {}, shop = {prof = PROF, view = nil}, ITEM_DATA = ITEM_DATA,
			net = {send = function(name, args) sent[#sent + 1] = {name = name, args = args} return true end},
			affix_set = function() return {} end, Log = {Write = function() end},
			inventory_state = function() return state end, TOOL_GOLD = {}, ITEM_IDS = {}}
		fragment("function B.wr_dispatch(pick, way, forced_part)", "\nend\n", env, "\nend\n")
		return env.B.wr_dispatch, sent
	end
	local pick = scroll(AMP, {})
	pick.needs_neighbors = true
	local dispatch, sent = dispatch_env({equipped = {eq("item_greater_crit")}, empty_sockets = 1, amplifier_sockets = 0})
	local ok = dispatch(pick, 1)
	assert(not ok and #sent == 0, "amplifier paid without a neighbouring socket")
	dispatch, sent = dispatch_env({equipped = {eq("item_greater_crit")}, empty_sockets = 2, amplifier_sockets = 1})
	ok = dispatch(pick, 1)
	assert(ok and #sent == 1, "control: amplifier with a neighbour must buy")
end)

check("item 13: ours-only Trident dual disassembly is gone", function()
	assert(not src:find("function B.disassemble_duals_for_trident", 1, true), "dual disassembly still bundled")
	assert(not src:find("B.dual_blocks_trident(offer.item, v) or B.eats_reserved(offer.item, v)", 1, true), "card_option still blocks duals for Trident")
end)

check("item 14: augments on owned card rows are worth nothing", function()
	local offer = {item = "item_black_king_bar", augments = {{row = 1, rarity = 2}, {row = 2, rarity = 2}}}
	local env = {offer = offer, augment_worth = function() return 700, false, false end, owned_rows = {[1] = true}}
	fragment("\tlocal aug_pos, aug_neg, has_great_aug, best_fit = 0, 0, false, nil\n", "\toffer.cost, offer.aug_total, offer.aug_fit = cost, aug_pos + aug_neg, best_fit", env)
	assert(offer.augments[1].worth == 0, "owned row augment valued " .. tostring(offer.augments[1].worth))
	assert(offer.augments[2].worth == 700, "control: new row augment must keep its worth")
end)

check("item 15: keep_score covers the special cases", function()
	local fresh = shop_env(true)
	fresh.B.keep_score = nil
	fragment("B.TOGGLE_ONLY_ACT = {", "\nfunction B.is_other_hero_ability(", fresh)
	local ks = fresh.B.keep_score
	assert(math.abs(ks("item_moon_shard", PROF, nil, nil) - 4000 * 0.22) < 1, "moon shard keep " .. tostring(ks("item_moon_shard", PROF, nil, nil)))
	assert(ks("item_echo_sabre", PROF, nil, nil) >= 6500, "Kunkka sabre keep " .. tostring(ks("item_echo_sabre", PROF, nil, nil)))
	local plain = ks("item_echo_sabre", PROF, nil, {ability = "item_extra_charge", lines = {}})
	assert(plain >= 2700 + 7500, "Kunkka sabre Extra Charge bonus " .. tostring(plain))
	fresh.B.is_banned_item = function(n) return n == "item_harpoon" end
	assert(ks("item_harpoon", PROF, nil, nil) == 0, "blocked purchase still kept")
	assert(ks("item_black_king_bar", PROF, nil, nil) > 0, "control: ordinary item keep")
end)

check("item 16: inventory reads free sockets from the affix manager without the grid", function()
	local env, B = shop_env()
	local items = {[0] = "item_black_king_bar"}
	B.count_equipped = function() end
	B.inv_signature = function() return "sig" end
	B.read_grid = function() return nil end
	B.build_mult = function() return 1 end
	B.is_semi_component = no
	B.SURVIVAL = {}
	env.Heroes = {GetLocal = function() return "hero" end}
	env.NPC = {GetItemByIndex = function(_, slot) return items[slot] end}
	env.Ability = {GetName = function(it) return it end}
	env.Entity = {GetIndex = function(it) return it end}
	env.Item = {GetCost = function(it) return ITEM_DATA[it] and ITEM_DATA[it].c or 1500 end}
	env.inventory_state = fragment("local function inventory_state(prof, v)", "\nlocal function slot_tax(", env, "\nreturn inventory_state")
	B.AUG.read_affix_manager = function() return {}, {}, {item_black_king_bar = 2}, {} end
	local st = env.inventory_state(PROF, nil)
	assert(st.sockets_known == true, "affix manager sockets not trusted")
	assert(st.charge_sockets == 2 and st.empty_sockets == 2, "charge sockets " .. tostring(st.charge_sockets) .. " empty " .. tostring(st.empty_sockets))
end)

check("item 17: scroll worth uses late-shop and build multipliers", function()
	local env, B = shop_env()
	B.build_phase = function() return "upgrade" end
	B.is_late_shop = yes
	local scroll = scroll_maker(env, 1000, true)
	local st = {equipped = {eq("item_greater_crit")}, empty_sockets = 5, money = 1300}
	assert(math.abs(scroll("item_dark_carnival_affix_mana").worth(st) - 1100) < 0.5, "late top scroll " .. tostring(scroll("item_dark_carnival_affix_mana").worth(st)))
	env, B = shop_env()
	B.build_phase = function() return "build" end
	B.owned_cap_count = function() return 3 end
	scroll = scroll_maker(env, 1000, false)
	st = {equipped = {eq("item_greater_crit")}, empty_sockets = 1, money = 1300}
	assert(math.abs(scroll("item_dark_carnival_affix_mana").worth(st) - 200) < 0.5, "build phase scroll " .. tostring(scroll("item_dark_carnival_affix_mana").worth(st)))
	local curse = scroll_maker(env, 1000, false)("item_dark_carnival_affix_x", {aug = {ability = "item_dark_carnival_affix_x", rarity = -1, lines = {}}})
	assert(curse.worth(st) == -9999 and curse.is_curse, "curse scroll valued")
end)

check("item 18: souvenir fit and purchase blocks", function()
	local B = {skip_souvenir = no, held_relics = function() return {} end, kunkka_sabre = no, item_rules_on = function() return true end, RELIC_ROLE = {},
		run_vector = function() return {} end, current_round = function() return 5 end, pve_profiles = {}}
	local env = {B = B, Heroes = {GetLocal = function() return "hero" end}, Hero = {GetPrimaryAttribute = function() return 0 end},
		hero_key = function() return "axe" end, strip_dc = function(s) return s end,
		ATTRIBUTE = {[0] = "str", [1] = "agi", [2] = "int"}}
	fragment("function B.souvenir_fit(key, prof)", "\nend\n", env, "\nend\n")
	assert(B.souvenir_fit("gorgons_gem", {attacker = false}) == 0, "strength hero took Gorgon's Gem")
	assert(B.souvenir_fit("berserkers_blood", {attacker = false}) == 0, "caster took Berserker's Blood")
	assert(B.souvenir_fit("old_pebble", {attacker = true, primary = "agi"}) == 0.58, "early agility pebble fit")
	assert(B.souvenir_fit("veil_of_avernus", {pressure = true}) == 0.80, "pressured Veil fit")
	local kunkka = false
	local penv = {B = {LARGO_CRITS = {"item_greater_crit"}, item_rules_on = function() return true end, excluded = no, kunkka_sabre = function() return kunkka end,
		count_owned = function() return 0 end, skip_souvenir = no, safe_slippers = no, AURA_FAMILY = {}, scan_ally_auras = function() return {} end},
		strip_dc = function(s) return s end, hero_key = function() return kunkka and "kunkka" or "axe" end}
	fragment("function B.largo_crit(name)", "\nfunction B.is_banned_item(", penv)
	assert(penv.B.purchase_block("item_harpoon") == nil, "control: harpoon free without sabre plan")
	kunkka = true
	assert(penv.B.purchase_block("item_harpoon") == "keep_sabre", "Kunkka sabre plan allowed Harpoon")
end)

if #failed > 0 then error(table.concat(failed, "\n")) end
print(passed .. " passed, 0 failed")
