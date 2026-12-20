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
