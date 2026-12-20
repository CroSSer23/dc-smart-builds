__modules[#__modules + 1] = {"pilot_update", (function()
local upd = {}
local PAGES = __require("assets.dc_menu")

local BASE = "https://lua.vadymloves.beer/pilot/"
local CFG = "dc_pilot_update"
local NAME = "carnival_pilot.lua"
local EVERY, RETRY, MIN_SIZE = 3600, 600, 500000
local AUTO_RETRY, AUTO_RETRY_MAX = 90, 3

local lang_w = Menu.Find("SettingsHidden", "", "", "", "Main", "Language")
local lang_n = lang_w and lang_w:List()[lang_w:Get() + 1]
local RU = (lang_n and lang_n:match("%a+")) == "ru"
local S = RU and {
	group = "Обновления", auto = "Обновлять автоматически", auto_tip = "Проверяет сервер при запуске и раз в час. Вне матча сразу перезагружает скрипты.",
	idle = "Проверить обновления", checking = "Проверяю...", latest = "Последняя версия %s", available = "Обновить до %s",
	loading = "Скачиваю %s...", done = "Обновлено до %s, перезагрузить", err_net = "Сервер не ответил, повторить", err_file = "Файл битый, повторить",
	err_write = "Не могу записать файл", err_path = "Не нашёл файл скрипта",
} or {
	group = "Updates", auto = "Update automatically", auto_tip = "Checks the server on start and every hour. Outside a match it reloads scripts right away.",
	idle = "Check for updates", checking = "Checking...", latest = "Latest version %s", available = "Update to %s",
	loading = "Downloading %s...", done = "Updated to %s, reload", err_net = "Server did not answer, retry", err_file = "File came broken, retry",
	err_write = "Cannot write the script file", err_path = "Script file not found",
}

local st = {st = "idle", latest = nil, err = nil, next_check = 0, first = true, path = nil, reload_at = nil, shown = nil, retry_at = nil, retries = 0, tries = {}}

local function plan_retry()
	if not upd.ui_auto:Get() or st.retries >= AUTO_RETRY_MAX then return end
	st.retries = st.retries + 1
	st.retry_at = os.clock() + AUTO_RETRY
	Log.Write(string.format("[CarnivalPilot] update failed (%s), retry %d/%d in %ds", tostring(st.err), st.retries, AUTO_RETRY_MAX, AUTO_RETRY))
end

local function num(v)
	local a, b, c = tostring(v or ""):gsub("%-local%d+$", ""):match("^(%d+)%.(%d+)%.(%d+)$")
	if not a then return 0 end
	return tonumber(a) * 1000000 + tonumber(b) * 1000 + tonumber(c)
end

local function script_path()
	if st.path ~= nil then return st.path or nil end
	local list = {}
	local getinfo = type(debug) == "table" and debug.getinfo or nil
	if getinfo then
		local ok, info = pcall(getinfo, 1, "S")
		local src = ok and type(info) == "table" and type(info.source) == "string" and info.source or ""
		if src:match("^@.+%.lua$") then list[#list + 1] = src:sub(2) end
	end
	local dir = Engine.GetCheatDirectory() or ""
	if dir ~= "" and not dir:match("[\\/]$") then dir = dir .. "\\" end
	list[#list + 1] = dir .. "scripts\\" .. NAME
	for i = 1, 9 do
		list[#list + 1] = dir .. "scripts\\carnival_pilot (" .. i .. ").lua"
		list[#list + 1] = dir .. "scripts\\carnival_pilot(" .. i .. ").lua"
	end
	st.path = false
	local first
	for _, path in ipairs(list) do
		local ok, f = pcall(io.open, path, "rb")
		if ok and f then
			local head = f:read(64) or ""
			f:close()
			if head:match('^%s*local DC_VERSION = "([%d%.]+)"') == DC_VERSION then
				st.path = path
				break
			end
			first = first or path
		end
	end
	if not st.path and first then st.path = first end
	return st.path or nil
end

local function read(path)
	local ok, f = pcall(io.open, path, "rb")
	if not ok or not f then return nil end
	local body = f:read("a")
	f:close()
	return body
end

local function save(path, body)
	local ok, f = pcall(io.open, path, "wb")
	if not ok or not f then return false end
	local written = f:write(body)
	local closed = f:close()
	if written == nil or not closed then return false end
	local back = read(path)
	return back ~= nil and #back == #body
end

local function get(file, check, done)
	local ok, sent = pcall(HTTP.Request, "GET", BASE .. file .. "?t=" .. os.time(), {timeout = 30}, function(res)
		local body = tonumber(res and res.code) == 200 and type(res.response) == "string" and res.response or nil
		local okc, good = pcall(check, body or "")
		local okd, err = pcall(done, body and okc and good and body or nil, body ~= nil)
		if not okd then st.st, st.err = "error", "err_net"; Log.Write("[CarnivalPilot] update error: " .. tostring(err)) end
	end, "dc_pilot_update_" .. file)
	if not ok or sent == false then done(nil, false) end
end

local install

local function check(manual)
	if st.st == "checking" or st.st == "loading" or st.st == "done" then return end
	st.st, st.err, st.since = "checking", nil, os.clock()
	get("latest.txt", function(body) return body:match("^%s*%d+%.%d+%.%d+%s*$") ~= nil end, function(body)
		local v = body and body:match("^%s*(%d+%.%d+%.%d+)%s*$")
		if not v then
			st.st, st.err = manual and "error" or "idle", "err_net"
			return
		end
		Config.WriteInt(CFG, "checked", os.time())
		if st.latest ~= v then st.retries, st.retry_at = 0, nil end
		st.latest = v
		if num(v) <= num(DC_VERSION) then
			st.st = "latest"
			return
		end
		st.st = "available"
		if upd.ui_auto:Get() and (st.tries[v] or 0) < 3 and Config.ReadInt(CFG, "tried", 0) ~= num(v) then
			install()
		end
	end)
end

install = function()
	local want = st.latest
	if not want or num(want) <= num(DC_VERSION) or st.st == "loading" or st.st == "done" then return end
	local path = script_path()
	if not path then
		st.st, st.err = "error", "err_path"
		return
	end
	st.st, st.err, st.since = "loading", nil, os.clock()
	get(NAME, function(body)
		return #body >= MIN_SIZE and body:match('^%s*local DC_VERSION = "([%d%.]+)"') == want and body:match("return suite%s*$") ~= nil
	end, function(body, got)
		if not body then
			if got then st.tries[want] = (st.tries[want] or 0) + 1 end
			st.st, st.err = "error", got and "err_file" or "err_net"
			plan_retry()
			return
		end
		local old = read(path)
		if old and not save(path .. ".backup", old) then
			st.tries[want] = (st.tries[want] or 0) + 1
			st.st, st.err = "error", "err_write"
			return
		end
		local tmp = path .. ".tmp"
		if not save(tmp, body) then
			st.tries[want] = (st.tries[want] or 0) + 1
			st.st, st.err = "error", "err_write"
			return
		end
		pcall(os.remove, path)
		local okr, moved = pcall(os.rename, tmp, path)
		if not okr or not moved then
			if not save(path, body) then
				if old then save(path, old) end
				st.tries[want] = (st.tries[want] or 0) + 1
			st.st, st.err = "error", "err_write"
				return
			end
			pcall(os.remove, tmp)
		end
		st.st, st.retries, st.retry_at = "done", 0, nil
		Config.WriteInt(CFG, "tried", num(want))
		Log.Write("[CarnivalPilot] updated to " .. want)
	end)
end

local g = PAGES.group(PAGES.service, "Pilot Updates")
pcall(g.ForceLocalization, g, S.group)
upd.ui_auto = g:Find("Pilot Auto Update") or g:Switch("Pilot Auto Update", true, "\u{f021}")
pcall(upd.ui_auto.ForceLocalization, upd.ui_auto, S.auto)
pcall(upd.ui_auto.ToolTip, upd.ui_auto, S.auto_tip)
upd.ui_btn = g:Find("Pilot Update Action") or g:Button("Pilot Update Action", function() end)
upd.ui_btn:SetCallback(function()
	if st.st == "done" then
		st.reload_at = os.clock() + 0.2
	elseif st.st == "available" or (st.st == "error" and st.latest and num(st.latest) > num(DC_VERSION) and st.err ~= "err_path") then
		install()
	else
		check(true)
	end
end)

local function in_game()
	return Engine.IsInGame and Engine.IsInGame() == true
end

function upd.OnFrame()
	local now = os.clock()
	if (st.st == "checking" or st.st == "loading") and now - (st.since or now) > 45 then
		local was = st.st
		st.st, st.err = "error", "err_net"
		if was == "loading" then plan_retry() end
	end
	if st.retry_at and now >= st.retry_at then
		st.retry_at = nil
		if st.st == "error" and upd.ui_auto:Get() then install() end
	end
	if st.reload_at and now >= st.reload_at then
		st.reload_at = nil
		pcall(Engine.ReloadScriptSystem)
		return
	end
	if st.st == "done" and upd.ui_auto:Get() and not in_game() and not st.reload_at then
		st.reload_at = now + 2
	end
	local key = st.st .. (st.err or "") .. tostring(st.latest)
	if key ~= st.shown then
		st.shown = key
		local text
		if st.st == "error" then text = S[st.err or "err_net"]
		elseif st.st == "idle" then text = S.idle
		elseif st.st == "checking" then text = S.checking
		elseif st.st == "latest" then text = string.format(S.latest, DC_VERSION)
		else text = string.format(S[st.st], tostring(st.latest)) end
		pcall(upd.ui_btn.ForceLocalization, upd.ui_btn, text)
	end
	if now < 5 or now < st.next_check then return end
	st.next_check = now + RETRY
	if not upd.ui_auto:Get() then return end
	if not st.first and os.time() - Config.ReadInt(CFG, "checked", 0) < EVERY then return end
	st.first = false
	check(false)
end

return upd
end)()}
