local function request_party_levels(t)
	if t < access.next_refresh or not (protobuf and protobuf.encodeFromJSON and GC and GC.SendMessage) then return end
	access.next_refresh = t + 60
	local ok, req = pcall(protobuf.encodeFromJSON, "CMsgClientToGCUpdatePartyEventGameLevel", "{}")
	if ok and req and req.binary and req.size then
		pcall(GC.SendMessage, req.binary, 9150, req.size)
	end
end

local function read_personal_badge()
	local root = Panorama.GetPanelByName("Tooltips", false)
	local badge = root and root:FindChildTraverse("CurrentAscension")
	if not badge or not badge:IsVisible() or badge:GetPanelType() ~= "DOTADarkCarnivalAscensionBadge" then return end
	local numeric
	for i = 0, badge:GetChildCount() - 1 do
		local ch = badge:GetChild(i)
		if ch and ch:HasClass("AscensionLabel") then
			local label = utf8_lo(ch:GetText()):gsub("<[^>]+>", ""):match("^%s*(.-)%s*$")
			for _, lang in pairs(TEXT or {S}) do
				for d, name in ipairs(lang.diff_list) do
					local title = utf8_lo(name:match("·%s*(.+)") or name)
					if label == title or (d == 6 and label:find(title, 1, true) == 1) then return d end
				end
			end
		elseif ch and ch:HasClass("AscensionValue") then
			numeric = tonumber(tostring(ch:GetText()):match("^%s*([1-6])%s*$"))
		end
	end
	return numeric
end

local function check_party_access(t)
	local changed = access.dirty
	access.dirty = nil
	if Engine and Engine.IsInGame and Engine.IsInGame() then return false end
	local active = gc_party.is_auto_party_active()
	if not active and not access.editing then
		if changed then selected_difficulty() end
		return false
	end
	access.editing = nil
	local me = get_steam_info()
	if me == "" then return false end
	account_access(me)
	if (not access.report or access.report.source == "personal_badge") and t >= (access.badge_at or 0) then
		access.badge_at = t + 2
		local ok, limit = pcall(read_personal_badge)
		if ok and limit then observe_personal_level(me, limit, "personal_badge") end
	end
	local d = selected_difficulty()
	request_party_levels(t)
	if not active or gc_party.leader_id ~= me or gc_party.state ~= "UI" or #gc_party.members < 2 then return false end
	local blocked = false
	for _, m in ipairs(gc_party.members) do
		local sid = m.steam_id
		local limit = access.limits[sid]
		if sid ~= me and ((limit and limit < d) or access.rejected[sid] == d) then
			if not blocked then apply_auto_queue(false, nil, "недоступная сложность") end
			blocked = true
			if not ui.remove_locked:Get() then
				local msg = (language_code == "ru" and "Поиск остановлен. Участнику недоступна D" or "Queue paused. A member lacks D") .. d
				if auth.party_txt ~= msg then
					auth.party_txt = msg
					render_status()
				end
			elseif gc_party.kick_member(sid, "difficulty_locked_D" .. d) then
				gc_party.skipped[sid] = true
				access.rejected[sid] = d
			end
		end
	end
	return blocked
end

local function leave_party()
	local t = os.clock()
	if t < act_cd.leave then return end
	act_cd.leave = t + 4.5
	local in_g = Engine and Engine.IsInGame and Engine.IsInGame() == true
	if protobuf and protobuf.encodeFromJSON and GC and GC.SendMessage then
		local ok, req = pcall(protobuf.encodeFromJSON, "CMsgLeaveParty", "{}")
		if ok and req and req.binary then

			local ok_s = pcall(GC.SendMessage, req.binary, 4505, req.size)
			Log.Write(string.format("[DC-Party] Отправлен GC LeaveParty (4505, ok=%s%s)",
				tostring(ok_s), in_g and ", в катке — выход только из пати" or ""))
		end
	end
	if in_g then return end
	local js = [[
(function(){
	try {
		try { $.DispatchEvent('DOTALeaveParty'); } catch(e) {}
		var d = $.GetContextPanel();
		var btn = d && d.FindChildTraverse ? (d.FindChildTraverse('LeavePartyButton') || d.FindChildTraverse('PartyLeaveButton')) : null;
		if (btn && btn.visible !== false) $.DispatchEvent('Activated', btn, 'mouse');
	} catch (e) {}
})();
]]
	run_dash_js(js, "DotaDashboard")
end

gc_party.avoid_peers = gc_party.avoid_peers or {}

function gc_party.has_url()
	local t = os.clock()
	if not gc_party.url_at or t >= gc_party.url_at then
		gc_party.url_ok, gc_party.url_at = get_base_url() ~= "", t + 1
	end
	return gc_party.url_ok
end

function gc_party.is_auto_party_active()
	if Engine and Engine.IsInGame and Engine.IsInGame() == true then return false end
	return ui.network:Get() == true and ((ui.party_on and ui.party_on:Get() == true) or auth.remote_search == true) and gc_party.has_url()
end

function gc_party.is_peer_avoided(sid)
	local s = tostring(sid or "")
	if s == "" then return false end
	if gc_party.skipped[s] then return true end
	local until_t = gc_party.avoid_peers[s]
	if not until_t then return false end
	if os.clock() >= until_t then
		gc_party.avoid_peers[s] = nil
		return false
	end
	return true
end

function gc_party.get_avoid_list()
	local now_t = os.clock()
	local out = {}
	for sid in pairs(gc_party.skipped) do out[#out + 1] = sid end
	for sid, until_t in pairs(gc_party.avoid_peers) do
		if now_t >= until_t then
			gc_party.avoid_peers[sid] = nil
		elseif not gc_party.skipped[sid] then
			out[#out + 1] = sid
		end
	end
	return out
end

function gc_party.avoid_current_party(extra_leader_sid, duration_sec)
	local my_sid = get_steam_info()
	local until_t = os.clock() + (duration_sec or 300)
	local added = {}
	local function add_sid(raw)
		local s = tostring(raw or "")
		if s ~= "" and s ~= my_sid and not s:find("^slot_") then
			gc_party.avoid_peers[s] = math.max(gc_party.avoid_peers[s] or 0, until_t)
			added[#added + 1] = s
		end
	end
	add_sid(extra_leader_sid)
	add_sid(gc_party.leader_id)
	for _, m in ipairs(gc_party.members or {}) do
		add_sid(m.steam_id)
	end
	return added
end

function gc_party.describe_game_modes(mask)
	local n = tonumber(mask)
	if not n or n <= 0 then return nil end
	local names = {}
	if (n & 2) ~= 0 then names[#names + 1] = "All Pick" end
	if (n & 4) ~= 0 then names[#names + 1] = "Captains Mode" end
	if (n & 8) ~= 0 then names[#names + 1] = "Random Draft" end
	if (n & 16) ~= 0 then names[#names + 1] = "Single Draft" end
	if (n & 32) ~= 0 then names[#names + 1] = "All Random" end
	if (n & 262144) ~= 0 then names[#names + 1] = "Ability Draft" end
	if (n & 4194304) ~= 0 then names[#names + 1] = "Ranked All Pick" end
	if (n & 8388608) ~= 0 then names[#names + 1] = "Turbo" end
	if #names > 0 then return table.concat(names, "+") end
	return "mask=" .. tostring(math.floor(n))
end

function gc_party.check_search_mode(tbl, require_finding)
	if type(tbl) ~= "table" then return false, nil end
	if require_finding then
		local st = tbl.state
		local is_finding = (st == 1) or (tostring(st or ""):upper():find("FINDING_MATCH", 1, true) ~= nil)
		if not is_finding then return false, nil end
	end
	local mt = tbl.match_type
	local gm = tonumber(tbl.game_modes)
	if mt ~= nil and tostring(mt) ~= "" then
		local mt_u = tostring(mt):upper()
		local is_ev_mt = (mt == 5) or (mt_u == "5") or (mt_u == "MATCH_TYPE_EVENT")
		if not is_ev_mt then
			local gm_txt = (gm and gm > 0 and gm ~= 524288) and ("/" .. tostring(gc_party.describe_game_modes(gm))) or ""
			return true, tostring(mt) .. gm_txt
		end
	end

	if gm and gm > 0 and gm ~= 524288 then
		return true, tostring(gc_party.describe_game_modes(gm) or ("game_modes=" .. tostring(gm)))
	end
	return false, nil
end

function gc_party.check_lobby_mode(tbl)
	if type(tbl) ~= "table" then return false, nil end
	local st = tostring(tbl.state or ""):upper()
	local pre_game = (tbl.state == 0 or tbl.state == 4 or st == "UI" or st == "READYUP" or st == "SERVERSETUP")
	if not pre_game then return false, nil end
	local cmap = tostring(tbl.custom_map_name or ""):lower()
	local gname = tostring(tbl.game_name or ""):lower()
	local gm = tbl.game_mode
	local gm_u = tostring(gm or ""):upper()
	local mt = tbl.match_type
	local mt_u = tostring(mt or ""):upper()
	if cmap == "camp" or gname:find("carnival", 1, true)
		or gm == 19 or gm_u == "19" or gm_u == "DOTA_GAMEMODE_EVENT"
		or mt == 5 or mt_u == "5" or mt_u == "MATCH_TYPE_EVENT" then
		return false, nil
	end
	local bad_gm_map = {
		[1] = "All Pick", [2] = "Captains Mode", [3] = "Random Draft", [4] = "Single Draft",
		[5] = "All Random", [16] = "Captains Draft", [18] = "Ability Draft",
		[22] = "Ranked All Pick", [23] = "Turbo",
	}
	local gm_n = tonumber(gm)
	if gm_n and bad_gm_map[gm_n] then
		return true, bad_gm_map[gm_n]
	end
	if gm_u:find("DOTA_GAMEMODE_", 1, true) and gm_u ~= "DOTA_GAMEMODE_EVENT" and gm_u ~= "DOTA_GAMEMODE_CUSTOM" and gm_u ~= "DOTA_GAMEMODE_NONE" then
		return true, gm_u:gsub("^DOTA_GAMEMODE_", "")
	end
	if mt ~= nil and mt_u ~= "" and mt_u ~= "MATCH_TYPE_EVENT" and mt_u ~= "5" and mt_u ~= "MATCH_TYPE_CUSTOM_GAMES" then
		return true, tostring(mt)
	end
	return false, nil
end

