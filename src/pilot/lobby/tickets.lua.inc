local function ticket_accept(r)
	if type(r) ~= "table" or tickets.done or not tickets.world or not ui.farm:Get() then return end
	local account = account_id()
	local user = r.user_data
	if type(user) ~= "table" or not account or tickets.account ~= account then return end
	if r.account_id ~= nil and tonumber(r.account_id) ~= account then return end
	if user.account_id ~= nil and tonumber(user.account_id) ~= account then return end
	local world = tonumber(r.overworld_id or user.overworld_id)
	if world and world ~= tickets.world then return end
	local rows = user.token_inventory and user.token_inventory.token_counts
	if type(rows) ~= "table" then return end
	local counts = {}
	for _, row in ipairs(rows) do
		local id, count = tonumber(row.token_id), tonumber(row.token_count)
		if id and count and count >= 0 then counts[id] = count end
	end
	tickets.counts, tickets.done = counts, true
	Log.Write("[DCAutoplay] Билеты события получены, учитываем при выборе героя")
end

local function ticket_waiting()
	return ui.farm:Get() and ui.auto_pick:Get() and (tickets.count or 0) > 0 and not tickets.done
		and now() - (tickets.first_at or 0) < 3
end

local function ticket_rank(list)
	local rewards = TICKET_REWARDS[gc.season or 0]
	local counts = tickets.counts
	if not (ui.farm:Get() and ui.auto_pick:Get() and rewards and counts and tickets.account == gc.account
		and tickets.world == TICKET_WORLD[gc.season]) then return list end
	local d5, latest, played = diff5_active(), nil, {}
	if pick_mode() == 3 then
		latest = (ACH.collection_recent or {})[1]
		for _, hero in ipairs(ACH.rotation_round or ACH.collection_recent or {}) do played[hero] = 1 end
	end
	local scored = {}
	for i, hero in ipairs(list) do
		local ids = rewards[hero]
		local total = ids and 0 or math.huge
		for _, id in ipairs(ids or {}) do total = total + (counts[id] or 0) end
		scored[i] = {hero = hero, total = total, index = i, done = hero == latest and 2 or played[hero] or d5 and ACH.has_diff5(hero) and 1 or 0}
	end
	table.sort(scored, function(a, b)
		if a.done ~= b.done then return a.done < b.done end
		if a.total ~= b.total then return a.total < b.total end
		return a.index < b.index
	end)
	local result = {}
	for i, row in ipairs(scored) do result[i] = row.hero end
	return result
end

local function ranked(order)
	return collection_order(ticket_rank(order), pick_mode())
end

local function pool_status(text)
	if pick.pool_status == text then return end
	pick.pool_status = text
	if text then
		pcall(ui.pool_status.ForceLocalization, ui.pool_status, text)
		Log.Write("[DCAutoplay] " .. text)
	end
	pcall(ui.pool_status.Visible, ui.pool_status, text ~= nil)
end

local function souvenir_wait()
	if pick_mode() ~= 4 or ACH.gc_synced then return end
	if now() - (pick.select_started or 0) < 4 then return S.pool.sv_sync end
	if now() - (pick.select_started or 0) <= 15 and not next(ACH.souvenirs or {}) then return S.pool.sv_nodata end
end

local function remember_selection(hero)
	if not (hero and HEROES[hero]) then return end
	local mode = pick_mode()
	local recent = ACH.collection_recent or {}
	if mode < 3 or mode > 6 or recent[1] == hero then return end
	if mode == 3 then
		local round, again = {hero}, false
		for _, h in ipairs(ACH.rotation_round or recent) do
			again = again or h == hero
			round[#round + 1] = h
		end
		ACH.rotation_round = again and {hero} or round
	end
	local fresh = {hero}
	for _, h in ipairs(recent) do
		if h ~= hero and HEROES[h] and #fresh < 31 then fresh[#fresh + 1] = h end
	end
	ACH.collection_recent = fresh
	ACH.save()
end

local function hero_order()
	if pick_mode() == 4 then
		local all = {}
		for i, name in ipairs(ORDER) do all[i] = name end
		return all, #all
	end
	local out = {}
	if ui.heroes and ui.heroes.ListEnabled then
		local ok, enabled = pcall(ui.heroes.ListEnabled, ui.heroes)
		if ok and type(enabled) == "table" then
			for _, name in ipairs(enabled) do
				if HEROES[name] then out[#out + 1] = name end
			end
		end
	end
	if #out == 0 then
		for _, name in ipairs(ORDER) do
			if ui.heroes:Get(name) then
				out[#out + 1] = name
			end
		end
	end
	if not diff5_active() then return out, #out end
	local need = {}
	for _, name in ipairs(out) do
		if not ACH.has_diff5(name) then need[#need + 1] = name end
	end
	return need, #out, out
end

local function level_cost(level)
	return LEVEL_BASE + LEVEL_STEP * level
end

local function affordable_levels(level, cogs)
	local n, spent = 0, 0
	while level + n < LEVEL_MAX and spent + level_cost(level + n) <= cogs do
		spent = spent + level_cost(level + n)
		n = n + 1
	end
	return n
end

local function hero_id(name)
	local def = HEROES[name]
	if not def then return 0 end
	if def.id == 0 then
		local ok, id = pcall(Engine.GetHeroIDByName, "npc_dota_hero_" .. name)
		if ok and type(id) == "number" and id > 0 then def.id = id end
	end
	return def.id
end

local function selected_hero_id()
	local player = Players.GetLocal()
	if not player then return 0 end
	local ok, td = pcall(Player.GetTeamData, player)
	return (ok and td and td.selected_hero_id) or 0
end

local function rotated_order(order)
	local signature = table.concat(order, ",") .. "|" .. table.concat(ACH.collection_recent or {}, ",")
	if pick.rot_order and pick.rot_signature == signature then return pick.rot_order end
	pick.rot_signature = signature
	local fresh, ages, rank = {}, {}, {}
	for i, nm in ipairs(ACH.collection_recent or {}) do ages[nm] = i end
	for i, nm in ipairs(order) do fresh[i] = nm end
	for i = #fresh, 2, -1 do
		local j = math.random(1, i)
		fresh[i], fresh[j] = fresh[j], fresh[i]
	end
	for i, nm in ipairs(fresh) do rank[nm] = i end
	table.sort(fresh, function(a, b)
		local x, y = ages[a] or 32, ages[b] or 32
		if x ~= y then return x > y end
		return rank[a] < rank[b]
	end)
	pick.rot_order = fresh
	return fresh
end

local function chosen_hero()
	local sid = selected_hero_id()
	if sid > 0 then
		for name in pairs(HEROES) do
			if hero_id(name) == sid then return name end
		end
	end
	if pick.current then return pick.current end
	local o = hero_order()
	if pick_mode() == 3 and #o >= 2 then o = rotated_order(o) end
	o = ranked(o)
	for _, name in ipairs(o) do
		if is_unlocked(name) then return name end
	end
	if o[1] then return o[1] end
	return "gyrocopter"
end

