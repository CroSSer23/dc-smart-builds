function B.cleanse_target(state)
	if not (ui.cleanse and ui.cleanse:Get()) then return end
	local hero = Heroes.GetLocal()
	if not hero then return end
	local aff, _, counts, ids = B.AUG.read_affix_manager(B.game_mode())
	local best
	for slot = 0, 5 do
		local host = NPC.GetItemByIndex(hero, slot)
		local idx = host and Entity.GetIndex(host)
		for socket = 0, (idx and counts[idx] or 0) - 1 do
			local raw = aff[idx] and aff[idx][socket]
			local id = ids[idx] and ids[idx][socket]
			if id and B.AUG.curse_id(raw) and not (buyer.cleanse_paid and buyer.cleanse_paid[id]) then
				local priority = raw:find("item_gold_cost", 1, true) and 5 or raw:find("move_speed", 1, true) and 4
					or raw:find("max_health", 1, true) and 3 or raw:find("all_stats", 1, true) and 2 or 1
				if not best or priority > best.priority then
					best = {hero = hero, host = host, id = idx, item = Ability.GetName(host), slot = slot, index = socket,
						raw = raw, affix = id, aug = {ability = raw, rarity = -1, lines = {}},
						priority = priority, key = id, cleanse = true, revision = B.tool_revision,
						name = "item_dark_carnival_socket_tool_cleanse"}
				end
			end
		end
	end
	return best
end

function B.socket_value(name, prof, v, state, price)
	if name == "item_dark_carnival_socket_tool_cleanse" then
		local job = price and price > 0 and B.cleanse_target(state)
		if not job then return 0 end
		return (B.is_final_shop() and price + 1350 or 1050) + job.priority * 100, job
	end
	local copy = name == "item_dark_carnival_socket_tool_duplicate"
	if not copy and name ~= "item_dark_carnival_socket_tool_upgrade" then return 0 end
	local hero = Heroes.GetLocal()
	if not hero then return 0 end
	local view = state and state._grid_view
	if view == nil then
		view = read_grid(true) or false
		if state then state._grid_view = view end
	end
	if view and view.cells then
		B._last_grid_snap = view
	else
		view = B._last_grid_snap
	end
	if not (view and view.cells) or view.placing then return 0 end
	local by_item = B.AUG.read_affix_manager(B.game_mode())
	local best, rank, space = nil, -1, 0
	for _, cell in ipairs(view.cells) do
		local slot = cell.slot
		local host = slot >= 0 and slot <= 5 and NPC.GetItemByIndex(hero, slot)
		local item = host and Entities.Contains(host) and Ability.GetName(host)
		if item then
			local affs = by_item[Entity.GetIndex(host)]
			local keep = B.keep_score(item, prof, v, nil)
			for _, sock in ipairs(cell.sockets) do
				if sock.empty then
					space = space + 1
				else
					local level = sock.rarity or 1
					local raw = affs and affs[sock.index] or nil
					local ab = (sock.ability and sock.ability ~= "") and sock.ability or (raw or "")
					local kind = B.AUG.classify({rarity = level, ability = ab}, raw)
					local special = kind == "extra_charge" or kind == "support_all" or kind == "support_adjacent" or kind == "active_bonus" or kind == "stat_bonus"
					if level > 0 and kind ~= "curse" and not B.block_auto_affix(raw) and not B.block_auto_affix(ab)
						and (copy or level < 8) and not B.is_other_hero_ability(ab) then
						local aug = {ability = ab, rarity = level, title = sock.title, lines = sock.lines or {}}
						local worth, main, top = augment_worth(aug, item, prof, v, state)
						worth = worth or 0
						if special then worth = math.max(worth, 1300 + level * 240) end
						if worth > 0 and (top or special or aug.fit == "great" or main or (level >= 4 and worth >= 900)) then
							local s_tier = level >= 5 or top or kind == "extra_charge" or kind == "support_all"
							local score = worth * (top and 1.38 or (s_tier and 1.35 or (main and 1.20 or 1.0))) + keep * 0.08
							if copy then score = score * (1 + math.min(level, 6) * 0.07) end
							if score > rank then
								rank = score
								best = {hero = hero, host = host, id = Entity.GetIndex(host), item = item,
									slot = slot, index = sock.index, aug = aug, worth = worth, copy = copy, s_tier = s_tier,
									revision = B.tool_revision, name = name}
							end
						end
					end
				end
			end
		end
	end
	if not best or (copy and space < 1) then return 0 end
	local n = B.owned_cap_count(state)
	local scale = n < 3 and 0.50 or (n < 5 and 0.85 or 1.15)
	local boost = best.s_tier and 1.35 or 1.0
	local value = copy and math.max(1500, best.worth * 1.25) or math.max(1150, best.worth * 0.90 + 380)
	return value * scale * boost, best
end

function B.tool_panel(job)
	local hero = Heroes.GetLocal()
	if not hero or hero ~= job.hero or job.revision ~= B.tool_revision then return end
	local host = NPC.GetItemByIndex(hero, job.slot)
	if host ~= job.host or not Entities.Contains(host) or Entity.GetIndex(host) ~= job.id
		or Ability.GetName(host) ~= job.item then return end
	if job.cleanse then
		local aff, _, _, ids = B.AUG.read_affix_manager(B.game_mode())
		local raw = aff[job.id] and aff[job.id][job.index]
		if (ids[job.id] and ids[job.id][job.index]) ~= job.affix or (raw and raw ~= "" and raw ~= job.raw) then return end
	end
	local view = read_grid(true)
	if not view or view.placing then return end
	local panel, space
	for _, cell in ipairs(view.cells) do
		if cell.slot >= 0 and cell.slot < 6 and NPC.GetItemByIndex(hero, cell.slot) then
			for _, sock in ipairs(cell.sockets) do
				if sock.empty then
					space = true
				elseif cell.slot == job.slot and sock.index == job.index and (job.cleanse and (not sock.rarity or sock.rarity < 0)
					or (not job.cleanse and sock.ability == job.aug.ability
					and sock.rarity == job.aug.rarity and sock.title == job.aug.title
					and table.concat(sock.lines or {}, "\n") == table.concat(job.aug.lines, "\n"))) then
					panel = sock.panel
				end
			end
		end
	end
	if (space or not job.copy) and panel and panel:IsValid() and (not job.ready or panel:IsVisible()) then return panel end
end

function B.prepare_tool(pick)
	local job = pick.tool_target
	if not job or job.name ~= pick.item or not ui.enable:Get() or not selfplay_on() or shop.save_target or grid_open()
		or B.socket_move or B.close_grid_plan or buyer.socket or buyer.tool_job or buyer.pending_tool
		or not pick.price or pick.price <= 0 or pick.price > gold() then return false end
	local valid, panel = pcall(B.tool_panel, job)
	if not valid or not panel then return false end
	for _, offer in ipairs(read_specials(shop.counts).offers) do
		if offer.index == pick.index and offer.item == pick.item and offer.price == pick.price then
			job.price, job.visit, job.before = pick.price, buyer.visit, affix_set()
			job.deadline = os.clock() + 5
			buyer.pending_tool = job
			return true
		end
	end
	return false
end

function B.tool_step(t)
	local job = buyer.tool_job
	if not job then return end
	if job.extract_slot ~= nil then return B.extract_tool_step(job, t) end
	if t >= job.deadline or Heroes.GetLocal() ~= job.hero or B.socket_move or B.close_grid_plan or buyer.socket then
		buyer.tool_job = nil
		if grid_open() and not B.close_grid_plan and not B.socket_move and not buyer.socket then B.schedule_close_grid(t, 0.1) end
		return
	end
	local open = grid_open()
	if not job.clicked then
		if not open or t < job.ready then return end
		local valid, panel = pcall(B.tool_panel, job)
		if not valid or not panel then return end
		job.clicked = t
		local ok, sent = pcall(Engine.RunScript, B.CLICK_SOCKET_JS, panel)
		if not ok or sent == false then buyer.tool_job = nil return end
		B.sockets_full_sig = nil
		return
	end
	if not job.copy then
		if not open or t >= job.clicked + 0.75 then
			buyer.tool_job = nil
			if open and not (read_grid(true) or {}).placing then B.schedule_close_grid(t, 0.1) end
		end
		return
	end
	local placing = open and (read_grid(true) or {}).placing
	local matching = placing and placing.rarity == job.aug.rarity and B.same_augment(job.aug, placing)
	local spawned = B.affix_name(job.aug) and B.local_scroll(job.hero, job.aug, job.before)
	if matching or (not open and spawned) then
		buyer.socket = {aug = job.aug, before = job.before, started = t, until_t = t + 3,
			tool_visit = job.visit, tool_hero = job.hero, ui_only = not spawned}
		buyer.tool_job = nil
	end
end

do
	local shared = __require("assets.dc_shared")
	local pending

	local function inventory()
		if not Engine.IsInGame() or Engine.GetLevelNameShort() ~= "camp" then return end
		local hero = Heroes.GetLocal()
		if not (hero and Entities.Contains(hero)) then return end
		local counts = {}
		for slot = 0, 8 do
			local it = NPC.GetItemByIndex(hero, slot)
			if it then
				if not Entities.Contains(it) then return end
				local id = Ability.GetName(it)
				if type(id) ~= "string" or id == "" then return end
				counts[id] = (counts[id] or 0) + 1
			end
		end
		return counts, hero
	end

	function B.wr_end(status, check, spent)
		local p = pending
		if not p then return end
		local actual
		if check and p.before then
			local ok, now, hero = pcall(inventory)
			if ok and now and hero == p.hero then
				for _, id in ipairs({p.selected, p.part}) do
					if (now[id] or 0) > (p.before[id] or 0) then actual = id break end
				end
				if not actual and p.price and B.loose_affix_n(now) > B.loose_affix_n(p.before) then actual = p.selected end
			end
		end
		if not actual and p.price and status == "spent" and tonumber(spent) and math.abs(spent - p.price) <= math.max(40, p.price * 0.12) then
			actual = p.selected
		end
		if not actual and status == "spent" then
			p.settling = true
			return
		end
		pending = nil
		pcall(shared.wr_confirm, p.token, actual, actual and "confirmed" or status)
	end

	function B.wr_settle()
		if pending and pending.settling then B.wr_end("unverified", true) end
	end

	function B.wr_begin(pick, part, reason)
		B.wr_end("unverified", true)
		if not shared then return end
		shared.wr_trial = B.veno_d5 and B.veno_d5() or false
		if not (shared.wr_choice and shared.wr_confirm) then return end
		local selected = pick and pick.item
		if not pick then selected = "reroll"
		elseif pick.unknown_craft then selected = "unknown_craft"
		elseif pick.aug and pick.aug.ability then selected = "scroll:" .. tostring(pick.aug.ability)
		elseif pick.kind == "life" then selected = "life"
		elseif type(selected) ~= "string" or selected == "" then return end
		local ids, sp = {}, shop.specials or {}
		for _, rows in ipairs({shop.offers or {}, sp.offers or {}, sp.crafts or {}}) do
			for _, row in ipairs(rows) do
				if not row.synthetic and not row.unknown_craft and type(row.item) == "string" and row.item ~= "" then
					ids[#ids + 1] = row.item
				end
			end
		end
		for _, row in ipairs(sp.scrolls or {}) do
			if row.aug and row.aug.ability then ids[#ids+1] = "scroll:" .. tostring(row.aug.ability) end
		end
		if sp.life then ids[#ids+1] = "life" end
		local p = {selected = selected, part = part and part.item}
		if selected:find("^scroll:") or selected == "life" or (pick and pick.kind == "offer") then p.price = tonumber(pick.cost or pick.price) end
		if pick then
			local ok, counts, hero = pcall(inventory)
			if ok then p.before, p.hero = counts, hero end
			if p.part then reason = reason .. ":" .. tostring(p.part) end
		end
		local ok, token = pcall(shared.wr_choice, "item", ids, selected, reason)
		if ok and token ~= nil then
			p.token = token
			pending = p
		end
	end

	function B.wr_reroll(way, cost)
		pcall(B.wr_begin, nil, nil, way == 1 and "reroll" or "reroll_retry")
		local ok, sent = pcall(B.trigger_reroll, way, cost)
		if not (ok and sent) then B.wr_end("failed") return false end
		return true
	end
end

