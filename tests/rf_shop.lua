local f = assert(io.open(assert(arg[1]), "rb"))
local src = f:read("a"):gsub("\r\n", "\n")
f:close()
local function fragment(first, last, env, tail, head)
	local i, stop = src:find(first, 1, true)
	assert(i, first)
	local j = assert(src:find(last, stop + 1, true), last)
	return assert(load((head or "") .. src:sub(i, j - 1) .. (tail or ""), "shop", "t", setmetatable(env, {__index = _G})))()
end
local failed = {}
local function check(name, fn)
	local ok, err = pcall(fn)
	if ok then print("ok   " .. name) else print("FAIL " .. name) failed[#failed + 1] = name .. ": " .. tostring(err) end
end
local function yes() return true end
local function no() return false end
local function zero() return 0 end
local function none() return nil end

check("the hero and team item rules switch lifts every rule it names and nothing else", function()
	local function make(hero, rules, team)
		local B = {LARGO_CRITS = {"item_greater_crit"}, NEVER_BUY = {item_static = true}, MOBILITY_ITEMS = {}, MOM_ITEMS = {"item_mask_of_madness"}, SEMI_COMPONENTS = {},
			AURA_FAMILY = {item_pipe = "pipe"}, RELIC_ROLE = {jaw = "tank"}, TEAM_AURAS = {item_pipe = {dup = 0.5}, item_desolator = {dup = 0.5}}, pve_profiles = {},
			excluded = function(n) return n == "item_banned" end, kunkka_sabre = no, count_owned = zero, held_relics = function() return {} end,
			skip_souvenir = function(n) return n == "skipped" end, all_parts = function() return {} end, stats_view = none, plan_index = none, path_step = none,
			item_rules_on = function() return rules end, run_vector = function() return {} end, current_round = function() return 5 end, team_aura_wanted = no,
			scan_ally_auras = function() return team and {pipe = true, vladmir = true, item_pipe = true, item_desolator = true} or {}, team and 2 or 1 end}
		local env = {B = B, ui = {}, Heroes = {GetLocal = function() return "hero" end}, Hero = {GetPrimaryAttribute = zero}, ATTRIBUTE = {[0] = "str"},
			hero_key = function() return hero end, strip_dc = function(s) return s end, ITEM_DATA = {}, ACH = {is_target_relic = no}, os = {clock = zero}}
		fragment("function B.souvenir_fit(key, prof)", "\nfunction B.allow_partial_aura(", env)
		fragment("function B.team_aura_adjust(", "\nfunction B.ehp_survival_boost(", env)
		return B
	end
	for _, row in ipairs({{"largo", "item_greater_crit", "largo_crit"}, {"largo", "item_recipe_greater_crit", "largo_crit"}, {"snapfire", "item_mask_of_madness", "snap_mom"},
		{"venomancer", "item_slippers_of_the_abyss", "veno_mom"}, {"sven", "item_pipe", "ally_aura", true}}) do
		local on, off = make(row[1], true, row[4]), make(row[1], false, row[4])
		assert(on.purchase_block(row[2]) == row[3] and on.NEVER_BUY[row[2]] == true, "control: " .. row[2] .. " allowed with the rules on")
		assert(off.purchase_block(row[2]) == nil and not off.NEVER_BUY[row[2]], row[2] .. " blocked with the rules off: " .. tostring((off.purchase_block(row[2]))))
	end
	local on, off = make("sven", true, true), make("sven", false, true)
	assert(on.team_aura_adjust("item_pipe", 1.2, "x", true) == 0 and on.team_aura_adjust("item_desolator", 1.2, "x", true) == 0.6, "control: ally copy kept its value")
	assert(off.team_aura_adjust("item_pipe", 1.2, "x", true) == 1.2 and off.team_aura_adjust("item_desolator", 1.2, "x", true) == 1.2, "ally copy devalued with the rules off")
	assert(on.souvenir_fit("berserkers_blood", {attacker = false}) == 0 and on.souvenir_fit("jaw", {surv = true}) == 1.18, "control: role fit lost")
	assert(off.souvenir_fit("berserkers_blood", {attacker = false}) == 1 and off.souvenir_fit("jaw", {surv = true}) == 1, "souvenirs weighed by role with the rules off")
	for _, B in ipairs({on, off}) do
		assert(B.purchase_block("item_banned") == "user_ban" and B.NEVER_BUY.item_banned and B.NEVER_BUY.item_static, "user or static ban lifted")
		assert(B.purchase_block("skipped") == "skip_souvenir" and B.souvenir_fit("skipped", {}) == 0, "skipped souvenir allowed")
	end
end)

check("Gleipnir is rated by its own row for an extra charge and an active bonus", function()
	local charge, bonus = fragment("\tlocal ACTIVE_CHARGE_SCORE = {", "\tlocal PASSIVE_ONLY_ITEMS = {", {}, "\nreturn ACTIVE_CHARGE_SCORE, ACTIVE_BONUS_SCORE")
	assert(src:find("\n\titem_gungir = {c = ", 1, true) and not src:find("\n\titem_gleipnir = ", 1, true), "control: the item is not called item_gungir")
	assert(charge.item_gungir == 76 and bonus.item_gungir == 82, "Gleipnir falls back to the default rating")
	assert(charge.item_manta == 77 and bonus.item_manta == 73, "control: other ratings changed")
end)

local function match_env(B, o)
	local env = {B = B, build = {}, buyer = o.buyer or {}, shop = o.shop or {}, Config = {WriteString = none}}
	B.wr_end, B.cancel_tool, B.unlock_parts = none, none, none
	fragment("function build.OnGameEnd()", "\nreturn build\n", env)
	return env.build.OnGameEnd
end

check("the socket grid of a finished match is not valued in the next one", function()
	local live = {cells = {{slot = 0, sockets = {{index = 0, ability = "a", rarity = 3, lines = {}}}}}}
	local grid = live
	local B = {game_mode = none, block_auto_affix = no, is_other_hero_ability = no, keep_score = zero, owned_cap_count = zero,
		AUG = {read_affix_manager = function() return {} end, classify = function() return "extra_charge" end}}
	local env = {B = B, read_grid = function() return grid end, augment_worth = function() return 1000 end, Heroes = {GetLocal = function() return "hero" end},
		NPC = {GetItemByIndex = function() return {} end}, Entities = {Contains = yes}, Ability = {GetName = function() return "item_x" end}, Entity = {GetIndex = function() return 7 end}}
	fragment("function B.socket_value(", "\nfunction B.tool_panel(", env)
	local value = function() return (B.socket_value("item_dark_carnival_socket_tool_upgrade", {}, nil, {}, 500)) end
	local first = value()
	grid = nil
	assert(first > 0 and value() == first, "control: the last grid of this match is not reused")
	match_env(B, {})()
	assert(value() == 0, "a socket of the finished match is still valued at " .. value())
end)

check("a cut network message does not break the shop event handler", function()
	local net = fragment("local net = {}\n", "\nfunction net.pick_option(", {__require = none}, "\nreturn net")
	local js
	local env = {build = {}, SHOPKEEPER = "shop", __require = function() return net end, protobuf = {decodeToJSONfromObject = function() return js end},
		Heroes = {GetLocal = function() return "hero" end}, Entity = {GetIndex = function() return 7 end}, os = {clock = zero}, Config = {WriteString = none}}
	local _, at = src:find('local SHOPKEEPER = "npc_dota_dark_carnival_funhouse_event_npc_funhouse_shopkeeper"\n', 1, true)
	local stop = src:find("\nlocal function title_case(", at, true)
	local B, talk = assert(load(src:sub(at + 1, stop) .. "\nreturn B, function() return dialog end", "events", "t", setmetatable(env, {__index = _G})))()
	local function send(name, fields, cut)
		local blob = net.encode(name, fields)
		js = '{"event_name":"' .. name .. '","data":"' .. net.to_base64(blob:sub(1, cut or #blob)) .. '"}'
		env.build.OnPostReceivedNetMessage({message_id = 148})
	end
	send("interact_event_npc", {{"event_npc_name", "shop"}, {"entindex_event_npc", 1234}})
	assert(talk().npc == "shop" and talk().entindex == 1234, "control: a full message is not read")
	send("on_affix_socket_changed", {{"entindex_hero", 8}})
	assert(B.tool_revision == nil, "control: another hero's message was counted")
	local whole = #net.encode("on_affix_socket_changed", {{"entindex_hero", 7}})
	send("on_affix_socket_changed", {{"entindex_hero", 7}}, whole - 4)
	assert(B.tool_revision == 1, "a cut socket message was lost")
end)

check("an item kept for a failed extraction is free again on the next visit", function()
	local ids = {[17] = {[0] = 555}, [30] = {}, [40] = {}}
	local B = {AUG = {read_affix_manager = function() return {}, {}, {}, ids end}, game_mode = none, extract_locks = {[17] = {item_idx = 17, aff_idx = 555}, [40] = {item_idx = 40, aff_idx = 777}}}
	local opened, clock = 1, 10
	local buyer = {visit = 1, skip = {}}
	local ui = setmetatable({}, {__index = function() return {Get = function() return true end} end})
	for _, k in ipairs({"wr_end", "unlock_parts", "observe_combat", "local_cheats_apply", "tick_close_grid", "check_socket_moves", "reroll_visit", "review_shop_pins", "try_auto_socket_loose"}) do B[k] = none end
	B.current_round = zero
	local env = {B = B, buyer = buyer, build = {}, shop = {}, ui = ui, in_mode = yes, os = {clock = function() clock = clock + 1 return clock end}, dialog = {opened = opened, npc = "s"}, SHOPKEEPER = "s",
		__require = function() return {} end, recover_dialog = none, update_sockets = none, shop_open = yes, selfplay_on = yes, refresh_shop = none, auto_buy = none, publish_npc_pick = none, socket_step = none,
		Heroes = {GetLocal = function() return "hero" end}, GameRules = {GetGameTime = zero}, Config = {WriteString = none}}
	if src:find("function B.settle_extract_locks(", 1, true) then fragment("function B.settle_extract_locks(", "\nfunction B.extract_step(", env) end
	fragment("function build.OnUpdate()\n\tlocal cheats_on", "\nfunction build.OnDraw()\n\tif not ui.enable:Get() or not in_mode()", env)
	env.build.OnUpdate()
	assert(B.extract_locks[17], "unlocked in the same visit, a second tool could be bought")
	env.dialog.opened = 2
	env.build.OnUpdate()
	assert(buyer.visit == 2 and B.extract_locks[17] == nil, "the lock outlives the visit although the affix never left the item")
	assert(B.extract_locks[40], "control: an item whose affix is out was unlocked")
end)

check("a started item stops counting as started when none of its parts are left", function()
	local B = {crafted_items = {item_bfury = true}, same_item = function(a, b) return a == b end}
	local env = {B = B}
	fragment("function B.effective_owned_parts(", "\nend\n", env, "\nend\n")
	fragment("function B.card_part_counts(", "\nend\n", env, "\nend\n")
	if src:find("function B.settle_started(", 1, true) then fragment("function B.settle_started(", "\nfunction B.send_lock_item(", env) end
	assert(not B.settle_started or src:find("\tif offer.item then\n\t\t\t\tB.settle_started(offer, state.counts, os.clock())\n", 1, true), "the shop read does not check started items")
	local function read(t, owned, counts, parts)
		if B.settle_started then B.settle_started({item = "item_bfury", parts = parts or {{item = "item_quarterstaff", owned = owned}, {item = "item_claymore"}}}, counts or {}, t) end
	end
	read(10) read(11)
	assert(B.crafted_items.item_bfury, "control: dropped before the bought part could arrive")
	read(12, true) read(20, true) read(21) read(22)
	assert(B.crafted_items.item_bfury, "control: a part seen in between did not restart the wait")
	read(30, false, {item_claymore = 1}) read(40, false, nil, {})
	assert(B.crafted_items.item_bfury, "control: dropped with a part in the bag or an unread card")
	read(50) read(53)
	assert(B.crafted_items.item_bfury == nil, "still started with no parts left")
end)

check("a pin the player takes off stays off", function()
	local now, panel = 10, true
	local B = {bot_pins = {item_heart = true}, locked_slots = {[0] = "item_heart"}, remember_pin = none, settle_started = none}
	local env = {B = B, os = {clock = function() return now end}, state = {counts = {}}}
	local pass = fragment("\t\t\tB.locked_slots = B.locked_slots or {}\n\t\t\tB.lock_pending = B.lock_pending or {}\n", "\t\t\t\toffers[#offers + 1] = card_option(", env, "\nend\nend", "return function(offer, i)\n")
	local function read(t, shown)
		now = t
		local offer = {item = "item_heart", slot = 0, pinned = shown}
		pass(offer, 0)
		return offer
	end
	assert(read(10, nil).pinned == true, "control: a pin the card never showed was dropped")
	assert(read(30, nil).pinned == true, "control: a pin the card never showed was dropped later")
	assert(read(31, true).pinned == true, "control: a shown pin was not read")
	assert(read(31.2, nil).pinned == true, "control: one missed read dropped the pin")
	local off = read(32, nil)
	assert(not off.pinned and B.locked_slots[0] == nil and not B.bot_pins.item_heart, "the pin the player took off still counts")
	assert(off.released and read(33, nil).released, "the bot may pin the item again")
	local sent = {}
	B.send_lock_item = function(_, id) sent[#sent + 1] = id return true end
	local partial = fragment("\t\tlocal function pin_partial(offer)\n", "\t\tforce_read_shop(t, true)", {B = B, buyer = {crafted_items = {}}, shop = {}, ui = {auto_pin = {Get = yes}}, act = {item = "item_heart"}, t = 40}, "\nreturn pin_partial")
	assert(partial({item = "item_heart", slot = 0}) and #sent == 1, "control: a partly bought card is not pinned")
	assert(not partial(off) and #sent == 1, "a partial purchase pins the card again")
	assert(not read(34, true).released, "control: a new pin by the player is not read")
	B.lock_pending[0] = {item = "item_heart", want = true, until_t = 36}
	assert(read(35, nil).pinned == true and read(35.9, nil).pinned == true, "control: a pin on its way was dropped")
end)

if #failed > 0 then error(table.concat(failed, "\n")) end
