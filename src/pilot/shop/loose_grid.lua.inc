function B.release_extracted(t, handles)
	local hero = Heroes.GetLocal()
	if not hero then return end
	local _, slotted, counts, ids = B.AUG.read_affix_manager(B.game_mode())
	local hosts = B.affix_hosts or {}
	B.affix_hosts = hosts
	B.freed_affixes = B.freed_affixes or {}
	local mine = {}
	for slot = 0, 14 do
		local item = NPC.GetItemByIndex(hero, slot)
		if item then mine[Entity.GetIndex(item)] = item end
	end
	for index, item in pairs(mine) do
		for socket, id in pairs(ids[index] or {}) do
			if handles[id] then
				hosts[id] = {ent = handles[id], item = item, index = index, socket = socket}
				B.freed_affixes[id] = nil
			end
		end
	end
	for id, row in pairs(hosts) do
		if handles[id] ~= row.ent then
			hosts[id], B.freed_affixes[id] = nil, nil
		elseif slotted[id] or mine[row.index] ~= row.item or not counts[row.index] then
			row.missing = nil
		elseif not row.missing then
			row.missing = t
			B.loose_rescan_at = math.min(B.loose_rescan_at or t, t + 0.5)
		elseif t - row.missing >= 0.5 then
			hosts[id], B.freed_affixes[id] = nil, row.ent
			if B.slotted_affixes then B.slotted_affixes[id] = nil end
			if B.filled_socks then B.filled_socks[row.index .. ":" .. row.socket] = nil end
			B.sockets_full_sig, B._inv_grid_c = nil, nil
			B.shop_new_affixes = B.shop_new_affixes or {}
			B.shop_new_affixes[#B.shop_new_affixes + 1] = id
			Log.Write("[Build] Affix left its socket, free to place again: " .. tostring(Ability.GetName(row.ent)))
		end
	end
end

function B.try_auto_socket_loose(sync_only)
	if buyer.pending_tool or buyer.tool_job or buyer.socket or B.socket_move or B.close_grid_plan then return end
	local t = os.clock()
	if t < (B.loose_next or 0) then return end
	local gopen = grid_open()
	local active_ui = gopen or shop_open()
	local has_q = (B.loose_queue and #B.loose_queue > 0) and not (B.sockets_full_sig and B.sockets_full_sig == B.last_inv_sig)
	B.loose_next = t + (gopen and 0.30 or (sync_only and 0.90 or (active_ui and 0.30 or (has_q and 1.1 or 2.5))))
	if not sync_only and not active_ui then
		local sh_w = __require("assets.dc_shared")
		if sh_w.wheels_busy and sh_w.wheels_busy() then return end
	end
	if not sync_only and not active_ui and B.seen_affixes ~= nil then
		local sh_al = __require("assets.dc_shared")
		local in_al = sh_al and sh_al.in_airlock
		if in_al == nil then
			local gh = find("DarkCarnivalGameHUD")
			if gh then
				local ok_al, v_al = pcall(B._pclass, gh, "Airlock")
				in_al = ok_al and v_al == true
			end
		end
		if not in_al then
			local sig_now = B.inv_signature()
			if sig_now ~= "" and sig_now == B.last_inv_sig and not has_q and t < (B.loose_rescan_at or 0) then
				return
			end
			B.loose_rescan_at = t + 6
		end
	end
	local handles = {}
	local cur = affix_set(handles)
	if not B.seen_affixes then
		B.loose_queue = {}
		B.shop_new_affixes = {}
		local hk0 = hero_key():lower()
		local hp0 = hk0 ~= "" and ("item_dark_carnival_affix_" .. hk0 .. "_") or nil
		for idx, nm in pairs(cur) do
			local is_hero_aff = (not hp0) or (nm:sub(1, #hp0) == hp0)
			local is_gen_aff = nm:find("^item_dark_carnival_affix_item_") ~= nil
				or nm:find("^item_dark_carnival_affix_support_") ~= nil
				or nm:find("^item_dark_carnival_affix_event_npc_") ~= nil
				or nm:find("^item_dark_carnival_affix_relic_") ~= nil
			if (is_hero_aff or is_gen_aff) and not (B.slotted_affixes and B.slotted_affixes[idx] == handles[idx])
				and not B.block_auto_affix(nm) then
				B.loose_queue[#B.loose_queue + 1] = idx
			end
		end
	else
		B.loose_queue = B.loose_queue or {}
		B.shop_new_affixes = B.shop_new_affixes or {}
		for idx in pairs(cur) do
			if B.seen_affixes[idx] ~= handles[idx] then
				if sync_only then
					B.shop_new_affixes[#B.shop_new_affixes + 1] = idx
				else
					B.loose_queue[#B.loose_queue + 1] = idx
				end
			end
		end
	end
	B.seen_affixes = handles
	B.release_extracted(t, handles)
	if sync_only then return end

	local kept, queued = {}, {}
	for _, idx in ipairs(B.loose_queue) do
		if cur[idx] and not queued[idx] and not (B.slotted_affixes and B.slotted_affixes[idx] == handles[idx]) then
			kept[#kept + 1], queued[idx] = idx, true
		end
	end
	B.loose_queue = kept

	local open = grid_open()
	local view = open and read_grid() or nil
	if open then
		B.loose_grid_since = B.loose_grid_since or t
		local age = t - B.loose_grid_since
		if not view then
			if age >= 2.2 then
				B.loose_grid_since = nil
				B.schedule_close_grid(t, 0.05)
			end
			return
		end
		if not view.advice and view.placing then
			view.advice = socket_advice(view, hero_profile(B.stats_view()))
		end
		if not view.placing then
			if age >= 0.80 then
				local grid = find("InventoryAugmentGrid")
				if grid and t >= (B.grid_pick_block or 0) and not shop_open() then
					B.grid_pick_block, B.loose_grid_since = t + 20, t
					B.grid_pick_n = (B.grid_pick_n or 0) + 1
					pcall(Engine.RunScript, B.loose_aug_js(B.grid_pick_n - 1), grid)
					Log.Write("[Build] Selecting stash affix inside socket grid")
					return
				end
				B.loose_grid_since = nil
				B.schedule_close_grid(t, 0.05)
			end
			return
		end
		if view.placing.eldritch or (view.placing.rarity and view.placing.rarity < 0) then
			if age >= 1.2 then
				Log.Write("[Build] Пропускаем проклятую (Eldritch) примочку — закрываем окно сокетов")
				B.loose_grid_since = nil
				B.loose_next = t + 2.5
				B.schedule_close_grid(t, 0.05)
			end
			return
		end
		if age < 0.45 then return end
		local adv = view.advice
		if not (adv and adv.kind == "place" and adv.target and adv.target.cell and adv.target.sock) then
			if age >= 2.2 then
				B.sockets_full_sig = B.inv_signature()
				B.loose_grid_since = nil
				B.loose_next = t + 2.0
				B.schedule_close_grid(t, 0.05)
			end
			return
		end
		local hero = Heroes.GetLocal()
		local item = hero and NPC.GetItemByIndex(hero, adv.target.cell.slot)
		if not item or not B.socket_host(Ability.GetName(item)) or t < (B.socket_retry_at or 0) then return end
		local sock = adv.target.sock
		local pkey = (view.placing.ability or "") .. "|" .. (view.placing.title or "")
		if not B.loose_pick or B.loose_pick.key ~= pkey or t > B.loose_pick.until_t then
			B.loose_pick = {key = pkey, n = 0, until_t = t + 90}
		end
		local affix = B.local_scroll(hero, view.placing)
		local want = B.affix_name(view.placing)
		local ab = (view.placing.ability or ""):lower():gsub("_dc_", "_"):gsub("_dc$", "")
		want = want and want:lower()
		if not affix and (want or ab ~= "") then
			for idx, nm in pairs(cur) do
				local short = nm:gsub("^item_dark_carnival_affix_", ""):gsub("_dc_", "_"):gsub("_dc$", "")
				if (nm == want or (not want and (short == ab or short:sub(1, #ab + 1) == ab .. "_")))
					and not (B.slotted_affixes and B.slotted_affixes[idx] == handles[idx])
					and ((B.loose_miss or {})[idx] or 0) < 6 then
					if affix then affix = nil break end
					affix = handles[idx]
				end
			end
		end
		local mode
		repeat
			B.loose_pick.n = B.loose_pick.n + 1
			mode = ({"net", "gear", "cell"})[B.loose_pick.n]
		until not mode or (mode == "net" and affix and ((B.loose_miss or {})[Entity.GetIndex(affix)] or 0) == 0) or (mode ~= "net" and sock.panel)
		if not mode then
			Log.Write("[Build] Loose affix prompt unanswered, closing socket grid")
			B.loose_grid_since = nil
			B.loose_next = t + 2.0
			B.schedule_close_grid(t, 0.05)
			return
		end
		B.place_socket(nil, view.placing, affix, item, sock, mode ~= "net" and sock.panel or nil, t, mode == "cell" and B.CLICK_CELL_JS or nil)
		return
	end

	B.loose_grid_since = nil
	B.slotted_affixes = B.slotted_affixes or {}

	local hero = Heroes.GetLocal()
	if not (hero and Entity.IsAlive(hero)) then return end
	local hk = hero_key():lower()
	local hero_pref = hk ~= "" and ("item_dark_carnival_affix_" .. hk .. "_") or nil

	local gview = read_grid(true)
	local available, filled_hero_total = {}, 0
	local filled_total = 0
	local filled_by_ab = {}
	if gview and gview.cells then
		for _, cell in ipairs(gview.cells) do
			local it_c = NPC.GetItemByIndex(hero, cell.slot)
			for _, sk in ipairs(cell.sockets or {}) do
				if sk.empty then
					if it_c and cell.slot <= 5 and B.socket_host(Ability.GetName(it_c)) then
						available[#available + 1] = {item = it_c, slot = cell.slot, sock = sk, sockets = cell.sockets}
					end
				else
					filled_total = filled_total + 1
					if sk.ability and sk.ability ~= "" then
						local la = sk.ability:lower():gsub("_dc$", "")
						filled_by_ab[la] = (filled_by_ab[la] or 0) + 1
						if hk ~= "" and la:find("^" .. hk .. "_") then
							filled_hero_total = filled_hero_total + 1
						end
					end
				end
			end
		end
	end

	for idx, ent in pairs(B.slotted_affixes) do
		if handles[idx] ~= ent then B.slotted_affixes[idx] = nil end
	end
	for _, idx in ipairs(B.shop_new_affixes or {}) do
		if cur[idx] and not queued[idx] and not B.slotted_affixes[idx] then
			B.loose_queue[#B.loose_queue + 1], queued[idx] = idx, true
		end
	end
	B.shop_new_affixes = {}
