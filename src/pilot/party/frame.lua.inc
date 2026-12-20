function tg.OnFrame()
	local t = os.clock()
	shared.tg_party_on = gc_party.search_active() and ui.manage_aq:Get() == true
	if not ui.network:Get() or not ui.log_matches:Get() then
		match.pending_post = nil
		return
	end

	if match.pending_post then
		local pp = match.pending_post
		if t >= (pp.next_scan or 0) then
			pp.next_scan = t + 0.85
			local _, _, pname = get_steam_info()
			local exp_diff = (pp.snap.diff_hud and tonumber(pp.snap.diff) or 0)
			local exp_dur = math.max(pp.snap.max_play_time or 0, pp.snap.max_dota_time or 0)
			local pg = read_post_game_ui(pp.snap.hero, pname, pp.snap.match_id, exp_diff, exp_dur)
			local exact_mid = (pp.snap.match_id and pp.snap.match_id ~= 0 and pg.pg_mid == tostring(pp.snap.match_id))
			local fresh_ok = exact_mid or (t >= (pp.min_accept_t or 0))
			local got_good = fresh_ok and (
				(pg.has_col and (pg.has_dmg or pg.has_kills or pg.has_gold))
				or (exact_mid and pg.has_dc_pg and pg.outcome ~= nil and pg.dur > 0)
			)
			if (got_good and (pg.outcome or pp.snap.in_game_outcome or pp.final_boss_killed or pp.safe_leave)) or t >= pp.deadline then
				local lob_o = nil
				if match.lobby_outcome then
					local pmid = tostring(pp.snap.match_id or "")
					if pmid == "" or pmid == "0" or match.lobby_outcome_mid == "" or match.lobby_outcome_mid == pmid then
						lob_o = match.lobby_outcome
					end
				end
				local outcome = tg.resolve_result(pp.safe_leave, pg, pp.snap.match_id,
					pp.final_boss_killed, pp.snap.in_game_outcome, lob_o)
				match.pending_post = nil
				send_match_log(outcome, pg, pp.snap)
			end
		end
		return
	end
	if match.logged or not match.saw_in_progress then return end
	if t < match.next_post_scan then return end
	match.next_post_scan = t + 0.85
	if not ui.log_matches:Get() or get_tg_key() == "" or get_base_url() == "" then return end
	if not (Engine and Engine.IsInGame and Engine.IsInGame() and Engine.GetLevelNameShort() == "camp") then return end

	local ok_st, st = pcall(GameRules.GetGameState)
	local state = ok_st and st or 0
	local ok_et, et = pcall(GameRules.GetGameEndTime)
	local end_t = ok_et and tonumber(et) or 0
	if state == STATE_POST_GAME or (end_t > 1 and state ~= STATE_IN_PROGRESS) then
		match.post_seen_at = match.post_seen_at or t
		match.was_post_game = true

		local eng_o = read_engine_outcome(true)
		if eng_o then match.in_game_outcome = eng_o end
		local _, _, pname = get_steam_info()
		local exp_diff = (match.diff_hud and tonumber(match.diff) or 0)
		local exp_dur = math.max(match.max_play_time or 0, match.max_dota_time or 0)
		local pg = read_post_game_ui(match.hero, pname, match.match_id, exp_diff, exp_dur)
		if pg.dc_result and pg.pg_mid == tostring(match.match_id) then match.in_game_outcome = pg.dc_result end
		local waited = t - match.post_seen_at

		local outcome = tg.resolve_result(shared.tg_safe_leave, pg, match.match_id,
			shared.match_final_clear or shared.final_boss_killed, match.in_game_outcome, match.lobby_outcome)
		if outcome ~= "unknown" and ((pg.has_col and pg.dmg > 0) or waited >= 45.0) then
			send_match_log(outcome, pg)
		end
	else
		match.post_seen_at = nil
	end
end

function gc_party.live_status(tag,action,server_size,target,stopped)
	local live=read_party_snapshot()
	if not stopped then
		if live.state=="FINDING_MATCH" then
			tag=language_code=="ru" and "Dota ищет матч" or "Dota is finding a match"
		elseif live.size<target and (action=="accept_invite"
			or (action=="wait_in_pool" and gc_party.waiting_for_invite(os.clock()))) then
			tag=language_code=="ru" and "Ждём приглашение Dota" or "Waiting for Dota invite"
		elseif live.size<target and (server_size>=target or action=="ready_to_queue" or action=="ready") then
			tag=language_code=="ru" and "Ждём входа игроков" or "Waiting for players to join"
		end
	end
	return string.format(S.party_fmt,live.size,target,tag)
end

local key_poll_t = 0
local was_in_game = false
function tg.OnUpdateEx()
	local t = os.clock()
	if not ui.network:Get() or ui.server_pending then
		gc_party.tick_auto_accept_restore(t)
		return
	end
	if not init_verified then
		init_verified = true
		if trim(ui.key:Get()) ~= "" then verify_key(true) end
	end
	if key_debounce_t > 0 then
		if t >= key_debounce_t then
			key_debounce_t = 0
			verify_key(false)
		end
	elseif auth.retry_at and t >= auth.retry_at then
		verify_key(true)
	elseif t >= key_poll_t then
		key_poll_t = t + 1.0
		if get_tg_key() ~= auth.last_key or (auth.account and auth.account ~= get_steam_info()) then
			reset_connection()
			init_verified = true
			verify_key(false)
		end
	end
	if auth.force_sync then auth.force_sync, next_sync_t = nil, 0 end

	if gc_party.tick_auto_accept_restore then gc_party.tick_auto_accept_restore(t) end
	if gc_party.pending_wrong_action then
		local pwa = gc_party.pending_wrong_action
		gc_party.pending_wrong_action = nil
		if gc_party.is_auto_party_active and gc_party.is_auto_party_active() then
			gc_party.handle_wrong_queue(pwa.mode, pwa.leader, pwa.from_lobby)
		end
	end
	if gc_party.scan_dashboard_wrong_queue then gc_party.scan_dashboard_wrong_queue(t) end

	if gc_party.pending_decline_pid then
		local dpid = gc_party.pending_decline_pid
		gc_party.pending_decline_pid = nil
		if Engine and Engine.IsInGame and Engine.IsInGame() == true and gc_party.search_active() then
			gc_party.decline_invite(dpid)
		end
	end

	if gc_party.pending_in_game_culprits then
		local ig_c = gc_party.pending_in_game_culprits
		gc_party.pending_in_game_culprits = nil
		local in_g_c = Engine and Engine.IsInGame and Engine.IsInGame() == true
		if not in_g_c and gc_party.is_auto_party_active() then
			local my_sid_c = get_steam_info()
			local am_ldr = gc_party.leader_id ~= nil and gc_party.leader_id ~= "" and tostring(gc_party.leader_id) == my_sid_c
			if am_ldr then
				for _, cid in ipairs(ig_c) do
					if tostring(cid) ~= my_sid_c then
						gc_party.kick_member(cid, "gc8055_in_game")
						gc_party.avoid_peers[tostring(cid)] = os.clock() + 90.0
					end
				end
			else
				for _, cid in ipairs(ig_c) do
					if tostring(cid) ~= my_sid_c then
						gc_party.avoid_peers[tostring(cid)] = os.clock() + 90.0
					end
				end
				leave_party()
			end
		end
	end
	local in_game = Engine and Engine.IsInGame and Engine.IsInGame() == true

	if was_in_game ~= in_game then
		invalidate_party_sync()
		next_sync_t = 0
		if in_game then
			gc_party.clear_expected()
		end
	end
	was_in_game = in_game
	if in_game then
		if access.queue or access.report or next(access.limits) or next(access.rejected) then
			access.limits, access.rejected, access.queue, access.next_refresh = {}, {}, nil, 0
			access.report, access.badge_at = nil, nil
		end
	elseif access.dirty or t >= next_sync_t or gc_party.force_sync or
		(not access.report and gc_party.is_auto_party_active() and t >= (access.badge_at or 0)) then
		check_party_access(t)
		update_search_settings(selected_difficulty(), get_target_size())
		if aq_state.last_set and gc_party.is_auto_party_active() and gc_party.state ~= "IN_MATCH"
			and (gc_party.roster_pending or #gc_party.members ~= get_target_size() or gc_party.leader_id ~= get_steam_info())
			and (gc_party.roster or gc_party.force_sync) then
			apply_auto_queue(false, nil, "изменился состав группы")
		end
	end
	tick_outgoing_invites(t, in_game)
	if auth.want_accept_from and not gc_party.waiting_for_invite(t) then
		if not in_game and #gc_party.members < 2 and t > (auth.want_accept_until or 0) then
			Log.Write("[DC-Party] Нет входа за 12 с, обновляем состав")
			invalidate_party_sync()
		end
		gc_party.clear_expected()
	end
	if gc_party.pending_accept_pid and (gc_party.pending_accept_pid ~= act_cd.accept_pid or t >= act_cd.accept) then
		accept_party_invite()
	end

	if gc_party.force_sync then
		gc_party.force_sync = nil
		next_sync_t = 0
	end
	if t < next_sync_t or key_debounce_t > 0 or not auth.verified then return end
	local active_search = gc_party.search_active()
	local in_party_now = #gc_party.members >= 2
	next_sync_t = t + (in_game and (active_search and (in_party_now and 18.0 or 45.0) or 90.0) or (active_search and 6.0 or 45.0))

	local key = get_tg_key()
	if key == "" or get_base_url() == "" or auth.account ~= get_steam_info() then return end

	local sid, aid, pname = get_steam_info()
	if sid == "" then return end

	local snap = read_party_snapshot()
	local aq_on = false
	local aqw = get_aq_widget()
	if aqw then
		local ok_aq, v = pcall(aqw.Get, aqw)
		if ok_aq then aq_on = (v == true) end
	end

	local cur_diff = selected_difficulty()
	local report = not in_game and active_search and access.report or nil
	if report and report.steam_id ~= sid then report = nil end
	local cur_tsz = get_target_size()
	local ui_ov = auth.ui_override
	auth.ui_override = false

	local avoid_list = gc_party.get_avoid_list and gc_party.get_avoid_list() or {}
	local now_u = os.time()
	local mm_ban_until = (gc_party.self_mm_ban_until and gc_party.self_mm_ban_until > now_u) and gc_party.self_mm_ban_until or nil
	local qf_payload = nil
	if gc_party.queue_fail then
		if (t - (gc_party.queue_fail.ts or 0)) <= 90.0 then
			qf_payload = {
				result = gc_party.queue_fail.result,
				error_token = gc_party.queue_fail.error_token,
				debug_message = gc_party.queue_fail.debug_message,
				culprits = gc_party.queue_fail.culprits,
				metadata = gc_party.queue_fail.metadata,
				in_game_blocker = gc_party.queue_fail.in_game_blocker == true,
				party_id = gc_party.queue_fail.party_id,
				leader_id = gc_party.queue_fail.leader_id,
				age_sec = math.max(0, math.floor(t - (gc_party.queue_fail.ts or t))),
			}
		else
			gc_party.queue_fail = nil
		end
	end
	gc_party.sync_seq = (gc_party.sync_seq or 0) + 1
	local seq, revision = gc_party.sync_seq, gc_party.revision
	post_json("/api/party/sync", {
		key = key,
		steam_id = sid,
		account_id = aid,
		persona_name = pname,
		in_game = in_game,
		ui_state = in_game and "in_game" or "menu",
		want_search = ui.party_on:Get() == true and not auth.remote_stopped,
		ui_override = ui_ov,
		difficulty = cur_diff,
		difficulty_access = report,
		target_size = cur_tsz,
		auto_queue_on = aq_on,
		avoid_steam_ids = (#avoid_list > 0) and avoid_list or nil,
		mm_ban_until = mm_ban_until,
		queue_fail = qf_payload,
		party = snap,
		hero = match.hero,
	}, function(ok, resp)
		if not (ok and type(resp) == "table") then return end
		if revision ~= gc_party.revision or seq <= (gc_party.applied_seq or 0)
			or os.clock() - t >= 15 or key ~= get_tg_key() then return end
		gc_party.applied_seq = seq
		if sid ~= get_steam_info() or cur_tsz ~= get_target_size() or cur_diff ~= selected_difficulty()
			or (tonumber(resp.difficulty) or cur_diff) ~= cur_diff or (not in_game and active_search and report ~= access.report) then
			next_sync_t = 0
			return
		end
		if resp.remote_leave_seq and resp.remote_leave_seq > act_cd.last_leave_seq then
			if act_cd.last_leave_seq > 0 then
				leave_party()
			end
			act_cd.last_leave_seq = resp.remote_leave_seq
		end
		local psz = tonumber(resp.party_size) or snap.size or 1
		local tsz = tonumber(resp.target_size) or cur_tsz
		local pool_same = tonumber(resp.pool_same_diff) or tonumber(resp.pool_searching) or 0
		local raw_act = tostring(resp.action or "OK")
		local tag = raw_act
		if resp.remote_search == 0 and ui.party_on:Get() then
			tag = S.ptags.tg_stop
		elseif raw_act == "difficulty_unverified" then
			tag = string.format(language_code == "ru" and "D%d не подтверждена. Откройте значок сложности в Dota"
				or "D%d unconfirmed. Open the difficulty badge in Dota", cur_diff)
		elseif raw_act == "search" or raw_act == "searching" or raw_act == "wait_in_pool" then
			tag = string.format(S.queue_fmt, S.ptags.search, pool_same, tonumber(resp.difficulty) or cur_diff)
		elseif raw_act == "wait_more" then
			tag = string.format(S.more_fmt, S.ptags.more, math.max(1, tsz - psz))
		elseif raw_act == "idle" then tag = S.ptags.idle
		elseif raw_act == "invite_members" then tag = S.ptags.invite
		elseif raw_act == "accept_invite" then tag = S.ptags.accept
		elseif raw_act == "wait_party_leader" then tag = S.ptags.wait
		elseif raw_act == "leave_party" then tag = S.ptags.leave
		elseif raw_act == "kick_members" then tag = S.ptags.kick or S.ptags.leave
		elseif raw_act == "mm_banned" then tag = S.ptags.mm_banned
		elseif raw_act == "ready" or raw_act == "ready_to_queue" then tag = S.ptags.ready end
		if not ui.party_on:Get() and resp.remote_search ~= 1 and raw_act == "idle" then
			auth.party_txt = nil
		else
			auth.party_txt = gc_party.live_status(tag, raw_act, psz, cur_tsz, resp.remote_search == 0)
		end

		if resp.remote_search == 0 or resp.remote_search == 1 then
			auth.remote_search = resp.remote_search == 1
			auth.remote_stopped = resp.remote_search == 0
		end
		local party_active = gc_party.search_active()
		render_status()
		if auth.was_party_active and not party_active then
			reset_party_search()
			gc_party.tick_auto_accept_restore(math.huge)
			shared.tg_party_on = false
			invalidate_party_sync()
			apply_auto_queue(false, nil, resp.remote_search == 0 and "стоп из ТГ" or "авто-поиск пати выключен")
		end
		auth.was_party_active = party_active
		if not in_game and party_active then
			local now_t = os.clock()
			if raw_act == "invite_members" or raw_act == "accept_invite" or raw_act == "wait_more" or raw_act == "leave_party" or raw_act == "kick_members" then
				next_sync_t = math.min(next_sync_t, now_t + 2.5)
			elseif raw_act == "ready_to_queue" or raw_act == "wait_party_leader" or (raw_act == "wait_in_pool" and pool_same <= 1) then
				next_sync_t = math.max(next_sync_t, now_t + 8.0)
			end
		end
		local n_tgt = (type(resp.targets) == "table") and #resp.targets or 0
		local sync_sig = string.format("%s|%d/%d|t=%d|from=%s|act=%s", raw_act, psz, tsz, n_tgt, tostring(resp.from_steam_id or ""), tostring(party_active))
		if party_active and sync_sig ~= auth.last_sync_sig then
			auth.last_sync_sig = sync_sig
			Log.Write(string.format("[DC-Party] Sync: action=%s party=%d/%d diff=%d targets=%d%s",
				raw_act, psz, tsz, tonumber(resp.difficulty) or cur_diff, n_tgt,
				resp.from_steam_id and (" from=" .. tostring(resp.from_steam_id)) or ""))
		end
		if not in_game and party_active then
			if (Engine and Engine.IsInGame and Engine.IsInGame()) or check_party_access(os.clock())
				or cur_diff ~= selected_difficulty() then
				gc_party.clear_expected()
				return
			end
			gc_party.invite_action(raw_act, resp, os.clock())
			if gc_party.waiting_for_invite(os.clock()) then
				next_sync_t = math.min(next_sync_t, os.clock() + 2.5)
			end
			if resp.manage_auto_queue then
				if resp.auto_queue == true then
					local live = read_party_snapshot()
					if gc_party.roster_pending or not live.is_leader or live.size ~= cur_tsz or tsz ~= cur_tsz or raw_act == "accept_invite" then
						apply_auto_queue(false, nil, "состав не готов")
						next_sync_t = math.min(next_sync_t, os.clock() + 2.5)
						return
					end
				end
				apply_auto_queue(resp.auto_queue == true, tonumber(resp.difficulty) or cur_diff)
			end

			if type(resp.kick_steam_ids) == "table" and #resp.kick_steam_ids > 0 then
				for _, ksid in ipairs(resp.kick_steam_ids) do
					if ksid and tostring(ksid) ~= "" then
						gc_party.kick_member(ksid, "hub_in_game_kick")
					end
				end
			end
			if raw_act == "leave_party" then
				leave_party()
			elseif raw_act == "invite_members" and type(resp.targets) == "table" then
				for _, tgt in ipairs(resp.targets) do
					if tgt.steam_id then
						send_party_invite(tgt.steam_id)
					end
				end
			end
		elseif in_game and party_active and raw_act == "leave_party" and resp.in_game_leave == true then

			gc_party.clear_expected()
			leave_party()
			next_sync_t = math.min(next_sync_t, os.clock() + 5.0)
		else
			gc_party.clear_expected()
		end
	end, "dc_party_sync")
end

function tg.OnGameEnd()
	dash_cache = {}
	if match.boss_cur then
		finalize_boss_stats(shared.stage_boss_killed == true or shared.final_boss_killed == true, true)
	end
	if match.saw_in_progress and not match.logged and ui.log_matches:Get() and get_tg_key() ~= "" and get_base_url() ~= "" then
		local ig_out = match.in_game_outcome or match.lobby_outcome

		local snap = {
			match_id = match.match_id,
			start_gt = match.start_gt,
			start_wall = match.start_wall,
			end_wall = os.clock(),
			max_dota_time = match.max_dota_time,
			max_play_time = match.max_play_time,
			hero = match.hero,
			diff = match.diff,
			diff_hud = match.diff_hud,
			stage = match.stage,
			in_game_outcome = ig_out,
			death_stage = match.death_stage,
			death_cause = match.death_cause,
			unused_saves = match.unused_saves,
			death_log = match.death_log,
			team_auras = match.team_auras,
			boss_stats = match.boss_stats,
			hurt_dmg = match.hurt_dmg,
			tp_dmg = match.tp_dmg,
			healing = match.healing,
			kills = match.kills,
			lasthits = match.lasthits,
			deaths = match.deaths,
			real_deaths = match.real_deaths,
			assists = match.assists,
			networth = match.networth,
			teammates = match.teammates,
		}
		match.pending_post = {
			snap = snap,
			safe_leave = shared.tg_safe_leave == true,
			final_boss_killed = shared.match_final_clear == true or shared.final_boss_killed == true,
			min_accept_t = os.clock() + 1.8,
			deadline = os.clock() + 24.0,
			next_scan = os.clock() + 0.55,
		}
	end
	reset_match()
	next_sync_t = 0
	if gc_party.search_active() and ui.manage_aq:Get() then
		apply_auto_queue(false)
	end
end

return tg
end)()}
