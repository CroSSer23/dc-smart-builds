local function cancel_party_invite(sid)
	if not (protobuf and protobuf.encodeFromJSON and GC and GC.SendMessage) then return false end
	local payload = j_encode({invited_steamids = {sid}})
	if not payload then return false end
	local ok, req = pcall(protobuf.encodeFromJSON, "CMsgDOTACancelGroupInvites", payload)
	if not (ok and req and req.binary and (tonumber(req.size) or 0) > 0) then return false end
	local called, result = pcall(GC.SendMessage, req.binary, 7589, req.size)
	return called and result ~= false
end

local function reset_party_search()
	gc_party.clear_expected()
	act_cd.accept_pid, act_cd.accept_tries, act_cd.accept = nil, 0, 0
	gc_party.outgoing, gc_party.skipped, gc_party.unconfirmed = {}, {}, {}
	access.rejected, access.queue = {}, nil
end

local function update_search_settings(diff, size)
	if gc_party.search_diff and (gc_party.search_diff ~= diff or gc_party.search_size ~= size) then

		for sid in pairs(gc_party.outgoing) do cancel_party_invite(sid) end
		reset_party_search()
		invalidate_party_sync()
		if gc_party.is_auto_party_active() then apply_auto_queue(false, nil, "изменены параметры поиска") end
	end
	gc_party.search_diff, gc_party.search_size = diff, size
end

local function invite_via_gc(sid, deadline)
	local cver = get_client_version()
	if protobuf and protobuf.encodeFromJSON and GC and GC.SendMessage then
		local payload = j_encode({steam_id = sid, client_version = cver})
		if payload then
			local ok, req = pcall(protobuf.encodeFromJSON, "CMsgInviteToParty", payload)
			if ok and req and req.binary then
				local ok_s = send_versioned(req, 4501)
				if ok_s then gc_party.outgoing[sid] = deadline end
				Log.Write(string.format("[DC-Party] Отправлен GC инвайт (4501) игроку %s (ver=%d, size=%s, ok=%s)",
					sid, cver, tostring(req.size), tostring(ok_s)))
				return ok_s
			else
				Log.Write("[DC-Party] Ошибка encode CMsgInviteToParty: " .. tostring(req))
			end
		end
	end
	return false
end

function gc_party.invitation_created(tbl)
	local sid = tostring(tbl.steam_id or "")
	if not gc_party.outgoing[sid] then return end
	gc_party.unconfirmed[sid] = nil
	if tbl.user_offline == true then
		gc_party.outgoing[sid] = nil
		gc_party.avoid_peers[sid] = os.clock() + 30
		gc_party.force_sync = true
		Log.Write("[DC-Party] Игрок офлайн, ждём замену")
	end
end

local function tick_outgoing_invites(t, in_game)
	if not next(gc_party.outgoing) and not next(gc_party.skipped) then return end
	if in_game or not gc_party.is_auto_party_active() then
		reset_party_search()
		return
	end
	local my_sid = get_steam_info()
	for sid, deadline in pairs(gc_party.outgoing) do
		local check = gc_party.unconfirmed[sid]
		if #gc_party.members >= get_target_size()
			or (#gc_party.members >= 2 and gc_party.leader_id ~= my_sid)
			or gc_party.state == "FINDING_MATCH" or gc_party.state == "IN_MATCH" then
			gc_party.outgoing[sid], gc_party.unconfirmed[sid] = nil, nil
			cancel_party_invite(sid)
		elseif t >= deadline then
			gc_party.outgoing[sid], gc_party.unconfirmed[sid] = nil, nil
			gc_party.skipped[sid] = true
			gc_party.force_sync = true
			local sent = cancel_party_invite(sid)
			Log.Write("[DC-Party] Нет входа за 15 с, ищем замену. Отмена инвайта: " ..
				(sent and "запрошена" or "ошибка отправки"))
		elseif check and t >= check then
			gc_party.unconfirmed[sid] = nil
			if not gc_party.is_peer_avoided(sid) then
				Log.Write("[DC-Party] За 3 с нет подтверждения приглашения, одна повторная отправка через GC")
				invite_via_gc(sid, deadline)
			end
		end
	end
end

local function send_party_invite(target_sid)
	local sid = tostring(target_sid or "")
	local my_sid = get_steam_info()
	if not sid:match("^%d+$") or sid == "0" or sid == my_sid or not gc_party.is_auto_party_active()
		or gc_party.outgoing[sid] or gc_party.is_peer_avoided(sid) or #gc_party.members >= get_target_size()
		or gc_party.state == "FINDING_MATCH" or gc_party.state == "IN_MATCH" then return false end

	if gc_party.roster_pending or (#gc_party.members >= 2 and gc_party.leader_id ~= my_sid) then
		return false
	end

	for _, m in ipairs(gc_party.members or {}) do
		if tostring(m.steam_id or "") == sid then return false end
	end
	local deadline = os.clock() + 15.0

	local js = string.format("(function(){try{$.DispatchEvent('DOTAInviteToParty','%s');}catch(e){}})();", sid)
	local pan_ok = run_dash_js(js, "DotaDashboard")
	if pan_ok then
		gc_party.outgoing[sid] = deadline
		gc_party.unconfirmed[sid] = os.clock() + 3
		Log.Write("[DC-Party] Запрошен Panorama инвайт, ждём подтверждения GC для " .. sid)
		return true
	end
	return invite_via_gc(sid, deadline)
end

local function try_invite_popup()

	local js = [[
(function(){
	try {
		var d = $.GetContextPanel();
		var p = d.FindChildTraverse('InvitingParty');
		while (p && p.paneltype !== 'PopupPartyInvite') p = p.GetParent();
		if (!p || !p.visible || p.BHasClass('Hidden')) return;
		var counter = p.FindChildTraverse('InviteIOfNLabel');
		if (counter && counter.visible && /[2-9]|[0-9]{2,}/.test(counter.text || '')) return;
		var b = p.FindChildTraverse('AcceptButton');
		if (b && b.visible && b.enabled !== false && b.actuallayoutwidth > 2 && b.actuallayoutheight > 2)
			$.DispatchEvent('Activated', b, 'mouse');
	} catch (e) {}
})();
]]
	return run_dash_js(js, "PopupManager") or run_dash_js(js, "DotaDashboard")
end

local function accept_party_invite()
	local t = os.clock()
	local sid = auth.want_accept_from
	gc_party.pending_accept_pid = nil
	if not sid or gc_party.roster_pending or t > (auth.want_accept_until or 0) or not gc_party.is_auto_party_active()
		or #gc_party.members >= 2 or gc_party.is_peer_avoided(sid)
		or gc_party.state == "IN_MATCH" or gc_party.state == "FINDING_MATCH" then return end

	local pid
	for i = #gc_party.invites, 1, -1 do
		local inv = gc_party.invites[i]
		if inv.sender_id == sid and (not auth.want_accept_party or inv.party_id == auth.want_accept_party) then
			if pid and pid ~= inv.party_id then return end
			pid = inv.party_id
		end
	end
	if not pid then return end
	if act_cd.accept_pid ~= pid then
		act_cd.accept_pid, act_cd.accept_tries, act_cd.accept = pid, 0, 0
	end
	gc_party.pending_accept_pid = pid
	if t < act_cd.accept then return end
	act_cd.accept_tries = act_cd.accept_tries + 1
	local attempt = act_cd.accept_tries
	act_cd.accept = t + (attempt <= 2 and 4.0 or 12.0)

	local use_popup = #gc_party.invites == 1
	local cver, uncertain = get_client_version()
	local prefer_popup = attempt % 2 == 0
	if attempt == 1 then
		gc_party.popup_first = uncertain and use_popup and Panorama ~= nil
		if gc_party.popup_first then act_cd.accept = t + 1.5 end
	end
	if gc_party.popup_first then prefer_popup = attempt % 2 == 1 end
	if prefer_popup and use_popup and try_invite_popup() then
		Log.Write("[DC-Party] Проверяем окно инвайта Panorama")
		return
	end
	if protobuf and protobuf.encodeFromJSON and GC and GC.SendMessage then
		local payload = j_encode({party_id = pid, accept = true, client_version = cver})
		if payload then
			local ok, req = pcall(protobuf.encodeFromJSON, "CMsgPartyInviteResponse", payload)
			if ok and req and req.binary then
				if send_versioned(req, 4503) then
					Log.Write(string.format("[DC-Party] GC AcceptInvite (4503) ver=%d попытка=%d, ждём входа", cver, attempt))
					return
				end
			end
		end
	end
	Log.Write("[DC-Party] Не удалось отправить GC AcceptInvite (4503)")
	if use_popup then try_invite_popup() end
end

function gc_party.waiting_for_invite(t)
	return auth.want_accept_from and t<=(auth.want_accept_until or 0) and #gc_party.members<2
		and gc_party.state~="IN_MATCH" and gc_party.state~="FINDING_MATCH" and gc_party.is_auto_party_active()
		and not gc_party.is_peer_avoided(auth.want_accept_from)
end

function gc_party.invite_action(action,resp,t)
	if action=="accept_invite" then
		local sid=tostring(resp.from_steam_id or "")
		local pid=tostring(resp.from_party_id or "")
		if pid=="" or pid=="0" then pid=nil end
		if not sid:match("^%d+$") or sid=="0" or sid==get_steam_info() or gc_party.is_peer_avoided(sid)
			or #gc_party.members>=2 or not gc_party.is_auto_party_active() then
			gc_party.clear_expected()
			return
		end
		local fresh = auth.want_accept_from ~= sid or auth.want_accept_party ~= pid
		if fresh then
			auth.want_accept_from, auth.want_accept_party, auth.want_accept_until = sid, pid, t + 12
			act_cd.accept_pid, act_cd.accept_tries, act_cd.accept = nil, 0, 0
		end
		accept_party_invite()
		if fresh and not gc_party.pending_accept_pid then
			Log.Write("[DC-Party] Сервер подобрал лидера, ждём входящий инвайт Dota до 12 с")
		end
	elseif action~="wait_in_pool" or not gc_party.waiting_for_invite(t) then
		gc_party.clear_expected()
	end
end
function gc_party.decline_invite(party_id)
	local pid = tostring(party_id or "")
	if pid == "" or pid == "0" then return false end
	local t = os.clock()
	if t < (act_cd.declined[pid] or 0) then return false end
	act_cd.declined[pid] = t + 10.0
	if protobuf and protobuf.encodeFromJSON and GC and GC.SendMessage then
		local payload = j_encode({party_id = pid, accept = false, client_version = get_client_version()})
		if payload then
			local ok, req = pcall(protobuf.encodeFromJSON, "CMsgPartyInviteResponse", payload)
			if ok and req and req.binary then
				local ok_s = send_versioned(req, 4503)
				Log.Write(string.format("[DC-Party] Отклонён GC инвайт (4503, в катке) party_id=%s (ok=%s)", pid, tostring(ok_s)))
				return ok_s == true
			end
		end
	end
	return false
end

function gc_party.kick_member(target_sid, reason)
	local sid = tostring(target_sid or "")
	local my_sid = get_steam_info()
	if not sid:match("^%d+$") or sid == "0" or sid == my_sid then return false end
	if gc_party.roster_pending or my_sid == "" or gc_party.leader_id ~= my_sid then return false end
	local t = os.clock()
	if t < (act_cd.kicked[sid] or 0) then return false end
	act_cd.kicked[sid] = t + 6.0
	local sent = false
	if protobuf and protobuf.encodeFromJSON and GC and GC.SendMessage then
		local payload = j_encode({steam_id = sid})
		if payload then
			local ok, req = pcall(protobuf.encodeFromJSON, "CMsgKickFromParty", payload)
			if ok and req and req.binary then

				local ok_s, result = pcall(GC.SendMessage, req.binary, 4504, req.size)
				sent = ok_s and result ~= false
				Log.Write(string.format("[DC-Party] Кик участника %s (GC 4504, ok=%s, причина=%s)",
					sid, tostring(sent), tostring(reason or "in_game")))
			end
		end
	end
	if not sent then
		local js = string.format("(function(){try{$.DispatchEvent('DOTAKickFromParty','%s');}catch(e){}})();", sid)
		if run_dash_js(js, "DotaDashboard") then sent = true end
	end
	gc_party.force_sync = true
	return sent
end

