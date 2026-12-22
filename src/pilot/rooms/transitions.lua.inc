local function stalled(pos, goal, patience, loiter)
	local p = run.progress
	local d = path_length and path_length(pos, goal) or (pos - goal):Length2D()
	local t = now()
	if not p or (p.goal - goal):Length2D() > 200 then
		p = {goal = goal, best = d, best_pos = pos, since = t, move_x = pos.x, move_y = pos.y, moved_at = t}
		run.progress = p
	end
	if math.sqrt((pos.x - p.move_x) ^ 2 + (pos.y - p.move_y) ^ 2) > 100 then
		p.move_x, p.move_y, p.moved_at = pos.x, pos.y, t
	end
	if d < p.best - 100 then p.best, p.best_pos, p.since = d, pos, t end
	local still_walking = (t - p.moved_at) < 3.5 and (t - p.since) < (patience or 6) * 2.5
	if loiter and d > 700 then
		local L = run.loiter
		if (run.atk_order_t or 0) > t then run.atk_order_t = nil end
		if not L or t - L.last > 2.5 or t < L.last then
			L = {x = pos.x, y = pos.y, t = t, last = t, hold = 0}
			run.loiter = L
		end
		L.last = t
		if t < L.hold and L.fired and L.fired ~= loiter then
			L.fired = nil
			return true, p.best_pos, t - p.since
		end
		if not L.g then L.g, L.b = goal, d elseif (goal - L.g):Length2D() > 200 then L.mix = true end
		if (pos.x - L.x) ^ 2 + (pos.y - L.y) ^ 2 > 810000 or (run.atk_order_t or 0) > L.t or (not L.mix and d < L.b - 400) then
			L.x, L.y, L.t, L.g, L.b, L.mix = pos.x, pos.y, t, goal, d, nil
		elseif t - L.t > (patience or 6) + 4 then
			log("loiter: no net progress", loiter, string.format("%.1fs near %.0f,%.0f", t - L.t, L.x, L.y))
			L.hold, L.fired, L.x, L.y, L.t, L.g, L.mix = t + 1.5, loiter, pos.x, pos.y, t, nil, nil
			return true, p.best_pos, t - p.since
		end
	end
	return (not still_walking) and (t - p.since > (patience or 6)), p.best_pos, t - p.since
end

local walk_to

local function talk_to(npc)
	local last = run.last_move
	local t = now()
	local hero = Heroes.GetLocal()
	local pos, npos = Entity.GetAbsOrigin(hero), Entity.GetAbsOrigin(npc)
	local d = (npos - pos):Length2D()
	if d > 400 and (t >= (run.talk_direct_until or 0) or run.talk_direct_npc ~= Entity.GetIndex(npc)) then
		local w, dt = run.walk, run.walk_detour
		local is_shop = NPC.GetUnitName(npc) == SHOPKEEPER
		local blocked = (dt ~= nil and (dt.goal - npos):Length2D() < 340) or (w ~= nil and (w.goal - npos):Length2D() < 160 and (w.stalls or 0) > 0)
		if blocked or (is_shop and d > 1200) or stalled(pos, npos, 3) then
			run.talk_direct_until, run.talk_direct_npc, run.progress, run.walk_detour, run.path, last = t + 20, Entity.GetIndex(npc), nil, nil, nil, nil
			log(is_shop and "shop: engine walk" or "talk: engine walk", string.format("d=%.0f", d), blocked and "blocked" or "")
		else
			walk_to(npos)
			return
		end
	end
	if last and last.npc == npc and t < (last.until_t or 0) then return end
	order(ORDER.DOTA_UNIT_ORDER_MOVE_TO_TARGET, npc)
	run.last_move = {npc = npc, pos = Entity.GetAbsOrigin(npc), until_t = t + 1.5}
end

local plates = {}

local hud_cache = {}
local function hud_panel(id)
	local p = hud_cache[id]
	if p and p:IsValid() then return p end
	local root = Panorama.GetPanelByName("DotaHud", false)
	p = root and root:FindChildTraverse(id)
	hud_cache[id] = p
	return p
end

local function read_hud()
	local was_airlock = run.in_airlock
	local game_hud = hud_panel("DarkCarnivalGameHUD")
	run.in_airlock = ext.airlock_hud(game_hud ~= nil and game_hud:HasClass("Airlock"))
	shared.in_airlock = run.in_airlock
	if run.in_airlock and not was_airlock then
		run.exit_push, run.exit_push_ban, run.exit_blocked_goal, run.route_deadline = nil, nil, nil, nil
		run.route_grid, run.bad_targets, run.nav_stick = nil, nil, nil
		local hero = Heroes.GetLocal()
		ext.clear_dodge()
		run.talked, run.visits, run.talk_retries, run.shop_finishes, run.shop_timeout_at = {}, {}, {}, {}, {}
		run.airlock_clock_seen, run.airlock_open_at = nil, nil
		run.talk_watch, run.airlock_at, run.backstage_since, run.plate_direct_until = nil, now(), nil, nil
		run.talk_direct_until, run.shop_closed, run.walk_direct = nil, nil, nil
		run.barrier_cache, run.barrier_locked, run.barrier_tgt, run.in_vestibule, run.exit_commit_until = nil, nil, nil, nil, nil
		run.to_exit_lock, run.flee_lock, run.breakout, run.body_jam, run.body_trapped_until, run.body_trapped_pos, run.exit_jam = nil, nil, nil, nil, nil, nil, nil
		run.plate_unmet_since, run.shop_click_at = nil, nil
		run.wall_cells, run.path, run.last_move = nil, nil, nil
		run.plate_try, run.plate_spot, run.plate_arrived = 0, nil, nil
		run.backstage_open, run.ten_left, run.timed_stage = false, nil, nil
		run.boss_samples, run.boss_hopeless, run.survive_boss = nil, nil, nil
		run.stage_teleported = false
		run.airlock, run.arrow, run.exit_cache, run.exit_last = nil, nil, nil, nil
		run.last_exit_goal, run.exit_route, run.door_side_t = nil, nil, nil
		run.exit_min_dist, run.finale_commit_until = nil, nil
		run.wall_cells, run.wall_version = nil, (run.wall_version or 0) + 1
		run.path, run.progress, run.spot, run.last_move = nil, nil, nil, nil
		run.bad_airlocks, run.entry_airlocks = {}, {}
		run.bad_airlock_npcs, run.cur_airlock_seen, run.approach_watch, run.explore_pt, run.explore_prev = {}, {npcs = {}, als = {}}, nil, nil, nil
		run.explore_steps, run.plate_settled, run.plate_recheck, run.plate_ready_cnt = 0, nil, nil, 0
		run.plate_lock_until = nil
		run.opened_chests, run.chest_watch, run.chest_loot_until = {}, nil, nil
		run.pickup_watch, run.pickup_skip_temp, run.pickup_skip, run.pickup_meta = nil, {}, {}, nil
		run.loot_crate_skip, run.quest_chest_retry = nil, nil
		run.chest_site, run.chest_opened, run.next_pickup_scan = nil, nil, 0
		run.airlock_entry = hero and Entity.GetAbsOrigin(hero) or nil
		run.last_al_pos = run.airlock_entry
		if run.airlock_entry and plates.mark_entry_airlock then
			plates.mark_entry_airlock(run.airlock_entry)
		end
		Config.WriteString("dc_shared", "shop_done", "")
	elseif run.in_airlock and was_airlock then
		local hero = Heroes.GetLocal()
		if hero then
			local hpos = Entity.GetAbsOrigin(hero)
			if run.last_al_pos and (hpos - run.last_al_pos):Length2D() > 1400 then
				if plates.retire_airlock then plates.retire_airlock() end
				run.airlock_entry = hpos
				run.bad_airlocks, run.entry_airlocks, run.bad_airlock_npcs = {}, {}, {}
				run.cur_airlock_seen, run.approach_watch, run.explore_pt = {npcs = {}, als = {}}, nil, nil
				run.airlock_clock_seen, run.airlock_open_at, run.shop_timeout_at = nil, nil, {}
		run.explore_steps, run.plate_settled, run.plate_recheck, run.plate_ready_cnt = 0, nil, nil, 0
				run.plate_spot, run.plate_arrived, run.path = nil, nil, nil
			run.nav_stick = nil
				run.nav_cache, run.nav_cache_n, run.path_ok_cache, run.ent_cache, run.walk_detour, run.walk_osc = nil, 0, nil, nil, nil, nil
				if plates.mark_entry_airlock then plates.mark_entry_airlock(hpos) end
			end
			run.last_al_pos = hpos
			if plates.track_airlock_entities then plates.track_airlock_entities(hero) end
		end
	elseif was_airlock and not run.in_airlock then
		run.barrier_cache, run.barrier_locked, run.barrier_tgt, run.in_vestibule, run.exit_commit_until = nil, nil, nil, nil, nil
		run.airlock_clock_seen, run.airlock_open_at, run.shop_timeout_at, run.opt_open_since = nil, nil, nil, nil
		run.to_exit_lock, run.flee_lock, run.breakout, run.body_jam, run.body_trapped_until, run.body_trapped_pos, run.exit_jam = nil, nil, nil, nil, nil, nil, nil
		run.exit_min_dist, run.finale_commit_until = nil, nil
		run.plate_unmet_since, run.shop_click_at = nil, nil
		run.wall_cells, run.path, run.last_move, run.channel_wait = nil, nil, nil, nil
		if plates.retire_airlock then plates.retire_airlock() end
		local lh = Heroes.GetLocal()
		run.stage_start_at = now()
		run.stage_start_pos = lh and Entity.GetAbsOrigin(lh) or run.last_al_pos
		run.stage_teleported = false
		run.backstage_open, run.backstage_event, run.ten_left, run.backstage_since, run.timed_stage, run.greedy_until = false, false, nil, nil, nil, nil
		run.had_boss_obj, run.had_survive_obj, run.boss_killed, run.boss_killed_at = false, false, false, nil
		run.boss_samples, run.boss_hopeless, run.survive_boss = nil, nil, nil
		run.last_boss_pos, run.boss_center_pt = nil, nil
		run.opened_chests, run.chest_watch, run.chest_loot_until = {}, nil, nil
		run.loot_crate_skip, run.quest_chest_retry = nil, nil
		run.pickup_watch, run.pickup_skip_temp, run.pickup_skip, run.pickup_meta = nil, {}, {}, nil
		run.airlock, run.arrow, run.exit_cache, run.exit_last = nil, nil, nil, nil
		run.last_exit_goal, run.exit_route, run.door_side_t = nil, nil, nil
		run.hold, run.hold_override, run.safe = nil, nil, nil
		run.plate_try, run.plate_spot, run.plate_arrived, run.plate_direct_until, run.plate_lock_until = 0, nil, nil, nil, nil
		run.wall_cells, run.wall_version = nil, (run.wall_version or 0) + 1
		run.nav_cache, run.nav_cache_n, run.path_ok_cache, run.walk_detour, run.walk_direct, run.walk_osc = nil, 0, nil, nil, nil, nil
		run.route_grid, run.bad_targets, run.nav_stick = nil, nil, nil
		run.ent_cache = nil
		run.path, run.progress, run.spot, run.last_move = nil, nil, nil, nil
		run.airlock_entry, run.entry_airlocks, run.bad_airlocks = nil, {}, {}
		run.bad_airlock_npcs, run.cur_airlock_seen, run.approach_watch, run.explore_pt, run.last_al_pos, run.explore_prev = {}, {npcs = {}, als = {}}, nil, nil, nil, nil
		run.explore_steps, run.plate_settled, run.plate_recheck, run.plate_ready_cnt = 0, nil, nil, 0
		run.plate_avoid, run.plate_entered_at, run.plate_overlap_since = nil, nil, nil
		run.escort_vip, run.escort_since, run.escort_rocks, run.escort_watch, run.escort_roam, run.escort_waiting = nil, nil, nil, nil, nil, nil
		run.hit_at, run.pressure, run.heavy_melee = nil, nil, nil
		fight.hurt_by = nil
		if run.side_reset then run.side_reset() end
		if run.sready_reset then run.sready_reset(run.encounter or "") end
		if plates.get_scene_lists then plates.get_scene_lists(true) end
	end
	local prev_enc = run.encounter or ""
	run.encounter = ""
	for _, class in ipairs(game_hud and game_hud:GetClassList() or {}) do
		if class:find("^combat_") or class:find("^bonus_") or class:find("^sideshow_") or class:find("^minigame_") then
			run.encounter = class
			if class == "combat_16_cogliacci_transformed" then break end
		end
	end
	shared.run_stage = run.encounter
	do
		local lh_tp = Heroes.GetLocal()
		if lh_tp and Entity.IsAlive(lh_tp) then
			local hp_tp = Entity.GetAbsOrigin(lh_tp)
			local jump = run.last_hero_pos and (hp_tp - run.last_hero_pos):Length2D() or 0
			local room_changed = was_airlock or (run.encounter ~= "" and run.encounter ~= prev_enc)
			if was_airlock or run.in_airlock or run.encounter ~= prev_enc then fight.last_blink = nil end
			if jump > 950 then
				local blink = fight.last_blink
				fight.last_blink = nil
				local age = blink and now() - blink.at
				local landed = blink and blink.hero == lh_tp and age >= 0 and age <= 1.5
					and (hp_tp.x - blink.x)^2 + (hp_tp.y - blink.y)^2 <= 160^2
				if not run.in_airlock and (room_changed or not landed) then
					run.prev_room_pos = Vector(run.last_hero_pos.x, run.last_hero_pos.y, run.last_hero_pos.z or 0)
					if plates.retire_airlock then plates.retire_airlock(run.prev_room_pos) end
					run.stage_start_pos = hp_tp
					run.stage_start_at = now()
					run.stage_teleported = true
					run.plate_spot, run.plate_arrived, run.plate_avoid, run.plate_lock_until = nil, nil, nil, nil
					run.airlock, run.path, run.progress, run.walk_detour, run.walk_direct = nil, nil, nil, nil, nil
					run.nav_cache, run.nav_cache_n, run.path_ok_cache, run.ent_cache = nil, 0, nil, nil
					run.boss_center_pt, run.pickup_watch, run.pickup_meta = nil, nil, nil
					if run.side_reset then run.side_reset() end
					if run.sready_reset then run.sready_reset(run.encounter or "") end
					if plates.get_scene_lists then plates.get_scene_lists(true) end
					run._obj_hud_next = 0
				elseif landed then
					run.path, run.progress, run.walk_detour, run.walk_direct = nil, nil, nil, nil
				end
			end
			if run.died_at then
				if (run.stage_start_at or 0) > run.died_at then run.stage_start_pos = hp_tp end
				run.died_at = nil
			end
			run.last_hero_pos = hp_tp
		elseif lh_tp then
			run.last_hero_pos = nil
			run.died_at = run.died_at or now()
		end
	end
	if run.encounter ~= prev_enc then
		fight.void_phase = nil
		if run.encounter ~= "" and run.outpost_room ~= run.encounter then
			run.outpost_room = run.encounter
			run.outposts_cleared, run.obj_done = nil, nil
		end
		if run.encounter ~= "" then run.last_combat_room = run.encounter end
		run.jr_room(prev_enc, run.encounter)
		run.j_focus, run.j_focus_nm = nil, nil
		run.plate_avoid, run.plate_entered_at, run.plate_overlap_since, run.plate_lock_until = nil, nil, nil, nil
		run.nav_cache, run.nav_cache_n, run.path_ok_cache, run.ent_cache = nil, 0, nil, nil
		run.boss_center_pt, run.last_boss_pos, run.pickup_watch, run.brawl_state, run.brawl_done, run.last_ping = nil, nil, nil, nil, false, nil
		local entering_bonus = run.encounter:find("^bonus_") or run.encounter:find("^sideshow_") or run.encounter:find("^minigame_")
		local leaving_bonus = prev_enc:find("^bonus_") or prev_enc:find("^sideshow_") or prev_enc:find("^minigame_")
		if (entering_bonus or leaving_bonus) and run.side_reset then
			run.side_reset()
		end
		if entering_bonus then
			if plates.retire_airlock and run.prev_room_pos then plates.retire_airlock(run.prev_room_pos) end
			if run.sready_reset then run.sready_reset(run.encounter) end
			if plates.clear_nav_cache then plates.clear_nav_cache() elseif plates.get_scene_lists then plates.get_scene_lists(true) end
			local lh_b = Heroes.GetLocal()
			if lh_b then run.stage_start_pos = Entity.GetAbsOrigin(lh_b) end
			run.stage_start_at = now()
			log("encounter bonus enter", run.encounter)
		end
	end
	fight.brawl = run.encounter == "bonus_player_battle" and not run.brawl_done
		and (run.brawl_state ~= nil and run.brawl_state.started == true and not run.brawl_state.done)
		and not run.backstage_open
	local t_hud = os.clock()
	if run.in_airlock ~= was_airlock or run.encounter ~= prev_enc or t_hud >= (run._obj_hud_next or 0) then
		run._obj_hud_next = t_hud + 0.25
		local list = hud_panel("StageObjectiveList")
		local out = {}
		if list then
			for i = 0, list:GetChildCount() - 1 do
				local entry = list:GetChild(i)
				if entry and entry:IsVisible() then
					for _, class in ipairs(entry:GetClassList() or {}) do
						local kind = class:match("^DarkCarnival_StageObjective_(%w+)$")
						if kind then
							local done = entry:HasClass("Complete")
							if out[kind] == nil then
								out[kind] = done
							else
								out[kind] = out[kind] and done
							end
						end
					end
				end
			end
		end
		if prev_enc == run.encounter and run.objectives and run.objectives.Survive == false and out.Survive == nil and out.DefeatBoss == nil
			and not run.backstage_event and not run.in_airlock then
			local gm = run.gamemode
			local left = gm and Entities.Contains(gm) and Entity.GetField(gm, "m_nPhaseTimeLeft")
			if type(left) == "number" and left > 3 then out.Survive = false end
		end
		run.objectives = out
	end
	local out = run.objectives or {}
	if run.in_airlock and out.OpenEliteChest == true and not run.chest_opened then
		run.chest_opened, run.chest_loot_until, run.next_pickup_scan = now(), now() + 18, 0
	end
	if out.Survive ~= nil or out.DefeatBoss ~= nil then run.timed_stage = true end
	if out.DefeatBoss == false then run.had_boss_obj = true end
	if out.Survive == false then run.had_survive_obj = true end
	local enc_fb = (run.encounter or ""):lower()
	local is_final_enc = (enc_fb:find("cogliacci_transformed", 1, true) or enc_fb:find("ringmaster", 1, true) or enc_fb:find("final", 1, true)) ~= nil
	if out.DefeatBoss == true then
		if not run.boss_killed then run.boss_killed_at = now() end
		run.boss_killed = true
		shared.boss_killed = true
		if is_final_enc then shared.final_boss_killed = true end
		run.backstage_open = true
	elseif run.had_boss_obj and out.DefeatBoss == nil and out.Survive == nil and out.GetBackstage == false then
		run.boss_killed = true
		shared.boss_killed = true
		if is_final_enc then shared.final_boss_killed = true end
		run.backstage_open = true
	elseif run.had_survive_obj and out.Survive == nil and out.DefeatBoss == nil and out.GetBackstage == false then
		run.backstage_open = true
	end
	if out.Survive == false and out.DefeatBoss == nil and run.backstage_open and not run.backstage_event and not run.arrow then
		local gm = run.gamemode
		local tl = (gm and Entities.Contains(gm)) and Entity.GetField(gm, "m_nPhaseTimeLeft") or nil
		if type(tl) == "number" and tl > 3 then
			run.backstage_open = false
		end
	end
	if out.DefeatBoss == false and (run.backstage_open or run.boss_killed) and not run.backstage_event and not run.arrow then
		run.backstage_open, run.boss_killed, run.backstage_since = false, false, nil
	end
end

