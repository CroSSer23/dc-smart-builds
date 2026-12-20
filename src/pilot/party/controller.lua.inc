__modules[#__modules + 1] = {"tg_party", (function()
local tg = {}

local protobuf = __require("protobuf")
local JSON = __require("assets.JSON")
local net = __require("assets.dc_net")
local PAGES = __require("assets.dc_menu")
local STATS = __require("assets.dc_stats")
local shared = __require("assets.dc_shared")
local ACH = __require("assets.dc_ach")
local is_ab = __require("assets.dc_fight").is_ab

local CFG = "dc_tg"
local TG_BOT_URL = ""
local DEFAULT_SERVER_URL = ""
local SERVER_URLS = {}

do
	local stage_name = __require("assets.dc_fight").stage_name
	shared.is_stage_boss = shared.is_stage_boss or function(_, name) return stage_name and stage_name(name) == true end
end

local function utf8_lo(s)
	if ACH and ACH.utf8_lower then return ACH.utf8_lower(s) end
	return type(s) == "string" and (s:gsub("[A-Z]", function(c) return string.char(c:byte() + 32) end)) or ""
end

local TEXT = {
	en = {
		tg_grp = "Telegram & Party",
		key = "TG Key", key_tip = "Paste the personal key issued by your own bot server (set Custom Server URL first).\nVerifies automatically or via the button below.",
		open_bot = "Open @CarnivalScriptbot",
		open_bot_tip = "Opens your Telegram bot in the browser so you can get your /key and link Telegram.",
		srv_url = "Custom Server URL", srv_url_tip = "Optional custom VPS/domain URL (e.g. https://dc.mydomain.com).\nLeave empty to keep Telegram and party features off.",
		apply = "Verify Key",
		logs = "Match Logs to TG", logs_tip = "Sends Win/Loss, duration, damage dealt, healing and difficulty to Telegram after each match.",
		test = "Send Test Log",
		bug_key = "Bug Report",
		bug_key_tip = "Press in-game to send a bug report (hero, pos, stage, task + last 60s logs) to TG.\nReply to the bot's message in Telegram to add your comment!",
		bug_btn = "Send Bug Report Now",
		bug_note = "Note (optional)",
		bug_note_tip = "Optional note attached to your next bug report (or just reply to the bot message in TG).",
		party_on = "Auto Party", party_on_tip = "Finds players via TG hub, invites/accepts incrementally (2->3->4), re-queues if someone leaves after a match.",
		diff = "Difficulty",
		diff_list = {"1 · Clown", "2 · Joker", "3 · Jester", "4 · Harlequin", "5 · Puppet King", "6 · Insanity"},
		party_size = "Party Size",
		party_size_tip = "Target party size before turning Umbrella Auto Queue ON (default 4). Players still group up incrementally as soon as 2+ search.",
		size_list = {"4/4 · Full", "3/3 · Trio", "2/2 · Duo"},
		manage_aq = "Manage Auto Queue",
		manage_aq_tip = "Turns Umbrella Auto Queue OFF while party is below target size, and ON when full and leader.",
		unlinked = "TG: not linked",
		checking = "TG: verifying...",
		linked = "TG: %s",
		err_fmt = "TG error: %s",
		party_off = "Party: off",
		party_fmt = "Party: %d/%d · %s",
		ptags = {
			search = "Searching", more = "Filling", idle = "Idle", invite = "Inviting",
			accept = "Joining", wait = "In party", leave = "Leaving", ready = "Ready",
			tg_stop = "Stopped in TG", mm_banned = "MM Cooldown", kick = "Kicking in-game",
		},
		queue_fmt = "%s (%d in queue · D%d)",
		more_fmt = "%s (+%d)",
	},
	ru = {
		tg_grp = "Telegram и пати",
		key = "ТГ-ключ", key_tip = "Вставьте личный ключ, выданный вашим сервером бота (сначала задайте Custom Server URL).\nПроверяется автоматически или кнопкой ниже.",
		open_bot = "Открыть @CarnivalScriptbot",
		open_bot_tip = "Открывает вашего Telegram-бота в браузере, чтобы получить ключ командой /key и привязать Telegram.",
		srv_url = "Свой URL сервера", srv_url_tip = "Необязательный URL своего VPS/домена (например https://dc.mydomain.com).\nЕсли пусто, Telegram и пати выключены.",
		apply = "Проверить ключ",
		logs = "Итоги матчей в ТГ", logs_tip = "Отправляет в Telegram итог игры (Победа/Поражение, время, урон, лечение, сложность).",
		test = "Отправить тест в ТГ",
		bug_key = "Баг-репорт",
		bug_key_tip = "Нажмите в игре чтобы отправить баг-репорт (герой, координаты, этап, задача + логи за последнюю минуту) в ТГ.\nОтветьте на сообщение бота в Telegram чтобы добавить комментарий!",
		bug_btn = "Отправить баг-репорт",
		bug_note = "Комментарий (опц.)",
		bug_note_tip = "Необязательный комментарий (или просто ответьте на сообщение бота в Telegram).",
		party_on = "Авто-поиск пати", party_on_tip = "Собирает пати через сервер (сразу объединяет от 2+ чел. до нужного размера), кидает/принимает инвайты, добирает при ливе после игры.",
		diff = "Сложность",
		diff_list = {"1 · Клоун", "2 · Джокер", "3 · Шут", "4 · Арлекин", "5 · Король кукол", "6 · Безумие"},
		party_size = "Размер пати",
		party_size_tip = "Сколько человек ждать перед включением Auto Queue (по умолчанию 4). Игроки объединяются в пати сразу при 2+ в поиске.",
		size_list = {"4/4 · Фулл", "3/3 · Трио", "2/2 · Дуо"},
		manage_aq = "Управлять Auto Queue",
		manage_aq_tip = "Выключает Auto Queue в Umbrella пока пати неполная, и включает когда пати собрана и вы лидер.",
		unlinked = "ТГ: не привязан",
		checking = "ТГ: проверка...",
		linked = "ТГ: подключён (%s)",
		err_fmt = "ТГ: ошибка (%s)",
		party_off = "Пати: выкл",
		party_fmt = "Пати: %d/%d · %s",
		ptags = {
			search = "Поиск", more = "Добор", idle = "Ожидание", invite = "Инвайты",
			accept = "Вход в пати", wait = "В пати", leave = "Выход из пати", ready = "Готово",
			tg_stop = "Стоп из ТГ", mm_banned = "Бан поиска", kick = "Кик из пати",
		},
		queue_fmt = "%s (в очереди: %d · D%d)",
		more_fmt = "%s (+%d)",
	},
}

local language_setting = Menu.Find("SettingsHidden", "", "", "", "Main", "Language")
local language_name = language_setting and language_setting:List()[language_setting:Get() + 1]
local language_code = language_name and language_name:match("%a+")
local S = TEXT[language_code] or TEXT.en

for grp_id, wnames in pairs({
	["Telegram & Key"] = {"Server URL", "TG Key", "Apply Key", "TG Status", "TG Match Logs", "Test TG Log"},
	["Party Finder"] = {"Auto Party Finder", "Target Difficulty", "Manage Auto Queue", "Party Status", "Dump Party Menu"},
}) do
	for _, wn in ipairs(wnames) do
		local ow = PAGES.find(PAGES.pick, grp_id, wn)
		if ow and ow.Visible then pcall(ow.Visible, ow, false) end
	end
end

local grp = PAGES.group(PAGES.pick, "Telegram & Party")
grp:ForceLocalization(S.tg_grp)

local ui = {}
ui.network = grp:Find("Telegram Network") or grp:Switch("Telegram Network", Config.ReadString(CFG, "server_url", "") ~= "", "\u{f1eb}")
ui.network:ForceLocalization(language_code == "ru" and "Разрешить связь с Telegram" or "Enable Telegram connection")
ui.network:ToolTip(language_code == "ru" and "Связь с ТГ-сервером: проверка ключа, итоги матчей, пати и баг-репорты в ТГ. Пока выключен, ключ, Steam ID и имя на ТГ-сервер не отправляются. Нужен адрес https:// (http только для localhost и локальной сети). Автоотправка забегов разработчику и автообновление управляются своими переключателями."
	or "Telegram server connection: key check, match logs, party finder and TG bug reports. While off your key, Steam ID and name are not sent to the TG server. Needs an https:// address (http only for localhost and LAN). Run auto-send to the developer and auto-update have their own switches.")
local saved_key = Config.ReadString(CFG, "tg_key", "")

ui.key = grp:Find("TG Key") or grp:Input("TG Key", saved_key, "\u{f084}")
ui.key:ForceLocalization(S.key)
ui.key:ToolTip(S.key_tip)
if saved_key ~= "" and (ui.key:Get() or "") == "" then ui.key:Set(saved_key) end

do
	local old_ap = grp:Find("Verify Key Now")
	if old_ap and old_ap.Visible then pcall(old_ap.Visible, old_ap, false) end
end
local key_gear = ui.key:Gear("Key Settings")
local saved_srv_url = Config.ReadString(CFG, "server_url", "")
ui.server_url = key_gear:Find("Custom Server URL") or key_gear:Input("Custom Server URL", saved_srv_url, "\u{f233}")
if ui.server_url.Visible then pcall(ui.server_url.Visible, ui.server_url, true) end
ui.server_url:ForceLocalization(S.srv_url)
ui.server_url:ToolTip(S.srv_url_tip)
if saved_srv_url ~= "" and (ui.server_url:Get() or "") == "" then ui.server_url:Set(saved_srv_url) end
ui.apply = key_gear:Find("Verify Key") or key_gear:Button("Verify Key", function() end)
ui.apply:Icon("\u{f00c}")
ui.apply:ForceLocalization(S.apply)

local function open_tg_bot()
	if TG_BOT_URL == "" then return end
	local opened = false
	if Engine and Engine.RunScript then
		local root = nil
		if Panorama and Panorama.GetPanelByName then
			for _, rn in ipairs({"DotaDashboard", "DotaHud", "Dashboard"}) do
				local ok_p, p = pcall(Panorama.GetPanelByName, rn, false)
				if ok_p and p then root = p break end
			end
		end
		local js = "try { $.DispatchEvent('ExternalBrowserGoToURL', '" .. TG_BOT_URL .. "'); } catch (e) {}"
		local ok_js, r_js
		if root then
			ok_js, r_js = pcall(Engine.RunScript, js, root)
		else
			ok_js, r_js = pcall(Engine.RunScript, js)
		end
		if ok_js and r_js ~= false then opened = true end
	end
	if not opened and os and os.execute then
		pcall(os.execute, 'start "" "' .. TG_BOT_URL .. '"')
	end
	Log.Write("[DC-TG] Переход в Telegram-бота: " .. TG_BOT_URL)
end

ui.open_bot = grp:Find("Open TG Bot") or grp:Button("Open TG Bot", function() end)
ui.open_bot:Icon("\u{f1d8}")
ui.open_bot:ForceLocalization(S.open_bot)
ui.open_bot:ToolTip(S.open_bot_tip)
ui.open_bot:SetCallback(function() open_tg_bot() end)

ui.status = grp:Find("TG Party Status") or grp:Label("TG Party Status")
pcall(function() ui.status:ForceLocalization(S.unlinked) end)

ui.log_matches = grp:Find("TG Match Logs") or grp:Switch("TG Match Logs", false, "\u{f1d8}")
ui.log_matches:ForceLocalization(S.logs)
ui.log_matches:ToolTip(S.logs_tip)

local log_gear = ui.log_matches:Gear("Log Settings")
ui.test_log = log_gear:Find("Test TG Log") or log_gear:Button("Test TG Log", function() end)
ui.test_log:Icon("\u{f0c3}")
ui.test_log:ForceLocalization(S.test)

do
	local old = log_gear:Find("Dump Match PostGame")
	if old and old.Visible then pcall(old.Visible, old, false) end
end

ui.bug_key = grp:Find("Bug Report Key") or grp:Bind("Bug Report Key", Enum.ButtonCode.KEY_F8, "\u{f188}")
ui.bug_key:ForceLocalization(S.bug_key)
ui.bug_key:ToolTip(S.bug_key_tip)

local bug_gear = ui.bug_key:Gear("Bug Report Settings")
ui.bug_note = bug_gear:Find("Bug Report Note") or bug_gear:Input("Bug Report Note", "", "\u{f044}")
ui.bug_note:ForceLocalization(S.bug_note)
ui.bug_note:ToolTip(S.bug_note_tip)
ui.bug_btn = bug_gear:Find("Send Bug Report") or bug_gear:Button("Send Bug Report", function() end)
ui.bug_btn:Icon("\u{f1d8}")
ui.bug_btn:ForceLocalization(S.bug_btn)
pcall(ui.bug_key.Visible, ui.bug_key, false)

ui.party_on = grp:Find("Auto Party Finder") or grp:Switch("Auto Party Finder", false, "\u{f0c0}")
ui.party_on:ForceLocalization(S.party_on)
ui.party_on:ToolTip(S.party_on_tip)

local party_gear = ui.party_on:Gear("Party Settings")

do
	for _, wn in ipairs({"Target Difficulty", "Target Party Size"}) do
		local ow = party_gear:Find(wn)
		if ow and ow.Visible then pcall(ow.Visible, ow, false) end
	end
end

ui.manage_aq = party_gear:Find("Manage Auto Queue") or party_gear:Switch("Manage Auto Queue", true, "\u{f0e7}")
ui.manage_aq:ForceLocalization(S.manage_aq)
ui.manage_aq:ToolTip(S.manage_aq_tip)
ui.remove_locked = party_gear:Find("Replace Locked Members") or party_gear:Switch("Replace Locked Members", true)
ui.remove_locked:ForceLocalization(language_code == "ru" and "Заменять игроков без доступа" or "Replace players missing difficulty")
ui.remove_locked:ToolTip(language_code == "ru" and "Лидер исключает участника без доступа к выбранной сложности и ищет замену. Если выключено, поиск приостанавливается до ручного решения." or "As leader, removes players missing this difficulty and finds replacements. Otherwise the queue is paused.")

do
	local old = party_gear:Find("Dump Party Menu")
	if old and old.Visible then pcall(old.Visible, old, false) end
end

ui.diff = grp:Find("Party Target Difficulty") or grp:Combo("Party Target Difficulty", S.diff_list, 4)
ui.diff:Icon("\u{f005}")
ui.diff:ForceLocalization(S.diff)
if ui.diff and ui.diff.Visible then pcall(ui.diff.Visible, ui.diff, true) end

ui.party_size = grp:Find("Party Target Size") or grp:Combo("Party Target Size", S.size_list, 0)
ui.party_size:Icon("\u{f0c0}")
ui.party_size:ForceLocalization(S.party_size)
ui.party_size:ToolTip(S.party_size_tip)
if ui.party_size and ui.party_size.Visible then pcall(ui.party_size.Visible, ui.party_size, true) end

ui.party_status = grp:Find("Party Live Status") or grp:Label("Party Live Status")
pcall(function() ui.party_status:ForceLocalization(S.party_off) end)
PAGES.reveal(ui.network, {ui.key, ui.status, ui.log_matches, ui.party_on})
PAGES.reveal(ui.network, {ui.diff, ui.party_size}, function(w) return w:Get() == true and ui.party_on:Get() == true end)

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

local DIAG_SAVE_ITEMS = {
	item_black_king_bar = true, item_satanic = true, item_manta = true,
	item_ghost = true, item_wind_waker = true, item_book_of_shadows = true,
	item_dc_force_boots = true, item_force_boots = true, item_crimson_guard = true,
	item_pipe = true, item_guardian_greaves = true, item_mekansm = true,
	item_glimmer_cape = true, item_lotus_orb = true, item_disperser = true,
	item_cheese = true, item_royale_with_cheese = true, item_faerie_fire = true,
	item_greater_faerie_fire = true, item_magic_wand = true, item_holy_locket = true,
	item_blade_mail = true, item_bloodstone = true, item_dark_carnival_health_potion = true,
}
local DIAG_SAVE_SPELLS = {
	"shallow_grave", "false_promise", "time_lapse", "enrage", "shadow_dance",
	"fates_edict", "press_the_attack", "frost_shield", "shadow_wave", "snakekiss",
	"reactive_tazer", "windrun", "resonant_pulse", "cold_embrace", "blade_fury",
	"blur", "guardian_angel", "battle_trance", "dissimilate",
}
local DIAG_TEAM_AURAS = {
	item_pipe = true, item_crimson_guard = true, item_vladmir = true,
	item_guardian_greaves = true, item_assault = true, item_shivas_guard = true,
	item_veil_of_discord = true, item_desolator = true, item_dc_stygian_desolator = true,
	item_ristuls_devotion = true, item_boots_of_bearing = true, item_dc_boots_of_bearing = true,
	item_wraith_pact = true, item_mekansm = true, item_lotus_orb = true,
	item_solar_crest = true, item_pavise = true, item_radiance = true,
}

local function record_incoming_hurt(data)
	if not (data and data.damage and data.damage > 0) then return end
	local src_name = "?"
	if data.source and Entity.IsEntity(data.source) then
		if Entity.IsNPC(data.source) then
			local ok_u, un = pcall(NPC.GetUnitName, data.source)
			if ok_u and type(un) == "string" and un ~= "" then
				src_name = un:gsub("^npc_dota_", ""):gsub("^dark_carnival_", "")
			end
		else
			local ok_c, cn = pcall(Entity.GetClassName, data.source)
			if ok_c and type(cn) == "string" and cn ~= "" then src_name = cn end
		end
	end
	if data.ability and is_ab(data.ability) then
		local ok_a, an = pcall(Ability.GetName, data.ability)
		if ok_a and type(an) == "string" and an ~= "" then
			src_name = src_name .. "/" .. an:gsub("^dark_carnival_", "")
		end
	end
	local t_now = os.clock()
	local buf = match.in_hurt
	buf[#buf + 1] = { t = t_now, src = src_name, dmg = data.damage }

	if #buf > 64 then
		local pruned = {}
		local cut = t_now - 6.5
		for i = math.max(1, #buf - 48), #buf do
			if buf[i].t >= cut then pruned[#pruned + 1] = buf[i] end
		end
		match.in_hurt = pruned
	end
end

local function scan_unused_saves(hero)
	local out = {}
	if not (hero and Entity.IsEntity(hero)) then return out end
	local ok_m, mana = pcall(NPC.GetMana, hero)
	mana = (ok_m and type(mana) == "number") and mana or 0
	local seen = {}
	for _, slot in ipairs({0, 1, 2, 3, 4, 5, 16}) do
		local it = NPC.GetItemByIndex(hero, slot)
		if it and is_ab(it) then
			local ok_n, nm = pcall(Ability.GetName, it)
			if ok_n and type(nm) == "string" and DIAG_SAVE_ITEMS[nm] and not seen[nm] then
				local ok_cd, cd = pcall(Ability.GetCooldown, it)
				local ok_mc, mc = pcall(Ability.GetManaCost, it)
				if ok_cd and (cd or 0) <= 0.1 and mana >= ((ok_mc and mc) or 0) then
					local short = nm:gsub("^item_", "")
					seen[nm] = true
					out[#out + 1] = short
				end
			end
		end
	end
	for i = 0, 15 do
		local ab = NPC.GetAbilityByIndex(hero, i)
		if ab and is_ab(ab) then
			local ok_lv, lv = pcall(Ability.GetLevel, ab)
			local ok_h, hid = pcall(Ability.IsHidden, ab)
			if ok_lv and (lv or 0) > 0 and not (ok_h and hid) then
				local ok_n, nm = pcall(Ability.GetName, ab)
				if ok_n and type(nm) == "string" and nm ~= "" then
					local lo = nm:lower()
					for _, kw in ipairs(DIAG_SAVE_SPELLS) do
						if lo:find(kw, 1, true) and not seen[lo] then
							local ok_cd, cd = pcall(Ability.GetCooldown, ab)
							local ok_mc, mc = pcall(Ability.GetManaCost, ab)
							if ok_cd and (cd or 0) <= 0.1 and mana >= ((ok_mc and mc) or 0) then
								seen[lo] = true
								out[#out + 1] = lo:gsub("_dc$", "")
							end
							break
						end
					end
				end
			end
		end
	end
	table.sort(out)
	return out
end

local function capture_death_diag(hero)
	local t_now = os.clock()
	local cut = t_now - 6.0
	local by_src = {}
	for i = 1, #(match.in_hurt or {}) do
		local e = match.in_hurt[i]
		if e and e.t >= cut then
			by_src[e.src] = (by_src[e.src] or 0) + (e.dmg or 0)
		end
	end
	local rows = {}
	for k, v in pairs(by_src) do rows[#rows + 1] = { k = k, v = v } end
	table.sort(rows, function(a, b) return a.v > b.v end)
	local top3 = {}
	for i = 1, math.min(3, #rows) do
		top3[#top3 + 1] = string.format("%s:%d", rows[i].k, math.floor(rows[i].v + 0.5))
	end
	local unused = scan_unused_saves(hero)
	local stg = (shared.run_stage and shared.run_stage ~= "" and shared.run_stage) or match.stage or ""
	match.death_stage = stg
	match.death_cause = top3
	match.unused_saves = unused
	local dlog = match.death_log
	dlog[#dlog + 1] = {
		stage = stg,
		t_sec = math.floor(math.max(match.max_play_time or 0, match.max_dota_time or 0)),
		cause = top3,
		unused_saves = unused,
	}
	if #dlog > 6 then table.remove(dlog, 1) end
	Log.Write(string.format("[DC-Diag] Смерть #%d (%s) | причины=[%s] | не нажаты сейвы=[%s]",
		match.real_deaths or #dlog, stg ~= "" and stg or "?",
		#top3 > 0 and table.concat(top3, ", ") or "-",
		#unused > 0 and table.concat(unused, ", ") or "нет"))
end

local function scan_team_auras(hero)
	if not (hero and Entity.IsEntity(hero) and Heroes and Heroes.GetAll) then return end
	local ok_t, team = pcall(Entity.GetTeamNum, hero)
	if not ok_t then return end
	local ok_all, all_h = pcall(Heroes.GetAll)
	if not (ok_all and type(all_h) == "table") then return end
	local set = {}
	for _, prev in ipairs(match.team_auras or {}) do set[prev] = true end
	for _, h in ipairs(all_h) do
		if h and Entity.IsEntity(h) and not NPC.IsIllusion(h) and Entity.GetTeamNum(h) == team then
			for slot = 0, 8 do
				local it = NPC.GetItemByIndex(h, slot)
				if it and is_ab(it) then
					local ok_n, nm = pcall(Ability.GetName, it)
					if ok_n and type(nm) == "string" and DIAG_TEAM_AURAS[nm] then
						set[nm:gsub("^item_", "")] = true
					end
				end
			end
		end
	end
	local list = {}
	for k in pairs(set) do list[#list + 1] = k end
	table.sort(list)
	match.team_auras = list
end

local function reset_match()
	match.active = false
	match.want_hurt = false
	match.local_hero = nil
	match.in_game_outcome = nil
	match.lobby_outcome = nil
	match.lobby_outcome_mid = ""
	match.gr_ent = nil
	match.saw_in_progress = false
	match.logged = false
	match.match_id = 0
	match.start_gt = nil
	match.start_wall = nil
	match.max_dota_time = 0
	match.max_play_time = 0
	match.post_seen_at = nil
	match.hero = ""
	match.diff = 0
	match.diff_hud = false
	match.stage = ""
	match.hurt_dmg = 0
	match.tp_dmg = 0
	match.healing = 0
	match.kills = 0
	match.lasthits = 0
	match.deaths = 0
	match.real_deaths = 0
	match.was_alive = nil
	match.was_post_game = false
	match.assists = 0
	match.networth = 0
	match.teammates = {}
	match.next_aura_scan = 0
	match.in_hurt = {}
	match.death_stage = ""
	match.death_cause = {}
	match.unused_saves = {}
	match.death_log = {}
	match.team_auras = {}
	match.boss_cur = nil
	shared.boss_hazards = nil
	match.boss_stats = {}
	match.next_boss_tick = 0
	shared.tg_safe_leave = nil
	shared.run_stage = nil
	shared.final_boss_killed, shared.match_final_clear, shared.stage_boss_killed = nil, nil, nil
	shared.boss_active_name,shared.stage_boss,shared.dodge_resume_at = nil,nil,nil
	shared.last_attack_t = nil
	shared.last_cast_t = nil
end

local function finalize_boss_stats(killed, closing)
	local bc = match.boss_cur
	if not bc then return end
	match.boss_cur = nil
	shared.boss_hazards = nil
	local dur = math.max(0, os.clock() - (bc.start_t or os.clock()))
	local game_ok, game_t
	if not closing and GameRules then game_ok, game_t = pcall(GameRules.GetGameTime) end
	if game_ok and bc.start_gt and game_t and game_t >= bc.start_gt then dur=game_t-bc.start_gt end
	if dur < 2.5 and not killed then return end
	local ticks = math.max(1, bc.ticks or 0)
	local dps_pct = math.floor(((bc.dps_ticks or 0) * 1000 / ticks) + 0.5) / 10
	local dodge_pct = math.floor(((bc.dodge_ticks or 0) * 1000 / ticks) + 0.5) / 10
	local move_pct = math.floor(((bc.move_ticks or 0) * 1000 / ticks) + 0.5) / 10
	local rec = {
		boss = bc.short_name,
		stage = bc.stage or "",
		is_cogliacci = bc.is_cogliacci == true,
		killed = killed == true,
		boss_kill_sec = math.floor(dur * 10 + 0.5) / 10,
		boss_dps_uptime_pct = dps_pct,
		boss_dodge_pct = dodge_pct,
		boss_dodge_count = bc.dodge_count or 0,
		boss_move_pct = move_pct,
		boss_dmg_dealt = math.floor(bc.dmg_dealt or 0),
		encounter_dmg_dealt = math.floor(bc.encounter_dmg or 0),
		add_dmg_dealt = math.floor(bc.add_dmg or 0),
		boss_hit_count = bc.hits or 0,
		boss_target_ticks = bc.target_ticks or 0,
		boss_hit_pct = bc.target_ticks and math.floor(1000*(bc.hit_ticks or 0)/bc.target_ticks+0.5)/10 or nil,
		boss_resume_count = bc.resume_count or 0,
		boss_resume_ms = bc.resume_count and math.floor(bc.resume_total*1000/bc.resume_count+0.5) or nil,
		hurt_events = bc.hurt_events or 0,
		metrics_version = 2,
		hazard_detected = bc.hazards.detected,
		hazard_missed = bc.hazards.missed,
		hazard_late = bc.hazards.late,
		hazard_ambiguous = bc.hazards.ambiguous,
		coboss = bc.coboss,
		boss_dmg_taken = math.floor(bc.dmg_taken or 0),
	}
	if #(match.boss_stats or {}) < 12 then
		match.boss_stats[#match.boss_stats + 1] = rec
	end
	local line = string.format(
		"[DC-BossStats] %s (diff=%d, killed=%s): %.1fs | DPS_uptime=%.1f%% | dodge=%.1f%% (%dx) | move=%.1f%% | dealt=%d | taken=%d",
		tostring(rec.boss), tonumber(match.diff) or 0, rec.killed and "YES" or "NO",
		rec.boss_kill_sec, rec.boss_dps_uptime_pct, rec.boss_dodge_pct, rec.boss_dodge_count,
		rec.boss_move_pct, rec.boss_dmg_dealt, rec.boss_dmg_taken
	)
	line = line .. string.format(" | threats=%d missed=%d late=%d ambiguous=%d",
		rec.hazard_detected,rec.hazard_missed,rec.hazard_late,rec.hazard_ambiguous)
	line = line .. string.format(" | boss_hits=%d adds=%d total=%d hit_pct=%s resume_ms=%s n=%d hurt_events=%d",
		rec.boss_hit_count,rec.add_dmg_dealt,rec.encounter_dmg_dealt,tostring(rec.boss_hit_pct or "-"),
		tostring(rec.boss_resume_ms or "-"),rec.boss_resume_count,rec.hurt_events)
	if Log and Log.Write then Log.Write(line) end
	if shared.push_log then pcall(shared.push_log, line) end
end

local function boss_stats_tick(hero, t)
	if t < (match.next_boss_tick or 0) then return end
	match.next_boss_tick = t + 0.10
	local bname = shared.boss_active_name
	local in_airlock = shared.in_airlock == true
	local bkilled = shared.stage_boss_killed == true
	if (not bname) or in_airlock or bkilled then
		if match.boss_cur then
			local bc = match.boss_cur
			if bkilled or in_airlock then
				finalize_boss_stats(bkilled)
			elseif t - (bc.last_seen_t or t) >= 2.5 then
				finalize_boss_stats(false)
			end
		end
		return
	end
	local short_bn = tostring(bname):gsub("^npc_dota_", ""):gsub("^dark_carnival_", "")
	local bc = match.boss_cur
	local stage=tostring(match.stage or shared.run_stage or "")
	if bc and (bc.stage~=stage or (bc.raw_name~=bname and not (shared.is_stage_boss
		and shared.is_stage_boss(nil,bc.raw_name) and shared.is_stage_boss(nil,bname)))) then
		finalize_boss_stats(false)
		bc = nil
	end
	if not bc then
		local low = short_bn:lower()
		local gt_ok,start_gt=pcall(GameRules.GetGameTime)
		bc = {
			raw_name = bname,
			start_gt = gt_ok and start_gt or nil,
			last_resume = shared.dodge_resume_at,
			short_name = short_bn,
			stage = tostring(match.stage or shared.run_stage or ""),
			is_cogliacci = low:find("cogliacci", 1, true) ~= nil,
			start_t = t,
			last_seen_t = t,
			ticks = 0,
			dps_ticks = 0,
			dodge_ticks = 0,
			move_ticks = 0,
			dodge_count = 0,
			was_dodging = false,
			dmg_dealt = 0,
			dmg_taken = 0,
		}
		match.boss_cur = bc
		bc.hazards={detected=0,missed=0,late=0,ambiguous=0}
		shared.boss_hazards=bc.hazards
	end
	bc.last_seen_t = t
	if bc.raw_name~=bname then bc.coboss=short_bn end
	if not (hero and Entity.IsEntity(hero) and Entity.IsAlive(hero)) then
		bc.last_resume=shared.dodge_resume_at
		bc.last_hit_gt=nil
		return
	end
	bc.ticks = bc.ticks + 1
	local task = shared.cur_task
	local is_dodge = (task == "dodge" or task == "dc_dodge")
	if is_dodge then
		bc.dodge_ticks = bc.dodge_ticks + 1
		if not bc.was_dodging then bc.dodge_count = bc.dodge_count + 1 end
	end
	bc.was_dodging = is_dodge
	local ok_gt, gt = pcall(GameRules.GetGameTime)
	gt = (ok_gt and type(gt) == "number") and gt or 0

	local enemy=shared.stage_boss
	if enemy and Entity.IsEntity(enemy) and Entity.IsAlive(enemy) and not Entity.IsDormant(enemy)
		and not NPC.HasState(enemy,Enum.ModifierState.MODIFIER_STATE_INVULNERABLE) then
		bc.target_ticks=(bc.target_ticks or 0)+1
		if bc.last_hit_gt and gt>=bc.last_hit_gt and gt-bc.last_hit_gt<=0.45 then
			bc.hit_ticks=(bc.hit_ticks or 0)+1
		end
	end
	local is_atk = (NPC.IsAttacking and NPC.IsAttacking(hero)) or (shared.last_attack_t and gt - shared.last_attack_t <= 0.45)
	local is_cast = (NPC.IsChannellingAbility and NPC.IsChannellingAbility(hero)) or (shared.last_cast_t and gt - shared.last_cast_t <= 0.35)
	if is_atk or is_cast then
		bc.dps_ticks = bc.dps_ticks + 1
	elseif (not is_dodge) and NPC.IsRunning and NPC.IsRunning(hero) then
		bc.move_ticks = bc.move_ticks + 1
	end
end

local function read_dota_duration()
	if GameRules and GameRules.GetDOTATime then
		local ok, dt = pcall(GameRules.GetDOTATime, false, false)
		if ok and type(dt) == "number" and dt > 0 then return dt end
	end
	if GameRules and GameRules.GetGameTime then
		local ok_g, gt = pcall(GameRules.GetGameTime)
		if ok_g and type(gt) == "number" and gt > 0 then
			local st = 0
			if GameRules.GetGameStartTime then
				local ok_s, gst = pcall(GameRules.GetGameStartTime)
				if ok_s and type(gst) == "number" and gst > 0 and gst < gt then st = gst end
			end
			if st > 0 then return gt - st end
			return gt
		end
	end
	return 0
end

local function parse_mmss(txt)
	if type(txt) ~= "string" then return nil end
	local clean = txt:gsub("<[^>]+>", ""):match("^%s*(.-)%s*$") or ""
	local h, m, s = clean:match("^(%d+):(%d%d):(%d%d)$")
	if h then return tonumber(h) * 3600 + tonumber(m) * 60 + tonumber(s) end
	local m2, s2 = clean:match("^(%d+):(%d%d)$")
	if m2 then return tonumber(m2) * 60 + tonumber(s2) end
	return nil
end

local function parse_int_label(txt)
	if type(txt) ~= "string" then return nil end

	local s = txt:gsub("<[^>]+>", ""):gsub("\194\160", ""):gsub("\226\128\137", ""):gsub("\226\128\175", ""):gsub("^%s+", ""):gsub("%s+$", "")
	if s == "" then return nil end
	local lo = utf8_lo(s)

	local num_s, suf = lo:match("^([%d%.,]+)%s*([a-z\208\209].*)$")
	if num_s and suf then
		local v = tonumber((num_s:gsub(",", ".")))
		if v then
			if suf:find("^m") or suf:find("млн", 1, true) then return math.floor(v * 1000000 + 0.5) end
			if suf:find("^k") or suf:find("тыс", 1, true) then return math.floor(v * 1000 + 0.5) end
		end
	end

	local clean = s:gsub("[%s,]", "")
	if clean:match("^%d+%.%d%d%d$") or clean:match("^%d+%.%d%d%d%.%d%d%d$") then
		clean = clean:gsub("%.", "")
	end
	return tonumber(clean:match("^(%d+)$"))
end

local HERO_DISPLAY_ALIASES = {
	shredder = "timbersaw",
	windrunner = "windranger",
	nevermore = "shadow fiend",
	zuus = "zeus",
	rattletrap = "clockwerk",
	necrolyte = "necrophos",
	wisp = "io",
	obsidian_destroyer = "outworld destroyer",
	queenofpain = "queen of pain",
	doom_bringer = "doom",
	furion = "nature's prophet",
	life_stealer = "lifestealer",
	skeleton_king = "wraith king",
	magnataur = "magnus",
	treant = "treant protector",
	centaur = "centaur warrunner",
	abyssal_underlord = "underlord",
	vengefulspirit = "vengeful spirit",
	antimage = "anti-mage",
	bex_bogg = "bex & bogg",
	bex = "bex & bogg",
	ringmaster = "ringmaster",
	dawnbreaker = "dawnbreaker",
}

local function parse_lobby_outcome(raw_or_tbl)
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

local function pcall1(fn, ...) local ok, r = pcall(fn, ...); return ok and r or nil end

local function read_engine_outcome(allow_hud_end)
	if GameRules and GameRules.GetLobbyObjectJson then
		local ok_l, raw_l = pcall(GameRules.GetLobbyObjectJson)
		if ok_l and type(raw_l) == "string" and raw_l ~= "" then
			local lout, lmid = parse_lobby_outcome(raw_l)
			if lout then
				local cur_mid = (match.match_id and match.match_id ~= 0) and tostring(match.match_id) or ""
				if cur_mid == "" or lmid == "" or lmid == "0" or lmid == cur_mid then
					return lout, "LobbyJSON"
				end
			end
		end
	end

	if Engine and Engine.IsInGame and Engine.IsInGame() and Entity and Entity.GetField then
		local gr = match.gr_ent
		if not (gr and Entities and Entities.Contains and Entities.Contains(gr)) then
			gr = nil
			if Entities and Entities.GetAll then
				local ok_e, ents = pcall(Entities.GetAll)
				if ok_e and type(ents) == "table" then
					for _, e in ipairs(ents) do
						local cn = pcall1(Entity.GetClassName, e)
						if cn == "CDOTAGamerulesProxy" then gr = e; match.gr_ent = e; break end
					end
				end
			end
		end
		if gr then
			for _, fld in ipairs({"m_pGameRules.m_nGameWinner", "m_nGameWinner"}) do
				local ok_w, w = pcall(Entity.GetField, gr, fld, false)
				if ok_w and type(w) == "number" then
					if w == 2 then return "win", "GameRulesWinner"
					elseif w == 3 then return "loss", "GameRulesWinner" end
				end
			end
		end
	end

	if allow_hud_end and Panorama and Panorama.GetPanelByName then
		local hud = pcall1(Panorama.GetPanelByName, "DotaHud", false)
		if hud then
			local win_c = pcall1(hud.FindChildTraverse, hud, "DarkCarnivalWinContainer")
			local ge = win_c and pcall1(win_c.GetParent, win_c) or pcall1(hud.FindChildTraverse, hud, "GameEndContainer")
			if ge and pcall1(ge.IsValid, ge) then
				local active = pcall1(ge.HasClass, ge, "ShowVictory") == true or pcall1(ge.IsVisible, ge) == true
				if active then
					if pcall1(ge.HasClass, ge, "RadiantWin") then return "win", "HudGameEndClass" end
					if pcall1(ge.HasClass, ge, "DireWin") then return "loss", "HudGameEndClass" end
					if win_c and pcall1(win_c.IsValid, win_c) then
						local vl = pcall1(win_c.FindChildTraverse, win_c, "DarkCarnivalVictoryLabel")
						local dl = pcall1(win_c.FindChildTraverse, win_c, "DarkCarnivalDefeatLabel")
						local v_vis = vl and pcall1(vl.IsValid, vl) and pcall1(vl.IsVisible, vl) == true
						local d_vis = dl and pcall1(dl.IsValid, dl) and pcall1(dl.IsVisible, dl) == true
						if v_vis and not d_vis then return "win", "HudGameEndLabel" end
						if d_vis and not v_vis then return "loss", "HudGameEndLabel" end
					end
				end
			end
		end
	end
	return nil, nil
end

local function read_post_game_ui(want_hero, want_persona, want_match_id, expect_diff, expect_dur)
	local info = {
		outcome = nil, dmg = 0, boss_dmg = 0, heal = 0, dur = 0, diff = 0,
		kills = 0, deaths = 0, gold = 0,
		has_dmg = false, has_heal = false, has_kills = false, has_deaths = false, has_gold = false,
		has_col = false, has_dc_pg = false, pg_mid = nil, last_stage = nil,
	}
	if not (Panorama and Panorama.GetPanelByName) then return info end

	local hero_raw = tostring(want_hero or match.hero or ""):lower()
	local hero_key = hero_raw:gsub("^npc_dota_hero_", "")
	local hero_short = hero_key:gsub("_", " ")
	local hero_lo = utf8_lo(hero_short)
	local hero_alias = HERO_DISPLAY_ALIASES[hero_key] or nil
	local pers_lo = utf8_lo(tostring(want_persona or ""))
	local want_mid_s = (want_match_id and tonumber(want_match_id) and tonumber(want_match_id) > 0) and tostring(want_match_id) or nil

	local function diff_from_text(lt)
		if lt:find("клоун", 1, true) or lt == "clown" then return 1 end
		if lt:find("джокер", 1, true) or lt == "joker" then return 2 end
		if lt:find("шут", 1, true) or lt == "jester" then return 3 end
		if lt:find("арлекин", 1, true) or lt:find("harlequin", 1, true) then return 4 end
		if lt:find("король кукол", 1, true) or lt:find("король марионет", 1, true) or lt:find("puppet king", 1, true) then return 5 end
		if lt:find("безум", 1, true) or lt:find("insanity", 1, true) then return 6 end
		return 0
	end

	local function panel_has_area(p)
		if not p or not p.GetBounds then return true end
		local ok_b, b = pcall(p.GetBounds, p)
		if not (ok_b and b) then return true end
		return (b.w or 0) >= 8 and (b.h or 0) >= 8
	end

	local function panel_fully_visible(p)
		local cur = p
		for _ = 1, 16 do
			if not cur then break end
			if not pcall1(cur.IsValid, cur) or pcall1(cur.IsVisible, cur) == false then return false end
			local pt = pcall1(cur.GetPanelType, cur)
			if pt == "DOTADashboard" or pt == "DOTAHud" then break end
			cur = pcall1(cur.GetParent, cur)
		end
		return panel_has_area(p)
	end

	local function find_by_class(root, cls_name, max_depth)
		local out = nil
		local seen = {}
		local function rec(p, d)
			if out or not p or d > (max_depth or 8) or seen[p] then return end
			seen[p] = true
			if not pcall1(p.IsValid, p) or pcall1(p.IsVisible, p) == false then return end
			if pcall1(p.HasClass, p, cls_name) then out = p; return end
			local n = pcall1(p.GetChildCount, p) or 0
			for i = 0, n - 1 do
				local ch = pcall1(p.GetChild, p, i)
				if ch then rec(ch, d + 1); if out then return end end
			end
		end
		rec(root, 0)
		return out
	end

	local function collect_by_class(root, cls_name, max_depth)
		local out = {}
		local seen = {}
		local function rec(p, d)
			if not p or d > (max_depth or 8) or seen[p] then return end
			seen[p] = true
			if not pcall1(p.IsValid, p) or pcall1(p.IsVisible, p) == false then return end
			if pcall1(p.HasClass, p, cls_name) then
				out[#out + 1] = p
				return
			end
			local n = pcall1(p.GetChildCount, p) or 0
			for i = 0, n - 1 do
				local ch = pcall1(p.GetChild, p, i)
				if ch then rec(ch, d + 1) end
			end
		end
		rec(root, 0)
		return out
	end

	local function first_label_text(root, max_depth)
		if not root then return "" end
		if pcall1(root.GetPanelType, root) == "Label" then
			return tostring(pcall1(root.GetText, root) or "")
		end
		local res = ""
		local function rec(p, d)
			if res ~= "" or not p or d > (max_depth or 4) then return end
			if not pcall1(p.IsValid, p) or pcall1(p.IsVisible, p) == false then return end
			if pcall1(p.GetPanelType, p) == "Label" then
				local t = pcall1(p.GetText, p)
				if type(t) == "string" and t:match("%S") then res = t; return end
			end
			local n = pcall1(p.GetChildCount, p) or 0
			for i = 0, n - 1 do
				local ch = pcall1(p.GetChild, p, i)
				if ch then rec(ch, d + 1); if res ~= "" then return end end
			end
		end
		rec(root, 0)
		return res
	end

	local function hero_text_matches(lt)
		if lt == "" or hero_lo == "" then return false end
		local strip = lt:gsub("^%(%d+%)%s*", ""):gsub("^%d+%s+", "")
		if lt == hero_lo or strip == hero_lo then return true end
		if hero_alias and (lt == hero_alias or strip == hero_alias) then return true end
		return false
	end

	local function parse_hero_card(card)
		local parsed_any = false

		local stat_rows = collect_by_class(card, "HeroStat", 6)
		for _, row in ipairs(stat_rows) do
			local rid = (pcall1(row.GetID, row) or ""):lower()
			local val_p = find_by_class(row, "HeroStatValue", 3)
			local val = val_p and parse_int_label(first_label_text(val_p, 2)) or nil
			if val ~= nil then
				if rid == "damagestat" or (pcall1(row.HasClass, row, "Damage") and not pcall1(row.HasClass, row, "BossDamage") and not pcall1(row.HasClass, row, "DamageTaken")) then
					info.dmg = val; info.has_dmg = true; parsed_any = true
				elseif rid == "bossdamagestat" or pcall1(row.HasClass, row, "BossDamage") then
					info.boss_dmg = val; parsed_any = true
				elseif rid == "killsstat" or pcall1(row.HasClass, row, "Kills") then
					info.kills = val; info.has_kills = true; parsed_any = true
				elseif rid == "healingstat" or pcall1(row.HasClass, row, "Healing") then
					info.heal = val; info.has_heal = true; parsed_any = true
				elseif rid == "goldearnedstat" or pcall1(row.HasClass, row, "GoldEarned") then
					info.gold = val; info.has_gold = true; parsed_any = true
				elseif rid == "deathsstat" or pcall1(row.HasClass, row, "Deaths") then
					info.deaths = val; info.has_deaths = true; parsed_any = true
				end
			end
		end

		if not parsed_any then
			local labels, cseen = {}, {}
			local function cw(p, d)
				if not p or d > 10 or cseen[p] or #labels > 140 then return end
				cseen[p] = true
				if not pcall1(p.IsValid, p) or pcall1(p.IsVisible, p) == false then return end
				if pcall1(p.GetPanelType, p) == "Label" then
					local t = pcall1(p.GetText, p)
					if type(t) == "string" then
						local clean = t:gsub("<[^>]+>", ""):match("^%s*(.-)%s*$") or ""
						if clean ~= "" then labels[#labels + 1] = {txt = clean, lo = utf8_lo(clean)} end
					end
				end
				local n = pcall1(p.GetChildCount, p) or 0
				for i = 0, n - 1 do
					local ch = pcall1(p.GetChild, p, i)
					if ch then cw(ch, d + 1) end
				end
			end
			cw(card, 0)
			local function apply_kv(lo, val)
				if val == nil then return end
				if lo == "урон" or lo == "damage" or lo == "total damage" or lo == "общий урон" or lo == "нанесённый урон" or lo == "damage dealt" then
					info.dmg = val; info.has_dmg = true; parsed_any = true
				elseif lo == "урон боссам" or lo == "boss damage" then
					info.boss_dmg = val; parsed_any = true
				elseif lo == "лечение" or lo == "healing" or lo == "healed" or lo == "исцеление" then
					info.heal = val; info.has_heal = true; parsed_any = true
				elseif lo == "убийства" or lo == "kills" or lo == "убито" then
					info.kills = val; info.has_kills = true; parsed_any = true
				elseif lo == "смерти" or lo == "deaths" then
					info.deaths = val; info.has_deaths = true; parsed_any = true
				elseif lo == "золото" or lo == "gold" or lo == "gold earned" or lo == "net worth" or lo == "общая ценность" then
					info.gold = val; info.has_gold = true; parsed_any = true
				end
			end
			for i, lbl in ipairs(labels) do
				local k_part, v_part = lbl.txt:match("^([^:]+):%s*(.+)$")
				if k_part and v_part then
					apply_kv(utf8_lo(k_part:match("^%s*(.-)%s*$") or ""), parse_int_label(v_part))
				end
				local next_lbl = labels[i + 1]
				if next_lbl then
					local nval = parse_int_label(next_lbl.txt)
					if nval ~= nil then apply_kv(lbl.lo, nval) end
				end
			end
		end
		if parsed_any then
			info.has_col = true
			info.has_dc_pg = true
		end
	end

	local dash = pcall1(Panorama.GetPanelByName, "DotaDashboard", false)
	if dash and pcall1(dash.IsValid, dash) then
		local pg_root = nil

		for _, anchor_id in ipairs({"HeroCards", "LeaveMatchButton", "AscensionBadge"}) do
			local anc = pcall1(dash.FindChildTraverse, dash, anchor_id)
			if anc and pcall1(anc.IsValid, anc) then
				local cur = anc
				for _ = 1, 10 do
					if not cur then break end
					local pt = pcall1(cur.GetPanelType, cur) or ""
					if pt == "DOTAPostGameDarkCarnival" or pcall1(cur.HasClass, cur, "PostGameContents") then
						local cand = (pt == "DOTAPostGameDarkCarnival") and cur or (pcall1(cur.GetParent, cur) or cur)
						if panel_fully_visible(cand) then pg_root = cand; break end
					end
					cur = pcall1(cur.GetParent, cur)
				end
				if pg_root then break end
			end
		end

		if not pg_root then
			local pages = pcall1(dash.FindChildTraverse, dash, "DashboardPages")
			if pages and pcall1(pages.IsValid, pages) then
				local function find_pg(p, d)
					if pg_root or not p or d > 5 then return end
					if not pcall1(p.IsValid, p) or pcall1(p.IsVisible, p) == false then return end
					if pcall1(p.GetPanelType, p) == "DOTAPostGameDarkCarnival" and panel_fully_visible(p) then
						pg_root = p; return
					end
					local n = pcall1(p.GetChildCount, p) or 0
					for i = 0, n - 1 do
						local ch = pcall1(p.GetChild, p, i)
						if ch then find_pg(ch, d + 1); if pg_root then return end end
					end
				end
				find_pg(pages, 0)
			end
		end

		if pg_root then
			info.has_dc_pg = true

			if pcall1(pg_root.HasClass, pg_root, "Victory") then
				info.outcome = "win"
			elseif pcall1(pg_root.HasClass, pg_root, "Defeat") then
				info.outcome = "loss"
			end
			if not info.outcome then
				local oc = find_by_class(pg_root, "OutcomeContainer", 6)
				local ol = oc and find_by_class(oc, "Outcome", 3) or nil
				local otxt = ol and utf8_lo(first_label_text(ol, 2):gsub("<[^>]+>", ""):match("^%s*(.-)%s*$") or "") or ""
				if otxt:find("^victory") or otxt:find("^побед") then
					info.outcome = "win"
				elseif otxt:find("^defeat") or otxt:find("^пораж") then
					info.outcome = "loss"
				end
			end

			local mid_p = find_by_class(pg_root, "MatchIDValue", 7)
			if mid_p then
				local mt = first_label_text(mid_p, 2)
				local mm = mt:match("(%d%d%d%d%d%d%d%d%d+)")
				if mm then info.pg_mid = mm end
			end

			local dur_c = find_by_class(pg_root, "GameDuration", 6)
			if dur_c then
				local gv = find_by_class(dur_c, "GameValue", 3)
				local sec = gv and parse_mmss(first_label_text(gv, 2)) or nil
				if sec and sec >= 30 and sec <= 14400 then info.dur = sec end
			end

			local asc = pcall1(pg_root.FindChildTraverse, pg_root, "AscensionBadge") or find_by_class(pg_root, "GameAscension", 6)
			if asc then
				local av = find_by_class(asc, "AscensionValue", 3)
				local av_n = av and parse_int_label(first_label_text(av, 2)) or nil
				if av_n and av_n >= 1 and av_n <= 6 then
					info.diff = av_n
				else
					local al = find_by_class(asc, "AscensionLabel", 3)
					local d_t = al and diff_from_text(utf8_lo(first_label_text(al, 2))) or 0
					if d_t > 0 then info.diff = d_t end
				end
			end

			local rrows = collect_by_class(pg_root, "PostGameRoundRow", 7)
			if #rrows > 0 then
				local last_r = rrows[#rrows]
				local en_p = find_by_class(last_r, "EncounterName", 3)
				local en_t = en_p and (first_label_text(en_p, 2):gsub("<[^>]+>", ""):match("^%s*(.-)%s*$") or "") or ""
				if en_t ~= "" then info.last_stage = en_t end
			end

			local cards = collect_by_class(pg_root, "PostGameHeroCard", 6)
			local best_card, best_score = nil, -1
			for _, card in ipairs(cards) do
				local score = 0
				if pcall1(card.HasClass, card, "LocalPlayer") or find_by_class(card, "LocalPlayer", 3) ~= nil then
					score = score + 100
				end
				local pn_p = pcall1(card.FindChildTraverse, card, "PlayerName") or find_by_class(card, "HeroCardPlayerName", 4)
				if pn_p and pers_lo ~= "" then
					local pn_lo = utf8_lo(first_label_text(pn_p, 3):gsub("<[^>]+>", ""):match("^%s*(.-)%s*$") or "")
					if pn_lo ~= "" and (pn_lo == pers_lo or (#pers_lo >= 3 and pn_lo:find(pers_lo, 1, true) ~= nil)) then
						score = score + 60
					end
				end
				local hn_p = find_by_class(card, "HeroName", 4)
				if hn_p then
					local hn_lo = utf8_lo(first_label_text(hn_p, 2):gsub("<[^>]+>", ""):match("^%s*(.-)%s*$") or "")
					if hero_text_matches(hn_lo) then score = score + 40 end
				end
				if score > best_score then
					best_score = score
					best_card = card
				end
			end
			if best_card and (best_score > 0 or #cards == 1) then
				parse_hero_card(best_card)
			end
		end

		if not info.outcome then
			local pm = pcall1(dash.FindChildTraverse, dash, "DarkCarnivalProgressMain")
			if pm and panel_fully_visible(pm) then
				local cur = pm
				for _ = 1, 4 do
					if not cur then break end
					if pcall1(cur.HasClass, cur, "DidWin") then info.outcome = "win"; info.has_dc_pg = true; break end
					if pcall1(cur.HasClass, cur, "DidLose") then info.outcome = "loss"; info.has_dc_pg = true; break end
					cur = pcall1(cur.GetParent, cur)
				end
			end
		end
	end

	info.dc_result = info.outcome

	if not info.outcome and Engine and Engine.IsInGame and Engine.IsInGame() == true then
		local eng_o = read_engine_outcome(true)
		if eng_o then info.outcome = eng_o end
	end

	local empty = {
		outcome = nil, dmg = 0, boss_dmg = 0, heal = 0, dur = 0, diff = 0,
		kills = 0, deaths = 0, gold = 0,
		has_dmg = false, has_heal = false, has_kills = false, has_deaths = false, has_gold = false,
		has_col = false, has_dc_pg = false, pg_mid = info.pg_mid, last_stage = nil,
	}

	if want_mid_s and info.pg_mid and info.pg_mid ~= want_mid_s then
		return empty
	end
	local mid_exact = (want_mid_s ~= nil and info.pg_mid ~= nil and info.pg_mid == want_mid_s)

	if not mid_exact and expect_diff and expect_diff > 0 and info.diff > 0 and info.diff ~= expect_diff then
		return empty
	end

	if not mid_exact and expect_dur and expect_dur > 90 and info.dur > 0 and math.abs(info.dur - expect_dur) > math.max(240, expect_dur * 0.40) then
		return empty
	end
	if not info.has_dc_pg and not info.has_col and info.dmg == 0 and info.dur == 0 and info.kills == 0 then
		info.diff = 0
	end
	return info
end

local function send_match_log(outcome, pg_info, snap_override)
	local snap = snap_override or match
	if not snap_override and match.logged then return end
	if not ui.log_matches:Get() then return end
	local key = get_tg_key()
	if key == "" or get_base_url() == "" then return end

	local mid = (snap.match_id and snap.match_id ~= 0) and tostring(snap.match_id) or ("local_" .. tostring(os.time()))
	if match.sent_mid == mid then return end
	if not snap_override then match.logged = true end
	match.sent_mid = mid

	local pg = type(pg_info) == "table" and pg_info or {}
	local dur = (pg.dur and pg.dur > 0) and pg.dur or 0
	if dur <= 0 then

		dur = math.max(snap.max_dota_time or 0, snap.max_play_time or 0, snap_override and 0 or read_dota_duration())
	end
	if dur <= 0 and not snap_override and snap.start_gt and GameRules and GameRules.GetGameTime then
		local ok_g, gt = pcall(GameRules.GetGameTime)
		if ok_g and type(gt) == "number" and gt > snap.start_gt then dur = gt - snap.start_gt end
	end
	if dur <= 0 and snap.start_wall then
		dur = math.max(0, (snap.end_wall or os.clock()) - snap.start_wall)
	end

	local dmg, src = 0, ""
	local hurt_d = snap.hurt_dmg or 0
	local tp_d = snap.tp_dmg or 0
	local ui_d = pg.dmg or 0
	if pg.has_col and pg.has_dmg and ui_d > 0 then
		dmg, src = ui_d, "PostGame"
	elseif ui_d >= hurt_d and ui_d >= tp_d and ui_d > 0 then
		dmg, src = ui_d, "PostGame"
	elseif hurt_d >= tp_d and hurt_d > 0 then
		dmg, src = hurt_d, "CombatLog"
	elseif tp_d > 0 then
		dmg, src = tp_d, "TeamPlayer"
	end

	local heal = (pg.has_col and pg.has_heal) and pg.heal or math.max(snap.healing or 0, pg.heal or 0)

	local kills = (pg.has_col and pg.has_kills) and pg.kills
		or math.max(snap.lasthits or 0, snap.kills or 0, pg.kills or 0)

	local deaths = (pg.has_col and pg.has_deaths) and pg.deaths
		or math.max(snap.real_deaths or 0, snap.deaths or 0)
	local networth = (pg.has_col and pg.has_gold and (pg.gold or 0) > 0) and pg.gold
		or math.max(snap.networth or 0, pg.gold or 0)
	local diff = (pg.has_dc_pg and pg.diff and pg.diff > 0 and (pg.pg_mid == mid or not snap.diff_hud)) and pg.diff
		or ((snap.diff_hud and tonumber(snap.diff) and tonumber(snap.diff) > 0) and tonumber(snap.diff))
		or ((pg.diff and pg.diff > 0) and pg.diff)
		or (tonumber(snap.diff) or 0)

	local sid = get_steam_info()
	local sv_cnt, rl_cnt, h5_cnt = ACH.counts()

	if outcome == "win" and diff >= 5 and snap.hero ~= "" then
		ACH.mark_diff5(snap.hero)
		sv_cnt, rl_cnt, h5_cnt = ACH.counts()
	end
	if outcome == "win" then
		ACH.commit_pending_souvenirs()
		sv_cnt, rl_cnt, h5_cnt = ACH.counts()
	end

	local d5_list = {}
	for h, done in pairs(ACH.diff5_heroes or {}) do
		if done then d5_list[#d5_list + 1] = h end
	end
	table.sort(d5_list)

	post_json("/api/match/log", {
		key = key,
		match_id = mid,
		steam_id = sid,
		outcome = outcome or "unknown",
		hero = snap.hero ~= "" and snap.hero or "unknown",
		difficulty = diff,
		duration_sec = math.floor(dur),
		damage_dealt = math.floor(dmg),
		damage_source = src,
		healing = math.floor(heal),
		kills = kills,
		deaths = deaths,
		assists = snap.assists or 0,
		networth = math.floor(networth),
		stage = (snap.stage and snap.stage ~= "" and snap.stage) or pg.last_stage or "",
		death_stage = snap.death_stage or "",
		death_cause = snap.death_cause or {},
		unused_saves = snap.unused_saves or {},
		death_log = snap.death_log or {},
		team_auras = snap.team_auras or {},
		boss_stats = snap.boss_stats or {},
		souvenirs_n = sv_cnt,
		relics_n = rl_cnt,
		diff5_n = h5_cnt,
		diff5_heroes = d5_list,
		teammates = snap.teammates or {},
	}, function(ok, _d, code)
		Log.Write(ok and string.format("[DC-TG] Лог матча отправлен (outcome=%s, diff=%d, dmg=%d [%s], heal=%d, dur=%ds)",
			tostring(outcome), diff, math.floor(dmg), src, math.floor(heal), math.floor(dur))
			or ("[DC-TG] Ошибка отправки лога матча: " .. tostring(code)))
	end, "dc_tg_match_log")
end

local last_bug_sent_t = 0
local function send_bug_report(trigger)
	local t = os.clock()
	if t - last_bug_sent_t < 3.0 then return end
	last_bug_sent_t = t
	local key = get_tg_key()
	if key == "" or get_base_url() == "" then
		Log.Write("[DC-Bug] Привяжите TG Key в Лобби -> Telegram и пати, чтобы отправлять баг-репорты!")
		return
	end
	local sid, aid, pname = get_steam_info()
	local in_game = Engine and Engine.IsInGame and Engine.IsInGame() == true
	local hero = in_game and Heroes and Heroes.GetLocal and Heroes.GetLocal() or nil
	local hname = match.hero
	local pos_str, hp_str, mp_str, lvl = "", "", "", 0
	local inv = {}
	if hero and Entity.IsEntity(hero) then
		local ok_hn, hn = pcall(NPC.GetUnitName, hero)
		if ok_hn and type(hn) == "string" and hn ~= "" then hname = hn end
		local ok_p, p = pcall(Entity.GetAbsOrigin, hero)
		if ok_p and p then pos_str = string.format("%.0f, %.0f, %.0f", p.x, p.y, p.z) end
		local ok_hp, hp = pcall(Entity.GetHealth, hero)
		local ok_mhp, mhp = pcall(Entity.GetMaxHealth, hero)
		if ok_hp and ok_mhp then hp_str = string.format("%d/%d", math.floor(hp), math.floor(mhp)) end
		local ok_mp, mp = pcall(NPC.GetMana, hero)
		local ok_mmp, mmp = pcall(NPC.GetMaxMana, hero)
		if ok_mp and ok_mmp then mp_str = string.format("%d/%d", math.floor(mp), math.floor(mmp)) end
		local ok_lv, lv = pcall(NPC.GetCurrentLevel, hero)
		if ok_lv and lv then lvl = lv end
		for slot = 0, 8 do
			local it = NPC.GetItemByIndex(hero, slot)
			if it and Entity.IsAbility(it) then
				local ok_in, inm = pcall(Ability.GetName, it)
				if ok_in and type(inm) == "string" then inv[#inv + 1] = inm:gsub("^item_", "") end
			end
		end
	end
	local obj_parts = {}
	if type(shared.cur_objectives) == "table" then
		for k, v in pairs(shared.cur_objectives) do
			obj_parts[#obj_parts + 1] = tostring(k) .. (v and "+" or "-")
		end
		table.sort(obj_parts)
	end
	local note = trim(ui.bug_note and ui.bug_note:Get() or "")
	local logs = {}
	local ring = shared.dbg_ring
	if ring and (ring.n or 0) > 0 then
		for i = math.max(1, ring.n - 199), ring.n do logs[#logs + 1] = ring[(i - 1) % 2000 + 1] end
	end
	post_json("/api/bugreport", {
		key = key,
		steam_id = sid,
		account_id = aid,
		persona_name = pname,
		trigger = trigger or "keybind",
		in_game = in_game,
		match_id = match.match_id ~= 0 and tostring(match.match_id) or "",
		hero = hname ~= "" and hname or "menu",
		level = lvl,
		hp = hp_str,
		mp = mp_str,
		pos = pos_str,
		difficulty = tonumber(match.diff) or 0,
		duration_sec = math.floor(math.max(match.max_dota_time or 0, read_dota_duration())),
		stage = shared.run_stage or match.stage or "",
		death_stage = match.death_stage or "",
		death_cause = match.death_cause or {},
		unused_saves = match.unused_saves or {},
		team_auras = match.team_auras or {},
		task = tostring(shared.cur_task or "") .. ((shared.cur_detail and shared.cur_detail ~= "") and (" (" .. tostring(shared.cur_detail) .. ")") or ""),
		objectives = table.concat(obj_parts, " "),
		items = inv,
		recent_logs = logs,
		comment = note,
		version = DC_VERSION,
	}, function(ok, data, code)
		if ok then
			local rid = data and data.report_id or "?"
			Log.Write(string.format("[DC-Bug] Баг-репорт #%s отправлен (последние %d строк лога)! Ответьте (Reply) на сообщение бота в Telegram чтобы добавить комментарий.", tostring(rid), #logs))
			if ui.bug_note and ui.bug_note.Set and note ~= "" then pcall(ui.bug_note.Set, ui.bug_note, "") end
		else
			Log.Write("[DC-Bug] Ошибка отправки баг-репорта: " .. tostring(code))
		end
	end, "dc_tg_bug")
end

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

local function invalidate_party_sync()
	gc_party.revision = (gc_party.revision or 0) + 1
	gc_party.force_sync = true
end
local function account_access(sid)
	if access.owner ~= sid then
		access.owner, access.report, access.badge_at = sid, nil, nil
		access.limits, access.rejected, access.queue, access.next_refresh = {}, {}, nil, 0
		auth.want_accept_from, gc_party.pending_accept_pid = nil, nil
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
			auth.want_accept_from, gc_party.pending_accept_pid = nil, nil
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

local function parse_gc_party_json(tbl)
	if type(tbl) ~= "table" then return end
	if tbl.party_id or tbl.leader_id or type(tbl.member_ids) == "table" or type(tbl.members) == "table" then
		local prev_pid = gc_party.party_id
		if tbl.party_id then gc_party.party_id = tostring(tbl.party_id) end
		if tbl.leader_id then gc_party.leader_id = tostring(tbl.leader_id) end
		gc_party.state = gc_party.normalize_party_state(tbl.state)
		if gc_party.state == "FINDING_MATCH" or gc_party.state == "IN_MATCH" or (prev_pid and gc_party.party_id and prev_pid ~= gc_party.party_id) then
			gc_party.queue_fail = nil
		end
		local my_sid, _, my_name = get_steam_info()
		account_access(my_sid)
		local list = {}

		local limits = {}

		if type(tbl.member_ids) == "table" and #tbl.member_ids > 0 then
			local aligned = type(tbl.members) == "table" and #tbl.members == #tbl.member_ids
			for i, raw_sid in ipairs(tbl.member_ids) do
				local sid = tostring(raw_sid or "")
				if sid ~= "" and sid ~= "0" then
					local details = aligned and tbl.members[i]
					if type(details) == "table" and tostring(details.steam_id or details.member_id or sid) == sid then
						local limit = carnival_limit(details)
						if limit then limits[sid] = limit end
					end
					list[#list + 1] = {
						steam_id = sid,
						name = (sid == my_sid and my_name ~= "") and my_name or sid,
						is_leader = (sid == tostring(gc_party.leader_id or "")),
					}
				end
			end
		elseif type(tbl.members) == "table" then
			for _, m in ipairs(tbl.members) do
				local sid = type(m) == "table" and (m.steam_id or m.member_id) or nil
				if sid then
					local s = tostring(sid)
					local limit = carnival_limit(m)
					if limit then limits[s] = limit end
					list[#list + 1] = {
						steam_id = s,
						name = tostring(m.name or ((s == my_sid and my_name ~= "") and my_name or s)),
						is_leader = (s == tostring(gc_party.leader_id or "")),
					}
				end
			end
		end
		if #list > 0 then
			observe_personal_level(my_sid, limits[my_sid], "party_event")
			limits[my_sid] = access.limits[my_sid]
			local prev_n = #gc_party.members
			local ids = {tostring(gc_party.party_id), tostring(gc_party.leader_id)}
			for _, m in ipairs(list) do ids[#ids + 1] = m.steam_id end
			local roster = table.concat(ids, ":")
			if gc_party.roster ~= roster then
				gc_party.roster = roster
				invalidate_party_sync()
			end
			gc_party.members = list
			local present = {[my_sid] = true}
			for _, m in ipairs(list) do present[m.steam_id] = true end
			access.limits = limits
			for sid in pairs(access.rejected) do
				if not present[sid] or prev_pid ~= gc_party.party_id then access.rejected[sid] = nil end
			end
			access.dirty = true
			if prev_n ~= #list then access.next_refresh = 0 end
			for _, m in ipairs(list) do
				gc_party.outgoing[m.steam_id], gc_party.unconfirmed[m.steam_id] = nil, nil
				if not access.rejected[m.steam_id] then gc_party.skipped[m.steam_id] = nil end
			end
			if gc_party.leader_id and gc_party.leader_id ~= my_sid then gc_party.outgoing, gc_party.unconfirmed = {}, {} end
			if #list >= 2 then
				gc_party.invites = {}
				gc_party.pending_accept_pid = nil
				auth.want_accept_from = nil
			end
			local sig = tostring(gc_party.party_id) .. ":" .. tostring(gc_party.leader_id) .. ":" .. tostring(#list) .. ":" .. tostring(gc_party.state)
			if sig ~= gc_party.last_logged_sig then
				gc_party.last_logged_sig = sig
				Log.Write(string.format("[DC-Party] GC Party: id=%s leader=%s members=%d state=%s",
					tostring(gc_party.party_id), tostring(gc_party.leader_id), #list, tostring(gc_party.state or "")))
			end
		end
	end
end

local act_cd = {kicked = {}, declined = {}, accept = 0, accept_pid = "", accept_tries = 0, leave = 0, last_leave_seq = 0, wrong_q = 0, dash_q_scan = 0}

local function parse_gc_invite_json(tbl)
	if type(tbl) ~= "table" then return end

	local pid = tbl.group_id or tbl.party_id
	if pid and tostring(pid) ~= "" and tostring(pid) ~= "0" then
		local spid = tostring(pid)
		local sid = tostring(tbl.sender_id or "")
		local sname = tostring(tbl.sender_name or "")
		local entry = {
			party_id = spid,
			sender_id = sid,
			sender_name = sname,
			invite_gid = tostring(tbl.invite_gid or ""),
			ts = os.clock(),
		}
		local updated = false
		for i, inv in ipairs(gc_party.invites) do
			if inv.party_id == spid then
				if act_cd.accept_pid == spid and inv.invite_gid ~= entry.invite_gid then
					act_cd.accept_pid = ""
				end
				gc_party.invites[i] = entry
				updated = true
				break
			end
		end
		if not updated then
			if act_cd.accept_pid == spid then act_cd.accept_pid = "" end
			gc_party.invites[#gc_party.invites + 1] = entry
		end
		Log.Write(string.format("[DC-Party] Получен GC инвайт: party_id=%s от %s (%s)", spid, sname, sid))

		if Engine and Engine.IsInGame and Engine.IsInGame() == true then
			if (ui.party_on and ui.party_on:Get() == true) or auth.remote_search then
				gc_party.pending_decline_pid = spid
			end
			return
		end

		if sid ~= "" and gc_party.is_peer_avoided and gc_party.is_peer_avoided(sid) then
			Log.Write(string.format("[DC-Party] Игнорируем инвайт от %s (%s) — в списке избегания (не-ивент поиск)", sname, sid))
			return
		end

		if auth.want_accept_from and os.clock() <= (auth.want_accept_until or 0) then
			if sid == auth.want_accept_from then
				gc_party.pending_accept_pid = spid
			end
		end
	end
end

local function decode_proto_b64(proto, b64)
	if type(b64) ~= "string" or b64 == "" or not (protobuf and protobuf.decodeToJSONfromString) then return nil, nil end

	local ok, inner = pcall(protobuf.decodeToJSONfromString, proto, b64)
	if ok and type(inner) == "string" and inner ~= "" then
		local parsed = j_decode(inner)
		if type(parsed) == "table" and next(parsed) ~= nil then
			return parsed, inner
		end
	end

	local raw_bin = (net and net.from_base64) and net.from_base64(b64) or nil
	if type(raw_bin) == "string" and #raw_bin > 0 then
		local ok2, inner2 = pcall(protobuf.decodeToJSONfromString, proto, raw_bin)
		if ok2 and type(inner2) == "string" and inner2 ~= "" then
			local parsed2 = j_decode(inner2)
			if type(parsed2) == "table" and next(parsed2) ~= nil then
				return parsed2, inner2
			end
		end
	end
	return nil, nil
end

local function decode_so_object(type_id, obj_data, is_remove)
	local tid = tonumber(type_id)
	if not tid then return end
	if is_remove then
		if tid == 2003 then
			gc_party.party_id, gc_party.leader_id, gc_party.state, gc_party.members = nil, nil, nil, {}
			gc_party.roster = nil
			invalidate_party_sync()
			gc_party.queue_fail = nil
			gc_party.last_logged_sig = nil
			Log.Write("[DC-Party] GC Party удалена (SO remove 2003)")
		elseif tid == 2006 then
			local b64_list = (type(obj_data) == "table") and obj_data or (obj_data and {obj_data} or {})
			local identified = false
			for _, b64 in ipairs(b64_list) do
				local parsed = decode_proto_b64("CSODOTAPartyInvite", b64)
				local rpid = parsed and tostring(parsed.group_id or parsed.party_id or "") or ""
				if rpid ~= "" and rpid ~= "0" then
					identified = true
					for i = #gc_party.invites, 1, -1 do
						if gc_party.invites[i].party_id == rpid then
							table.remove(gc_party.invites, i)
						end
					end
				end
			end
			if not identified then
				gc_party.invites = {}
			end
		end
		return
	end
	if tid ~= 2002 and tid ~= 2003 and tid ~= 2004 and tid ~= 2006 then return end
	local proto = (tid == 2002 and "CSODOTAGameAccountClient")
		or (tid == 2003 and "CSODOTAParty")
		or (tid == 2004 and "CSODOTALobby")
		or "CSODOTAPartyInvite"
	local b64_list = (type(obj_data) == "table") and obj_data or {obj_data}
	for _, b64 in ipairs(b64_list) do
		local parsed, inner = decode_proto_b64(proto, b64)
		if parsed then
			if tid == 2002 then
				gc_party.parse_account_client(parsed)
			elseif tid == 2003 then
				gc_party.last_party_json = inner
				parse_gc_party_json(parsed)
				if gc_party.is_auto_party_active and gc_party.is_auto_party_active() then
					local bad_q, bad_desc = gc_party.check_search_mode(parsed, true)
					if bad_q then
						gc_party.pending_wrong_action = {
							mode = bad_desc or "non-Event",
							leader = tostring(parsed.leader_id or gc_party.leader_id or ""),
							from_lobby = false,
						}
					end
				end
			elseif tid == 2004 then
				if gc_party.is_auto_party_active and gc_party.is_auto_party_active() then
					local bad_l, bad_ldesc = gc_party.check_lobby_mode(parsed)
					if bad_l then
						gc_party.pending_wrong_action = {
							mode = bad_ldesc or "non-Event lobby",
							leader = tostring(gc_party.leader_id or ""),
							from_lobby = true,
						}
					end
				end
				local lout, lmid = parse_lobby_outcome(parsed)
				if lmid and lmid ~= "" and lmid ~= "0" and match.match_id == 0 and match.active then
					local mid_n = tonumber(lmid)
					if mid_n and mid_n > 0 then match.match_id = mid_n end
				end
				local current_id = tostring(match.match_id or 0)
				if lout and (current_id == "0" or lmid == "" or lmid == current_id) then
					match.lobby_outcome = lout
					match.lobby_outcome_mid = lmid or ""
					if match.active then match.in_game_outcome = lout end
					if match.pending_post and not match.pending_post.snap.in_game_outcome then
						local pmid = tostring(match.pending_post.snap.match_id or "")
						if pmid == "" or pmid == "0" or lmid == "" or lmid == pmid then
							match.pending_post.snap.in_game_outcome = lout
						end
					end
				end
			else
				gc_party.last_invite_json = inner
				parse_gc_invite_json(parsed)
			end
		end
	end
end

local dash_cache = {}
local function dash_root()
	local dash = dash_cache.dash
	if not (dash and pcall1(dash.IsValid, dash)) then
		dash = pcall1(Panorama.GetPanelByName, "DotaDashboard", false)
		dash_cache = {dash = dash}
	end
	return dash
end
local function cached_dash_child(dash, id, pcall1)
	local p = dash_cache[id]
	if p and pcall1(p.IsValid, p) then return p end

	local miss_k = id .. "_miss"
	local tc = os.clock()
	if p == false and (dash_cache[miss_k] or 0) > tc then return nil end
	p = pcall1(dash.FindChildTraverse, dash, id)
	if p then
		dash_cache[id] = p
		dash_cache[miss_k] = nil
	else
		dash_cache[id] = false
		dash_cache[miss_k] = tc + 15.0
	end
	return p
end

local function read_party_snapshot()
	local sid, _, pname = get_steam_info()
	if #gc_party.members >= 1 then
		return {
			party_id = gc_party.party_id or "",
			state = gc_party.state or "UI",
			from_gc = true,
			size = #gc_party.members,
			is_leader = (gc_party.leader_id == sid) or (#gc_party.members <= 1),
			members = gc_party.members,
			pending_invites = gc_party.invites,
		}
	end

	local members = {}
	local invites = {}
	local is_leader = true
	if Panorama and Panorama.GetPanelByName then
		local dash = dash_root()
		if dash and pcall1(dash.IsValid, dash) then
			local pm = cached_dash_child(dash, "PartyMembers", pcall1)
			if pm and pcall1(pm.IsValid, pm) and pcall1(pm.IsVisible, pm) == true then
				local cnt = 0
				local n = pcall1(pm.GetChildCount, pm) or 0
				for i = 0, n - 1 do
					local ch = pcall1(pm.GetChild, pm, i)
					if ch and pcall1(ch.IsValid, ch) and pcall1(ch.IsVisible, ch) == true then
						local cls = pcall1(ch.GetClassList, ch) or {}
						local empty = false
						for _, c in ipairs(cls) do
							local lc = c:lower()
							if lc:find("empty", 1, true) or lc:find("placeholder", 1, true) or lc:find("add", 1, true) or lc == "hidden" then
								empty = true
							end
						end
						if not empty then
							cnt = cnt + 1
							members[#members + 1] = {steam_id = cnt == 1 and sid or ("slot_" .. cnt), name = cnt == 1 and pname or ("Slot " .. cnt), is_leader = false}
						end
					end
				end
			end
			if #members > 1 then

				is_leader = false
				local wt = cached_dash_child(dash, "WeekendTourneySetup", pcall1)
				if wt and pcall1(wt.IsValid, wt) then
					if pcall1(wt.HasClass, wt, "LocalPlayerIsPartyLeader") == true then
						is_leader = true
					elseif pcall1(wt.HasClass, wt, "InParty") == true then
						is_leader = false
					end
				end
			end
			local inv_sec = cached_dash_child(dash, "PendingInvitesSection", pcall1)
			if inv_sec and pcall1(inv_sec.IsValid, inv_sec) and not pcall1(inv_sec.HasClass, inv_sec, "Hidden") and pcall1(inv_sec.IsVisible, inv_sec) == true then
				local inv_lbl = cached_dash_child(dash, "PendingInvitesLabel", pcall1)
				local txt = (inv_lbl and pcall1(inv_lbl.IsValid, inv_lbl) and pcall1(inv_lbl.GetPanelType, inv_lbl) == "Label") and pcall1(inv_lbl.GetText, inv_lbl) or ""
				local inv_n = tonumber(tostring(txt):match("(%d+)")) or 1
				if inv_n > 0 then
					invites[1] = {party_id = "", count = inv_n}
				end
			end
		end
	end
	if #members == 0 then
		members[1] = {steam_id = sid, name = pname, is_leader = true}
	else
		members[1].is_leader = is_leader
	end
	for _, iv in ipairs(gc_party.invites or {}) do invites[#invites + 1] = iv end
	return {
		party_id = gc_party.party_id or "",
		state = "",
		from_gc = false,
		size = #members,
		is_leader = is_leader,
		members = members,
		pending_invites = invites,
	}
end

local aq_state = {widget = nil, diff_widget = nil, last_set = nil, last_diff = nil, warned_missing = false}
local function get_aq_widget()
	if not aq_state.widget then
		local ok, w = pcall(Menu.Find, "Miscellaneous", "Other", "Auto Queue", "Main", "General", "Enable")
		if ok and w then aq_state.widget = w end
	end
	return aq_state.widget
end

local function get_aq_diff_widget()
	if not aq_state.diff_widget then
		local ok, w = pcall(Menu.Find, "Miscellaneous", "Other", "Auto Queue", "Main", "General", "Difficulties")
		if ok and w then aq_state.diff_widget = w end
	end
	return aq_state.diff_widget
end

local function apply_auto_queue_difficulty(diff_1based)
	local d = math.max(1, math.min(6, math.floor(tonumber(diff_1based) or ((ui.diff and ui.diff:Get() or 4) + 1))))
	local w = get_aq_diff_widget()
	if not w then return false end
	local items = nil
	if w.List then
		local ok_l, lst = pcall(w.List, w)
		if ok_l and type(lst) == "table" and #lst > 0 then items = lst end
	end
	if items and #items < d then return false end
	local idx1 = d
	local target_name = (items and items[idx1]) or tostring(idx1)
	local ok_g, cur = pcall(w.Get, w)
	if ok_g and type(cur) == "number" then

		local idx0 = idx1 - 1
		if cur ~= idx0 then
			if not pcall(w.Set, w, idx0) then return false end
			local ok_read, selected = pcall(w.Get, w)
			if not ok_read or selected ~= idx0 then return false end
			aq_state.last_diff = idx1
			Log.Write(string.format("[DC-Party] Auto Queue Difficulties -> %s (D%d)", tostring(target_name), idx1))
		end
		return true
	end
	if items then

		local changed = false
		for i, name in ipairs(items) do
			local want = (i == idx1)
			local ok_i, on = pcall(w.Get, w, name)
			if not ok_i or on ~= want then
				changed = true
				if w.Set then pcall(w.Set, w, name, want) end
			end
		end
		if changed and w.Update then
			local ok_chk, target_on = pcall(w.Get, w, target_name)
			if not ok_chk or target_on ~= true then
				pcall(w.Update, w, items, {target_name})
			end
		end
		if changed or aq_state.last_diff ~= idx1 then
			aq_state.last_diff = idx1
			Log.Write(string.format("[DC-Party] Auto Queue Difficulties -> %s (D%d)", tostring(target_name), idx1))
		end
		for i, name in ipairs(items) do
			local ok, on = pcall(w.Get, w, name)
			if not ok or on ~= (i == idx1) then return false end
		end
		return true
	end
	return false
end

local function apply_auto_queue(want_on, target_diff, reason)
	if not ui.manage_aq:Get() then return end
	aq_state.sp = aq_state.sp or PAGES.find(PAGES.main, "Self-Play", "Enable")
	if want_on and aq_state.sp and not aq_state.sp:Get() then want_on, reason = false, "Self-Play выключен" end
	if want_on and not apply_auto_queue_difficulty(target_diff or ((ui.diff and ui.diff:Get() or 4) + 1)) then
		want_on, reason = false, "не удалось выставить выбранную сложность"
		if not aq_state.warned_diff then Log.Write("[DC-Party] Auto Queue OFF, " .. reason) end
		aq_state.warned_diff = true
	else
		aq_state.warned_diff = nil
	end
	local w = get_aq_widget()
	if not w then
		if not aq_state.warned_missing then
			aq_state.warned_missing = true
			Log.Write("[DC-Party] Виджет Umbrella Auto Queue не найден (Miscellaneous -> Other -> Auto Queue -> Main -> General -> Enable)")
		end
		return
	end
	local ok_g, cur = pcall(w.Get, w)
	if ok_g and cur ~= want_on then
		pcall(w.Set, w, want_on)
		aq_state.last_set = want_on
		local why = reason or (want_on and "пати собрана, вы лидер" or "добор пати")
		Log.Write(string.format("[DC-Party] Auto Queue -> %s (%s)", want_on and "ON" or "OFF", why))
	end
end

local function run_dash_js(js, root_name)
	if not (Panorama and Panorama.GetPanelByName and Engine and Engine.RunScript) then return false end
	local ok_d, root = pcall(Panorama.GetPanelByName, root_name or "DotaDashboard", false)
	if ok_d and root then
		local ok_r, result = pcall(Engine.RunScript, js, root)
		return ok_r and result ~= false
	end
	return false
end

local function cancel_party_invite(sid)
	if not (protobuf and protobuf.encodeFromJSON and GC and GC.SendMessage) then return false end
	local payload = j_encode({invited_steamids = {sid}})
	if not payload then return false end
	local ok, req = pcall(protobuf.encodeFromJSON, "CMsgDOTACancelGroupInvites", payload)
	if not (ok and req and req.binary and (tonumber(req.size) or 0) > 0) then return false end
	local called, result = pcall(GC.SendMessage, req.binary, 7589, req.size)
	return called and result ~= false
end

local function reset_party_search()
	gc_party.outgoing, gc_party.skipped, gc_party.unconfirmed = {}, {}, {}
	access.rejected, access.queue = {}, nil
end

local function update_search_settings(diff, size)
	if gc_party.search_diff and (gc_party.search_diff ~= diff or gc_party.search_size ~= size) then

		for sid in pairs(gc_party.outgoing) do cancel_party_invite(sid) end
		gc_party.outgoing, gc_party.unconfirmed = {}, {}
		auth.want_accept_from, gc_party.pending_accept_pid = nil, nil
		access.queue = nil
		invalidate_party_sync()
		if gc_party.is_auto_party_active() then apply_auto_queue(false, nil, "изменены параметры поиска") end
	end
	gc_party.search_diff, gc_party.search_size = diff, size
end

local function invite_via_gc(sid, deadline)
	local cver = get_client_version()
	if protobuf and protobuf.encodeFromJSON and GC and GC.SendMessage then
		local payload = j_encode({steam_id = sid, client_version = cver})
		if payload then
			local ok, req = pcall(protobuf.encodeFromJSON, "CMsgInviteToParty", payload)
			if ok and req and req.binary then
				local ok_s = send_versioned(req, 4501)
				if ok_s then gc_party.outgoing[sid] = deadline end
				Log.Write(string.format("[DC-Party] Отправлен GC инвайт (4501) игроку %s (ver=%d, size=%s, ok=%s)",
					sid, cver, tostring(req.size), tostring(ok_s)))
				return ok_s
			else
				Log.Write("[DC-Party] Ошибка encode CMsgInviteToParty: " .. tostring(req))
			end
		end
	end
	return false
end

function gc_party.invitation_created(tbl)
	local sid = tostring(tbl.steam_id or "")
	if not gc_party.outgoing[sid] then return end
	gc_party.unconfirmed[sid] = nil
	if tbl.user_offline == true then
		gc_party.outgoing[sid] = nil
		gc_party.avoid_peers[sid] = os.clock() + 30
		gc_party.force_sync = true
		Log.Write("[DC-Party] Игрок офлайн, ждём замену")
	end
end

local function tick_outgoing_invites(t, in_game)
	if not next(gc_party.outgoing) and not next(gc_party.skipped) then return end
	if in_game or not gc_party.is_auto_party_active() then
		reset_party_search()
		return
	end
	local my_sid = get_steam_info()
	for sid, deadline in pairs(gc_party.outgoing) do
		local check = gc_party.unconfirmed[sid]
		if #gc_party.members >= get_target_size()
			or (#gc_party.members >= 2 and gc_party.leader_id and gc_party.leader_id ~= "" and gc_party.leader_id ~= my_sid)
			or gc_party.state == "FINDING_MATCH" or gc_party.state == "IN_MATCH" then
			gc_party.outgoing[sid], gc_party.unconfirmed[sid] = nil, nil
			cancel_party_invite(sid)
		elseif t >= deadline then
			gc_party.outgoing[sid], gc_party.unconfirmed[sid] = nil, nil
			gc_party.skipped[sid] = true
			gc_party.force_sync = true
			local sent = cancel_party_invite(sid)
			Log.Write("[DC-Party] Нет входа за 15 с, ищем замену. Отмена инвайта: " ..
				(sent and "запрошена" or "ошибка отправки"))
		elseif check and t >= check then
			gc_party.unconfirmed[sid] = nil
			if not gc_party.is_peer_avoided(sid) then
				Log.Write("[DC-Party] За 3 с нет подтверждения приглашения, одна повторная отправка через GC")
				invite_via_gc(sid, deadline)
			end
		end
	end
end

local function send_party_invite(target_sid)
	local sid = tostring(target_sid or "")
	local my_sid = get_steam_info()
	if not sid:match("^%d+$") or sid == "0" or sid == my_sid or not gc_party.is_auto_party_active()
		or gc_party.outgoing[sid] or gc_party.is_peer_avoided(sid) or #gc_party.members >= get_target_size()
		or gc_party.state == "FINDING_MATCH" or gc_party.state == "IN_MATCH" then return false end

	if #gc_party.members >= 2 and gc_party.leader_id and gc_party.leader_id ~= "" and gc_party.leader_id ~= my_sid then
		return false
	end

	for _, m in ipairs(gc_party.members or {}) do
		if tostring(m.steam_id or "") == sid then return false end
	end
	local deadline = os.clock() + 15.0

	local js = string.format("(function(){try{$.DispatchEvent('DOTAInviteToParty','%s');}catch(e){}})();", sid)
	local pan_ok = run_dash_js(js, "DotaDashboard")
	if pan_ok then
		gc_party.outgoing[sid] = deadline
		gc_party.unconfirmed[sid] = os.clock() + 3
		Log.Write("[DC-Party] Запрошен Panorama инвайт, ждём подтверждения GC для " .. sid)
		return true
	end
	return invite_via_gc(sid, deadline)
end

local function try_invite_popup()

	local js = [[
(function(){
	try {
		var d = $.GetContextPanel();
		var p = d.FindChildTraverse('InvitingParty');
		while (p && p.paneltype !== 'PopupPartyInvite') p = p.GetParent();
		if (!p || !p.visible || p.BHasClass('Hidden')) return;
		var counter = p.FindChildTraverse('InviteIOfNLabel');
		if (counter && counter.visible && /[2-9]|[0-9]{2,}/.test(counter.text || '')) return;
		var b = p.FindChildTraverse('AcceptButton');
		if (b && b.visible && b.enabled !== false && b.actuallayoutwidth > 2 && b.actuallayoutheight > 2)
			$.DispatchEvent('Activated', b, 'mouse');
	} catch (e) {}
})();
]]
	return run_dash_js(js, "PopupManager") or run_dash_js(js, "DotaDashboard")
end

local function accept_party_invite()
	local t = os.clock()
	local sid = auth.want_accept_from
	gc_party.pending_accept_pid = nil
	if not sid or t > auth.want_accept_until or not gc_party.is_auto_party_active()
		or #gc_party.members >= 2 or gc_party.is_peer_avoided(sid)
		or gc_party.state == "IN_MATCH" or gc_party.state == "FINDING_MATCH" then return end

	local want_pid = auth.want_accept_party ~= "" and auth.want_accept_party or nil
	local pid, ambiguous
	for i = #gc_party.invites, 1, -1 do
		local inv = gc_party.invites[i]
		if inv.sender_id == sid then
			if want_pid and inv.party_id == want_pid then
				pid, ambiguous = inv.party_id, nil
				break
			end
			if pid and pid ~= inv.party_id then ambiguous = true end
			pid = pid or inv.party_id
		end
	end
	if ambiguous then return end
	if not pid then return end
	if act_cd.accept_pid ~= pid then
		act_cd.accept_pid, act_cd.accept_tries, act_cd.accept = pid, 0, 0
	end
	gc_party.pending_accept_pid = pid
	if t < act_cd.accept then return end
	act_cd.accept_tries = act_cd.accept_tries + 1
	local attempt = act_cd.accept_tries
	act_cd.accept = t + (attempt <= 2 and 4.0 or 12.0)

	local use_popup = #gc_party.invites == 1
	local cver, uncertain = get_client_version()
	local prefer_popup = attempt % 2 == 0
	if attempt == 1 then
		gc_party.popup_first = uncertain and use_popup and Panorama ~= nil
		if gc_party.popup_first then act_cd.accept = t + 1.5 end
	end
	if gc_party.popup_first then prefer_popup = attempt % 2 == 1 end
	if prefer_popup and use_popup and try_invite_popup() then
		Log.Write("[DC-Party] Проверяем окно инвайта Panorama")
		return
	end
	if protobuf and protobuf.encodeFromJSON and GC and GC.SendMessage then
		local payload = j_encode({party_id = pid, accept = true, client_version = cver})
		if payload then
			local ok, req = pcall(protobuf.encodeFromJSON, "CMsgPartyInviteResponse", payload)
			if ok and req and req.binary then
				if send_versioned(req, 4503) then
					Log.Write(string.format("[DC-Party] GC AcceptInvite (4503) ver=%d попытка=%d, ждём входа", cver, attempt))
					return
				end
			end
		end
	end
	Log.Write("[DC-Party] Не удалось отправить GC AcceptInvite (4503)")
	if use_popup then try_invite_popup() end
end

function gc_party.decline_invite(party_id)
	local pid = tostring(party_id or "")
	if pid == "" or pid == "0" then return false end
	local t = os.clock()
	if t < (act_cd.declined[pid] or 0) then return false end
	act_cd.declined[pid] = t + 10.0
	if protobuf and protobuf.encodeFromJSON and GC and GC.SendMessage then
		local payload = j_encode({party_id = pid, accept = false, client_version = get_client_version()})
		if payload then
			local ok, req = pcall(protobuf.encodeFromJSON, "CMsgPartyInviteResponse", payload)
			if ok and req and req.binary then
				local ok_s = send_versioned(req, 4503)
				Log.Write(string.format("[DC-Party] Отклонён GC инвайт (4503, в катке) party_id=%s (ok=%s)", pid, tostring(ok_s)))
				return ok_s == true
			end
		end
	end
	return false
end

function gc_party.kick_member(target_sid, reason)
	local sid = tostring(target_sid or "")
	local my_sid = get_steam_info()
	if sid == "" or sid == my_sid then return false end
	if gc_party.leader_id and gc_party.leader_id ~= "" and gc_party.leader_id ~= my_sid then return false end
	local t = os.clock()
	if t < (act_cd.kicked[sid] or 0) then return false end
	act_cd.kicked[sid] = t + 6.0
	local sent = false
	if protobuf and protobuf.encodeFromJSON and GC and GC.SendMessage then
		local payload = j_encode({steam_id = sid})
		if payload then
			local ok, req = pcall(protobuf.encodeFromJSON, "CMsgKickFromParty", payload)
			if ok and req and req.binary then

				local ok_s, result = pcall(GC.SendMessage, req.binary, 4504, req.size)
				sent = ok_s and result ~= false
				Log.Write(string.format("[DC-Party] Кик участника %s (GC 4504, ok=%s, причина=%s)",
					sid, tostring(sent), tostring(reason or "in_game")))
			end
		end
	end
	if not sent then
		local js = string.format("(function(){try{$.DispatchEvent('DOTAKickFromParty','%s');}catch(e){}})();", sid)
		if run_dash_js(js, "DotaDashboard") then sent = true end
	end
	gc_party.force_sync = true
	return sent
end

local function request_party_levels(t)
	if t < access.next_refresh or not (protobuf and protobuf.encodeFromJSON and GC and GC.SendMessage) then return end
	access.next_refresh = t + 60
	local ok, req = pcall(protobuf.encodeFromJSON, "CMsgClientToGCUpdatePartyEventGameLevel", "{}")
	if ok and req and req.binary and req.size then
		pcall(GC.SendMessage, req.binary, 9150, req.size)
	end
end

local function read_personal_badge()
	local root = Panorama.GetPanelByName("Tooltips", false)
	local badge = root and root:FindChildTraverse("CurrentAscension")
	if not badge or not badge:IsVisible() or badge:GetPanelType() ~= "DOTADarkCarnivalAscensionBadge" then return end
	local numeric
	for i = 0, badge:GetChildCount() - 1 do
		local ch = badge:GetChild(i)
		if ch and ch:HasClass("AscensionLabel") then
			local label = utf8_lo(ch:GetText()):gsub("<[^>]+>", ""):match("^%s*(.-)%s*$")
			for _, lang in pairs(TEXT or {S}) do
				for d, name in ipairs(lang.diff_list) do
					local title = utf8_lo(name:match("·%s*(.+)") or name)
					if label == title or (d == 6 and label:find(title, 1, true) == 1) then return d end
				end
			end
		elseif ch and ch:HasClass("AscensionValue") then
			numeric = tonumber(tostring(ch:GetText()):match("^%s*([1-6])%s*$"))
		end
	end
	return numeric
end

local function check_party_access(t)
	local changed = access.dirty
	access.dirty = nil
	if Engine and Engine.IsInGame and Engine.IsInGame() then return false end
	local active = gc_party.is_auto_party_active()
	if not active and not access.editing then
		if changed then selected_difficulty() end
		return false
	end
	access.editing = nil
	local me = get_steam_info()
	if me == "" then return false end
	account_access(me)
	if (not access.report or access.report.source == "personal_badge") and t >= (access.badge_at or 0) then
		access.badge_at = t + 2
		local ok, limit = pcall(read_personal_badge)
		if ok and limit then observe_personal_level(me, limit, "personal_badge") end
	end
	local d = selected_difficulty()
	request_party_levels(t)
	if not active or gc_party.leader_id ~= me or gc_party.state ~= "UI" or #gc_party.members < 2 then return false end
	local blocked = false
	for _, m in ipairs(gc_party.members) do
		local sid = m.steam_id
		local limit = access.limits[sid]
		if sid ~= me and ((limit and limit < d) or access.rejected[sid] == d) then
			if not blocked then apply_auto_queue(false, nil, "недоступная сложность") end
			blocked = true
			if not ui.remove_locked:Get() then
				local msg = (language_code == "ru" and "Поиск остановлен. Участнику недоступна D" or "Queue paused. A member lacks D") .. d
				if auth.party_txt ~= msg then
					auth.party_txt = msg
					render_status()
				end
			elseif gc_party.kick_member(sid, "difficulty_locked_D" .. d) then
				gc_party.skipped[sid] = true
				access.rejected[sid] = d
			end
		end
	end
	return blocked
end

local function leave_party()
	local t = os.clock()
	if t < act_cd.leave then return end
	act_cd.leave = t + 4.5
	local in_g = Engine and Engine.IsInGame and Engine.IsInGame() == true
	if protobuf and protobuf.encodeFromJSON and GC and GC.SendMessage then
		local ok, req = pcall(protobuf.encodeFromJSON, "CMsgLeaveParty", "{}")
		if ok and req and req.binary then

			local ok_s = pcall(GC.SendMessage, req.binary, 4505, req.size)
			Log.Write(string.format("[DC-Party] Отправлен GC LeaveParty (4505, ok=%s%s)",
				tostring(ok_s), in_g and ", в катке — выход только из пати" or ""))
		end
	end
	if in_g then return end
	local js = [[
(function(){
	try {
		try { $.DispatchEvent('DOTALeaveParty'); } catch(e) {}
		var d = $.GetContextPanel();
		var btn = d && d.FindChildTraverse ? (d.FindChildTraverse('LeavePartyButton') || d.FindChildTraverse('PartyLeaveButton')) : null;
		if (btn && btn.visible !== false) $.DispatchEvent('Activated', btn, 'mouse');
	} catch (e) {}
})();
]]
	run_dash_js(js, "DotaDashboard")
end

gc_party.avoid_peers = gc_party.avoid_peers or {}

function gc_party.has_url()
	local t = os.clock()
	if not gc_party.url_at or t >= gc_party.url_at then
		gc_party.url_ok, gc_party.url_at = get_base_url() ~= "", t + 1
	end
	return gc_party.url_ok
end

function gc_party.is_auto_party_active()
	if Engine and Engine.IsInGame and Engine.IsInGame() == true then return false end
	return ui.network:Get() == true and ((ui.party_on and ui.party_on:Get() == true) or auth.remote_search == true) and gc_party.has_url()
end

function gc_party.is_peer_avoided(sid)
	local s = tostring(sid or "")
	if s == "" then return false end
	if gc_party.skipped[s] then return true end
	local until_t = gc_party.avoid_peers[s]
	if not until_t then return false end
	if os.clock() >= until_t then
		gc_party.avoid_peers[s] = nil
		return false
	end
	return true
end

function gc_party.get_avoid_list()
	local now_t = os.clock()
	local out = {}
	for sid in pairs(gc_party.skipped) do out[#out + 1] = sid end
	for sid, until_t in pairs(gc_party.avoid_peers) do
		if now_t >= until_t then
			gc_party.avoid_peers[sid] = nil
		elseif not gc_party.skipped[sid] then
			out[#out + 1] = sid
		end
	end
	return out
end

function gc_party.avoid_current_party(extra_leader_sid, duration_sec)
	local my_sid = get_steam_info()
	local until_t = os.clock() + (duration_sec or 300)
	local added = {}
	local function add_sid(raw)
		local s = tostring(raw or "")
		if s ~= "" and s ~= my_sid and not s:find("^slot_") then
			gc_party.avoid_peers[s] = math.max(gc_party.avoid_peers[s] or 0, until_t)
			added[#added + 1] = s
		end
	end
	add_sid(extra_leader_sid)
	add_sid(gc_party.leader_id)
	for _, m in ipairs(gc_party.members or {}) do
		add_sid(m.steam_id)
	end
	return added
end

function gc_party.describe_game_modes(mask)
	local n = tonumber(mask)
	if not n or n <= 0 then return nil end
	local names = {}
	if (n & 2) ~= 0 then names[#names + 1] = "All Pick" end
	if (n & 4) ~= 0 then names[#names + 1] = "Captains Mode" end
	if (n & 8) ~= 0 then names[#names + 1] = "Random Draft" end
	if (n & 16) ~= 0 then names[#names + 1] = "Single Draft" end
	if (n & 32) ~= 0 then names[#names + 1] = "All Random" end
	if (n & 262144) ~= 0 then names[#names + 1] = "Ability Draft" end
	if (n & 4194304) ~= 0 then names[#names + 1] = "Ranked All Pick" end
	if (n & 8388608) ~= 0 then names[#names + 1] = "Turbo" end
	if #names > 0 then return table.concat(names, "+") end
	return "mask=" .. tostring(math.floor(n))
end

function gc_party.check_search_mode(tbl, require_finding)
	if type(tbl) ~= "table" then return false, nil end
	if require_finding then
		local st = tbl.state
		local is_finding = (st == 1) or (tostring(st or ""):upper():find("FINDING_MATCH", 1, true) ~= nil)
		if not is_finding then return false, nil end
	end
	local mt = tbl.match_type
	local gm = tonumber(tbl.game_modes)
	if mt ~= nil and tostring(mt) ~= "" then
		local mt_u = tostring(mt):upper()
		local is_ev_mt = (mt == 5) or (mt_u == "5") or (mt_u == "MATCH_TYPE_EVENT")
		if not is_ev_mt then
			local gm_txt = (gm and gm > 0 and gm ~= 524288) and ("/" .. tostring(gc_party.describe_game_modes(gm))) or ""
			return true, tostring(mt) .. gm_txt
		end
	end

	if gm and gm > 0 and gm ~= 524288 then
		return true, tostring(gc_party.describe_game_modes(gm) or ("game_modes=" .. tostring(gm)))
	end
	return false, nil
end

function gc_party.check_lobby_mode(tbl)
	if type(tbl) ~= "table" then return false, nil end
	local st = tostring(tbl.state or ""):upper()
	local pre_game = (tbl.state == 0 or tbl.state == 4 or st == "UI" or st == "READYUP" or st == "SERVERSETUP")
	if not pre_game then return false, nil end
	local cmap = tostring(tbl.custom_map_name or ""):lower()
	local gname = tostring(tbl.game_name or ""):lower()
	local gm = tbl.game_mode
	local gm_u = tostring(gm or ""):upper()
	local mt = tbl.match_type
	local mt_u = tostring(mt or ""):upper()
	if cmap == "camp" or gname:find("carnival", 1, true)
		or gm == 19 or gm_u == "19" or gm_u == "DOTA_GAMEMODE_EVENT"
		or mt == 5 or mt_u == "5" or mt_u == "MATCH_TYPE_EVENT" then
		return false, nil
	end
	local bad_gm_map = {
		[1] = "All Pick", [2] = "Captains Mode", [3] = "Random Draft", [4] = "Single Draft",
		[5] = "All Random", [16] = "Captains Draft", [18] = "Ability Draft",
		[22] = "Ranked All Pick", [23] = "Turbo",
	}
	local gm_n = tonumber(gm)
	if gm_n and bad_gm_map[gm_n] then
		return true, bad_gm_map[gm_n]
	end
	if gm_u:find("DOTA_GAMEMODE_", 1, true) and gm_u ~= "DOTA_GAMEMODE_EVENT" and gm_u ~= "DOTA_GAMEMODE_CUSTOM" and gm_u ~= "DOTA_GAMEMODE_NONE" then
		return true, gm_u:gsub("^DOTA_GAMEMODE_", "")
	end
	if mt ~= nil and mt_u ~= "" and mt_u ~= "MATCH_TYPE_EVENT" and mt_u ~= "5" and mt_u ~= "MATCH_TYPE_CUSTOM_GAMES" then
		return true, tostring(mt)
	end
	return false, nil
end

function gc_party.pause_auto_accept(reason)
	local w = aq_state.accept_widget
	if not w then
		local ok, found = pcall(Menu.Find, "Miscellaneous", "Other", "Match Accept", "Main", "Auto Accept", "Enable")
		if ok and found then
			w = found
			aq_state.accept_widget = w
		end
	end
	if not w then return end
	local ok_g, cur = pcall(w.Get, w)
	if ok_g and cur == true then
		pcall(w.Set, w, false)
		aq_state.restore_accept_at = os.clock() + 15.0
		Log.Write(string.format("[DC-Party] Auto Accept на паузе 15с (выход из %s)", tostring(reason or "не-ивента")))
	elseif aq_state.restore_accept_at then
		aq_state.restore_accept_at = os.clock() + 15.0
	end
end

function gc_party.tick_auto_accept_restore(t)
	if not aq_state.restore_accept_at or t < aq_state.restore_accept_at then return end
	aq_state.restore_accept_at = nil
	local w = aq_state.accept_widget
	if w then
		pcall(w.Set, w, true)
		Log.Write("[DC-Party] Auto Accept восстановлен (ON)")
	end
end

function gc_party.handle_wrong_queue(mode_desc, leader_sid, from_lobby)
	local t = os.clock()
	if t < (act_cd.wrong_q or 0) then return end
	act_cd.wrong_q = t + 2.5
	local desc = tostring(mode_desc or "All Pick / не ивент")
	local avoided = gc_party.avoid_current_party(leader_sid, 300)
	Log.Write(string.format("[DC-Party] В пати запущен НЕ ивент (%s%s) — выходим и ищем другое пати (избегаем %d чел. на 5м)",
		desc, from_lobby and ", ReadyUp" or "", #avoided))
	gc_party.pause_auto_accept(desc)
	apply_auto_queue(false, nil, "выход из не-ивент пати: " .. desc)
	auth.want_accept_from = nil
	gc_party.pending_accept_pid = nil
	leave_party()
	gc_party.force_sync = true
end

function gc_party.scan_dashboard_wrong_queue(t)
	if t < (act_cd.dash_q_scan or 0) then return end
	act_cd.dash_q_scan = t + 1.5
	if not gc_party.is_auto_party_active() then return end
	if #gc_party.members < 2 then return end
	if not (Panorama and Panorama.GetPanelByName) then return end
	local dash = dash_root()
	if not (dash and pcall1(dash.IsValid, dash)) then return end
	local ids = {"FindMatchStatusLabel", "SearchStatusLabel", "FindingMatchLabel", "MatchmakingStatusLabel", "QueueStatusLabel"}
	for _, id in ipairs(ids) do
		local lbl = cached_dash_child(dash, id, pcall1)
		if lbl and pcall1(lbl.IsValid, lbl) and pcall1(lbl.IsVisible, lbl) == true and pcall1(lbl.GetPanelType, lbl) == "Label" then
			local txt = tostring(pcall1(lbl.GetText, lbl) or "")
			if txt ~= "" then
				local u = txt:upper()
				local is_dc = u:find("CARNIVAL", 1, true) or u:find("EVENT", 1, true)
					or txt:find("Карнавал", 1, true) or txt:find("КАРНАВАЛ", 1, true)
					or txt:find("Событ", 1, true) or txt:find("СОБЫТ", 1, true)
				if not is_dc then
					local bad_ui = u:find("ALL PICK", 1, true) or u:find("TURBO", 1, true)
						or u:find("RANKED", 1, true) or u:find("SINGLE DRAFT", 1, true)
						or u:find("RANDOM DRAFT", 1, true) or u:find("ABILITY DRAFT", 1, true)
						or u:find("CAPTAINS MODE", 1, true) or u:find("ALL RANDOM", 1, true)
						or txt:find("Турбо", 1, true) or txt:find("ТУРБО", 1, true)
						or txt:find("Рейтинг", 1, true) or txt:find("РЕЙТИНГ", 1, true)
					if bad_ui then
						gc_party.handle_wrong_queue("UI:" .. txt:sub(1, 48), gc_party.leader_id, false)
						return
					end
				end
			end
		end
	end
end

local next_sync_t = 0
local init_verified = false
local key_debounce_t = 0
ui.apply:SetCallback(function()
	party_server = {active_idx = 1, retry_primary_at = 0}
	invalidate_party_sync()
	srv_state.active_idx = 1
	srv_state.retry_primary_at = 0
	verify_key(false)
end)
if ui.server_url then
	ui.server_url:SetCallback(function()
		save_creds()
		party_server = {active_idx = 1, retry_primary_at = 0}
		invalidate_party_sync()
		srv_state.active_idx = 1
		srv_state.retry_primary_at = 0
		srv_state.last_logged = ""
		next_sync_t = 0
	end)
end
ui.network:SetCallback(function()
	party_server = {active_idx = 1, retry_primary_at = 0}
	invalidate_party_sync()
	srv_state.active_idx, srv_state.retry_primary_at, srv_state.last_logged = 1, 0, ""
	next_sync_t = 0
	if not ui.network:Get() then auth.remote_search = false end
	verify_key(true)
end)
ui.key:SetCallback(function()
	save_creds()
	key_debounce_t = os.clock() + 0.65
end)
if ui.bug_btn then ui.bug_btn:SetCallback(function() send_bug_report("button") end) end
ui.party_on:SetCallback(function()
	invalidate_party_sync()
	auth.ui_override = true
	next_sync_t = 0
	if ui.party_on:Get() then
		access.dirty = true
		apply_auto_queue_difficulty(selected_difficulty())
	else
		auth.party_txt = nil
		reset_party_search()
		auth.want_accept_from = nil
		auth.was_party_active = false
		apply_auto_queue(false, nil, "авто-поиск пати выключен")
	end
	render_status()
end)
if ui.diff then
	ui.diff:SetCallback(function()
		if access.setting then return end
		auth.want_accept_from, gc_party.pending_accept_pid = nil, nil
		access.dirty, access.editing = true, true
		local d = selected_difficulty()
		update_search_settings(d, get_target_size())
		apply_auto_queue_difficulty(d)
		next_sync_t = 0
	end)
end
if ui.party_size then ui.party_size:SetCallback(function()
	update_search_settings(selected_difficulty(), get_target_size())
	next_sync_t = 0
	render_status()
end) end
ui.test_log:SetCallback(function()
	save_creds()
	local sid = get_steam_info()
	post_json("/api/match/log", {
		key = get_tg_key(),
		match_id = "test_" .. tostring(os.time()),
		steam_id = sid,
		outcome = "win",
		hero = "npc_dota_hero_axe",
		difficulty = (ui.diff:Get() or 4) + 1,
		duration_sec = 1325,
		damage_dealt = 1845230,
		damage_source = "Test",
		kills = 42, deaths = 1, assists = 19,
		networth = 28400,
		stage = "boss_cogliacci",
		is_test = true,
	}, function(ok, _d, code)
		Log.Write(ok and "[DC-TG] Тестовый лог успешно отправлен в Telegram!" or ("[DC-TG] Ошибка теста лога: " .. tostring(code)))
	end, "dc_tg_test")
end)

function tg.OnGCMessage(msg)
	if not msg then return true end
	local mt = msg.msg_type
	if mt then gc_party.msg_counts[mt] = (gc_party.msg_counts[mt] or 0) + 1 end

	if msg.binary_buffer_send then
		if mt and mt >= 4500 and mt <= 4525 and ((ui.party_on and ui.party_on:Get()) or auth.remote_search) then
			Log.Write(string.format("[DC-Party] GC SEND mt=%d size=%s", mt, tostring(msg.size)))
		end
		if protobuf and protobuf.decodeToJSON then
			local send_proto = (mt == 7033 and "CMsgStartFindingMatch")
				or (mt == 4501 and "CMsgInviteToParty")
				or (mt == 4503 and "CMsgPartyInviteResponse")
				or (mt == 4006 and "CMsgClientHello")
			if send_proto then
				local ok_s, js_s = pcall(protobuf.decodeToJSON, send_proto, msg.binary_buffer_send, msg.size)
				if ok_s and type(js_s) == "string" then
					local field = mt == 4006 and "version" or "client_version"
					local cv = tonumber(js_s:match('"' .. field .. '"%s*:%s*"?(%d+)'))
					if not gc_party.sending_versioned and cv and cv >= MIN_CLIENT_VERSION and cv <= 99999 then
						gc_party.observed_version = math.max(gc_party.observed_version or 0, cv)
						if gc_party.client_version ~= cv then
							gc_party.client_version = cv
							pcall(Config.WriteInt, CFG, "client_version", cv)
						end
					end

					if mt == 7033 and gc_party.is_auto_party_active and gc_party.is_auto_party_active() then
						local tbl_s = j_decode(js_s)
						local bad_s, bad_desc = gc_party.check_search_mode(tbl_s, false)
						if bad_s then
							Log.Write(string.format("[DC-Party] БЛОК исходящего поиска НЕ ивента (%s)!", tostring(bad_desc)))
							return false
						end
						access.queue = {diff = (ui.diff:Get() or 4) + 1, pid = gc_party.party_id, at = os.clock()}
					end
				end
			end
		end
	end
	if msg.binary_buffer_recv and protobuf and protobuf.decodeToJSON then
		if mt == 21 or mt == 22 or mt == 23 or mt == 24 or mt == 25 or mt == 26 then
			local proto_name = (mt == 24 and "CMsgSOCacheSubscribed")
				or (mt == 25 and "CMsgSOCacheUnsubscribed")
				or (mt == 26 and "CMsgSOMultipleObjects")
				or "CMsgSOSingleObject"
			local ok, js = pcall(protobuf.decodeToJSON, proto_name, msg.binary_buffer_recv, msg.size)
			if ok and type(js) == "string" then
				local tbl = j_decode(js)
				if tbl then
					if mt == 24 and type(tbl.objects) == "table" then
						for _, obj in ipairs(tbl.objects) do
							decode_so_object(obj.type_id, obj.object_data, false)
						end
					elseif mt == 25 then
						local otype = tonumber(tbl.owner_soid and tbl.owner_soid.type)
						local oid = tostring(tbl.owner_soid and tbl.owner_soid.id or "")
						if otype == 2 then
							if oid == "" or not gc_party.party_id or oid == tostring(gc_party.party_id) then
								gc_party.party_id, gc_party.leader_id, gc_party.state, gc_party.members = nil, nil, nil, {}
								gc_party.queue_fail = nil
								gc_party.last_logged_sig = nil
								Log.Write(string.format("[DC-Party] GC Party отписка (SO Unsubscribed type=2 id=%s)", oid))
							else
								Log.Write(string.format("[DC-Party] GC Party отписка проигнорирована (старый id=%s != cur=%s)", oid, tostring(gc_party.party_id)))
							end
						elseif otype == 4 then
							gc_party.invites = {}
						end
					elseif mt == 26 then
						for _, obj in ipairs(tbl.objects_added or {}) do decode_so_object(obj.type_id, obj.object_data, false) end
						for _, obj in ipairs(tbl.objects_modified or {}) do decode_so_object(obj.type_id, obj.object_data, false) end
						for _, obj in ipairs(tbl.objects_removed or {}) do decode_so_object(obj.type_id, obj.object_data, true) end
					elseif mt == 21 or mt == 22 then
						decode_so_object(tbl.type_id, tbl.object_data, false)
					elseif mt == 23 then
						decode_so_object(tbl.type_id, tbl.object_data, true)
					end
				end
			end
		elseif mt == 8055 then
			local ok, js = pcall(protobuf.decodeToJSON, "CMsgStartFindingMatchResult", msg.binary_buffer_recv, msg.size)
			if ok and type(js) == "string" then
				local tbl = j_decode(js)
				if tbl and gc_party.parse_queue_result then
					gc_party.parse_queue_result(tbl)
				end
			end
		elseif mt == 4502 then
			local ok, js = pcall(protobuf.decodeToJSON, "CMsgInvitationCreated", msg.binary_buffer_recv, msg.size)
			if ok and type(js) == "string" then
				local tbl = j_decode(js)
				if tbl then
					Log.Write(string.format("[DC-Party] GC подтвердил инвайт (4502): group_id=%s steam_id=%s",
						tostring(tbl.group_id or ""), tostring(tbl.steam_id or "")))
					gc_party.invitation_created(tbl)
				end
			end
		elseif mt and mt >= 4500 and mt <= 4525 and ((ui.party_on and ui.party_on:Get()) or auth.remote_search) then
			Log.Write(string.format("[DC-Party] GC RECV mt=%d size=%s", mt, tostring(msg.size)))
		end
	end
	return true
end

function tg.OnEntityHurt(data)
	if not match.want_hurt then return end
	if not (data and data.damage and data.damage > 0) then return end
	local hero = match.local_hero
	if not hero then return end

	if data.target and Entity.IsEntity(data.target) then
		if data.target == hero then
			record_incoming_hurt(data)
			if match.boss_cur then
				match.boss_cur.hurt_events = (match.boss_cur.hurt_events or 0) + 1
				match.boss_cur.dmg_taken = (match.boss_cur.dmg_taken or 0) + data.damage
			end
			return
		end
		local ok_st, same = pcall(Entity.IsSameTeam, hero, data.target)
		if ok_st and same and match.stage ~= "bonus_player_battle" then return end
	end
	if not data.source then return end
	local src = data.source
	local mine = (src == hero)
	if not mine and Entity.IsEntity(src) then

		local cur = src
		for _ = 1, 3 do
			local ok_o, owner = pcall(Entity.GetOwner, cur)
			if not (ok_o and owner and Entity.IsEntity(owner)) then break end
			if owner == hero then mine = true; break end
			cur = owner
		end
	end
	if mine then
		match.hurt_dmg = (match.hurt_dmg or 0) + data.damage
		local bc,target=match.boss_cur,data.target
		if not bc then return end
		bc.hurt_events=(bc.hurt_events or 0)+1
		bc.encounter_dmg=(bc.encounter_dmg or 0)+data.damage
		if not (target and Entity.IsEntity(target) and Entity.IsNPC(target)) then return end
		local ok,name=pcall(NPC.GetUnitName,target)
		if not ok or not name or name=="" then return end
		if name~=bc.raw_name and not (shared.is_stage_boss and shared.is_stage_boss(target,name)) then
			bc.add_dmg=(bc.add_dmg or 0)+data.damage
			return
		end
		if name~=bc.raw_name then bc.coboss=name:gsub("^npc_dota_", ""):gsub("^dark_carnival_", "") end
		bc.dmg_dealt=(bc.dmg_dealt or 0)+data.damage
		if src~=hero or data.ability then return end
		local valid,gt=pcall(GameRules.GetGameTime)
		if not valid or type(gt)~="number" then return end
		bc.last_hit_gt,bc.hits=gt,(bc.hits or 0)+1

		local resume=shared.dodge_resume_at
		if resume and resume~=bc.last_resume and shared.last_attack_t and shared.last_attack_t>=resume
			and shared.last_attack_t<=gt and gt>=resume and gt-resume<=5 then
			bc.last_resume=resume
			bc.resume_count=(bc.resume_count or 0)+1
			bc.resume_total=(bc.resume_total or 0)+(gt-resume)
		end
	end
end

function tg.OnUpdate()
	local t = os.clock()
	if match.active and match.local_hero then
		boss_stats_tick(match.local_hero, t)
	end
	if t < match.next_snap then return end
	match.next_snap = t + 0.5
	if not (Engine and Engine.IsInGame and Engine.IsInGame() and Engine.GetLevelNameShort() == "camp") then
		match.want_hurt = false
		match.local_hero = nil
		return
	end
	if not match.active then match.lobby_outcome, match.lobby_outcome_mid = nil, "" end
	match.active = true

	local ok_st, st = pcall(GameRules.GetGameState)
	if ok_st and st == STATE_IN_PROGRESS then
		local ok_gt, gt = pcall(GameRules.GetGameTime)
		if not match.saw_in_progress then
			match.saw_in_progress = true
			match.start_wall = t
			if ok_gt and type(gt) == "number" then match.start_gt = gt end
		elseif ok_gt and type(gt) == "number" and match.start_gt and gt > match.start_gt then
			local pt = gt - match.start_gt
			if pt > (match.max_play_time or 0) then match.max_play_time = pt end
		end
	end
	local dt_now = read_dota_duration()
	if dt_now > (match.max_dota_time or 0) then match.max_dota_time = dt_now end
	if match.match_id == 0 and GameRules and GameRules.GetMatchID then
		local ok_m, mid = pcall(GameRules.GetMatchID)
		if ok_m and mid and mid ~= 0 then match.match_id = mid end
	end
	if (match.diff == 0 or not match.diff_hud) and STATS and STATS.read_difficulty then
		local d_val = tonumber(STATS.read_difficulty()) or 0
		if d_val > 0 then
			match.diff = d_val
			if STATS._diff_from_hud then match.diff_hud = true end
		end
	end
	if shared.run_stage and shared.run_stage ~= "" then
		match.stage = shared.run_stage
	end

	local hero = Heroes.GetLocal()
	if hero and Entity.IsEntity(hero) then
		match.local_hero = hero
		match.want_hurt = true
		local ok_hn, hname = pcall(NPC.GetUnitName, hero)
		if ok_hn and type(hname) == "string" and hname ~= "" then match.hero = hname end
		local alive_now = Entity.IsAlive(hero) == true
		if match.was_alive == true and not alive_now then
			local stg = tostring(match.stage or ""):lower()
			if not stg:find("^bonus_") then
				match.real_deaths = (match.real_deaths or 0) + 1
				capture_death_diag(hero)
			end
		end
		match.was_alive = alive_now
		if t >= (match.next_aura_scan or 0) then
			match.next_aura_scan = t + 5.0
			scan_team_auras(hero)
		end
	else
		match.local_hero = nil
		match.want_hurt = false
	end

	local lp = Players and Players.GetLocal and Players.GetLocal() or nil
	if lp then
		if Player.GetTeamPlayer then
			local ok_tp, tp = pcall(Player.GetTeamPlayer, lp)
			if ok_tp and type(tp) == "table" then
				if type(tp.hero_damage) == "number" and tp.hero_damage > match.tp_dmg then match.tp_dmg = tp.hero_damage end
				if type(tp.healing) == "number" and tp.healing > match.healing then match.healing = tp.healing end
				if type(tp.networth) == "number" and tp.networth > match.networth then match.networth = tp.networth end
				if type(tp.lasthit_count) == "number" and tp.lasthit_count > (match.lasthits or 0) then match.lasthits = tp.lasthit_count end
			end
		end
		if Player.GetTeamData then
			local ok_td, td = pcall(Player.GetTeamData, lp)
			if ok_td and type(td) == "table" then
				match.kills = td.kills or match.kills
				match.deaths = td.deaths or match.deaths
				match.assists = td.assists or match.assists
			end
		end
	end

	if #match.teammates == 0 and Players and Players.GetAll and Player.GetPlayerData then
		local ok_all, plist = pcall(Players.GetAll)
		if ok_all and type(plist) == "table" then
			local mates = {}
			for _, p in ipairs(plist) do
				if p ~= lp then
					local ok_pd, pd = pcall(Player.GetPlayerData, p)
					if ok_pd and type(pd) == "table" and pd.PlayerName and pd.PlayerName ~= "" then
						mates[#mates + 1] = pd.PlayerName
					end
				end
			end
			if #mates > 0 then match.teammates = mates end
		end
	end
end

function tg.resolve_result(safe, pg, mid, cleared, captured, lobby)
	if safe then return "safe_leave" end
	if pg.dc_result and pg.pg_mid and pg.pg_mid == tostring(mid) and tonumber(mid) ~= 0 then
		return pg.dc_result
	end
	if cleared then return "win" end
	return lobby or captured or pg.dc_result or pg.outcome or "unknown"
end

function tg.OnFrame()
	local t = os.clock()
	shared.tg_party_on = ui.network:Get() == true and ((ui.party_on:Get() == true) or auth.remote_search == true) and ui.manage_aq:Get() == true and gc_party.has_url()

	if match.pending_post then
		local pp = match.pending_post
		if t >= (pp.next_scan or 0) then
			pp.next_scan = t + 0.85
			local _, _, pname = get_steam_info()
			local exp_diff = (pp.snap.diff_hud and tonumber(pp.snap.diff) or 0)
			local exp_dur = math.max(pp.snap.max_play_time or 0, pp.snap.max_dota_time or 0)
			local pg = read_post_game_ui(pp.snap.hero, pname, pp.snap.match_id, exp_diff, exp_dur)
			local exact_mid = (pp.snap.match_id and pp.snap.match_id ~= 0 and pg.pg_mid == tostring(pp.snap.match_id))
			local fresh_ok = exact_mid or (t >= (pp.min_accept_t or 0))
			local got_good = fresh_ok and (
				(pg.has_col and (pg.has_dmg or pg.has_kills or pg.has_gold))
				or (exact_mid and pg.has_dc_pg and pg.outcome ~= nil and pg.dur > 0)
			)
			if (got_good and (pg.outcome or pp.snap.in_game_outcome or pp.final_boss_killed or pp.safe_leave)) or t >= pp.deadline then
				local lob_o = nil
				if match.lobby_outcome then
					local pmid = tostring(pp.snap.match_id or "")
					if pmid == "" or pmid == "0" or match.lobby_outcome_mid == "" or match.lobby_outcome_mid == pmid then
						lob_o = match.lobby_outcome
					end
				end
				local outcome = tg.resolve_result(pp.safe_leave, pg, pp.snap.match_id,
					pp.final_boss_killed, pp.snap.in_game_outcome, lob_o)
				match.pending_post = nil
				send_match_log(outcome, pg, pp.snap)
			end
		end
		return
	end
	if match.logged or not match.saw_in_progress then return end
	if t < match.next_post_scan then return end
	match.next_post_scan = t + 0.85
	if not ui.log_matches:Get() or get_tg_key() == "" or get_base_url() == "" then return end
	if not (Engine and Engine.IsInGame and Engine.IsInGame() and Engine.GetLevelNameShort() == "camp") then return end

	local ok_st, st = pcall(GameRules.GetGameState)
	local state = ok_st and st or 0
	if state == STATE_POST_GAME then
		match.post_seen_at = match.post_seen_at or t
		match.was_post_game = true

		local eng_o = read_engine_outcome(true)
		if eng_o then match.in_game_outcome = eng_o end
		local _, _, pname = get_steam_info()
		local exp_diff = (match.diff_hud and tonumber(match.diff) or 0)
		local exp_dur = math.max(match.max_play_time or 0, match.max_dota_time or 0)
		local pg = read_post_game_ui(match.hero, pname, match.match_id, exp_diff, exp_dur)
		if pg.dc_result and pg.pg_mid == tostring(match.match_id) then match.in_game_outcome = pg.dc_result end
		local waited = t - match.post_seen_at

		local outcome = tg.resolve_result(shared.tg_safe_leave, pg, match.match_id,
			shared.match_final_clear or shared.final_boss_killed, match.in_game_outcome, match.lobby_outcome)
		if outcome ~= "unknown" and ((pg.has_col and pg.dmg > 0) or waited >= 45.0) then
			send_match_log(outcome, pg)
		end
	else
		match.post_seen_at = nil
	end
end

local key_poll_t = 0
local was_in_game = false
function tg.OnUpdateEx()
	local t = os.clock()
	if not init_verified then
		init_verified = true
		if get_tg_key() ~= "" then
			verify_key(true)
		end
	end
	if t >= key_poll_t then
		key_poll_t = t + 1.0
		local cur_k = get_tg_key()
		if cur_k ~= "" and cur_k ~= auth.last_key and cur_k:match("^DC%-%x%x%x%x%-%x%x%x%x%-%x%x%x%x$") then
			verify_key(false)
		end
	end
	if key_debounce_t > 0 and t >= key_debounce_t then
		key_debounce_t = 0
		local cur_k = get_tg_key()
		if cur_k == "" then
			auth.last_key = ""
			auth.verified = false
			auth.who = nil
			auth.party_txt = nil
			auth.remote_search = false
			set_tg_status(S.unlinked)
		elseif cur_k ~= auth.last_key then
			verify_key(false)
		end
	end

	if gc_party.tick_auto_accept_restore then gc_party.tick_auto_accept_restore(t) end
	if gc_party.pending_wrong_action then
		local pwa = gc_party.pending_wrong_action
		gc_party.pending_wrong_action = nil
		if gc_party.is_auto_party_active and gc_party.is_auto_party_active() then
			gc_party.handle_wrong_queue(pwa.mode, pwa.leader, pwa.from_lobby)
		end
	end
	if gc_party.scan_dashboard_wrong_queue then gc_party.scan_dashboard_wrong_queue(t) end

	if gc_party.pending_decline_pid then
		local dpid = gc_party.pending_decline_pid
		gc_party.pending_decline_pid = nil
		if Engine and Engine.IsInGame and Engine.IsInGame() == true and ((ui.party_on:Get() == true) or auth.remote_search) then
			gc_party.decline_invite(dpid)
		end
	end

	if gc_party.pending_in_game_culprits then
		local ig_c = gc_party.pending_in_game_culprits
		gc_party.pending_in_game_culprits = nil
		local in_g_c = Engine and Engine.IsInGame and Engine.IsInGame() == true
		if not in_g_c and gc_party.is_auto_party_active() then
			local my_sid_c = get_steam_info()
			local am_ldr = gc_party.leader_id ~= nil and gc_party.leader_id ~= "" and tostring(gc_party.leader_id) == my_sid_c
			if am_ldr then
				for _, cid in ipairs(ig_c) do
					if tostring(cid) ~= my_sid_c then
						gc_party.kick_member(cid, "gc8055_in_game")
						gc_party.avoid_peers[tostring(cid)] = os.clock() + 90.0
					end
				end
			else
				for _, cid in ipairs(ig_c) do
					if tostring(cid) ~= my_sid_c then
						gc_party.avoid_peers[tostring(cid)] = os.clock() + 90.0
					end
				end
				leave_party()
			end
		end
	end
	local in_game = Engine and Engine.IsInGame and Engine.IsInGame() == true

	if was_in_game ~= in_game then
		invalidate_party_sync()
		next_sync_t = 0
		if in_game then
			auth.want_accept_from = nil
			gc_party.pending_accept_pid = nil
		end
	end
	was_in_game = in_game
	if in_game then
		if access.queue or access.report or next(access.limits) or next(access.rejected) then
			access.limits, access.rejected, access.queue, access.next_refresh = {}, {}, nil, 0
			access.report, access.badge_at = nil, nil
		end
	elseif access.dirty or t >= next_sync_t or gc_party.force_sync or
		(not access.report and gc_party.is_auto_party_active() and t >= (access.badge_at or 0)) then
		check_party_access(t)
		update_search_settings(selected_difficulty(), get_target_size())
		if aq_state.last_set and gc_party.is_auto_party_active() and gc_party.state ~= "IN_MATCH"
			and (#gc_party.members < get_target_size() or gc_party.leader_id ~= get_steam_info())
			and (gc_party.roster or gc_party.force_sync) then
			apply_auto_queue(false, nil, "изменился состав группы")
		end
	end
	tick_outgoing_invites(t, in_game)
	if gc_party.pending_accept_pid and (gc_party.pending_accept_pid ~= act_cd.accept_pid or t >= act_cd.accept) then
		accept_party_invite()
	end

	if gc_party.force_sync then
		gc_party.force_sync = nil
		next_sync_t = 0
	end
	if t < next_sync_t then return end
	local active_search = (ui.party_on:Get() == true) or auth.remote_search
	local in_party_now = #gc_party.members >= 2
	next_sync_t = t + (in_game and (active_search and (in_party_now and 18.0 or 45.0) or 90.0) or (active_search and 6.0 or 45.0))

	local key = get_tg_key()
	if key == "" or get_base_url() == "" then return end
	if not ui.party_on:Get() and not auth.verified then return end

	local sid, aid, pname = get_steam_info()
	if sid == "" then return end

	local snap = read_party_snapshot()
	local aq_on = false
	local aqw = get_aq_widget()
	if aqw then
		local ok_aq, v = pcall(aqw.Get, aqw)
		if ok_aq then aq_on = (v == true) end
	end

	local cur_diff = selected_difficulty()
	local report = not in_game and access.report or nil
	if report and report.steam_id ~= sid then report = nil end
	local cur_tsz = get_target_size()
	local ui_ov = auth.ui_override
	auth.ui_override = false

	local avoid_list = gc_party.get_avoid_list and gc_party.get_avoid_list() or {}
	local now_u = os.time()
	local mm_ban_until = (gc_party.self_mm_ban_until and gc_party.self_mm_ban_until > now_u) and gc_party.self_mm_ban_until or nil
	local qf_payload = nil
	if gc_party.queue_fail then
		if (t - (gc_party.queue_fail.ts or 0)) <= 90.0 then
			qf_payload = {
				result = gc_party.queue_fail.result,
				error_token = gc_party.queue_fail.error_token,
				debug_message = gc_party.queue_fail.debug_message,
				culprits = gc_party.queue_fail.culprits,
				metadata = gc_party.queue_fail.metadata,
				in_game_blocker = gc_party.queue_fail.in_game_blocker == true,
				party_id = gc_party.queue_fail.party_id,
				leader_id = gc_party.queue_fail.leader_id,
				age_sec = math.max(0, math.floor(t - (gc_party.queue_fail.ts or t))),
			}
		else
			gc_party.queue_fail = nil
		end
	end
	gc_party.sync_seq = (gc_party.sync_seq or 0) + 1
	local seq, revision = gc_party.sync_seq, gc_party.revision
	post_json("/api/party/sync", {
		key = key,
		steam_id = sid,
		account_id = aid,
		persona_name = pname,
		in_game = in_game,
		ui_state = in_game and "in_game" or "menu",
		want_search = ui.party_on:Get() == true,
		ui_override = ui_ov,
		difficulty = cur_diff,
		difficulty_access = report,
		target_size = cur_tsz,
		auto_queue_on = aq_on,
		avoid_steam_ids = (#avoid_list > 0) and avoid_list or nil,
		mm_ban_until = mm_ban_until,
		queue_fail = qf_payload,
		party = snap,
		hero = match.hero,
	}, function(ok, resp)
		if not (ok and type(resp) == "table") then return end
		if revision ~= gc_party.revision or seq <= (gc_party.applied_seq or 0)
			or os.clock() - t >= 15 or key ~= get_tg_key() then return end
		gc_party.applied_seq = seq
		if sid ~= get_steam_info() or cur_tsz ~= get_target_size() or cur_diff ~= selected_difficulty()
			or (tonumber(resp.difficulty) or cur_diff) ~= cur_diff or (not in_game and report ~= access.report) then
			next_sync_t = 0
			return
		end
		if resp.remote_leave_seq and resp.remote_leave_seq > act_cd.last_leave_seq then
			if act_cd.last_leave_seq > 0 then
				leave_party()
			end
			act_cd.last_leave_seq = resp.remote_leave_seq
		end
		local psz = tonumber(resp.party_size) or snap.size or 1
		local tsz = tonumber(resp.target_size) or cur_tsz
		local pool_same = tonumber(resp.pool_same_diff) or tonumber(resp.pool_searching) or 0
		local raw_act = tostring(resp.action or "OK")
		local tag = raw_act
		if resp.remote_search == 0 and ui.party_on:Get() then
			tag = S.ptags.tg_stop
		elseif raw_act == "difficulty_unverified" then
			tag = string.format(language_code == "ru" and "D%d не подтверждена. Откройте значок сложности в Dota"
				or "D%d unconfirmed. Open the difficulty badge in Dota", cur_diff)
		elseif raw_act == "search" or raw_act == "searching" or raw_act == "wait_in_pool" then
			tag = string.format(S.queue_fmt, S.ptags.search, pool_same, tonumber(resp.difficulty) or cur_diff)
		elseif raw_act == "wait_more" then
			tag = string.format(S.more_fmt, S.ptags.more, math.max(1, tsz - psz))
		elseif raw_act == "idle" then tag = S.ptags.idle
		elseif raw_act == "invite_members" then tag = S.ptags.invite
		elseif raw_act == "accept_invite" then tag = S.ptags.accept
		elseif raw_act == "wait_party_leader" then tag = S.ptags.wait
		elseif raw_act == "leave_party" then tag = S.ptags.leave
		elseif raw_act == "kick_members" then tag = S.ptags.kick or S.ptags.leave
		elseif raw_act == "mm_banned" then tag = S.ptags.mm_banned
		elseif raw_act == "ready" or raw_act == "ready_to_queue" then tag = S.ptags.ready end
		if not ui.party_on:Get() and resp.remote_search ~= 1 and raw_act == "idle" then
			auth.party_txt = nil
		else
			auth.party_txt = string.format(S.party_fmt, psz, tsz, tag)
		end
		render_status()

		auth.remote_search = (resp.remote_search == 1)
		local party_active = auth.remote_search or (resp.remote_search ~= 0 and ui.party_on:Get() == true)
		if auth.was_party_active and not party_active then
			reset_party_search()
			apply_auto_queue(false, nil, resp.remote_search == 0 and "стоп из ТГ" or "авто-поиск пати выключен")
		end
		auth.was_party_active = party_active
		if not in_game and party_active then
			local now_t = os.clock()
			if raw_act == "invite_members" or raw_act == "accept_invite" or raw_act == "wait_more" or raw_act == "leave_party" or raw_act == "kick_members" then
				next_sync_t = math.min(next_sync_t, now_t + 2.5)
			elseif raw_act == "ready_to_queue" or raw_act == "wait_party_leader" or (raw_act == "wait_in_pool" and pool_same <= 1) then
				next_sync_t = math.max(next_sync_t, now_t + 8.0)
			end
		end
		local n_tgt = (type(resp.targets) == "table") and #resp.targets or 0
		local sync_sig = string.format("%s|%d/%d|t=%d|from=%s|act=%s", raw_act, psz, tsz, n_tgt, tostring(resp.from_steam_id or ""), tostring(party_active))
		if party_active and sync_sig ~= auth.last_sync_sig then
			auth.last_sync_sig = sync_sig
			Log.Write(string.format("[DC-Party] Sync: action=%s party=%d/%d diff=%d targets=%d%s",
				raw_act, psz, tsz, tonumber(resp.difficulty) or cur_diff, n_tgt,
				resp.from_steam_id and (" from=" .. tostring(resp.from_steam_id)) or ""))
		end
		if not in_game and party_active then
			if (Engine and Engine.IsInGame and Engine.IsInGame()) or check_party_access(os.clock())
				or cur_diff ~= selected_difficulty() then
				auth.want_accept_from = nil
				return
			end
			if resp.manage_auto_queue then
				if resp.auto_queue == true then
					local live = read_party_snapshot()
					if not live.is_leader or live.size < cur_tsz or tsz ~= cur_tsz then
						apply_auto_queue(false, nil, "состав не готов")
						next_sync_t = math.min(next_sync_t, os.clock() + 2.5)
						return
					end
				end
				apply_auto_queue(resp.auto_queue == true, tonumber(resp.difficulty) or cur_diff)
			end

			if type(resp.kick_steam_ids) == "table" and #resp.kick_steam_ids > 0 then
				for _, ksid in ipairs(resp.kick_steam_ids) do
					if ksid and tostring(ksid) ~= "" then
						gc_party.kick_member(ksid, "hub_in_game_kick")
					end
				end
			end
			if raw_act == "leave_party" then
				auth.want_accept_from = nil
				leave_party()
			elseif raw_act == "kick_members" then
				auth.want_accept_from = nil
			elseif raw_act == "invite_members" and type(resp.targets) == "table" then
				auth.want_accept_from = nil
				for _, tgt in ipairs(resp.targets) do
					if tgt.steam_id then
						send_party_invite(tgt.steam_id)
					end
				end
			elseif raw_act == "accept_invite" then
				local from_sid = tostring(resp.from_steam_id or "")
				if from_sid == "" or from_sid == "0" then
					auth.want_accept_from = nil
				elseif gc_party.is_peer_avoided(from_sid) then
					auth.want_accept_from = nil
				else
					auth.want_accept_from = from_sid
					auth.want_accept_party = tostring(resp.from_party_id or "")
					auth.want_accept_until = os.clock() + 12.0
					accept_party_invite()
				end
			else
				auth.want_accept_from = nil
			end
		elseif in_game and party_active and raw_act == "leave_party" and resp.in_game_leave == true then

			auth.want_accept_from = nil
			leave_party()
			next_sync_t = math.min(next_sync_t, os.clock() + 5.0)
		else
			auth.want_accept_from = nil
		end
	end, "dc_party_sync")
end

function tg.OnGameEnd()
	dash_cache = {}
	if match.boss_cur then
		finalize_boss_stats(shared.stage_boss_killed == true or shared.final_boss_killed == true, true)
	end
	if match.saw_in_progress and not match.logged and ui.log_matches:Get() and get_tg_key() ~= "" and get_base_url() ~= "" then
		local ig_out = match.in_game_outcome or match.lobby_outcome

		local snap = {
			match_id = match.match_id,
			start_gt = match.start_gt,
			start_wall = match.start_wall,
			end_wall = os.clock(),
			max_dota_time = match.max_dota_time,
			max_play_time = match.max_play_time,
			hero = match.hero,
			diff = match.diff,
			diff_hud = match.diff_hud,
			stage = match.stage,
			in_game_outcome = ig_out,
			death_stage = match.death_stage,
			death_cause = match.death_cause,
			unused_saves = match.unused_saves,
			death_log = match.death_log,
			team_auras = match.team_auras,
			boss_stats = match.boss_stats,
			hurt_dmg = match.hurt_dmg,
			tp_dmg = match.tp_dmg,
			healing = match.healing,
			kills = match.kills,
			lasthits = match.lasthits,
			deaths = match.deaths,
			real_deaths = match.real_deaths,
			assists = match.assists,
			networth = match.networth,
			teammates = match.teammates,
		}
		match.pending_post = {
			snap = snap,
			safe_leave = shared.tg_safe_leave == true,
			final_boss_killed = shared.match_final_clear == true or shared.final_boss_killed == true,
			min_accept_t = os.clock() + 1.8,
			deadline = os.clock() + 24.0,
			next_scan = os.clock() + 0.55,
		}
	end
	reset_match()
	next_sync_t = 0
	if ui.network:Get() and (ui.party_on:Get() or auth.remote_search) and ui.manage_aq:Get() and get_base_url() ~= "" then
		apply_auto_queue(false)
	end
end

return tg
end)()}
