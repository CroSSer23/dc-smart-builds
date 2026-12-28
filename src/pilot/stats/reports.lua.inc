__modules[#__modules + 1] = {"bugreport", (function()
local bugreport = {}

local PAGES = __require("assets.dc_menu")
local shared = __require("assets.dc_shared")

local URL = "https://lua.vadymloves.beer/report"
local TAIL = 1024 * 1024
local KEEP = 2 * 1024 * 1024

local TEXT = {
	en = {
		group = "Bug Report", comment = "What went wrong", send = "Send bug report",
		comment_tip = "Describe the bug: what the bot did and what it should have done.",
		send_tip = "Sends your comment and the end of the game log to the developer.",
		sending = "Sending...", sent = "Sent, thank you!", empty = "Write a comment first",
		fail = "Failed, try later", wait = "Wait 20 s",
		auto = "Auto-send runs",
		auto_tip = "After every run, sends the run history, the self-play trace and the Carnival lines of debug.log to the developer.",
	},
	ru = {
		group = "Баг-репорт", comment = "Что пошло не так", send = "Отправить баг-репорт",
		comment_tip = "Опиши баг: что бот сделал и что должен был сделать.",
		send_tip = "Отправляет комментарий и конец лога игры разработчику.",
		sending = "Отправка...", sent = "Отправлено, спасибо!", empty = "Сначала напиши комментарий",
		fail = "Не вышло, попробуй позже", wait = "Подожди 20 с",
		auto = "Автоотправка забегов",
		auto_tip = "После каждого забега отправляет разработчику историю забегов, журнал self-play и строки Carnival из debug.log.",
	},
}

local S = PAGES.is_ru and TEXT.ru or TEXT.en

local st = {busy = false, last = -100, reset_at = nil}

local function jstr(s)
	local map = {['"'] = '\\"', ['\\'] = '\\\\', ['\n'] = '\\n', ['\r'] = '\\r', ['\t'] = '\\t'}
	return '"' .. (tostring(s or ""):gsub('[%c"\\]', function(c) return map[c] or string.format("\\u%04x", c:byte()) end)) .. '"'
end

local function read_log()
	local dir = Engine.GetCheatDirectory():gsub("[\\/]$", "")
	local f = io.open(dir .. "\\debug.log", "rb")
	local raw = ""
	if f then
		local size = f:seek("end") or 0
		f:seek("set", math.max(0, size - TAIL))
		raw = f:read("a") or ""
		if size > TAIL then raw = raw:gsub("^[^\n]*\n", "", 1) end
		f:close()
	end
	local own = {"[CarnivalPilot", "[Build", "[SelfPlay", "[Self-Play]", "[DCAutoplay]", "[DCQueue]", "[DC-", "[Stats]", "[dump]", "[bdump]", "[LocalTest]"}
	local out, skip = {}, true
	for line in raw:gmatch("[^\n]*") do
		if line:find("[script='", 1, true) then
			skip = not (line:find("carnival_pilot", 1, true) or line:find("dark_carnival", 1, true))
		elseif not (line:find("^%s") or line:find("^stack traceback")) then
			skip = true
			for _, tag in ipairs(own) do
				if line:sub(1, #tag) == tag then skip = false break end
			end
		end
		if not skip and line ~= "" then out[#out + 1] = line end
	end
	local text = table.concat(out, "\n"):gsub("7656119%d%d%d%d%d%d%d%d%d%d", "7656119**********"):gsub("([Uu]sers[\\/])[^\\/\n]+", "%1***")
	if #text > KEEP then text = text:sub(-KEEP):gsub("^[^\n]*\n", "", 1) end
	local trace = ""
	local tf = io.open(dir .. "\\dc_selfplay_trace.log", "rb")
	if tf then
		local ts = tf:seek("end") or 0
		tf:seek("set", math.max(0, ts - 1024 * 1024))
		trace = tf:read("a") or ""
		tf:close()
		if ts > 1024 * 1024 then trace = trace:gsub("^[^\n]*\n", "", 1) end
	end
	local ring = shared.dbg_ring
	if ring and ring.n > 0 then
		local tr = {}
		local from = trace ~= "" and ((ring.flushed or 0) + 1) or (ring.n - 1999)
		for i = math.max(1, from, ring.n - 1999), ring.n do tr[#tr + 1] = ring[(i - 1) % 2000 + 1] end
		if #tr > 0 then trace = trace .. table.concat(tr, "\n") end
	end
	if trace ~= "" then text = text .. "\n\n===== SELFPLAY TRACE =====\n" .. trace end
	local hits = shared.hazard_hits
	if hits and #hits > 0 then
		local hl = {}
		for _, h in ipairs(hits) do
			hl[#hl + 1] = string.format("t=%.1f %s dmg=%.0f lead=%s %s state=%s reason=%s sent=%s", tonumber(h.time) or 0, tostring(h.spell), tonumber(h.damage) or 0, h.lead and string.format("%.2f", h.lead) or "-", tostring(h.detection), tostring(h.state), tostring(h.reason or "-"), tostring(h.sent)) .. (h.place and " " .. h.place or "")
		end
		text = text .. "\n\n===== HAZARD HITS =====\n" .. table.concat(hl, "\n")
	end
	return text
end

local function read_runs()
	local dir = Engine.GetCheatDirectory():gsub("[\\/]$", "")
	local f = io.open(dir .. "\\dc_pilot_runs.jsonl", "rb")
	if not f then return "" end
	local size = f:seek("end") or 0
	f:seek("set", math.max(0, size - 1024 * 1024))
	local raw = f:read("a") or ""
	f:close()
	if size > 1024 * 1024 then raw = raw:gsub("^[^\n]*\n", "", 1) end
	return raw
end

local function game_state()
	local parts = {}
	local ok_g, in_game = pcall(Engine.IsInGame)
	parts[#parts + 1] = "in_game=" .. tostring(ok_g and in_game)
	local ok_l, level = pcall(Engine.GetLevelNameShort)
	if ok_l and level then parts[#parts + 1] = "map=" .. tostring(level) end
	return table.concat(parts, " ")
end

local function hero_name()
	local hero = Heroes and Heroes.GetLocal and Heroes.GetLocal()
	return hero and NPC.GetUnitName(hero) or ""
end

local menu = PAGES.group(PAGES.service, "Bug Report")
menu:ForceLocalization(S.group)
local ui = {}
ui.comment = menu:Find("What went wrong") or menu:Input("What went wrong", "")
ui.comment:ForceLocalization(S.comment)
ui.comment:ToolTip(__tipwrap(S.comment_tip))

local function status(text)
	if ui.send then pcall(ui.send.ForceLocalization, ui.send, text) end
	st.reset_at = os.clock() + 4
	if Log and Log.Write then Log.Write("[DC-BugReport] " .. text) end
end

local function send()
	if st.busy then return status(S.wait) end
	local comment = shared.utf8(ui.comment:Get() or ""):gsub("^%s+", ""):gsub("%s+$", "")
	if comment == "" then return status(S.empty) end
	if os.clock() - st.last < 20 then return status(S.wait) end
	local request = {}
	st.manual = request
	st.busy, st.last = true, os.clock()
	status(S.sending)
	local ok_l, log_text = pcall(read_log)
	if not ok_l then log_text = "read_log error: " .. tostring(log_text) end
	local body = "{" .. table.concat({
		'"comment":' .. jstr(comment),
		'"version":' .. jstr("pilot-" .. DC_VERSION),
		'"hero":' .. jstr(hero_name()),
		'"state":' .. jstr(game_state()),
		'"log":' .. jstr("===== RUNS dc_pilot_runs.jsonl =====\n" .. (select(2, pcall(read_runs)) or "") .. "\n\n" .. log_text),
	}, ",") .. "}"
	local ok, sent = pcall(HTTP.Request, "POST", URL, {
		headers = {["Content-Type"] = "application/json", ["User-Agent"] = "dc-bugreport"},
		data = body,
		timeout = 60,
	}, function(res)
		if st.manual ~= request then return end
		st.manual = nil
		st.busy = false
		if tonumber(res and res.code) == 200 then
			ui.comment:Set("")
			status(S.sent)
		elseif tonumber(res and res.code) == 429 then
			status(S.wait)
		else
			status(S.fail)
			if Log and Log.Write then Log.Write("[DC-BugReport] http " .. tostring(res and res.code) .. " " .. tostring(res and (res.error_message or res.error_code or res.error))) end
		end
	end, "dc_bugreport")
	if not ok or sent == false then
		st.manual = nil
		st.busy = false
		status(S.fail)
		if Log and Log.Write then Log.Write("[DC-BugReport] request error: " .. tostring(sent)) end
	end
end

ui.auto = menu:Find("Auto send runs") or menu:Switch("Auto send runs", true)
pcall(ui.auto.ForceLocalization, ui.auto, S.auto)
pcall(ui.auto.ToolTip, ui.auto, S.auto_tip)

ui.send = menu:Find("Send bug report") or menu:Button("Send bug report", function() end)
ui.send:SetCallback(function() send() end)
pcall(ui.send.ForceLocalization, ui.send, S.send)
pcall(ui.send.ToolTip, ui.send, S.send_tip)

local codec = __require("assets.JSON")
local dir = Engine.GetCheatDirectory():gsub("[\\/]$", "")
local logfile = dir .. "\\dc_autoreport.log"
local pending = dir .. "\\dc_autoreport.pending"
local queue = {}
local ru = S == TEXT.ru
local label = menu:Find("Auto report status") or menu:Label("Auto report status")
local function note(event, rep, detail, message)
	local text = string.format("%s v%s %s %s %s", os.date("%Y-%m-%d %H:%M:%S"), DC_VERSION, event, rep and rep.id or "", detail or "")
	if message then pcall(label.ForceLocalization, label, (ru and "Автоотчёт · " or "Auto report · ") .. message) end
	if Log and Log.Write then pcall(Log.Write, "[DC-AutoReport] " .. text) end
	pcall(function()
		local f = io.open(logfile, "ab")
		if not f then return end
		if (f:seek("end") or 0) > 65536 then f:close() f = io.open(logfile, "wb") end
		if f then f:write(text, "\n") f:close() end
	end)
end
shared.report_note = note

local function persist()
	local ok, saved = pcall(function()
		local rows = {}
		for _, r in ipairs(queue) do rows[#rows+1] = tostring(r.tries) .. "\t" .. r.line .. "\n" end
		local f = io.open(pending, "wb")
		if not f then return false end
		local wrote = f:write(table.concat(rows))
		return f:close() and wrote ~= nil
	end)
	if not ok or not saved then note("PENDING_WRITE_ERROR") end
end

local function add(record, line, tries)
	local hero = record.hero
	if type(hero) ~= "string" or not hero:match("^npc_dota_hero_[%w_]+$") or type(record.deaths) ~= "table" then
		note("SKIP_INVALID_RECORD")
		return
	end
	local id = tostring(tonumber(record.started) or 0) .. "/" .. hero:sub(15)
	local mid = record.match_id
	if type(mid) == "string" and #mid <= 40 and mid:match("^[%w_]+$") then id = id .. "/" .. mid end
	local rep = {id=id, hero=hero, line=line, restored=tries~=nil, crash=record.result=="crash", tries=tries or 0, ver=type(record.version)=="string" and record.version or nil}
	if not ui.auto:Get() then
		note("SKIP_AUTO_OFF", rep, nil, ru and "отключён" or "disabled")
		return
	end
	for _, r in ipairs(queue) do if r.id == id then return end end
	rep.summary = string.format("%s, round %s, deaths %d, %s", tostring(record.result), tostring(record.round or "?"), #record.deaths, hero)
	queue[#queue+1] = rep
	if #queue > 20 then note("DROPPED_OLD", table.remove(queue, 1)) end
	note(tries and "RESTORED" or "QUEUED", rep, rep.summary, ru and "в очереди" or "queued")
	return true
end
function shared.enqueue_report(record, line, tries)
	if add(record, line, tries) then persist() end
end

local function restore_pending()
	if not io or not io.open then return end
	local f = io.open(pending, "rb")
	if not f then return end
	local raw = f:read("a") or ""
	f:close()
	if raw == "" then return end
	for row in raw:gmatch("[^\r\n]+") do
		local tries, line = row:match("^(%d+)\t({.+})$")
		local ok, record = pcall(codec.decode, codec, line or "")
		if tries and ok and type(record)=="table" then
			add(record, line, math.min(tonumber(tries), 3))
		else note("PENDING_READ_ERROR") end
	end
	persist()
end

local function complete(token, code, error_tag, receipt)
	if st.active ~= token then return end
	local rep, at = token.rep, nil
	st.busy, st.active = false, nil
	for i, r in ipairs(queue) do if r == rep then at = i end end
	if not at then return end
	local ok = code == 200
	local reason = code and ("HTTP " .. tostring(code)) or error_tag or "NETWORK"
	if error_tag and code then reason = reason .. " " .. error_tag end
	local detail = reason .. " try=" .. rep.tries
	local lost = not code or code == 0
	rep.lost = lost
	if not lost then rep.refused = (rep.refused or 0) + 1 end
	if ok then
		table.remove(queue, at)
		note("SENT", rep, detail .. (receipt and (" id=" .. receipt) or ""), (ru and "отправлен" or "sent") .. " · HTTP 200")
	elseif (lost and rep.tries < 12 or not lost and rep.refused < 4) and code ~= 401 and code ~= 403 and not (code == 400 and rep.compact) then
		if code == 413 or code == 400 or (lost and rep.tries >= 2 and not rep.compact) then rep.body, rep.compact = nil, true detail = detail .. " compact" end
		local wait = lost and rep.tries >= 4 and math.min(600, 30 * 2 ^ (rep.tries - 3)) or 30
		rep.next_at = os.clock() + wait
		note("RETRY", rep, string.format("%s delay=%.0fs", detail, wait), reason .. string.format(ru and " · повтор через %.0f с" or " · retry in %.0fs", wait))
	else
		table.remove(queue, at)
		note("FAILED", rep, detail, (ru and "ошибка · " or "failed · ") .. reason)
	end
	persist()
end

local function send_auto(rep)
	local token = {rep=rep}
	st.busy, st.last, st.active = true, os.clock(), token
	rep.tries = rep.tries + 1
	persist()
	local ok, sent = pcall(function()
		if not rep.body then
			local runs, log_text = rep.line, ""
			if (rep.crash or not rep.restored) and not rep.compact then
				local ok_r, history = pcall(read_runs)
				if ok_r and history then
					local h = history:gsub("[\r\n]+$", "")
					if h == "" then runs = rep.line
					elseif (h:match(".*\n([^\r\n]+)") or h:match("^[^\r\n]+$")) == rep.line then runs = h
					else runs = h .. "\n" .. rep.line end
				else note("RUNS_READ_ERROR", rep) end
				local ok_l, trace = pcall(read_log)
				if ok_l then log_text = trace or "" else note("TRACE_READ_ERROR", rep) end
			end
			rep.body = "{" .. table.concat({
				'"comment":' .. jstr("[auto] " .. rep.summary),
				'"version":' .. jstr("pilot-" .. DC_VERSION),
				'"hero":' .. jstr(rep.hero),
				'"state":' .. jstr(rep.restored and "restored" or "run_end"),
				'"key":' .. jstr(rep.id),
				'"record_version":' .. jstr(rep.ver or "unknown"),
				'"log":' .. jstr("===== RUNS dc_pilot_runs.jsonl =====\n" .. runs .. "\n\n" .. log_text),
			}, ",") .. "}"
		end
		note("SENDING", rep, "try=" .. rep.tries .. " bytes=" .. #rep.body, (ru and "отправка " or "sending ") .. rep.tries)
		return HTTP.Request("POST", URL, {
			headers = {["Content-Type"]="application/json", ["User-Agent"]="dc-autoreport"},
			data = rep.body, timeout = 60,
		}, function(res)
			if st.active ~= token then return end
			local code = tonumber(res and res.code)
			local receipt, err
			pcall(function()
				if code == 200 then
					local data = res.response or res.data or res.body
					if type(data) == "string" then receipt = data:match('"id"%s*:%s*"(%d+T%d+%-%x+)"') end
				else
					local msg = tostring(res and (res.error_message or res.error) or ""):lower()
					err = msg:find("refused",1,true) and "REFUSED" or (msg:find("timeout") or msg:find("timed out")) and "TIMEOUT" or msg:find("resolve") and "DNS" or tonumber(res and res.error_code) and ("NET_" .. tostring(res.error_code)) or nil
				end
			end)
			complete(token, code, err, receipt)
		end, "dc_autoreport")
	end)
	if not ok or sent == false then complete(token, nil, ok and "REQUEST_FALSE" or "REQUEST_EXCEPTION") end
end

local function pump()
	local t = os.clock()
	if st.busy and t - st.last > 75 then
		if st.active then complete(st.active, nil, "CALLBACK_TIMEOUT")
		else st.manual = nil st.busy = false status(S.fail) end
	end
	if queue[1] and not ui.auto:Get() then
		note("CANCEL_AUTO_OFF", queue[1], "count=" .. #queue, ru and "отключён" or "disabled")
		queue = {}
		persist()
	end
	if not st.busy and t - st.last >= 22 then
		for _, rep in ipairs(queue) do
			if t >= (rep.next_at or 0) then send_auto(rep) break end
			if not rep.lost then break end
		end
	end
	if st.reset_at and t > st.reset_at then
		st.reset_at = nil
		pcall(ui.send.ForceLocalization, ui.send, S.send)
	end
end

function bugreport.OnPreReload()
	if queue[1] then note("RELOAD_PENDING", queue[1], "count=" .. #queue) end
end
bugreport.OnUpdate = pump
bugreport.OnFrame = pump
note("INIT", nil, ui.auto:Get() and "auto=on" or "auto=off", ui.auto:Get() and (ru and "ожидание" or "waiting") or (ru and "отключён" or "disabled"))
if not pcall(restore_pending) then note("RESTORE_ERROR") end

return bugreport
end)()}
