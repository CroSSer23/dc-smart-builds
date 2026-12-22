local function airlock_step(hero)
	local function in_this_room(n)
		return n ~= nil and not Entity.IsDormant(n) and not plates.is_old_npc(n) and not plates.is_bad_npc(n)
	end
	local hpos_room = Entity.GetAbsOrigin(hero)
	local function pick_room_npc(pred, max_r)
		local list = {}
		for _, n in ipairs(fight.world()) do
			if n ~= hero and Entity.IsAlive(n) and in_this_room(n) then
				local nm = NPC.GetUnitName(n) or ""
				if pred(nm, n) then
					local o = Entity.GetAbsOrigin(n)
					local d = (o - hpos_room):Length2D()
					if d <= (max_r or 4600) then
						local vis = plates.point_visible(o)
						list[#list + 1] = {n = n, o = o, d = d, vis = vis}
					end
				end
			end
		end
		if #list == 0 then return nil, math.huge end
		local best_it, best_sc = nil, math.huge
		for _, it in ipairs(list) do
			local ok, plen = plates.near_path_ok(hpos_room, it.o, 220)
			if ok then
				local sc = plen
				if it.vis == false then sc = sc + 2800 end
				if it.d > 260 and plen > it.d * 2.8 + 750 then sc = sc + 2200 end
				if sc < best_sc then best_sc, best_it = sc, it end
			end
		end
		if best_it then return best_it.n, best_it.d end
		return nil, math.huge
	end
	if not ui.objectives:Get() then return false end

	local function is_backstage_chest(name, n, for_quest)
		if for_quest and name ~= "npc_dota_dark_carnival_elite_chest" then return false end
		return plates.interact.chest_available(n, name, hero)
	end
	local function open_chest_npc(chest)
		return plates.interact.chest(hero, chest)
	end

