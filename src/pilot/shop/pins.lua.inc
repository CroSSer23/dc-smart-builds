function B.remember_pin(slot, observed)
	if not (Config and Config.ReadString and Config.WriteString and GameRules and GameRules.GetMatchID) then return end
	local ok, mid = pcall(GameRules.GetMatchID)
	if not ok or not tonumber(mid) or tonumber(mid) <= 0 or not slot or slot < 0 or slot > 12 then return end
	local id = tostring(mid)
	B.bot_pins = B.bot_pins or {}
	if B.pin_match ~= id then B.pin_match, B.pin_seen = id, {} end
	local key = "auto_pin_" .. slot
	local old = B.pin_seen[slot]
	if not old then
		local good, val = pcall(Config.ReadString, "dc_shared", key, "")
		if not good then return end
		old = val or ""
		if observed and old == id .. "/" .. observed then B.bot_pins[observed] = true end
	end
	local current = observed and B.bot_pins[observed] and id .. "/" .. observed or ""
	if old ~= current then pcall(Config.WriteString, "dc_shared", key, current) end
	B.pin_seen[slot] = current
end

function B.keep_pin(o)
	return o.pinned and o.manual_pin and ui.manual_pin:Get() or false
end

function B.manual_choice(money, final_s)
	if not ui.manual_pin:Get() then return end
	local c = shop.strategy
	if c and c.six and c.six.flexible then return end
	local save
	for _, o in ipairs(shop.offers or {}) do
		if B.keep_pin(o) and not buyer.skip[pick_key(o)] and not B.NEVER_BUY[o.item]
			and not B.purchase_block(o.item) and B.count_owned(o.item) == 0
			and B.all_parts_buyable(o) and B.slots_can_fit(o) then
			local owned = math.max(B.card_part_counts(o), B.effective_owned_parts(o, shop.counts))
			local pair = B.owned_pair_upgrade(o.item, shop.counts or {}, shop.view) ~= nil
			local cost = math.max(o.cost or 0, o.parts_sum or 0)
			if cost > 0 and B.cap_allows(o.item, owned, shop.state, o.is_core, cost, pair, true, shop.view) then
				if cost <= money then return o end
				if not final_s then save = save or o end
			end
		end
	end
	return nil, save
end

function B.pinned_start(o, money, cost, cur_cap, free)
	if not o or B.route_blocked(shop.strategy, o, shop.counts, true) or not B.allow_partial_aura(o, money) or not o.pinned or o.aug_fit == "curse" or o.defer or not o.item or not o.parts or #o.parts < 2
		or (cost or 0) <= money or money < math.max(420, cost * 0.36) or (cur_cap or 6) > 3 or (free or 0) < 3
		or B.NEVER_BUY[o.item] or B.purchase_block(o.item) or not B.slots_can_fit(o) then return false end
	local pt = B.next_unowned_part(o, nil, money)
	if not pt or pt.recipe or not pt.item or pt.price < 300 or B.purchase_block(pt.item) or B.part_priority(pt) < 0 then return false end
	return not buyer.skip[(o.item or "?") .. ":" .. tostring(o.slot or 0) .. ":p" .. tostring(pt.index)]
end
