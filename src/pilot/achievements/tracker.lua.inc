__loaders["assets.dc_ach"] = function()
local JSON = __require("assets.JSON")

local M = {
	souvenirs = {},
	pending_souvenirs = {},
	relics = {},
	diff5_heroes = {},
	pending_diff5 = {},
	collection_recent = {},
	gc_actions = {},
	mode_souvenirs = false,
	mode_relics = false,
	mode_diff5 = false,
	mode_diff5_autobuy = false,
	first_boss_cleared = false,
}

M.DIFF5_HERO_ORDER = {
	"arc_warden", "axe", "bex", "crystal_maiden", "dark_seer", "dawnbreaker", "dazzle",
	"gyrocopter", "hoodwink", "invoker", "keeper_of_the_light", "kez", "kunkka", "largo",
	"legion_commander", "lina", "marci", "mars", "mirana", "muerta", "oracle",
	"snapfire", "sniper", "spirit_breaker", "techies", "shredder", "troll_warlord",
	"ursa", "venomancer", "void_spirit", "windrunner",
}

local CACHE_DIR = Engine.GetCheatDirectory():gsub("[\\/]$", "") .. "\\assets\\data\\"
local LEGACY_CACHE_FILE = CACHE_DIR .. "dc_ach_cache.json"
local IMPORT_FILE = CACHE_DIR .. "dc_ach_legacy_import.json"
local account, account_epoch, next_account_check = nil, 0, 0
local cache_writable = false
local last_tip_times, seen_inactive_tips = {}, {}
local scanned_inactive_panels = setmetatable({}, {__mode = "k"})

local function current_account()
	if not (GC and GC.GetSteamID) then return nil end
	local ok, raw = pcall(GC.GetSteamID)
	if not ok or not (type(raw) == "string" and raw:match("^%d+$") or math.type(raw) == "integer") then return nil end
	local steam = tonumber(raw)
	if math.type(steam) ~= "integer" then return nil end
	if steam > 76561197960265728 and steam <= 76561202255233023 then return steam - 76561197960265728 end
end

local function cache_file(id)
	return CACHE_DIR .. "dc_ach_cache_" .. id .. ".json"
end

local CYR_UP_TO_LO = {
	["А"]="а",["Б"]="б",["В"]="в",["Г"]="г",["Д"]="д",["Е"]="е",["Ё"]="ё",["Ж"]="ж",["З"]="з",["И"]="и",["Й"]="й",
	["К"]="к",["Л"]="л",["М"]="м",["Н"]="н",["О"]="о",["П"]="п",["Р"]="р",["С"]="с",["Т"]="т",["У"]="у",["Ф"]="ф",
	["Х"]="х",["Ц"]="ц",["Ч"]="ч",["Ш"]="ш",["Щ"]="щ",["Ъ"]="ъ",["Ы"]="ы",["Ь"]="ь",["Э"]="э",["Ю"]="ю",["Я"]="я",
}
local function utf8_lower(s)
	if type(s) ~= "string" or s == "" then return "" end
	local out = s:gsub("[A-Z]", function(c) return string.char(c:byte() + 32) end):gsub("[\xD0\xD1][\x80-\xBF]", function(ch) return CYR_UP_TO_LO[ch] or ch end)
	return out
end
M.utf8_lower = utf8_lower

M.RELIC_ITEMS = {
	item_dc_apex = true,
	item_dc_arcanists_armor = true,
	item_dc_ballista = true,
	item_dc_bandits_arbalest = true,
	item_dc_bronze_legion_gauntlets = true,
	item_dc_cluster_bomb = true,
	item_dc_conjurers_catalyst = true,
	item_dc_crusaders_sabatons = true,
	item_dc_demolitionists_boots = true,
	item_dc_devils_will = true,
	item_dc_divine_regalia = true,
	item_dc_elven_tunic = true,
	item_dc_enchanted_quiver = true,
	item_dc_explosive_spring = true,
	item_dc_fairy_trinket = true,
	item_dc_force_boots = true,
	item_dc_giants_ring = true,
	item_dc_grove_bow = true,
	item_dc_havoc_hammer = true,
	item_dc_imp_claw = true,
	item_dc_ironwood_tree = true,
	item_dc_keen_optic = true,
	item_dc_khanda = true,
	item_dc_minotaur_horn = true,
	item_dc_mistwoods_striders = true,
	item_dc_ofrenda = true,
	item_dc_ogre_seal_totem = true,
	item_dc_paladin_sword = true,
	item_dc_penta_edged_sword = true,
	item_dc_princes_knife = true,
	item_dc_pyrebrand = true,
	item_dc_quickening_charm = true,
	item_dc_spell_prism = true,
	item_dc_stygian_desolator = true,
	item_dc_telescope = true,
	item_dc_tesla_coil = true,
	item_dc_timeless_relic = true,
	item_dc_tomokan_ballista = true,
	item_dc_trickster_cloak = true,
	item_dc_trident = true,
	item_dc_vambrace = true,
	item_dc_vermillion_robe = true,
	item_dc_vindicators_axe = true,
	item_hydras_breath = true,
	item_necronomicon_4 = true,
	item_ristuls_devotion = true,
	item_slippers_of_the_abyss = true,
	item_specialists_array = true,
	item_treads_of_ermacor = true,
	item_wand_of_the_brine = true,
	item_watchers_gaze = true,
}

M.ACH_RELICS = {
	item_wand_of_the_brine = true, item_dc_paladin_sword = true, item_dc_spell_prism = true, item_dc_timeless_relic = true,
	item_dc_elven_tunic = true, item_watchers_gaze = true, item_treads_of_ermacor = true, item_dc_vambrace = true,
	item_slippers_of_the_abyss = true, item_necronomicon_4 = true, item_dc_penta_edged_sword = true, item_dc_trickster_cloak = true,
	item_dc_havoc_hammer = true, item_dc_telescope = true, item_dc_ballista = true, item_dc_giants_ring = true,
	item_dc_minotaur_horn = true, item_dc_force_boots = true, item_dc_khanda = true, item_dc_princes_knife = true,
	item_dc_trident = true, item_dc_devils_will = true, item_dc_apex = true, item_dc_arcanists_armor = true,
	item_dc_vindicators_axe = true, item_dc_vermillion_robe = true,
}

local SV_VALID
local function sv_valid()
	if not SV_VALID then
		SV_VALID = {}
		local ok, ids = pcall(__require, "assets.dc_item_ids")
		if ok and type(ids) == "table" then
			for name in pairs(ids) do
				local k = name:match("^item_dark_carnival_relic_([%w_]+)$")
				if k then SV_VALID[k] = true end
			end
		end
	end
	return SV_VALID
end

local function sv_base(k)
	if type(k) ~= "string" or k == "" or k:match("^gc_%d+$") then return k end
	local valid = sv_valid()
	if valid[k] then return k end
	local best
	for v in pairs(valid) do
		if #v < #k and k:sub(1, #v + 1) == v .. "_" and (not best or #v > #best) then best = v end
	end
	return best or k
end

local function relic_counts(k)
	return type(k) == "string" and (M.ACH_RELICS[k] == true or k:match("^gc_%d+$") ~= nil)
end

local TEX_TO_RELIC = {}
for item_name in pairs(M.RELIC_ITEMS) do
	local short = item_name:gsub("^item_", "")
	TEX_TO_RELIC[short] = item_name
	local no_dc = short:gsub("^dc_", "")
	if not TEX_TO_RELIC[no_dc] then TEX_TO_RELIC[no_dc] = item_name end
end

local function texture_stem(src)
	local stem = src:match("([^/]+)%.png$") or src:match("([^/]+)%.vtex_c$") or src:match("([^/]+)%.vtex$")
	if stem then return (stem:gsub("_png$", ""):gsub("^item_", "")) end
end

local function read_file(path)
	local f = io.open(path, "rb")
	if not f then return nil end
	local s = f:read("a")
	f:close()
	return s
end

local function write_file(path, text)
	local f = io.open(path, "wb")
	if not f then return false end
	local written = f:write(text)
	local closed = f:close()
	return written ~= nil and closed ~= nil
end

