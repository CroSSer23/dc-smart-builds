function gc_party.pause_auto_accept(reason)
	local w = aq_state.accept_widget
	if not w then
		local ok, found = pcall(Menu.Find, "Miscellaneous", "Other", "Match Accept", "Main", "Auto Accept", "Enable")
		if ok and found then
			w = found
			aq_state.accept_widget = w
		end
	end
	if not w then return end
	local ok_g, cur = pcall(w.Get, w)
	if ok_g and cur == true then
		pcall(w.Set, w, false)
		aq_state.restore_accept_at = os.clock() + 15.0
		Log.Write(string.format("[DC-Party] Auto Accept на паузе 15с (выход из %s)", tostring(reason or "не-ивента")))
	elseif aq_state.restore_accept_at then
		aq_state.restore_accept_at = os.clock() + 15.0
	end
end

function gc_party.tick_auto_accept_restore(t)
	if not aq_state.restore_accept_at or t < aq_state.restore_accept_at then return end
	aq_state.restore_accept_at = nil
	local w = aq_state.accept_widget
	if w then
		pcall(w.Set, w, true)
		Log.Write("[DC-Party] Auto Accept восстановлен (ON)")
	end
end

function gc_party.handle_wrong_queue(mode_desc, leader_sid, from_lobby)
	local t = os.clock()
	if t < (act_cd.wrong_q or 0) then return end
	act_cd.wrong_q = t + 2.5
	local desc = tostring(mode_desc or "All Pick / не ивент")
	local avoided = gc_party.avoid_current_party(leader_sid, 300)
	Log.Write(string.format("[DC-Party] В пати запущен НЕ ивент (%s%s) — выходим и ищем другое пати (избегаем %d чел. на 5м)",
		desc, from_lobby and ", ReadyUp" or "", #avoided))
	gc_party.pause_auto_accept(desc)
	apply_auto_queue(false, nil, "выход из не-ивент пати: " .. desc)
	auth.want_accept_from = nil
	gc_party.pending_accept_pid = nil
	leave_party()
	gc_party.force_sync = true
end

function gc_party.scan_dashboard_wrong_queue(t)
	if t < (act_cd.dash_q_scan or 0) then return end
	act_cd.dash_q_scan = t + 1.5
	if not gc_party.is_auto_party_active() then return end
	if #gc_party.members < 2 then return end
	if not (Panorama and Panorama.GetPanelByName) then return end
	local dash = dash_root()
	if not (dash and pcall1(dash.IsValid, dash)) then return end
	local ids = {"FindMatchStatusLabel", "SearchStatusLabel", "FindingMatchLabel", "MatchmakingStatusLabel", "QueueStatusLabel"}
	for _, id in ipairs(ids) do
		local lbl = cached_dash_child(dash, id, pcall1)
		if lbl and pcall1(lbl.IsValid, lbl) and pcall1(lbl.IsVisible, lbl) == true and pcall1(lbl.GetPanelType, lbl) == "Label" then
			local txt = tostring(pcall1(lbl.GetText, lbl) or "")
			if txt ~= "" then
				local u = txt:upper()
				local is_dc = u:find("CARNIVAL", 1, true) or u:find("EVENT", 1, true)
					or txt:find("Карнавал", 1, true) or txt:find("КАРНАВАЛ", 1, true)
					or txt:find("Событ", 1, true) or txt:find("СОБЫТ", 1, true)
				if not is_dc then
					local bad_ui = u:find("ALL PICK", 1, true) or u:find("TURBO", 1, true)
						or u:find("RANKED", 1, true) or u:find("SINGLE DRAFT", 1, true)
						or u:find("RANDOM DRAFT", 1, true) or u:find("ABILITY DRAFT", 1, true)
						or u:find("CAPTAINS MODE", 1, true) or u:find("ALL RANDOM", 1, true)
						or txt:find("Турбо", 1, true) or txt:find("ТУРБО", 1, true)
						or txt:find("Рейтинг", 1, true) or txt:find("РЕЙТИНГ", 1, true)
					if bad_ui then
						gc_party.handle_wrong_queue("UI:" .. txt:sub(1, 48), gc_party.leader_id, false)
						return
					end
				end
			end
		end
	end
end

local next_sync_t = 0
local init_verified = false
local key_debounce_t = 0
ui.apply:SetCallback(function()
	party_server = {active_idx = 1, retry_primary_at = 0}
	invalidate_party_sync()
	srv_state.active_idx = 1
	srv_state.retry_primary_at = 0
	verify_key(false)
end)
if ui.server_url then
	ui.server_url:SetCallback(function()
		save_creds()
		party_server = {active_idx = 1, retry_primary_at = 0}
		invalidate_party_sync()
		srv_state.active_idx = 1
		srv_state.retry_primary_at = 0
		srv_state.last_logged = ""
		next_sync_t = 0
	end)
end
ui.network:SetCallback(function()
	party_server = {active_idx = 1, retry_primary_at = 0}
	invalidate_party_sync()
	srv_state.active_idx, srv_state.retry_primary_at, srv_state.last_logged = 1, 0, ""
	next_sync_t = 0
	if not ui.network:Get() then auth.remote_search = false end
	verify_key(true)
end)
ui.key:SetCallback(function()
	save_creds()
	key_debounce_t = os.clock() + 0.65
end)
if ui.bug_btn then ui.bug_btn:SetCallback(function() send_bug_report("button") end) end
ui.party_on:SetCallback(function()
	invalidate_party_sync()
	auth.ui_override = true
	next_sync_t = 0
	if ui.party_on:Get() then
		access.dirty = true
		apply_auto_queue_difficulty(selected_difficulty())
	else
		auth.party_txt = nil
		reset_party_search()
		auth.want_accept_from = nil
		auth.was_party_active = false
		apply_auto_queue(false, nil, "авто-поиск пати выключен")
	end
	render_status()
end)
if ui.diff then
	ui.diff:SetCallback(function()
		if access.setting then return end
		auth.want_accept_from, gc_party.pending_accept_pid = nil, nil
		access.dirty, access.editing = true, true
		local d = selected_difficulty()
		update_search_settings(d, get_target_size())
		apply_auto_queue_difficulty(d)
		next_sync_t = 0
	end)
end
if ui.party_size then ui.party_size:SetCallback(function()
	update_search_settings(selected_difficulty(), get_target_size())
	next_sync_t = 0
	render_status()
end) end
ui.test_log:SetCallback(function()
	save_creds()
	local sid = get_steam_info()
	post_json("/api/match/log", {
		key = get_tg_key(),
		match_id = "test_" .. tostring(os.time()),
		steam_id = sid,
		outcome = "win",
		hero = "npc_dota_hero_axe",
		difficulty = (ui.diff:Get() or 4) + 1,
		duration_sec = 1325,
		damage_dealt = 1845230,
		damage_source = "Test",
		kills = 42, deaths = 1, assists = 19,
		networth = 28400,
		stage = "boss_cogliacci",
		is_test = true,
	}, function(ok, _d, code)
		Log.Write(ok and "[DC-TG] Тестовый лог успешно отправлен в Telegram!" or ("[DC-TG] Ошибка теста лога: " .. tostring(code)))
	end, "dc_tg_test")
end)

