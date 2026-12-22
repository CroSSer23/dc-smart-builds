local f = assert(io.open(assert(arg[1]), "rb"))
local src = f:read("a"):gsub("\r\n", "\n")
f:close()
local function cut(a, b)
	local i = assert(src:find(a, 1, true), a)
	local j = assert(src:find(b, i + #a, true), b)
	return src:sub(i, j - 1)
end
local ids = {}
assert(load(cut('__loaders["assets.dc_item_ids"]', '__loaders["assets.dc_hero_plan"]'), "ids", "t", {__loaders = ids, pairs = pairs, ipairs = ipairs}))()
ids = ids["assets.dc_item_ids"]()

local function module()
	local code = src:sub((assert(src:find('__loaders["assets.dc_ach"] = function()', 1, true))))
	local stop = assert(code:find("\nreturn M\nend\n", 1, true))
	code = code:sub(1, stop) .. "M.apply_rows = apply_tip_rows\nreturn M\nend\n"
	local loaders, saved = {}, {}
	local json = {encode = function(_, t) saved.t = t return "x" end, decode = function() return nil end}
	local env = setmetatable({__loaders = loaders, Engine = {GetCheatDirectory = function() return "C:\\none" end}, Log = {Write = function() end},
		io = {open = function() return nil end}, GC = {GetSteamID = function() return "76561198000000000" end},
		os = {clock = function() return 1 end, time = function() return 1 end},
		__require = function(n) if n == "assets.JSON" then return json elseif n == "assets.dc_item_ids" then return ids end error(n) end}, {__index = _G})
	assert(load(code, "ach", "t", env))()
	return loaders["assets.dc_ach"]()
end

local OFFICIAL = {"item_dc_apex", "item_dc_arcanists_armor", "item_dc_ballista", "item_dc_devils_will", "item_dc_elven_tunic", "item_dc_force_boots",
	"item_dc_giants_ring", "item_dc_havoc_hammer", "item_dc_khanda", "item_dc_minotaur_horn", "item_dc_paladin_sword", "item_dc_penta_edged_sword",
	"item_dc_princes_knife", "item_dc_spell_prism", "item_dc_telescope", "item_dc_timeless_relic", "item_dc_trickster_cloak", "item_dc_trident",
	"item_dc_vambrace", "item_dc_vermillion_robe", "item_dc_vindicators_axe", "item_necronomicon_4", "item_slippers_of_the_abyss",
	"item_treads_of_ermacor", "item_wand_of_the_brine", "item_watchers_gaze"}
local function relics(M, own, by_image)
	local rows = {}
	for i, n in ipairs(OFFICIAL) do
		local cls = i <= own and "Completed" or "Locked"
		rows[i] = by_image and ("Image||||" .. cls .. "|src=file://{images}/items/" .. n:gsub("^item_", "") .. "_png.vtex")
			or ("DOTAItemImage||" .. n .. "||" .. cls .. "|src=")
	end
	M.apply_rows(table.concat(rows, "\n"), {}, "Создайте 22 разные реликвии", own .. " / 22", true)
	return select(2, M.counts())
end

local M = module()
for _, n in ipairs(OFFICIAL) do assert(M.ACH_RELICS[n] and M.is_relic(n), "not recognised: " .. n) end
for _, img in ipairs({false, true}) do
	for _, own in ipairs({1, 8, 18, 22}) do
		M = module()
		assert(relics(M, own, img) == own, "own " .. own)
		local n = 0
		for _ in pairs(M.relics) do n = n + 1 end
		assert(n == own, "recognised " .. n .. " of " .. own)
	end
end

M = module()
M.mode_relics = true
relics(M, 21)
assert(not M.relics_done() and M.is_target_relic("item_watchers_gaze") and not M.is_target_relic("item_dc_apex"))
M.mark_relic("item_watchers_gaze")
assert(M.relics_done() and not M.is_target_relic("item_treads_of_ermacor"), "still hunts after 22 of 22")

M = module()
M.relics.item_watchers_gaze = true
assert(relics(M, 8) == 8 and not M.relics.item_watchers_gaze, "a wrong relic mark stays")

local keys = {}
for name in pairs(ids) do
	local k = name:match("^item_dark_carnival_relic_([%w_]+)$")
	if k then keys[#keys + 1] = k end
end
table.sort(keys)
assert(#keys >= 184)
local function souvenirs(M, own, broken, stale)
	local rows = {}
	for i = 1, 184 do
		local cls = (i <= own and not broken) and "Completed" or "Locked"
		rows[i] = "DOTAAbilityImage|||item_dark_carnival_relic_" .. (i == 1 and "unknown_new_one" or keys[i]) .. "|" .. cls .. "|src="
	end
	rows[#rows + 1] = "Image||||" .. "Locked" .. "|src=file://{images}/lock_icon_png.vtex"
	rows[#rows + 1] = "Image||||Locked|src="
	M.apply_rows(table.concat(rows, "\n"), {}, "Соберите все сувениры", own .. " / 184", not stale)
end
M = module()
for i = 1, 91 do M.souvenirs[keys[i]] = true end
souvenirs(M, 87)
assert(M.has_souvenir(keys[87]) and not M.has_souvenir(keys[88]) and not M.has_souvenir(keys[91]), "souvenirs the game does not count stay marked")
assert(M.counts() == 87)
M = module()
for i = 1, 88 do M.souvenirs[keys[i]] = true end
souvenirs(M, 87, false, true)
assert(M.has_souvenir(keys[88]), "an old hidden tooltip removed a fresh souvenir")
M = module()
for i = 1, 91 do M.souvenirs[keys[i]] = true end
souvenirs(M, 87, true)
assert(M.has_souvenir(keys[50]) and M.has_souvenir(keys[90]), "an unreadable tooltip wiped the marks")

local pr = {ACH = {collection_recent = {}, has_souvenir = function() return true end, has_relic = function() return false end}}
local code = cut("local function collection_order(", "\n\ttable.sort(rank") .. "\nreturn rank\nend\nreturn collection_order"
local done = false
pr.ACH.relics_done = function() return done end
pr.COLLECTION_SOUVENIRS, pr.fit_for, pr.souvenir_unlocked = {}, function() return {a = 4, b = 12} end, function() return true end
local order = assert(load(code, "order", "t", setmetatable(pr, {__index = _G})))()
assert(order({"axe"}, 6)[1].relics == 2)
done = true
assert(order({"axe"}, 6)[1].relics == 0, "hero pick still chases relics")
print("achievement scan OK")
