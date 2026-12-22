do
	local family = {
		item_kaya = {item_yasha = "item_yasha_and_kaya", item_sange = "item_kaya_and_sange"},
		item_yasha = {item_kaya = "item_yasha_and_kaya", item_sange = "item_sange_and_yasha"},
		item_sange = {item_kaya = "item_kaya_and_sange", item_yasha = "item_sange_and_yasha"},
	}
	local pairs_done = {item_yasha_and_kaya = true, item_sange_and_yasha = true, item_kaya_and_sange = true}
	local held = {}
	B.held_locks = held
	local function issue(hero, item, lock)
		local player = Players.GetLocal()
		local order = Enum.UnitOrder.DOTA_UNIT_ORDER_SET_ITEM_COMBINE_LOCK
		if not player or not order then return false end
		local ok, result = pcall(Player.PrepareUnitOrders, player, order, lock and 1 or 0, Vector(0, 0, 0),
			item, Enum.PlayerOrderIssuer.DOTA_ORDER_ISSUER_PASSED_UNIT_ONLY, hero, false, false, false, true, "dc_build")
		return ok and result ~= false
	end
	local function state(item)
		if not Item.IsCombineLocked then return nil end
		local ok, locked = pcall(Item.IsCombineLocked, item)
		if ok then return locked end
	end
	local function release(hero, item)
		if not held[item] then return true end
		if not Entity.IsEntity(item) then held[item] = nil return true end
		local record = held[item]
		if state(item) == false and os.clock() >= record.sent + 0.6 then held[item] = nil return true end
		if not record.release or os.clock() - record.release >= 0.6 then
			if issue(hero, item, false) then record.release = os.clock() end
		end
		return false
	end
	function B.unlock_parts(force)
		if not next(held) then return end
		local hero = Heroes.GetLocal()
		if not hero then return end
		for item, rec in pairs(held) do
			if force or rec.release or os.clock() > rec.until_t or NPC.GetItem(hero, rec.target, true) then
				release(hero, item)
			end
		end
	end
	function B.protect_part(pick, part, view, counts)
		if not ui.protect:Get() then return true end
		local incoming = (part and part.item) or pick.item
		local partners = family[incoming]
		local hero = Heroes.GetLocal()
		if not hero or (not partners and not pairs_done[pick.item]) then return true end
		local goal = pick.item
		if family[goal] then goal = B.core_part_of(goal, view, counts) end
		if pairs_done[pick.item] then
			for pair in pairs(pairs_done) do
				if NPC.GetItem(hero, pair, true) then return nil end
			end
		end
		if not partners then return true end
		if goal == "item_dc_trident" then
			B.unlock_parts(true)
			return not next(held)
		end
		for name, pair in pairs(partners) do
			local other = NPC.GetItem(hero, name, true)
			if other then
				local record = held[other]
				local desired = pair == goal
				if desired or not goal then
					for done in pairs(pairs_done) do
						if NPC.GetItem(hero, done, true) then return nil end
					end
				end
				if desired then
					if not release(hero, other) then return false end
				elseif goal and not record then
					local locked = state(other)
					if locked == nil then return nil end
					if not locked then
						if not issue(hero, other, true) then return nil end
						held[other] = {target = goal, sent = os.clock(), until_t = os.clock() + 25}
						return false
					end
				elseif record and (record.release or state(other) ~= true) then
					if os.clock() - record.sent < 1.2 then return false end
					release(hero, other)
					return nil
				end
			end
		end
		return true
	end
end
