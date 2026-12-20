local dash_cache = {}
local function dash_root()
	local dash = dash_cache.dash
	if not (dash and pcall1(dash.IsValid, dash)) then
		dash = pcall1(Panorama.GetPanelByName, "DotaDashboard", false)
		dash_cache = {dash = dash}
	end
	return dash
end
local function cached_dash_child(dash, id, pcall1)
	local p = dash_cache[id]
	if p and pcall1(p.IsValid, p) then return p end

	local miss_k = id .. "_miss"
	local tc = os.clock()
	if p == false and (dash_cache[miss_k] or 0) > tc then return nil end
	p = pcall1(dash.FindChildTraverse, dash, id)
	if p then
		dash_cache[id] = p
		dash_cache[miss_k] = nil
	else
		dash_cache[id] = false
		dash_cache[miss_k] = tc + 15.0
	end
	return p
end

local function read_party_snapshot()
	local sid, _, pname = get_steam_info()
	if #gc_party.members >= 1 and not gc_party.roster_pending then
		return {
			party_id = gc_party.party_id or "",
			state = gc_party.state or "UI",
			from_gc = true,
			size = #gc_party.members,
			is_leader = (gc_party.leader_id == sid) or (#gc_party.members <= 1),
			members = gc_party.members,
			pending_invites = gc_party.invites,
		}
	end

	local members = {}
	local invites = {}
	local is_leader = true
	if Panorama and Panorama.GetPanelByName then
		local dash = dash_root()
		if dash and pcall1(dash.IsValid, dash) then
			local pm = cached_dash_child(dash, "PartyMembers", pcall1)
			if pm and pcall1(pm.IsValid, pm) and pcall1(pm.IsVisible, pm) == true then
				local cnt = 0
				local n = pcall1(pm.GetChildCount, pm) or 0
				for i = 0, n - 1 do
					local ch = pcall1(pm.GetChild, pm, i)
					if ch and pcall1(ch.IsValid, ch) and pcall1(ch.IsVisible, ch) == true then
						local cls = pcall1(ch.GetClassList, ch) or {}
						local empty = false
						for _, c in ipairs(cls) do
							local lc = c:lower()
							if lc:find("empty", 1, true) or lc:find("placeholder", 1, true) or lc:find("add", 1, true) or lc == "hidden" then
								empty = true
							end
						end
						if not empty then
							cnt = cnt + 1
							members[#members + 1] = {steam_id = cnt == 1 and sid or ("slot_" .. cnt), name = cnt == 1 and pname or ("Slot " .. cnt), is_leader = false}
						end
					end
				end
			end
			if #members > 1 then

				is_leader = false
				local wt = cached_dash_child(dash, "WeekendTourneySetup", pcall1)
				if wt and pcall1(wt.IsValid, wt) then
					if pcall1(wt.HasClass, wt, "LocalPlayerIsPartyLeader") == true then
						is_leader = true
					elseif pcall1(wt.HasClass, wt, "InParty") == true then
						is_leader = false
					end
				end
			end
			local inv_sec = cached_dash_child(dash, "PendingInvitesSection", pcall1)
			if inv_sec and pcall1(inv_sec.IsValid, inv_sec) and not pcall1(inv_sec.HasClass, inv_sec, "Hidden") and pcall1(inv_sec.IsVisible, inv_sec) == true then
				local inv_lbl = cached_dash_child(dash, "PendingInvitesLabel", pcall1)
				local txt = (inv_lbl and pcall1(inv_lbl.IsValid, inv_lbl) and pcall1(inv_lbl.GetPanelType, inv_lbl) == "Label") and pcall1(inv_lbl.GetText, inv_lbl) or ""
				local inv_n = tonumber(tostring(txt):match("(%d+)")) or 1
				if inv_n > 0 then
					invites[1] = {party_id = "", count = inv_n}
				end
			end
		end
	end
	if #members == 0 then
		members[1] = {steam_id = sid, name = pname, is_leader = true}
	else
		members[1].is_leader = is_leader
	end
	for _, iv in ipairs(gc_party.invites or {}) do invites[#invites + 1] = iv end
	return {
		party_id = gc_party.party_id or "",
		state = "",
		from_gc = false,
		size = #members,
		is_leader = is_leader,
		members = members,
		pending_invites = invites,
	}
end

local aq_state = {widget = nil, diff_widget = nil, last_set = nil, last_diff = nil, warned_missing = false}
local function get_aq_widget()
	if not aq_state.widget then
		local ok, w = pcall(Menu.Find, "Miscellaneous", "Other", "Auto Queue", "Main", "General", "Enable")
		if ok and w then aq_state.widget = w end
	end
	return aq_state.widget
end

local function get_aq_diff_widget()
	if not aq_state.diff_widget then
		local ok, w = pcall(Menu.Find, "Miscellaneous", "Other", "Auto Queue", "Main", "General", "Difficulties")
		if ok and w then aq_state.diff_widget = w end
	end
	return aq_state.diff_widget
end

local function apply_auto_queue_difficulty(diff_1based)
	local d = math.max(1, math.min(6, math.floor(tonumber(diff_1based) or ((ui.diff and ui.diff:Get() or 4) + 1))))
	local w = get_aq_diff_widget()
	if not w then return false end
	local items = nil
	if w.List then
		local ok_l, lst = pcall(w.List, w)
		if ok_l and type(lst) == "table" and #lst > 0 then items = lst end
	end
	if items and #items < d then return false end
	local idx1 = d
	local target_name = (items and items[idx1]) or tostring(idx1)
	local ok_g, cur = pcall(w.Get, w)
	if ok_g and type(cur) == "number" then

		local idx0 = idx1 - 1
		if cur ~= idx0 then
			if not pcall(w.Set, w, idx0) then return false end
			local ok_read, selected = pcall(w.Get, w)
			if not ok_read or selected ~= idx0 then return false end
			aq_state.last_diff = idx1
			Log.Write(string.format("[DC-Party] Auto Queue Difficulties -> %s (D%d)", tostring(target_name), idx1))
		end
		return true
	end
	if items then

		local changed = false
		for i, name in ipairs(items) do
			local want = (i == idx1)
			local ok_i, on = pcall(w.Get, w, name)
			if not ok_i or on ~= want then
				changed = true
				if w.Set then pcall(w.Set, w, name, want) end
			end
		end
		if changed and w.Update then
			local ok_chk, target_on = pcall(w.Get, w, target_name)
			if not ok_chk or target_on ~= true then
				pcall(w.Update, w, items, {target_name})
			end
		end
		if changed or aq_state.last_diff ~= idx1 then
			aq_state.last_diff = idx1
			Log.Write(string.format("[DC-Party] Auto Queue Difficulties -> %s (D%d)", tostring(target_name), idx1))
		end
		for i, name in ipairs(items) do
			local ok, on = pcall(w.Get, w, name)
			if not ok or on ~= (i == idx1) then return false end
		end
		return true
	end
	return false
end

local function apply_auto_queue(want_on, target_diff, reason)
	if not ui.manage_aq:Get() and (want_on or not aq_state.last_set) then return end
	aq_state.sp = aq_state.sp or PAGES.find(PAGES.main, "Self-Play", "Enable")
	if want_on and aq_state.sp and not aq_state.sp:Get() then want_on, reason = false, "Self-Play выключен" end
	if want_on and not apply_auto_queue_difficulty(target_diff or ((ui.diff and ui.diff:Get() or 4) + 1)) then
		want_on, reason = false, "не удалось выставить выбранную сложность"
		if not aq_state.warned_diff then Log.Write("[DC-Party] Auto Queue OFF, " .. reason) end
		aq_state.warned_diff = true
	else
		aq_state.warned_diff = nil
	end
	local w = get_aq_widget()
	if not w then
		if not aq_state.warned_missing then
			aq_state.warned_missing = true
			Log.Write("[DC-Party] Виджет Umbrella Auto Queue не найден (Miscellaneous -> Other -> Auto Queue -> Main -> General -> Enable)")
		end
		return
	end
	local ok_g, cur = pcall(w.Get, w)
	if ok_g and not cur and not want_on then aq_state.last_set = false end
	if ok_g and cur ~= want_on then
		local wrote = pcall(w.Set, w, want_on)
		local readback, value = pcall(w.Get, w)
		if not wrote or not readback or value ~= want_on then
			Log.Write("[DC-Party] Не удалось переключить Auto Queue, проверьте настройки Umbrella")
			return
		end
		aq_state.last_set = want_on
		local why = reason or (want_on and "пати собрана, вы лидер" or "добор пати")
		Log.Write(string.format("[DC-Party] Auto Queue -> %s (%s)", want_on and "ON" or "OFF", why))
	end
end

local function run_dash_js(js, root_name)
	if not (Panorama and Panorama.GetPanelByName and Engine and Engine.RunScript) then return false end
	local ok_d, root = pcall(Panorama.GetPanelByName, root_name or "DotaDashboard", false)
	if ok_d and root then
		local ok_r, result = pcall(Engine.RunScript, js, root)
		return ok_r and result ~= false
	end
	return false
end

