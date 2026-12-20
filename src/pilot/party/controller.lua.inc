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

