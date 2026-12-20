local gc_party = {
	party_id = nil,
	leader_id = nil,
	state = nil,
	members = {},
	invites = {},
	outgoing = {},
	skipped = {},
	unconfirmed = {},
	msg_counts = {},
	last_party_json = nil,
	last_invite_json = nil,
	client_version = nil,
	pending_accept_pid = nil,
	last_logged_sig = nil,
	self_mm_ban_until = 0,
	queue_fail = nil,
}

local MIN_CLIENT_VERSION = 7031
local function build_info_version()
	local XH = XHelpers
	if type(XH) ~= "table" or type(XH.GetBuildInfo) ~= "function" then return nil end
	local ok, bi = pcall(XH.GetBuildInfo)
	if not ok then ok, bi = pcall(XH.GetBuildInfo, XH) end
	if not ok then return nil end
	if type(bi) == "table" then
		for _, k in ipairs({"ClientVersion", "client_version", "clientVersion", "ServerVersion", "server_version", "build_version", "version", "Version", "build", "Build"}) do
			local v = tonumber(bi[k])
			if v and v >= MIN_CLIENT_VERSION and v <= 99999 and v % 1 == 0 then return v end
		end
		return nil
	end
	local n
	if type(bi) == "string" then
		n = tonumber(bi) or tonumber(bi:match("ClientVersion%s*=%s*(%d+)") or bi:match("(%d%d%d%d+)"))
	else
		n = tonumber(bi)
	end
	if n and n >= MIN_CLIENT_VERSION and n <= 99999 and n % 1 == 0 then return n end
end

local function get_client_version()
	local observed = gc_party.observed_version or 0
	if Engine and Engine.GetBuildVersion then
		local ok, raw = pcall(Engine.GetBuildVersion)
		local version = ok and tonumber(raw)
		if version and version >= MIN_CLIENT_VERSION and version <= 99999 and version % 1 == 0 then return math.max(version, observed) end
	end
	local n = build_info_version()
	if n then return math.max(n, observed) end
	if observed >= MIN_CLIENT_VERSION then return observed end
	local saved = tonumber(Config.ReadInt(CFG, "client_version", 0)) or 0
	if saved >= MIN_CLIENT_VERSION and saved <= 99999 then return saved, true end
	return MIN_CLIENT_VERSION, true
end
shared.client_version = get_client_version

local function send_versioned(req, mt)
	gc_party.sending_versioned = true
	local ok, result = pcall(GC.SendMessage, req.binary, mt, req.size)
	gc_party.sending_versioned = nil
	return ok and result ~= false
end

function gc_party.normalize_party_state(raw)
	if raw == nil or raw == "" or raw == 0 or raw == "0" then return "UI" end
	if raw == 1 or raw == "1" then return "FINDING_MATCH" end
	if raw == 2 or raw == "2" then return "IN_MATCH" end
	if raw == 3 or raw == "3" then return "DC" end
	return tostring(raw)
end

function gc_party.parse_account_client(tbl)
	if type(tbl) ~= "table" then return end
	local now_u = os.time()
	local best = 0
	for _, k in ipairs({"prevent_match_until_date", "matchmaking_ban_time", "matchmaking_disabled_until"}) do
		local v = tonumber(tbl[k]) or 0
		if v > best then best = v end
	end
	if best > now_u then
		if math.abs((gc_party.self_mm_ban_until or 0) - best) >= 5 then
			Log.Write(string.format("[DC-Party] Обнаружен бан/кулдаун поиска Dota на этом аккаунте (ещё %dс)", math.max(0, best - now_u)))
			gc_party.force_sync = true
		end
		gc_party.self_mm_ban_until = best
	elseif (gc_party.self_mm_ban_until or 0) > 0 and best <= now_u then
		gc_party.self_mm_ban_until = 0
	end
end

local function carnival_limit(m)
	if type(m) ~= "table" or m.mm_data_valid == false or m.mm_data_valid == 0
		or type(m.event_game_levels) ~= "table" then return end
	for _, ev in ipairs(m.event_game_levels) do
		if type(ev) == "table" and (tonumber(ev.event_id) == 54 or ev.event_id == "EVENT_ID_DARK_CARNIVAL") then
			local n = tonumber(ev.level)
			if n and n >= 0 and n % 1 == 0 then return math.min(6, n + 1) end
		end
	end
end

local access = {limits = {}, rejected = {}, next_refresh = 0}

function gc_party.clear_expected()
	auth.want_accept_from, auth.want_accept_party, auth.want_accept_until = nil, nil, 0
	gc_party.pending_accept_pid = nil
end

local function invalidate_party_sync()
	gc_party.revision = (gc_party.revision or 0) + 1
	gc_party.force_sync = true
end
local function account_access(sid)
	if access.owner ~= sid then
		access.owner, access.report, access.badge_at = sid, nil, nil
		access.limits, access.rejected, access.queue, access.next_refresh = {}, {}, nil, 0
		gc_party.clear_expected()
	end
end

local function observe_personal_level(sid, limit, source)
	if sid == "" or sid == "0" or not limit then return end
	local last = access.report
	if last and last.steam_id == sid and last.max_difficulty == limit and last.source == source then return end
	access.report = {steam_id = sid, event_id = 54, max_difficulty = limit, source = source}
	access.limits[sid] = limit
	gc_party.force_sync = true
	Log.Write(string.format("[DC-Party] Данные Dota (%s), открыто до D%d", source, limit))
end

local function selected_difficulty()
	local d = (ui.diff:Get() or 4) + 1
	local sid = get_steam_info()
	account_access(sid)
	local cap = access.limits[sid]
	if ui.diff.ToolTip and access.shown ~= (cap or 0) then
		access.shown = cap or 0
		local ru = language_code == "ru"
		local tip = ru and "Доступ проверяется по данным Dota" or "Checking difficulty access with Dota"
		if cap then
			tip = string.format(ru and "Открыто до D%d. Закрытые уровни выбрать нельзя." or "Unlocked through D%d. Higher tiers are locked.", cap)
		end
		pcall(ui.diff.ToolTip, ui.diff, tip)
	end
	if cap and d > cap then
		if not access.setting then
			access.setting = true
			pcall(ui.diff.Set, ui.diff, cap - 1)
			access.setting = nil
			gc_party.clear_expected()
			gc_party.force_sync = true
			Log.Write(string.format("[DC-Party] D%d закрыта, доступно до D%d", d, cap))
		end
		return cap
	end
	return d
end

function gc_party.parse_queue_result(tbl)
	if type(tbl) ~= "table" then return end
	local res = tbl.result
	local res_s = tostring(res or "")
	local res_u = res_s:upper()
	local res_n = tonumber(res)

	if res_n == 0 or res_n == 1 or res_n == 2 or res_n == 101
		or res_u == "" or res_u:find("OK", 1, true)
		or res_u:find("ALREADYSEARCHING", 1, true)
		or res_u:find("ALREADY_SEARCHING", 1, true)
		or res_u:find("INVALID", 1, true)
		or res_u:find("FAILEDIGNORE", 1, true) then
		return
	end
	local culprits = {}
	local seen = {}
	if type(tbl.responsible_party_members) == "table" then
		for _, raw_sid in ipairs(tbl.responsible_party_members) do
			local sid = tostring(raw_sid or "")
			if sid ~= "" and sid ~= "0" and not seen[sid] then
				seen[sid] = true
				culprits[#culprits + 1] = sid
			end
		end
	end
	local token = tostring(tbl.error_token or "")
	local dbg = tostring(tbl.debug_message or "")
	local meta = tonumber(tbl.result_metadata) or 0
	local tok_l = token:lower()
	if res_n == 130 or res_u:gsub("_", ""):find("DIFFICULTYNOTUNLOCKED", 1, true)
		or tok_l:find("mmmembermissingdifficultyunlock", 1, true) then

		gc_party.queue_fail = nil
		if not gc_party.is_auto_party_active() then return end
		local d = (ui.diff:Get() or 4) + 1
		if access.queue and (access.queue.diff ~= d or access.queue.pid ~= gc_party.party_id
			or os.clock() - access.queue.at > 15) then return end
		local me = get_steam_info()
		if seen[me] and d > 1 then
			access.limits[me] = d - 1
			access.report = nil
		elseif me == gc_party.leader_id then
			for _, m in ipairs(gc_party.members) do
				if seen[m.steam_id] then access.rejected[m.steam_id] = d end
			end
		end
		access.dirty, gc_party.force_sync = true, true
		Log.Write("[DC-Party] Dota отклонила поиск, сложность D" .. d .. " не открыта")
		return
	end
	local is_in_game_err = res_u:find("IN_GAME", 1, true) ~= nil
		or res_u:find("INGAME", 1, true) ~= nil
		or res_u:find("ALREADY_IN_GAME", 1, true) ~= nil
		or res_u:find("IN_LOBBY", 1, true) ~= nil
		or res_u:find("LOBBY", 1, true) ~= nil
		or res_u:find("IN_MATCH", 1, true) ~= nil
		or tok_l:find("in_game", 1, true) ~= nil
		or tok_l:find("ingame", 1, true) ~= nil
		or tok_l:find("in_lobby", 1, true) ~= nil
		or tok_l:find("already_in", 1, true) ~= nil
		or tok_l:find("currently_in_game", 1, true) ~= nil
	local is_ban_like = (not is_in_game_err) and ((res_n == 104 or res_n == 102 or res_n == 106 or res_n == 112 or res_n == 113)
		or res_u:find("COOLDOWN", 1, true) ~= nil
		or res_u:find("BAN", 1, true) ~= nil
		or res_u:find("DISABLED", 1, true) ~= nil
		or res_u:find("LOWPRIORITY", 1, true) ~= nil
		or res_u:find("LOW_PRIORITY", 1, true) ~= nil
		or res_u:find("VAC", 1, true) ~= nil
		or tok_l:find("cooldown", 1, true) ~= nil
		or tok_l:find("ban", 1, true) ~= nil
		or tok_l:find("disabled", 1, true) ~= nil
		or tok_l:find("penalty", 1, true) ~= nil)
	if #culprits == 0 and not is_ban_like and not is_in_game_err then return end
	gc_party.queue_fail = {
		result = res_s,
		error_token = token,
		debug_message = dbg:sub(1, 160),
		culprits = culprits,
		metadata = meta,
		in_game_blocker = is_in_game_err,
		party_id = tostring(gc_party.party_id or ""),
		leader_id = tostring(gc_party.leader_id or ""),
		ts = os.clock(),
		wall_ts = os.time(),
	}
	if is_in_game_err and #culprits > 0 then
		gc_party.pending_in_game_culprits = culprits
	end
	gc_party.force_sync = true
	Log.Write(string.format("[DC-Party] GC StartFindingMatch отклонён: result=%s token=%s culprits=[%s] meta=%d in_game=%s",
		res_s, token, table.concat(culprits, ","), meta, tostring(is_in_game_err)))
end

