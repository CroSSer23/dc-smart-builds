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
	local u = trim(ui.server_url:Get())
	if u == "" then return "" end
	u = u:gsub("/+$", "")
	local scheme, host, port, path = u:match("^(https?)://([%w%.%-]+)(:?%d*)(.*)$")
	if not host or (path ~= "" and not path:match("^/[%w_%.%/%-]*$")) then return nil end
	if port ~= "" then
		local n = tonumber(port:match("^:(%d+)$") or "")
		if not n or n < 1 or n > 65535 then return nil end
	end
	if scheme == "https" or host == "localhost" then return u end
	local a, b, c, d = host:match("^(%d+)%.(%d+)%.(%d+)%.(%d+)$")
	if not a or table.concat({tonumber(a), tonumber(b), tonumber(c), tonumber(d)}, ".") ~= host then return nil end
	a, b = tonumber(a), tonumber(b)
	if b > 255 or tonumber(c) > 255 or tonumber(d) > 255 then return nil end
	if a == 10 or a == 127 or (a == 192 and b == 168) or (a == 172 and b >= 16 and b <= 31) then return u end
	return nil
end

local function get_server_list()
	if not ui.network:Get() or ui.server_pending then return {} end
	local custom = get_custom_url()
	if not custom then return {} end
	if custom ~= "" then return {custom} end
	if ui.original_vps:Get() then return {PRIMARY_VPS_URL, FALLBACK_CF_URL} end
	return {FALLBACK_CF_URL}
end

local function get_base_url()
	local list = get_server_list()
	return list[1] or ""
end

local key_pattern = "DC%-%x%x%x%x%-%x%x%x%x%-%x%x%x%x"
local function normalize_tg_key(raw)
	local s=trim(raw or ""):gsub("[a-z]",string.upper)
	local clean=s:gsub("\226\128[\144-\148]","-"):gsub("\226\136\146","-")
	clean=clean:gsub("\226\128\139",""):gsub("\239\187\191",""):gsub("\194\160"," "):gsub("%s*%-%s*","-")
	local key=clean:match(key_pattern.."%f[^%x]")
	if key then return key end
	local custom = get_custom_url()
	if custom and custom ~= "" then return s end
	return ""
end

local function get_tg_key()
	if not ui.network:Get() then return "" end
	return normalize_tg_key(ui.key:Get())
end

local function save_creds()
	local k = normalize_tg_key(ui.key:Get() or "")
	Config.WriteString(CFG, "tg_key", k)
	if ui.server_url and ui.server_url.Get then
		Config.WriteString(CFG, "server_url", get_custom_url() or trim(ui.server_url:Get()))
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

local srv_state, party_server = {}, {}
local report_revision = 0
local function reset_party_server()
	party_server, srv_state = {}, {}
end

local function post_json(path, payload, cb, tag)
	local report, revision = path == "/api/match/log", report_revision
	if report and not ui.log_matches:Get() then return false end
	if not ui.network:Get() or not payload.key or payload.key == "" or payload.key ~= get_tg_key() then return false end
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
	local start_idx = route.active_idx or 1
	if start_idx > #servers or (start_idx > 1 and now_t >= route.retry_primary_at) then
		start_idx = 1
	end

	local order = {}
	order[#order + 1] = start_idx
	for i = 1, #servers do
		if i ~= start_idx then order[#order + 1] = i end
	end

	local function current()
		return ui.network:Get() and route == (is_party and party_server or srv_state)
			and (not report or (revision == report_revision and ui.log_matches:Get()))
			and (payload.key == get_tg_key())
			and (not payload.steam_id or payload.steam_id == get_steam_info())
			and get_base_url() == servers[1]
			and (not is_party or now_t >= (route.last_success or 0))
	end
	local function attempt(pos)
		if not current() then return false end
		local finished = false
		local sidx = order[pos]
		local base = servers[sidx]
		local ok, sent = pcall(HTTP.Request, "POST", base .. path, {
			headers = {
				["Content-Type"] = "application/json",
				["User-Agent"] = "DarkCarnival",
			},
			data = body,
			timeout = (pos == 1 and #order > 1) and 6 or 10,
		}, function(res)
			if finished or not current() then return end
			finished = true
			local code = tonumber(res and res.code) or 0
			local data = j_decode(res and res.response)
			local good_http = code >= 200 and code < 300 and type(data) == "table"
			local definitive_client_err = code >= 400 and code < 500 and code ~= 408
			if good_http or definitive_client_err then
				if now_t >= (route.last_success or 0) then
					route.last_success = now_t
					if route.active_idx ~= sidx or route.last_logged ~= base or start_idx == 1 then
						route.retry_primary_at = sidx > 1 and os.clock() + 60.0 or 0
					end
					if route.last_logged ~= base then
						local name = base == PRIMARY_VPS_URL and "VPS HTTP" or base == FALLBACK_CF_URL and "Cloudflare HTTPS" or "custom"
						Log.Write((is_party and "[DC-Party] " or "[DC-TG] ") .. name)
					end
					route.active_idx, route.last_logged = sidx, base
				end
				if cb then cb(good_http and data.ok == true, data, code, base) end
				return
			end

			if pos < #order then
				attempt(pos + 1)
			else
				if cb then cb(false, data, code, base) end
			end
		end, tag or "dc_tg")
		if (not ok or sent == false) and not finished and current() then
			finished = true
			if pos < #order then
				attempt(pos + 1)
			elseif cb then
				cb(false, nil, "send_fail", base)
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
	local connected = ui.network:Get()
	local show_open_bot = connected and get_custom_url() == ""
	if show_open_bot ~= auth._vis_open_bot then
		auth._vis_open_bot = show_open_bot
		if ui.open_bot and ui.open_bot.Visible then pcall(ui.open_bot.Visible, ui.open_bot, show_open_bot) end
	end
	local show_party = connected and (ui.party_on:Get() == true or auth.remote_search == true)
	if show_party ~= auth._vis_party then
		auth._vis_party = show_party
		ui.diff:Visible(show_party)
		ui.party_size:Visible(show_party)
		if ui.party_status and ui.party_status.Visible then pcall(ui.party_status.Visible, ui.party_status, show_party) end
	end
end
render_status()

local function set_tg_status(txt)
	auth.label = txt
	render_status()
end

local function verify_key(silent)
	if not ui.network:Get() or ui.server_pending then return end
	save_creds()
	auth.retry_at = nil
	local key = get_tg_key()
	auth.last_key = key
	if key == "" or get_base_url() == "" then
		auth.verified = false
		auth.who = nil
		if not get_custom_url() then
			set_tg_status(language_code == "ru" and "ТГ · проверьте адрес сервера" or "TG · check server address")
		elseif trim(ui.key:Get()) ~= "" then
			set_tg_status(language_code == "ru" and "ТГ · проверьте ключ из /key" or "TG · check the key from /key")
		else
			set_tg_status(S.unlinked)
		end
		return
	end
	local sid, aid, pname = get_steam_info()
	auth.account = sid
	if sid == "" or sid == "0" then
		auth.retry_at = os.clock() + 2
		return
	end
	if not silent then set_tg_status(S.checking) end
	post_json("/api/auth/verify", {
		key = key,
		steam_id = sid,
		account_id = aid,
		persona_name = pname,
	}, function(ok, data, code, base)
		if ok and data then
			auth.verified = true
			local who = (data.tg_username and data.tg_username ~= "" and ("@" .. data.tg_username)) or data.tg_name or data.tg_id or "OK"
			auth.who = who
			auth.retry_at = nil
			auth.force_sync = true
			render_status()
			Log.Write("[DC-TG] Ключ привязан")
		else
			auth.verified = false
			auth.who = nil
			local server = base == PRIMARY_VPS_URL and "VPS HTTP" or base == FALLBACK_CF_URL and "Cloudflare HTTPS" or "custom"
			if (data and data.error == "invalid_key") or code == 401 or code == 403 then
				local hint = language_code == "ru" and "ключ отклонён, проверьте /key" or "key rejected, check /key"
				if base == FALLBACK_CF_URL and not ui.original_vps:Get() then
					hint = hint .. (language_code == "ru" and " · выбор сервера в настройках ключа" or " · server in key settings")
				end
				set_tg_status(server .. " · " .. hint)
			else
				if not tonumber(code) or code == 0 or code == 408 or code >= 500 then auth.retry_at = os.clock() + 30 end
				set_tg_status(server .. " · " .. string.format(S.err_fmt, tostring(code)))
			end
			Log.Write("[DC-TG] " .. server .. " · " .. tostring(code))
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

