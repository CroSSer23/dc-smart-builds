	elseif kind == "mystery" then
		if backstage_open() then
			local pos = Entity.GetAbsOrigin(hero)
			if sready.post_round_loot(hero, pos) then return true end
			side.mbox_done = true
			return false
		end
		local has_open = NPC.GetAbility(hero, "dark_carnival_mystery_box_open")
			or side.find_ability_matching(hero, {"mystery_box_open", "open_box"})
		local in_box = NPC.HasModifier(hero, "modifier_dark_carnival_mystery_box_in_box")
		local open_ready = has_open and (not Ability.IsHidden or not Ability.IsHidden(has_open))
			and (not Ability.IsActivated or Ability.IsActivated(has_open))
		local round_live = side.mbox_started or in_box or open_ready or run.mbox_picking
		if not round_live then
			if sready.step(hero, "mystery", nil, {mystery = true, rect_ok = true, quad_ok = true}) then return true end
			if sready.advance_into_room(hero, "mystery", {mystery = true}) then return true end
		end
		set_task("sideshow", "mystery")
		return true

	elseif kind == "brawl" then
		local pos = Entity.GetAbsOrigin(hero)
		local open_b = backstage_open()
		if run.brawl_done or side.brawl_done or (run.brawl_state and run.brawl_state.done) or open_b then
			fight.brawl = false
			run.brawl_done = true
			side.brawl_done = true
			if run.brawl_state then run.brawl_state.done = true end
			if open_b and sready.post_round_loot(hero, pos) then return true end
			local hb = run.brawl_state
			if not open_b and hb and hb.hold_until and t < hb.hold_until then
				set_task("sideshow", "brawl: wait exit")
				return true
			end
			return false
		end
		local bs = run.brawl_state
		if not bs or bs.enc ~= name then
			bs = {
				enc = name, entered = t, started = false, started_at = nil, done = false,
				saw_ready = false, max_ready = 0, my_ready_pos = nil, my_ready_t = nil,
				no_ready_since = nil, last_left = phase_left(), min_left = nil,
				logged_wait = false, hp_snap = {}, alive_snap = {}, last_nav_clear = t, brawl_o = nil,
			}
			run.brawl_state = bs
			plates.clear_nav_cache()
		end
		local t_in = t - bs.entered
		local cur_left = phase_left()
		local me_ready = sready.has_ready_mod(hero, {brawl = true})
		local peers, ready_peers = sready.update_peers(hero, t, {brawl = true})
		local any_hurt, any_dead, any_real_enemy = false, false, false
		local dmg_n = 0
		local inv_st = Enum.ModifierState and Enum.ModifierState.MODIFIER_STATE_INVULNERABLE or 8
		local my_idx = Entity.GetIndex(hero)
		local my_hp = hp_frac(hero)
		if bs.hp_snap[my_idx] == nil or my_hp > bs.hp_snap[my_idx] then bs.hp_snap[my_idx] = my_hp end
		if t_in >= 2.5 and (bs.hp_snap[my_idx] - my_hp) >= 0.10 then dmg_n = dmg_n + 1 end
		for _, u in ipairs(fight.world()) do
			if u ~= hero and NPC.IsHero(u) and not NPC.IsIllusion(u) and not Entity.IsDormant(u) then
				local uid = Entity.GetIndex(u)
				if not Entity.IsAlive(u) then
					if t_in >= 2.0 and bs.alive_snap[uid] then any_dead = true end
				else
					bs.alive_snap[uid] = true
					local ud = (Entity.GetAbsOrigin(u) - pos):Length2D()
					if ud <= 3600 then
						local uhp = hp_frac(u)
						if bs.hp_snap[uid] == nil or uhp > bs.hp_snap[uid] then bs.hp_snap[uid] = uhp end
						if t_in >= 2.5 and (bs.hp_snap[uid] - uhp) >= 0.10 then dmg_n = dmg_n + 1 end
						if not Entity.IsSameTeam(hero, u) and not NPC.HasState(u, inv_st) then
							any_real_enemy = true
						end
					end
				end
			end
		end
		local ready_n = (me_ready and 1 or 0) + #ready_peers
		if ready_n > (bs.max_ready or 0) then bs.max_ready = ready_n end
		if me_ready then
			bs.my_ready_pos = pos
			bs.my_ready_t = t
		end
		if ready_n >= 1 then
			bs.saw_ready = true
			bs.no_ready_since = nil
		elseif bs.saw_ready then
			bs.no_ready_since = bs.no_ready_since or t
		end
		local lost_my_ready = bs.my_ready_pos ~= nil and not me_ready and #ready_peers == 0
			and (pos - bs.my_ready_pos):Length2D() <= 115
			and bs.my_ready_t ~= nil and (t - bs.my_ready_t) <= 2.5
		if dmg_n >= 2 or (dmg_n >= 1 and ready_n == 0 and ((bs.max_ready or 0) >= 2 or t_in >= 8.0)) then
			any_hurt = true
		end
		local active_mod = false
		for _, m in ipairs(NPC.GetModifiers(hero) or {}) do
			local mn = (Modifier.GetName(m) or ""):lower()
			if (mn:find("player_battle", 1, true) or mn:find("brawl", 1, true))
				and (mn:find("active", 1, true) or mn:find("fight", 1, true) or mn:find("combat", 1, true) or mn:find("pvp", 1, true))
				and not mn:find("prep", 1, true) and not mn:find("wait", 1, true) and not mn:find("ready", 1, true) then
				active_mod = true
				break
			end
		end
		local timer_jumped = t_in >= 3.0 and cur_left ~= nil and bs.last_left ~= nil and (cur_left > bs.last_left + 8)
		if cur_left ~= nil then bs.last_left = cur_left end

		if not bs.started then
			local reason = nil
			if any_hurt then reason = "hero_damaged"
			elseif any_dead then reason = "hero_dead"
			elseif active_mod then reason = "active_mod"
			elseif timer_jumped then reason = "timer_reset"
			elseif any_real_enemy and #ready_peers == 0 and not me_ready and t_in >= 2.5 then reason = "enemy_team"
			elseif lost_my_ready and (bs.max_ready or 0) >= 2 then reason = "my_pad_cleared"
			elseif (bs.max_ready or 0) >= 3 and bs.no_ready_since and (t - bs.no_ready_since) >= 0.8 and t_in >= 3.5 then reason = "ready_cleared"
			elseif t_in >= 46.5 then reason = "prep_timeout"
			end
			if reason then
				bs.started = true
				bs.started_at = t
				fight.brawl = true
				plates.clear_nav_cache()
				log("brawl: FIGHT started", reason, string.format("t=%.1fs left=%s max_r=%d", t_in, tostring(cur_left), bs.max_ready or 0))
			else
				fight.brawl = false
				bs.brawl_o = bs.brawl_o or sready.find_room_origin(hero, "brawl")
				if not bs.logged_wait then
					bs.logged_wait = true
					log("brawl: pre-start -> stepping onto free corner button")
				end
				if sready.step(hero, "brawl", bs.brawl_o, {rect_ok = true, quad_ok = true, brawl = true}) then return true end
				if not me_ready then
					if t - (bs.last_nav_clear or 0) >= 1.5 then
						bs.last_nav_clear = t
						plates.clear_nav_cache()
					end
					if sready.advance_into_room(hero, "brawl", {brawl = true, fallback_pos = bs.brawl_o}) then return true end
				end
				if me_ready then
					set_task("sideshow", "brawl: ready")
				else
					set_task("sideshow", "brawl: find button")
				end
				return true
			end
		end

		local tally = NPC.HasModifier(hero, "modifier_dark_carnival_player_battle_damage_tally")
		if any_real_enemy then bs.saw_real = true end
		if tally then bs.saw_tally = true end
		if cur_left ~= nil and cur_left > 0 then
			bs.min_left = bs.min_left and math.min(bs.min_left, cur_left) or cur_left
			bs.zero_at, bs.flip_at = nil, nil
		elseif bs.started_at and (t - bs.started_at) >= 12.0 and cur_left == 0 and bs.min_left and bs.min_left <= 4 then
			if not bs.zero_at then
				bs.zero_at = t
				log("brawl: timer 0, waiting for gate", "real=" .. tostring(any_real_enemy), "tally=" .. tostring(tally))
			end
			local flip = not any_real_enemy and not tally and (bs.saw_real or bs.saw_tally)
			bs.flip_at = flip and (bs.flip_at or t) or nil
			local pvp_over = bs.flip_at ~= nil and (t - bs.flip_at) >= 1.5
			if pvp_over or (t - bs.zero_at) >= 25 then
				fight.brawl = false
				run.brawl_done = true
				side.brawl_done = true
				bs.done = true
				plates.clear_nav_cache()
				if pvp_over then
					bs.hold_until = t + 15
					log("brawl: round ended (pvp over) -> hold in arena")
					set_task("sideshow", "brawl: wait exit")
					return true
				end
				log("brawl: round ended (timer 0 fallback)")
				return false
			end
		end

		fight.brawl = true
		local near_foes = fight.enemies(hero, pos, 540)
		local hp_b = hp_frac(hero)
		local function pick_log(tag, drop, info)
			if bs.pick_logged == drop then return end
			bs.pick_logged = drop
			local nd = 9999
			for _, u in ipairs(fight.enemies(hero, pos, 1300)) do
				if u.hero then nd = math.min(nd, math.sqrt((u.x - pos.x) ^ 2 + (u.y - pos.y) ^ 2)) end
			end
			log("brawl pick", tag, tostring(info.kind), string.format("hp=%.2f hero_d=%.0f", hp_b, nd))
		end
		if hp_b < 0.68 and #fight.enemies(hero, pos, 300) == 0 then
			local hdrop, hinfo = nearest_pickup(hero, 1100, {fast = true, safe_only = true, heal_priority = true, heal_only = true, hp_thresh = 0.78, check_path = true})
			if hdrop and hinfo and plates.approach_pickup(hero, hdrop, hinfo, 2.6) then
				pick_log("heal", hdrop, hinfo)
				set_task("sideshow", "brawl heal")
				return true
			end
		end
		if #near_foes == 0 then
			local bdrop, binfo = nearest_pickup(hero, 950, {fast = true, safe_only = true, check_path = true})
			local hero_near = false
			if hp_b < 0.5 then
				for _, u in ipairs(fight.enemies(hero, pos, 1300)) do
					if u.hero then hero_near = true break end
				end
			end
			if bdrop and binfo and not hero_near and (binfo.kind == "life" or binfo.kind == "coin" or binfo.kind == "tome" or binfo.kind == "affix") then
				if plates.approach_pickup(hero, bdrop, binfo, 2.8) then
					pick_log("loot", bdrop, binfo)
					set_task("sideshow", "brawl loot")
					return true
				end
			end
		end
		return false
	end

	local pos = Entity.GetAbsOrigin(hero)
	if backstage_open() then
		if sready.post_round_loot(hero, pos) then return true end
		return false
	end
	local short = (name ~= "" and name or "bonus"):gsub("^bonus_", ""):gsub("_", " ")
	if sready.step(hero, short, nil, {rect_ok = true, quad_ok = true}) then return true end
	if side.unknown_logged ~= name and name ~= "" then
		side.unknown_logged = name
		log("sideshow unknown encounter", name)
	end
	if #fight.enemies(hero, pos, 3000) > 0 then return false end
	local rewards = side.scan_pickups_and_hazards(hero, pos, 2200)
	if #rewards > 0 then
		local best_r = rewards[1]
		if best_r and best_r.pos then
			walk_to(best_r.pos, false)
			set_task("sideshow", short)
			return true
	end
	end
	if sready.advance_into_room(hero, short, {}) then return true end
	local gdrop, ginfo = nearest_pickup(hero, 1800, {fast = true, safe_only = true, check_path = true})
	if gdrop and plates.approach_pickup(hero, gdrop, ginfo, 3.5) then
		set_task("sideshow", (name ~= "" and name or "bonus"):gsub("^bonus_", ""):gsub("_", " "))
		return true
	end
	return false
end

