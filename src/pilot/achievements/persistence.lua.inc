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
		rotation_round = M.rotation_round,
		panel_sv = M.panel_sv,
		panel_rl = M.panel_rl,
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
	M.pending_souvenirs, M.first_boss_cleared, M.gc_synced = {}, false, false
	M.pending_diff5, M.collection_recent, M.rotation_round = {}, {}, nil
	M.panel_sv, M.panel_rl = nil, nil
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
		if type(data.rotation_round) == "table" then M.rotation_round = data.rotation_round end
		M.gc_synced = data.gc_synced == true
		M.panel_sv = math.tointeger(tonumber(data.panel_sv))
		M.panel_rl = math.tointeger(tonumber(data.panel_rl))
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
	return svn, math.min(22, math.max(rl, M.panel_rl or 0)), tbl_count(M.diff5_heroes), tbl_count(M.pending_souvenirs)
end

function M.relics_done()
	M.load()
	local n = 0
	for k, v in pairs(M.relics) do if v and relic_counts(k) then n = n + 1 end end
	return math.max(n, M.panel_rl or 0) >= 22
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
	local valid = sv_valid()
	if next(valid) and not valid[k] then return false end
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
	return M.mode_relics == true and M.ACH_RELICS[item_name] == true and not M.has_relic(item_name) and not M.relics_done()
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

