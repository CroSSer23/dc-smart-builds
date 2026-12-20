__modules[#__modules + 1] = {"run_history", (function()
local history = {}
local shared = __require("assets.dc_shared")
local stats = __require("assets.dc_stats")
local json = __require("assets.JSON")
local menu = __require("assets.dc_menu")
local ru = menu.main == "Главная"
local group = menu.group(menu.service, "Run History")
group:ForceLocalization(ru and "Забеги Self-Play" or "Self-Play runs")
local enabled = group:Find("Local Run History") or group:Switch("Local Run History", true)
enabled:ForceLocalization(ru and "Записывать забеги" or "Record runs")
enabled:ToolTip(ru and "Локальный журнал dc_pilot_runs.jsonl. Причина смерти оценивается по последним событиям."
	or "Local dc_pilot_runs.jsonl history. Death context is estimated from recent events.")
local journal = group:Find("Verbose Journal") or group:Switch("Verbose Journal", true)
journal:ForceLocalization(ru and "Подробный журнал решений" or "Verbose decision journal")
journal:ToolTip(ru and "Пишет в dc_selfplay_trace.log цели, решения у выхода, итоги комнат и лавок."
	or "Writes targets, exit decisions, room and shop summaries to dc_selfplay_trace.log.")
local status = group:Find("Run summary") or group:Label("Run summary")
local detail = group:Find("Last death") or group:Label("Last death")
local current, was_alive, last_hit, sample, next_read, next_result, my_hero, resume, gr_proxy, post_seen
local deadline, accept_at, loss_source
local file = Engine.GetCheatDirectory():gsub("[\\/]$", "") .. "\\dc_pilot_runs.jsonl"
local ckpt = file:gsub("%.jsonl$", "_current.json")
local write_err = nil
local outcomes = ru and {win="Победа", loss="Поражение", unknown="Итог неизвестен", active="В игре", reload="Перезагрузка", crash="Прервано"}
	or {win="Won", loss="Lost", unknown="Unconfirmed", active="Playing", reload="Reloaded", crash="Interrupted"}
local reasons = ru and {blocked="Застревание", crowd="В окружении", boss="Босс", exit="У выхода", combat="Бой", unknown="Мало данных"}
	or {blocked="Stalled", crowd="Surrounded", boss="Boss", exit="At exit", combat="Combat", unknown="Unknown"}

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
	status:ForceLocalization(string.format(ru and "%s · раунд %s · смертей %d" or "%s · round %s · %d deaths",
		outcomes[record.result] or outcomes.unknown, record.round or "?", #record.deaths))
	local last = record.deaths[#record.deaths]
	if last then
		detail:ForceLocalization((reasons[last.context] or reasons.unknown) .. " · " .. (last.source or last.task or "?"))
	else
		detail:ForceLocalization(ru and "Без смертей" or "No deaths")
	end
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
	local w = io.open(file, "wb")
	if w then
		w:write(keep)
		w:close()
	end
end

local function probe()
	if not (io and io.open) then write_err = "io disabled" return end
	local f, e = io.open(file, "ab")
	if not f then write_err = tostring(e) return end
	f:close()
	Log.Write("[CarnivalPilot] Self-play history: " .. file)
	pcall(rotate)
end

local function checkpoint()
	if not current or write_err then return end
	local ok_e, line = pcall(json.encode, json, current)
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
		if saved.result == "active" then saved.result = "crash" end
		local ok_e, line = pcall(json.encode, json, saved)
		local out = ok_e and line and io.open(file, "ab")
		if out then
			out:write(line, "\n")
			out:close()
			pcall(rotate)
			if not pcall(shared.enqueue_report, saved, line, 0) then shared.report_note("QUEUE_ERROR") end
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
	current, was_alive, last_hit, sample, next_read, next_result, post_seen = nil, nil, nil, nil, nil, nil, nil
	my_hero, gr_proxy, deadline, accept_at, loss_source = nil, nil, nil, nil, nil
	if not record then return end
	if not enabled:Get() then clear_checkpoint() shared.report_note("SKIP_HISTORY_OFF") return end
	if record.result == "active" then record.result = reason end
	shared.wr_life_at, shared.wr_life = nil, nil
	record.team = nil
	local line = json:encode(record)
	local f = io and io.open and io.open(file, "ab")
	if f then
		local ok = f:write(line, "\n")
		local closed = f:close()
		if ok and closed then
			clear_checkpoint()
			pcall(rotate)
			pcall(refresh, record)
			if reason ~= "reload" or record.result == "win" or record.result == "loss" then
				if not pcall(shared.enqueue_report, record, line) then shared.report_note("QUEUE_ERROR") end
			else shared.report_note("SKIP_RELOAD") end
			return
		end
	end
	shared.report_note("HISTORY_WRITE_ERROR")
	Log.Write("[CarnivalPilot] Cannot save dc_pilot_runs.jsonl")
end

local function post_result(late)
	local win, loss, dc, exact, mismatch = false, false, false, false, false
	local visited = 0
	local function visible_area(panel)
		if not panel.GetBounds then return true end
		local ok, b = pcall(panel.GetBounds, panel)
		return not ok or not b or ((b.w or 0) >= 8 and (b.h or 0) >= 8)
	end
	local function visit(panel, depth, post)
		visited = visited + 1
		if not panel or depth > 13 or not panel:IsValid() or not panel:IsVisible() then return end
		local id = (panel:GetID() or ""):lower()
		local cls = panel:GetClassList() or {}
		local keys = id .. " " .. table.concat(cls, " "):lower()
		local carnival = keys:find("carnivalpost", 1, true) or keys:find("customgamepost", 1, true)
		local entered = not post and (carnival or keys:find("postgame", 1, true) or keys:find("post_game", 1, true)
			or keys:find("endscreen", 1, true) or keys:find("gameend", 1, true) or keys:find("end_game", 1, true)
			or keys:find("matchdetails", 1, true))
		if entered and not visible_area(panel) then return end
		post = post or entered
		if post and visible_area(panel) then
			if carnival or keys:find("darkcarnival", 1, true) then dc = true end
			for _, class in ipairs(cls) do
				local tag = class:lower()
				if tag == "darkcarnivalvictory" or tag == "gamewon" or tag == "victory" then win = true end
				if tag == "darkcarnivaldefeat" or tag == "gamelost" or tag == "defeat" then loss = true end
				if tag == "radiantvictory" or tag == "direvictory" then
					local side = tag == "radiantvictory" and 2 or 3
					if current.team == side then win = true elseif current.team then loss = true end
				end
			end
			if panel:GetPanelType() == "Label" then
				local text = (panel:GetText() or ""):lower():match("^%s*(.-)[?!%.%s]*$")
				if text:find("room summary", 1, true) or text:find("boss damage", 1, true) or text:find("боссам", 1, true) then dc = true end
				local mid = text:match("(%d%d%d%d%d%d%d%d%d+)")
				if mid and current.match_id and (id:find("match", 1, true) or text:find("match", 1, true) or text:find("атч", 1, true)) then
					if mid == current.match_id then exact = true else mismatch = true end
				end
				if text == "victory" or text == "Победа" or text == "ПОБЕДА" or text == "победа" then win = true end
				if text == "defeat" or text == "Поражение" or text == "ПОРАЖЕНИЕ" or text == "поражение" then loss = true end
			end
		end
		for i = 0, panel:GetChildCount() - 1 do
			if visited >= 1500 then break end
			visit(panel:GetChild(i), depth + 1, post)
		end
	end
	for _, root in ipairs({"CustomUIRoot", "DotaHud", "DotaDashboard"}) do
		visited = 0
		local ok, panel = pcall(Panorama.GetPanelByName, root, false)
		if ok then pcall(visit, panel, 0, false) end
	end
	if mismatch or win == loss then return end
	if late and not exact and (os.clock() < accept_at or not dc or not post_seen) then return end
	if win then return "win" end
	if exact or (dc and post_seen) then return "loss" end
end

local function engine_outcome()
	local winner
	local ok_l, raw = pcall(GameRules.GetLobbyObjectJson)
	local mo = ok_l and type(raw) == "string" and raw:match('"match_outcome"%s*:%s*"?([%w_]+)')
	if mo == "2" or mo and mo:find("RadVictory", 1, true) then winner = 2 end
	if mo == "3" or mo and mo:find("DireVictory", 1, true) then winner = 3 end
	local src = winner and "lobby" or "winner"
	if not winner then
		if not (gr_proxy and Entities.Contains(gr_proxy)) then
			gr_proxy = nil
			for _, e in ipairs(Entities.GetAll() or {}) do
				if e and Entities.Contains(e) and Entity.GetClassName(e) == "CDOTAGamerulesProxy" then gr_proxy = e break end
			end
		end
		if gr_proxy and Entities.Contains(gr_proxy) then
			for _, fld in ipairs({"m_pGameRules.m_nGameWinner", "m_nGameWinner"}) do
				local ok_w, w = pcall(Entity.GetField, gr_proxy, fld, false)
				if ok_w and (w == 2 or w == 3) then winner = w break end
			end
		end
	end
	if not winner or not current.team then return end
	return winner == current.team and "win" or "loss", src
end

function history.OnEntityHurt(data)
	if not current or not data or not data.target or data.target ~= my_hero or not data.damage or data.damage <= 0 then return end
	if not shared.run.on or not Engine.IsInGame() or Engine.GetLevelNameShort() ~= "camp" then return end
	if data.target ~= Heroes.GetLocal() then return end
	local source, spell = data.source, data.ability
	local hit = {at = GameRules.GetGameTime(), damage = data.damage}
	if source and Entities.Contains(source) and Entity.IsNPC(source) then
		hit.source = (NPC.GetUnitName(source) or ""):gsub("^npc_dota_", ""):gsub("^dark_carnival_", "")
	end
	if spell and Entities.Contains(spell) and Entity.IsAbility(spell) then hit.ability = Ability.GetName(spell) end
	last_hit = hit
end

local function snapshot(run, hero, t)
	local nearby
	local ok_n, near = pcall(NPCs.InRadius, Entity.GetAbsOrigin(hero), 900, Entity.GetTeamNum(hero), Enum.TeamType.TEAM_ENEMY)
	if ok_n and type(near) == "table" then
		nearby = 0
		for _, u in ipairs(near) do
			if Entity.IsAlive(u) then nearby = nearby + 1 end
		end
	end
	return {
		t = t, round = shared.round_num, room = run.encounter, task = run.task, hp = Entity.GetHealth(hero),
		nearby = nearby,
		boss = run.objectives and run.objectives.DefeatBoss == false, exit = run.backstage_since ~= nil,
		blocked = run.stuck_dirs and run.stuck_dirs[#run.stuck_dirs] and run.stuck_dirs[#run.stuck_dirs].until_t > t or false,
	}
end

local function record_death(t)
	local death = {}
	if sample and t >= sample.t and t - sample.t <= 1 then
		for key, value in pairs(sample) do death[key] = value end
	end
	death.time, death.items, death.revived = t, current.items, false
	if last_hit and t >= last_hit.at and t - last_hit.at <= 2 then
		death.source, death.ability, death.damage = last_hit.source, last_hit.ability, last_hit.damage
	end
	death.context = death.blocked and "blocked" or death.exit and "exit" or death.boss and "boss"
		or (death.nearby or 0) >= 6 and "crowd" or (death.nearby or 0) > 0 and "combat" or "unknown"
	local ring = shared.dbg_ring
	if ring and ring.n > 0 then
		local recent = {}
		for i = ring.n, math.max(1, ring.n - 300), -1 do
			local ln = ring[(i - 1) % 2000 + 1]
			if ln and not ln:find("^%[SelfPlay%] [%d%.]+ order ") and not ln:find(" ext_yield ", 1, true) then
				table.insert(recent, 1, ln)
				if #recent >= 15 then break end
			end
		end
		death.recent = recent
	end
	current.deaths[#current.deaths + 1] = death
	refresh(current)
end

local function resolve(result, src)
	current.result = result
	if shared and shared.finish_build then pcall(shared.finish_build, result) end
	Log.Write("[CarnivalPilot] run result " .. result .. " (" .. src .. ")")
	if deadline then
		finish("unknown")
	else
		checkpoint()
		refresh(current)
	end
end

local function conclude()
	if current.final_boss then resolve("win", "final boss")
	elseif loss_source then resolve("loss", loss_source)
	elseif post_seen and current.post_dead then resolve("loss", "post_game dead")
	else finish("unknown") end
end

function history.OnFrame()
	if not current or current.result ~= "active" then return end
	local now = os.clock()
	if deadline then
		if now >= deadline then conclude() return end
		if now < next_result then return end
		next_result = now + 0.85
		local ok, result = pcall(post_result, true)
		if ok and result == "win" then resolve(result, "late panel")
		elseif ok and result == "loss" then loss_source = "late panel" end
		return
	end
	if now < (next_result or 0) then return end
	next_result = now + 0.1
	if not Engine.IsInGame() or Engine.GetLevelNameShort() ~= "camp" then return end
	if shared.final_boss_killed then current.final_boss = true end
	local state = GameRules.GetGameState()
	if state == Enum.GameState.DOTA_GAMERULES_STATE_GAME_IN_PROGRESS then return end
	if state ~= Enum.GameState.DOTA_GAMERULES_STATE_POST_GAME then
		local ok, ended = pcall(GameRules.GetGameEndTime)
		if not ok or type(ended) ~= "number" or ended <= 1 then return end
	end
	if current.post_dead == nil and state == Enum.GameState.DOTA_GAMERULES_STATE_POST_GAME then
		local hp = Heroes.GetLocal()
		current.post_dead = not (hp and Entities.Contains(hp) and Entity.IsAlive(hp))
	end
	post_seen, next_result = true, now + 0.6
	local ok, result, src = pcall(engine_outcome)
	if ok and result == "win" then resolve(result, src) return end
	if ok and result == "loss" then loss_source = src end
	ok, result = pcall(post_result, false)
	if ok and result == "win" and not loss_source then resolve(result, "panel")
	elseif ok and result == "loss" then loss_source = "panel" end
end

local function loadout(hero)
	local items = {}
	for slot = 0, 5 do
		local item = NPC.GetItemByIndex(hero, slot)
		if item and Entities.Contains(item) then items[#items + 1] = Ability.GetName(item) end
	end
	return items
end

local function wr_ready()
	return current and current.result == "active" and not deadline and enabled:Get() and journal:Get()
		and shared.run.on and Engine.IsInGame() and Engine.GetLevelNameShort() == "camp"
		and GameRules.GetGameState() == Enum.GameState.DOTA_GAMERULES_STATE_GAME_IN_PROGRESS
end

shared.wr_ready = wr_ready

local function wr_append(kind, ids, chosen, reason)
	if not wr_ready() then return end
	local hero = Heroes.GetLocal()
	if not hero or hero ~= my_hero or not Entities.Contains(hero) then return end
	local t = GameRules.GetGameTime()
	if not current.last or math.abs(t-current.last) > 1 then return end
	current.choices = current.choices or {}
	if #current.choices >= 192 then current.choices_truncated = true return end
	local offered = {}
	for _, id in ipairs(ids or {}) do
		if type(id) == "string" and id ~= "" then offered[#offered+1] = id end
	end
	local run = shared.run
	local inventory = loadout(hero)
	for slot = 6, 8 do
		local it = NPC.GetItemByIndex(hero, slot)
		if it and Entities.Contains(it) then inventory[#inventory+1] = Ability.GetName(it) end
	end
	local e = {game_time=math.floor(t*100)/100, round=shared.round_num, room=run.encounter,
		decision_kind=kind, offered_ids=offered, selected_id=chosen, reason=reason,
		current_inventory=inventory, gold=run.jr_gold(), status="unverified", script_version=DC_VERSION,
		trial=shared.wr_trial == true, acquisition_confirmed=false}
	if shared.wr_life_at and t >= shared.wr_life_at and t-shared.wr_life_at < 1 then e.lives_remaining=shared.wr_life end
	current.choices[#current.choices+1] = e
	return {started=current.started, entry=e}
end

function shared.wr_choice(...)
	local ok, token = pcall(wr_append, ...)
	if ok then return token end
	if not shared.wr_err then shared.wr_err = true Log.Write("[CarnivalPilot] choice recording failed") end
end

function shared.wr_confirm(token, id, status)
	if not token or not current or current.started ~= token.started or not token.entry then return end
	local e = token.entry
	if e.acquisition_confirmed then return end
	e.status = status or "unverified"
	if status == "confirmed" and type(id) == "string" and id ~= "" then
		e.acquisition_confirmed, e.confirmed_id = true, id
		e.confirmed_round = shared.round_num
	end
end

function shared.wr_acquired(kind, id, reason)
	local tok = shared.wr_choice(kind, {}, nil, reason)
	shared.wr_confirm(tok, id, "confirmed")
	return tok
end

function history.OnUpdate()
	local run = shared.run
	shared.journal = journal:Get()
	if not current and not run.on then return end
	if not Engine.IsInGame() or Engine.GetLevelNameShort() ~= "camp" then return end
	local state = GameRules.GetGameState()
	if deadline then
		if not run.on or state ~= Enum.GameState.DOTA_GAMERULES_STATE_GAME_IN_PROGRESS then return end
		local ok, mid = pcall(GameRules.GetMatchID)
		if ok and current.match_id and tostring(mid) == current.match_id then return end
		conclude()
	end
	if state == Enum.GameState.DOTA_GAMERULES_STATE_POST_GAME then return end
	local t = GameRules.GetGameTime()
	if current and t < current.last - 1 then finish("unknown") end
	if next_read and t < next_read and next_read - t <= 0.11 then return end
	next_read = t + 0.1
	if not enabled:Get() then
		if current then clear_checkpoint() end
		if not shared.history_off then shared.history_off = true shared.report_note("SKIP_HISTORY_OFF") end
		current, sample, was_alive, last_hit = nil, nil, nil, nil
		my_hero, gr_proxy, post_seen, loss_source = nil, nil, nil, nil
		return
	end
	shared.history_off = nil
	if not run.on or state ~= Enum.GameState.DOTA_GAMERULES_STATE_GAME_IN_PROGRESS then
		sample, was_alive, last_hit = nil, nil, nil
		return
	end
	local hero = Heroes.GetLocal()
	if not hero or not Entities.Contains(hero) then return end
	local alive = Entity.IsAlive(hero)
	if not current and resume then
		local r = resume
		resume, current = nil, r
		if r.hero == NPC.GetUnitName(hero) and type(r.last) == "number" and os.time() - (tonumber(r.reloaded) or 0) <= 600 and t >= r.last - 1 and t - r.last <= 90 then
			r.reloaded = nil
			next_result = 0
			checkpoint()
			Log.Write(string.format("[CarnivalPilot] run resumed after reload, deaths %d", #r.deaths))
		else
			finish("reload")
		end
	end
	if not current then
		if not alive then return end
		current = {hero = NPC.GetUnitName(hero), started = os.time(), first = t, deaths = {}, result = "active", version = DC_VERSION}
		next_result = 0
	end
	my_hero = hero
	if not current.team then
		local team = Entity.GetTeamNum(hero)
		if team == 2 or team == 3 then current.team = team end
	end
	if not current.match_id and (not current.items_at or t - current.items_at >= 2) then
		local ok, mid = pcall(GameRules.GetMatchID)
		if ok and mid and mid ~= 0 then current.match_id = tostring(mid) end
	end
	if shared.final_boss_killed then current.final_boss = true end
	if alive and (not current.items_at or t - current.items_at >= 2) then
		current.items, current.items_at = loadout(hero), t
	end
	current.last = t
	if type(shared.round_num) == "number" and shared.round_num > 0 then
		current.max_round = math.max(current.max_round or 0, shared.round_num)
	end
	if alive and was_alive == false and #current.deaths > 0 then current.deaths[#current.deaths].revived = true end
	current.difficulty = stats.difficulty or current.difficulty
	if current.round ~= shared.round_num then
		current.round = shared.round_num
		refresh(current)
		checkpoint()
	elseif was_alive == nil then
		refresh(current)
	end
	if alive then
		sample = snapshot(run, hero, t)
		current.last_alive = sample
	elseif was_alive then
		record_death(t)
		sample, last_hit = nil, nil
		checkpoint()
	end
	was_alive = alive
end

function history.OnGameEnd()
	if deadline then return end
	if not current and not resume then shared.report_note("SKIP_NO_RUN") end
	shared.round_num = nil
	local pending = resume ~= nil and not current
	if pending then
		current, resume = resume, nil
		if os.time() - (tonumber(current.reloaded) or 0) > 600 then finish("reload") end
	end
	if not current then return end
	if current.result ~= "active" then finish("unknown") return end
	if current.final_boss or shared.final_boss_killed then
		current.result = "win"
		finish("unknown")
		return
	end
	my_hero, gr_proxy, current.reloaded = nil, nil, nil
	local now = os.clock()
	deadline, accept_at, next_result = now + 12, now + 2.2, now + 0.65
	current.result = "unknown"
	checkpoint()
	current.result = "active"
end

function history.OnPreReload()
	if deadline then conclude() return end
	if current then
		current.reloaded = os.time()
		checkpoint()
		current = nil
	end
end

pcall(probe)
shared.report_note("HISTORY", nil, enabled:Get() and "record=on" or "record=off")
if write_err then shared.report_note("HISTORY_IO_ERROR") end
if not pcall(recover) then shared.report_note("RECOVERY_ERROR") end
refresh(nil)
pcall(restore)
return history
end)()}
