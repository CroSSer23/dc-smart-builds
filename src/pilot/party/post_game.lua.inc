local function read_post_game_ui(want_hero, want_persona, want_match_id, expect_diff, expect_dur)
	local info = {
		outcome = nil, dmg = 0, boss_dmg = 0, heal = 0, dur = 0, diff = 0,
		kills = 0, deaths = 0, gold = 0,
		has_dmg = false, has_heal = false, has_kills = false, has_deaths = false, has_gold = false,
		has_col = false, has_dc_pg = false, pg_mid = nil, last_stage = nil,
	}
	if not (Panorama and Panorama.GetPanelByName) then return info end

	local hero_raw = tostring(want_hero or match.hero or ""):lower()
	local hero_key = hero_raw:gsub("^npc_dota_hero_", "")
	local hero_short = hero_key:gsub("_", " ")
	local hero_lo = utf8_lo(hero_short)
	local hero_alias = HERO_DISPLAY_ALIASES[hero_key] or nil
	local pers_lo = utf8_lo(tostring(want_persona or ""))
	local want_mid_s = (want_match_id and tonumber(want_match_id) and tonumber(want_match_id) > 0) and tostring(want_match_id) or nil

	local function diff_from_text(lt)
		if lt:find("клоун", 1, true) or lt == "clown" then return 1 end
		if lt:find("джокер", 1, true) or lt == "joker" then return 2 end
		if lt:find("шут", 1, true) or lt == "jester" then return 3 end
		if lt:find("арлекин", 1, true) or lt:find("harlequin", 1, true) then return 4 end
		if lt:find("король кукол", 1, true) or lt:find("король марионет", 1, true) or lt:find("puppet king", 1, true) then return 5 end
		if lt:find("безум", 1, true) or lt:find("insanity", 1, true) then return 6 end
		return 0
	end

	local function panel_has_area(p)
		if not p or not p.GetBounds then return true end
		local ok_b, b = pcall(p.GetBounds, p)
		if not (ok_b and b) then return true end
		return (b.w or 0) >= 8 and (b.h or 0) >= 8
	end

	local function panel_fully_visible(p)
		local cur = p
		for _ = 1, 16 do
			if not cur then break end
			if not pcall1(cur.IsValid, cur) or pcall1(cur.IsVisible, cur) == false then return false end
			local pt = pcall1(cur.GetPanelType, cur)
			if pt == "DOTADashboard" or pt == "DOTAHud" then break end
			cur = pcall1(cur.GetParent, cur)
		end
		return panel_has_area(p)
	end

	local function find_by_class(root, cls_name, max_depth)
		local out = nil
		local seen = {}
		local function rec(p, d)
			if out or not p or d > (max_depth or 8) or seen[p] then return end
			seen[p] = true
			if not pcall1(p.IsValid, p) or pcall1(p.IsVisible, p) == false then return end
			if pcall1(p.HasClass, p, cls_name) then out = p; return end
			local n = pcall1(p.GetChildCount, p) or 0
			for i = 0, n - 1 do
				local ch = pcall1(p.GetChild, p, i)
				if ch then rec(ch, d + 1); if out then return end end
			end
		end
		rec(root, 0)
		return out
	end

	local function collect_by_class(root, cls_name, max_depth)
		local out = {}
		local seen = {}
		local function rec(p, d)
			if not p or d > (max_depth or 8) or seen[p] then return end
			seen[p] = true
			if not pcall1(p.IsValid, p) or pcall1(p.IsVisible, p) == false then return end
			if pcall1(p.HasClass, p, cls_name) then
				out[#out + 1] = p
				return
			end
			local n = pcall1(p.GetChildCount, p) or 0
			for i = 0, n - 1 do
				local ch = pcall1(p.GetChild, p, i)
				if ch then rec(ch, d + 1) end
			end
		end
		rec(root, 0)
		return out
	end

	local function first_label_text(root, max_depth)
		if not root then return "" end
		if pcall1(root.GetPanelType, root) == "Label" then
			return tostring(pcall1(root.GetText, root) or "")
		end
		local res = ""
		local function rec(p, d)
			if res ~= "" or not p or d > (max_depth or 4) then return end
			if not pcall1(p.IsValid, p) or pcall1(p.IsVisible, p) == false then return end
			if pcall1(p.GetPanelType, p) == "Label" then
				local t = pcall1(p.GetText, p)
				if type(t) == "string" and t:match("%S") then res = t; return end
			end
			local n = pcall1(p.GetChildCount, p) or 0
			for i = 0, n - 1 do
				local ch = pcall1(p.GetChild, p, i)
				if ch then rec(ch, d + 1); if res ~= "" then return end end
			end
		end
		rec(root, 0)
		return res
	end

	local function hero_text_matches(lt)
		if lt == "" or hero_lo == "" then return false end
		local strip = lt:gsub("^%(%d+%)%s*", ""):gsub("^%d+%s+", "")
		if lt == hero_lo or strip == hero_lo then return true end
		if hero_alias and (lt == hero_alias or strip == hero_alias) then return true end
		return false
	end

	local function parse_hero_card(card)
		local parsed_any = false

		local stat_rows = collect_by_class(card, "HeroStat", 6)
		for _, row in ipairs(stat_rows) do
			local rid = (pcall1(row.GetID, row) or ""):lower()
			local val_p = find_by_class(row, "HeroStatValue", 3)
			local val = val_p and parse_int_label(first_label_text(val_p, 2)) or nil
			if val ~= nil then
				if rid == "damagestat" or (pcall1(row.HasClass, row, "Damage") and not pcall1(row.HasClass, row, "BossDamage") and not pcall1(row.HasClass, row, "DamageTaken")) then
					info.dmg = val; info.has_dmg = true; parsed_any = true
				elseif rid == "bossdamagestat" or pcall1(row.HasClass, row, "BossDamage") then
					info.boss_dmg = val; parsed_any = true
				elseif rid == "killsstat" or pcall1(row.HasClass, row, "Kills") then
					info.kills = val; info.has_kills = true; parsed_any = true
				elseif rid == "healingstat" or pcall1(row.HasClass, row, "Healing") then
					info.heal = val; info.has_heal = true; parsed_any = true
				elseif rid == "goldearnedstat" or pcall1(row.HasClass, row, "GoldEarned") then
					info.gold = val; info.has_gold = true; parsed_any = true
				elseif rid == "deathsstat" or pcall1(row.HasClass, row, "Deaths") then
					info.deaths = val; info.has_deaths = true; parsed_any = true
				end
			end
		end

		if not parsed_any then
			local labels, cseen = {}, {}
			local function cw(p, d)
				if not p or d > 10 or cseen[p] or #labels > 140 then return end
				cseen[p] = true
				if not pcall1(p.IsValid, p) or pcall1(p.IsVisible, p) == false then return end
				if pcall1(p.GetPanelType, p) == "Label" then
					local t = pcall1(p.GetText, p)
					if type(t) == "string" then
						local clean = t:gsub("<[^>]+>", ""):match("^%s*(.-)%s*$") or ""
						if clean ~= "" then labels[#labels + 1] = {txt = clean, lo = utf8_lo(clean)} end
					end
				end
				local n = pcall1(p.GetChildCount, p) or 0
				for i = 0, n - 1 do
					local ch = pcall1(p.GetChild, p, i)
					if ch then cw(ch, d + 1) end
				end
			end
			cw(card, 0)
			local function apply_kv(lo, val)
				if val == nil then return end
				if lo == "урон" or lo == "damage" or lo == "total damage" or lo == "общий урон" or lo == "нанесённый урон" or lo == "damage dealt" then
					info.dmg = val; info.has_dmg = true; parsed_any = true
				elseif lo == "урон боссам" or lo == "boss damage" then
					info.boss_dmg = val; parsed_any = true
				elseif lo == "лечение" or lo == "healing" or lo == "healed" or lo == "исцеление" then
					info.heal = val; info.has_heal = true; parsed_any = true
				elseif lo == "убийства" or lo == "kills" or lo == "убито" then
					info.kills = val; info.has_kills = true; parsed_any = true
				elseif lo == "смерти" or lo == "deaths" then
					info.deaths = val; info.has_deaths = true; parsed_any = true
				elseif lo == "золото" or lo == "gold" or lo == "gold earned" or lo == "net worth" or lo == "общая ценность" then
					info.gold = val; info.has_gold = true; parsed_any = true
				end
			end
			for i, lbl in ipairs(labels) do
				local k_part, v_part = lbl.txt:match("^([^:]+):%s*(.+)$")
				if k_part and v_part then
					apply_kv(utf8_lo(k_part:match("^%s*(.-)%s*$") or ""), parse_int_label(v_part))
				end
				local next_lbl = labels[i + 1]
				if next_lbl then
					local nval = parse_int_label(next_lbl.txt)
					if nval ~= nil then apply_kv(lbl.lo, nval) end
				end
			end
		end
		if parsed_any then
			info.has_col = true
			info.has_dc_pg = true
		end
	end

	local dash = pcall1(Panorama.GetPanelByName, "DotaDashboard", false)
	if dash and pcall1(dash.IsValid, dash) then
		local pg_root = nil

		for _, anchor_id in ipairs({"HeroCards", "LeaveMatchButton", "AscensionBadge"}) do
			local anc = pcall1(dash.FindChildTraverse, dash, anchor_id)
			if anc and pcall1(anc.IsValid, anc) then
				local cur = anc
				for _ = 1, 10 do
					if not cur then break end
					local pt = pcall1(cur.GetPanelType, cur) or ""
					if pt == "DOTAPostGameDarkCarnival" or pcall1(cur.HasClass, cur, "PostGameContents") then
						local cand = (pt == "DOTAPostGameDarkCarnival") and cur or (pcall1(cur.GetParent, cur) or cur)
						if panel_fully_visible(cand) then pg_root = cand; break end
					end
					cur = pcall1(cur.GetParent, cur)
				end
				if pg_root then break end
			end
		end

		if not pg_root then
			local pages = pcall1(dash.FindChildTraverse, dash, "DashboardPages")
			if pages and pcall1(pages.IsValid, pages) then
				local function find_pg(p, d)
					if pg_root or not p or d > 5 then return end
					if not pcall1(p.IsValid, p) or pcall1(p.IsVisible, p) == false then return end
					if pcall1(p.GetPanelType, p) == "DOTAPostGameDarkCarnival" and panel_fully_visible(p) then
						pg_root = p; return
					end
					local n = pcall1(p.GetChildCount, p) or 0
					for i = 0, n - 1 do
						local ch = pcall1(p.GetChild, p, i)
						if ch then find_pg(ch, d + 1); if pg_root then return end end
					end
				end
				find_pg(pages, 0)
			end
		end

		if pg_root then
			info.has_dc_pg = true

			if pcall1(pg_root.HasClass, pg_root, "Victory") then
				info.outcome = "win"
			elseif pcall1(pg_root.HasClass, pg_root, "Defeat") then
				info.outcome = "loss"
			end
			if not info.outcome then
				local oc = find_by_class(pg_root, "OutcomeContainer", 6)
				local ol = oc and find_by_class(oc, "Outcome", 3) or nil
				local otxt = ol and utf8_lo(first_label_text(ol, 2):gsub("<[^>]+>", ""):match("^%s*(.-)%s*$") or "") or ""
				if otxt:find("^victory") or otxt:find("^побед") then
					info.outcome = "win"
				elseif otxt:find("^defeat") or otxt:find("^пораж") then
					info.outcome = "loss"
				end
			end

			local mid_p = find_by_class(pg_root, "MatchIDValue", 7)
			if mid_p then
				local mt = first_label_text(mid_p, 2)
				local mm = mt:match("(%d%d%d%d%d%d%d%d%d+)")
				if mm then info.pg_mid = mm end
			end

			local dur_c = find_by_class(pg_root, "GameDuration", 6)
			if dur_c then
				local gv = find_by_class(dur_c, "GameValue", 3)
				local sec = gv and parse_mmss(first_label_text(gv, 2)) or nil
				if sec and sec >= 30 and sec <= 14400 then info.dur = sec end
			end

			local asc = pcall1(pg_root.FindChildTraverse, pg_root, "AscensionBadge") or find_by_class(pg_root, "GameAscension", 6)
			if asc then
				local av = find_by_class(asc, "AscensionValue", 3)
				local av_n = av and parse_int_label(first_label_text(av, 2)) or nil
				if av_n and av_n >= 1 and av_n <= 6 then info.diff = av_n end
				if info.diff <= 1 then
					local al = find_by_class(asc, "AscensionLabel", 3)
					local d_t = al and diff_from_text(utf8_lo(first_label_text(al, 2))) or 0
					if d_t > 0 then info.diff = d_t end
				end
			end

			local rrows = collect_by_class(pg_root, "PostGameRoundRow", 7)
			if #rrows > 0 then
				local last_r = rrows[#rrows]
				local en_p = find_by_class(last_r, "EncounterName", 3)
				local en_t = en_p and (first_label_text(en_p, 2):gsub("<[^>]+>", ""):match("^%s*(.-)%s*$") or "") or ""
				if en_t ~= "" then info.last_stage = en_t end
			end

			local cards = collect_by_class(pg_root, "PostGameHeroCard", 6)
			local best_card, best_score = nil, -1
			for _, card in ipairs(cards) do
				local score = 0
				if pcall1(card.HasClass, card, "LocalPlayer") or find_by_class(card, "LocalPlayer", 3) ~= nil then
					score = score + 100
				end
				local pn_p = pcall1(card.FindChildTraverse, card, "PlayerName") or find_by_class(card, "HeroCardPlayerName", 4)
				if pn_p and pers_lo ~= "" then
					local pn_lo = utf8_lo(first_label_text(pn_p, 3):gsub("<[^>]+>", ""):match("^%s*(.-)%s*$") or "")
					if pn_lo ~= "" and (pn_lo == pers_lo or (#pers_lo >= 3 and pn_lo:find(pers_lo, 1, true) ~= nil)) then
						score = score + 60
					end
				end
				local hn_p = find_by_class(card, "HeroName", 4)
				if hn_p then
					local hn_lo = utf8_lo(first_label_text(hn_p, 2):gsub("<[^>]+>", ""):match("^%s*(.-)%s*$") or "")
					if hero_text_matches(hn_lo) then score = score + 40 end
				end
				if score > best_score then
					best_score = score
					best_card = card
				end
			end
			if best_card and (best_score > 0 or #cards == 1) then
				parse_hero_card(best_card)
			end
		end

		if not info.outcome then
			local pm = pcall1(dash.FindChildTraverse, dash, "DarkCarnivalProgressMain")
			if pm and panel_fully_visible(pm) then
				local cur = pm
				for _ = 1, 4 do
					if not cur then break end
					if pcall1(cur.HasClass, cur, "DidWin") then info.outcome = "win"; info.has_dc_pg = true; break end
					if pcall1(cur.HasClass, cur, "DidLose") then info.outcome = "loss"; info.has_dc_pg = true; break end
					cur = pcall1(cur.GetParent, cur)
				end
			end
		end
	end

	info.dc_result = info.outcome

	if not info.outcome and Engine and Engine.IsInGame and Engine.IsInGame() == true then
		local eng_o = read_engine_outcome(true)
		if eng_o then info.outcome = eng_o end
	end

	local empty = {
		outcome = nil, dmg = 0, boss_dmg = 0, heal = 0, dur = 0, diff = 0,
		kills = 0, deaths = 0, gold = 0,
		has_dmg = false, has_heal = false, has_kills = false, has_deaths = false, has_gold = false,
		has_col = false, has_dc_pg = false, pg_mid = info.pg_mid, last_stage = nil,
	}

	if want_mid_s and info.pg_mid and info.pg_mid ~= want_mid_s then
		return empty
	end
	local mid_exact = (want_mid_s ~= nil and info.pg_mid ~= nil and info.pg_mid == want_mid_s)

	if not mid_exact and expect_diff and expect_diff > 0 and info.diff > 0 and info.diff ~= expect_diff then
		return empty
	end

	if not mid_exact and expect_dur and expect_dur > 90 and info.dur > 0 and math.abs(info.dur - expect_dur) > math.max(240, expect_dur * 0.40) then
		return empty
	end
	if not info.has_dc_pg and not info.has_col and info.dmg == 0 and info.dur == 0 and info.kills == 0 then
		info.diff = 0
	end
	return info
end

