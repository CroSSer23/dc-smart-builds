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
	gc_meta = {},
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

local function j_encode(tbl)
	if not (JSON and JSON.encode) then return nil end
	local ok, res = pcall(JSON.encode, JSON, tbl)
	if ok and type(res) == "string" then return res end
	local ok2, res2 = pcall(JSON.encode, tbl)
	return ok2 and type(res2) == "string" and res2 or nil
end

local function j_decode(str)
	if not (JSON and JSON.decode and type(str) == "string" and str ~= "") then return nil end
	local ok, res = pcall(JSON.decode, JSON, str)
	if ok and type(res) == "table" then return res end
	local ok2, res2 = pcall(JSON.decode, str)
	return ok2 and type(res2) == "table" and res2 or nil
end

local obsolete_relic = {item_consecrated_wraps=true, item_dc_boots_of_bearing=true, item_dc_tranquil_boots=true}
local function merge_legacy(target, data)
	local found = false
	for _, name in ipairs({"souvenirs", "relics", "diff5_heroes", "gc_actions"}) do
		if type(data[name]) == "table" then
			for k, v in pairs(data[name]) do
				local valid = type(k) == "string" and k:match("^[a-z0-9_]+$") and v == true
				if name == "gc_actions" then
					local id = type(k) == "string" and k:match("^%d+$") and tonumber(k)
					valid = id and id > 0 and id <= 0xffffffff and type(v) == "number" and math.tointeger(v) and v > 0 and v <= 0xffffffff
				elseif name == "relics" and obsolete_relic[k] then
					valid = false
				end
				if valid then
					if target[name][k] == nil then target[name][k] = v end
					found = true
				end
			end
		end
	end
	return found
end

function M.save()
	if not cache_writable or not account or current_account() ~= account then return end
	local payload = j_encode({
		account_id = account,
		souvenirs = M.souvenirs,
		relics = M.relics,
		diff5_heroes = M.diff5_heroes,
		gc_actions = M.gc_actions,
		gc_synced = M.gc_synced == true or nil,
		pending_diff5 = M.pending_diff5,
		collection_recent = M.collection_recent,
		panel_sv = M.panel_sv,
		updated_at = os.time(),
	})
	if not payload then return end
	local path = cache_file(account)
	local temp = path .. ".tmp"
	if not (os.rename and os.remove) then
		write_file(path, payload)
	elseif write_file(temp, payload) then
		os.remove(path)
		if not os.rename(temp, path) then write_file(path, payload) end
	end
end

function M.load(force)
	local t = os.clock()
	if not force and t < next_account_check then return account, account_epoch end
	next_account_check = t + 1
	local id = current_account()
	if id == nil and account ~= nil then
		M._nil_since = M._nil_since or t
		if t - M._nil_since < 5 then return account, account_epoch end
	else
		M._nil_since = nil
	end
	if id == account then return account, account_epoch end
	account, account_epoch = id, account_epoch + 1
	M.souvenirs, M.relics, M.diff5_heroes, M.gc_actions = {}, {}, {}, {}
	M.pending_souvenirs, M.first_boss_cleared, M.gc_meta, M.gc_synced = {}, false, {}, false
	M.pending_diff5, M.collection_recent = {}, {}
	last_tip_times, seen_inactive_tips = {}, {}
	scanned_inactive_panels = setmetatable({}, {__mode = "k"})
	if not id then return nil, account_epoch end
	local raw = read_file(cache_file(id)) or read_file(cache_file(id) .. ".tmp")
	local data = j_decode(raw or read_file(LEGACY_CACHE_FILE))
	cache_writable = not raw or data == nil or tonumber(data.account_id) == id
	local migrate = false
	if data and tonumber(data.account_id) == id then
		if type(data.souvenirs) == "table" then M.souvenirs = data.souvenirs end
		if type(data.diff5_heroes) == "table" then M.diff5_heroes = data.diff5_heroes end
		if type(data.gc_actions) == "table" then M.gc_actions = data.gc_actions end
		if type(data.relics) == "table" then M.relics = data.relics end
		if type(data.pending_diff5) == "table" then
			local now_t = os.time()
			for h, stamp in pairs(data.pending_diff5) do
				local age = type(h) == "string" and now_t - (tonumber(stamp) or 0) or -1
				if age >= 0 and age <= 1800 then
					M.pending_diff5[h], M.diff5_heroes[h] = tonumber(stamp), true
				end
			end
		end
		if type(data.collection_recent) == "table" then
			for i = 1, math.min(31, #data.collection_recent) do
				local h = data.collection_recent[i]
				if type(h) == "string" and h:match("^[%a_]+$") then M.collection_recent[#M.collection_recent + 1] = h end
			end
		end
		M.gc_synced = data.gc_synced == true
		M.panel_sv = math.tointeger(tonumber(data.panel_sv))
		migrate = not raw
		local norm = {}
		for k, v in pairs(M.souvenirs) do
			if v then
				local b = sv_base(k)
				if b ~= k then migrate = true end
				if type(b) == "string" and (b:match("^gc_%d+$") or sv_valid()[b] or next(sv_valid()) == nil) then
					norm[b] = true
				else
					migrate = true
				end
			end
		end
		M.souvenirs = norm
		for k in pairs(M.relics) do
			if not relic_counts(k) then M.relics[k], migrate = nil, true end
		end
		for bad in pairs(obsolete_relic) do
			if M.relics[bad] then M.relics[bad], migrate = nil, true end
		end
	end
	if not raw and data and data.account_id == nil and not read_file(IMPORT_FILE) then M.import_legacy(id) end
	local imported = j_decode(read_file(IMPORT_FILE))
	if imported and imported.account_id == id and not M.gc_synced then merge_legacy(M, imported) end
	if migrate then M.save() end
	return account, account_epoch
end

function M.import_legacy(labelled_account)
	local id = M.load(true)
	if not id or id ~= labelled_account then return "account" end
	if read_file(IMPORT_FILE) then return "claimed" end
	local data = j_decode(read_file(LEGACY_CACHE_FILE))
	if not data or data.account_id ~= nil then return "empty" end
	local imported = {account_id=id, souvenirs={}, relics={}, diff5_heroes={}, gc_actions={}}
	if not merge_legacy(imported, data) then return "empty" end
	local payload = j_encode(imported)
	local temp = IMPORT_FILE .. "." .. id .. ".tmp"
	if not payload or not os.rename or not write_file(temp, payload) then return "failed" end
	if current_account() ~= id or not os.rename(temp, IMPORT_FILE) then
		if os.remove then os.remove(temp) end
		return read_file(IMPORT_FILE) and "claimed" or "failed"
	end
	merge_legacy(M, imported)
	M.save()
	return "imported"
end

M.load()

local function tbl_count(t)
	local n = 0
	for _, v in pairs(t) do
		if v then n = n + 1 end
	end
	return n
end

function M.counts()
	M.load()
	local sv, rl = {}, 0
	for k, v in pairs(M.souvenirs) do if v then sv[sv_base(k)] = true end end
	for k, v in pairs(M.relics) do if v and relic_counts(k) then rl = rl + 1 end end
	local svn = tbl_count(sv)
	if M.panel_sv and svn > M.panel_sv then svn = M.panel_sv end
	return svn, rl, tbl_count(M.diff5_heroes), tbl_count(M.pending_souvenirs)
end

function M.souvenir_mode() return M.mode_souvenirs == true end
function M.relic_mode() return M.mode_relics == true end
function M.diff5_mode() return M.mode_diff5 == true end

local function clean_souvenir_key(key)
	if not key or key == "" then return "" end
	local k = tostring(key)
		:gsub("^modifier_item_dark_carnival_relic_", "")
		:gsub("^modifier_dark_carnival_relic_", "")
		:gsub("^item_dark_carnival_relic_", "")
		:gsub("^dark_carnival_relic_", "")
	return sv_base(k)
end

function M.has_souvenir(key)
	M.load()
	local k = clean_souvenir_key(key)
	if k == "" then return false end
	return M.souvenirs[k] == true or M.pending_souvenirs[k] == true
end

function M.mark_pending_souvenir(key)
	M.load()
	local k = clean_souvenir_key(key)
	if k == "" or M.souvenirs[k] or M.pending_souvenirs[k] then return false end
	if M.first_boss_cleared then
		M.souvenirs[k] = true
		M.save()
		Log.Write("[DC-Ach] Зачтён сувенир (после 1-го босса): " .. k)
	else
		M.pending_souvenirs[k] = true
		Log.Write("[DC-Ach] Подобран сувенир (ждёт 1-го босса): " .. k)
	end
	return true
end

function M.commit_pending_souvenirs()
	M.load()
	M.first_boss_cleared = true
	local added = 0
	for k, v in pairs(M.pending_souvenirs) do
		if v and not M.souvenirs[k] then
			M.souvenirs[k] = true
			added = added + 1
		end
	end
	M.pending_souvenirs = {}
	if added > 0 then
		M.save()
		Log.Write(string.format("[DC-Ach] После босса зачтено сувениров: +%d (всего %d)", added, tbl_count(M.souvenirs)))
	end
end

function M.reset_run()
	M.pending_souvenirs = {}
	M.first_boss_cleared = false
end

function M.is_relic(item_name)
	return item_name ~= nil and M.RELIC_ITEMS[item_name] == true
end

function M.has_relic(item_name)
	M.load()
	return item_name ~= nil and M.relics[item_name] == true
end

function M.is_target_relic(item_name)
	return M.mode_relics == true and M.ACH_RELICS[item_name] == true and not M.has_relic(item_name)
end

function M.mark_relic(item_name)
	M.load()
	if not item_name or not M.ACH_RELICS[item_name] or M.relics[item_name] then return false end
	M.relics[item_name] = true
	M.save()
	Log.Write("[DC-Ach] Зачтена реликвия: " .. item_name .. string.format(" (всего %d/22)", tbl_count(M.relics)))
	return true
end

local function diff5_key(hero_short)
	return (tostring(hero_short):gsub("^npc_dota_hero_", ""))
end

function M.has_diff5(hero_short)
	M.load()
	if not hero_short then return false end
	local h = diff5_key(hero_short)
	return M.diff5_heroes[h] == true
end

function M.parse_lobby_outcome(raw_or_tbl)
	local tbl = type(raw_or_tbl) == "table" and raw_or_tbl or (type(raw_or_tbl) == "string" and j_decode(raw_or_tbl) or nil)
	local mo, mid = nil, ""
	if tbl then
		mo = tbl.match_outcome
		if tbl.match_id and tostring(tbl.match_id) ~= "0" then mid = tostring(tbl.match_id) end
	elseif type(raw_or_tbl) == "string" then
		mo = raw_or_tbl:match('"match_outcome"%s*:%s*"([^"]+)"') or tonumber(raw_or_tbl:match('"match_outcome"%s*:%s*(%d+)'))
		mid = raw_or_tbl:match('"match_id"%s*:%s*"?(%d+)"?') or ""
	end
	local out = nil
	mo = tonumber(mo) or mo
	if mo == 2 or (type(mo) == "string" and mo:find("RadVictory", 1, true)) then
		out = "win"
	elseif mo == 3 or (type(mo) == "string" and mo:find("DireVictory", 1, true)) then
		out = "loss"
	end
	return out, mid
end

function M.mark_diff5(hero_short)
	M.load()
	if not hero_short then return false end
	local h = diff5_key(hero_short)
	if h == "" or M.diff5_heroes[h] then return false end
	M.diff5_heroes[h] = true
	M.pending_diff5[h] = os.time()
	M.save()
	Log.Write("[DC-Ach] Зачтён герой для 5+ сложности: " .. h .. string.format(" (всего %d/31)", tbl_count(M.diff5_heroes)))
	return true
end

local ok_stats, stats_pb = pcall(__require, "protobuf")
local stats_name = "CMsgClientToGCDarkCarnivalGetPlayerStats"
local pending_stats, last_request
local antiques = {
	[940] = "item_wand_of_the_brine",
	[12299] = "item_dc_paladin_sword",
	[12305] = "item_dc_spell_prism",
	[12307] = "item_dc_timeless_relic",
	[12311] = "item_dc_elven_tunic",
	[12322] = "item_watchers_gaze",
	[12326] = "item_treads_of_ermacor",
	[12328] = "item_dc_vambrace",
	[12330] = "item_slippers_of_the_abyss",
	[12335] = "item_necronomicon_4",
	[12340] = "item_dc_penta_edged_sword",
	[12342] = "item_dc_trickster_cloak",
	[12344] = "item_dc_havoc_hammer",
	[12348] = "item_dc_telescope",
	[12354] = "item_dc_ballista",
	[12356] = "item_dc_giants_ring",
	[12657] = "item_dc_minotaur_horn",
	[12709] = "item_dc_force_boots",
	[12724] = "item_dc_khanda",
	[12761] = "item_dc_princes_knife",
	[13244] = "item_dc_trident",
	[13404] = "item_dc_devils_will",
	[13450] = "item_dc_apex",
	[13452] = "item_dc_arcanists_armor",
	[13454] = "item_dc_vindicators_axe",
	[13456] = "item_dc_vermillion_robe",
}
local souvenirs = {}
for name, id in pairs(__require("assets.dc_item_ids")) do
	if name:match("^item_dark_carnival_relic_") then
		souvenirs[id] = clean_souvenir_key(name)
	elseif M.RELIC_ITEMS[name] and not antiques[id] then
		antiques[id] = name
	end
end

local function stats_ready()
	return ok_stats and stats_pb and stats_pb.decodeToJSON and GC and GC.SendMessage
end

local function request_stats()
	if not stats_ready() then return false end
	local t = os.time()
	if last_request and t >= last_request and t - last_request < 10 then return false end
	local owner, epoch = M.load(true)
	if not owner then return false end
	local req
	if stats_pb.encode then
		req = stats_pb.encode(stats_name, {})
	elseif stats_pb.encodeFromJSON then
		req = stats_pb.encodeFromJSON(stats_name, "{}")
	end
	if type(req) ~= "table" or not req.binary then
		if not M.gc_req_logged then M.gc_req_logged = true Log.Write("[DC-Ach] GC stats: encode failed") end
		return false
	end
	last_request = t
	pending_stats = {owner = owner, epoch = epoch, sent = t}
	return GC.SendMessage(req.binary, 9143, req.size) ~= false
end

local gc_fail_logged = false
function M.request_gc_sync()
	local previous = pending_stats
	local ok, sent = pcall(request_stats)
	if ok and sent then return true end
	if not gc_fail_logged and not stats_ready() then
		gc_fail_logged = true
		Log.Write("[DC-Ach] GC stats unavailable: protobuf=" .. tostring(ok_stats and stats_pb ~= nil) .. " GC.SendMessage=" .. tostring(GC ~= nil and GC.SendMessage ~= nil))
	end
	if pending_stats ~= previous then pending_stats = nil end
	return false
end

local function collect_ids(rows, keys, additions)
	if rows == nil then return true end
	if type(rows) ~= "table" then return false end
	local n = 0
	for i, raw in pairs(rows) do
		local id = math.tointeger(tonumber(raw))
		if math.type(i) ~= "integer" or i < 1 or i > #rows or not id or id <= 0 then return false end
		n = n + 1
		additions[keys[id] or ("gc_" .. id)] = true
	end
	return n == #rows
end

function M.receive_gc_stats(msg)
	local request = pending_stats
	if not request or not msg or tonumber(msg.msg_type) ~= 9144 then return end
	local age = os.time() - request.sent
	if age < 0 or age > 8 then pending_stats = nil return end
	if not msg.binary_buffer_recv or type(msg.size) ~= "number" or msg.size <= 0 then return end
	local owner, epoch = M.load(true)
	if owner ~= request.owner or epoch ~= request.epoch then pending_stats = nil return end
	local data = j_decode(stats_pb.decodeToJSON(stats_name .. "Response", msg.binary_buffer_recv, msg.size))
	if not data or not (data.collected_souvenir_ids or data.collected_antique_ids) then Log.Write("[DC-Ach] GC stats reply unreadable, size " .. tostring(msg.size)) end
	if not data or (data.account_id ~= nil and tonumber(data.account_id) ~= owner) then return end
	if data.result ~= nil and tonumber(data.result) ~= 1 then return end
	if data.eresult ~= nil and tonumber(data.eresult) ~= 1 then return end
	if data.collected_souvenir_ids == nil and data.collected_antique_ids == nil then return end
	local sv, rl = {}, {}
	if not collect_ids(data.collected_souvenir_ids, souvenirs, sv)
		or not collect_ids(data.collected_antique_ids, antiques, rl) then return end
	pending_stats = nil
	if data.collected_souvenir_ids ~= nil then
		for k in pairs(sv) do M.pending_souvenirs[k] = nil end
	end
	local function same_set(a, b)
		for k, v in pairs(a) do if v and not b[k] then return false end end
		for k, v in pairs(b) do if v and not a[k] then return false end end
		return true
	end
	local changed = not M.gc_synced
	if data.collected_souvenir_ids ~= nil and not same_set(M.souvenirs, sv) then M.souvenirs, changed = sv, true end
	if data.collected_antique_ids ~= nil and not same_set(M.relics, rl) then M.relics, changed = rl, true end
	M.gc_synced = true
	Log.Write(string.format("[DC-Ach] GC sync: souvenirs %d, relics %d", tbl_count(M.souvenirs), tbl_count(M.relics)))
	if changed then M.save() end
	return changed
end

local gc_heroes = {
	[14231] = "axe",
	[14232] = "crystal_maiden",
	[14233] = "dark_seer",
	[14234] = "gyrocopter",
	[14235] = "hoodwink",
	[14236] = "invoker",
	[14237] = "kez",
	[14238] = "kunkka",
	[14239] = "largo",
	[14240] = "legion_commander",
	[14241] = "lina",
	[14242] = "marci",
	[14243] = "mirana",
	[14244] = "muerta",
	[14245] = "shredder",
	[14246] = "snapfire",
	[14247] = "sniper",
	[14248] = "techies",
	[14249] = "troll_warlord",
	[14250] = "venomancer",
	[14251] = "void_spirit",
	[14252] = "arc_warden",
	[14253] = "bex",
	[14254] = "dawnbreaker",
	[14255] = "dazzle",
	[14256] = "keeper_of_the_light",
	[14257] = "mars",
	[14258] = "oracle",
	[14259] = "spirit_breaker",
	[14260] = "ursa",
	[14261] = "windrunner",
}
M.GC_DIFF5_HEROES = gc_heroes

function M.on_gc_event_points(response)
	local owner = M.load(true)
	if not owner or type(response) ~= "table" or response.event_id ~= 54 or tonumber(response.account_id) ~= owner then return nil end
	local rows = response.completed_actions
	if type(rows) ~= "table" then return nil, true end
	local actions, count, complete = {}, 0, true
	for index, row in pairs(rows) do
		if math.type(index) == "integer" and index >= 1 and type(row) == "table" then
			count = count + 1
			local id = math.tointeger(tonumber(row.action_id))
			local times = row.times_completed == nil and 1 or math.tointeger(tonumber(row.times_completed))
			if not id or id <= 0 or id > 0xffffffff then
				complete = false
			elseif not times or times < 0 or times > 0xffffffff or actions[id] ~= nil then
				complete, actions[id] = false, false
			else
				actions[id] = times
			end
			if index > #rows then complete = false end
		else
			complete = false
		end
	end
	local meta = {}
	for k, v in pairs(response) do
		if type(v) ~= "table" then
			meta[tostring(k)] = v
		elseif k ~= "completed_actions" then
			meta[tostring(k) .. "_len"] = #v
		end
	end
	M.gc_meta = meta
	local changed = false
	for id, times in pairs(actions) do
		if times and times > 0 then
			local sk = tostring(id)
			if times > (tonumber(M.gc_actions[sk]) or 0) then
				M.gc_actions[sk] = times
				changed = true
			end
		end
	end
	if complete and count == #rows then
		local d5 = {}
		for id, times in pairs(actions) do
			local h = times and times > 0 and (gc_heroes[id] or (id >= 14400 and id <= 14430 and M.DIFF5_HERO_ORDER[id - 14400 + 1]))
			if h then d5[h] = true end
		end
		local now_t = os.time()
		for h, stamp in pairs(M.pending_diff5) do
			local age = now_t - (tonumber(stamp) or 0)
			if d5[h] or age < 0 or age > 1800 then
				M.pending_diff5[h], changed = nil, true
			else
				d5[h] = true
			end
		end
		local differs = false
		for h in pairs(d5) do if not M.diff5_heroes[h] then differs = true end end
		for h, v in pairs(M.diff5_heroes) do if v and not d5[h] then differs = true end end
		if differs then M.diff5_heroes, changed = d5, true end
	end
	if changed then M.save() end
	return complete and count == #rows and actions or nil, true
end

local function p_call(fn, ...)
	local ok, r = pcall(fn, ...)
	if ok then return r end
	return nil
end

local function panel_classes(p)
	local cls = p_call(p.GetClassList, p)
	if type(cls) ~= "table" then return {} end
	local map = {}
	for _, c in ipairs(cls) do map[c] = true end
	return map
end

local function icon_done_state(p)
	local cls = panel_classes(p)
	if cls.Completed or cls.Unlocked or cls.Collected or cls.Owned or cls.Achieved or cls.IsCompleted or cls.HasCleared then
		return true
	end
	if cls.Locked or cls.Grayscale or cls.Incomplete or cls.Unowned or cls.Missing or cls.Disabled or cls.NotEarned then
		return false
	end
	local par = p_call(p.GetParent, p)
	if par then
		local pcls = panel_classes(par)
		if pcls.Completed or pcls.Unlocked or pcls.Collected or pcls.Owned or pcls.Achieved then return true end
		if pcls.Locked or pcls.Grayscale or pcls.Incomplete or pcls.Unowned then return false end
	end
	return nil
end

function M.scan_dashboard()
	if not M.load(true) then return 0 end
	if not (Panorama and Panorama.GetPanelByName) then return 0 end
	local roots = {"DotaDashboard", "Tooltips", "PopupManager", "CustomUIRoot"}
	local parsed = 0
	local changed = false
	local seen_panels = {}

	local function walk(p, depth, in_ach_ctx)
		if not p or depth > 14 or seen_panels[p] then return end
		seen_panels[p] = true
		if not p_call(p.IsValid, p) then return end
		if p_call(p.IsVisible, p) == false then return end
		local pid = p_call(p.GetID, p) or ""
		local pt = p_call(p.GetPanelType, p) or ""
		local cls = p_call(p.GetClassList, p) or {}
		local cls_str = type(cls) == "table" and table.concat(cls, " ") or ""
		local src = (pt == "Image") and p_call(p.GetImageSrc, p) or nil
		local l_id = pid:lower()
		local l_cls = cls_str:lower()
		local l_src = type(src) == "string" and src:lower() or ""
		if pt == "Label" and (in_ach_ctx or l_id:find("souvenir", 1, true) or l_cls:find("souvenir", 1, true)) then
			local a, b = (p_call(p.GetText, p) or ""):match("(%d+)%s*/%s*(%d+)")
			a, b = tonumber(a), tonumber(b)
			if a and b and b >= 150 and b <= 250 and a <= b and M.panel_sv ~= a then M.panel_sv, changed = a, true end
		end
		local ach_match = in_ach_ctx
			or l_id:find("achiev", 1, true) or l_id:find("carnival", 1, true)
			or l_id:find("souvenir", 1, true) or l_id:find("relic", 1, true)
			or l_id:find("cogliacci", 1, true)
			or l_cls:find("achiev", 1, true) or l_cls:find("carnival", 1, true)
			or l_cls:find("souvenir", 1, true) or l_cls:find("relic", 1, true)
			or l_src:find("dark_carnival", 1, true)
		if ach_match and l_src ~= "" and icon_done_state(p) == true then
			local sv = l_src:match("dark_carnival_relic_([%w_]+)")
			if sv then sv = clean_souvenir_key(sv) end
			if sv and sv_valid()[sv] and not M.souvenirs[sv] then
				M.pending_souvenirs[sv] = nil
				M.souvenirs[sv] = true
				changed = true
				parsed = parsed + 1
			end
			local iname = TEX_TO_RELIC[texture_stem(l_src)]
			if iname and not M.relics[iname] then
				M.relics[iname] = true
				changed = true
				parsed = parsed + 1
			end
		end
		local cnt = p_call(p.GetChildCount, p) or 0
		for i = 0, cnt - 1 do
			local ch = p_call(p.GetChild, p, i)
			if ch then walk(ch, depth + 1, ach_match) end
		end
	end

	for _, rname in ipairs(roots) do
		local root = p_call(Panorama.GetPanelByName, rname, false)
		if root then walk(root, 0, false) end
	end

	if changed then M.save() end
	return parsed
end

local last_fb_probe_t = 0
function M.drop_tooltip_panels()
	scanned_inactive_panels = setmetatable({}, {__mode = "k"})
end

local JS_READ_ACH_TOOLTIP = [[
(function(){
	try {
		var tip = $.GetContextPanel();
		var root = tip;
		while (root && root.GetParent && root.GetParent()) root = root.GetParent();
		var lbl = root && root.FindChildTraverse ? root.FindChildTraverse('__dc_ach_bridge') : null;
		if (lbl) lbl.text = '';
		var out = [];
		var check = ['Completed','Unlocked','Collected','Owned','Achieved','IsCompleted','HasCleared','HasCompleted','Earned','Done','Complete','Active','Obtained','Claimed','Cleared','Checked','Locked','Grayscale','Gray','GrayedOut','Incomplete','Unowned','Missing','Disabled','NotEarned','Unachieved','Hidden','Dimmed','Dim','TooltipVisible','Revealed','Found'];
		var walk = function(p, d, inEntries) {
			if (!p || d > 10 || out.length > 1800) return;
			var pt = p.paneltype || '';
			var pid = p.id || '';
			var par = p.GetParent ? p.GetParent() : null;
			var isEntriesBox = (pid === 'AchievementTooltipHeroEntries' || pid === 'AchievementTooltipItemEntries' || pid === 'AchievementTooltipLabelEntries');
			var cls = [];
			for (var i = 0; i < check.length; i++) {
				var c = check[i];
				if ((p.BHasClass && p.BHasClass(c)) || (par && par.BHasClass && par.BHasClass(c))) cls.push(c);
			}
			var hn = p.heroname || '';
			var itn = p.itemname || '';
			var abn = p.abilityname || '';
			if (hn || itn || abn || pt === 'Image' || (inEntries && (pt === 'Label' || pt.indexOf('Souvenir') !== -1 || pt.indexOf('Relic') !== -1))) {
				var ac = p.GetAttributeString ? p.GetAttributeString('src', '') : '';
				out.push(pt + '|' + hn + '|' + itn + '|' + abn + '|' + cls.join(',') + '|src=' + ac);
			}
			var n = p.GetChildCount ? p.GetChildCount() : 0;
			for (var k = 0; k < n; k++) walk(p.GetChild(k), d + 1, inEntries || isEntriesBox);
		};
		walk(tip, 0, false);
		if (lbl) lbl.text = out.join('\n');
	} catch (e) {}
})();
]]

local function parse_progress_nums(prog_txt)
	if type(prog_txt) ~= "string" then return nil, nil end
	local a, b = prog_txt:match("(%d+)%s*/%s*(%d+)")
	return tonumber(a), tonumber(b)
end

local positive_cls = {completed=true, unlocked=true, collected=true, owned=true, achieved=true, iscompleted=true,
	hascleared=true, hascompleted=true, earned=true, done=true, complete=true, obtained=true, claimed=true, cleared=true, checked=true}
local negative_cls = {locked=true, grayscale=true, gray=true, grayedout=true, incomplete=true, unowned=true,
	missing=true, disabled=true, notearned=true, unachieved=true, hidden=true, dimmed=true, dim=true}
local function is_positive_cls(lcls)
	local positive
	for token in lcls:gmatch("[%w_%-]+") do
		if negative_cls[token] then return false end
		if positive_cls[token] then positive = true end
	end
	return positive
end

local function quick_tip_header(root_p)
	local title_txt, prog_txt = "", ""
	local function walk_hdr(p, depth)
		if not p or depth > 4 or (title_txt ~= "" and prog_txt ~= "") then return end
		if not p_call(p.IsValid, p) then return end
		local pt = p_call(p.GetPanelType, p) or ""
		if pt == "Label" then
			local cls = p_call(p.GetClassList, p) or {}
			local cls_str = type(cls) == "table" and table.concat(cls, " ") or ""
			if title_txt == "" and cls_str:find("AchievementTooltipTitle", 1, true) then
				title_txt = p_call(p.GetText, p) or ""
			elseif prog_txt == "" and cls_str:find("AchievementTooltipProgress", 1, true) then
				prog_txt = p_call(p.GetText, p) or ""
			end
			return
		end
		local pid = p_call(p.GetID, p) or ""
		if pid == "AchievementTooltipHeroEntries" or pid == "AchievementTooltipItemEntries" or pid == "AchievementTooltipLabelEntries" then
			return
		end
		local cnt = p_call(p.GetChildCount, p) or 0
		for i = 0, cnt - 1 do
			local ch = p_call(p.GetChild, p, i)
			if ch then walk_hdr(ch, depth + 1) end
		end
	end
	walk_hdr(root_p, 0)
	return title_txt, prog_txt
end

local function apply_tip_rows(bridge_txt, lua_entries, title_txt, prog_txt)
	local changed = false
	local prog_done, prog_total = parse_progress_nums(prog_txt)
	local rows = {}
	for row in bridge_txt:gmatch("[^\r\n]+") do
		local pt, hn, itn, abn, cls_s = row:match("^([^|]*)|([^|]*)|([^|]*)|([^|]*)|([^|]*)")
		if pt then
			local idx = #rows + 1
			local le = lua_entries[idx]
			local combined_cls = cls_s or ""
			if le and le.pt == pt then
				combined_cls = combined_cls .. " " .. (le.cls or "") .. " " .. (le.pcls or "")
			end
			rows[idx] = {
				pt = pt, hn = hn or "", itn = itn or "", abn = abn or "",
				lcls = combined_cls:lower(),
				src = (le and le.pt == pt and le.src ~= "" and le.src) or (row:match("|src=([^|]*)") or ""),
			}
		end
	end
	local inferred_pos_cls, inferred_neg_cls = nil, nil
	if prog_done and prog_done > 0 and prog_total and prog_total > prog_done then
		local token_counts = {}
		local real_rows = 0
		for _, r in ipairs(rows) do
			if r.hn ~= "" or r.itn ~= "" or r.abn ~= "" then
				real_rows = real_rows + 1
				local seen_tok = {}
				for tok in r.lcls:gmatch("[%w_%-]+") do
					if not seen_tok[tok] then
						seen_tok[tok] = true
						token_counts[tok] = (token_counts[tok] or 0) + 1
					end
				end
			end
		end
		if real_rows == prog_total then
			for tok, cnt in pairs(token_counts) do
				if cnt == prog_done then inferred_pos_cls = tok; break end
				if cnt == (prog_total - prog_done) then inferred_neg_cls = tok end
			end
		end
	end
	local ltitle = utf8_lower(title_txt or "")
	local is_unlock_heroes_tip = ltitle:find("разблокир", 1, true) ~= nil or ltitle:find("unlock", 1, true) ~= nil
	local is_diff5_tip = (not is_unlock_heroes_tip) and (prog_total == 31
		or ltitle:find("король кукол", 1, true) ~= nil
		or ltitle:find("короля марионеток", 1, true) ~= nil
		or ltitle:find("puppet king", 1, true) ~= nil
		or ltitle:find("каждого героя", 1, true) ~= nil
		or ltitle:find("каждым героем", 1, true) ~= nil
		or ltitle:find("every hero", 1, true) ~= nil)
	local is_relic_tip = ltitle:find("реликв", 1, true) ~= nil or ltitle:find("relic", 1, true) ~= nil
	local is_souvenir_tip = (prog_total and prog_total >= 100)
		or ltitle:find("сувенир", 1, true) ~= nil
		or ltitle:find("souvenir", 1, true) ~= nil
	local seen_sv, seen_n = {}, 0
	local function mark_sv(sv)
		if not sv or sv == "" then return end
		sv = sv_base(sv)
		if not sv_valid()[sv] then return end
		M.pending_souvenirs[sv] = nil
		if not seen_sv[sv] then seen_sv[sv], seen_n = true, seen_n + 1 end
		if not M.souvenirs[sv] then M.souvenirs[sv] = true; changed = true end
	end
	local function mark_rel(iname)
		if not (iname and M.RELIC_ITEMS[iname]) then return end
		if not M.relics[iname] then M.relics[iname] = true; changed = true end
	end
	for _, r in ipairs(rows) do
		local is_done = is_positive_cls(r.lcls)
		if is_done == nil and (inferred_pos_cls or inferred_neg_cls) then
			local token = inferred_pos_cls or inferred_neg_cls
			local found = false
			for cls in r.lcls:gmatch("[%w_%-]+") do
				if cls == token then found = true; break end
			end
			is_done = (inferred_pos_cls ~= nil) == found
		end
		if is_done then
			if r.hn ~= "" and is_diff5_tip then
				local h = r.hn:gsub("^npc_dota_hero_", "")
				if not M.diff5_heroes[h] then M.diff5_heroes[h] = true; changed = true end
			end
			if r.itn ~= "" then
				if is_souvenir_tip or r.itn:find("^item_dark_carnival_relic_") then
					mark_sv((r.itn:gsub("^item_dark_carnival_relic_", "")))
				elseif is_relic_tip or M.RELIC_ITEMS[r.itn] then
					mark_rel(r.itn)
				end
			end
			if r.abn ~= "" then
				mark_sv((r.abn:gsub("^item_dark_carnival_relic_", ""):gsub("^dark_carnival_relic_", "")))
			end
			if r.src and r.src ~= "" then
				local lsrc = r.src:lower()
				local sv_m = lsrc:match("dark_carnival_relic_([%w_]+)")
				local stem = texture_stem(lsrc)
				if sv_m and sv_m ~= "" then
					mark_sv(sv_m)
				elseif stem and stem ~= "" and not stem:find("unknown", 1, true) then
					if is_souvenir_tip then
						mark_sv(stem)
					elseif is_relic_tip then
						mark_rel(TEX_TO_RELIC[stem])
					end
				end
			end
		end
	end
	if is_souvenir_tip and prog_done and prog_total and prog_total >= 100 then
		if M.panel_sv ~= prog_done then M.panel_sv, changed = prog_done, true end
		if seen_n == prog_done then M.souvenirs, changed = seen_sv, true end
	end
	return changed
end

function M.capture_live_tooltip(force_all)
	if not M.load(true) then return false end
	if not (Panorama and Panorama.GetPanelByName) then return false end
	local now = os.clock()
	local tip_root = p_call(Panorama.GetPanelByName, "Tooltips", false)
	if not tip_root or not p_call(tip_root.IsValid, tip_root) then return false end

	local candidates = {}
	local bridge_found = nil
	local rc = p_call(tip_root.GetChildCount, tip_root) or 0
	for i = 0, rc - 1 do
		local ch = p_call(tip_root.GetChild, tip_root, i)
		if ch and p_call(ch.IsValid, ch) then
			local pt = p_call(ch.GetPanelType, ch) or ""
			local pid = p_call(ch.GetID, ch) or ""
			local cls = p_call(ch.GetClassList, ch) or {}
			local cls_str = type(cls) == "table" and table.concat(cls, " ") or ""
			if pid == "__dc_ach_bridge" then
				if not bridge_found then
					bridge_found = ch
				else
					p_call(ch.DeleteAsync, ch, 0)
				end
			elseif pt:find("DarkCarnivalAchievement", 1, true) or pid:find("DarkCarnivalAchievement", 1, true) or cls_str:find("AchievementTooltip", 1, true) then
				candidates[#candidates + 1] = {panel = ch, active = cls_str:find("TooltipVisible", 1, true) ~= nil}
			end
		end
	end
	if #candidates == 0 and (force_all or (now - last_fb_probe_t) >= 10.0) then
		last_fb_probe_t = now
		local fb = p_call(tip_root.FindChildTraverse, tip_root, "DarkCarnivalAchievementTooltip")
		if fb and p_call(fb.IsValid, fb) then
			local cls = p_call(fb.GetClassList, fb) or {}
			local cls_str = type(cls) == "table" and table.concat(cls, " ") or ""
			candidates[1] = {panel = fb, active = cls_str:find("TooltipVisible", 1, true) ~= nil}
		end
	end
	if #candidates == 0 then return false end

	local tip_bridge_lbl
	if bridge_found and p_call(bridge_found.IsValid, bridge_found) then
		tip_bridge_lbl = bridge_found
	else
		local existing = p_call(tip_root.FindChildTraverse, tip_root, "__dc_ach_bridge")
		if existing and p_call(existing.IsValid, existing) then
			tip_bridge_lbl = existing
		else
			tip_bridge_lbl = p_call(Panorama.CreatePanel, "Label", "__dc_ach_bridge", tip_root, "", "visibility: collapse;")
		end
	end

	local has_active = false
	for _, c in ipairs(candidates) do
		if c.active then has_active = true break end
	end

	local captured_any = false
	local changed = false
	for _, c in ipairs(candidates) do
		local ach_tip = c.panel
		local should_inspect = force_all or c.active or (not has_active and not scanned_inactive_panels[ach_tip])
		if should_inspect and not force_all then
			local qt, qp = quick_tip_header(ach_tip)
			if not c.active then
				scanned_inactive_panels[ach_tip] = true
				if qt == "" then should_inspect = false end
			end
			if should_inspect and qt ~= "" then
				local qsig = qt .. ":" .. qp
				if c.active and (now - (last_tip_times[qsig] or 0)) < 12.0 then
					should_inspect = false
				elseif not c.active and seen_inactive_tips[qsig] then
					should_inspect = false
				end
			end
		end
		if should_inspect then
			local title_txt, prog_txt = "", ""
			local entry_cnt, visited = 0, 0
			local lua_entries = {}
			local seen = {}
			local function walk_tip(p, depth, in_entries, parent_cls_str)
				if not p or depth > 12 or seen[p] or visited > 2600 then return end
				seen[p] = true
				visited = visited + 1
				if not p_call(p.IsValid, p) then return end
				if not force_all and depth > 0 and p_call(p.IsVisible, p) == false then return end
				local pid = p_call(p.GetID, p) or ""
				local pt = p_call(p.GetPanelType, p) or ""
				local cls = p_call(p.GetClassList, p) or {}
				local cls_str = type(cls) == "table" and table.concat(cls, " ") or ""
				local txt = (pt == "Label") and p_call(p.GetText, p) or nil
				local src = (pt == "Image") and p_call(p.GetImageSrc, p) or nil
				if cls_str:find("AchievementTooltipTitle", 1, true) and txt then title_txt = txt end
				if cls_str:find("AchievementTooltipProgress", 1, true) and txt then prog_txt = txt end
				local is_entries_box = (pid == "AchievementTooltipHeroEntries" or pid == "AchievementTooltipItemEntries" or pid == "AchievementTooltipLabelEntries")
				local is_leaf_entry = (pt == "Image" or pt == "DOTAItemImage" or pt == "DOTAHeroImage" or pt == "DOTAAbilityImage")
					or (in_entries and (pt == "Label" or pt:find("Souvenir", 1, true) or pt:find("Relic", 1, true)))
				if is_leaf_entry then
					entry_cnt = entry_cnt + 1
					lua_entries[#lua_entries + 1] = {pt = pt, cls = cls_str, pcls = parent_cls_str or "", src = src or ""}
				end
				local cnt = p_call(p.GetChildCount, p) or 0
				for i = 0, cnt - 1 do
					local ch = p_call(p.GetChild, p, i)
					if ch then walk_tip(ch, depth + 1, in_entries or is_entries_box, cls_str) end
				end
			end
			walk_tip(ach_tip, 0, false, "")

			if entry_cnt >= 3 or (force_all and title_txt ~= "") then
				local tip_key = tostring(title_txt ~= "" and title_txt or entry_cnt)
				local qsig = tip_key .. ":" .. tostring(prog_txt)
				local sig = qsig .. ":" .. tostring(entry_cnt)
				local allow = false
				if force_all then
					allow = true
				elseif c.active then
					allow = (now - (last_tip_times[sig] or 0)) >= 12.0
				elseif not seen_inactive_tips[sig] then
					seen_inactive_tips[sig] = true
					seen_inactive_tips[qsig] = true
					allow = true
				end
				if allow then
					last_tip_times[sig] = now
					last_tip_times[qsig] = now
					if tip_bridge_lbl and Engine and Engine.RunScript then
						p_call(tip_bridge_lbl.SetText, tip_bridge_lbl, "")
						pcall(Engine.RunScript, JS_READ_ACH_TOOLTIP, ach_tip)
					end
					local bridge_txt = (tip_bridge_lbl and p_call(tip_bridge_lbl.IsValid, tip_bridge_lbl)) and p_call(tip_bridge_lbl.GetText, tip_bridge_lbl) or ""
					if type(bridge_txt) == "string" and bridge_txt ~= "" then
						if apply_tip_rows(bridge_txt, lua_entries, title_txt, prog_txt) then changed = true end
					end
					captured_any = true
				end
			end
		end
	end

	if changed then M.save() end
	return captured_any
end

return M
end

