local function report_difficulty(snap,pg)
	local function level(value)
		local n=tonumber(value)
		if n and n>=1 and n<=6 and n%1==0 then return n end
		return 0
	end
	local live=level(snap.diff)
	if snap.diff_hud and live>0 then return live end
	local result=level(pg.diff)
	if result==1 and live>1 then return live end
	if result>0 then return result end
	return live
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
	local diff = report_difficulty(snap, pg)

	local sid = get_steam_info()
	local sv_cnt, rl_cnt, h5_cnt = ACH.counts()

	if outcome == "win" and diff >= 5 and snap.hero ~= "" then
		ACH.mark_diff5(snap.hero)
		sv_cnt, rl_cnt, h5_cnt = ACH.counts()
	end
	if outcome == "win" and not snap_override then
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
