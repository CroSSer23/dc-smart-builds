__modules[#__modules + 1] = {"queue", (function()
local queue = {}

local ok_pb, protobuf = pcall(__require, "protobuf")
if not ok_pb then protobuf = nil end
local ok_js, JSON_MOD = pcall(__require, "assets.JSON")
if not ok_js then JSON_MOD = nil end
local PAGES = __require("assets.dc_menu")
local shared = __require("assets.dc_shared")

local MSG_START, MSG_STOP, MSG_RESULT, MSG_WELCOME, MSG_HELLO = 7033, 7036, 8055, 4004, 4006
local CFG = "dc_autoqueue"
local LEVELS = {"1 Клоун (Clown)", "2 Остряк (Joker)", "3 Шут (Jester)", "4 Арлекин (Harlequin)", "5 Король кукол (Puppet King)", "6 Безумие (Insanity)"}
local MASK_FIELDS = {custom_game_difficulty_mask = true, custom_game_difficulty_extra_mask_low = true, custom_game_difficulty_extra_mask_high = true}

local TEXT = {
	en = {
		group = "Auto Search", enable = "Auto Search",
		enable_tip = "Queues Dark Carnival with the difficulties checked below and searches again after every match. Works only while Self-Play is on.\nStart one search by hand first: the script copies your client's search settings (regions, mode).",
		levels = "Difficulties", levels_tip = "Checked difficulties are searched together: all, a few or just one.",
		accept = "Auto Accept", accept_tip = "Accepts the found match.",
		status = "Status: ",
		st = {
			off = "off", waiting = "waiting to search", requesting = "starting search",
			requesting_guess = "starting search (not calibrated)", searching = "searching",
			accepted = "match accepted", found = "match found", in_match = "in a match",
			busy = "lobby or reconnect", no_menu = "waiting for main menu", no_reply = "no answer from GC, retrying",
			ended = "search ended", stopped = "search stopped by hand", no_levels = "pick at least one difficulty",
			no_version = "waiting for client version", rejected = "rejected: %s", send_fail = "send failed",
			out_of_date = "client out of date, retrying", hint = "rejected: %s. Start one search by hand to calibrate",
		},
	},
	ru = {
		group = "Автопоиск", enable = "Автопоиск",
		enable_tip = "Сам ставит поиск «Балагана безумия» на отмеченные сложности и снова ищет после каждого матча. Работает только при включённом Self-Play.\nСначала один раз запусти поиск вручную: скрипт запомнит настройки поиска клиента (регионы, режим).",
		levels = "Сложности", levels_tip = "Отмеченные сложности ищутся вместе: все, несколько или одна.",
		accept = "Автопринятие", accept_tip = "Принимает найденную игру.",
		status = "Статус: ",
		st = {
			off = "выключен", waiting = "ждёт поиска", requesting = "ставлю поиск",
			requesting_guess = "ставлю поиск (без калибровки)", searching = "идёт поиск",
			accepted = "игра принята", found = "игра найдена", in_match = "в матче",
			busy = "лобби или переподключение", no_menu = "жду главное меню", no_reply = "GC не ответил, повтор",
			ended = "поиск закончился", stopped = "поиск остановлен вручную", no_levels = "отметь хотя бы одну сложность",
			no_version = "жду версию клиента", rejected = "отказ: %s", send_fail = "не удалось отправить",
			out_of_date = "клиент устарел, повтор", hint = "отказ: %s. Запусти поиск вручную один раз для калибровки",
		},
	},
}

local language_setting = Menu.Find("SettingsHidden", "", "", "", "Main", "Language")
local language_name = language_setting and language_setting:List()[language_setting:Get() + 1]
local S = TEXT[language_name and language_name:match("%a+")] or TEXT.en

local g = PAGES.group(PAGES.pick, "Auto Search")
g:ForceLocalization(S.group)
local ui = {}
ui.enable = g:Find("Enable") or g:Switch("Enable", false, "\u{f002}")
ui.enable:ForceLocalization(S.enable)
ui.enable:ToolTip(__tipwrap(S.enable_tip))
ui.levels = g:Find("Difficulties") or g:MultiCombo("Difficulties", LEVELS, {LEVELS[4]})
if #(ui.levels:List() or {}) ~= #LEVELS then pcall(ui.levels.Update, ui.levels, LEVELS, ui.levels:ListEnabled() or {}) end
ui.levels:Icon("\u{f005}")
ui.levels:ForceLocalization(S.levels)
ui.levels:ToolTip(__tipwrap(S.levels_tip))
ui.accept = g:Find("Auto Accept") or g:Switch("Auto Accept", true, "\u{f00c}")
ui.accept:ForceLocalization(S.accept)
ui.accept:ToolTip(__tipwrap(S.accept_tip))
ui.status = g:Find("Status") or g:Label("Status")

local st = {now = 0, next_tick = 0, next_queue = 0, next_accept = 0, searching = false, owned = false, fresh = false, recv_seen = {}, status = S.st.off}
local FILE = (function()
	local ok, dir = pcall(Engine.GetCheatDirectory)
	if not (ok and type(dir) == "string" and dir ~= "") then return nil end
	return (dir:gsub("[\\/]$", "")) .. "\\dc_autoqueue.json"
end)()
local saved = {}
if FILE and JSON_MOD then
	local ok_f, f = pcall(io.open, FILE, "rb")
	if ok_f and f then
		local ok, t = pcall(JSON_MOD.decode, JSON_MOD, f:read("a") or "")
		f:close()
		if ok and type(t) == "table" then saved = t end
	end
end
local version = tonumber(saved.client_version) or tonumber(Config.ReadString(CFG, "client_version", "")) or tonumber(Config.ReadString("self_play_queue", "client_version", ""))
local template, mask_field = type(saved.template) == "table" and saved.template or nil, saved.mask_field or Config.ReadString(CFG, "mask_field", "")
if not MASK_FIELDS[mask_field] then mask_field = "custom_game_difficulty_extra_mask_low" end
if not template then
	local raw = Config.ReadString(CFG, "template", "")
	if raw ~= "" and JSON_MOD then
		local ok, t = pcall(JSON_MOD.decode, JSON_MOD, raw)
		if ok and type(t) == "table" then template = t end
	end
end
local DEFAULT_TEMPLATE = {
	match_type = "MATCH_TYPE_EVENT", game_modes = 524288, matchgroups = 388, region_select_flags = 1,
	bot_difficulty_mask = 8, bot_script_index_mask = 1, lane_selection_flags = 0, matchlanguages = 0,
	game_language_enum = "MATCH_LANGUAGE_RUSSIAN", game_language_name = "russian", solo_queue = false,
	high_priority_disabled = false, disable_experimental_gameplay = false, is_challenge_match = false,
	steam_clan_account_id = 0, team_id = 0,
}

local function log(text) Log.Write("[DCQueue] " .. text) end

local function save_file()
	if not (FILE and JSON_MOD) then return end
	local ok, body = pcall(JSON_MOD.encode, JSON_MOD, {template = template, mask_field = mask_field, client_version = version})
	if not (ok and type(body) == "string") then return end
	local ok_f, f = pcall(io.open, FILE, "wb")
	if ok_f and f then
		f:write(body)
		f:close()
	end
end

local function set_status(text) st.status = text end

local function remember_version(v)
	v = tonumber(v)
	if not v or v <= 0 then return end
	st.fresh = true
	if v == version then return end
	version = v
	Config.WriteString(CFG, "client_version", tostring(v))
	save_file()
end

local function decode(name, buf, size)
	if not (protobuf and JSON_MOD and buf) then return nil end
	local ok, raw = pcall(protobuf.decodeToJSON, name, buf, size)
	if not ok or type(raw) ~= "string" then return nil end
	local ok2, t = pcall(JSON_MOD.decode, JSON_MOD, raw)
	if ok2 and type(t) == "table" then return t, raw end
	return nil
end

local function send(name, id, body)
	if not (protobuf and JSON_MOD and GC and GC.SendMessage) then return false end
	local ok, req = pcall(protobuf.encodeFromJSON, name, next(body) == nil and "{}" or JSON_MOD:encode(body))
	if not (ok and req and req.binary) then return false end
	st.sending = id
	local ok_s = pcall(GC.SendMessage, req.binary, id, req.size)
	st.sending = nil
	pcall(protobuf.free, req.binary)
	return ok_s
end

local function is_event_search(t)
	local mt = t.match_type
	return (tonumber(t.custom_game_difficulty_mask) or 0) ~= 0
		or (tonumber(t.custom_game_difficulty_extra_mask_low) or 0) ~= 0
		or mt == 7 or mt == "MATCH_TYPE_EVENT"
end

local function save_template(t, raw)
	local tpl = {}
	for k, v in pairs(t) do
		if k ~= "key" and k ~= "client_version" and not MASK_FIELDS[k] then tpl[k] = v end
	end
	local field = "custom_game_difficulty_mask"
	if (tonumber(t.custom_game_difficulty_mask) or 0) == 0 and (tonumber(t.custom_game_difficulty_extra_mask_low) or 0) ~= 0 then
		field = "custom_game_difficulty_extra_mask_low"
	end
	template, mask_field = tpl, field
	if JSON_MOD then
		pcall(function()
			Config.WriteString(CFG, "template", JSON_MOD:encode(tpl))
			Config.WriteString(CFG, "mask_field", field)
		end)
	end
	save_file()
	log("calibrated from manual search, " .. field .. "=" .. tostring(t[field]) .. " " .. tostring(raw))
end

local function level_mask()
	local mask, names = 0, {}
	for i, id in ipairs(LEVELS) do
		if ui.levels:Get(id) then
			mask = mask | (1 << (i - 1))
			names[#names + 1] = tostring(i)
		end
	end
	return mask, table.concat(names, ",")
end

local function build_request(mask)
	local req = {}
	for k, v in pairs(template or DEFAULT_TEMPLATE) do req[k] = v end
	req[mask_field] = mask_field == "custom_game_difficulty_mask" and mask or tostring(mask)
	req.client_version = version
	return req
end

local function on_result(r)
	local timely = st.now < st.pending_until
	st.pending_until = nil
	local code = r.result
	local token = r.error_token or r.debug_message or tostring(code)
	log("GC result " .. tostring(code) .. " " .. tostring(r.error_token or "") .. " " .. tostring(r.debug_message or ""))
	local started = code == 1 or code == "k_EStartFindingMatchResult_OK"
	if not st.enabled then
		if started and timely then send("CMsgStopFindingMatch", MSG_STOP, {}) end
		return
	end
	if started or code == 2 or code == "k_EStartFindingMatchResult_AlreadySearching" then
		st.owned = started and timely
		st.searching, st.since = true, st.now
		set_status(S.st.searching)
	elseif code == 105 or code == "k_EStartFindingMatchResult_ClientOutOfDate" then
		st.bad_version = version
		version, st.fresh, st.hello_at, st.hello_n = nil, false, nil, 0
		st.searching, st.owned, st.next_queue = false, false, st.now + 15
		set_status(S.st.out_of_date)
	else
		st.searching, st.owned, st.next_queue = false, false, st.now + 60
		set_status(string.format(template and S.st.rejected or S.st.hint, tostring(token)))
	end
end

local SO_NAMES = {[21] = "CMsgSOSingleObject", [22] = "CMsgSOSingleObject", [23] = "CMsgSOSingleObject", [24] = "CMsgSOCacheSubscribed", [26] = "CMsgSOMultipleObjects"}

local function party_object(type_id, blob, removed)
	if type_id ~= 2003 or type(blob) ~= "string" then return end
	if removed then
		if st.party then log("party not searching") end
		st.party, st.party_at = false, st.now
		return
	end
	if not (protobuf and protobuf.decodeToJSONfromString and JSON_MOD) then return end
	local ok, raw = pcall(protobuf.decodeToJSONfromString, "CSODOTAParty", blob)
	if not ok or type(raw) ~= "string" then return end
	local ok2, p = pcall(JSON_MOD.decode, JSON_MOD, raw)
	if not (ok2 and type(p) == "table") then return end
	if p.member_ids and GC and GC.GetSteamID then
		local ok_id, me = pcall(GC.GetSteamID)
		me = ok_id and tostring(me) or nil
		local mine = me == nil
		for _, m in ipairs(p.member_ids) do
			if tostring(m) == me then mine = true break end
		end
		if not mine then return end
	end
	local finding = p.state == 1 or p.state == "FINDING_MATCH"
	if finding ~= st.party then log("party " .. (finding and "searching" or "not searching")) end
	st.party, st.party_at = finding, st.now
end

local function on_so(id, msg)
	local t = decode(SO_NAMES[id], msg.binary_buffer_recv, msg.size)
	if not t then return end
	if id == 24 then
		for _, e in ipairs(t.objects or {}) do
			for _, b in ipairs(e.object_data or {}) do party_object(e.type_id, b, false) end
		end
	elseif id == 26 then
		for _, key in ipairs({"objects_added", "objects_modified", "objects_removed"}) do
			for _, e in ipairs(t[key] or {}) do party_object(e.type_id, e.object_data, key == "objects_removed") end
		end
	else
		party_object(t.type_id, t.object_data, id == 23)
	end
end

function queue.OnGCMessage(msg)
	if not msg then return true end
	st.now = os.clock()
	local id = (msg.msg_type or 0) % 2147483648
	if id == MSG_START and msg.binary_buffer_send then
		local t, raw = decode("CMsgStartFindingMatch", msg.binary_buffer_send, msg.size)
		if st.sending ~= MSG_START then
			st.pending_until, st.owned = nil, false
			st.next_queue = math.max(st.next_queue, st.now + 15)
			if not t then
				log("manual search not decoded, not calibrated")
			else
				remember_version(t.client_version)
				if is_event_search(t) then save_template(t, raw) else log("manual search is not an event search, not calibrated " .. tostring(raw)) end
			end
		end
	elseif id == MSG_STOP and msg.binary_buffer_send and st.sending ~= MSG_STOP then
		if st.enabled or st.pending_until then
			st.pending_until, st.searching, st.owned = nil, false, false
			st.next_queue = st.now + 30
			if st.enabled then set_status(S.st.stopped) end
		end
	elseif id == MSG_RESULT and msg.binary_buffer_recv and st.pending_until then
		local r = decode("CMsgStartFindingMatchResult", msg.binary_buffer_recv, msg.size)
		if r then on_result(r) else log("GC result undecodable, size " .. tostring(msg.size)) end
	elseif id == MSG_WELCOME and msg.binary_buffer_recv then
		local w = decode("CMsgClientWelcome", msg.binary_buffer_recv, msg.size)
		if w then remember_version(w.version) end
	elseif msg.binary_buffer_recv and SO_NAMES[id] then
		on_so(id, msg)
	elseif msg.binary_buffer_recv and (st.pending_until or st.owned) and not st.recv_seen[id] then
		st.recv_seen[id] = true
		log("GC message " .. id .. " while waiting for search result")
	end
	return true
end

local function drop_search()
	if st.owned then send("CMsgStopFindingMatch", MSG_STOP, {}) end
	st.searching, st.owned = false, false
end

local function in_match()
	if Engine.IsInGame and Engine.IsInGame() then return true end
	return Heroes.GetLocal() ~= nil
end

local function accept_match(now)
	if not (Engine.CanAcceptMatch and Engine.CanAcceptMatch()) then return false end
	local wanted = ui.accept:Get() and now >= (shared.accept_pause_until or 0)
	if wanted and now >= st.next_accept then
		local ok_a, err_a = pcall(Engine.AcceptMatch, 1)
		st.next_accept = now + 3
		log(ok_a and "match accepted" or ("accept failed: " .. tostring(err_a)))
	end
	st.pending_until, st.searching, st.owned, st.next_queue = nil, false, false, now + 20
	set_status(wanted and S.st.accepted or S.st.found)
	return true
end

local function step(now)
	if in_match() then
		st.pending_until, st.searching, st.owned, st.next_queue = nil, false, false, now + 10
		set_status(S.st.in_match)
		return
	end
	local ok_p, play = pcall(Panorama.GetPanelByName, "DOTAPlay", true)
	if not (ok_p and play) then
		set_status(S.st.no_menu)
		return
	end
	local function has(cls)
		local ok, v = pcall(play.HasClass, play, cls)
		return ok and v == true
	end
	if (Engine.IsInLobby and Engine.IsInLobby()) or has("Connecting") or has("CanReconnect") or has("CanDisconnect") then
		st.next_queue = math.max(st.next_queue, now + 5)
		set_status(S.st.busy)
		return
	end
	if (st.party == true and now < (st.party_at or 0) + 900) or has("FindingMatch") then
		if not st.searching then st.since = now end
		if st.pending_until and now >= st.pending_until then st.pending_until = nil end
		st.searching = true
		set_status(S.st.searching)
		return
	end
	if st.pending_until then
		if now < st.pending_until then return end
		st.pending_until, st.owned, st.next_queue = nil, false, now + (template and 45 or 300)
		set_status(template and S.st.no_reply or string.format(S.st.hint, S.st.no_reply))
		if not template then log("no search after the request, waiting for a manual search to calibrate") end
		return
	end
	if st.searching then
		local gone = st.party == false and now >= (st.party_at or 0) + 3
		if not gone and now < (st.since or now) + 900 then
			set_status(S.st.searching)
			return
		end
		local quick = not template and st.owned and now < (st.since or now) + 20
		st.searching, st.owned, st.next_queue = false, false, now + (quick and 300 or 10)
		set_status(quick and string.format(S.st.hint, S.st.ended) or S.st.ended)
		if quick then log("search dropped right away, waiting for a manual search to calibrate") end
	end
	local mask, names = level_mask()
	if mask == 0 then
		set_status(S.st.no_levels)
		return
	end
	if not st.fresh and not (version and st.hello_at and now >= st.hello_at + 6) then
		if not st.hello_at or now >= st.hello_at + 20 then
			st.hello_at = now
			st.hello_n = (st.hello_n or 0) + 1
			if not version and st.hello_n > 3 and shared.client_version then
				local v, unsure = shared.client_version()
				if v and not unsure and v ~= st.bad_version then version = v end
			end
			send("CMsgClientHello", MSG_HELLO, {engine = 1})
		end
		set_status(S.st.no_version)
		return
	end
	if now < st.next_queue then
		set_status(S.st.waiting)
		return
	end
	local req = build_request(mask)
	st.pending_until, st.owned, st.next_queue = now + (template and 15 or 8), false, now + 30
	log("start search, difficulties " .. names .. " " .. mask_field .. "=" .. mask .. (template and "" or " (not calibrated)") .. " version=" .. tostring(version) .. (st.fresh and "" or " (stored)"))
	if send("CMsgStartFindingMatch", MSG_START, req) then
		set_status(template and S.st.requesting or S.st.requesting_guess)
	else
		st.pending_until, st.owned = nil, false
		set_status(S.st.send_fail)
	end
end

function queue.OnFrame()
	local now = os.clock()
	st.now = now
	st.sp = st.sp or PAGES.find(PAGES.main, "Self-Play", "Enable")
	local enabled = ui.enable:Get() and not (st.sp and not st.sp:Get())
	if enabled ~= st.enabled then
		st.enabled = enabled
		if enabled then
			st.next_queue = math.max(st.next_queue, now + 2)
			set_status(S.st.waiting)
		else
			drop_search()
			set_status(S.st.off)
		end
	end
	if now < st.next_tick then return end
	st.next_tick = now + 0.5
	if not enabled then
		if st.pending_until and now >= st.pending_until then st.pending_until = nil end
	elseif not accept_match(now) then
		if shared.tg_party_on then
			drop_search()
			set_status(in_match() and S.st.in_match or S.st.waiting)
		else
			step(now)
		end
	end
	local shown = S.status .. st.status
	if shown ~= st.shown then
		st.shown = shown
		pcall(ui.status.ForceLocalization, ui.status, shown)
	end
end

function queue.OnGameEnd()
	st.pending_until, st.searching, st.owned = nil, false, false
	st.next_queue = os.clock() + 10
	st.party = nil
end

return queue
end)()}

