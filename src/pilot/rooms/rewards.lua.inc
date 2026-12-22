	local required = wants("OpenEliteChest")
	local skip_loot = run.al_suspect or NPC.HasModifier(hero, PLATE) or (al_left and al_left <= 15)
		or ext.loot_unsafe(hero, fight.enemies(hero, Entity.GetAbsOrigin(hero), 650))
	if not skip_loot then
		local item, info = plates.chest_drop(hero, al_left)
		if item and plates.approach_pickup(hero, item, info, math.max(4.2, info.d / math.max(200, NPC.GetMoveSpeed(hero) or 300) + 1.4)) then
			return true
		end
	end
	if (required and not run.al_suspect) or (not skip_loot and run.in_airlock and run.objectives.OpenEliteChest == nil and now() - (run.airlock_at or now()) < 70) then
		local chest = pick_room_npc(function(name, n)
			return is_backstage_chest(name, n, true)
		end, required and 4200 or 3200)
		if chest and open_chest_npc(chest) then return true end
	end
	if not skip_loot and run.in_airlock and (now() - (run.airlock_at or now())) < 70 then
		local _, r_al = plates.ally_info(hero)
		local bc_range = (#r_al >= 2) and 1400 or 2600
		local t_bc = now()
		local bonus_chest = nil
		local stick_c = run.chest_stick
		if stick_c and t_bc < stick_c.until_t then
			local ok_e, e2 = pcall(Entity.Get, stick_c.idx)
			if ok_e and e2 and Entities.Contains(e2) and Entity.IsNPC(e2) and Entity.IsAlive(e2)
				and not (run.opened_chests and run.opened_chests[stick_c.idx])
				and is_backstage_chest(NPC.GetUnitName(e2), e2, false) then
				bonus_chest = e2
			else
				run.chest_stick = nil
			end
		end
		if not bonus_chest then
			bonus_chest = pick_room_npc(function(name, n)
				return is_backstage_chest(name, n, false)
			end, bc_range)
			if bonus_chest then run.chest_stick = {idx = Entity.GetIndex(bonus_chest), until_t = t_bc + 2.0} end
		end
		if bonus_chest and open_chest_npc(bonus_chest) then return true end
		local loot_r = (t_bc < (run.chest_loot_until or 0)) and 1600 or 750
		local early_drop, early_info = nearest_pickup(hero, loot_r, {fast = t_bc < (run.chest_loot_until or 0), check_path = true, include_physical = true})
		if early_drop and early_info and plates.approach_pickup(hero, early_drop, early_info, 3.6) then
			return true
		end
	end

	if wants("ClaimDoorPrize") then
		local npc = pick_room_npc(function(name)
			return name:find("door_prize", 1, true) ~= nil
		end, 4600)
		if npc and plates.watch_approach(hero, npc, "door_prize") then
			set_task("talk", "door prize"); talk_to(npc); return true
		end
	end
	local function is_event_npc(name)
		if not name or name == "" or name == SHOPKEEPER or name:find("door_prize", 1, true) then return false end
		if name:find(NPC_PREFIX, 1, true) == 1 then return true end
		if name:find("^npc_dota_dark_carnival_") then
			if name:find("shrine", 1, true) or name:find("chest", 1, true) or name:find("crate", 1, true)
				or name:find("vase", 1, true) or name:find("thinker", 1, true) or name:find("airlock", 1, true)
				or name:find("button", 1, true) or name:find("frog", 1, true) or name:find("broodmother", 1, true)
				or name:find("vip", 1, true) or name:find("prison", 1, true) or name:find("outpost", 1, true)
				or name:find("ringmaster_box", 1, true) or name:find("lamp", 1, true) or name:find("rope", 1, true)
				or name:find("tombstone", 1, true) then
				return false
			end
			for _, kw in ipairs({"event_npc", "scrappy", "crumpy", "souvenir", "scroll_dealer", "life_broker",
				"augment_smith", "augment_tuner", "egg_keeper", "egg", "ditto", "doozy", "tubby", "tonko",
				"zappy", "bashy", "splashy", "rubick", "ogre_magi"}) do
				if name:find(kw, 1, true) then return true end
			end
		end
		return false
	end
	local function approach_event_npc(npc)
		if not plates.watch_approach(hero, npc, NPC.GetUnitName(npc)) then return false end
		local idx = Entity.GetIndex(npc)
		local t = now()
		local w = run.talk_watch
		if not w or w.idx ~= idx then
			run.talk_watch = {idx = idx, since = t}
		elseif t - w.since > 11 then
			log("talk timeout", NPC.GetUnitName(npc), idx)
			run.talked[idx] = "timeout"
			run.talk_watch = nil
			return false
		end
		set_task("talk", NPC.GetUnitName(npc):gsub("^" .. NPC_PREFIX, ""):gsub("^npc_dota_dark_carnival_", ""))
		talk_to(npc)
		return true
	end
	if wants("TalkToEventNPC") then
		local npc = pick_room_npc(function(name, n)
			return is_event_npc(name) and not run.talked[Entity.GetIndex(n)]
		end, 4800)
		if not npc and now() - (run.last_dialog_end or -99) > 3.2 then
			run.talk_retries = run.talk_retries or {}
			local best, best_pri, best_d
			local hpos = Entity.GetAbsOrigin(hero)
			for _, n in ipairs(fight.world()) do
				if n ~= hero and Entity.IsAlive(n) and not Entity.IsDormant(n) and not plates.is_old_npc(n) then
					local name = NPC.GetUnitName(n)
					local idx = Entity.GetIndex(n)
					local tries = run.talk_retries[idx] or 0
					if is_event_npc(name) and tries < 3 then
						local o = Entity.GetAbsOrigin(n)
						local d = (o - hpos):Length2D()
						local banned = plates.is_bad_npc(n)
						local can_unban = banned and d <= 1400 and plates.point_visible(o) ~= false
						if (not banned or can_unban) and d <= 4400 and plates.near_path_ok(hpos, o, 220) then
							local st = run.talked[idx]
							local pri = (st == "walked" and 1) or (st == "dismiss" and 2) or (st == "timeout" and 3) or (banned and 5 or 4)
							if not best or pri < best_pri or (pri == best_pri and d < best_d) then
								best, best_pri, best_d = n, pri, d
							end
						end
					end
				end
			end
			if best then
				local bidx = Entity.GetIndex(best)
				run.talk_retries[bidx] = (run.talk_retries[bidx] or 0) + 1
				run.talked[bidx] = nil
				if run.bad_airlock_npcs then run.bad_airlock_npcs[bidx] = nil end
				log("talk retry", NPC.GetUnitName(best), run.talk_retries[bidx])
				npc = best
			end
		end
		if npc and approach_event_npc(npc) then return true end
	end
	local shop_retry = ext.shop_retry(hero)
	local chest_loot = run.chest_detour ~= nil and run.chest_detour == run.airlock_at and run.pickup_watch ~= nil and now() < (run.chest_loot_until or 0)
	if shop_retry and not chest_loot and now() - (run.shop_closed or -99) <= 4 then set_task("shop", "retry"); return true end
	if not chest_loot and (wants("GoShopping") or shop_retry) and now() - (run.shop_closed or -99) > 4 then
		run.shop_finishes = run.shop_finishes or {}
		run.shop_timeout_at = run.shop_timeout_at or {}
		run.talk_retries = run.talk_retries or {}
		local npc = pick_room_npc(function(name, n)
			local idx = Entity.GetIndex(n)
			return name == SHOPKEEPER and (run.shop_finishes[idx] or 0) == 0 and run.talked[idx] ~= "timeout"
		end, 4800)
		local has_timed_out_shop = false
		if not npc and run.in_airlock then
			local t_now_s = now()
			local best_s, best_sd = nil, math.huge
			local retry_s, retry_sd = nil, math.huge
			for _, n in ipairs(fight.world()) do
				if n ~= hero and Entity.IsAlive(n) and not Entity.IsDormant(n) then
					local nm = NPC.GetUnitName(n) or ""
					local idx = Entity.GetIndex(n)
					if nm == SHOPKEEPER and (run.shop_finishes[idx] or 0) == 0 then
						local o = Entity.GetAbsOrigin(n)
						local d = (o - hpos_room):Length2D()
						local banned = plates.is_bad_npc(n)
						local vis_ok = plates.point_visible(o) ~= false
						if run.talked[idx] ~= "timeout" then
							if d <= 3600 and vis_ok and (not banned or d <= 1400)
								and plates.near_path_ok(hpos_room, o, 340) then
								if d < best_sd then best_s, best_sd = n, d end
							end
						else
							has_timed_out_shop = true
							local tries = run.talk_retries[idx] or 0
							local since_to = t_now_s - (run.shop_timeout_at[idx] or 0)
							if tries < 3 and since_to >= 6.0 and d <= 3600 and vis_ok
								and plates.near_path_ok(hpos_room, o, 340) then
								if d < retry_sd then retry_s, retry_sd = n, d end
							end
						end
					end
				end
			end
			if best_s then
				local sidx = Entity.GetIndex(best_s)
				if run.old_npcs then run.old_npcs[sidx] = nil end
				if run.old_npc_pts then
					local so = Entity.GetAbsOrigin(best_s)
					for pi = #run.old_npc_pts, 1, -1 do
						local p = run.old_npc_pts[pi]
						if (so.x - p.x) ^ 2 + (so.y - p.y) ^ 2 <= 240 * 240 then
							table.remove(run.old_npc_pts, pi)
						end
					end
				end
				if run.bad_airlock_npcs then run.bad_airlock_npcs[sidx] = nil end
				log("shop: recovered active backstage shopkeeper", sidx, string.format("d=%.0f", best_sd))
				npc = best_s
			elseif retry_s then
				local ridx = Entity.GetIndex(retry_s)
				run.talk_retries[ridx] = (run.talk_retries[ridx] or 0) + 1
				run.talked[ridx] = nil
				if run.bad_airlock_npcs then run.bad_airlock_npcs[ridx] = nil end
				run.talk_watch, run.approach_watch, run.talk_direct_until = nil, nil, nil
				run.path, run.progress, run.walk_direct, run.walk_detour, run.last_move = nil, nil, nil, nil, nil
				run.plate_spot, run.plate_settled, run.plate_recheck = nil, nil, nil
				log("shop: retry shopkeeper", ridx, "try", run.talk_retries[ridx], string.format("d=%.0f", retry_sd))
				npc = retry_s
			end
		end
		if npc and plates.watch_approach(hero, npc, "shopkeeper") then
			local idx = Entity.GetIndex(npc)
			local t = now()
			local d_shop = (Entity.GetAbsOrigin(npc) - hpos_room):Length2D()
			local w = run.talk_watch
			if not w or w.idx ~= idx then
				run.talk_watch = {idx = idx, since = t, best_d = d_shop, best_t = t, seen = t}
			else
				local gap = t - (w.seen or t)
				if gap > 0.5 then w.since, w.best_t = w.since + gap, (w.best_t or w.since) + gap end
				w.seen = t
				if d_shop < (w.best_d or d_shop) - 80 then
					w.best_d, w.best_t = d_shop, t
				end
				local max_total = waiting_barrier and 55 or 18
				local max_stall = waiting_barrier and 50 or 10
				if (t - w.since > max_total) and (t - (w.best_t or w.since) > max_stall) then
					log("shop talk timeout", idx)
					run.talked[idx] = "timeout"
					run.shop_timeout_at[idx] = t
					run.talk_watch = nil
					npc = nil
				end
			end
			if npc then run.shop_click_at = now(); set_task("shop"); talk_to(npc); return true end
		elseif run.in_airlock and not has_timed_out_shop and (now() - (run.airlock_at or now())) < 18 then
			if plates.explore_corridor(hero) then return true end
		end
	end
	if not skip_loot and run.in_airlock and (now() - (run.airlock_at or now())) < 70 then
		local extra = pick_room_npc(function(name, n)
			local idx = Entity.GetIndex(n)
			return is_event_npc(name) and not run.talked[idx] and (run.visits[idx] or 0) == 0
		end, 4200)
		if extra and approach_event_npc(extra) then return true end
		if not next(run.shop_finishes or {}) and run.objectives.GoShopping == nil and now() - (run.shop_closed or -99) > 4 then
			run.shop_finishes = run.shop_finishes or {}
			local shop_npc = pick_room_npc(function(name, n)
				local idx = Entity.GetIndex(n)
				return name == SHOPKEEPER and not run.talked[idx] and (run.visits[idx] or 0) == 0 and (run.shop_finishes[idx] or 0) == 0
			end, 4200)
			if shop_npc and approach_event_npc(shop_npc) then
				run.shop_click_at = now()
				set_task("shop")
				return true
			end
		end
		local bdrop, binfo
		if not (NPC.HasModifier(hero, PLATE) or (phase_left() or 99) <= 15 or (run.objectives and run.objectives.StandOnPressurePlate == true)) then
			bdrop, binfo = nearest_pickup(hero, 2400, {fast = now() < (run.chest_loot_until or 0), check_path = true, safe_only = true, include_physical = true})
		end
		if bdrop and binfo and plates.approach_pickup(hero, bdrop, binfo, 4.2) then
			return true
		end
	end
	run.chest_watch = nil
	run.talk_watch = nil
	run.approach_watch = nil
	if run.in_airlock and os.clock() < (shared.orb_pump_hold_until or 0) and now() - (run.airlock_at or now()) < 120 then
		if NPC.IsRunning(hero) then order(ORDER.DOTA_UNIT_ORDER_STOP) end
		set_task("hold", "orb pump")
		return true
	end
	if wants("StandOnPressurePlate") or run.in_airlock then
		if stand_on_plate(hero) then return true end
	end
	if run.in_airlock and plates.explore_corridor(hero) then return true end
	return false
end

