local function accept_widget()
	local ok,w=pcall(Menu.Find,"Miscellaneous","Other","Match Accept","Main","Auto Accept","Enable")
	if ok and w then return w end
end

function gc_party.pause_auto_accept(reason)
	shared.accept_pause_until=os.clock()+15
	local w=accept_widget()
	if not w then return end
	local ok,cur=pcall(w.Get,w)
	if ok and cur==true and pcall(w.Set,w,false) then
		local check,v=pcall(w.Get,w)
		if check and v==true then aq_state.restore_accept_at=nil; return end
		aq_state.restore_accept_at=os.clock()+15
		if check and v==false then
			Log.Write("[DC-Party] Auto Accept paused, "..tostring(reason))
		end
	elseif aq_state.restore_accept_at then
		aq_state.restore_accept_at=os.clock()+15
	end
end

function gc_party.tick_auto_accept_restore(t)
	if t>=(shared.accept_pause_until or 0) then shared.accept_pause_until=nil end
	if not aq_state.restore_accept_at or t<aq_state.restore_accept_at then return end
	local w=accept_widget()
	aq_state.restore_accept_at=os.clock()+1
	if not w then return end
	local ok,v=pcall(w.Get,w)
	if ok and v==false and pcall(w.Set,w,true) then ok,v=pcall(w.Get,w) end
	if not ok or v~=true then return end
	aq_state.restore_accept_at=nil
	Log.Write("[DC-Party] Auto Accept restored")
end

function tg.OnPreReload()
	reset_party_server()
	gc_party.tick_auto_accept_restore(math.huge)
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
	gc_party.clear_expected()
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
local function refresh_reports()
	report_revision = report_revision + 1
	if not ui.network:Get() or not ui.log_matches:Get() then
		match.pending_post = nil
		if match.was_post_game then match.logged = true end
	end
end
ui.log_matches:SetCallback(refresh_reports)
ui.manage_aq:SetCallback(function()
	if not ui.manage_aq:Get() then
		if aq_state.last_set then apply_auto_queue(false, nil, "управление очередью отключено") end
		shared.tg_party_on = false
	end
	invalidate_party_sync()
end)

local function reset_connection()
	reset_party_server()
	invalidate_party_sync()
	reset_party_search()
	if aq_state.last_set then apply_auto_queue(false, nil, "смена подключения Telegram") end
	gc_party.tick_auto_accept_restore(math.huge)
	shared.tg_party_on = false
	init_verified, auth.verified, auth.remote_search = false, false, false
	auth.last_key, auth.who, auth.party_txt = "", nil, nil
	auth.was_party_active, auth.ui_override, auth.remote_stopped = false, false, false
	auth.retry_at, auth.force_sync, auth.account = nil, nil, nil
	act_cd.last_leave_seq, key_debounce_t, next_sync_t = 0, 0, 0
	gc_party.pending_wrong_action, gc_party.pending_decline_pid, gc_party.pending_in_game_culprits = nil, nil, nil
	match.pending_post = nil
	if ui.server_pending then
		set_tg_status(language_code == "ru" and "ТГ · подтвердите адрес кнопкой «Проверить ключ»" or "TG · confirm the address with Verify Key")
	else
		set_tg_status(S.unlinked)
	end
end
if ui.server_pending then reset_connection() end

ui.network:SetCallback(function()
	if get_custom_url() == "" then Config.WriteInt(CFG, "bot_enabled", ui.network:Get() and 1 or 0) end
	refresh_reports()
	reset_connection()
end)
ui.apply:SetCallback(function()
	if not ui.network:Get() then return end
	if not get_custom_url() then
		set_tg_status(language_code == "ru" and "ТГ · проверьте адрес сервера" or "TG · check server address")
		return
	end
	ui.server_pending = nil
	if get_custom_url() == "" then Config.WriteInt(CFG, "bot_enabled", 1) end
	reset_connection()
	init_verified = true
	verify_key(false)
	Config.WriteInt(CFG, "server_pending", 0)
end)
ui.server_url:SetCallback(function()
	ui.server_pending = true
	Config.WriteInt(CFG, "server_pending", 1)
	reset_connection()
end)
ui.original_vps:SetCallback(function()
	if get_custom_url() == "" then reset_connection() end
end)
ui.key:SetCallback(function()
	if trim(ui.key:Get()) == "" then Config.WriteString(CFG, "tg_key", "") end
	if not ui.server_pending then save_creds() end
	reset_connection()
	init_verified = true
	key_debounce_t = os.clock() + 0.65
end)
ui.party_on:SetCallback(function()
	if not ui.network:Get() then return end
	auth.remote_search, auth.remote_stopped = false, false
	invalidate_party_sync()
	auth.ui_override = true
	next_sync_t = 0
	if ui.party_on:Get() then
		access.dirty = true
		apply_auto_queue_difficulty(selected_difficulty())
	else
		auth.party_txt = nil
		reset_party_search()
		gc_party.tick_auto_accept_restore(math.huge)
		shared.tg_party_on = false
		auth.was_party_active = false
		apply_auto_queue(false, nil, "авто-поиск пати выключен")
	end
	render_status()
end)
if ui.diff then
	ui.diff:SetCallback(function()
		if not ui.network:Get() or access.setting then return end
		gc_party.clear_expected()
		access.dirty, access.editing = true, true
		local d = selected_difficulty()
		update_search_settings(d, get_target_size())
		apply_auto_queue_difficulty(d)
		next_sync_t = 0
	end)
end
if ui.party_size then ui.party_size:SetCallback(function()
	if not ui.network:Get() then return end
	update_search_settings(selected_difficulty(), get_target_size())
	next_sync_t = 0
	render_status()
end) end
ui.test_log:SetCallback(function()
	if not ui.network:Get() or not ui.log_matches:Get() or not auth.verified then return end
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

