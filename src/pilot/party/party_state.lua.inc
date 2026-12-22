local function parse_gc_party_json(tbl)
	if type(tbl) ~= "table" then return end
	if tbl.party_id or tbl.leader_id or type(tbl.member_ids) == "table" or type(tbl.members) == "table" then
		local prev_pid = gc_party.party_id
		if tbl.party_id and prev_pid ~= tostring(tbl.party_id) then
			gc_party.leader_id, gc_party.members, gc_party.roster = nil, {}, nil
			gc_party.roster_pending = true
			gc_party.clear_expected()
			access.queue, access.rejected = nil, {}
			invalidate_party_sync()
		end
		if tbl.party_id then gc_party.party_id = tostring(tbl.party_id) end
		if tbl.leader_id then gc_party.leader_id = tostring(tbl.leader_id) end
		local previous_state = gc_party.state
		gc_party.state = gc_party.normalize_party_state(tbl.state)
		if previous_state ~= gc_party.state then invalidate_party_sync() end
		if gc_party.state == "IN_MATCH" or gc_party.state == "FINDING_MATCH" then gc_party.clear_expected() end
		if gc_party.state == "FINDING_MATCH" or gc_party.state == "IN_MATCH" or (prev_pid and gc_party.party_id and prev_pid ~= gc_party.party_id) then
			gc_party.queue_fail = nil
		end
		local my_sid, _, my_name = get_steam_info()
		account_access(my_sid)
		local list = {}

		local limits = {}

		if type(tbl.member_ids) == "table" and #tbl.member_ids > 0 then
			local aligned = type(tbl.members) == "table" and #tbl.members == #tbl.member_ids
			for i, raw_sid in ipairs(tbl.member_ids) do
				local sid = tostring(raw_sid or "")
				if sid ~= "" and sid ~= "0" then
					local details = aligned and tbl.members[i]
					if type(details) == "table" and tostring(details.steam_id or details.member_id or sid) == sid then
						local limit = carnival_limit(details)
						if limit then limits[sid] = limit end
					end
					list[#list + 1] = {
						steam_id = sid,
						name = (sid == my_sid and my_name ~= "") and my_name or sid,
						is_leader = (sid == tostring(gc_party.leader_id or "")),
					}
				end
			end
		elseif type(tbl.members) == "table" then
			for _, m in ipairs(tbl.members) do
				local sid = type(m) == "table" and (m.steam_id or m.member_id) or nil
				if sid then
					local s = tostring(sid)
					local limit = carnival_limit(m)
					if limit then limits[s] = limit end
					list[#list + 1] = {
						steam_id = s,
						name = tostring(m.name or ((s == my_sid and my_name ~= "") and my_name or s)),
						is_leader = (s == tostring(gc_party.leader_id or "")),
					}
				end
			end
		end
		if #list > 0 then
			gc_party.roster_pending = nil
			observe_personal_level(my_sid, limits[my_sid], "party_event")
			limits[my_sid] = access.limits[my_sid]
			local prev_n = #gc_party.members
			local ids = {tostring(gc_party.party_id), tostring(gc_party.leader_id)}
			for _, m in ipairs(list) do ids[#ids + 1] = m.steam_id end
			local roster = table.concat(ids, ":")
			if gc_party.roster ~= roster then
				gc_party.roster = roster
				invalidate_party_sync()
			end
			gc_party.members = list
			local present = {[my_sid] = true}
			for _, m in ipairs(list) do present[m.steam_id] = true end
			access.limits = limits
			for sid in pairs(access.rejected) do
				if not present[sid] or prev_pid ~= gc_party.party_id or (limits[sid] and limits[sid] >= access.rejected[sid]) then
					access.rejected[sid] = nil
				end
			end
			access.dirty = true
			if prev_n ~= #list then access.next_refresh = 0 end
			for _, m in ipairs(list) do
				gc_party.outgoing[m.steam_id], gc_party.unconfirmed[m.steam_id] = nil, nil
				if not access.rejected[m.steam_id] then gc_party.skipped[m.steam_id] = nil end
			end
			if gc_party.leader_id and gc_party.leader_id ~= my_sid then gc_party.outgoing, gc_party.unconfirmed = {}, {} end
			if #list >= 2 then
				gc_party.invites = {}
				gc_party.clear_expected()
			end
			local sig = tostring(gc_party.party_id) .. ":" .. tostring(gc_party.leader_id) .. ":" .. tostring(#list) .. ":" .. tostring(gc_party.state)
			if sig ~= gc_party.last_logged_sig then
				gc_party.last_logged_sig = sig
				Log.Write(string.format("[DC-Party] GC Party: id=%s leader=%s members=%d state=%s",
					tostring(gc_party.party_id), tostring(gc_party.leader_id), #list, tostring(gc_party.state or "")))
			end
		end
	end
end

local act_cd = {kicked = {}, declined = {}, accept = 0, accept_pid = "", accept_tries = 0, leave = 0, last_leave_seq = 0, wrong_q = 0, dash_q_scan = 0}

local function parse_gc_invite_json(tbl)
	if type(tbl) ~= "table" then return end

	local pid = tbl.group_id or tbl.party_id
	if pid and tostring(pid) ~= "" and tostring(pid) ~= "0" then
		local spid = tostring(pid)
		local sid = tostring(tbl.sender_id or "")
		local sname = tostring(tbl.sender_name or "")
		local entry = {
			party_id = spid,
			sender_id = sid,
			sender_name = sname,
			invite_gid = tostring(tbl.invite_gid or ""),
			ts = os.clock(),
		}
		local updated = false
		for i, inv in ipairs(gc_party.invites) do
			if inv.party_id == spid then
				if act_cd.accept_pid == spid and inv.invite_gid ~= entry.invite_gid then
					act_cd.accept_pid = ""
				end
				gc_party.invites[i] = entry
				updated = true
				break
			end
		end
		if not updated then
			if act_cd.accept_pid == spid then act_cd.accept_pid = "" end
			gc_party.invites[#gc_party.invites + 1] = entry
		end
		Log.Write(string.format("[DC-Party] Получен GC инвайт: party_id=%s от %s (%s)", spid, sname, sid))

		if Engine and Engine.IsInGame and Engine.IsInGame() == true then
			if gc_party.search_active() then
				gc_party.pending_decline_pid = spid
			end
			return
		end

		if sid ~= "" and gc_party.is_peer_avoided and gc_party.is_peer_avoided(sid) then
			Log.Write(string.format("[DC-Party] Игнорируем инвайт от %s (%s) — в списке избегания (не-ивент поиск)", sname, sid))
			return
		end

		if auth.want_accept_from and os.clock() <= (auth.want_accept_until or 0) then
			if sid == auth.want_accept_from and (not auth.want_accept_party or auth.want_accept_party == spid) then
				gc_party.pending_accept_pid = spid
			end
		end
	end
end

local function decode_proto_b64(proto, b64)
	if type(b64) ~= "string" or b64 == "" or not (protobuf and protobuf.decodeToJSONfromString) then return nil, nil end

	local ok, inner = pcall(protobuf.decodeToJSONfromString, proto, b64)
	if ok and type(inner) == "string" and inner ~= "" then
		local parsed = j_decode(inner)
		if type(parsed) == "table" and next(parsed) ~= nil then
			return parsed, inner
		end
	end

	local raw_bin = (net and net.from_base64) and net.from_base64(b64) or nil
	if type(raw_bin) == "string" and #raw_bin > 0 then
		local ok2, inner2 = pcall(protobuf.decodeToJSONfromString, proto, raw_bin)
		if ok2 and type(inner2) == "string" and inner2 ~= "" then
			local parsed2 = j_decode(inner2)
			if type(parsed2) == "table" and next(parsed2) ~= nil then
				return parsed2, inner2
			end
		end
	end
	return nil, nil
end

local function decode_so_object(type_id, obj_data, is_remove, owner)
	local tid = tonumber(type_id)
	if not tid then return end
	if is_remove then
		if tid == 2003 then
			if gc_party.party_id then
				local removed = type(obj_data) == "table" and obj_data or {obj_data}
				local identified, current = false, false
				for _, b64 in ipairs(removed) do
					local parsed = decode_proto_b64("CSODOTAParty", b64)
					local pid = parsed and tostring(parsed.party_id or "") or ""
					if pid ~= "" and pid ~= "0" then
						identified = true
						if pid == gc_party.party_id then current = true break end
					end
				end
				if not identified and owner and tonumber(owner.type) == 2 and owner.id then
					identified, current = true, tostring(owner.id) == gc_party.party_id
				end
				if not identified then
					gc_party.roster_pending = true
					invalidate_party_sync()
					return
				end
				if not current then return end
			end
			gc_party.party_id, gc_party.leader_id, gc_party.state, gc_party.members = nil, nil, nil, {}
			gc_party.roster, gc_party.roster_pending = nil, nil
			invalidate_party_sync()
			gc_party.queue_fail = nil
			gc_party.last_logged_sig = nil
			Log.Write("[DC-Party] GC Party удалена (SO remove 2003)")
		elseif tid == 2006 then
			local b64_list = (type(obj_data) == "table") and obj_data or (obj_data and {obj_data} or {})
			local identified = false
			for _, b64 in ipairs(b64_list) do
				local parsed = decode_proto_b64("CSODOTAPartyInvite", b64)
				local rpid = parsed and tostring(parsed.group_id or parsed.party_id or "") or ""
				if rpid ~= "" and rpid ~= "0" then
					identified = true
					for i = #gc_party.invites, 1, -1 do
						if gc_party.invites[i].party_id == rpid then
							table.remove(gc_party.invites, i)
						end
					end
				end
			end
			if not identified then
				gc_party.invites = {}
			end
		end
		return
	end
	if tid ~= 2002 and tid ~= 2003 and tid ~= 2004 and tid ~= 2006 then return end
	local proto = (tid == 2002 and "CSODOTAGameAccountClient")
		or (tid == 2003 and "CSODOTAParty")
		or (tid == 2004 and "CSODOTALobby")
		or "CSODOTAPartyInvite"
	local b64_list = (type(obj_data) == "table") and obj_data or {obj_data}
	for _, b64 in ipairs(b64_list) do
		local parsed, inner = decode_proto_b64(proto, b64)
		if parsed then
			if tid == 2002 then
				gc_party.parse_account_client(parsed)
			elseif tid == 2003 then
				gc_party.last_party_json = inner
				parse_gc_party_json(parsed)
				if gc_party.is_auto_party_active and gc_party.is_auto_party_active() then
					local bad_q, bad_desc = gc_party.check_search_mode(parsed, true)
					if bad_q then
						gc_party.pending_wrong_action = {
							mode = bad_desc or "non-Event",
							leader = tostring(parsed.leader_id or gc_party.leader_id or ""),
							from_lobby = false,
						}
					end
				end
			elseif tid == 2004 then
				if gc_party.is_auto_party_active and gc_party.is_auto_party_active() then
					local bad_l, bad_ldesc = gc_party.check_lobby_mode(parsed)
					if bad_l then
						shared.accept_pause_until = os.clock() + 15
						gc_party.pending_wrong_action = {
							mode = bad_ldesc or "non-Event lobby",
							leader = tostring(gc_party.leader_id or ""),
							from_lobby = true,
						}
					end
				end
				local lout, lmid = parse_lobby_outcome(parsed)
				if lmid and lmid ~= "" and lmid ~= "0" and match.match_id == 0 and match.active then
					local mid_n = tonumber(lmid)
					if mid_n and mid_n > 0 then match.match_id = mid_n end
				end
				local current_id = tostring(match.match_id or 0)
				if lout and (current_id == "0" or lmid == "" or lmid == current_id) then
					match.lobby_outcome = lout
					match.lobby_outcome_mid = lmid or ""
					if match.active then match.in_game_outcome = lout end
					if match.pending_post and not match.pending_post.snap.in_game_outcome then
						local pmid = tostring(match.pending_post.snap.match_id or "")
						if pmid == "" or pmid == "0" or lmid == "" or lmid == pmid then
							match.pending_post.snap.in_game_outcome = lout
						end
					end
				end
			else
				gc_party.last_invite_json = inner
				parse_gc_invite_json(parsed)
			end
		end
	end
end

