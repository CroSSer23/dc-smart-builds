local function post_result(late)
	local win, loss, dc, exact, mismatch = false, false, false, false, false
	local visited, from = 0, nil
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
		if win and not from then from = root end
	end
	if mismatch or win == loss then return end
	if win and current.post_dead and current.post_allies == 0 and not current.final_kill then
		if not current.panel_veto then
			current.panel_veto = tostring(from)
			Log.Write("[CarnivalPilot] panel victory ignored, whole team dead (" .. current.panel_veto .. ", match id " .. tostring(exact) .. ")")
		end
		return
	end
	if late and not exact and (os.clock() < accept_at or not dc or not current.post_seen) then return end
	if win then return "win" end
	if exact or (dc and current.post_seen) then return "loss" end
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

function history.OnEntityKilled(data)
	if not current or not data or not data.target or not Entities.Contains(data.target) or not Entity.IsNPC(data.target) then return end
	if NPC.GetUnitName(data.target) == "npc_dota_boss_cogliacci" and (shared.run.encounter or ""):find("cogliacci_transformed", 1, true) then
		current.final_kill = true
	end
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

local function hud_lives()
	local hud = Panorama.GetPanelByName("DotaHud", false)
	local root = hud and hud:FindChildTraverse("PlayerPortraits")
	if not root then return end
	for i = 0, root:GetChildCount() - 1 do
		local p = root:GetChild(i)
		if p and p:IsValid() and p:HasClass("LocalPlayer") then
			local filled, total = 0, 0
			local function walk(q, depth)
				for j = 0, q:GetChildCount() - 1 do
					local c = q:GetChild(j)
					if c and c:IsValid() then
						if c:HasClass("LifeHeart") then
							total = total + 1
							if not (c:HasClass("Missing") or c:HasClass("Empty") or c:HasClass("Lost") or c:HasClass("Broken")) then filled = filled + 1 end
						elseif depth < 14 then
							walk(c, depth + 1)
						end
					end
				end
			end
			walk(p, 0)
			if total == 0 then return end
			return p:HasClass("OutOfLives") and 0 or filled, total
		end
	end
end
shared.hud_lives = hud_lives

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
	local room = tostring(death.room or shared.run.encounter or "")
	if room:find("^bonus_") or room:find("^sideshow_") or room:find("^minigame_") then death.minigame, death.context = true, "minigame" end
	local team, party, up = Entity.GetTeamNum(my_hero), 1, 0
	for _, a in ipairs(Heroes.GetAll() or {}) do
		if a ~= my_hero and Entities.Contains(a) and Entity.GetTeamNum(a) == team and not NPC.IsIllusion(a) then
			party = party + 1
			if Entity.IsAlive(a) then up = up + 1 end
		end
	end
	local ok_l, lives = pcall(hud_lives)
	death.party, death.allies, death.lives = party, up, ok_l and lives or nil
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
	current.result, current.reason = result, src
	if shared and shared.finish_build then pcall(shared.finish_build, result) end
	Log.Write("[CarnivalPilot] run result " .. result .. " (" .. src .. ")")
	if deadline then
		finish("unknown")
	else
		checkpoint()
		refresh(current)
	end
end

function history.outcome(r)
	if r.final_boss then return "win", "final boss" end
	local panel_loss = r.loss_source == "panel" or r.loss_source == "late panel"
	if panel_loss and r.post_dead == false and tostring(r.last_alive and r.last_alive.room):find("cogliacci_transformed", 1, true) then
		return "win", "alive after final room"
	end
	if r.loss_source then return "loss", r.loss_source end
	if r.final_kill then return "win", "final boss kill" end
	if r.post_seen and r.post_dead then return "loss", "post_game dead" end
end

local function note_post_dead()
	if current.post_dead ~= nil then return end
	local hp = Heroes.GetLocal()
	if not hp or not Entities.Contains(hp) then return end
	current.post_dead = not Entity.IsAlive(hp)
	local ok, all = pcall(Heroes.GetAll)
	if not ok or type(all) ~= "table" or #all == 0 then return end
	local team, up = Entity.GetTeamNum(hp), 0
	for _, a in ipairs(all) do
		if a ~= hp and Entities.Contains(a) and Entity.GetTeamNum(a) == team and not NPC.IsIllusion(a) and Entity.IsAlive(a) then up = up + 1 end
	end
	current.post_allies = up
end

local function conclude()
	local result, why = history.outcome(current)
	if result then return resolve(result, why) end
	Log.Write("[CarnivalPilot] run result unknown (post_game " .. tostring(current.post_seen) .. ", post_dead " .. tostring(current.post_dead) .. ", round " .. tostring(current.round) .. ")")
	finish("unknown")
end

function history.OnFrame()
	if not current or current.result ~= "active" then return end
	local now = os.clock()
	if deadline then
		if now >= deadline then conclude() return end
		if now < next_result then return end
		next_result = now + 0.85
		if not current.post_seen and Engine.IsInGame() and GameRules.GetGameState() == Enum.GameState.DOTA_GAMERULES_STATE_POST_GAME then
			current.post_seen = true
			note_post_dead()
			checkpoint()
		end
		local ok, result = pcall(post_result, true)
		if ok and result == "win" then resolve(result, "late panel")
		elseif ok and result == "loss" and current.loss_source ~= "late panel" then
			current.loss_source = "late panel"
			checkpoint()
		end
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
	if state == Enum.GameState.DOTA_GAMERULES_STATE_POST_GAME then note_post_dead() end
	local seen, lost = current.post_seen, current.loss_source
	current.post_seen, next_result = true, now + 0.6
	local ok, result, src = pcall(engine_outcome)
	if ok and result == "win" then resolve(result, src) return end
	if ok and result == "loss" then current.loss_source = src end
	ok, result = pcall(post_result, false)
	if ok and result == "win" and not current.loss_source then return resolve(result, "panel") end
	if ok and result == "loss" then current.loss_source = "panel" end
	if not seen or lost ~= current.loss_source then checkpoint() end
end

