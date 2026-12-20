local function brain_upgrade_stats(hero_name)
	if not (STATS and STATS.view and hero_name) then return nil, nil end
	local npc = "npc_dota_hero_" .. hero_name
	local view = STATS.view(npc)
	local up = view and view.data and view.data.upgrades
	local base = view and view.data and view.data.wr
	if type(up) ~= "table" or (up.players or 0) < 20 then
		local h = STATS.heroes and STATS.heroes[npc]
		local all = type(h) == "table" and h.by_difficulty and h.by_difficulty.all
		if all and type(all.upgrades) == "table" and (all.upgrades.players or 0) > (type(up) == "table" and up.players or 0) then
			up, base = all.upgrades, all.wr
		end
	end
	if type(up) ~= "table" or type(up.rows) ~= "table" or (up.players or 0) < 20 then return nil, nil end
	return up.rows, base or 0.5
end

local function stats_plan(hero_name, points, attacker, fallback)
	local rows_data, base_wr = brain_upgrade_stats(hero_name)
	if not rows_data then return end
	local row_names = {"power", "resources", "attack", "spells", "survival", "shop"}
	local node_score = {}
	for _, rname in ipairs(row_names) do
		local rlist = BLESSING_ROWS[rname]
		local cells = type(rows_data[rname]) == "table" and rows_data[rname] or {}
		for idx = 1, #rlist do
			local c = cells[idx]
			local rate = nil
			local wr = base_wr
			if type(c) == "table" and type(c.rate) == "number" then
				rate = c.rate
				wr = (type(c.n) == "number" and c.n >= 10 and type(c.wr) == "number") and c.wr or base_wr
			end
			local off_role = (attacker and rname == "spells") or ((not attacker) and rname == "attack")
			local role_mult = (off_role and (rate or 0) < 0.35) and 0.32 or 1.0
			local delta = wr - base_wr
			if delta < -0.14 then delta = -0.14 elseif delta > 0.25 then delta = 0.25 end
			local nkey = rlist[idx]
			local cid = BLESSINGS[nkey] and BLESSINGS[nkey].cost or 1
			local imbalance = (cid >= 6 and 1.6) or (cid >= 3 and 1.3) or 1.0
			if rate then
				node_score[nkey] = math.max(0.001, math.sqrt(rate) * (1.0 + delta * 2.0) * role_mult * imbalance)
			else
				node_score[nkey] = math.max(0.001, 0.38 * role_mult * imbalance)
			end
		end
	end

	local depth = {power = 0, resources = 0, attack = 0, spells = 0, survival = 0, shop = 0}
	local taken_id, ids, used = {}, {}, 0
	while used < points do
		local rem = points - used
		local best_row, best_len, best_val, best_cost = nil, 0, 0, 0
		for _, rname in ipairs(row_names) do
			local rlist = BLESSING_ROWS[rname]
			local d0 = depth[rname]
			local row_end = #rlist
			local b_cost, b_sum = 0, 0
			for step = 1, math.min(4, row_end - d0) do
				local nkey = rlist[d0 + step]
				local row = BLESSINGS[nkey]
				if not row then break end
				b_cost = b_cost + row.cost
				if b_cost > rem then break end
				b_sum = b_sum + (node_score[nkey] or 0)
				local vpp = b_sum / (b_cost ^ 0.12)
				if vpp > best_val then
					best_row, best_len, best_val, best_cost = rname, step, vpp, b_cost
				end
			end
		end
		if not best_row or best_val <= 0.001 then break end
		local rlist = BLESSING_ROWS[best_row]
		for step = 1, best_len do
			local nkey = rlist[depth[best_row] + step]
			local row = BLESSINGS[nkey]
			ids[#ids + 1] = row.id
			taken_id[row.id] = true
		end
		depth[best_row] = depth[best_row] + best_len
		used = used + best_cost
	end
	if used < points then
		local node_pos = {}
		for _, rname in ipairs(row_names) do
			for idx, nkey in ipairs(BLESSING_ROWS[rname]) do
				node_pos[nkey] = {r = rname, i = idx}
			end
		end
		for _, nkey in ipairs(fallback) do
			local row = BLESSINGS[nkey]
			local np = node_pos[nkey]
			if row and np and not taken_id[row.id] and depth[np.r] == np.i - 1 and used + row.cost <= points then
				ids[#ids + 1] = row.id
				taken_id[row.id] = true
				depth[np.r] = np.i
				used = used + row.cost
			end
		end
	end
	if #ids > 0 then
		return ids, used
	end
end

local function plan_for(hero_name, points)
	local mode = ui.build:Get()
	local attacker = mode == 2 or (mode == 0 and HEROES[hero_name] and HEROES[hero_name].attacker)
	local fallback = PLANS[attacker and "attacker" or "caster"]

	if mode == 0 and points > 0 then
		local ids, used = stats_plan(hero_name, points, attacker, fallback)
		if ids then return ids, used end
	end

	local ids, used = {}, 0
	for _, node in ipairs(fallback) do
		local row = BLESSINGS[node]
		if used + row.cost > points then break end
		used = used + row.cost
		ids[#ids + 1] = row.id
	end
	return ids, used
end

local function next_unlock(taken)
	if pick_mode() == 4 then return end
	local d5 = diff5_active()
	local order = ranked((hero_order()))
	for _, name in ipairs(order) do
		local h = HEROES[name]
		local hid = hero_id(name)
		if h and h.unlock and hid > 0 and gc.unlocked[h.unlock] ~= true
			and (not d5 or (not ACH.has_diff5(name) and not (taken and taken[hid]) and not pick.tried[name])) then
			return name
		end
	end
end

local function diff5_purchase()
	if not (gc.known and diff5_active() and ui.unlock:Get() ~= 0) or pick.current or pick.done or selected_hero_id() > 0 then return end
	local taken = teammate_picked_ids()
	if ui.unlock:Get() ~= 2 then
		local names = pick_mode() == 7 and ORDER or hero_order()
		for _, name in ipairs(names) do
			local hid = hero_id(name)
			if not ACH.has_diff5(name) and not (hid > 0 and taken[hid]) and is_unlocked(name) then return end
		end
	end
	return next_unlock(taken)
end

local function saving_for_diff5()
	if not (diff5_active() and ui.unlock:Get() ~= 0) then return false end
	if not gc.known then return true end
	local mode = pick_mode()
	local names = mode == 7 and ORDER or hero_order()
	for _, n in ipairs(names) do
		if HEROES[n] and HEROES[n].unlock and gc.unlocked[HEROES[n].unlock] ~= true and not ACH.has_diff5(n) and (mode ~= 7 or ui.heroes:Get(n)) then return true end
	end
	return false
end

local function unlock_status(taken)
	local name = next_unlock(taken)
	if not name then return end
	if ui.unlock:Get() == 0 then return S.pool.d5_unlock_off .. name end
	local balance = math.floor(tonumber(gc.cogs) or 0)
	if balance < UNLOCK_COST then
		return string.format(S.pool.d5_cogs, name, balance, UNLOCK_COST, UNLOCK_COST - balance)
	end
	return S.pool.d5_unlock_ok .. name
end

local function upgrade_step()
	if not protobuf then return true end
	local owner = account_id()
	if not owner then return end
	if gc.pending then
		if now() - gc.pending_since > 6 then gc.pending = nil end
		return
	end
	local unlock_all = ui.unlock:Get() == 2
	local d5 = diff5_active()
	local unlock_enabled = unlock_all or (d5 and ui.unlock:Get() == 1)
	local age = gc.points_at and os.difftime(os.time(), gc.points_at)
	if not gc.known or (unlock_enabled and (not age or age < 0 or age > 15)) then
		if now() - gc.asked_at > 8 then ask_event_points() end
		return
	end
	local name
	if d5 then name = diff5_purchase() elseif unlock_all then name = next_unlock() end
	if name and gc.cogs >= UNLOCK_COST and now() >= (gc.unlock_fail_until or 0) and hero_id(name) > 0 then
		if account_id(true) ~= owner or not gc.known then return end
		Log.Write(string.format("[DCAutoplay] Запрошено открытие %s за %d шестерёнок", name, UNLOCK_COST))
		gc.known, gc.points_at = false, nil
		send_gc("CMsgClientToGCDarkCarnivalPurchaseHeroUnlock", {hero_id = hero_id(name)}, MSG.unlock, MSG.unlock_reply)
		return
	end
	if ui.buy_points:Get() and now() >= (gc.buy_fail_until or 0) and not saving_for_diff5() and not (unlock_all and gc.cogs >= UNLOCK_COST and now() < (gc.unlock_fail_until or 0)) then
		local n = affordable_levels(gc.level, gc.cogs)
		if n > 0 then
			gc.known, gc.points_at = false, nil
			send_gc("CMsgClientToGCDarkCarnivalPurchaseBlessingLevel", {current_level = gc.level, num_levels = n},
				MSG.buy_level, MSG.buy_level_reply)
			return
		end
	end
	if ui.apply:Get() and gc.level > 0 then
		local hero = chosen_hero()
		if gc.saved and gc.saved_hero ~= hero then gc.saved = false end
		if not gc.saved then
			gc.saved_hero = hero
			local ids = plan_for(hero, gc.level)
			if #ids > 0 then
				send_gc("CMsgClientToGCDarkCarnivalSaveActivatedBlessings", {blessings = {blessing_ids = ids}}, MSG.save, MSG.save_reply)
				return
			end
			gc.saved = true
		end
	end
	return true
end

local function read_points(actions, expected)
	local spent = actions[ACTION_COGS_OUT] or 0
	gc.spent = math.max(spent, gc.spent)
	local diff5 = {}
	for id, times in pairs(actions) do
		if times > 0 then
			if id > ACTION_LEVEL and id < ACTION_LEVEL + 100 then gc.unlocked[id] = true end
			local hero = ACH.GC_DIFF5_HEROES[id] or ACH.DIFF5_HERO_ORDER[id - 14400 + 1]
			if hero then diff5[hero] = true end
		end
	end
	if not expected then
		gc.points_at = nil
		return
	end
	gc.level = actions[ACTION_LEVEL] or 0
	gc.cogs = (actions[ACTION_COGS_IN] or 0) - spent
	gc.diff5, gc.known = diff5, true
	gc.points_at = spent >= gc.spent and os.time() or nil
	Log.Write(string.format("[DCAutoplay] " .. S.status_points, math.floor(gc.level), math.floor(gc.cogs)))
end

