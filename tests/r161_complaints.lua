local f = assert(io.open(assert(arg[1]), "rb"))
local src = f:read("a"):gsub("\r\n", "\n")
f:close()
local function load_part(first, last, env)
	local i = assert(src:find(first, 1, true), first)
	return assert(load(src:sub(i, assert(src:find(last, i + #first, true), last) - 1), first, "t", setmetatable(env, {__index = _G})))()
end

local hero = "kez"
local B = {affix_name = function() end, affix_owner = function() return 0, function() return 0 end end, foreign_pid = function() return false end}
local env = {B = B, hero_key = function() return hero end, upper = string.upper, Heroes = {GetAll = function() return {"me"} end},
	Entity = {GetOwner = function() return "me" end}, Ability = {GetName = function(e) return e.name end}}
load_part("B.SCROLL_ICONS = {", "function B.local_scroll(", env)
load_part("function B.loose_matches(", "local function socket_step()", env)
local function match(who, icon, lines, ...)
	hero = who
	local cur, handles, names = {}, {}, {}
	for i, name in ipairs({...}) do
		cur[i] = "item_dark_carnival_affix_" .. name
		handles[i] = {name = cur[i]}
	end
	for _, row in ipairs(B.loose_matches("me", {ability = icon, lines = lines}, cur, handles)) do names[#names + 1] = row.name:gsub("^item_dark_carnival_affix_", "") end
	return table.concat(names, ",")
end
assert(match("troll_warlord", "troll_warlord_whirling_axes_melee", {}, "troll_warlord_whirling_axes_damage", "troll_warlord_fervor_level") == "troll_warlord_whirling_axes_damage")
assert(match("troll_warlord", "troll_warlord_whirling_axes_melee", {"+20 DAMAGE"}, "troll_warlord_whirling_axes_damage", "troll_warlord_whirling_axes_range_radius")
	== "troll_warlord_whirling_axes_damage", "the text tells two axes scrolls apart")
assert(match("kez", "kez_falcon_rush", {}, "kez_echo_slash_falcon_rush_level", "kez_raptor_dance_ravens_veil_level") == "kez_echo_slash_falcon_rush_level")
assert(match("kez", "kez_shodo_sai", {"+1 LEVEL"}, "kez_kazurai_katana_shodo_sai_level", "kez_shodo_sai_base_crit_pct") == "", "an unknown stat is not guessed")
assert(match("kez", "kez_falcon_rush", {"+1 LEVEL"}, "kez_echo_slash_falcon_rush_level", "kez_falcon_rush_duration") == "kez_echo_slash_falcon_rush_level")
assert(match("sven", "sven_storm_bolt", {}, "sven_storm_bolt_damage", "sven_great_cleave_level") == "sven_storm_bolt_damage")
assert(match("sven", "kez_falcon_rush", {}, "kez_echo_slash_falcon_rush_level") == "", "a paired name counts only for the own hero")
assert(match("shredder", "shredder_chakram", {"+20 DAMAGE"}, "shredder_chakram_damage", "shredder_twisted_chakram_range") == "shredder_chakram_damage", "similar names of other heroes stay apart")
assert(match("keeper_of_the_light", "keeper_of_the_light_illuminate", {}, "keeper_of_the_light_spirit_form_illuminate_heal") == "")
assert(match("kez", "", {}, "kez_falcon_rush_duration") == "")

local worth, plan = 1120, nil
do
	local lib = {plan_index = function() return plan end}
	load_part("function B.shard_option(o)", "B.CAP_EXEMPT = {", {B = lib, shard_worth = function() return worth, "note" end})
	local function value() return lib.shard_option({item = "item_aghanims_shard"}).worth() end
	assert(value() == 1120)
	plan = 3
	assert(value() == 1750, "a planned shard is worth more than its price")
	worth = 0
	assert(value() == 0, "an owned shard is not bought again")
end
local call = src:find('if offer.item == "item_aghanims_shard" then return B.shard_option(offer) end', 1, true)
assert(call and call < src:find("\toffer.worth = function(state)\n\t\toffer.aug_credit = nil", 1, true), "a plain shop card uses the shard value")
local fit = {B = {same_count = function() return 0 end}}
load_part("function B.parts_fit(o, state)", "function B.best_pair(", fit)
local full = {counts = {}, free = 0, bp_free = 0}
assert(fit.B.parts_fit({item = "item_aghanims_shard", parts = {{item = "item_aghanims_shard"}}}, full) and not fit.B.parts_fit({item = "item_x", parts = {{item = "item_x"}}}, full))

local ability = {spirit_breaker_charge_of_darkness_dc = 40, sven_storm_bolt = 40}
local fight = {live_target = function() return true end}
local aim = {fight = fight, origin = function(e) return e == "hero" and 0 or 700, 0 end, hb = {},
	Ability = {GetName = function(a) return a end, GetCastRange = function(a) return ability[a] end}, NPC = {GetCastRangeBonus = function() return 0 end},
	Entity = {GetTeamNum = function(e) return e == "hero" and 2 or 3 end}}
load_part("function fight.unlimited(ab)", "function hb.has_mod(", aim)
load_part("function fight.target_ready(", "function fight.kite_unit(", aim)
local ctx = {hero = "hero", tag = "dc_selfplay", kiting = true}
assert(fight.target_ready(ctx, "spirit_breaker_charge_of_darkness_dc", "mob") and not fight.target_ready(ctx, "sven_storm_bolt", "mob"))

local i = assert(src:find("local function hud_model(ai, y, W)", 1, true))
local hud = setmetatable({rect = function() end, fit = function(_, _, s) return s end,
	measure = function() return 10 end, F = {}, N = {}, T = function(s) return s end}, {__index = _G})
local last = 0
hud.text = function(_, size, _, _, y) last = math.max(last, y + size) end
local draw = assert(load(src:sub(i, src:find("local function draw_hud()", i, true) - 1) .. "\nreturn hud_model", "hud", "t", hud))()
draw({names = {"a"}}, 0, 320)
local line = tonumber(src:match("rect%(16, y %+ (%d+), W %- 32, 1, N%.LINE%)"))
local step = tonumber(src:match("y %+ 117 <= lim.-\n\t\ty = y %+ (%d+)"))
local extra = tonumber(src:match("info%.ai and (%d+) or 0%)"))
assert(last <= line and line < step and step <= extra, string.format("panel rows overlap: %s %s %s %s", last, line, step, extra))
print("OK")
