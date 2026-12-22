function B.final_step(t, money, key)
	local hero = Heroes.GetLocal()
	if not hero or not Entity.IsAlive(hero) then return false end
	if buyer.socket or B.socket_move then
		local sh = __require("assets.dc_shared")
		if sh then sh.shop_active_at = t end
		buyer.next = t + 0.18
		return true
	end
	local unplaced = B.final_unplaced
	if unplaced and (unplaced.hero ~= hero or t < unplaced.at or t - unplaced.at > 35
		or (unplaced.idx and B.slotted_affixes and B.slotted_affixes[unplaced.idx])) then
		B.final_unplaced, unplaced = nil, nil
	end
	if unplaced then return false end
	if B.grid_empty_sockets() <= 0 then return false end
	B.sockets_full_sig = nil
	local best, score
	for _, p in ipairs((shop.specials and shop.specials.scrolls) or {}) do
		local cost = p.price or p.cost
		local value = p.aug and p.aug.worth or 0
		if p.index ~= nil and cost and cost > 0 and cost <= money and value > 0 and not p.is_curse and p.aug.fit ~= "bad" and not buyer.skip[key(p)]
			and B.scroll_fits(p, shop.state) and (not best or value > score or (value == score and cost < best.cost)) then
			p.cost = cost
			best, score = p, value
		end
	end
	return false, best
end
