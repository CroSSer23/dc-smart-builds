function tg.OnGCMessage(msg)
	if not msg then return true end
	local mt = msg.msg_type
	if mt then gc_party.msg_counts[mt] = (gc_party.msg_counts[mt] or 0) + 1 end

	if msg.binary_buffer_send then
		if mt and mt >= 4500 and mt <= 4525 and ((ui.party_on and ui.party_on:Get()) or auth.remote_search) then
			Log.Write(string.format("[DC-Party] GC SEND mt=%d size=%s", mt, tostring(msg.size)))
		end
		if protobuf and protobuf.decodeToJSON then
			local send_proto = (mt == 7033 and "CMsgStartFindingMatch")
				or (mt == 4501 and "CMsgInviteToParty")
				or (mt == 4503 and "CMsgPartyInviteResponse")
				or (mt == 4006 and "CMsgClientHello")
			if send_proto then
				local ok_s, js_s = pcall(protobuf.decodeToJSON, send_proto, msg.binary_buffer_send, msg.size)
				if ok_s and type(js_s) == "string" then
					local field = mt == 4006 and "version" or "client_version"
					local cv = tonumber(js_s:match('"' .. field .. '"%s*:%s*"?(%d+)'))
					if not gc_party.sending_versioned and cv and cv >= MIN_CLIENT_VERSION and cv <= 99999 then
						gc_party.observed_version = math.max(gc_party.observed_version or 0, cv)
						if gc_party.client_version ~= cv then
							gc_party.client_version = cv
							pcall(Config.WriteInt, CFG, "client_version", cv)
						end
					end

					if mt == 7033 and gc_party.is_auto_party_active and gc_party.is_auto_party_active() then
						local tbl_s = j_decode(js_s)
						local bad_s, bad_desc = gc_party.check_search_mode(tbl_s, false)
						if bad_s then
							Log.Write(string.format("[DC-Party] БЛОК исходящего поиска НЕ ивента (%s)!", tostring(bad_desc)))
							return false
						end
						access.queue = {diff = (ui.diff:Get() or 4) + 1, pid = gc_party.party_id, at = os.clock()}
					end
				end
			end
		end
	end
	if msg.binary_buffer_recv and protobuf and protobuf.decodeToJSON then
		if mt == 21 or mt == 22 or mt == 23 or mt == 24 or mt == 25 or mt == 26 then
			local proto_name = (mt == 24 and "CMsgSOCacheSubscribed")
				or (mt == 25 and "CMsgSOCacheUnsubscribed")
				or (mt == 26 and "CMsgSOMultipleObjects")
				or "CMsgSOSingleObject"
			local ok, js = pcall(protobuf.decodeToJSON, proto_name, msg.binary_buffer_recv, msg.size)
			if ok and type(js) == "string" then
				local tbl = j_decode(js)
				if tbl then
					if mt == 24 and type(tbl.objects) == "table" then
						for _, obj in ipairs(tbl.objects) do
							decode_so_object(obj.type_id, obj.object_data, false)
						end
					elseif mt == 25 then
						local otype = tonumber(tbl.owner_soid and tbl.owner_soid.type)
						local oid = tostring(tbl.owner_soid and tbl.owner_soid.id or "")
						if otype == 2 then
							if oid == "" or not gc_party.party_id or oid == tostring(gc_party.party_id) then
								gc_party.party_id, gc_party.leader_id, gc_party.state, gc_party.members = nil, nil, nil, {}
								gc_party.roster, gc_party.roster_pending = nil, nil
								gc_party.queue_fail = nil
								invalidate_party_sync()
								gc_party.last_logged_sig = nil
								Log.Write(string.format("[DC-Party] GC Party отписка (SO Unsubscribed type=2 id=%s)", oid))
							else
								Log.Write(string.format("[DC-Party] GC Party отписка проигнорирована (старый id=%s != cur=%s)", oid, tostring(gc_party.party_id)))
							end
						elseif otype == 4 then
							gc_party.invites = {}
						end
					elseif mt == 26 then
						for _, obj in ipairs(tbl.objects_added or {}) do decode_so_object(obj.type_id, obj.object_data, false) end
						for _, obj in ipairs(tbl.objects_modified or {}) do decode_so_object(obj.type_id, obj.object_data, false) end
						for _, obj in ipairs(tbl.objects_removed or {}) do decode_so_object(obj.type_id, obj.object_data, true, tbl.owner_soid) end
					elseif mt == 21 or mt == 22 then
						decode_so_object(tbl.type_id, tbl.object_data, false)
					elseif mt == 23 then
						decode_so_object(tbl.type_id, tbl.object_data, true, tbl.owner_soid)
					end
				end
			end
		elseif mt == 8055 then
			local ok, js = pcall(protobuf.decodeToJSON, "CMsgStartFindingMatchResult", msg.binary_buffer_recv, msg.size)
			if ok and type(js) == "string" then
				local tbl = j_decode(js)
				if tbl and gc_party.parse_queue_result then
					gc_party.parse_queue_result(tbl)
				end
			end
		elseif mt == 4502 then
			local ok, js = pcall(protobuf.decodeToJSON, "CMsgInvitationCreated", msg.binary_buffer_recv, msg.size)
			if ok and type(js) == "string" then
				local tbl = j_decode(js)
				if tbl then
					Log.Write(string.format("[DC-Party] GC подтвердил инвайт (4502): group_id=%s steam_id=%s",
						tostring(tbl.group_id or ""), tostring(tbl.steam_id or "")))
					gc_party.invitation_created(tbl)
				end
			end
		elseif mt and mt >= 4500 and mt <= 4525 and ((ui.party_on and ui.party_on:Get()) or auth.remote_search) then
			Log.Write(string.format("[DC-Party] GC RECV mt=%d size=%s", mt, tostring(msg.size)))
		end
	end
	return true
end

function tg.OnEntityHurt(data)
	if not match.want_hurt then return end
	if not (data and data.damage and data.damage > 0) then return end
	local hero = match.local_hero
	if not hero then return end

	if data.target and Entity.IsEntity(data.target) then
		if data.target == hero then
			record_incoming_hurt(data)
			if match.boss_cur then
				match.boss_cur.hurt_events = (match.boss_cur.hurt_events or 0) + 1
				match.boss_cur.dmg_taken = (match.boss_cur.dmg_taken or 0) + data.damage
			end
			return
		end
		local ok_st, same = pcall(Entity.IsSameTeam, hero, data.target)
		if ok_st and same and match.stage ~= "bonus_player_battle" then return end
	end
	if not data.source then return end
	local src = data.source
	local mine = (src == hero)
	if not mine and Entity.IsEntity(src) then

		local cur = src
		for _ = 1, 3 do
			local ok_o, owner = pcall(Entity.GetOwner, cur)
			if not (ok_o and owner and Entity.IsEntity(owner)) then break end
			if owner == hero then mine = true; break end
			cur = owner
		end
	end
	if mine then
		match.hurt_dmg = (match.hurt_dmg or 0) + data.damage
		local bc,target=match.boss_cur,data.target
		if not bc then return end
		bc.hurt_events=(bc.hurt_events or 0)+1
		bc.encounter_dmg=(bc.encounter_dmg or 0)+data.damage
		if not (target and Entity.IsEntity(target) and Entity.IsNPC(target)) then return end
		local ok,name=pcall(NPC.GetUnitName,target)
		if not ok or not name or name=="" then return end
		if name~=bc.raw_name and not (shared.is_stage_boss and shared.is_stage_boss(target,name)) then
			bc.add_dmg=(bc.add_dmg or 0)+data.damage
			return
		end
		if name~=bc.raw_name then bc.coboss=name:gsub("^npc_dota_", ""):gsub("^dark_carnival_", "") end
		bc.dmg_dealt=(bc.dmg_dealt or 0)+data.damage
		if src~=hero or data.ability then return end
		local valid,gt=pcall(GameRules.GetGameTime)
		if not valid or type(gt)~="number" then return end
		bc.last_hit_gt,bc.hits=gt,(bc.hits or 0)+1

		local resume=shared.dodge_resume_at
		if resume and resume~=bc.last_resume and shared.last_attack_t and shared.last_attack_t>=resume
			and shared.last_attack_t<=gt and gt>=resume and gt-resume<=5 then
			bc.last_resume=resume
			bc.resume_count=(bc.resume_count or 0)+1
			bc.resume_total=(bc.resume_total or 0)+(gt-resume)
		end
	end
end

function tg.OnUpdate()
	local t = os.clock()
	if match.active and match.local_hero then
		boss_stats_tick(match.local_hero, t)
	end
	if t < match.next_snap then return end
	match.next_snap = t + 0.5
	if not (Engine and Engine.IsInGame and Engine.IsInGame() and Engine.GetLevelNameShort() == "camp") then
		match.want_hurt = false
		match.local_hero = nil
		return
	end
	if not match.active then match.lobby_outcome, match.lobby_outcome_mid = nil, "" end
	match.active = true

	local ok_st, st = pcall(GameRules.GetGameState)
	if ok_st and st == STATE_IN_PROGRESS then
		local ok_gt, gt = pcall(GameRules.GetGameTime)
		if not match.saw_in_progress then
			match.saw_in_progress = true
			match.start_wall = t
			if ok_gt and type(gt) == "number" then match.start_gt = gt end
		elseif ok_gt and type(gt) == "number" and match.start_gt and gt > match.start_gt then
			local pt = gt - match.start_gt
			if pt > (match.max_play_time or 0) then match.max_play_time = pt end
		end
	end
	local dt_now = read_dota_duration()
	if dt_now > (match.max_dota_time or 0) then match.max_dota_time = dt_now end
	if match.match_id == 0 and GameRules and GameRules.GetMatchID then
		local ok_m, mid = pcall(GameRules.GetMatchID)
		if ok_m and mid and mid ~= 0 then match.match_id = mid end
	end
	if (match.diff == 0 or not match.diff_hud) and STATS and STATS.read_difficulty then
		local d_val = tonumber(STATS.read_difficulty()) or 0
		if d_val > 0 then
			match.diff = d_val
			if STATS._diff_from_hud then match.diff_hud = true end
		end
	end
	if shared.run_stage and shared.run_stage ~= "" then
		match.stage = shared.run_stage
	end

	local hero = Heroes.GetLocal()
	if hero and Entity.IsEntity(hero) then
		match.local_hero = hero
		match.want_hurt = true
		local ok_hn, hname = pcall(NPC.GetUnitName, hero)
		if ok_hn and type(hname) == "string" and hname ~= "" then match.hero = hname end
		local alive_now = Entity.IsAlive(hero) == true
		if match.was_alive == true and not alive_now then
			local stg = tostring(match.stage or ""):lower()
			if not stg:find("^bonus_") then
				match.real_deaths = (match.real_deaths or 0) + 1
				capture_death_diag(hero)
			end
		end
		match.was_alive = alive_now
		if t >= (match.next_aura_scan or 0) then
			match.next_aura_scan = t + 5.0
			scan_team_auras(hero)
		end
	else
		match.local_hero = nil
		match.want_hurt = false
	end

	local lp = Players and Players.GetLocal and Players.GetLocal() or nil
	if lp then
		if Player.GetTeamPlayer then
			local ok_tp, tp = pcall(Player.GetTeamPlayer, lp)
			if ok_tp and type(tp) == "table" then
				if type(tp.hero_damage) == "number" and tp.hero_damage > match.tp_dmg then match.tp_dmg = tp.hero_damage end
				if type(tp.healing) == "number" and tp.healing > match.healing then match.healing = tp.healing end
				if type(tp.networth) == "number" and tp.networth > match.networth then match.networth = tp.networth end
				if type(tp.lasthit_count) == "number" and tp.lasthit_count > (match.lasthits or 0) then match.lasthits = tp.lasthit_count end
			end
		end
		if Player.GetTeamData then
			local ok_td, td = pcall(Player.GetTeamData, lp)
			if ok_td and type(td) == "table" then
				match.kills = td.kills or match.kills
				match.deaths = td.deaths or match.deaths
				match.assists = td.assists or match.assists
			end
		end
	end

	if #match.teammates == 0 and Players and Players.GetAll and Player.GetPlayerData then
		local ok_all, plist = pcall(Players.GetAll)
		if ok_all and type(plist) == "table" then
			local mates = {}
			for _, p in ipairs(plist) do
				if p ~= lp then
					local ok_pd, pd = pcall(Player.GetPlayerData, p)
					if ok_pd and type(pd) == "table" and pd.PlayerName and pd.PlayerName ~= "" then
						mates[#mates + 1] = pd.PlayerName
					end
				end
			end
			if #mates > 0 then match.teammates = mates end
		end
	end
end

function tg.resolve_result(safe, pg, mid, cleared, captured, lobby)
	if safe then return "safe_leave" end
	if pg.dc_result and pg.pg_mid and pg.pg_mid == tostring(mid) and tonumber(mid) ~= 0 then
		return pg.dc_result
	end
	if cleared then return "win" end
	return lobby or captured or pg.dc_result or pg.outcome or "unknown"
end

