B.oracle_core = {item_kaya_and_sange = true, item_ultimate_scepter = true, item_octarine_core = true,
	item_bloodstone = true, item_shivas_guard = true, item_dc_spell_prism = true, item_dc_timeless_relic = true}

function B.plan_keep(c, id, counts, offers)
	if B.wanted(id) then return true end
	local p = c and c.six
	if p and p.flexible then
		local required = B.same_count(p.required, id)
		if required > 0 and B.same_count(counts or p.counts, id) <= required and not ((c.round or 0) >= 11 and B.EARLY_JUNK[id]) then return true end
	end
	for _, card in ipairs(offers or {}) do
		if card.pinned and card.item and (B.same_item(id, card.item) or B.is_part_of(id, card.item)) then return true end
	end
	return false
end

function B.route_replaceable(name, slot, cost, filled, card, offers, targets)
	if slot >= 6 or filled ~= 0 or cost > 2100 or B.wanted(name) or B.target_relic(name)
		or targets[name] or B.is_part_of(name, card.item, 1) then return false end
	for _, o in ipairs(offers or {}) do
		if o.pinned and (o.item == name or B.is_part_of(name, o.item, 1)) then return false end
	end
	return (name == "item_yasha" and (hero_key() == "oracle" or B.route_skip({item = name}))) or B.EARLY_JUNK[name] or (B.is_raw_component(name) and cost <= 1600)
end

function B.extract_destination(hero, source, view, counts, ids)
	for _, cell in ipairs(view and view.cells or {}) do
		local item = cell.slot <= 5 and NPC.GetItemByIndex(hero, cell.slot)
		local idx = item and Entity.GetIndex(item)
		if idx and idx ~= source and counts[idx] and not (B.extract_locks and B.extract_locks[idx]) then
			for _, sock in ipairs(cell.sockets or {}) do
				if sock.empty and sock.index < counts[idx] and not (ids[idx] and ids[idx][sock.index]) then
					return idx, sock.index
				end
			end
		end
	end
end

function B.settle_extract_locks()
	if not (B.extract_locks and next(B.extract_locks)) then return end
	local _, _, _, ids = B.AUG.read_affix_manager(B.game_mode())
	for idx, lock in pairs(B.extract_locks) do
		for _, aff in pairs(ids[idx] or {}) do
			if aff == lock.aff_idx then B.extract_locks[idx] = nil end
		end
	end
end

function B.extract_step(job, t)
	local hero = Heroes.GetLocal()
	local item = hero and NPC.GetItemByIndex(hero, job.extract_slot)
	if not item or Entity.GetIndex(item) ~= job.item_idx then return false end
	local _, slotted, counts, ids = B.AUG.read_affix_manager(B.game_mode())
	local src = ids[job.item_idx] or {}
	if not job.clicked then return src[job.socket_idx] == job.aff_idx end
	if not counts[job.item_idx] or src[job.socket_idx] then return true end
	if slotted[job.aff_idx] then
		if grid_open() then B.schedule_close_grid(t, 0.10) end
		buyer.tool_job = nil
	elseif not job.sent then
		local name = affix_set()[job.aff_idx]
		if not name then return true end
		if B.block_auto_affix(name) then buyer.tool_job = nil return false end
		local dest, slot = B.extract_destination(hero, job.item_idx, read_grid(true), counts, ids)
		if dest then
			pcall(net.send, "dark_carnival_move_affix", {{"affix", job.aff_idx}, {"dest_item", dest}, {"dest_slot", -1}, {"dest_socket", slot}})
			job.sent = true
		end
	end
	return true
end

function B.extract_tool_step(job, t)
	if t > job.until_t or Heroes.GetLocal() ~= job.hero then
		if grid_open() then B.schedule_close_grid(t, 0.10) end
		buyer.tool_job = nil
		return
	end
	if t < (job.next or 0) then return end
	job.next = t + 0.25
	if not B.extract_step(job, t) then
		if grid_open() then B.schedule_close_grid(t, 0.10) end
		buyer.tool_job = nil
		return
	end
	if job.clicked or not grid_open() or t - job.started < 0.35 then return end
	local target
	for _, cell in ipairs((read_grid(true) or {}).cells or {}) do
		if cell.slot == job.extract_slot then
			for _, sock in ipairs(cell.sockets or {}) do
				if sock.index == job.socket_idx and not sock.empty and sock.rarity == job.expected_rarity then target = sock end
			end
		end
	end
	if not (target and target.panel and target.panel:IsValid()) then
		Log.Write("[Build] Не найден подходящий слот для " .. tostring(job.tool) .. " — закрываем сетку")
		B.schedule_close_grid(t, 0.10)
		buyer.tool_job = nil
		return
	end
	local ok, result = pcall(Engine.RunScript, B.CLICK_SOCKET_JS, target.panel)
	if not ok or result == false then return end
	job.clicked = true
	B.sockets_full_sig = nil
end
