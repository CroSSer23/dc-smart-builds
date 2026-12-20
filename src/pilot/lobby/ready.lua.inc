local READY_BTN_JS = [[
(function(){
	try {
		var root = $.GetContextPanel();
		if (!root) return;
		var isReadyBlocked = function(p) {
			if (!p || !p.IsValid || !p.IsValid()) return true;
			if (p.visible === false || p.enabled === false) return true;
			if ((p.actuallayoutwidth || 0) <= 20 || (p.actuallayoutheight || 0) <= 14) return true;
			if (p.actualopacity !== undefined && p.actualopacity <= 0.1) return true;
			if (p.BHasClass && (p.BHasClass("Disabled") || p.BHasClass("AlreadyReady") || p.BHasClass("IsReady") || p.BHasClass("Ready") || p.BHasClass("Checked") || p.BHasClass("Hidden"))) return true;
			return false;
		};
		var ids = [
			"ReadyUpButton", "ReadyButton", "LockInButton", "LockInHeroButton",
			"SkipIntoGameButton", "ConfirmPickButton", "HeroPickReadyButton",
			"DarkCarnivalReadyButton", "StrategyReadyButton", "ReadyCheckButton",
			"EnterGameButton", "StartGameButton", "PlayButton"
		];
		for (var i = 0; i < ids.length; i++) {
			var p = root.FindChildTraverse ? root.FindChildTraverse(ids[i]) : null;
			if (p && !isReadyBlocked(p)) {
				$.DispatchEvent("Activated", p, "mouse");
				return;
			}
		}
		var badRe = /(cancel|decline|disconnect|leave|abandon|random|repick|suggest|ban|unlock|upgrade|buy|shop|settings|close|back|exit|chat|отмен|отклон|отключ|выйт|покин|случайн|репик|предлож|бан|открыт|разблок|улучш|куп|лавк|настрой|закры|назад|чат|ожидан|не\s+готов)/i;
		var okExact = /^(ready|ready\s*up|i'?m\s*ready|lock\s*in|confirm|confirm\s*pick|skip|enter\s*game|start\s*game|continue|готов[аы]?|к\s*игре\s*готов[аы]?|подтвердить|подтверди|зафиксировать|пропустить|в\s*игру|начать\s*игру|продолжить)!?$/i;
		var skipSub = {'hudchat':1,'scoreboard':1,'minimap_container':1,'combat_events':1,'HeroGrid':1};
		var found = null;
		var walk = function(p, d) {
			if (!p || found || d > 11 || p.visible === false) return;
			var pid = p.id || '';
			if (skipSub[pid] || skipSub[pid.toLowerCase()]) return;
			if (p.actualopacity !== undefined && p.actualopacity <= 0.1) return;
			var pt = p.paneltype || '';
			if (pt === 'Button' || pt === 'TextButton' || pt === 'ToggleButton') {
				if (!isReadyBlocked(p) && !badRe.test(pid)) {
					var lblText = '';
					var collect = function(q, qd) {
						if (!q || qd > 4 || q.visible === false) return;
						if (q.paneltype === 'Label' && q.text) {
							var tx = String(q.text).trim();
							if (tx) lblText = lblText ? (lblText + ' ' + tx) : tx;
						}
						var cn = q.GetChildCount ? q.GetChildCount() : 0;
						for (var j = 0; j < cn; j++) collect(q.GetChild(j), qd + 1);
					};
					collect(p, 0);
					if (lblText && lblText.length <= 28 && !badRe.test(lblText) && okExact.test(lblText)) {
						var lid = pid.toLowerCase();
						if (lid.indexOf('ready') !== -1 || lid.indexOf('lock') !== -1 || lid.indexOf('confirm') !== -1
							|| lid.indexOf('skip') !== -1 || lid.indexOf('start') !== -1 || lid.indexOf('play') !== -1
							|| (p.actuallayoutwidth || 0) >= 90) {
							found = p;
							return;
						}
					}
				}
			}
			var n = p.GetChildCount ? p.GetChildCount() : 0;
			for (var k = 0; k < n; k++) walk(p.GetChild(k), d + 1);
		};
		walk(root, 0);
		if (found) $.DispatchEvent("Activated", found, "mouse");
	} catch (e) {}
})();
]]

local function send_ready()
	pcall(Engine.ExecuteCommand, "skip_into_game")
	if not (Panorama and Panorama.GetPanelByName and Engine and Engine.RunScript) then return end
	local ok_h, hud = pcall(Panorama.GetPanelByName, "DotaHud", false)
	if ok_h and hud then
		pcall(Engine.RunScript, READY_BTN_JS, hud)
	end
	local ok_c, cur = pcall(Panorama.GetPanelByName, "CustomUIRoot", false)
	if ok_c and cur and cur ~= hud then
		pcall(Engine.RunScript, READY_BTN_JS, cur)
	end
end

local function local_result(t, ending)
	if not post.match_id or not post.saw_in_progress then return end
	if not ending then
		if post.diff5_hero or not (STATS and STATS.read_difficulty) then return end
		local ok_d, d = pcall(STATS.read_difficulty)
		d = ok_d and tonumber(d) or 0
		if d < 5 or d > 6 or not STATS._diff_from_hud then return end
		local hero = Heroes.GetLocal()
		if not (hero and Entity.IsEntity(hero)) then return end
		local name = (NPC.GetUnitName(hero) or ""):gsub("^npc_dota_hero_", "")
		if HEROES[name] then post.diff5_hero = name end
		return
	end
	if not post.diff5_hero or post.result_done or (post.result_next and t and t < post.result_next) then return end
	post.result_next = t and t + 1 or nil
	local ok, raw = pcall(GameRules.GetLobbyObjectJson)
	if not (ok and raw) then return end
	local outcome, mid = ACH.parse_lobby_outcome(raw)
	if not outcome or mid == "" or mid ~= tostring(post.match_id) then return end
	post.result_done = true
	if outcome == "win" then ACH.mark_diff5(post.diff5_hero) end
end

local function reset_post()
	post.diff5_hero, post.result_done, post.result_next = nil, nil, nil
	post.in_progress_since = nil
	post.saw_in_progress = false
	post.saw_zero_end_time = false
	post.end_seen_at = nil
	post.next_dc = 0
	post.tries = 0
end

local function in_mode()
	return Engine.GetLevelNameShort() == "camp"
end

local was_selecting = false
local manual = false

function autoplay.OnFrame()
	local t = now()
	if not manual and t < (post.frame_next or 0) then return end
	sync_priority()
	if STATS and STATS.load_hero and t >= (gc.stats_next or 0) then
		gc.stats_next = t + 5.0
		STATS.load_index()
		local ch = chosen_hero()
		if ch then STATS.load_hero("npc_dota_hero_" .. ch) end
	end
	if manual and upgrade_step() then manual = false end
	if not in_mode() then
		was_selecting = false
		reset_post()
		post.match_id = nil
		post.frame_next = t + 0.5
		return
	end
	local ok_ig, in_game = pcall(Engine.IsInGame)
	in_game = (ok_ig and in_game == true)
	local ok_st, state = pcall(GameRules.GetGameState)
	state = ok_st and state or 0
	post.frame_next = t + ((state == STATE_GAME_IN_PROGRESS) and 0.45 or 0.15)

	if in_game then
		local ok_mid, mid = false, 0
		if GameRules.GetMatchID then ok_mid, mid = pcall(GameRules.GetMatchID) end
		if ok_mid and mid and tostring(mid) ~= "0" and post.match_id ~= mid then
			if post.match_id then reset_post() end
			post.match_id = mid
		end
		if state == STATE_HERO_SELECTION or state == STATE_STRATEGY then reset_post() end
		local ok_et, end_t = false, 0
		if GameRules.GetGameEndTime then ok_et, end_t = pcall(GameRules.GetGameEndTime) end
		end_t = (ok_et and type(end_t) == "number") and end_t or 0
		if state == STATE_GAME_IN_PROGRESS then
			if not post.saw_in_progress then
				post.saw_in_progress = true
				post.in_progress_since = t
			end
			if end_t <= 0 then post.saw_zero_end_time = true end
			local_result(t, false)
		elseif state == STATE_POST_GAME then
			local_result(t, true)
		end

		if not post.dc_w then post.dc_w = PAGES.find(PAGES.service, "Auto-Leave", "Auto Disconnect End") end
		if not post.sp_w then post.sp_w = PAGES.find(PAGES.main, "Self-Play", "Enable") end
		local want_dc = post.dc_w and post.dc_w:Get() and (not post.sp_w or post.sp_w:Get())
		if want_dc and post.saw_in_progress and post.in_progress_since and (t - post.in_progress_since >= 15) then
			local by_end_t = post.saw_zero_end_time and end_t > 1 and state ~= STATE_GAME_IN_PROGRESS
				and state ~= STATE_HERO_SELECTION and state ~= STATE_STRATEGY
			if state == STATE_POST_GAME or by_end_t then
				post.end_seen_at = post.end_seen_at or t
				if not post.del_w then post.del_w = PAGES.find(PAGES.service, "Auto-Leave", "End Disconnect Delay") end
				local delay = (post.del_w and post.del_w:Get()) or 3
				if t - post.end_seen_at >= delay and t >= (post.next_dc or 0) and post.tries < 3 then
					post.next_dc = t + 3.0
					post.tries = post.tries + 1
					__require("assets.dc_shared").leaving_at = os.clock()
					local clicked = false
					if post.tries == 1 and Panorama and Panorama.GetPanelByName and Engine.RunScript then
						local ok_h, hud = pcall(Panorama.GetPanelByName, "DotaHud", false)
						local ok_b, btn = pcall(function()
							if not (ok_h and hud and hud:IsValid() and hud:IsVisible()) then return nil end
							local b = hud:FindChildTraverse("DarkCarnivalContinueButton") or hud:FindChildTraverse("ContinueButton")
							return b and b:IsValid() and b:IsVisible() and b or nil
						end)
						if ok_b and btn then
							local ok_c, r_c = pcall(Engine.RunScript, "try { $.DispatchEvent('Activated', $.GetContextPanel(), 'mouse'); } catch (e) {}", btn)
							clicked = ok_c and r_c ~= false
						end
					end
					Log.Write(string.format("[DCAutoplay] Матч завершён (state=%s, end_t=%.1f, why=%s) — %s (попытка %d/3).",
						tostring(state), end_t, state == STATE_POST_GAME and "POST_GAME" or "end_time",
						clicked and "нажата кнопка Продолжить" or "быстрый disconnect", math.floor(post.tries)))
					if not clicked then pcall(Engine.ExecuteCommand, "disconnect") end
				end
				return
			else
				post.end_seen_at = nil
			end
		else
			post.end_seen_at = nil
		end
	else
		reset_post()
	end

	local selecting = state == STATE_HERO_SELECTION or state == STATE_STRATEGY
	if selecting and not was_selecting then
		gc.known, gc.saved, gc.pending = false, false, nil
		pick.tried, pick.current, pick.since, pick.done, pick.ready_sent, pick.ready_at, pick.ready_tries = {}, nil, 0, false, false, 0, 0
		pick.sel_at, pick.select_started, pick.rot_order, pick.last_order = t, t, nil, nil
		tickets.account = nil
		pool_status(nil)
		local m = pick_mode()
		if ui.auto_pick:Get() and m >= 4 and m <= 6 then pcall(ACH.request_gc_sync) end
		pick.last_state = state
	elseif selecting and pick.last_state ~= state then
		pick.last_state = state
		pick.ready_sent, pick.ready_at, pick.ready_tries = false, 0, 0
	end
	was_selecting = selecting
	if not selecting then
		pool_status(nil)
		return
	end

	if state == STATE_HERO_SELECTION then ticket_request() end
	if ui.apply:Get() or ui.buy_points:Get() or ui.unlock:Get() == 2 or (ACH.diff5_mode() and ACH.mode_diff5_autobuy == true) then
		upgrade_step()
	elseif state == STATE_HERO_SELECTION and ui.auto_pick:Get() and not gc.known and (not gc.pending or t - gc.pending_since > 6) and t - gc.asked_at > 8 then
		ask_event_points()
	end
	if state == STATE_HERO_SELECTION and ui.auto_pick:Get() and (gc.known or t - gc.asked_at > 4) then
		try_pick()
	end
	if ui.ready:Get() and selected_hero_id() > 0 then
		local upgrades_busy = protobuf ~= nil and ((ui.apply:Get() and not gc.saved and gc.level > 0 and t - gc.asked_at < 12 and t - (pick.sel_at or 0) < 20) or (gc.pending ~= nil and t - gc.pending_since <= 6))
		if not upgrades_busy then
			if not pick.ready_sent then
				pick.ready_sent = true
				pick.ready_at = t
				pick.ready_tries = 1
				Log.Write("[DCAutoplay] Герой выбран — жмём Ready Up (skip_into_game + UI).")
				send_ready()
			elseif (pick.ready_tries or 0) < 8 and t - (pick.ready_at or 0) >= 3.0 then
				pick.ready_at = t
				pick.ready_tries = (pick.ready_tries or 0) + 1
				send_ready()
			end
		end
	end
end

function autoplay.OnGameEnd()
	local_result(nil, true)
	reset_post()
	post.match_id = nil
	post.frame_next = nil
	was_selecting = false
end

ui.apply_now:SetCallback(function()
	gc.known, gc.saved, gc.pending = false, false, nil
	manual = true
	ask_event_points()
end)

return autoplay
end)()}

