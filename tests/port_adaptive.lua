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
	cut("function B.bp_slots(","function B.strict_allows(") ..
	cut("function B.strat_can_drain(","function B.strat_unsupported(") ..
	cut("function B.strategy_veto(","function B.strategy_bonus("),env)

B.kunkka_sabre, B.is_part_of, B.is_wrong_boot_sibling, B.strat_unsupported = no,no,no,no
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
print("port_adaptive ok")
