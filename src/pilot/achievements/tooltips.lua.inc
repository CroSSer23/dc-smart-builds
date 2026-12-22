local function apply_tip_rows(bridge_txt, lua_entries, title_txt, prog_txt, live)
	local changed = false
	local prog_done, prog_total = parse_progress_nums(prog_txt)
	local rows = {}
	for row in bridge_txt:gmatch("[^\r\n]+") do
		local pt, hn, itn, abn, cls_s = row:match("^([^|]*)|([^|]*)|([^|]*)|([^|]*)|([^|]*)")
		if pt then
			local idx = #rows + 1
			local le = lua_entries[idx]
			local combined_cls = cls_s or ""
			if le and le.pt == pt then
				combined_cls = combined_cls .. " " .. (le.cls or "") .. " " .. (le.pcls or "")
			end
			rows[idx] = {
				pt = pt, hn = hn or "", itn = itn or "", abn = abn or "",
				lcls = combined_cls:lower(),
				src = (le and le.pt == pt and le.src ~= "" and le.src) or (row:match("|src=([^|]*)") or ""),
			}
		end
	end
	local inferred_pos_cls, inferred_neg_cls = nil, nil
	if prog_done and prog_done > 0 and prog_total and prog_total > prog_done then
		local token_counts = {}
		local real_rows = 0
		for _, r in ipairs(rows) do
			if r.hn ~= "" or r.itn ~= "" or r.abn ~= "" then
				real_rows = real_rows + 1
				local seen_tok = {}
				for tok in r.lcls:gmatch("[%w_%-]+") do
					if not seen_tok[tok] then
						seen_tok[tok] = true
						token_counts[tok] = (token_counts[tok] or 0) + 1
					end
				end
			end
		end
		if real_rows == prog_total then
			for tok, cnt in pairs(token_counts) do
				if cnt == prog_done then inferred_pos_cls = tok; break end
				if cnt == (prog_total - prog_done) then inferred_neg_cls = tok end
			end
		end
	end
	local ltitle = utf8_lower(title_txt or "")
	local is_unlock_heroes_tip = ltitle:find("разблокир", 1, true) ~= nil or ltitle:find("unlock", 1, true) ~= nil
	local is_diff5_tip = (not is_unlock_heroes_tip) and (prog_total == 31
		or ltitle:find("король кукол", 1, true) ~= nil
		or ltitle:find("короля марионеток", 1, true) ~= nil
		or ltitle:find("puppet king", 1, true) ~= nil
		or ltitle:find("каждого героя", 1, true) ~= nil
		or ltitle:find("каждым героем", 1, true) ~= nil
		or ltitle:find("every hero", 1, true) ~= nil)
	local is_relic_tip = ltitle:find("реликв", 1, true) ~= nil or ltitle:find("relic", 1, true) ~= nil or ltitle:find("antiqu", 1, true) ~= nil
	local is_souvenir_tip = (prog_total and prog_total >= 100)
		or ltitle:find("сувенир", 1, true) ~= nil
		or ltitle:find("souvenir", 1, true) ~= nil
	if not is_relic_tip and prog_total == 22 then
		for _, r in ipairs(rows) do
			if M.ACH_RELICS[r.itn] then is_relic_tip = true break end
		end
	end
	local seen_sv, seen_n = {}, 0
	local seen_rl, seen_r = {}, 0
	local open = {}
	local function mark_sv(sv)
		if not sv or sv == "" then return end
		sv = sv_base(sv)
		if not sv_valid()[sv] then return end
		M.pending_souvenirs[sv] = nil
		if not seen_sv[sv] then seen_sv[sv], seen_n = true, seen_n + 1 end
		if not M.souvenirs[sv] then M.souvenirs[sv] = true; changed = true end
	end
	local function mark_rel(iname)
		if not (iname and M.RELIC_ITEMS[iname]) then return end
		if M.ACH_RELICS[iname] and not seen_rl[iname] then seen_rl[iname], seen_r = true, seen_r + 1 end
		if not M.relics[iname] then M.relics[iname] = true; changed = true end
	end
	for _, r in ipairs(rows) do
		local is_done = is_positive_cls(r.lcls)
		if is_done == nil and (inferred_pos_cls or inferred_neg_cls) then
			local token = inferred_pos_cls or inferred_neg_cls
			local found = false
			for cls in r.lcls:gmatch("[%w_%-]+") do
				if cls == token then found = true; break end
			end
			is_done = (inferred_pos_cls ~= nil) == found
		end
		if is_done == false then
			local stem = texture_stem((r.src or ""):lower())
			local name = r.itn ~= "" and r.itn or r.abn ~= "" and r.abn or stem or ""
			local sv = (r.src or ""):lower():match("dark_carnival_relic_([%w_]+)") or name:match("dark_carnival_relic_([%w_]+)") or is_souvenir_tip and name
			sv = is_souvenir_tip and sv and sv_base((sv:gsub("_png$", "")))
			local rel = is_relic_tip and not is_souvenir_tip and (M.RELIC_ITEMS[name] and name or TEX_TO_RELIC[name])
			if sv and sv_valid()[sv] then open[sv] = true end
			if rel and M.ACH_RELICS[rel] then open[rel] = true end
		end
		if is_done then
			if r.hn ~= "" and is_diff5_tip then
				local h = r.hn:gsub("^npc_dota_hero_", "")
				if not M.diff5_heroes[h] then M.diff5_heroes[h] = true; changed = true end
			end
			if r.itn ~= "" then
				if is_souvenir_tip or r.itn:find("^item_dark_carnival_relic_") then
					mark_sv((r.itn:gsub("^item_dark_carnival_relic_", "")))
				elseif is_relic_tip or M.RELIC_ITEMS[r.itn] then
					mark_rel(r.itn)
				end
			end
			if r.abn ~= "" then
				mark_sv((r.abn:gsub("^item_dark_carnival_relic_", ""):gsub("^dark_carnival_relic_", "")))
			end
			if r.src and r.src ~= "" then
				local lsrc = r.src:lower()
				local sv_m = lsrc:match("dark_carnival_relic_([%w_]+)")
				local stem = texture_stem(lsrc)
				if sv_m and sv_m ~= "" then
					mark_sv(sv_m)
				elseif stem and stem ~= "" and not stem:find("unknown", 1, true) then
					if is_souvenir_tip then
						mark_sv(stem)
					elseif is_relic_tip then
						mark_rel(TEX_TO_RELIC[stem])
					end
				end
			end
		end
	end
	if is_souvenir_tip and prog_done and prog_total and prog_total >= 100 then
		if M.panel_sv ~= prog_done then M.panel_sv, changed = prog_done, true end
		if seen_n == prog_done then M.souvenirs, changed = seen_sv, true end
	end
	if is_relic_tip and prog_total == 22 and prog_done and M.panel_rl ~= prog_done then M.panel_rl, changed = prog_done, true end
	local own, have, n, all = M.souvenirs, seen_sv, seen_n, prog_total
	if not is_souvenir_tip then own, have, n, all = M.relics, seen_rl, seen_r, prog_total == 22 and is_relic_tip and tbl_count(M.ACH_RELICS) or nil end
	if live and prog_done and all and all >= 22 and n > 0 and n <= prog_done then
		local wrong = 0
		for k in pairs(open) do if not have[k] then wrong = wrong + 1 end end
		if wrong <= all - prog_done then
			for k in pairs(open) do
				if own[k] and not have[k] then
					own[k], changed = nil, true
					Log.Write("[DC-Ach] Снята ошибочная отметка: " .. k)
				end
			end
		end
	end
	return changed
end

function M.capture_live_tooltip(force_all)
	if not M.load(true) then return false end
	if not (Panorama and Panorama.GetPanelByName) then return false end
	local now = os.clock()
	local tip_root = p_call(Panorama.GetPanelByName, "Tooltips", false)
	if not tip_root or not p_call(tip_root.IsValid, tip_root) then return false end

	local candidates = {}
	local bridge_found = nil
	local rc = p_call(tip_root.GetChildCount, tip_root) or 0
	for i = 0, rc - 1 do
		local ch = p_call(tip_root.GetChild, tip_root, i)
		if ch and p_call(ch.IsValid, ch) then
			local pt = p_call(ch.GetPanelType, ch) or ""
			local pid = p_call(ch.GetID, ch) or ""
			local cls = p_call(ch.GetClassList, ch) or {}
			local cls_str = type(cls) == "table" and table.concat(cls, " ") or ""
			if pid == "__dc_ach_bridge" then
				if not bridge_found then
					bridge_found = ch
				else
					p_call(ch.DeleteAsync, ch, 0)
				end
			elseif pt:find("DarkCarnivalAchievement", 1, true) or pid:find("DarkCarnivalAchievement", 1, true) or cls_str:find("AchievementTooltip", 1, true) then
				candidates[#candidates + 1] = {panel = ch, active = cls_str:find("TooltipVisible", 1, true) ~= nil}
			end
		end
	end
	if #candidates == 0 and (force_all or (now - last_fb_probe_t) >= 10.0) then
		last_fb_probe_t = now
		local fb = p_call(tip_root.FindChildTraverse, tip_root, "DarkCarnivalAchievementTooltip")
		if fb and p_call(fb.IsValid, fb) then
			local cls = p_call(fb.GetClassList, fb) or {}
			local cls_str = type(cls) == "table" and table.concat(cls, " ") or ""
			candidates[1] = {panel = fb, active = cls_str:find("TooltipVisible", 1, true) ~= nil}
		end
	end
	if #candidates == 0 then return false end

	local tip_bridge_lbl
	if bridge_found and p_call(bridge_found.IsValid, bridge_found) then
		tip_bridge_lbl = bridge_found
	else
		local existing = p_call(tip_root.FindChildTraverse, tip_root, "__dc_ach_bridge")
		if existing and p_call(existing.IsValid, existing) then
			tip_bridge_lbl = existing
		else
			tip_bridge_lbl = p_call(Panorama.CreatePanel, "Label", "__dc_ach_bridge", tip_root, "", "visibility: collapse;")
		end
	end

	local has_active = false
	for _, c in ipairs(candidates) do
		if c.active then has_active = true break end
	end

	local captured_any = false
	local changed = false
	for _, c in ipairs(candidates) do
		local ach_tip = c.panel
		local should_inspect = force_all or c.active or (not has_active and not scanned_inactive_panels[ach_tip])
		if should_inspect and not force_all then
			local qt, qp = quick_tip_header(ach_tip)
			if not c.active then
				scanned_inactive_panels[ach_tip] = true
				if qt == "" then should_inspect = false end
			end
			if should_inspect and qt ~= "" then
				local qsig = qt .. ":" .. qp
				if c.active and (now - (last_tip_times[qsig] or 0)) < 12.0 then
					should_inspect = false
				elseif not c.active and seen_inactive_tips[qsig] then
					should_inspect = false
				end
			end
		end
		if should_inspect then
			local title_txt, prog_txt = "", ""
			local entry_cnt, visited = 0, 0
			local lua_entries = {}
			local seen = {}
			local function walk_tip(p, depth, in_entries, parent_cls_str)
				if not p or depth > 12 or seen[p] or visited > 2600 then return end
				seen[p] = true
				visited = visited + 1
				if not p_call(p.IsValid, p) then return end
				if not force_all and depth > 0 and p_call(p.IsVisible, p) == false then return end
				local pid = p_call(p.GetID, p) or ""
				local pt = p_call(p.GetPanelType, p) or ""
				local cls = p_call(p.GetClassList, p) or {}
				local cls_str = type(cls) == "table" and table.concat(cls, " ") or ""
				local txt = (pt == "Label") and p_call(p.GetText, p) or nil
				local src = (pt == "Image") and p_call(p.GetImageSrc, p) or nil
				if cls_str:find("AchievementTooltipTitle", 1, true) and txt then title_txt = txt end
				if cls_str:find("AchievementTooltipProgress", 1, true) and txt then prog_txt = txt end
				local is_entries_box = (pid == "AchievementTooltipHeroEntries" or pid == "AchievementTooltipItemEntries" or pid == "AchievementTooltipLabelEntries")
				local is_leaf_entry = (pt == "Image" or pt == "DOTAItemImage" or pt == "DOTAHeroImage" or pt == "DOTAAbilityImage")
					or (in_entries and (pt == "Label" or pt:find("Souvenir", 1, true) or pt:find("Relic", 1, true)))
				if is_leaf_entry then
					entry_cnt = entry_cnt + 1
					lua_entries[#lua_entries + 1] = {pt = pt, cls = cls_str, pcls = parent_cls_str or "", src = src or ""}
				end
				local cnt = p_call(p.GetChildCount, p) or 0
				for i = 0, cnt - 1 do
					local ch = p_call(p.GetChild, p, i)
					if ch then walk_tip(ch, depth + 1, in_entries or is_entries_box, cls_str) end
				end
			end
			walk_tip(ach_tip, 0, false, "")

			if entry_cnt >= 3 or (force_all and title_txt ~= "") then
				local tip_key = tostring(title_txt ~= "" and title_txt or entry_cnt)
				local qsig = tip_key .. ":" .. tostring(prog_txt)
				local sig = qsig .. ":" .. tostring(entry_cnt)
				local allow = false
				if force_all then
					allow = true
				elseif c.active then
					allow = (now - (last_tip_times[sig] or 0)) >= 12.0
				elseif not seen_inactive_tips[sig] then
					seen_inactive_tips[sig] = true
					seen_inactive_tips[qsig] = true
					allow = true
				end
				if allow then
					last_tip_times[sig] = now
					last_tip_times[qsig] = now
					if tip_bridge_lbl and Engine and Engine.RunScript then
						p_call(tip_bridge_lbl.SetText, tip_bridge_lbl, "")
						pcall(Engine.RunScript, JS_READ_ACH_TOOLTIP, ach_tip)
					end
					local bridge_txt = (tip_bridge_lbl and p_call(tip_bridge_lbl.IsValid, tip_bridge_lbl)) and p_call(tip_bridge_lbl.GetText, tip_bridge_lbl) or ""
					if type(bridge_txt) == "string" and bridge_txt ~= "" then
						if apply_tip_rows(bridge_txt, lua_entries, title_txt, prog_txt, c.active) then changed = true end
					end
					captured_any = true
				end
			end
		end
	end

	if changed then M.save() end
	return captured_any
end

return M
end

