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
	local diff = (pg.has_dc_pg and pg.diff and pg.diff > 0 and (pg.pg_mid == mid or not snap.diff_hud)) and pg.diff
		or ((snap.diff_hud and tonumber(snap.diff) and tonumber(snap.diff) > 0) and tonumber(snap.diff))
		or ((pg.diff and pg.diff > 0) and pg.diff)
		or (tonumber(snap.diff) or 0)

	local sid = get_steam_info()
	local sv_cnt, rl_cnt, h5_cnt = ACH.counts()

	if outcome == "win" and diff >= 5 and snap.hero ~= "" then
		ACH.mark_diff5(snap.hero)
		sv_cnt, rl_cnt, h5_cnt = ACH.counts()
	end
	if outcome == "win" then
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

local last_bug_sent_t = 0
local function send_bug_report(trigger)
	local t = os.clock()
	if t - last_bug_sent_t < 3.0 then return end
	last_bug_sent_t = t
	local key = get_tg_key()
	if key == "" or get_base_url() == "" then
		Log.Write("[DC-Bug] Привяжите TG Key в Лобби -> Telegram и пати, чтобы отправлять баг-репорты!")
		return
	end
	local sid, aid, pname = get_steam_info()
	local in_game = Engine and Engine.IsInGame and Engine.IsInGame() == true
	local hero = in_game and Heroes and Heroes.GetLocal and Heroes.GetLocal() or nil
	local hname = match.hero
	local pos_str, hp_str, mp_str, lvl = "", "", "", 0
	local inv = {}
	if hero and Entity.IsEntity(hero) then
		local ok_hn, hn = pcall(NPC.GetUnitName, hero)
		if ok_hn and type(hn) == "string" and hn ~= "" then hname = hn end
		local ok_p, p = pcall(Entity.GetAbsOrigin, hero)
		if ok_p and p then pos_str = string.format("%.0f, %.0f, %.0f", p.x, p.y, p.z) end
		local ok_hp, hp = pcall(Entity.GetHealth, hero)
		local ok_mhp, mhp = pcall(Entity.GetMaxHealth, hero)
		if ok_hp and ok_mhp then hp_str = string.format("%d/%d", math.floor(hp), math.floor(mhp)) end
		local ok_mp, mp = pcall(NPC.GetMana, hero)
		local ok_mmp, mmp = pcall(NPC.GetMaxMana, hero)
		if ok_mp and ok_mmp then mp_str = string.format("%d/%d", math.floor(mp), math.floor(mmp)) end
		local ok_lv, lv = pcall(NPC.GetCurrentLevel, hero)
		if ok_lv and lv then lvl = lv end
		for slot = 0, 8 do
			local it = NPC.GetItemByIndex(hero, slot)
			if it and Entity.IsAbility(it) then
				local ok_in, inm = pcall(Ability.GetName, it)
				if ok_in and type(inm) == "string" then inv[#inv + 1] = inm:gsub("^item_", "") end
			end
		end
	end
	local obj_parts = {}
	if type(shared.cur_objectives) == "table" then
		for k, v in pairs(shared.cur_objectives) do
			obj_parts[#obj_parts + 1] = tostring(k) .. (v and "+" or "-")
		end
		table.sort(obj_parts)
	end
	local note = trim(ui.bug_note and ui.bug_note:Get() or "")
	local logs = {}
	local ring = shared.dbg_ring
	if ring and (ring.n or 0) > 0 then
		for i = math.max(1, ring.n - 199), ring.n do logs[#logs + 1] = ring[(i - 1) % 2000 + 1] end
	end
	post_json("/api/bugreport", {
		key = key,
		steam_id = sid,
		account_id = aid,
		persona_name = pname,
		trigger = trigger or "keybind",
		in_game = in_game,
		match_id = match.match_id ~= 0 and tostring(match.match_id) or "",
		hero = hname ~= "" and hname or "menu",
		level = lvl,
		hp = hp_str,
		mp = mp_str,
		pos = pos_str,
		difficulty = tonumber(match.diff) or 0,
		duration_sec = math.floor(math.max(match.max_dota_time or 0, read_dota_duration())),
		stage = shared.run_stage or match.stage or "",
		death_stage = match.death_stage or "",
		death_cause = match.death_cause or {},
		unused_saves = match.unused_saves or {},
		team_auras = match.team_auras or {},
		task = tostring(shared.cur_task or "") .. ((shared.cur_detail and shared.cur_detail ~= "") and (" (" .. tostring(shared.cur_detail) .. ")") or ""),
		objectives = table.concat(obj_parts, " "),
		items = inv,
		recent_logs = logs,
		comment = note,
		version = DC_VERSION,
	}, function(ok, data, code)
		if ok then
			local rid = data and data.report_id or "?"
			Log.Write(string.format("[DC-Bug] Баг-репорт #%s отправлен (последние %d строк лога)! Ответьте (Reply) на сообщение бота в Telegram чтобы добавить комментарий.", tostring(rid), #logs))
			if ui.bug_note and ui.bug_note.Set and note ~= "" then pcall(ui.bug_note.Set, ui.bug_note, "") end
		else
			Log.Write("[DC-Bug] Ошибка отправки баг-репорта: " .. tostring(code))
		end
	end, "dc_tg_bug")
end

