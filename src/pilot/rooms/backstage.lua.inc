local function backstage_open()
	if run.backstage_event then return true end
	if run.objectives.Survive == false or run.objectives.DefeatBoss == false then return false end
	if run.objectives.GetBackstage == true then return true end
	if run.backstage_open or run.boss_killed or run.objectives.Survive == true or run.objectives.DefeatBoss == true then return true end
	if run.arrow then return true end
	if run.objectives.StandOnPressurePlate == false then return false end
	local enc = (run.encounter or ""):lower()
	local is_bonus = enc:find("^bonus_") ~= nil or enc:find("^sideshow_") ~= nil or enc:find("^minigame_") ~= nil
	if is_bonus then
		if run.objectives.GetBackstage == false and (now() - (run.stage_start_at or 0)) >= 4.0 then
			return true
		end
		return false
	end
	if run.timed_stage then return false end
	return run.objectives.GetBackstage == false
end

local function wants(kind)
	return run.objectives[kind] == false
end

local function on_event(name, data)
	local hero = Heroes.GetLocal()
	local lp = Players and Players.GetLocal and Players.GetLocal() or nil
	local my_pid = lp and Player and Player.GetPlayerID and Player.GetPlayerID(lp) or nil
	local pid_ok = my_pid == nil or (data.player_id == nil or data.player_id == my_pid)
	local mine = hero and pid_ok and (data.entindex_hero == nil or data.entindex_hero == Entity.GetIndex(hero))
	log("event", name, data.notification_type or data.event_npc_name or "")
	if name == "dark_carnival_show_airlock_arrow" or name == "dark_carnival_hide_airlock_arrow" then
		local a_pid, a_idx = tonumber(data.player_id), tonumber(data.entindex_hero)
		if a_pid and a_pid >= 0 and my_pid and a_pid ~= my_pid then return end
		if a_idx and a_idx > 0 and hero and a_idx ~= Entity.GetIndex(hero) then return end
	end
	if name == "dark_carnival_show_airlock_arrow" then
		local ax, ay, az = tonumber(data.x) or 0, tonumber(data.y) or 0, tonumber(data.z) or 0
		if math.abs(ax) + math.abs(ay) <= 64 then
			log("show_airlock_arrow ignored: junk coordinates", string.format("%.0f,%.0f", ax, ay))
		else
			if not run.arrow then run.arrow_at = now() end
			run.arrow = Vector(ax, ay, az)
			run.exit_last = run.arrow
			run.exit_cache = {pos = run.arrow, until_t = now() + 2.5}
			if run.objectives.Survive ~= false then
				run.backstage_open = true
				run.backstage_event = true
				if run.had_boss_obj or run.objectives.DefeatBoss ~= nil then run.boss_killed = true end
				if plates.clear_nav_cache then plates.clear_nav_cache() end
			end
		end
	elseif name == "dark_carnival_hide_airlock_arrow" then
		run.arrow_hide_at = now()
		if run.arrow then run.exit_last = run.arrow end
		run.arrow = nil
	elseif name == "dark_carnival_ping" then
		local px, py, pz = tonumber(data.x or data.pos_x), tonumber(data.y or data.pos_y), tonumber(data.z or data.pos_z) or 0
		if px and py and (px ~= 0 or py ~= 0) then
			run.last_ping = {pos = Vector(px, py, pz), at = now()}
		end
	elseif name == "dark_carnival_show_direction_hint" then
		run.hints[data.hint_id or 0] = {pos = Vector(data.x or 0, data.y or 0, data.z or 0), entindex = data.entindex}
	elseif name == "dark_carnival_hide_direction_hint" then
		run.hints[data.hint_id or 0] = nil
	elseif name == "interact_event_npc" and mine then
		local idx = data.entindex_event_npc or -1
		local npc_name = data.event_npc_name or ""
		if npc_name == SHOPKEEPER then
			local ui_root = hud_panel("CustomUIRoot")
			local ok_so, shop_vis = false, false
			if ui_root then ok_so, shop_vis = pcall(ui_root.HasClass, ui_root, "ShopIsOpen") end
			if not (ok_so and shop_vis) then
				local on_plate_now = hero and NPC.HasModifier(hero, PLATE)
				local already_done = run.shop_finishes and (run.shop_finishes[idx] or 0) > 0
				local recent_click = (now() - (run.shop_click_at or -99)) <= 3.8
				local manual_click = not recent_click and now() - (ext.last_manual_prep or -99) <= 10
				local near_shop = false
				if hero and ((recent_click and not on_plate_now and not already_done) or manual_click) then
					local hpos = Entity.GetAbsOrigin(hero)
					local reach = manual_click and 650 or 460
					for _, u in ipairs(fight.world()) do
						if (idx > 0 and Entity.GetIndex(u) == idx) or NPC.GetUnitName(u) == SHOPKEEPER then
							if (Entity.GetAbsOrigin(u) - hpos):Length2D() <= reach then near_shop = true break end
						end
					end
				end
				if not near_shop then return end
				log("shop: dialog accepted", manual_click and "manual" or "self", idx)
			end
			shared.shop_entindex = idx
			Config.WriteString("dc_shared", "shop_done", "")
		end
		run.talk_watch = nil
		run.dialog = {npc = npc_name, entindex = idx, opened = now(), visit = (run.visits[idx] or 0) + 1}
		run.visits[idx] = run.dialog.visit
	elseif name == "interact_event_npc_response" and mine then
		local is_dismiss = (data.dismiss or 0) == 1 or (data.event_npc_response or 0) == 0
		if is_dismiss then
			if run.dialog and run.dialog.npc == SHOPKEEPER then
				local ui_root = hud_panel("CustomUIRoot")
				local ok_so, shop_vis = false, false
				if ui_root then ok_so, shop_vis = pcall(ui_root.HasClass, ui_root, "ShopIsOpen") end
				if ok_so and shop_vis then return end
				shared.shop_entindex = nil
			end
			run.dialog = nil
			run.last_dialog_end = now()
		elseif run.dialog and run.dialog.npc ~= SHOPKEEPER and run.dialog.picked then
			run.dialog.picked = math.min(run.dialog.picked, now() - 0.45)
		end
	elseif name == "dark_carnival_respawn_used" then
		local explicit_other = hero and data.entindex_hero ~= nil and data.entindex_hero ~= Entity.GetIndex(hero)
		if not explicit_other and run.revive_cast then
			run.revive_cast = "done"
			run.revive_done_at = now()
		end
	elseif name == "ui_notification" and data.notification_type == 1 then
		run.ten_left = now()
	elseif name == "ui_notification" and data.notification_type == 2 then
		run.backstage_open = true
		run.backstage_event = true
		fight.brawl = false
		if run.encounter == "bonus_player_battle" or run.brawl_state then
			run.brawl_done = true
			if run.brawl_state then run.brawl_state.done = true end
		end
		run.barrier_cache, run.barrier_locked, run.barrier_tgt, run.in_vestibule = nil, nil, nil, nil
		if plates.clear_nav_cache then plates.clear_nav_cache() else run.wall_cells, run.path, run.last_move = nil, nil, nil end
		run.last_move = nil
		if run.had_boss_obj or run.objectives.DefeatBoss ~= nil then
			if not run.boss_killed then run.boss_killed_at = now() end
			run.boss_killed = true
			shared.boss_killed = true
			local enc_fb = (run.encounter or ""):lower()
			if enc_fb:find("cogliacci_transformed", 1, true) or enc_fb:find("ringmaster", 1, true) or enc_fb:find("final", 1, true) then shared.final_boss_killed = true end
		end
	elseif name == "ui_notification" and data.notification_type == 0 then
		local prev_exit = run.exit_last or (run.exit_cache and run.exit_cache.pos) or run.last_al_pos or (hero and Entity.GetAbsOrigin(hero) or nil)
		if prev_exit then run.prev_room_pos = Vector(prev_exit.x, prev_exit.y, prev_exit.z or 0) end
		if plates.retire_airlock then plates.retire_airlock() end
		run.backstage_open, run.backstage_event, run.ten_left, run.exit_cache, run.walls, run.stuck_dirs, run.ground = false, false, nil, nil, nil, nil, nil
		run.exit_push, run.exit_push_ban, run.exit_blocked_goal = nil, nil, nil
		run.route_grid, run.bad_targets, run.route_deadline = nil, nil, nil
		run.barrier_cache, run.barrier_locked, run.barrier_tgt, run.in_vestibule, run.exit_commit_until, run.wall_cells, run.path = nil, nil, nil, nil, nil, nil, nil
		run.to_exit_lock, run.flee_lock, run.breakout, run.body_jam, run.body_trapped_until, run.body_trapped_pos, run.exit_jam = nil, nil, nil, nil, nil, nil, nil
		run.chest_stick = nil
		run.nav_stick = nil
	run.plate_unmet_since = nil
		run.had_boss_obj, run.had_survive_obj, run.boss_killed, run.boss_killed_at = false, false, false, nil
		local in_brawl_n0 = (run.encounter == "bonus_player_battle")
		if in_brawl_n0 and run.brawl_state then
			if run.brawl_state.done or run.brawl_done then
				run.brawl_done = true
				run.brawl_state.done = true
				fight.brawl = false
			elseif run.brawl_state.started then
				fight.brawl = true
			elseif (run.brawl_state.max_ready or 0) >= 2
				or (run.brawl_state.saw_ready and (now() - (run.brawl_state.entered or now())) >= 4.0) then
				run.brawl_state.started = true
				run.brawl_state.started_at = now()
				fight.brawl = true
				log("brawl: FIGHT started (ui_notification 0)")
			else
				fight.brawl = false
			end
		elseif not in_brawl_n0 then
			run.brawl_state, run.brawl_done, run.last_ping = nil, false, nil
		end
		run.last_boss_pos, run.boss_center_pt = nil, nil
		run.opened_chests, run.chest_watch, run.chest_loot_until, run.channel_wait = {}, nil, nil, nil
		run.loot_crate_skip, run.quest_chest_retry = nil, nil
		run.outposts_cleared, run.obj_done, run.outpost_abort_at, run.op_target, run.op_tries = nil, nil, nil, nil, nil
		run.pickup_watch, run.pickup_skip_temp, run.pickup_skip, run.pickup_meta = nil, {}, {}, nil
		run.stage_start_at = now()
		run.curtain_opened_at = run.stage_start_at
		run.stage_start_pos = hero and Entity.GetAbsOrigin(hero) or run.stage_start_pos
		if run.stage_start_pos and plates.is_old_point and plates.is_old_point(run.stage_start_pos, 650) then
			run.stage_teleported = false
		end
		run.mbox_picking = false
		shared.mbox_pick_phase = nil
		run.exit_last = nil
		run.wall_cells, run.wall_version, run.path, run.progress, run.hold_override = nil, (run.wall_version or 0) + 1, nil, nil, nil
		run.nav_cache, run.nav_cache_n, run.path_ok_cache, run.walk_detour, run.ent_cache = nil, 0, nil, nil, nil
		run.safe, run.hold, run.goal_stuck, run.wall_reset_at = nil, nil, nil, nil
		run.talked, run.visits, run.talk_retries, run.talk_watch, run.shop_finishes = {}, {}, {}, nil, {}
		run.plate_try, run.plate_spot, run.airlock, run.plate_arrived, run.airlock_at, run.last_dialog_end, run.plate_lock_until = 0, nil, nil, nil, nil, nil, nil
		run.airlock_entry, run.entry_airlocks, run.bad_airlocks = nil, {}, {}
		run.backstage_since, run.plate_direct_until, run.talk_direct_until, run.shop_closed, run.walk_direct, run.greedy_until = nil, nil, nil, nil, nil, nil
		Config.WriteString("dc_shared", "shop_done", "")
		run.hints = {}
		run.boss_samples, run.boss_hopeless, run.survive_boss, run.timed_stage, run.arrow = nil, nil, nil, nil, nil
		run.rope_fresh = true
		run.escort_vip, run.escort_since, run.escort_rocks, run.escort_watch, run.escort_roam, run.escort_waiting, run.next_channel_click = nil, nil, nil, nil, nil, nil, nil
		if not (in_brawl_n0 and (run.brawl_done or (run.brawl_state and (run.brawl_state.started or run.brawl_state.done)))) then
			if run.side_reset then run.side_reset() end
			if run.sready_reset then run.sready_reset(run.encounter or "") end
		end
		if plates.clear_nav_cache then plates.clear_nav_cache() elseif plates.get_scene_lists then plates.get_scene_lists(true) end
	elseif name == "ui_notification" and data.notification_type == 18 then
		run.mbox_picking = false
		shared.mbox_pick_phase = nil
		if run.mbox_on_notif then run.mbox_on_notif(18) end
	elseif name == "ui_notification" and data.notification_type == 7 then
		run.mbox_picking = true
		shared.mbox_pick_phase = now()
		if run.mbox_on_notif then run.mbox_on_notif(7) end
	elseif name == "ui_notification" and data.notification_type == 15 and hero then
		run.survey_optional_at = now() + 2
	elseif name == "ui_notification" and (data.notification_type == 16 or data.notification_type == 21 or data.notification_type == 22) then
		if data.notification_type == 16 and tonumber(data.objective_type) == 5 then
			run.outposts_cleared = true
			if run.interaction and run.interaction.kind == "outpost" then run.interaction = nil end
			run.channel_wait, run.op_target, run.op_hp = nil, nil, nil
			__reset_pchan(1.0)
			run.next_think, run.next_order = 0, 0
			log("outposts complete", run.encounter)
		end
		local kv = {}
		for k, v in pairs(data) do kv[#kv + 1] = tostring(k) .. "=" .. tostring(v) end
		log("notif", data.notification_type, table.concat(kv, " "))
	end
end

local function survey_optional(hero)
	if not (run.survey_optional_at and now() >= run.survey_optional_at) then return end
	run.survey_optional_at = nil
	if not ui.debug:Get() then return end
	local team = Entity.GetTeamNum(hero)
	local seen = {}
	for _, npc in ipairs(fight.world()) do
		local name = NPC.GetUnitName(npc) or ""
		local objective_like = name:find("vip") or name:find("prison") or name:find("outpost") or name:find("crystal")
			or name:find("button") or name:find("capture") or name:find("retrieval") or name:find("escort")
		if name:find("dark_carnival", 1, true) and not name:find("funhouse_event_npc", 1, true)
			and (Entity.GetTeamNum(npc) == team or Entity.GetTeamNum(npc) == 4 or objective_like) then
			local m = NPC.GetModifierByIndex(npc, 0)
			local key = name .. "/" .. (m and Modifier.GetName(m) or "")
			seen[key] = (seen[key] or 0) + 1
		end
	end
	local parts = {}
	for k, n in pairs(seen) do parts[#parts + 1] = n .. "x " .. k end
	table.sort(parts)
	log("optional units", table.concat(parts, ", "))
end

function selfplay.OnUnitAnimation(data)
	if not run.on or not data or not data.unit then return end
	local hidx = run._hero_idx
	if not hidx or Entity.GetIndex(data.unit) ~= hidx then return end
	local seq = string.lower(data.sequenceName or "")
	if seq:find("attack", 1, true) then
		local rate = (data.playbackRate and data.playbackRate > 0) and data.playbackRate or 1
		local gt = now()
		run.anim = {t = gt, point = (data.castpoint or 0.3) / rate}
		run.attacks = (run.attacks or 0) + 1
		shared.last_attack_t = gt
	elseif seq:find("cast", 1, true) or seq:find("channel", 1, true) then
		shared.last_cast_t = now()
	end
end

function selfplay.OnEntityHurt(data)
	local jr = run.jr
	if not data or not data.target or type(data.damage) ~= "number" then return end
	local hidx = run._hero_idx
	if not hidx or not Entity.IsEntity(data.target) or Entity.GetIndex(data.target) ~= hidx then return end
	if data.damage > 0 and data.source and Entity.IsEntity(data.source) and Entity.IsNPC(data.source)
		and Entity.GetIndex(data.source) ~= hidx then
		local t = now()
		run.hit_at = t
		fight.hurt_by = fight.hurt_by or {}
		fight.hurt_by[Entity.GetIndex(data.source)] = t
		if not data.ability and data.damage >= math.max(1, Entity.GetMaxHealth(data.target)) * 0.12 and not NPC.IsRanged(data.source) then
			local old, sidx = run.heavy_melee, Entity.GetIndex(data.source)
			if not old or old.room ~= run.encounter or t < old.t or t - old.t > 1.3 or old.amount <= data.damage or old.idx == sidx then
				run.heavy_melee = {room = run.encounter, idx = sidx, npc = data.source, amount = data.damage, t = t}
			end
		end
		local p = run.pressure
		if not p or t < p.start or t - p.start >= 1.2 or p.room ~= run.encounter then
			p = {room = run.encounter, start = t, first = t, last = 0, now = 0}
			run.pressure = p
		elseif t - p.start >= 0.60 then
			p.last, p.now, p.start = p.now, 0, p.start + 0.60
			p.hits, p.current_hits = p.current_hits or 0, 0
		end
		p.now = p.now + data.damage
		p.hits, p.current_hits = (p.hits or 0) + 1, (p.current_hits or 0) + 1
		local cap = math.max(1, Entity.GetMaxHealth(data.target))
		if p.now + p.last >= cap * 0.15 then p.until_t = t + 0.85
		elseif Entity.GetHealth(data.target) < cap * 0.42 and run.pressure_time(data.target, p, t) < 1.65 then
			p.until_t = math.max(p.until_t or 0, t + 0.55)
		end
	end
	if not (run._ui_debug or jr) then return end
	local src = data.source and Entities.Contains(data.source) and Entity.IsNPC(data.source) and NPC.GetUnitName(data.source) or "?"
	src = src:gsub("^npc_dota_", ""):gsub("^dark_carnival_", "")
	local key = data.ability and Entities.Contains(data.ability) and (src .. "/" .. Ability.GetName(data.ability):gsub("^dark_carnival_", "")) or src
	if jr then
		if data.damage > 0 then
			if not jr.ev then jr.ev, jr.dmg, jr.src = true, 0, {} end
			jr.dmg = jr.dmg + data.damage
			jr.src[key] = (jr.src[key] or 0) + data.damage
		else
			jr.zero = (jr.zero or 0) + 1
		end
	end
	if not run._ui_debug then return end
	run.hurt = run.hurt or {}
	run.hurt[key] = (run.hurt[key] or 0) + data.damage
end

function selfplay.OnPostReceivedNetMessage(msg)
	if not msg then return end
	if msg.message_id == 466 then
		local kind = net.parse_chat_event(msg)
		if kind ~= nil then ext.on_chat_event(kind) end
		return
	end
	if msg.message_id ~= 148 or not in_mode() then return end
	local name, data = net.parse(msg)
	if name then on_event(name, data or {}) end
end

function selfplay.OnChatEvent(data)
	if data and data.type ~= nil then ext.on_chat_event(data.type) end
end

local function hero_key(hero)
	return NPC.GetUnitName(hero):gsub("^npc_dota_hero_", "")
end

plates.SOUV = {
	kunkka = {{"captains_wheel", "ghostship", "torrent"}, {"tiny_boat", "torrent", "ghostship"}, {"sea_legs", "torrent", "x_marks_the_spot"}, {"claddish_cutlass", "tidebringer"}},
	legion_commander = {{"commanders_warhorn", "gladiators_unite"}, {"pyrebrand", "press_the_attack"}, {"bronze_legion_emblem", "overwhelming_odds"}, {"stonehall_gauntlet", "moment_of_courage"}},
	dark_seer = {{"pocket_mirror", "wall_of_replica", "ion_shell"}, {"damathryx_belt", "surge", "ion_shell"}, {"quantum_knuckles", "vacuum", "ion_shell"}, {"ishkafels_kaleidoscope", "ion_shell"}},
	lina = {{"splintered_bolt", "laguna_blade"}, {"dancing_dragon", "dragon_slave", "light_strike_array"}, {"brightest_core", "light_strike_array"}, {"smoldering_soul", "fiery_soul", "dragon_slave"}},
	kez = {{"kraws_old_faithful", "grappling_claw", "raptor_dance"}, {"shadowhawks_charm", "ravens_veil"}, {"adepts_talon", "shodo_sai"}, {"resonant_uchigatana", "echo_slash"}},
	shredder = {{"warped_saw", "chakram"}, {"barbed_plate", "reactive_armor", "chakram"}, {"lifeline_chain", "timber_chain"}, {"whirlwind_rig", "timber_chain", "whirling_death"}},
	muerta = {{"veilwalkers_shroud", "pierce_the_veil"}, {"revenant_charm", "the_calling"}, {"deadeye_flintlocks", "dead_shot", "gunslinger"}, {"restless_round", "dead_shot", "the_calling"}},
	techies = {{"bombastic_ordnance", "land_mines"}, {"medic_spring", "suicide"}, {"spare_coil", "reactive_tazer"}, {"cluster_charge", "sticky_bomb"}},
	sniper = {{"training_scope", "assassinate"}, {"drum_magazine", "take_aim"}, {"sawed_off_barrel", "headshot"}, {"flak_bombs", "shrapnel"}},
	snapfire = {{"autocannon", "mortimer_kisses", "scatterblast"}, {"dragon_shells", "scatterblast", "mortimer_kisses"}, {"spread_shooter", "lil_shredder"}, {"sugarsnaps", "firesnap_cookie"}},
	void_spirit = {{"dimensional_blade", "astral_step"}, {"aether_echoes", "astral_step", "aether_remnant"}, {"rift_aid_kit", "dissimilate"}, {"reverberating_gloves", "resonant_pulse"}},
	mirana = {{"sunburst_quiver", "solar_flare", "celestial_quiver"}, {"starcallers_sight", "starfall"}, {"moonlit_fletching", "arrow"}, {"moonstrider_saddle", "leap"}},
	troll_warlord = {{"hypnotic_salts", "battle_trance"}, {"trick_hatchets", "whirling_axes_ranged", "whirling_axes_melee"}, {"berserkers_kit", "whirling_axes_ranged", "berserkers_rage"}, {"rage_band", "fervor"}},
	axe = {{"raging_rotor", "counter_helix"}, {"red_mist_war_drum", "counter_helix", "berserkers_call"}, {"executioners_whetstone", "culling_blade", "counter_helix"}, {"bloody_stew", "battle_hunger"}},
	marci = {{"springstep_boots", "companion_run", "unleash"}, {"tempest_wraps", "unleash"}, {"porters_gauntlets", "grapple"}, {"royal_escort_sash", "bodyguard"}},
	arc_warden = {{"attunement_core", "tempest_double"}, {"flux_repulsor", "flux"}, {"double_bubble", "magnetic_field"}, {"blastfire_wraith", "spark_wraith"}},
	dazzle = {{"nothl_sigil", "nothl_projection"}, {"dezun_charm", "shadow_wave"}, {"gravediggers_cloak", "shallow_grave"}, {"hexbloom_orchid", "poison_touch"}},
	ursa = {{"rampage_paws", "earthshock", "enrage"}, {"bear_scouts_sash", "fury_swipes"}, {"dirty_claws", "earthshock", "fury_swipes"}, {"sharp_shredders", "overpower"}},
	oracle = {{"false_prophets_manuscripts", "false_promise"}, {"wheel_of_fortune", "fortunes_end"}, {"fatespinners_threads", "fates_edict", "purifying_flames"}, {"pyromancers_flint", "purifying_flames"}},
	keeper_of_the_light = {{"wizards_staff", "spirit_form"}, {"celestial_saddle", "illuminate"}, {"sanctified_shroud", "blinding_light"}, {"prayer_beads", "chakra_magic"}},
	windrunner = {{"sunbreeze_twine", "shackleshot"}, {"behemoths_sinew", "powershot"}, {"bladed_fletchettes", "windrun"}, {"scattering_prism", "focusfire"}},
	mars = {{"boomstick", "spear"}, {"total_rebuke", "gods_rebuke"}, {"legion_standard", "bulwark"}, {"colosseum", "arena_of_blood"}},
	dawnbreaker = {{"gleaming_hammer", "celestial_hammer", "solar_guardian"}, {"pulsar_explosion", "solar_guardian"}, {"sunward_armor", "fire_wreath", "luminosity"}, {"solar_battery", "luminosity"}},
	bex = {{"engorgers_orb", "howling_mass"}, {"bloated_bilesac", "cosmic_horrors"}, {"fertile_wraps", "eldritch_grasp", "cosmic_horrors"}, {"curse_whistle", "shriek"}},
}

