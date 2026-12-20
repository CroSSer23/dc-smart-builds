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

