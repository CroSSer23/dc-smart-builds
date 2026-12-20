	if wants("OpenEliteChest") then
		local chest = pick_room_npc(function(name, n)
			return is_backstage_chest(name, n, true)
		end, 4200)
		if chest and open_chest_npc(chest, true) then return true end
	end
	if run.in_airlock and (now() - (run.airlock_at or now())) < 70 then
		if run.chest_watch then
			local ok_ce, ce = false, nil
			if Entity.Get then ok_ce, ce = pcall(Entity.Get, run.chest_watch.idx) end
			if not (ok_ce and ce and Entities.Contains(ce) and Entity.IsAlive(ce)) then
				run.opened_chests = run.opened_chests or {}
				run.opened_chests[run.chest_watch.idx] = true
				run.chest_watch = nil
				run.chest_stick = nil
				run.chest_loot_until = now() + 1.6
				run.next_pickup_scan = 0
			end
		end
		local _, r_al = plates.ally_info(hero)
		local bc_range = (#r_al >= 2) and 900 or 2600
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
		if bonus_chest and open_chest_npc(bonus_chest, false) then return true end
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
		local npc = pick_room_npc(function(name, n)
			local idx = Entity.GetIndex(n)
			return name == SHOPKEEPER and (run.shop_finishes[idx] or 0) == 0 and run.talked[idx] ~= "timeout"
		end, 4800)
		if not npc and run.in_airlock then
			local best_s, best_sd = nil, math.huge
			for _, n in ipairs(fight.world()) do
				if n ~= hero and Entity.IsAlive(n) and not Entity.IsDormant(n) then
					local nm = NPC.GetUnitName(n) or ""
					local idx = Entity.GetIndex(n)
					if nm == SHOPKEEPER and (run.shop_finishes[idx] or 0) == 0 and run.talked[idx] ~= "timeout" then
						local o = Entity.GetAbsOrigin(n)
						local d = (o - hpos_room):Length2D()
						local banned = plates.is_bad_npc(n)
						local vis_ok = plates.point_visible(o) ~= false
						if d <= 3600 and vis_ok and (not banned or d <= 1400)
							and plates.near_path_ok(hpos_room, o, 340) then
							if d < best_sd then best_s, best_sd = n, d end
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
			end
		end
		if npc and plates.watch_approach(hero, npc, "shopkeeper") then
			local idx = Entity.GetIndex(npc)
			local t = now()
			local w = run.talk_watch
			local hp = Entity.GetAbsOrigin(hero)
			local sd = (Entity.GetAbsOrigin(npc) - hp):Length2D()
			if not w or w.idx ~= idx then
				run.talk_watch = {idx = idx, since = t, best = sd, start = t, seen = t, px = hp.x, py = hp.y}
			else
				local gap = t - (w.seen or t)
				if gap > 0.5 then w.since, w.start = w.since + gap, (w.start or t) + gap end
				w.seen = t
				local moved = t < (run.talk_direct_until or 0) and run.talk_direct_npc == idx and ((hp.x - (w.px or hp.x)) ^ 2 + (hp.y - (w.py or hp.y)) ^ 2) > 22500
				if sd < (w.best or math.huge) - 120 or moved then
					w.best, w.since, w.px, w.py = math.min(sd, w.best or sd), t, hp.x, hp.y
				end
			end
			w = run.talk_watch
			if w.idx == idx and (t - w.since > 14 or t - (w.start or t) > 60) then
				log("shop talk timeout", idx, string.format("d=%.0f", sd))
				run.talked[idx] = "timeout"
				run.talk_watch = nil
				npc = nil
			end
			if npc then run.shop_click_at = now(); set_task("shop"); talk_to(npc); return true end
		elseif run.in_airlock and (now() - (run.airlock_at or now())) < 18 then
			if plates.explore_corridor(hero) then return true end
		end
	end
	if run.in_airlock and (now() - (run.airlock_at or now())) < 70 then
		local extra = pick_room_npc(function(name, n)
			local idx = Entity.GetIndex(n)
			return is_event_npc(name) and not run.talked[idx] and (run.visits[idx] or 0) == 0
		end, 4200)
		if extra and approach_event_npc(extra) then return true end
		if run.objectives.GoShopping == nil and now() - (run.shop_closed or -99) > 4 then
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

