function B.final_missed(job, idx, t)
	local old = B.final_unplaced
	B.final_unplaced = {job = job, idx = idx, hero = Heroes.GetLocal(), at = t, n = (old and old.n or 0) + (old and old.job == job and 0 or 1)}
end

function B.final_placed()
	local old = B.final_unplaced
	B.final_unplaced = old.n and old.n > 1 and {hero = old.hero, at = old.at, n = old.n - 1} or nil
end

function B.check_socket_moves(t)
	local move = B.socket_move
	if not move or t < (B.socket_check_at or 0) then return end
	B.socket_check_at = t + 0.25
	local expired = t >= move.until_t
	local hero = Heroes.GetLocal()
	local item_ok = move.item ~= nil and Entities.Contains(move.item)
	local affix = move.idx and B.live_affix(move.idx, move.affix, move.name)
	local view, filled, in_inv
	if item_ok and hero then
		local ok, grid = pcall(read_grid, true)
		view = ok and grid or nil
		for _, cell in ipairs(view and view.cells or {}) do
			if NPC.GetItemByIndex(hero, cell.slot) == move.item then
				for _, sock in ipairs(cell.sockets or {}) do
					if sock.index == move.index then
						filled = sock.empty == false and (move.idx ~= nil or B.same_augment(move.aug, sock))
						move.seen_empty = sock.empty == true and t or nil
						break
					end
				end
				break
			end
		end
	end
	if affix and hero then
		in_inv = false
		for slot = 0, 14 do
			if NPC.GetItemByIndex(hero, slot) == affix then in_inv = true break end
		end
	end
	if not filled and not in_inv and (B.tool_revision or 0) ~= (move.rev0 or 0) then
		local emp = B.grid_empty_sockets(view)
		filled = emp >= 0 and emp < (move.emp0 or -1)
		move.elsewhere = filled and move.seen_empty == t and t or nil
	end
	local state
	local live = move.idx and move.affix and Entity.Get and Entity.Get(move.idx)
	local owner = affix and Entity.GetOwner(affix)
	local host = false
	if owner and owner ~= move.item and hero and not in_inv then
		for slot = 0, 8 do
			if NPC.GetItemByIndex(hero, slot) == owner then host = true break end
		end
	end
	if not item_ok then
		state = "lost"
	elseif move.idx then
		if owner and owner == move.item then
			state = "landed"
		elseif live and live ~= move.affix then
			state = "recycled"
		elseif host then
			state = "elsewhere"
		elseif hero and not in_inv then
			if filled then state = "landed" elseif expired then state = move.inv and "left" or "missed" end
		end
	elseif filled then
		state = "landed"
	end
	if not state and not expired then return end
	B.socket_move = nil
	if move.job and move.job.final then
		if state == "landed" or state == "elsewhere" or state == "lost" or state == "recycled" then
			if B.final_unplaced and B.final_unplaced.job == move.job then B.final_placed() end
		else B.final_missed(move.job, move.idx, t) end
	end
	B._emp_sock_sig = nil
	if buyer.socket == move.job then buyer.socket = nil end
	if move.idx then
		Log.Write(string.format("[Build] Loose affix sockets: before %d, after %d, result %s",
			math.floor(move.emp0 or -1), math.floor(B.grid_empty_sockets(view)), tostring(state or "expired")))
	end
	local job = move.job
	local again = job and job.more and state == "missed"
	local function requeue(idx)
		B.loose_queue = B.loose_queue or {}
		for _, q in ipairs(B.loose_queue) do if q == idx then return end end
		B.loose_queue[#B.loose_queue + 1] = idx
	end
	if state == "landed" then
		if item_ok and move.elsewhere ~= t then
			local key = Entity.GetIndex(move.item) .. ":" .. move.index
			B.filled_socks, B.sock_memory = B.filled_socks or {}, B.sock_memory or {}
			B.filled_socks[key] = os.clock() + 300
			for old, kept in pairs(B.sock_memory) do
				if move.affix and kept.affix == move.affix then B.sock_memory[old] = nil end
			end
			B.sock_memory[key] = {item = move.item, affix = move.affix, idx = move.idx}
			if B.loose_socks then B.loose_socks[key] = nil end
		end
		if move.idx and B.loose_miss then B.loose_miss[move.idx] = nil end
		if move.prompt and B.stash_open and B.stash_open.shown then
			local rest = {}
			for pos, seen in pairs(B.stash_seen or {}) do
				if pos ~= B.stash_open.pos then rest[pos > B.stash_open.pos and pos - 1 or pos] = seen end
			end
			B.stash_seen, B.stash_open = rest, nil
			if B.loose_open_tries then B.loose_open_tries.tray = nil end
		end
		if move.prompt and B.loose_pick then B.loose_pick.n = 0 end
		B.prune_socket_queue(hero, move.idx, affix)
		if move.idx and B.seen_affixes then
			B.release_extracted(t, B.seen_affixes)
			B.loose_rescan_at = math.min(B.loose_rescan_at or t, t + 1)
		end
		Log.Write(string.format("[Build] Socket %d confirmed on %s", move.index, Ability.GetName(move.item)))
	elseif state == "left" then
		B.prune_socket_queue(hero, move.idx, affix)
		Log.Write(string.format("[Build] Scroll left inventory, socket %d unconfirmed", move.index))
	elseif state == "missed" then
		B.loose_miss = B.loose_miss or {}
		B.loose_miss[move.idx] = (B.loose_miss[move.idx] or 0) + 1
		if B.loose_miss[move.idx] >= 6 then
			B.prune_socket_queue(hero, move.idx, affix)
			B.guessed_affixes = B.guessed_affixes or {}
			B.guessed_affixes[move.idx] = affix
		end
		B.loose_fail = B.loose_fail or {}
		local hold = t + math.min(90, 20 * B.loose_miss[move.idx])
		B.loose_fail[move.idx] = hold
		B.sock_hide_until = math.max(B.sock_hide_until or 0, hold)
		requeue(move.idx)
		if not again then
			B.filled_socks = B.filled_socks or {}
			B.filled_socks[Entity.GetIndex(move.item) .. ":" .. move.index] = hold
			if job and job.final then B.final_unplaced.hidden = hold end
		end
		Log.Write(string.format("[Build] Loose affix move unconfirmed (try %d), socket %d on %s", B.loose_miss[move.idx], move.index, Ability.GetName(move.item)))
		if not move.job and not move.inv and selfplay_on() and not grid_open() and not shop_open() then B.open_loose_ui("loose#" .. move.idx, t) end
	elseif state == "elsewhere" then
		B.prune_socket_queue(hero, move.idx, affix)
		Log.Write(string.format("[Build] Scroll went into another item, socket %d on %s stays free", move.index, Ability.GetName(move.item)))
	elseif state == "recycled" then
		for i = #(B.loose_queue or {}), 1, -1 do
			if B.loose_queue[i] == move.idx then table.remove(B.loose_queue, i) end
		end
		Log.Write("[Build] Scroll placement dropped: scroll index reused")
	elseif state == "lost" then
		Log.Write("[Build] Scroll placement dropped: destination item lost")
	else
		Log.Write("[Build] Scroll placement deferred: destination unconfirmed")
		if move.idx then
			B.loose_fail = B.loose_fail or {}
			B.loose_fail[move.idx] = t + 20
			requeue(move.idx)
		end
	end
	local ui = job and not again and (state == "missed" or not state) and not job.ui_key and not buyer.socket and selfplay_on()
	local asked = move.prompt and state ~= "landed"
	if not ui and not again and not asked and view and B.same_augment(view.placing, move.aug) and grid_open()
		and (move.job or move.prompt or not (B.loose_pick and B.loose_pick.n < 3)) then B.schedule_close_grid(t, 0.05) end
	local soon = state or ui or (asked and B.loose_pick and B.loose_pick.n >= 3)
	B.loose_next = t + (soon and 0.75 or 8)
	B.socket_retry_at = t + (soon and 0.75 or 8)
	if again then
		job.tried = job.tried or {}
		job.tried[move.idx] = true
		job.sent, job.more, job.next, job.until_t = nil, nil, 0, t + 6
		buyer.socket = job
	elseif ui then
		job.ui_only, job.sent, job.next, job.why = true, nil, 0, "UI fallback unconfirmed"
		job.ui_key, job.until_t = (move.name or "scroll") .. "@" .. math.floor(t), t + 6
		buyer.socket = job
	end
end

function B.grid_empty_sockets(view)
	if not view and B.read_grid then
		local ok, g = pcall(B.read_grid, true)
		view = ok and g or nil
	end
	if not (view and view.cells) then return -1 end
	local n = 0
	for _, cell in ipairs(view.cells) do
		if (cell.slot or 9) <= 5 then
			for _, sock in ipairs(cell.sockets or {}) do
				if sock.empty then n = n + 1 end
			end
		end
	end
	return n
end

function B.loose_affix_n(counts)
	local n = 0
	for nm, c in pairs(counts or {}) do
		if type(nm) == "string" and nm:find("^item_dark_carnival_affix_") then n = n + (tonumber(c) or 0) end
	end
	return n
end

function B.place_socket(job, aug, affix, item, sock, panel, t, js)
	if B.socket_move or t < (B.socket_retry_at or 0) then return end
	if not sock or sock.empty ~= true or type(sock.index) ~= "number" then return end
	local ok, sent, idx, name
	if affix and Entities.Contains(affix) then
		idx, name = Entity.GetIndex(affix), Ability.GetName(affix) or B.affix_name(aug)
		affix = name and B.live_affix(idx, affix, name)
	else
		affix = nil
	end
	if not affix then idx, name = nil, nil end
	local emp0 = B.grid_empty_sockets()
	if panel then
		if not panel:IsValid() then return end
		ok, sent = pcall(Engine.RunScript, js or B.CLICK_SOCKET_JS, panel)
	else
		if not affix then return end
		ok, sent = pcall(net.send, "dark_carnival_move_affix", {{"affix", idx},
			{"dest_item", Entity.GetIndex(item)}, {"dest_slot", -1}, {"dest_socket", sock.index}})
	end
	if not ok or sent == false then
		if job then job.ui_only, job.why = true, "placement dispatch failed" end
		B.socket_retry_at = t + (panel and 1.2 or 0.3)
		B.loose_next = t + 1.2
		return
	end
	local hero, inv = affix and Heroes.GetLocal(), false
	for slot = 0, hero and 14 or -1 do
		if NPC.GetItemByIndex(hero, slot) == affix then inv = true break end
	end
	B.socket_move = {job = job, aug = aug, idx = idx, affix = affix, name = name, inv = inv,
		item = item, index = sock.index, until_t = t + 5, emp0 = emp0, rev0 = B.tool_revision or 0}
	B.sockets_full_sig = nil
	if job then job.sent, job.until_t = true, t + 5 end
end

function B.best_empty_socket(hero, view, aug, affix)
	local v = B.stats_view()
	local prof = hero_profile(v)
	local best, best_keep, best_sock
	for _, cell in ipairs(view.cells) do
		local item = cell.slot <= 5 and NPC.GetItemByIndex(hero, cell.slot)
		if item and item ~= affix and B.socket_host(Ability.GetName(item)) then
			for _, sock in ipairs(cell.sockets) do
				if sock.empty then
					local keep = B.keep_score(Ability.GetName(item), prof, v, aug)
					local score = B.socket_score(keep, aug, cell.sockets, sock, Ability.GetName(item), true, item)
					if score and (not best or score > best_keep) then best, best_keep, best_sock = item, score, sock end
				end
			end
		end
	end
	return best, best_sock
end

function B.affix_owner(hero)
	local ok_me, me = pcall(function() return Player.GetPlayerID(Players.GetLocal()) end)
	me = ok_me and tonumber(me) or -1
	local function pid_of(ent)
		local ok, pid = pcall(Item.GetPlayerOwnerID, ent)
		return ok and tonumber(pid) or -1
	end
	for slot = 0, 8 do
		local item = NPC.GetItemByIndex(hero, slot)
		if item and B.foreign_pid(pid_of(item), me) then me = -1 end
	end
	return me, pid_of
end

function B.foreign_pid(pid, me)
	return me >= 0 and pid >= 0 and pid ~= me
end

function B.loose_matches(hero, aug, cur, handles, before)
	local want = B.affix_name(aug)
	want = want and want:lower()
	local me, pid_of = B.affix_owner(hero)
	local mates, alone = {}, true
	for _, h in ipairs(Heroes.GetAll() or {}) do
		if h ~= hero then mates[h], alone = true, false end
	end
	local prefix = "item_dark_carnival_affix_" .. hero_key():lower() .. "_"
	local list, sure, kinds, total = {}, 0, {}, 0
	for idx, name in pairs(cur) do
		local hit = name == want or (not want and (before ~= nil or B.scroll_tail(name, aug.ability) ~= nil))
		if hit and not (before and before[idx]) then
			total = total + 1
			local ent, miss = handles[idx], (B.loose_miss or {})[idx] or 0
			local pid, owner = me >= 0 and pid_of(ent) or -1, Entity.GetOwner(ent)
			local host = owner and owner ~= hero and Entity.GetOwner(owner)
			local own = name:sub(1, #prefix) == prefix or (pid >= 0 and pid == me) or (B.freed_affixes ~= nil and B.freed_affixes[idx] == ent)
			local landed = B.slotted_affixes and B.slotted_affixes[idx] == ent and (before ~= nil or (B.guessed_affixes or {})[idx] ~= ent)
			if not landed and not B.foreign_pid(pid, me) and not mates[owner or 0] and not mates[host or 0] and host ~= hero then
				list[#list + 1] = {idx = idx, ent = ent, name = name, miss = miss, own = own}
				if own then sure = sure + 1 end
			end
		end
	end
	if sure == 0 and #list > 1 and not alone then return {}, total end
	local rows, names = {}, {}
	for _, row in ipairs(list) do
		if row.own or sure == 0 then
			rows[#rows + 1] = row
			if not names[row.name] then names[row.name], kinds[#kinds + 1] = true, row.ent end
		end
	end
	if #kinds > 1 then
		local exact = B.scroll_variant(kinds, aug)
		local name = exact and Ability.GetName(exact):lower()
		for i = #rows, 1, -1 do
			if rows[i].name ~= name then table.remove(rows, i) end
		end
	end
	table.sort(rows, function(a, b)
		if a.miss ~= b.miss then return a.miss < b.miss end
		return a.idx < b.idx
	end)
	return rows, total
end

local function socket_step()
	local job = buyer.socket
	if not job then return end
	local t = os.clock()
	if B.socket_move and B.socket_move.job == job then return end
	if B.socket_move or (not job.ui_only and t < (B.socket_retry_at or 0)) then job.until_t = math.max(job.until_t, t + 2.8) return end
	if t > job.until_t then
		Log.Write("[Build] Scroll placement deferred: " .. (job.why or "identity unavailable"))
		if job.final then B.final_missed(job, nil, t) end
		if job.ui_key and grid_open() and not B.close_grid_plan then B.schedule_close_grid(t, 0.15) end
		buyer.socket = nil
		return
	end
	if B.socket_move or B.close_grid_plan or job.sent or t < math.max(job.next or 0, B.socket_retry_at or 0) then return end
	job.next = t + 0.3
	local hero, view = Heroes.GetLocal(), read_grid(true)
	if not hero or not view or not job.aug then return end
	local open = grid_open()
	local affix = B.local_scroll(hero, job.aug, job.before)
	if not affix and job.before and not job.tool_visit then
		local hs = {}
		local rows = B.loose_matches(hero, job.aug, affix_set(hs), hs, job.before)
		job.more = nil
		for _, row in ipairs(rows) do
			if (job.ui_only and #rows == 1) or not (job.ui_only or (job.tried and job.tried[row.idx])) then
				if affix then job.more = true break end
				affix = row.ent
			end
		end
	end
	local direct = affix ~= nil and not job.ui_only
	if open then
		if not view.placing or (view.placing.rarity or 1) < 0 then return end
		if B.same_augment(job.aug, view.placing) then direct = false elseif not direct then return end
	end
	if not open and (not affix or job.ui_only) then
		if job.ui_key then B.open_loose_ui(job.ui_key, t, true) end
		return
	end
	local best, sock = B.best_empty_socket(hero, view, job.aug, affix)
	if not best then job.why = "no available socket" return end
	if open and not direct and not sock.panel then return end
	B.place_socket(job, job.aug, affix, best, sock, open and not direct and sock.panel, t)
end

