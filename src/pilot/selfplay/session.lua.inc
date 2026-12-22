function ext.reset()
	ext.chg_dodger(false)
	ext.chg_t, ext.chg_since = nil, nil
	ext.wr_post, ext.wr_guard, ext.wr_released, run.combat_approach = nil, nil, nil, nil
	ext.sent_pending = false
	ext.sent_confirmed = false
	ext.sent_kind = nil
	ext.reason = nil
	ext.target_pos = nil
	ext.prev_tpos_d = nil
	ext.stall_ticks = 0
	ext.last_cmd = nil
	ext.prev_pos = nil
	ext.prev_t = -10
	ext.prev_dx, ext.prev_dy = 0, 0
	ext.kin_streak = 0
	ext.kin_max_until = 0
	ext.cb_hits = 0
	ext.own_added_seen = false
	ext.seen_logs = {}
	ext.umb_warn_logged = false
	ext.ignore_until = 0
	ext.xr_t, ext.xr_d, ext.xr_last = nil, nil, nil
	ext.stuck_pos = nil
	ext.stuck_since = 0
	ext.leave_seen_allies = {}
	ext.leave_dc_since = {}
	ext.leave_start_t, ext.freeze = nil, nil
	ext.leave_countdown_at = nil
	ext.leave_next_poll = 0
	ext.leave_source, ext.sess_safe, ext.sess_safe_reason = nil, false, nil
	ext.last_trigger, ext.last_ext_cast, ext.last_manual_prep, ext.last_manual_order = -10, -10, -10, nil
	ext.block_cd, ext.umb_next_poll = 0, 0
	ext.foreign_t, ext.manual_last, ext.manual_since, ext.break_last, ext.break_n = nil, nil, nil, nil, nil
	ext.other_yield, ext.uni_yield = nil, nil
	ext.dodge_ids = {}
	run.bex_mobile_next = nil
	shared.shop_work = nil
	shared.dodge_until = 0
end

ext.SAFE_CHAT_EVENTS = {
	[21] = true, CHAT_MESSAGE_SAFE_TO_LEAVE = true,
	[40] = true, CHAT_MESSAGE_SAFE_TO_LEAVE_ABANDONER = true,
	[48] = true, CHAT_MESSAGE_SAFE_TO_LEAVE_ABANDONER_EARLY = true,
	[82] = true, CHAT_MESSAGE_CAN_QUIT_WITHOUT_ABANDON = true,
}
ext.UNSAFE_CHAT_EVENTS = {
	[83] = true, CHAT_MESSAGE_RANKED_GAME_STILL_SCORED_LEAVERS_GET_LOSS = true,
}

function ext.on_chat_event(kind)
	if kind == nil then return end
	if not in_mode() then return end
	if ext.SAFE_CHAT_EVENTS[kind] then
		if not ext.sess_safe then
			Log.Write("[SelfPlay session] Матч Safe to Leave (chat event " .. tostring(kind) .. ")")
		end
		ext.sess_safe = true
		ext.sess_safe_reason = "chat:" .. tostring(kind)
	elseif ext.UNSAFE_CHAT_EVENTS[kind] then
		if ext.sess_safe then
			Log.Write("[SelfPlay session] Получено chat event 83 (still scored); снимаем флаг safe до проверки DOTAPlay")
		end
		ext.sess_safe, ext.sess_safe_reason = false, nil
		if ext.leave_source == "chat" then
			ext.leave_countdown_at, ext.sess_want_leave = nil, false
		end
	end
end

function ext.hope_clear()
	local h = ext.hope
	if h then h.samples, h.alone_since, h.bad_since = {}, nil, nil end
	if ext.hopeless_at then
		ext.hopeless_at = nil
		if ext.leave_source == "solo" then ext.leave_countdown_at, ext.leave_source = nil, nil end
		Log.Write("[SelfPlay] Слив отменён: ситуация изменилась.")
	end
end

function ext.check_hopeless_solo(hero, t, boss)
	local h = ext.hope
	if not h then
		h = {samples = {}, next = 0}
		ext.hope = h
	end
	if not (ui.surrender and ui.surrender:Get()) then
		if h.alone_since or ext.hopeless_at then ext.hope_clear() end
		return
	end
	local gap = h.seen ~= nil and (t - h.seen > 3 or t < h.seen)
	h.seen = t
	if gap or GameRules.IsPaused() then
		h.next = 0
		if h.alone_since or ext.hopeless_at then ext.hope_clear() end
		return
	end
	if t < h.next and h.next - t <= 1.5 then return end
	h.next = t + 1.0
	if run.in_airlock or not Entity.IsAlive(hero)
		or not (boss and Entity.IsEntity(boss) and Entity.IsAlive(boss)) then
		ext.hope_clear()
		return
	end
	local my_team = Entity.GetTeamNum(hero)
	local allies, alive = 0, 0
	for _, a in ipairs(Heroes.GetAll() or {}) do
		if a and a ~= hero and Entity.IsEntity(a) and Entity.GetTeamNum(a) == my_team
			and not NPC.IsIllusion(a) and not Entity.IsDormant(a) then
			allies = allies + 1
			local rv = not Entity.IsAlive(a) and NPC.GetAbility(a, "dark_carnival_respawn")
			if Entity.IsAlive(a) or (rv and not Ability.IsHidden(rv)) then alive = alive + 1 end
		end
	end
	if allies == 0 or alive > 0 then
		ext.hope_clear()
		return
	end
	h.alone_since = h.alone_since or t
	if t - h.alone_since < 20 then return end
	local inv = Enum.ModifierState and Enum.ModifierState.MODIFIER_STATE_INVULNERABLE
	if inv and NPC.HasState(boss, inv) then
		h.samples, h.bad_since = {}, nil
		return
	end
	local hp, mx = Entity.GetHealth(boss) or 0, Entity.GetMaxHealth(boss) or 1
	local s = h.samples
	s[#s + 1] = {t = t, hp = hp}
	while #s > 0 and t - s[1].t > 40 do table.remove(s, 1) end
	if #s < 2 or t - s[1].t < 15 then return end
	local dps = (s[1].hp - hp) / (t - s[1].t)
	local limit = (ui.surrender_time and ui.surrender_time:Get()) or 300
	local proj = dps > 1 and (hp / dps) or 1e9
	if not (proj > limit and (hp / math.max(1, mx)) > 0.15) then
		h.bad_since = nil
		if ext.hopeless_at then ext.hope_clear() end
		return
	end
	h.bad_since = h.bad_since or t
	if t - h.bad_since >= 10 and not ext.hopeless_at then
		local ok_m, mid = pcall(GameRules.GetMatchID)
		if ext.leave_failed_match and ok_m and mid == ext.leave_failed_match then return end
		ext.hopeless_at = t + 6
		Log.Write(string.format("[SelfPlay] Слив: один в живых, босс %d/%d HP, ДПС %.0f, нужно ~%s с (лимит %d). Выход через 6с (пауза = отмена).",
			math.floor(hp), math.floor(mx), dps, proj > 1e8 and "inf" or tostring(math.floor(proj)), math.floor(limit)))
	end
end

function ext.set_session_status(text)
	if ext.sess_status == text then return end
	ext.sess_status = text
	if ui.leave_status then
		pcall(function() ui.leave_status:ForceLocalization(S.session_lbl .. text) end)
	end
end

function ext.activate_play_btn(play, id)
	if not (play and Engine and Engine.RunScript) then return false end
	local js = "(function(){var b=$('#" .. id .. "');if(b&&b.IsValid&&b.IsValid()&&b.visible!==false&&b.enabled!==false){$.DispatchEvent('Activated',b,'mouse');return;}var c=$.GetContextPanel();if(c&&c.FindChildTraverse){var p=c.FindChildTraverse('" .. id .. "');if(p&&p.IsValid&&p.IsValid()&&p.visible!==false&&p.enabled!==false){$.DispatchEvent('Activated',p,'mouse');}}})();"
	local ok = pcall(Engine.RunScript, js, play)
	return ok == true
end

function ext.press_safe_leave(play, allow_leave_button, open)
	shared.tg_safe_leave = true
	if not (Engine and Engine.RunScript) then return end
	local js = string.format([[(function(){
		var play = $.GetContextPanel(), root = play;
		while (root.GetParent()) root = root.GetParent();
		var pm = root.FindChildTraverse('PopupManager');
		if (!pm || play.BHasClass('CanAbandonGame')) return;
		function shown(p) {
			return p && p.IsValid() && p.visible && p.actuallayoutwidth > 2 && p.actuallayoutheight > 2;
		}
		var popup, flow = '%s', key = 'CarnivalPilotLeaveFlow';
		for (var i = 0; i < pm.GetChildCount(); i++) {
			var child = pm.GetChild(i);
			if (!shown(child)) continue;
			if (popup) {
				play.SetAttributeString(key, '');
				return;
			}
			popup = child;
		}
		if (popup) {
			if (play.GetAttributeString(key, '') !== flow) return;
			var leaveDialog = /^(?:DOTAPopup|Popup)(?:Confirm)?(?:SafeLeave|LeaveGame|SafeLeaveGame)$/;
			if ((!leaveDialog.test(popup.id) && !leaveDialog.test(popup.paneltype))
				|| shown(popup.FindChildTraverse('AbandonButton'))) {
				play.SetAttributeString(key, '');
				return;
			}
			var ids = ['SafeLeaveButton', 'LeaveButton', 'OKButton', 'ConfirmButton', 'SubmitButton'];
			for (var j = 0; j < ids.length; j++) {
				var confirm = popup.FindChildTraverse(ids[j]);
				if (shown(confirm) && confirm.enabled) {
					play.SetAttributeString(key, '');
					$.DispatchEvent('Activated', confirm, 'mouse');
					return;
				}
			}
		} else if (%s) {
			var button = play.FindChildTraverse('SafeLeaveButton');
			if ((!shown(button) || !button.enabled) && %s) button = play.FindChildTraverse('LeaveGameButton');
			if (shown(button) && button.enabled) {
				play.SetAttributeString(key, flow);
				$.DispatchEvent('Activated', button, 'mouse');
			}
		}
	})();]], tostring(ext.leave_dash_started), tostring(open), tostring(allow_leave_button))
	pcall(Engine.RunScript, js, play)
end

local function combo_held()
	if run._combo_en == nil then
		run._combo_en = PAGES.find(PAGES.fight, "Combo", "Enable") or false
	end
	local enabled = run._combo_en
	return enabled ~= false and enabled:Get() and shared.combo_down ~= nil and shared.combo_down()
end

function ext.check_auto_leave(hero, t)
	if not ui.enable:Get() or not run.on or GameRules.IsPaused() or combo_held() then
		ext.leave_countdown_at = nil
		return false
	end
	if in_mode() then ext.sess_was_dc = true end

	local safe_on = ui.safe_leave and ui.safe_leave:Get()
	local mode = ui.auto_leave and ui.auto_leave:Get() or 0
	if ext.leave_source == "chat" and not (safe_on and ext.sess_safe)
		or ext.leave_source == "allies" and mode == 0 then
		ext.leave_countdown_at = nil
	end
	local real_now = os.clock()
	if real_now < (ext.sess_next_leave or 0) then return false end
	local safe_go = safe_on and ext.sess_safe
	if safe_go and ext.safe_failed_match then
		local ok_sf, sfid = pcall(GameRules.GetMatchID)
		if (ok_sf and sfid == ext.safe_failed_match) or (ext.safe_failed_match == -1 and real_now - (ext.safe_failed_at or 0) < 1800) then safe_go = false end
	end
	if safe_go then
		if not ext.leave_countdown_at then
			ext.leave_countdown_at, ext.leave_source = t + 5, "chat"
			ext.leave_dash_safe_gc = false
			Log.Write("[SelfPlay session] Safe to Leave — выход через 5с (нажмите паузу для отмены).")
		end
	elseif ext.hopeless_at then
		if ext.leave_source == "solo" and not ext.leave_countdown_at then
			ext.hope_clear()
			return false
		end
		ext.leave_countdown_at, ext.leave_source = ext.hopeless_at, "solo"
		ext.leave_dash_safe_gc = false
	else
		if mode == 0 then
			ext.leave_countdown_at = nil
			return false
		end
		if ext.leave_failed_match then
			local ok_fm, fmid = pcall(GameRules.GetMatchID)
			if ok_fm and fmid == ext.leave_failed_match then
				ext.leave_countdown_at = nil
				return false
			end
		end
		if not ext.leave_start_t then ext.leave_start_t = t end
		if t >= (ext.leave_next_poll or 0) or (ext.leave_countdown_at and t >= ext.leave_countdown_at) then
			local checked = false
			ext.leave_next_poll = t + 1.5
			local lp = Players.GetLocal()
			local my_team = hero and Entity.GetTeamNum(hero) or (lp and Entity.GetTeamNum(lp))
			if my_team and Players and Players.GetAll and Player and Player.GetPlayerData then
				local ok_all, plist = pcall(Players.GetAll)
				if ok_all and type(plist) == "table" then
					checked = true
					local seen = ext.leave_seen_allies
					local dc_since = ext.leave_dc_since
					local dc_wait = ui.leave_dc_wait and ui.leave_dc_wait:Get() or 240
					local total, left_cnt, abandoned_cnt = 0, 0, 0
					for _, p in ipairs(plist) do
						if p ~= lp then
							local ok_tm, pteam = pcall(Entity.GetTeamNum, p)
							if ok_tm and pteam == my_team then
								local ok_pd, pd = pcall(Player.GetPlayerData, p)
								if ok_pd and type(pd) == "table" and pd.valid ~= false and not pd.fakeClient then
									local ok_id, pid = pcall(Player.GetPlayerID, p)
									local key = (ok_id and pid ~= nil) and pid or Entity.GetIndex(p)
									local cs = tonumber(pd.connectionState) or 0
									if cs == 2 or cs == 3 or cs == 4 or cs == 6 then
										seen[key] = true
									end
									if seen[key] then
										total = total + 1
										if cs == 4 or cs == 6 then
											left_cnt = left_cnt + 1
											abandoned_cnt = abandoned_cnt + 1
											dc_since[key] = nil
										elseif cs == 3 then
											if not dc_since[key] then dc_since[key] = t end
											if t - dc_since[key] >= dc_wait then
												left_cnt = left_cnt + 1
											end
										else
											dc_since[key] = nil
										end
									end
								end
							end
						end
					end
					local need = (mode == 1 and total) or (mode == 2 and 2) or 1
					local triggered = (t - ext.leave_start_t >= 45) and total >= 1 and left_cnt >= need
					if triggered then
						ext.leave_dash_safe_gc = (total >= 1 and abandoned_cnt >= total)
						if not ext.leave_countdown_at then
							ext.leave_countdown_at, ext.leave_source = t + 15, "allies"
							Log.Write(string.format(
								"[SelfPlay] Авто-выход через 15с: вышли %d/%d союзников (abandon=%d). Нажмите паузу для отмены.",
								math.floor(left_cnt), math.floor(total), math.floor(abandoned_cnt)))
						end
					elseif ext.leave_countdown_at then
						Log.Write("[SelfPlay] Авто-выход отменён: союзник вернулся в игру.")
						ext.leave_countdown_at = nil
					end
				end
			end
			if not checked then ext.leave_countdown_at = nil end
		end
	end
	if ext.leave_countdown_at then
		local rem = math.ceil(ext.leave_countdown_at - t)
		if rem <= 0 then
			ext.leave_countdown_at = nil
			ext.sess_want_leave = (ui.leave_abandon == nil or ui.leave_abandon:Get())
			ext.sess_leave_since = nil
			ext.sess_next_press = 0
			ext.sess_next_leave = real_now + 10
			ext.leave_dash_started = real_now
			ext.leave_dash_until = real_now + 35
			ext.leave_dash_gc_sent = false
			local ok_dm, dmid = pcall(GameRules.GetMatchID)
			ext.leave_dc_match = ((ext.leave_source == "allies" or ext.leave_source == "solo") and ok_dm and dmid ~= nil and dmid ~= 0) and dmid or nil
			ext.hopeless_at = nil
			shared.leaving_at = os.clock()
			ext.leave_dc_chat = ext.leave_source == "chat" and ((ok_dm and dmid ~= nil and dmid ~= 0) and dmid or -1) or nil
			if ext.leave_source == "solo" then ext.leave_source = nil end
			Log.Write(string.format("[SelfPlay session] Выполняем disconnect (safe=%s, reason=%s).",
				tostring(ext.sess_safe), tostring(ext.sess_safe_reason or "allies_left")))
			if Engine and Engine.ExecuteCommand then
				pcall(Engine.ExecuteCommand, "disconnect")
			end
			return true
		end
		set_task("leaving", math.max(1, rem))
	end
	return false
end

