local f = assert(io.open(assert(arg[1]), "rb"))
local src = f:read("a"):gsub("\r\n","\n")
f:close()
local function cut(first, last)
	local i = assert(src:find(first, 1, true), first)
	return src:sub(i, assert(src:find(last, i + #first, true), last) - 1)
end
local function run(code, env)
	return assert(load(code, "test", "t", setmetatable(env, {__index=_G})))()
end
local function yes() return true end
local function no() return false end

local B = {NEVER_BUY={}, STRAT={flex={},defense={},late={}}}
local data = {}
local hero, affixes, learned = {}, {}, {}
local routes = {
	{skill="largo_croak_of_genius", n=292, core={"other"}},
	{skill="largo_healing_song", n=253, boots="guardian_greaves",
		core={"satanic","dc_spell_prism","third","bfury"}, open={"gloves","starter"}},
}
for _, name in ipairs({"other","guardian_greaves","satanic","dc_spell_prism","third","bfury",
	"gloves","starter","dc_quickening_charm","treads_of_ermacor","banned","lifesteal"}) do
	data["item_"..name] = {c=3000}
end
data.item_guardian_greaves.boots = true
data.item_treads_of_ermacor.boots = true
local enabled = true
local env = {
	B=B, ITEM_DATA=data, TOOL_GOLD={}, HERO_PLAN={}, BP={heroes={largo=routes}},
	Heroes={GetLocal=function() return hero end}, NPC={GetItemByIndex=function() end},
	hero_key=function() return "largo" end, strip_dc=function(k) return k end,
	ui={bp_src={Get=function() return enabled and 1 or 0 end}}, Log={Write=function() end},
	plan=function() return B.bp_plan() or {items={"item_other"}} end,
}
run(cut("B.BP_ALIASES = {","function B.owned_affixes") ..
	cut("function B.pick_meta(","function B.build_bias(") ..
	cut("function B.bp_plan()","function B.bp_souv(") ..
	cut("function B.owned_boot_branch(","function B.has_finished_parent_of(") ..
	cut("function B.sustain_conflict(","function B.bp_slots(") ..
	cut("function B.bp_slots(","function B.strict_allows(") ..
	cut("function B.strat_can_drain(","function B.strat_unsupported(") ..
	cut("function B.strategy_veto(","function B.strategy_bonus("),env)

B.kunkka_sabre, B.is_part_of, B.is_wrong_boot_sibling, B.strat_unsupported = no,no,no,no
B.build_bias, B.conflicting_boot = no, no
B.adaptive_on, B.is_cap_item = yes,yes
B.owned_affixes = function() return affixes end
B.learned_spells = function() return learned end
B.held_relics = function() return {} end
B.clamp = function(v,a,b) return math.max(a,math.min(b,v)) end
B.same_count = function(counts,id) return counts[id] or 0 end
B.same_item = function(a,b) return a==b end
B.all_parts = function() return {} end
B.paid_toward = function() return 0 end
B.wanted_list = function() return {"item_banned"} end
B.excluded = function(id) return id=="item_banned" end
B.wanted = no
B.is_raw_component = function(id) return id=="item_gloves" end
B.item_cost = function(id) return data[id].c end
B.path_step = function() end

assert(B.prefix_match("hoodwink_bushwack_damage","hoodwink_bushwhack"))
assert(B.prefix_match("kez_echo_slash_falcon_rush","kez_falcon_rush"))
assert(B.prefix_match("kez_grappling_claw_talon_toss_cd","kez_talon_toss"))
assert(not B.prefix_match("largo_song_30","largo_healing_song"))
assert(B.prefix_match("largo_bullbelly_blitz","largo_fight_song"))
assert(B.pick_meta(routes,"largo",hero)==routes[1])
do
	local largo = {
		{skill="largo_croak_of_genius", n=189},
		{skill="largo_frogstomp", n=188},
		{skill="largo_healing_song", n=165},
		{skill="largo_fight_song", n=162},
	}
	local function check(affix, expected)
		affixes = {affix}
		assert(B.pick_meta(largo,"largo",hero)==largo[expected], affix)
	end
	check("largo_song_3", 3)
	check("largo_island_elixir_duration", 3)
	check("largo_bullbelly_blitz", 4)
	check("largo_song_1_damage", 4)
	check("largo_song_30", 1)
	check("largo_frogstomp", 1)
end
affixes = {"largo_song_3"}
learned = {{name="largo_island_elixir",level=4}}
assert(B.pick_meta(routes,"largo",hero)==routes[2])
affixes, learned = {"largo_healing_song"}, {}
assert(B.bp_plan().bp_route==routes[2] and B.bp_cache.locked)
local function six(round,counts,equipped,spike)
	local c = {round=round,edges={},spike=spike}
	local p = B.plan_six(c,{counts=counts or {},equipped=equipped or {}},{},9000)
	return p,c.edges
end
local p,edges = six(3)
assert(p.by.item_guardian_greaves.base==146 and p.by.item_satanic.base==126)
assert(p.open.item_gloves and not p.by.item_starter and not p.by.item_banned)
assert(edges.item_dc_quickening_charm>0 and edges.item_satanic>edges.item_bfury)
local late,le = six(4,{item_pers=1})
assert(not next(late.open) and not le.item_gloves and late.by.item_bfury.base==p.by.item_bfury.base+28)
local _,danger = six(3,nil,nil,true)
assert(danger.item_satanic<edges.item_satanic)
local owned = six(4,{item_treads_of_ermacor=1},{{name="item_treads_of_ermacor"}})
assert(not owned.by.item_guardian_greaves and owned.by.item_treads_of_ermacor.done)
local c = {round=8,eq={cores=2,damage=true,speed=true},six=p,attack=false,plan={},need={},
	dmg=150,aps=1.5,share=0.5,uptime=0.6}
local offer = {item="item_satanic",cost=3000}
assert(B.strategy_veto(offer,c,{})==nil)
c.share=0.1
assert(B.strategy_veto(offer,c,{})=="sustain")
c.share,c.eq.damage=0.5,false
assert(B.strategy_veto(offer,c,{})=="sustain")
enabled=false
local fallback = six(2)
assert(fallback.by.item_other and not fallback.core)
do
	local loaders = {}
	local bp = run(cut('__loaders["assets.dc_bp"]', '__loaders["assets.dc_menu"]') ..
		'return __loaders["assets.dc_bp"]()', {__loaders=loaders})
	local ids = run(cut('__loaders["assets.dc_item_ids"]', '__loaders["assets.dc_hero_plan"]') ..
		'return __loaders["assets.dc_item_ids"]()', {__loaders=loaders})
	local values = run(cut("local ITEM_DATA = {", "local SHARD_OF = {") .. "return ITEM_DATA", {})
	local names = run(cut("local ITEM_BY_TITLE = {", "local GOLD_PER = {") .. "return ITEM_BY_TITLE", {})
	local heroes, paths, restricted = 0, 0, 0
	local function valid(id)
		assert(ids[id] and values[id] and values[id].c > 0, id)
		return values[id]
	end
	for _, branches in pairs(bp.heroes) do
		heroes = heroes + 1
		local seen = {}
		for _, route in ipairs(branches) do
			paths = paths + 1
			local key = table.concat({route.skill,route.boots,table.concat(route.core,","),table.concat(route.souv,",")}, "|")
			assert(not seen[key] and route.n > 0 and #route.core > 0, key)
			seen[key] = true
			valid("item_" .. route.boots)
			for _, group in ipairs({route.open,route.core}) do
				for _, key in ipairs(group) do assert(not valid("item_" .. key).offer_only, key) end
			end
			for _, relic in ipairs(route.souv) do assert(ids["item_dark_carnival_relic_" .. relic], relic) end
		end
	end
	assert(heroes == 31 and paths == 117 and bp.heroes.largo[1].skill == "largo_frogstomp")
	assert(names["APEX"] == "item_dc_apex" and names["VINDICATOR'S AXE"] == "item_dc_vindicators_axe")
	assert(names["ARCANIST'S ARMOR"] == "item_dc_arcanists_armor" and names["VERMILLION ROBE"] == "item_dc_vermillion_robe")
	assert(names["TRIDENT"] == "item_dc_trident" and names["FLIGHTLESS TACHI"] == "item_dark_carnival_relic_kazurai_katana")
	for id, d in pairs(values) do
		if d.offer_only then
			restricted = restricted + 1
			valid(id)
			for _, part in ipairs(d.parts) do valid(part) end
		end
	end
	assert(restricted == 11)
	local shop = {NEVER_BUY={}, EARLY_JUNK={}, SUPPORT_AURA={}, STANDALONE_NO_PARTS={},
		STRAT={flex={}}, wanted_list=function() return {} end, excluded=no, clamp=B.clamp, caster_pair=no,
		stats_view=no, build_bias=no, conflicting_boot=no, adaptive_on=no, kunkka_sabre=no, eats_reserved=no, dual_blocks_trident=no, is_cap_item=yes, sustain_conflict=no, route_skip=no, purchase_block=no}
	local match, predict = run(cut("B.RECIPE_VARIANTS = {", "B.REPEAT_CRAFT =") ..
		cut("function B.item_cost(", "function B.alias_lookup(") ..
		cut("B.REMOVED_742 = {", "function B.owned_pair_upgrade(") ..
		cut("function B.has_pending_upgrades(", "function B.build_phase(") ..
		cut("function B.paid_toward(", "function B.strat_output(") ..
		cut("function B.plan_six(", "function B.plan_gain(") ..
		cut("local function match_craftable_from_inv", "local function read_craftable_specials") ..
		"local function predict(specials, counts, cand_btns)\n" ..
		cut("local used_names, price_counts, named_counts", "local function read_specials(counts)") ..
		"return match_craftable_from_inv, predict",
		{ITEM_DATA=values, ITEM_IDS=ids, B=shop, hero_key=env.hero_key, strip_dc=env.strip_dc,
			plan=function() return {items={"item_dc_apex"}} end})
	local read_parts = run("return function(offer)\n" .. cut("local odata = offer.item and ITEM_DATA[offer.item]\n\tif odata and odata.parts then", "offer.rect = bounds(card)") ..
		"end", {B=shop,ITEM_DATA=values})
	local function resolve(id,a,b,cost)
		local missing={price=cost}
		local parts={{item=a},missing}
		if b then parts[#parts+1]={item=b} end
		read_parts({item=id,parts=parts})
		return missing.item
	end
	assert(not resolve("item_power_treads","item_gloves","item_boots",450))
	assert(resolve("item_power_treads","item_boots","item_robe",450)=="item_gloves")
	assert(resolve("item_dc_vambrace","item_null_talisman",nil,505)=="item_null_talisman")
	assert(not resolve("item_dc_apex","item_dc_vambrace",nil,2800))
	assert(resolve("item_dc_apex","item_eagle",nil,2000)=="item_dc_vambrace")
	local function craft(id, counts, buttons)
		local specials = {crafts={}}
		predict(specials, counts, buttons or {})
		for _, cr in ipairs(specials.crafts) do
			if cr.item == id then return cr end
		end
	end
	assert(not match(1000, {item_radiance=1}))
	assert(match(3000, {item_dc_vambrace=1,item_reaver=1})=="item_dc_apex")
	local apex, vam = "item_dc_apex", "item_dc_vambrace"
	for _, stat in ipairs({"item_reaver","item_mystic_staff","item_eagle"}) do
		local counts = {[vam]=1,[stat]=1}
		local id, parts = match(3000, counts)
		assert(id == apex and #parts == 2 and parts[1] ~= parts[2] and counts[parts[1]] and counts[parts[2]])
		local cr = assert(craft(apex, counts))
		assert(cr.synthetic and cr.cost == 3000 and cr.consumed[1] == vam and cr.consumed[2] == stat)
		local named = assert(craft(apex, counts, {{hint_item=apex,price=3000}}))
		assert(not named.synthetic and named.consumed[2] == stat)
		assert(shop.paid_toward(apex, counts) == 4800 and counts[stat] == 1)
		local forecast = shop.plan_six({round=4,edges={}}, {counts=counts}, {}, 3000)
		assert(forecast.by[apex].cost == 3000 and forecast.path[stat] == forecast.by[apex])
		if stat ~= "item_reaver" then assert(not forecast.path.item_reaver) end
		assert(shop.pair_upgrade_info(stat, {[vam]=1}) == apex)
		assert(shop.is_part_of(stat, apex, 1, counts))
		assert(shop.has_pending_upgrades({counts=counts}))
	end
	local all = {[vam]=1,item_reaver=1,item_mystic_staff=1,item_eagle=1}
	assert(shop.recipe_parts(apex, all)[2] == "item_reaver")
	assert(shop.recipe_parts(apex, all, "item_eagle")[2] == "item_eagle")
	assert(shop.recipe_parts(apex, {item_dc_vambrace=1}, "item_mystic_staff")[2] == "item_mystic_staff")
	assert(shop.recipe_parts(apex, all, "item_dc_vambrace")[2] == "item_reaver")
	assert(shop.recipe_parts(apex, {item_mystic_staff=1}, "item_eagle")[2] == "item_mystic_staff")
	for _, part in ipairs({"item_bracer","item_null_talisman","item_wraith_band"}) do
		local pair = {[part]=2}
		local cr = assert(craft(vam, pair))
		assert(cr.consumed[1] == part and cr.consumed[2] == part and shop.paid_toward(vam, pair) == 1010)
	end
	local mixed = {item_null_talisman=1,item_wraith_band=1}
	assert(shop.recipe_parts(vam, mixed, "item_wraith_band")[1] == "item_wraith_band")
	assert(shop.recipe_parts(vam, {item_bracer=1,item_null_talisman=1})[1] == "item_bracer")
	assert(not craft(vam, mixed) and match(990, mixed) ~= vam and shop.paid_toward(vam, mixed) == 505)
	assert(#craft(vam, mixed, {{hint_item=vam,price=990}}).consumed == 1)
	mixed.item_wraith_band = 2
	assert(shop.recipe_parts(vam, mixed, "item_null_talisman")[1] == "item_wraith_band")
	assert(shop.paid_toward(apex, {item_null_talisman=2,item_eagle=1}) == 3810)
	for _, part in ipairs({"item_belt_of_strength","item_robe","item_boots_of_elves"}) do
		local counts = {item_boots=1,item_gloves=1,[part]=1}
		assert(craft("item_power_treads", counts).consumed[3] == part)
	end
	for id, d in pairs(values) do
		if d.offer_only then
			local counts = {}
			for _, part in ipairs(d.parts) do
				if not part:find("^item_recipe_") then counts[part] = 1 end
			end
			assert(not craft(id, counts) and match(values[d.parts[#d.parts]].c, counts) ~= id)
		end
	end
	assert(B.owned_boot_branch({item_dc_mistwoods_striders=1}) == "t3_done")
end
print("port_adaptive ok, 117 routes, 31 heroes")
