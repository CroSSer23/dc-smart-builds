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
	return assert(load((head or "") .. src:sub(i, j - 1) .. (tail or ""), "r420d", "t", setmetatable(env, {__index = _G})))()
end
local failed = {}
local function check(name, fn)
	local ok, err = pcall(fn)
	if not ok then failed[#failed + 1] = name .. ": " .. tostring(err) end
end
local function yes() return true end
local function no() return false end
local function zero() return 0 end

local ITEM_DATA = {
	item_treads_of_ermacor = {c = 5400, act = true, boots = true},
	item_black_king_bar = {c = 4050, act = true},
	item_greater_crit = {c = 5100},
}
local EC, AB = "item_extra_charge", "item_active_bonus"

local function shop_world(items, cells)
	local sent = {}
	local hero = {}
	local B = {NEVER_BUY = {}, kunkka_sabre = no, orb_on = no, orb_affix = function() end, curse_id = no,
		item_cost = function(n, fb) return ITEM_DATA[n] and ITEM_DATA[n].c or fb or 1500 end,
		socket_host = function(n) return n ~= "item_branches" end, game_mode = function() end,
		count_equipped = function() end, inv_signature = function() return "sig" end,
		read_grid = function() return cells and {cells = cells} or nil end,
		build_mult = function() return 1 end, is_semi_component = no, SURVIVAL = {}, run_shop_script = no}
	B.affix_name = function(a)
		local ab = a and a.ability
		return ab and ("item_dark_carnival_affix_" .. ab:gsub("^item_dark_carnival_affix_", "")) or nil
	end
	B.is_banned_item = function(name) return B.NEVER_BUY[name] == true end
	B.is_final_shop = function() return false end
	local env = {B = B, ITEM_DATA = ITEM_DATA,
		Heroes = {GetLocal = function() return hero end},
		NPC = {GetItemByIndex = function(_, slot) return items[slot] end},
		Ability = {GetName = function(it) return it end},
		Entity = {GetIndex = function(it) return it end},
		Item = {GetCost = function(it) return ITEM_DATA[it] and ITEM_DATA[it].c or 1500 end},
		item_worth = function(name) return ITEM_DATA[name] and ITEM_DATA[name].c or 1500 end,
		buyer = {}, shop = {prof = {w = {}, effect = {}}, view = nil},
		net = {send = function(name, args) sent[#sent + 1] = {name = name, args = args} return true end},
		affix_set = function() return {} end, Log = {Write = function() end}, TOOL_GOLD = {}, ITEM_IDS = {}}
	local gm = B.game_mode
	fragment("B.AUG = B.AUG or {}", "\nend\n", env, "\nend\n")
	B.game_mode = gm
	fragment("B.TOGGLE_ONLY_ACT = {", "\nfunction B.keep_score(", env)
	fragment("function B.charge_room(state", "\nend\n", env, "\nend\n")
	fragment("function B.scroll_fits(entry, state)", "\nend\n", env, "\nend\n")
	env.inventory_state = fragment("local function inventory_state(prof, v)", "\nlocal function slot_tax(", env, "\nreturn inventory_state")
	fragment("function B.wr_dispatch(pick, way, forced_part)", "\nend\n", env, "\nend\n")
	return env, B, sent
end

local function pick(id)
	return {kind = "scroll", index = 2, needs_active = true, extra_charge = id == EC, aug = {ability = id, rarity = 2, lines = {}}}
end

check("Extra Charge fails closed when neither grid nor affix counts are known", function()
	local env, B, sent = shop_world({[0] = "item_black_king_bar", [1] = "item_greater_crit"}, nil)
	local st = env.inventory_state(env.shop.prof, nil)
	assert(st.charge_sockets == 0 and st.ermacor_sockets == 0, "unknown sockets kept as nil: " .. tostring(st.charge_sockets))
	assert(B.charge_room(st, "item_dark_carnival_affix_" .. EC) == 0, "active BKB counted as a free charge socket")
	assert(not B.scroll_fits(pick(EC), st), "Extra Charge planned without a socket snapshot")
	assert(not B.scroll_fits(pick(AB), st), "Active Bonus planned without a socket snapshot")
	assert(B.scroll_fits({needs_active = false, aug = {ability = "x"}}, st), "control: passive scroll needs no active socket")
	local ok = B.wr_dispatch(pick(EC), 1)
	assert(not ok and #sent == 0, "Extra Charge paid with no socket snapshot")
end)

check("Extra Charge control: a known free BKB socket still buys", function()
	local env, B, sent = shop_world({[0] = "item_black_king_bar", [1] = "item_greater_crit"},
		{{slot = 0, sockets = {{index = 0, empty = true}}}, {slot = 1, sockets = {{index = 0, empty = true}}}})
	local st = env.inventory_state(env.shop.prof, nil)
	assert(st.charge_sockets == 1 and B.charge_room(st, "item_dark_carnival_affix_" .. EC) == 1, "free BKB socket lost")
	local ok = B.wr_dispatch(pick(EC), 1)
	assert(ok and #sent == 1 and sent[1].name == "dark_carnival_purchase_enchantment_scroll", "compatible socket did not buy")
end)

check("Ermacor room needs its socket count, not the item", function()
	local env, B = shop_world({}, nil)
	local st = {equipped = {{name = "item_treads_of_ermacor", cost = 5400}}, empty_sockets = 2}
	assert(B.charge_room(st, "item_dark_carnival_affix_" .. AB) == 0, "Ermacor item counted without a socket count")
	st.ermacor_sockets = 1
	assert(B.charge_room(st, "item_dark_carnival_affix_" .. AB) == 1, "control: free Ermacor socket refused")
	assert(B.charge_room(st, "item_dark_carnival_affix_" .. EC) == 0, "negative: Ermacor gave Extra Charge room")
end)

local ULT = {id = "ult"}
local function refresh_env(live)
	local env = {
		fight = {is_ab = yes, boss_available = yes},
		cur_frame = function() return 7 end,
		GameRules = {GetGameTime = function() return 50 end},
		Entities = {Contains = yes},
		NPC = {GetAbilityByIndex = function(_, i) if i == 5 then return ULT end end, GetMana = function() return live end},
		Ability = {IsUltimate = function(ab) return ab == ULT end, GetLevel = function() return 1 end, IsHidden = no,
			IsActivated = yes, GetCooldown = function() return 60 end,
			GetManaCost = function(ab) return ab == ULT and 300 or 200 end},
	}
	fragment("function fight.order_mana(hero, ctx)", "\nfunction fight.burst_spent(", env)
	return fragment("function fight.refresh_followup(ctx, ab)", "function fight.boss_item(", env, "\nreturn refresh_worth"), env
end

check("Refresher worth reads the burst mana kept in ctx", function()
	local worth = refresh_env(1000)
	assert(worth("hero", "refresher", {}) == true, "control: full mana refused")
	local ctx = {burst_owner = "hero", burst_at = 50, burst_left = 400}
	assert(worth("hero", "refresher", ctx) == false, "Refresher approved on mana the burst already spent")
	ctx = {burst_owner = "other", burst_at = 50, burst_left = 400}
	assert(worth("hero", "refresher", ctx) == true, "control: another unit's burst capped this hero")
	ctx = {burst_owner = "hero", burst_at = 49, burst_left = 400}
	assert(worth("hero", "refresher", ctx) == true, "control: a stale burst capped this tick")
end)

local function escape(o)
	local D = {ward_fatal = no, forecast_veto = no}
	fragment("function D.roshan_path(def, hx, hy, x, y)", "\nfunction D.yield_manual(", {D = D})
	local casts = {}
	local items, abils = o.items or {}, o.abils or {}
	local env = {
		D = D, TIER_LETHAL = 3, DODGER_TAG = "dc_dodger", last_escape_t = 0, WHEEL_HORIZON = 3.30, shared = {},
		can_cast_ab = function(ab) return ab ~= nil end, mark_sent = function() end,
		hero_forward = function() return -1, 0 end,
		check_walkable = function() return true, true end,
		auto_latency = function() return 0.03 end, face_time = zero,
		Vector = function(x, y, z) return {x = x, y = y, z = z} end,
		__require = function() return {cast_delay = zero, note_blink = function() end} end,
		collect_wheels = function() return {}, {} end, wheel_future_risk = zero,
		Enum = {ModifierState = {MODIFIER_STATE_ROOTED = 3, MODIFIER_STATE_SILENCED = 2}},
		Entity = {IsAbility = function(ab) return type(ab) == "table" end},
		HAZ = {eval_segment = function() return {end_danger = 0} end},
		NPC = {GetMana = function() return 500 end, HasState = no, GetCastRangeBonus = zero,
			GetItem = function(_, n) return items[n] end, GetAbility = function(_, n) return abils[n] end},
		Ability = {
			GetLevelSpecialValueFor = function(ab, key) return ab.vals and ab.vals[key] end,
			GetCastRange = function(ab) return ab.range or 0 end, GetCurrentCharges = function() return 1 end,
			IsActivated = yes, IsHidden = no, GetCastPoint = zero,
			CastPosition = function(ab, p) casts[#casts + 1] = {ab.name, p.x, p.y} return true end,
			CastNoTarget = function(ab) casts[#casts + 1] = {ab.name} return true end,
			CastTarget = function(ab) casts[#casts + 1] = {ab.name} return true end,
		},
	}
	local try = fragment("local forward_escapes = {", "\nlocal function humanizer_ready(", env, "\nreturn try_defensive_escape")
	return try, casts
end

local HERO = {x = 750, y = 0, z = 0}
local Q = {min_tti = 0.2, max_tier = 3, primary = {t = 3}}
local DEF = {gt = 100, hull = 24, ms = 300, hp_frac = 1}

check("dodger forward escapes are Force Boots only", function()
	for _, nm in ipairs({"slark_pounce", "slark_pounce_dc"}) do
		for _, allowed in ipairs({false, true}) do
			local try, casts = escape({abils = {[nm] = {name = nm, vals = {pounce_distance = 700}}}})
			local ok = try("hero", HERO, DEF, Q, {x = 640, y = 0, z = 0, safe = false}, allowed)
			assert(ok == false and #casts == 0, nm .. " used as a dodger forward escape")
		end
	end
	local boots = {item_dc_force_boots = {name = "item_dc_force_boots", vals = {push_length = 600}}}
	local try, casts = escape({items = boots})
	local ok, name = try("hero", HERO, DEF, Q, {x = 640, y = 0, z = 0, safe = false}, true)
	assert(ok == true and name == "item_dc_force_boots" and #casts == 1, "control: Force Boots not cast")
	try, casts = escape({items = boots})
	ok = try("hero", HERO, DEF, Q, {x = 640, y = 0, z = 0, safe = false}, false)
	assert(ok == false and #casts == 0, "negative: Force Boots cast with items disallowed")
end)

local function chan_env(lich, finale, wheel)
	local env = {fight = {brawl = false, opt_on = yes}, cur_frame = function() return 1 end,
		GameRules = {GetGameTime = function() return 99.5 end},
		__require = function() return {finale_channel_unsafe = function() return finale end,
			lich_channel_unsafe = function() return lich end, wheel_unresolved = function() return wheel end} end}
	fragment("function fight.channel_unsafe(hero)", "\nfunction fight.spell_silenced(", env)
	return env.fight.channel_unsafe
end

check("generic channel guard matches (finale and wheels, no Lich window)", function()
	assert(chan_env(true, false, false)("hero") == false, "Lich Gaze window blocked a generic channel")
	assert(chan_env(false, true, false)("hero") == true, "control: finale volley must block")
	assert(chan_env(false, false, true)("hero") == true, "control: unresolved wheel must block")
end)

local function meteor_guard(lich, finale, wheel, q)
	local env = {fight = {brawl = false},
		__require = function(name)
			if name == "assets.dc_shared" then return {dc_spotlight_active = false} end
			return {query = function() return q or {danger = 0} end, finale_channel_unsafe = function() return finale end,
				lich_channel_unsafe = function() return lich end, wheel_unresolved = function() return wheel end}
		end}
	return fragment("\tif ctx.tag == \"dc_selfplay\" then\n\t\tlocal haz = __require(\"assets.dc_hazard\")\n\t\tlocal q = haz and haz.query",
		"\tif not cast_point(item, x, y, ctx) then return false end", env, "\treturn true\nend",
		"return function(hero, hx, hy, t, channel, ctx)\n")("hero", 0, 0, 99.5, 2.5, {tag = "dc_selfplay"})
end

check("Meteor Hammer receipt is exact (no Lich window)", function()
	assert(meteor_guard(true, false, false) == true, "Lich Gaze window blocked Meteor Hammer")
	assert(meteor_guard(false, true, false) == false, "control: finale volley must block Meteor Hammer")
	assert(meteor_guard(false, false, true) == false, "control: unresolved wheel must block Meteor Hammer")
	assert(meteor_guard(false, false, false, {danger = 1, min_tti = 1}) == false, "control: danger inside the channel must block")
end)

if #failed > 0 then error(table.concat(failed, "\n"), 0) end
print("r420d review OK")
