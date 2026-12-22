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
		my_hero, gr_proxy, memory_set = nil, nil, nil
		if memory then memory.end_run() end
		return
	end
	shared.history_off = nil
	if not run.on or state ~= Enum.GameState.DOTA_GAMERULES_STATE_GAME_IN_PROGRESS then
		if current and not run.on and state == Enum.GameState.DOTA_GAMERULES_STATE_GAME_IN_PROGRESS then current.off_ticks = (current.off_ticks or 0) + 1 end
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
			if not r.memory then memory_set = true end
			next_result = 0
			checkpoint()
			Log.Write(string.format("[CarnivalPilot] run resumed after reload, deaths %d", #r.deaths))
		else
			finish("reload")
		end
	end
	if not current then
		if not alive then return end
		current = {hero = NPC.GetUnitName(hero), started = os.time(), first = t, deaths = {}, result = "active", version = DC_VERSION, boss_met = false}
		local ok_c, cfg = pcall(cfg_print)
		if ok_c then current.cfg = cfg end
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
	if run.task == "dodge_manual" or run.task == "paused" then current.off_ticks = (current.off_ticks or 0) + 1 end
	if type(shared.round_num) == "number" and shared.round_num > 0 then
		current.max_round = math.max(current.max_round or 0, shared.round_num)
	end
	if alive and was_alive == false and #current.deaths > 0 then
		local d = current.deaths[#current.deaths]
		local ok_l, lives = pcall(hud_lives)
		d.revived, d.lives_after = true, ok_l and lives or nil
	end
	current.difficulty = stats.difficulty or current.difficulty
	if memory and not memory_set and current.difficulty and (current.memory or (not current.match_id or stats._diff_mid == current.match_id)
		and (stats._diff_from_hud or (stats._diff_hud_tries or 0) >= 6)) then
		memory_set = true
		current.memory = memory.start_run(current.hero, current.difficulty, current.memory)
	end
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
		if sample.boss then current.boss_met = true end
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
		current.result, current.reason = "win", "final boss"
		finish("unknown")
		return
	end
	my_hero, gr_proxy, current.reloaded = nil, nil, nil
	local now = os.clock()
	deadline, accept_at, next_result = now + 30, now + 2.2, now + 0.65
	checkpoint()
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
