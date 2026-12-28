__modules[#__modules + 1] = {"run_history", (function()
local history = {}
local shared = __require("assets.dc_shared")
local stats = __require("assets.dc_stats")
local json = __require("assets.JSON")
local menu = __require("assets.dc_menu")
local memory = shared.run_memory
local ru = menu.is_ru
local group = menu.group(menu.service, "Run History")
group:ForceLocalization(ru and "Забеги Self-Play" or "Self-Play runs")
local enabled = group:Find("Local Run History") or group:Switch("Local Run History", true)
enabled:ForceLocalization(ru and "Записывать забеги" or "Record runs")
enabled:ToolTip(__tipwrap(ru and "Локальный журнал dc_pilot_runs.jsonl. Причина смерти оценивается по последним событиям."
	or "Local dc_pilot_runs.jsonl history. Death context is estimated from recent events."))
if memory then memory.recording = function() return enabled:Get() == true end end
local journal = group:Find("Verbose Journal") or group:Switch("Verbose Journal", true)
journal:ForceLocalization(ru and "Подробный журнал решений" or "Verbose decision journal")
journal:ToolTip(__tipwrap(ru and "Пишет в dc_selfplay_trace.log цели, решения у выхода, итоги комнат и лавок."
	or "Writes targets, exit decisions, room and shop summaries to dc_selfplay_trace.log."))
local cfg_label = group:Find("Config Name") or group:Input("Config Name", "")
cfg_label:ForceLocalization(ru and "Название конфига" or "Config name")
cfg_label:ToolTip(__tipwrap(ru and "Необязательно. Сохраняется вместе с конфигом Umbrella и попадает в отчёты, чтобы было видно, с каким конфигом играли."
	or "Optional. Saved with the Umbrella config and sent with reports, so results can be compared by config."))
local cfg_lines, cfg_text, cfg_parts = {}, nil, {}
local CFG_PRIVATE = {"Telegram", "Party", "Bug Report", "TG Key", "Server URL", "Config Name", "Token", "Note"}
local function cfg_private(key, val)
	if type(val) == "string" then return true end
	for _, w in ipairs(CFG_PRIVATE) do
		if key:find(w, 1, true) then return true end
	end
	return false
end
local function cfg_value(key, val)
	if type(val) ~= "table" then return json:encode(val) end
	local on, off = {}, {}
	for name, state in pairs(val) do
		if type(name) ~= "string" or type(state) ~= "boolean" then return nil end
		local list = state and on or off
		list[#list + 1] = name
	end
	if #on == 0 and key:find("/Build %l+ ") then return nil end
	local list, sign = on, "+"
	if #off < #on then list, sign = off, "-" end
	table.sort(list)
	for i, name in ipairs(list) do list[i] = json:encode(name) end
	return sign .. "[" .. table.concat(list, ",") .. "]"
end
local function cfg_pack(shown)
	local keys, lines, size = {}, {}, 5001
	for key in pairs(shown) do keys[#keys + 1] = key end
	table.sort(keys)
	for _, key in ipairs(keys) do
		local item = key .. "=" .. shown[key]
		if size + #item > 5000 then lines[#lines + 1], size = {}, 0 end
		local line = lines[#lines]
		line[#line + 1], size = item, size + #item + 2
	end
	for i, line in ipairs(lines) do lines[i] = table.concat(line, "; ") end
	return lines
end
local function cfg_slice(text)
	local out = {}
	for _, head in ipairs({'\n    "Miscellaneous/Other/Dark Carnival/', '\n    "General/Main/Dodger/Main/General/Enable"'}) do
		local at = text:find(head, 1, true)
		while at do
			local stop = text:find('\n    "', at + 1, true) or text:find("\n}", at + 1, true)
			if not stop then return text end
			out[#out + 1] = text:sub(at, stop - 1):gsub(",%s*$", "")
			at = text:find(head, stop, true)
		end
	end
	return #out > 0 and "{" .. table.concat(out, ",") .. "}" or text
end
local function cfg_print()
	local v = {id = "none", n = 0}
	local ok_l, label = pcall(cfg_label.Get, cfg_label)
	if ok_l and type(label) == "string" and label:match("%S") then
		label = label:gsub("^%s+", ""):gsub("%s+$", "")
		label = shared.utf8(label)
		v.name = label:sub(1, (utf8.offset(label, 41) or #label + 1) - 1)
	end
	local ok_f, f = pcall(io.open, Engine.GetCheatDirectory():gsub("[\\/]$", "") .. "\\gui.json", "rb")
	if not ok_f or not f then return v end
	local text = f:read("a") or ""
	f:close()
	if text ~= cfg_text then
		local parts, shown, ok_d, all = {}, {}, pcall(json.decode, json, cfg_slice(text))
		local live = {}
		for _, k in ipairs({"main", "fight", "shop", "pick", "service", "goals"}) do
			if menu[k] then live[menu[k]] = true end
		end
		if ok_d and type(all) == "table" then
			for key, val in pairs(all) do
				local page, tail
				if type(key) == "string" then
					page, tail = key:match("^Miscellaneous/Other/Dark Carnival/([^/]+)/(.+)$")
					if key == "General/Main/Dodger/Main/General/Enable" then page, tail = true, key end
				end
				if tail and (page == true or live[page]) and not tail:find("^Shop Debug/") and not tail:find(" Key$")
					and not cfg_private(key, val) then
					parts[#parts + 1] = tail .. "=" .. json:encode(val)
					if not shown[tail] or page == menu.goals then shown[tail] = cfg_value(tail, val) end
				end
			end
			table.sort(parts)
		end
		cfg_text, cfg_parts, cfg_lines = text, parts, cfg_pack(shown)
	end
	v.n = #cfg_parts
	if v.n > 0 then v.id = string.format("%08x", shared.hash32(table.concat(cfg_parts, "\n"))) end
	for _, line in ipairs(v.n > 0 and cfg_lines or {}) do
		Log.Write(string.format("[CarnivalPilot] config %s %s (%d settings): %s", v.id, v.name or "-", v.n, line))
	end
	return v
end
local status = group:Find("Run summary") or group:Label("Run summary")
local detail = group:Find("Last death") or group:Label("Last death")
local current, was_alive, last_hit, sample, next_read, next_result, my_hero, resume, gr_proxy
local deadline, accept_at, memory_set
local file = Engine.GetCheatDirectory():gsub("[\\/]$", "") .. "\\dc_pilot_runs.jsonl"
local ckpt = file:gsub("%.jsonl$", "_current.json")
local write_err = nil
local function failing() return write_err ~= nil end
menu.brief({{enabled, true}, {journal, true}, {cfg_label, ""}, {status, on = failing}, {detail, on = failing}}, group)
local outcomes = ru and {win="Победа", loss="Поражение", unknown="Итог неизвестен", active="В игре", reload="Перезагрузка", crash="Прервано"}
	or {win="Won", loss="Lost", unknown="Unconfirmed", active="Playing", reload="Reloaded", crash="Interrupted"}
local reasons = ru and {blocked="Застревание", crowd="В окружении", boss="Босс", exit="У выхода", combat="Бой", minigame="Мини-игра", unknown="Мало данных"}
	or {blocked="Stalled", crowd="Surrounded", boss="Boss", exit="At exit", combat="Combat", minigame="Minigame", unknown="Unknown"}

local function refresh(record)
	if not record and write_err then
		status:ForceLocalization((ru and "Запись файлов недоступна: " or "Cannot write files: ") .. write_err)
		detail:ForceLocalization(file)
		return
	end
	if not record then
		status:ForceLocalization(ru and "Забегов пока нет" or "No runs yet")
		detail:ForceLocalization(ru and "Смертей пока нет" or "No deaths yet")
		return
	end
	local n = 0
	for _, d in ipairs(record.deaths) do
		if not d.minigame then n = n + 1 end
	end
	status:ForceLocalization(string.format(ru and "%s · раунд %s · смертей %d" or "%s · round %s · %d deaths",
		outcomes[record.result] or outcomes.unknown, record.round or "?", n))
	local last = record.deaths[#record.deaths]
	if last then
		detail:ForceLocalization((reasons[last.context] or reasons.unknown) .. " · " .. (last.source or last.task or "?"))
	else
		detail:ForceLocalization(ru and "Без смертей" or "No deaths")
	end
end

local function put(path, text)
	local f = io.open(path, "wb")
	if not f then return false end
	local wrote = f:write(text)
	return f:close() and wrote and true or false
end

local function rotate()
	local f = io.open(file, "rb")
	if not f then return end
	local size = f:seek("end") or 0
	if size <= 2097152 then f:close() return end
	f:seek("set", size - 1048576)
	local keep = f:read("a") or ""
	f:close()
	local nl = keep:find("\n", 1, true)
	keep = nl and keep:sub(nl + 1) or ""
	if not (os.rename and os.remove) then put(file, keep) return end
	local temp = file .. ".tmp"
	if put(temp, keep) and os.remove(file) and not os.rename(temp, file) and not put(file, keep) then return end
	os.remove(temp)
end

local function probe()
	if not (io and io.open) then write_err = "io disabled" return end
	local old = io.open(file, "rb")
	if old then old:close() elseif os.rename then os.rename(file .. ".tmp", file) end
	local f, e = io.open(file, "ab")
	if not f then write_err = tostring(e) return end
	f:close()
	Log.Write("[CarnivalPilot] Self-play history: " .. file)
	pcall(rotate)
end

local function checkpoint()
	if not current or write_err then return end
	local was = current.result
	if deadline and was == "active" then current.result = "unknown" end
	local ok_e, line = pcall(json.encode, json, current)
	current.result = was
	if not ok_e or not line then return end
	local f = io.open(ckpt, "wb")
	if f then
		f:write(line)
		f:close()
	end
end

local function clear_checkpoint()
	if write_err then return end
	local f = io.open(ckpt, "wb")
	if f then f:close() end
end

local function recover()
	if write_err then return end
	if not enabled:Get() then clear_checkpoint() return end
	local f = io.open(ckpt, "rb")
	if not f then return end
	local raw = f:read("a") or ""
	f:close()
	if raw == "" then return end
	local ok_d, saved = pcall(json.decode, json, raw)
	if ok_d and type(saved) == "table" and type(saved.deaths) == "table" then
		if saved.result == "active" and saved.reloaded then
			resume = saved
			return
		end
		if saved.result == "active" then saved.result = saved.post_seen and "unknown" or "crash" end
		if saved.result == "unknown" then
			local result, why = history.outcome(saved)
			if result then saved.result, saved.reason = result, why end
		end
		local reported = saved.reported
		saved.reported = nil
		local ok_e, line = pcall(json.encode, json, saved)
		local out = ok_e and line and io.open(file, "ab")
		if ok_e and not out then return end
		if out then
			local wrote = out:write(line, "\n")
			if not (out:close() and wrote) then return end
			if memory then pcall(memory.note_run, saved) end
			pcall(rotate)
			if not reported and not pcall(shared.enqueue_report, saved, line, 0) then shared.report_note("QUEUE_ERROR") end
		end
	end
	clear_checkpoint()
end

local function restore()
	local f = io.open(file, "rb")
	if not f then return end
	local size = f:seek("end") or 0
	f:seek("set", math.max(0, size - 1048576))
	local tail = f:read("a") or ""
	f:close()
	local body = tail:gsub("[\r\n]+$", "")
	local row = body:match(".*\n([^\r\n]+)") or body:match("^[^\r\n]+$")
	if row then
		local saved = json:decode(row)
		if type(saved) == "table" and type(saved.deaths) == "table" then refresh(saved) end
	end
end

local function finish(reason)
	local record = current
	current, was_alive, last_hit, sample, next_read, next_result = nil, nil, nil, nil, nil, nil
	my_hero, gr_proxy, deadline, accept_at, memory_set = nil, nil, nil, nil, nil
	if memory then memory.end_run() end
	if not record then return end
	if not enabled:Get() then clear_checkpoint() shared.report_note("SKIP_HISTORY_OFF") return end
	if record.result == "active" then record.result = reason end
	shared.wr_life_at, shared.wr_life = nil, nil
	record.team = nil
	local line = json:encode(record)
	local f = io and io.open and io.open(file, "ab")
	local saved = false
	if f then
		local ok = f:write(line, "\n")
		saved = f:close() and ok
	end
	local send = reason ~= "reload" or record.result == "win" or record.result == "loss"
	if saved then
		clear_checkpoint()
	else
		record.reported = send or nil
		current = record
		checkpoint()
		current, record.reported = nil, nil
		shared.report_note("HISTORY_WRITE_ERROR")
		Log.Write("[CarnivalPilot] Cannot save dc_pilot_runs.jsonl")
	end
	if memory then pcall(memory.note_run, record) end
	if saved then
		pcall(rotate)
		pcall(refresh, record)
	end
	if send then
		if not pcall(shared.enqueue_report, record, line) then shared.report_note("QUEUE_ERROR") end
	else shared.report_note("SKIP_RELOAD") end
end

