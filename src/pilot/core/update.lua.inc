__modules[#__modules + 1] = {"pilot_update", (function()
local upd = {}
local PAGES = __require("assets.dc_menu")
local shared = __require("assets.dc_shared")

local BASE = "https://lua.vadymloves.beer/pilot/"
local MIRROR = "https://raw.githubusercontent.com/CroSSer23/dc-smart-builds/main/pilot/"
local CFG = "dc_pilot_update"
local NAME = "carnival_pilot.lua"
local EVERY, RETRY, MIN_SIZE = 3600, 600, 500000
local AUTO_RETRY, AUTO_RETRY_MAX = 90, 3
local PART, PART_TRIES, STALE_RETRY = 262144, 5, 20

local RU = PAGES.is_ru
local S = RU and {
	group = "Обновления", auto = "Обновлять скрипт и веса модели", auto_tip = "Проверяет сервер при запуске и раз в час, сам скачивает новый скрипт и веса модели. Вне матча сразу перезагружает скрипты. Выключено: только показывает уведомление, что вышло обновление.",
	idle = "Проверить обновления", checking = "Проверяю...", latest = "Последняя версия %s", w_date = ", веса от %s.%s", available = "Обновить до %s",
	loading = "Скачиваю %s...", loading_pct = "Скачиваю %s: %d%%", done = "Обновлено до %s, перезагрузить", err_net = "Сервер не ответил, повторить", err_file = "Файл битый, повторить",
	err_write = "Не могу записать файл", err_path = "Не нашёл файл скрипта",
	w_available = "Скачать новые веса", w_loading = "Скачиваю веса", w_loading_pct = "Скачиваю веса: %d%%", w_done = "Веса обновлены",
} or {
	group = "Updates", auto = "Update script and model weights", auto_tip = "Checks the server on start and every hour, downloads the new script and model weights. Outside a match it reloads scripts right away. Off: only shows a notice that an update is out.",
	idle = "Check for updates", checking = "Checking...", latest = "Latest version %s", w_date = ", weights from %s.%s", available = "Update to %s",
	loading = "Downloading %s...", loading_pct = "Downloading %s: %d%%", done = "Updated to %s, reload", err_net = "Server did not answer, retry", err_file = "File came broken, retry",
	err_write = "Cannot write the file", err_path = "Script file not found",
	w_available = "Download new weights", w_loading = "Downloading weights", w_loading_pct = "Downloading weights: %d%%", w_done = "Weights updated",
}

local st = {st = "idle", latest = nil, err = nil, next_check = 0, first = true, path = nil, reload_at = nil, shown = nil, retry_at = nil, retries = 0, tries = {}}
local wt = {st = "idle", retries = 0}

local function plan_retry(delay)
	if delay then
		st.retry_at = os.clock() + delay
		return
	end
	if not upd.ui_auto:Get() or st.retries >= AUTO_RETRY_MAX then return end
	st.retries = st.retries + 1
	st.retry_at = os.clock() + AUTO_RETRY
	Log.Write(string.format("[CarnivalPilot] update failed (%s), retry %d/%d in %ds", tostring(st.err), st.retries, AUTO_RETRY_MAX, AUTO_RETRY))
end

local function num(v)
	local a, b, c, d = tostring(v or ""):gsub("%-local%d+$", ""):match("^(%d+)%.(%d+)%.(%d+)%.?(%d*)$")
	if not a then return 0 end
	return tonumber(a) * 1000000 + tonumber(b) * 10000 + tonumber(c) * 100 + (tonumber(d) or 0)
end

local function script_path()
	if st.path ~= nil then return st.path or nil end
	local list = {}
	local getinfo = type(debug) == "table" and debug.getinfo or nil
	if getinfo then
		local ok, info = pcall(getinfo, 2, "S")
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
	return back == body
end

local function get(o, file, done, timeout)
	local job, data = o.job, {timeout = timeout or 30}
	local name, from, len = file:match("^([^?]+)%?from=(%d+)&len=(%d+)$")
	local url = (o.mirror and MIRROR or BASE) .. (o.mirror and name or file)
	if o.mirror and name then data.headers = {["Range"] = string.format("bytes=%d-%d", from, from + len - 1), ["Accept-Encoding"] = "identity"} end
	url = url .. (url:find("?", 1, true) and "&" or "?") .. "t=" .. os.time()
	local ok, sent = pcall(HTTP.Request, "GET", url, data, function(res)
		if job ~= o.job then return end
		local code = tonumber(res and res.code)
		local body = (code == 200 or code == 206 and name ~= nil) and type(res.response) == "string" and res.response or nil
		if not body then
			Log.Write(string.format("[CarnivalPilot] update http %s%s: code %s, error %s %s", o.mirror and "github " or "", file, tostring(res and res.code), tostring(res and res.error_code), tostring(res and res.error_message)))
		end
		local okd, err = pcall(done, body)
		if not okd then o.st, o.err = "error", "err_net"; Log.Write("[CarnivalPilot] update error: " .. tostring(err)) end
	end, "dc_pilot_update_" .. file)
	if not ok or sent == false then
		Log.Write("[CarnivalPilot] update http " .. file .. ": not sent " .. tostring(sent))
		done(nil)
	end
end

local function verdict(body, want, size, sum)
	if not body then return "err_net" end
	local v = body:match('^%s*local DC_VERSION = "([%d%.]+)"')
	if v and num(v) < num(want) then return "stale" end
	if #body ~= size or v ~= want or not body:match("return suite%s*$") then return "err_file" end
	if string.format("%08x", shared.hash32(body)) ~= sum then return "err_file" end
end

local install

local function check(manual, mirror)
	if not mirror and st.st == "checking" or st.st == "loading" or st.st == "done" then return end
	st.mirror, st.manual = mirror, manual
	st.st, st.err, st.since = "checking", nil, os.clock()
	st.job = (st.job or 0) + 1
	get(st, "latest.txt", function(body)
		local v = body and body:match("^%s*(%d+%.%d+%.[%d%.]*%d)%s*$")
		if not v then
			if not mirror then return check(manual, true) end
			st.st, st.err, st.mirror = manual and "error" or "idle", "err_net", nil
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

local function fail(want, why, detail)
	st.stale = why == "stale" and (st.stale or 0) + 1 or 0
	if why == "stale" and st.stale <= 6 then
		st.st, st.err = "error", "err_net"
		Log.Write("[CarnivalPilot] update: server still sends the old file, retry in " .. STALE_RETRY .. "s")
		plan_retry(STALE_RETRY)
		return
	end
	if not st.mirror and (why == "err_net" or why == "err_file") then
		Log.Write(string.format("[CarnivalPilot] update %s: %s %s, trying github", want, why, tostring(detail or "")))
		st.st, st.mirror = "error", true
		return install()
	end
	st.mirror = nil
	if why == "err_file" or why == "err_write" then st.tries[want] = (st.tries[want] or 0) + 1 end
	st.st, st.err = "error", why == "stale" and "err_file" or why
	Log.Write(string.format("[CarnivalPilot] update %s failed: %s %s", want, why, tostring(detail or "")))
	plan_retry()
end

local function replace(path, body)
	local old = read(path)
	if old and not save(path .. ".backup", old) then return "backup" end
	local tmp = path .. ".tmp"
	if not save(tmp, body) then return "tmp" end
	local function move(a, b)
		local ok, moved = pcall(os.rename, a, b)
		return ok and moved
	end
	if move(tmp, path) then return end
	local prior = path .. ".rollback"
	if not old or not move(path, prior) then
		pcall(os.remove, tmp)
		return "file"
	end
	if not move(tmp, path) then
		if not move(prior, path) and not save(path, old) then return "rollback" end
		pcall(os.remove, tmp)
		return "file"
	end
	pcall(os.remove, prior)
end

local function write(want, path, body)
	local bad = replace(path, body)
	if bad then return fail(want, "err_write", bad) end
	st.st, st.retries, st.retry_at, st.pct = "done", 0, nil, nil
	Config.WriteInt(CFG, "tried", num(want))
	Log.Write("[CarnivalPilot] updated to " .. want)
end

local function by_parts(o, file, total, sum, judge, done)
	local keep = o.keep
	if not keep or keep.sum ~= sum then
		keep = {sum = sum, buf = {}, from = 0}
		o.keep = keep
	end
	local fails, whole = 0, false
	local function step()
		local buf, from = keep.buf, keep.from
		if from >= total then
			o.keep = nil
			local body = table.concat(buf)
			return done(body, judge(body), "parts " .. #body .. "/" .. total)
		end
		o.since, o.pct = os.clock(), math.floor(from * 100 / total)
		get(o, file .. "?from=" .. from .. "&len=" .. PART, function(body)
			if body and #body == total then
				keep.buf, keep.from = {body}, total
				return step()
			end
			if body and o.mirror and from + PART < total then body = body:match("^.*\n") end
			if body and #body > 0 and #body <= PART and from + #body <= total then
				buf[#buf + 1] = body
				keep.from, fails = from + #body, 0
				return step()
			end
			fails = fails + 1
			if fails >= PART_TRIES and o.mirror and not whole then
				whole, o.since, o.limit = true, os.clock(), 130
				return get(o, file, function(all)
					if all and #all == total then keep.buf, keep.from = {all}, total end
					step()
				end, 120)
			end
			if fails >= PART_TRIES then return done(nil, body and "err_file" or "err_net", "part at " .. from) end
			step()
		end, 60)
	end
	step()
end

local function pull(o, file, total, sum, judge, done)
	o.since, o.limit = os.clock(), 130
	get(o, file, function(body)
		local why = judge(body)
		if not why or why == "stale" then return done(body, why) end
		Log.Write(string.format("[CarnivalPilot] update full download %s (%s of %d bytes), trying parts", why, tostring(body and #body), total))
		o.since, o.limit = os.clock(), 75
		by_parts(o, file, total, sum, judge, done)
	end, 120)
end

install = function()
	local want = st.latest
	if not want or num(want) <= num(DC_VERSION) or st.st == "loading" or st.st == "done" then return end
	local path = script_path()
	if not path then
		st.st, st.err = "error", "err_path"
		return
	end
	st.job = (st.job or 0) + 1
	st.st, st.err, st.since, st.pct, st.limit = "loading", nil, os.clock(), nil, 130
	get(st, "manifest.txt", function(m)
		local v, size, sum = (m or ""):match("^%s*(%d+%.%d+%.[%d%.]*%d)%s+(%d+)%s+(%x%x%x%x%x%x%x%x)%s*$")
		size = tonumber(size)
		if v and num(v) < num(want) then return fail(want, "stale", "manifest " .. v) end
		if v ~= want or not size or size < MIN_SIZE then return fail(want, "err_net", "manifest " .. tostring(m and m:sub(1, 60))) end
		sum = sum:lower()
		pull(st, NAME, size, sum, function(body) return verdict(body, want, size, sum) end, function(body, why, detail)
			if why then return fail(want, why, detail) end
			write(want, path, body)
		end)
	end)
end

local function weights_here(path, version)
	local ok, f = pcall(io.open, path, "rb")
	if not ok or not f then return 0 end
	local have, stamp = (f:read(64) or ""):match("^carnival_weights (%S+) (%d+)")
	local size = f:seek("end") or 0
	f:seek("set", math.max(0, size - 8))
	local tail = f:read(8) or ""
	f:close()
	return have == version and tail:find("\nend%s*$") and tonumber(stamp) or 0
end

local function weights_date()
	if not shared.brain_file then return "" end
	local path, version = shared.brain_file()
	local month, day = tostring(weights_here(path, version)):match("^%d%d%d%d(%d%d)(%d%d)")
	return day and string.format(S.w_date, day, month) or ""
end

local weights_check
local function weights_failed(why, detail)
	if not wt.mirror and why ~= "err_write" then
		Log.Write("[CarnivalPilot] weights " .. tostring(wt.latest) .. ": " .. why .. " " .. tostring(detail or "") .. ", trying github")
		wt.st = "error"
		return weights_check(true, true)
	end
	wt.mirror = nil
	wt.st, wt.err, wt.pct = "error", why, nil
	Log.Write("[CarnivalPilot] weights " .. tostring(wt.latest) .. " failed: " .. why .. " " .. tostring(detail or ""))
	if upd.ui_auto:Get() and wt.retries < AUTO_RETRY_MAX then
		wt.retries, wt.retry_at = wt.retries + 1, os.clock() + AUTO_RETRY
	end
end

local function outdated(new) return weights_here(new.path, new.version) < tonumber(new.stamp) end

local function weights_missed(mirror)
	local held = wt.held
	wt.st, wt.held = "idle", nil
	if mirror and held and outdated(held) then
		wt.new = held
		weights_failed("err_net", "no newer weights on github")
	end
end

local function weights_install()
	local new = wt.new
	if not new or wt.st == "loading" or wt.st == "checking" then return end
	if not outdated(new) then
		wt.st, wt.new = "idle", nil
		return
	end
	wt.job = (wt.job or 0) + 1
	wt.st, wt.err, wt.pct, wt.retry_at, wt.limit = "loading", nil, nil, nil, 75
	by_parts(wt, new.file, new.size, new.sum, function(body)
		if #body ~= new.size or not body:find("^carnival_weights " .. new.version .. " " .. new.stamp .. "%s") or not body:find("\nend%s*$", -8) then return "err_file" end
		if string.format("%08x", shared.hash32(body)) ~= new.sum then return "err_file" end
	end, function(body, why, detail)
		if why then return weights_failed(why, detail) end
		if not outdated(new) then
			wt.st, wt.new, wt.pct = "idle", nil, nil
			return
		end
		local bad = replace(new.path, body)
		if bad then return weights_failed("err_write", bad) end
		wt.st, wt.pct, wt.retries, wt.new = "done", nil, 0, nil
		if shared.brain_reload then shared.brain_reload() end
		Log.Write("[CarnivalPilot] weights updated to " .. new.stamp)
	end)
end

weights_check = function(now, mirror)
	if not mirror and wt.st == "checking" or wt.st == "loading" or not shared.brain_file then return end
	local path, version, file = shared.brain_file()
	wt.job, wt.mirror, wt.now = (wt.job or 0) + 1, mirror, now
	wt.held, wt.new = wt.new or wt.held, nil
	wt.st, wt.err, wt.since, wt.limit, wt.pct, wt.retry_at = "checking", nil, os.clock(), 45, nil, nil
	get(wt, "weights.txt", function(m)
		local v, stamp, size, sum = (m or ""):match("^%s*(%d+)%s+(%d+)%s+(%d+)%s+(%x%x%x%x%x%x%x%x)%s*$")
		if not v and not mirror then return weights_check(now, true) end
		if v ~= version or tonumber(stamp) <= weights_here(path, version) then return weights_missed(mirror) end
		wt.st, wt.latest, wt.held = "available", stamp, nil
		wt.new = {path = path, file = file, version = version, stamp = stamp, size = tonumber(size), sum = sum:lower()}
		if now or upd.ui_auto:Get() then weights_install() end
	end)
end

local g = PAGES.group(PAGES.service, "Pilot Updates")
pcall(g.ForceLocalization, g, S.group)
upd.ui_auto = g:Find("Pilot Auto Update") or g:Switch("Pilot Auto Update", true, "\u{f021}")
pcall(upd.ui_auto.ForceLocalization, upd.ui_auto, S.auto)
pcall(upd.ui_auto.ToolTip, upd.ui_auto, S.auto_tip)
upd.ui_btn = g:Find("Pilot Update Action") or g:Button("Pilot Update Action", function() end)
local function script_waits()
	return st.st == "available" or st.st == "error" and st.latest ~= nil and num(st.latest) > num(DC_VERSION)
end
local function weights_wait() return wt.new ~= nil and (wt.st == "available" or wt.st == "error") end
local function act_weights()
	if not weights_wait() then return end
	wt.retries = 0
	if wt.st == "error" then weights_check(true) else weights_install() end
end
local function act()
	if st.st == "done" then
		st.reload_at, st.reload_manual = os.clock() + 0.2, true
	elseif script_waits() and st.err ~= "err_path" then
		install()
	elseif weights_wait() then
		act_weights()
	else
		wt.due, wt.retries = true, 0
		check(true)
	end
end
upd.ui_btn:SetCallback(act)

local function in_game()
	return Engine.IsInGame and Engine.IsInGame() == true
end

shared.update_state = function()
	return {script = st.st, version = st.latest, waits = script_waits(), pct = st.pct, err = st.err and S[st.err], auto = upd.ui_auto:Get() == true,
		weights = wt.st, stamp = wt.latest, w_waits = weights_wait(), w_pct = wt.pct, w_err = wt.err and S[wt.err], in_game = in_game(), act = act, act_weights = act_weights,
		just = Config.ReadInt(CFG, "tried", 0) == num(DC_VERSION)}
end

local function weights_tick(now)
	if (wt.st == "checking" or wt.st == "loading") and now - (wt.since or now) > (wt.limit or 45) then
		wt.job = (wt.job or 0) + 1
		if wt.st == "loading" then weights_failed("err_net", "timeout") elseif not wt.mirror then weights_check(wt.now, true) else weights_missed(true) end
	end
	if in_game() or st.st == "checking" or st.st == "loading" or st.st == "done" then return end
	if wt.retry_at and now >= wt.retry_at then
		wt.retry_at = nil
		if wt.st == "error" and upd.ui_auto:Get() then weights_check() end
	elseif wt.due then
		wt.due = nil
		weights_check()
	end
end

function upd.OnFrame()
	local now = os.clock()
	weights_tick(now)
	if (st.st == "checking" or st.st == "loading") and now - (st.since or now) > (st.st == "loading" and st.limit or 45) then
		local was = st.st
		st.job = (st.job or 0) + 1
		st.st, st.err = "error", "err_net"
		if was == "loading" then
			fail(st.latest, "err_net", "timed out at " .. tostring(st.pct or 0) .. "%")
		elseif not st.mirror then
			check(st.manual, true)
		end
	end
	if st.retry_at and now >= st.retry_at then
		st.retry_at = nil
		if st.st == "error" and upd.ui_auto:Get() then install() end
	end
	if st.reload_at and now >= st.reload_at then
		local manual = st.reload_manual
		st.reload_at, st.reload_manual = nil, nil
		if manual or (upd.ui_auto:Get() and not in_game()) then
			pcall(Engine.ReloadScriptSystem)
			return
		end
	end
	if st.st == "done" and upd.ui_auto:Get() and not in_game() and not st.reload_at then
		st.reload_at = now + 2
	end
	local key = st.st .. (st.err or "") .. tostring(st.latest) .. tostring(st.pct) .. wt.st .. tostring(wt.pct)
	if key ~= st.shown then
		st.shown = key
		local text
		if (st.st == "latest" or st.st == "idle") and (wt.st == "available" or wt.st == "loading" or wt.st == "done") then text = wt.pct and string.format(S.w_loading_pct, wt.pct) or S["w_" .. wt.st]
		elseif st.st == "latest" and wt.st == "error" then text = S[wt.err or "err_net"]
		elseif st.st == "error" then text = S[st.err or "err_net"]
		elseif st.st == "idle" then text = S.idle
		elseif st.st == "checking" then text = S.checking
		elseif st.st == "latest" then text = string.format(S.latest, DC_VERSION) .. weights_date()
		elseif st.st == "loading" and st.pct then text = string.format(S.loading_pct, tostring(st.latest), st.pct)
		else text = string.format(S[st.st], tostring(st.latest)) end
		pcall(upd.ui_btn.ForceLocalization, upd.ui_btn, text)
	end
	if now < 5 or now < st.next_check then return end
	st.next_check = now + RETRY
	if not st.first and os.time() - Config.ReadInt(CFG, "checked", 0) < EVERY then return end
	st.first, wt.due, wt.retries = false, true, 0
	check(false)
end

return upd
end)()}
