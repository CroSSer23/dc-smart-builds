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

local function trim(s)
	return type(s) == "string" and s:match("^%s*(.-)%s*$") or ""
end

local function get_custom_url()
	local u = trim((ui.server_url and ui.server_url:Get()) or "")
	if u == "" then u = trim(Config.ReadString(CFG, "server_url", "")) end
	u = u:gsub("/+$", "")
	local a, b = (u .. "/"):match("^http://(%d+)%.(%d+)%.%d+%.%d+[:/]")
	a, b = tonumber(a), tonumber(b)
	if (u .. "/"):find("^http://localhost[:/]") or a == 10 or a == 127 or (a == 192 and b == 168) or (a == 172 and b >= 16 and b <= 31) then return u end
	if u ~= "" and u:find("^https://") then return u end
	return ""
end

local function get_server_list()
	local list = {}
	if not ui.network:Get() then return list end
	local custom = get_custom_url()
	if custom ~= "" then list[#list + 1] = custom end
	for _, u in ipairs(SERVER_URLS) do
		if u ~= custom then list[#list + 1] = u end
	end
	return list
end

local function get_base_url()
	local list = get_server_list()
	return list[1] or DEFAULT_SERVER_URL
end

local function normalize_tg_key(raw)
	local s = trim(raw or ""):upper()
	local extracted = s:match("DC%-%x%x%x%x%-%x%x%x%x%-%x%x%x%x")
	return extracted or s
end

local function get_tg_key()
	local k = normalize_tg_key(ui.key:Get() or "")
	if k == "" then k = normalize_tg_key(Config.ReadString(CFG, "tg_key", "")) end
	return k
end

local function save_creds()
	local k = normalize_tg_key(ui.key:Get() or "")
	Config.WriteString(CFG, "tg_key", k)
	if ui.server_url and ui.server_url.Get then
		Config.WriteString(CFG, "server_url", (trim(ui.server_url:Get() or ""):gsub("/+$", "")))
	end
end

local function get_steam_info()
	local sid, aid, name = "", "", ""
	if GC and GC.GetSteamID then
		local ok, raw = pcall(GC.GetSteamID)
		if ok and raw then
			sid = tostring(raw)
			local n = math.tointeger(tonumber(raw or ""))
			if n and n > 76561197960265728 then
				aid = tostring(n - 76561197960265728)
			end
		end
	end
	if Steam and Steam.GetPersonaName then
		local ok, nm = pcall(Steam.GetPersonaName)
		if ok and type(nm) == "string" then name = nm end
	end
	return sid, aid, name
end

local srv_state = { active_idx = 1, retry_primary_at = 0, last_logged = "" }
local party_server = { active_idx = 1, retry_primary_at = 0, last_logged = "" }

local function post_json(path, payload, cb, tag)
	local servers = get_server_list()
	if #servers == 0 then
		if cb then cb(false, nil, "no_url") end
		return false
	end
	local body = j_encode(payload)
	if not body then
		if cb then cb(false, nil, "bad_json") end
		return false
	end

	local now_t = os.clock()

	local is_party = path == "/api/party/sync"
	local route = is_party and party_server or srv_state
	local start_idx = route.active_idx
	if start_idx > #servers or (start_idx > 1 and now_t >= route.retry_primary_at) then
		start_idx = 1
	end

	local order = {}
	order[#order + 1] = start_idx
	for i = 1, #servers do
		if i ~= start_idx then order[#order + 1] = i end
	end

	local function attempt(pos)
		local sidx = order[pos]
		local base = servers[sidx]
		local ok, sent = pcall(HTTP.Request, "POST", base .. path, {
			headers = {
				["Content-Type"] = "application/json",
				["User-Agent"] = "DarkCarnival/" .. tostring(DC_VERSION or "3.0"),
			},
			data = body,
			timeout = (pos == 1 and #order > 1) and 6 or 10,
		}, function(res)
			if is_party and (route ~= party_server or now_t < (route.last_success or 0)) then return end
			local code = tonumber(res and res.code) or 0
			local data = j_decode(res and res.response)
			local good_http = code >= 200 and code < 300 and type(data) == "table"
			local definitive_client_err = (code == 400 or code == 401 or code == 403 or code == 404) and type(data) == "table"
			if good_http or definitive_client_err then
				if now_t >= (route.last_success or 0) then
					route.last_success = now_t
					if route.active_idx ~= sidx or route.last_logged ~= base or start_idx == 1 then
						route.retry_primary_at = sidx > 1 and os.clock() + 60.0 or 0
					end
					if route.last_logged ~= base then
						Log.Write((is_party and "[DC-Party] Активный сервер: " or "[DC-TG] Активный сервер: ") .. base)
					end
					route.active_idx, route.last_logged = sidx, base
				end
				if cb then cb(good_http and data.ok == true, data, code) end
				return
			end

			if pos < #order then
				attempt(pos + 1)
			else
				if cb then cb(false, data, code) end
			end
		end, tag or "dc_tg")
		if not ok or sent == false then
			if pos < #order then
				attempt(pos + 1)
			elseif cb then
				cb(false, nil, "send_fail")
			end
		end
	end

	attempt(1)
	return true
end

local function get_target_size()
	local idx = (ui.party_size and ui.party_size:Get()) or 0
	if idx == 1 then return 3 elseif idx == 2 then return 2 end
	return 4
end

local auth = {
	verified = false, label = S.unlinked, who = nil, party_txt = nil, last_key = "",
	shown_left = nil, shown_party = nil, remote_search = false, ui_override = false,
	want_accept_from = nil, want_accept_until = 0,
}

local function render_status()
	local left = auth.verified and string.format(S.linked, tostring(auth.who or "OK")) or auth.label
	if left ~= auth.shown_left then
		auth.shown_left = left
		pcall(function() ui.status:ForceLocalization(left) end)
	end
	local ptxt = auth.party_txt or (ui.party_on and ui.party_on:Get() and string.format(S.party_fmt, 1, get_target_size(), S.ptags.search) or S.party_off)
	if ptxt ~= auth.shown_party then
		auth.shown_party = ptxt
		pcall(function() ui.party_status:ForceLocalization(ptxt) end)
	end
	local show_open_bot = TG_BOT_URL ~= "" and not auth.verified
	if show_open_bot ~= auth._vis_open_bot then
		auth._vis_open_bot = show_open_bot
		if ui.open_bot and ui.open_bot.Visible then pcall(ui.open_bot.Visible, ui.open_bot, show_open_bot) end
	end
	local show_party = (ui.party_on and ui.party_on:Get() == true) or auth.remote_search == true
	if show_party ~= auth._vis_party then
		auth._vis_party = show_party
		if ui.party_status and ui.party_status.Visible then pcall(ui.party_status.Visible, ui.party_status, show_party) end
	end
end
render_status()

local function set_tg_status(txt)
	auth.label = txt
	render_status()
end

local function verify_key(silent)
	save_creds()
	local key = get_tg_key()
	auth.last_key = key
	if key == "" or get_base_url() == "" then
		auth.verified = false
		auth.who = nil
		local raw_url = trim((ui.server_url and ui.server_url:Get()) or "")
		if key ~= "" and ui.network:Get() and raw_url ~= "" and get_custom_url() == "" then
			set_tg_status(S.unlinked .. (language_code == "ru" and " (URL отклонён: нужен https://)" or " (URL rejected: https:// required)"))
		else
			set_tg_status(S.unlinked)
		end
		return
	end
	local sid, aid, pname = get_steam_info()
	if not silent then set_tg_status(S.checking) end
	post_json("/api/auth/verify", {
		key = key,
		steam_id = sid,
		account_id = aid,
		persona_name = pname,
	}, function(ok, data, code)
		if ok and data then
			auth.verified = true
			local who = (data.tg_username and data.tg_username ~= "" and ("@" .. data.tg_username)) or data.tg_name or data.tg_id or "OK"
			auth.who = who
			render_status()
			Log.Write("[DC-TG] Ключ привязан: " .. tostring(who) .. " (Steam " .. tostring(sid) .. ")")
		else
			auth.verified = false
			auth.who = nil
			local err = (data and data.error) or tostring(code)
			set_tg_status(string.format(S.err_fmt, tostring(err)))
			Log.Write("[DC-TG] Ошибка проверки ключа: " .. tostring(err))
		end
	end, "dc_tg_verify")
end

local GS = (Enum and Enum.GameState) or {}
local STATE_IN_PROGRESS = GS.DOTA_GAMERULES_STATE_GAME_IN_PROGRESS or 5
local STATE_POST_GAME = GS.DOTA_GAMERULES_STATE_POST_GAME or 6

local match = {
	active = false,
	saw_in_progress = false,
	logged = false,
	sent_mid = nil,
	match_id = 0,
	start_gt = nil,
	start_wall = nil,
	max_dota_time = 0,
	max_play_time = 0,
	post_seen_at = nil,
	pending_post = nil,
	hero = "",
	diff = 0,
	diff_hud = false,
	stage = "",
	hurt_dmg = 0,
	tp_dmg = 0,
	healing = 0,
	kills = 0,
	lasthits = 0,
	deaths = 0,
	real_deaths = 0,
	was_alive = nil,
	was_post_game = false,
	assists = 0,
	networth = 0,
	teammates = {},
	next_snap = 0,
	next_post_scan = 0,
	next_aura_scan = 0,
	want_hurt = false,
	local_hero = nil,
	in_game_outcome = nil,
	lobby_outcome = nil,
	lobby_outcome_mid = "",
	gr_ent = nil,

	in_hurt = {},
	death_stage = "",
	death_cause = {},
	unused_saves = {},
	death_log = {},
	team_auras = {},

	boss_cur = nil,
	boss_stats = {},
	next_boss_tick = 0,
}

