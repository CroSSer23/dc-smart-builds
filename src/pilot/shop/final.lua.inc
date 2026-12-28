function B.final_loose(t, hero)
	buyer.final_since = buyer.final_since or t
	if t - buyer.final_since >= 12 then return false end
	local handles = {}
	local cur = affix_set(handles)
	local _, slotted, counts = B.AUG.read_affix_manager(B.game_mode())
	if not next(counts) then return false end
	local ok_pid, my_pid = pcall(function() return Player.GetPlayerID(Players.GetLocal()) end)
	my_pid = ok_pid and tonumber(my_pid) or -1
	local local_id, owner_of = B.affix_owner(hero)
	local prefix, list = "item_dark_carnival_affix_" .. hero_key():lower() .. "_", {}
	for idx, name in pairs(cur) do
		local ent = B.live_affix(idx, handles[idx], name)
		local owner = ent and Entity.GetOwner(ent)
		if ent and (owner == nil or owner == hero) and not slotted[idx] and not (B.slotted_affixes and B.slotted_affixes[idx])
			and not B.block_auto_affix(name) and not name:find("^item_dark_carnival_affix_relic_")
			and ((B.loose_fail or {})[idx] or 0) <= t and ((B.loose_miss or {})[idx] or 0) < 2 then
			local mine = name:sub(1, #prefix) == prefix and not B.foreign_pid(owner_of(ent), local_id)
			local ok_own, pid = pcall(Item.GetPlayerOwnerID, ent)
			if mine or (ok_own and my_pid >= 0 and pid == my_pid) or (B.freed_affixes and B.freed_affixes[idx] == ent) then
				list[#list + 1] = {idx = idx, name = name, ent = ent, mine = mine}
			end
		end
	end
	table.sort(list, function(a, b)
		if a.mine ~= b.mine then return a.mine end
		return a.idx < b.idx
	end)
	local view = list[1] and B.read_grid(true)
	for _, row in ipairs(view and list or {}) do
		local aug = {ability = row.name, lines = {}}
		local item, sock = B.best_empty_socket(hero, view, aug, row.ent)
		if item then
			B.place_socket(nil, aug, row.ent, item, sock, nil, t)
			return B.socket_move ~= nil
		end
	end
	return false
end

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
	if unplaced and (unplaced.hero ~= hero or t < unplaced.at or t - unplaced.at > 35) then B.final_unplaced = nil
	elseif unplaced and unplaced.idx and B.slotted_affixes and B.slotted_affixes[unplaced.idx] then B.final_placed() end
	unplaced = B.final_unplaced
	if B.grid_empty_sockets() <= 0 then return false end
	B.sockets_full_sig = nil
	if B.final_loose(t, hero) then
		buyer.next = t + 0.18
		return true
	end
	if unplaced and B.grid_empty_sockets() <= (unplaced.n or 1) - (t < (unplaced.hidden or 0) and not grid_open() and 1 or 0) then return false end
	local best, score
	for _, p in ipairs((shop.specials and shop.specials.scrolls) or {}) do
		local cost = p.price or p.cost
		local value = p.aug and p.aug.worth or 0
		local sb = buyer.scroll_buys and buyer.scroll_buys[key(p)]
		if p.index ~= nil and cost and cost > 0 and cost <= money and value > 0 and not p.is_curse and p.aug.fit ~= "bad" and not buyer.skip[key(p)]
			and not (sb and (sb.n >= 2 or sb.price == cost))
			and B.scroll_fits(p, shop.state) and (not best or value > score or (value == score and cost < best.cost)) then
			p.cost = cost
			best, score = p, value
		end
	end
	return false, best
end
