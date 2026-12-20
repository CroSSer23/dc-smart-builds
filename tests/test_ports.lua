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

do
	local items = run(cut('__loaders["assets.dc_item_ids"]', '__loaders["assets.dc_hero_plan"]') ..
		'return __loaders["assets.dc_item_ids"]()', {__loaders={}})
	assert(items.item_dark_carnival_affix_mars_arena_of_blood_dc_duration == 13375)
	assert(items.item_dark_carnival_affix_relic_wizards_staff_health_restoration_pct == 13329)
	for _, id in ipairs({13375,13329}) do
		local n = 0
		for _, v in pairs(items) do if v == id then n = n+1 end end
		assert(n == 1)
	end
	local function track(ids)
		local env = {M={load=yes, save=yes, souvenirs={}, pending_souvenirs={}},
			__require=function() return ids end, Log={Write=yes}}
		run(cut("local SV_VALID", "local function relic_counts") ..
			cut("local function clean_souvenir_key", "function M.commit_pending_souvenirs"),env)
		return env.M
	end
	local m = track(items)
	assert(m.mark_pending_souvenir("modifier_item_dark_carnival_relic_tailwind_stack"))
	assert(m.pending_souvenirs.tailwind and not m.mark_pending_souvenir("tailwind"))
	assert(not m.mark_pending_souvenir("internal_unknown"))
	assert(track({}).mark_pending_souvenir("fallback"))
end

do
	local roles = {axe="TANK_AURA", dazzle="SUPPORT_HEAL", sniper="CARRY_BOSS"}
	local env = {TEAM={BOT_TIER_BONUS={},hero_primary_role=function(n) return roles[n] end,role_score=function() return 0 end}}
	local select_hero = run(cut("local function role_ranked_order", "local function try_pick") ..
		"return function(order,picked_names,mode,d5)\n" .. cut('local mode_tag = "list"', "local detail, locked") ..
		"return order[1],mode_tag end",env)
	local order = {"sniper","dazzle","axe"}
	assert(select_hero(order,{},2)=="axe")
	assert(select_hero(order,{"axe"},2)=="dazzle")
	assert(select_hero(order,{},2,true)=="sniper")
	assert(select_hero(order,{},1)=="sniper")
	assert(select_hero({"sniper"},{},2)=="sniper")
end

print("catalog, souvenirs and role selection OK")

do
	local inventory = {"helm","stone"}
	local env = {B={}, buyer={gold=1200}, Heroes={GetLocal=yes}, Entities={Contains=yes},
		Ability={GetName=function(x) return x end}, Entity={GetIndex=function(x) return #x end},
		NPC={GetItemByIndex=function(_,slot) return inventory[slot+1] end}}
	local B, buyer = env.B, env.buyer
	B.count_owned=function(name) return name == inventory[1] and 1 or 0 end
	run(cut("function B.craft_signature()", "local function auto_buy()"),env)
	local receipt = B.purchase_receipt
	local ce = {sent=0, item="plate", before=0, price=200}
	buyer.craft_expect=ce
	assert(receipt(.3,1000)=="wait" and receipt(1.61,1000)=="unverified")
	assert(receipt(.94,1200)=="wait" and receipt(.96,1200)=="retry")
	inventory[1]="plate"
	assert(receipt(.1,1000)=="delivered" and receipt(.8,1200)=="wait" and receipt(1.61,1200)=="delivered")
	env.Entities.Contains=no
	assert(B.craft_signature()==nil)
	env.Entities.Contains=yes
	ce.unknown, ce.sig, ce.price=true, B.craft_signature(), 0
	inventory[1], inventory[2]=inventory[2], inventory[1]
	assert(receipt(1,1200)=="retry")
	inventory[1]="new"
	assert(receipt(.1,1200)=="delivered")
	buyer.craft_expect=nil
	buyer.active={item="finish",before_count=0,receipt={sent=0,item="new",before=0}}
	assert(receipt(.97,1200)=="wait" and receipt(1.4,1200)=="delivered" and not buyer.active.receipt)
	run(cut("function B.can_start_part", "function B.pick_partial_craft"),env)
	B.is_raw_component=yes
	B.part_priority=function() return 1 end
	local o, pt = {item="gear",pinned=true}, {price=330,item="gem"}
	assert(not B.can_start_part(o,pt,0,5,6,3,600,2600,"gear",false))
	assert(B.can_start_part(o,pt,1,5,6,3,600,2600,"gear",false))
	assert(B.can_start_part(o,pt,0,3,6,3,1000,2600,"gear",false))
end

do
	local env={B={affix_name=function(aug) return aug and aug.ability end}}
	run(cut("function B.socket_score", "local function socket_advice"),env)
	local s={{index=0,empty=true},{index=1,empty=true},{index=2,empty=true}}
	local adj, all={ability="item_dark_carnival_affix_support_adjacent"},{ability="item_dark_carnival_affix_support_all"}
	local score=env.B.socket_score
	assert(not score(500,adj,{s[1]},s[1]) and not score(500,all,{s[1]},s[1]))
	assert(score(500,adj,s,s[2])>score(500,adj,s,s[1]))
	assert(score(500,all,s,s[2])>score(500,all,{s[1],s[2]},s[2]))
	assert(score(500,{},s,s[1])>score(500,{},s,s[2]))
	s[2].ability,s[2].empty=adj.ability,false
	assert(score(500,{},s,s[1])>500)
end

print("craft receipts, component starts and amplifier locations OK")
