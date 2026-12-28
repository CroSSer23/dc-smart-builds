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
			if B.sock_memory then B.sock_memory[row.index .. ":" .. row.socket] = nil end
			B.sockets_full_sig = nil
			B.shop_new_affixes = B.shop_new_affixes or {}
			B.shop_new_affixes[#B.shop_new_affixes + 1] = id
			Log.Write("[Build] Affix left its socket, free to place again: " .. tostring(Ability.GetName(row.ent)))
		end
	end
end

function B.forget_prompts(keep_cursed)
	local stash = {}
	for pos, why in pairs(keep_cursed and B.stash_seen or {}) do
		if why == "cursed" then stash[pos] = why end
	end
	B.loose_judged, B.prompt_failed, B.stash_seen, B.stash_open = {}, {}, stash, nil
	B.loose_open_tries, B.loose_pick = {}, nil
end

function B.judge_prompt(why)
	if B.stash_open and B.stash_open.shown then
		local tries = B.loose_open_tries or {}
		if why == "cursed" and tries.tray then tries.tray = math.max(0, tries.tray - 1) end
		B.stash_seen[B.stash_open.pos], B.stash_open = why, nil
	end
end

function B.note_misfit(aug, view, hero, t)
	for _, cell in ipairs(hero and view.cells or {}) do
		local item = cell.slot <= 5 and NPC.GetItemByIndex(hero, cell.slot)
		local name = item and Ability.GetName(item)
		for _, sock in ipairs(name and B.socket_host(name) and cell.sockets or {}) do
			if sock.held and B.socket_score(0, aug, cell.sockets, sock, name, true, item) then B.no_fit_until = t + 120 end
		end
	end
end

function B.panel_note(p)
	local function get(name)
		local ok, v = pcall(function() return p[name](p) end)
		return ok and v or nil
	end
	local cls = p and get("GetClassList")
	cls = type(cls) == "table" and table.concat(cls, " ") or tostring(cls or "")
	return p and string.format("%s#%s[%s]", tostring(get("GetPanelType")), tostring(get("GetID")), cls:sub(1, 160)) or "none"
end

function B.prompt_note(placing, pick, total, rows, item, sock)
	local button, cell
	pcall(function()
		for i = 0, sock.panel:GetChildCount() - 1 do
			local ch = sock.panel:GetChild(i)
			local kind = ch:IsVisible() and ch:GetPanelType()
			if kind == "Button" or kind == "TextButton" then button = ch break end
		end
		local p = sock.panel:GetParent()
		for _ = 1, 6 do
			if not p or p:HasClass("InventoryCell") or p:HasClass("AutoSocketTarget") then break end
			p = p:GetParent()
		end
		cell = p
	end)
	local ids = {}
	for id in pairs(pick.tried) do ids[#ids + 1] = id end
	table.sort(ids)
	local usable = {}
	for i, row in ipairs(rows) do usable[i] = row.idx .. ":" .. ((B.loose_miss or {})[row.idx] or 0) end
	return string.format(": title=%s ability=%s rarity=%s candidates=%d usable(id:misses)=%s tried=%s item=%s socket=%d gear=%s button=%s cell=%s",
		tostring(placing.title), tostring(placing.ability), tostring(placing.rarity), total, table.concat(usable, ","), table.concat(ids, ","), Ability.GetName(item), sock.index,
		B.panel_note(sock.panel), B.panel_note(button), B.panel_note(cell))
end

function B.try_auto_socket_loose(sync_only)
	if buyer.pending_tool or buyer.tool_job or buyer.socket or B.socket_move or B.close_grid_plan then return end
	local t = os.clock()
	if t < (B.loose_next or 0) then return end
	local gopen = grid_open()
	local active_ui = gopen or shop_open()
	local has_q = (B.loose_queue and #B.loose_queue > 0) and not (B.sockets_full_sig and B.sockets_full_sig == B.last_inv_sig)
	B.loose_next = t + (gopen and 0.30 or (sync_only and 0.90 or (active_ui and 0.30 or (has_q and 1.1 or 2.5))))
	local visit = dialog and dialog.npc == SHOPKEEPER and dialog.opened
	if visit and visit ~= B.loose_visit then
		local round = B.current_round() or 0
		if round == 0 or round ~= B.loose_round then B.forget_prompts() end
		B.loose_visit, B.loose_round = visit, round
	end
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
				for pos, why in pairs(B.stash_seen or {}) do
					if why == "silent" then B.stash_seen[pos] = nil end
				end
				if B.loose_open_tries then B.loose_open_tries.tray = nil end
				B.loose_judged = nil
				if B.loose_pick and B.loose_pick.n >= 4 then B.loose_pick = nil end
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
		local pkey = (view.placing.ability or "") .. "|" .. (view.placing.title or "")
		if B.stash_open and not B.stash_open.shown then
			if t - B.stash_open.t <= 4 then
				B.stash_open.shown, B.stash_seen[B.stash_open.pos] = true, "shown"
			else
				B.stash_open = nil
			end
		end
		if view.placing.eldritch or (view.placing.rarity and view.placing.rarity < 0) then
			if age >= 1.2 then
				Log.Write("[Build] Пропускаем проклятую (Eldritch) примочку — закрываем окно сокетов")
				B.judge_prompt("cursed")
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
				B.note_misfit(view.placing, view, Heroes.GetLocal(), t)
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
		local pick, judged = B.loose_pick, B.loose_judged and B.loose_judged[pkey]
		if not pick or pick.key ~= pkey or (t > pick.until_t and not judged) then
			pick = {key = pkey, n = judged and 3 or 0, tried = {}, until_t = t + 90}
			B.loose_pick = pick
		end
		local failed = B.prompt_failed or {}
		B.prompt_failed = failed
		local own = B.local_scroll(hero, view.placing)
		local rows, total = B.loose_matches(hero, view.placing, cur, handles)
		if own then rows, total = {{idx = Entity.GetIndex(own), ent = own}}, math.max(total, 1) end
		local affix, mode = #rows == 1 and rows[1].ent or nil, nil
		for _, row in ipairs(rows) do
			if pick.tried[row.idx] ~= row.ent and failed[row.idx] ~= row.ent and ((B.loose_fail or {})[row.idx] or 0) <= t then
				pick.n, pick.tried[row.idx], pick.until_t = 1, row.ent, t + 90
				affix, mode = row.ent, "net"
				break
			end
		end
		while not mode and pick.n < 4 do
			pick.n = math.max(pick.n, 1) + 1
			mode = sock.panel and ({[2] = "gear", [3] = "cell"})[pick.n]
		end
		if not mode then
			B.judge_prompt("failed")
			B.loose_judged = B.loose_judged or {}
			B.loose_judged[pkey] = true
			for idx, ent in pairs(pick.tried) do failed[idx] = ent end
			B.prompt_logged = B.prompt_logged or {}
			local note = t >= (B.prompt_logged[pkey] or 0) and B.prompt_note(view.placing, pick, total, rows, item, sock) or ""
			if note ~= "" then B.prompt_logged[pkey] = t + 60 end
			Log.Write("[Build] Loose affix prompt unanswered, closing socket grid" .. note)
			B.loose_grid_since = nil
			B.loose_next = t + 2.0
			B.schedule_close_grid(t, 0.05)
			return
		end
		B.place_socket(nil, view.placing, affix, item, sock, mode ~= "net" and sock.panel or nil, t, mode == "cell" and B.CLICK_CELL_JS or nil)
		if B.socket_move then B.socket_move.prompt = true end
		return
	end

	B.loose_grid_since = nil
	if B.stash_open and B.stash_open.shown then B.stash_open = nil end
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
					if not sk.held then filled_total = filled_total + 1 end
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

	local fresh, known = false, B.loose_socks ~= nil
	B.loose_socks = B.loose_socks or {}
	for _, row in ipairs(available) do
		local key = Entity.GetIndex(row.item) .. ":" .. row.sock.index
		if B.loose_socks[key] ~= row.item then B.loose_socks[key], fresh = row.item, known end
	end
	if fresh then B.forget_prompts(true) end

	for idx, ent in pairs(B.slotted_affixes) do
		if handles[idx] ~= ent then B.slotted_affixes[idx] = nil end
	end
	for _, idx in ipairs(B.shop_new_affixes or {}) do
		if cur[idx] and not queued[idx] and not B.slotted_affixes[idx] then
			B.loose_queue[#B.loose_queue + 1], queued[idx] = idx, true
		end
	end
	B.shop_new_affixes = {}
