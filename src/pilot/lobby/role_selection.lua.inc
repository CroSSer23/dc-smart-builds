local function role_ranked_order(order, picked_names)
	local tanks, supports, aoe_dps, boss_dps = 0, 0, 0, 0
	for _, nm in ipairs(picked_names) do
		local pr = TEAM.hero_primary_role(nm)
		if pr == "TANK_AURA" then tanks = tanks + 1
		elseif pr == "SUPPORT_HEAL" then supports = supports + 1
		elseif pr == "CARRY_AOE" then aoe_dps = aoe_dps + 1
		else boss_dps = boss_dps + 1 end
	end
	local need
	if tanks == 0 then
		need = "TANK_AURA"
	elseif supports == 0 then
		need = "SUPPORT_HEAL"
	elseif aoe_dps <= boss_dps then
		need = "CARRY_AOE"
	else
		need = "CARRY_BOSS"
	end
	local wr_delta = {}
	if STATS and STATS.tiers then
		local rows, _, overall = STATS.tiers()
		if type(rows) == "table" then
			local base = (overall and overall.wr) or 0.5
			for _, row in ipairs(rows) do
				if type(row.hero) == "string" and type(row.wr) == "number" then
					local short = row.hero:lower():gsub("^npc_dota_hero_", "")
					wr_delta[short] = math.max(-10, math.min(20, (row.wr - base) * 100))
				end
			end
		end
	end
	local scored = {}
	local n = #order
	for i, name in ipairs(order) do
		local pr = TEAM.hero_primary_role(name)
		local sc = (TEAM.BOT_TIER_BONUS[name] or 0) + (wr_delta[name] or 0) + (1 - i / (n + 1)) * 2.0
		if pr == need then
			sc = sc + 36
		elseif (need == "CARRY_AOE" or need == "CARRY_BOSS") and (pr == "CARRY_AOE" or pr == "CARRY_BOSS") then
			sc = sc + 26
		elseif TEAM.role_score(name, need) >= 80 then
			sc = sc + 16
		end
		scored[#scored + 1] = {name = name, sc = sc, i = i}
	end
	table.sort(scored, function(a, b)
		if a.sc ~= b.sc then return a.sc > b.sc end
		return a.i < b.i
	end)
	local out = {}
	for i = 1, #scored do out[i] = scored[i].name end
	return out, need
end

local function try_pick()
	if pick.done then return end
	local cur_hid = selected_hero_id()
	if cur_hid > 0 then
		pick.done = true
		remember_selection(hero_by_id(cur_hid))
		pool_status(nil)
		return
	end
	if gc.pending == MSG.unlock_reply and now() - (gc.pending_since or 0) < 4.5 then return end
	local mode = pick_mode()
	local d5 = diff5_active()
	if d5 and not gc.known and (now() - (pick.select_started or 0) <= 15 or now() - (gc.buy_at or -100) <= 15) then
		pool_status(S.pool.d5_wait)
		return
	end
	local waiting = souvenir_wait()
	if waiting then
		pool_status(waiting)
		return
	end
	if ticket_waiting() then return end
	local order, checked, checked_all = hero_order()
	local slot, team_sz = my_slot_index()
	if not pick.current and (pick.select_started or 0) > 0 then
		local base_d = tonumber(ui.pick_delay:Get()) or 0
		local stag_ms = tonumber(ui.slot_stagger:Get()) or 600
		local stag_s = (team_sz >= 2 and #order >= 2) and ((slot - 1) * stag_ms / 1000) or 0
		local wait_s = math.max(0, base_d) + math.max(0, stag_s)
		if wait_s > 0 and now() - pick.select_started < wait_s then return end
	end
	local retry_s = math.max(1, tonumber(ui.pick_retry:Get()) or 4)
	if pick.current and now() - pick.since < retry_s then return end
	if pick.current then
		pick.tried[pick.current] = true
		Log.Write(string.format("[DCAutoplay] Пик %s не подтвердился за %.1f с", pick.current, now() - pick.since))
		local re_hid = selected_hero_id()
		if re_hid > 0 then
			pick.done, pick.current = true, nil
			remember_selection(hero_by_id(re_hid))
			pool_status(nil)
			return
		end
	end
	pick.current = nil
	local taken = teammate_picked_ids()
	local picked_names = {}
	for name in pairs(HEROES) do
		if taken[hero_id(name)] then picked_names[#picked_names + 1] = name end
	end
	local mode_tag = "list"
	if d5 then
		mode_tag = mode == 7 and "diff5/list+auto" or "diff5"
	elseif mode == 2 and #order >= 2 then
		local need_role
		order, need_role = role_ranked_order(order, picked_names)
		mode_tag = "role:" .. tostring(need_role)
	elseif mode == 3 and #order >= 2 then
		order = rotated_order(order)
		mode_tag = "rotate"
	elseif mode >= 4 and mode <= 6 then
		mode_tag = ({"souvenirs", "relics", "collection"})[mode - 3]
	end
	local detail, locked
	order, detail, locked = ranked(order)
	if mode == 7 then
		local listed, open = {}, {}
		for _, n in ipairs(order) do listed[n] = true end
		for _, n in ipairs(ORDER) do
			local hid = hero_id(n)
			if not listed[n] and not ACH.has_diff5(n) and not (hid > 0 and taken[hid]) and is_unlocked(n) then
				open[#open + 1] = n
			end
		end
		if #open > 1 then open = role_ranked_order(open, picked_names) end
		local merged = {}
		for i, n in ipairs(order) do merged[i] = n end
		for _, n in ipairs(open) do merged[#merged + 1] = n end
		order = merged
	end
	local sig = mode_tag .. "|" .. table.concat(order, ",")
	if pick.last_order ~= sig then
		pick.last_order = sig
		Log.Write(string.format("[DCAutoplay] Порядок пика (slot=%d/%d, mode=%s): %s",
			slot, team_sz, mode_tag, #order > 0 and table.concat(order, ",") or "(пусто)"))
	end
	local strict = d5 or (mode >= 4 and mode <= 6)
	local passes = (mode == 4 or d5 or (strict and gc.known)) and 1 or 2
	for pass = 1, passes do
		for index, name in ipairs(order) do
			local hid = hero_id(name)
			if not pick.tried[name] and not (hid > 0 and taken[hid]) and (not d5 or not ACH.has_diff5(name))
				and (pass == 2 or is_unlocked(name)) then
				pool_status(nil)
				local row = detail and detail[index]
				if row then
					Log.Write(string.format("[DCAutoplay] %s · именные сувениры %d, подходящие реликвии %d", name, row.unique, row.relics))
				end
				pick.current, pick.since = name, now()
				gc.saved = false
				Log.Write(string.format("[DCAutoplay] Авто-пик героя: %s (slot=%d/%d, mode=%s%s)", name, slot, team_sz, mode_tag,
					pass == 2 and ", GC-данные неполные — берём по списку галочек" or ""))
				pcall(Engine.ExecuteCommand, "dota_select_hero npc_dota_hero_" .. name)
				return
			end
		end
	end
	if (d5 or mode == 4) and now() - (pick.select_started or 0) > 15 and gc.pending ~= MSG.unlock_reply then
		for _, name in ipairs(mode == 4 and rotated_order(ORDER) or (mode == 7 and #(checked_all or {}) == 0) and ORDER or checked_all or {}) do
			local hid = hero_id(name)
			if not pick.tried[name] and not (hid > 0 and taken[hid]) and is_unlocked(name) then
				pool_status(nil)
				pick.current, pick.since = name, now()
				gc.saved = false
				Log.Write(string.format("[DCAutoplay] Авто-пик героя: %s (slot=%d/%d, mode=%s, нет доступных целей — берём из списка)", name, slot, team_sz, mode_tag))
				pcall(Engine.ExecuteCommand, "dota_select_hero npc_dota_hero_" .. name)
				return
			end
		end
	end
	if mode == 4 then
		if #order > 0 then
			pool_status(S.pool.sv_none)
		elseif (locked or 0) == 0 then
			pool_status(S.pool.sv_done)
		elseif gc.known then
			pool_status(S.pool.sv_locked)
		else
			pool_status(S.pool.sv_wait)
		end
	elseif strict then
		if d5 and not gc.known then
			pool_status(S.pool.d5_nodata)
		elseif d5 and #order == 0 and ((checked or 0) > 0 or mode == 7) then
			pool_status(S.pool.d5_cleared)
		elseif d5 and #order > 0 then
			pool_status(unlock_status(taken) or S.pool.d5_none)
		elseif #order == 0 and mode ~= 7 then
			pool_status(S.pool.empty)
		else
			pool_status(S.pool.none)
		end
	end
end

