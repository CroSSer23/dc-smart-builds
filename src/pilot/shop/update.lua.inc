local function in_mode()
	local tc = os.clock()
	if B._in_mode_t and tc < B._in_mode_t then return B._in_mode_v end
	local v = Engine.IsInGame() and Engine.GetLevelNameShort() == "camp"
	B._in_mode_v = v
	B._in_mode_t = tc + 0.25
	return v
end

local function refresh_shop()
	local now = os.clock()
	if shop.visit ~= (dialog and dialog.opened) then
		shop.visit, shop.next = dialog and dialog.opened, 0
		B._craft_box_c, B._craft_scan_next = nil, nil
	end
	if now < shop.next then return end
	if shop.read_t and now - shop.read_t < 0.2 then return end
	shop.read_t = now
	shop.next = now + 1.0
	local profile_started = shop.profile_start()
	read_shop(buyer.skip["life:0"])
	shop.profile_finish("read", profile_started)
end

function B.cancel_tool()
	if buyer.pending_tool then buyer.gold = nil end
	buyer.pending_tool, buyer.tool_job = nil, nil
	if buyer.socket and buyer.socket.tool_visit then buyer.socket = nil end
end

function build.OnUpdate()
	local cheats_on = ui.local_cheats and ui.local_cheats:Get() or false
	if cheats_on ~= B.cheats_state then
		if cheats_on or B.cheats_state ~= nil then B.local_cheats_apply(cheats_on) end
		B.cheats_state = cheats_on
	end
	if ui.unlock_req then ui.unlock_req = nil B.unlock_parts(true) end
	B.unlock_parts(not ui.enable:Get() or not in_mode())
	if not ui.enable:Get() or not in_mode() then B.wr_end("unverified") B.cancel_tool() return end
	local t_upd = os.clock()
	pcall(B.observe_combat, t_upd)
	local frame_gap = t_upd - (B._frame_t or t_upd)
	B._frame_t = t_upd
	if frame_gap >= 0.25 and dialog and dialog.npc == SHOPKEEPER and dialog.opened then
		local sh_gap = __require("assets.dc_shared")
		sh_gap.slow_shop_frame = math.max(sh_gap.slow_shop_frame or 0, frame_gap)
	end
	local active_b = buyer.tool_job ~= nil or dialog ~= nil or buyer.socket ~= nil or B.close_grid_plan ~= nil
	if t_upd < (B._upd_next or 0) then return end
	B._upd_next = t_upd + (active_b and 0.08 or 0.14)
	shop.profile_enabled = ui.profile:Get()
	recover_dialog()
	update_sockets()
	local is_shop = shop_open()
	if not (dialog and is_shop) then publish_npc_pick() end
	B.tick_close_grid()
	B.check_socket_moves(t_upd)
	if buyer.pending_tool or buyer.tool_job or (buyer.socket and buyer.socket.tool_visit) then
		if not selfplay_on() or not is_shop or not dialog or buyer.visit ~= dialog.opened
			or (buyer.socket and buyer.socket.tool_hero ~= Heroes.GetLocal()) then
			B.cancel_tool()
		elseif buyer.tool_job then
			local shared = __require("assets.dc_shared")
			if shared then shared.shop_active_at = t_upd end
			B.tool_step(t_upd)
			return
		end
	end
	if buyer.socket then socket_step() end
	local buying = is_shop and selfplay_on()
	if not buying or not dialog or buyer.visit ~= dialog.opened then B.wr_end("unverified", true) end
	if is_shop then
		refresh_shop()
		B._last_upd_t = t_upd
	end
	if buying then
		if buyer.visit ~= dialog.opened then
			B.settle_extract_locks()
			buyer.life_job, buyer.life_blocked = nil, nil
			B._life_visit_id, B._life_visit_floor = dialog.opened, 0
			buyer.visit, buyer.done, buyer.gold, buyer.key, buyer.misses, buyer.way, buyer.skip = dialog.opened, false, nil, nil, 0, 1, {}
			buyer.bought_at = {}
			buyer.j_bought = 0
			buyer.active, buyer.last_part_name, buyer.plan_logged, buyer.zero_gold_tries = nil, nil, false, 0
			buyer.j_g0 = nil
			buyer.craft_expect, buyer.craft_disabled = nil, false
			buyer.card_fail, buyer.scroll_buys, buyer.sale, buyer.sale_blocked = nil, nil, nil, nil
			for k in pairs(B.craft_fail or {}) do if tostring(k):find("^item_dc_craft_") then B.craft_fail[k] = nil end end
		buyer.swaps, buyer.next_swap_t = 0, 0
		buyer.final_since = nil
			buyer.reroll_wait, buyer.reroll_blocked, buyer.acc_rerolls = nil, false, 0
			B.reroll_visit(B.current_round(), Heroes.GetLocal(), GameRules.GetGameTime())
			buyer.direct_parts, buyer.before_offer, buyer.review_seen = nil, nil, nil
			buyer.pin_tries, buyer.pin_next, buyer.last_mode = {}, 0, nil
			buyer.next = os.clock() + 0.65
			Config.WriteString("dc_shared", "shop_done", "")
		end
		auto_buy()
		if buyer.done then B.review_shop_pins() end
		B.try_auto_socket_loose(true)
	elseif selfplay_on() and not buyer.socket then
		B.try_auto_socket_loose(false)
		B.try_swap_backpack()
	end
end

function build.OnDraw()
	if not ui.enable:Get() or not in_mode() then return end
	B.img_budget = 4
	draw_sockets()
	recover_dialog()
	if not dialog then return end
	if shop_open() then
		if os.clock() - (B._last_upd_t or 0) > 0.35 then refresh_shop() end
		draw_shop()
	else
		draw_npc()
	end
end

B.TEAM = __require("assets.dc_team")
B.TEAM_AURAS = {
	item_pipe = {dup = 0.55, need_role = "SUPPORT_HEAL", also_role = "TANK_AURA", core_diff3 = true, non_attacker = true},
	item_crimson_guard = {dup = 0.55, need_role = "TANK_AURA", also_role = "SUPPORT_HEAL", core_diff3 = true, non_attacker = true},
	item_vladmir = {dup = 0.56, need_role = "SUPPORT_HEAL", also_role = "TANK_AURA", core_diff3 = true, non_attacker = true},
	item_guardian_greaves = {dup = 0.58, need_role = "SUPPORT_HEAL", core_diff3 = true, boots = true},
	item_assault = {dup = 0.62, need_role = "TANK_AURA", also_role = "CARRY_BOSS", core_diff3 = true, debuff_round = 8},
	item_shivas_guard = {dup = 0.66, need_role = "TANK_AURA", also_role = "SUPPORT_HEAL", debuff_round = 8},
	item_veil_of_discord = {dup = 0.60, part_exempt = "item_bloodstone"},
	item_desolator = {dup = 0.64, need_role = "CARRY_BOSS", also_role = "TANK_AURA", debuff_round = 8, physical = true},
	item_bloodthorn = {dup = 0.72, need_role = "CARRY_BOSS", also_role = "CARRY_AOE", debuff_round = 8},
	item_ristuls_devotion = {dup = 0.64},
	item_boots_of_bearing = {dup = 0.62, family = "bearing"},
	item_dc_boots_of_bearing = {dup = 0.62, family = "bearing"},
	item_wraith_pact = {dup = 0.56, need_role = "SUPPORT_HEAL"},
}
B.SYNERGY_ITEMS = {
	spell = {
		item_octarine_core = true, item_kaya_and_sange = true, item_yasha_and_kaya = true,
		item_dc_trident = true, item_bloodstone = true, item_shivas_guard = true,
		item_ethereal_blade = true, item_refresher = true, item_ultimate_scepter = true,
		item_crellas_crozier = true, item_parasma = true, item_dagon_5 = true,
		item_dagon_4 = true, item_dagon_3 = true, item_veil_of_discord = true,
	},
	phys = {
		item_greater_crit = true, item_satanic = true, item_butterfly = true,
		item_mjollnir = true, item_bloodthorn = true, item_monkey_king_bar = true,
		item_skadi = true, item_assault = true, item_desolator = true,
		item_nullifier = true, item_silver_edge = true, item_berserkers_sabatons = true,
		item_treads_of_ermacor = true, item_slippers_of_the_abyss = true, item_swift_blink = true,
	},
	tank = {
		item_heart = true, item_shivas_guard = true, item_crimson_guard = true,
		item_pipe = true, item_eternal_shroud = true, item_blade_mail = true,
		item_assault = true, item_satanic = true, item_bloodstone = true,
		item_dc_giants_ring = true, item_ristuls_devotion = true, item_black_king_bar = true,
	},
	summon = {
		item_vladmir = true, item_assault = true, item_boots_of_bearing = true,
		item_dc_boots_of_bearing = true, item_octarine_core = true, item_refresher = true,
		item_conjurers_catalyst = true, item_dc_conjurers_catalyst = true,
		item_necronomicon_4 = true, item_necronomicon_3 = true, item_dc_ofrenda = true,
	},
}

function B.match_difficulty()
	return tonumber(STATS.read_difficulty()) or 1
end

function B.scan_ally_auras(refresh)
	local hero, now = Heroes.GetLocal(), os.clock()
	local cache = B._ally_aura_c
	if not refresh and cache and cache.hero == hero and now < cache.expires then return cache.has, cache.size end
	local has, size = {}, 1
	if not hero or not Entity.IsEntity(hero) then return has, size end
	local team, fight = Entity.GetTeamNum(hero), __require("assets.dc_fight")
	for _, ally in ipairs(Heroes.GetAll() or {}) do
		if ally ~= hero and Entity.IsEntity(ally) and Entity.GetTeamNum(ally) == team and not NPC.IsIllusion(ally)
			and not fight.is_double(ally) then
			size = size + 1
			for slot = 0, 8 do
				local item = NPC.GetItemByIndex(ally, slot)
				if item and Entities.Contains(item) then
					local name = Ability.GetName(item)
					local spec = B.TEAM_AURAS[name]
					if spec then has[name] = true end
					local group = B.aura_family(name)
					if group then has[group] = true end
					if spec and spec.family == "bearing" then
						has.item_boots_of_bearing, has.item_dc_boots_of_bearing = true, true
					elseif name == "item_mekansm" then
						has.item_guardian_greaves = true
					end
				end
			end
		end
	end
	if not has.vladmir then
		local upgraded = NPC.HasModifier(hero, "modifier_item_ristuls_devotion_aura")
		if upgraded or NPC.HasModifier(hero, "modifier_item_vladmir_aura") then
			local own = false
			for slot = 0, 8 do
				local item = NPC.GetItemByIndex(hero, slot)
				local id = item and Entities.Contains(item) and Ability.GetName(item) or ""
				if B.aura_family(id) == "vladmir" and (not upgraded or id:find("ristuls", 1, true)) then own = true break end
			end
			has.vladmir = not own or nil
		end
	end
	B._ally_aura_c = {hero = hero, expires = now + 1, has = has, size = size}
	return has, size
end

function B.team_aura_wanted(name, prof, counts)
	local spec = B.TEAM_AURAS[name]
	if not spec then return false end
	local round_n, support = B.current_round(), not (prof and prof.attacker)
	if not (spec.core_diff3 and B.match_difficulty() >= 3) and not (spec.debuff_round and round_n >= spec.debuff_round) then return false end
	if (spec.physical and support) or (spec.non_attacker and (not support or (round_n > 0 and round_n < 3))) then return false end
	local has, size = B.scan_ally_auras()
	if size < 2 or has[name] or has[B.aura_family(name) or ""] or B.same_count(counts, name) > 0 then return false end
	if spec.boots then
		local branch = B.owned_boot_branch(counts)
		if not support or (branch and branch ~= "arcane") or B.held_relics().berserkers_blood then return false end
	end
	local hero = Heroes.GetLocal()
	if name == "item_assault" and prof and not prof.attacker and NPC.IsRanged(hero) then return false end
	local role, _, assigned = B.TEAM.roles(hero)
	return role == spec.need_role or (spec.also_role ~= nil and role == spec.also_role and not assigned[spec.need_role])
end

function B.team_aura_adjust(name, mult, tag, core, parent, prof, counts)
	local spec = B.TEAM_AURAS[name]
	if spec then
		local has, size = B.scan_ally_auras()
		if size < 2 then return mult, tag, core end
		local dup = B.item_rules_on() and has or {}
		if dup[B.aura_family(name) or ""] then return 0, "ally_aura", false end
		if dup[name] then
			if not spec.part_exempt or parent ~= spec.part_exempt then
				return mult * spec.dup, tag .. "+ally_dup", false
			end
		elseif B.team_aura_wanted(name, prof, counts) then
			return math.min(1.75, math.max(1.04, mult) + 0.40), tag .. "+team_aura", true
		end
	end
	return mult, tag, core
end

function B.ehp_survival_boost(name, mult, tag, owned)
	if B.SURVIVAL[name] and mult >= 0.85 and (owned or 0) == 0
		and B.match_difficulty() >= 3 and B.current_round() >= 4 then
		return mult + 0.30, tag .. "+ehp_chk"
	elseif B.SURVIVAL[name] and mult >= 0.85 and (owned or 0) == 0
		and B.match_difficulty() < 3 and B.current_round() >= 5 then
		return mult + 0.18, tag .. "+ehp_chk"
	end
	return mult, tag
end

function B.run_vector()
	local hero, now = Heroes.GetLocal(), os.clock()
	local cache = B._run_vec_c
	if cache and cache.hero == hero and now < cache.expires then return cache.vec end
	local vec = {spell = 0, phys = 0, tank = 0, summon = 0}
	if not hero or not Entity.IsEntity(hero) then return vec end
	local function classify(id)
		local function has(words)
			for word in words:gmatch("%S+") do
				if id:find(word, 1, true) then return true end
			end
			return false
		end
		local function stat(key)
			return id:find("%f[%a]" .. key .. "%f[%A]") ~= nil
		end
		local spell = has("spell magic cooldown cdr cast_range aoe mana arcane octarine kaya intellect bex_eldritch_grasp rocket_barrage homing_missile") or stat("int")
		if spell then vec.spell = vec.spell + 1 end
		if stat("agi") or has("agility attack crit cleave physical flak marksman")
			or (not spell and has("damage lifesteal")) then vec.phys = vec.phys + 1 end
		if has("armor health hp_ reflect shield resist regen tank block counter_helix berserkers_call") then
			vec.tank = vec.tank + 1
		end
		if has("ward summon totem illusion clone golem forge_spirit eidolon") then vec.summon = vec.summon + 1 end
	end
	local held = B.held_relics()
	for key in pairs(held) do
		local role = B.RELIC_ROLE[key]
		if role then vec[role] = vec[role] + 1 elseif not B.skip_souvenir(key) then classify(key) end
	end
	for _, mod in ipairs(NPC.GetModifiers(hero) or {}) do
		local id = (Modifier.GetName(mod) or ""):lower()
		if id:find("dark_carnival_buff", 1, true) then classify(id) end
	end
	local handles, inventory = {}, {}
	for slot = 0, 8 do
		local item = NPC.GetItemByIndex(hero, slot)
		if item then inventory[item] = true end
	end
	local prefix = "item_dark_carnival_affix_" .. hero_key():lower() .. "_"
	for idx, id in pairs(affix_set(handles)) do
		if id:sub(1, #prefix) == prefix or id:find("^item_dark_carnival_affix_item_") then
			local ent = handles[idx]
			local owner = ent and Entities.Contains(ent) and Entity.GetOwner(ent)
			if owner == hero or inventory[owner] then classify(id) end
		else
			local role = B.RELIC_ROLE[B.augment_relic(id) or ""]
			if role and held[B.augment_relic(id)] then vec[role] = vec[role] + 1 end
		end
	end
	B._run_vec_c = {hero = hero, expires = now + 1.5, vec = vec}
	return vec
end

function B.run_synergy_mult(name, mult)
	if not name or mult < 0.90 then return mult end
	local vec = B.run_vector()
	local best, score = nil, 1
	for _, key in ipairs({"spell", "phys", "tank", "summon"}) do
		if vec[key] > score then best, score = key, vec[key] end
	end
	if best and B.SYNERGY_ITEMS[best][name] then
		return mult * (1 + math.min(0.14, 0.04 + (score - 2) * 0.025))
	end
	return mult
end

function build.OnGameEnd()
	B.wr_end("unverified")
	B.cancel_tool()
	B.cheats_state, B.extract_locks = nil, nil
	B.room, B.cs_at = nil, nil
	B._ally_aura_c, B._run_vec_c, B._last_grid_snap = nil, nil, nil
	B.income, B.departure, B.route, B._pair_log = nil, nil, nil, nil
	dialog, shop.offers, shop.picked, shop.save_target, shop.state, shop.view = nil, {}, nil, nil, nil, nil
	buyer.active, buyer.socket, buyer.done, buyer.gold, buyer.plan_logged = nil, nil, false, nil, false
	buyer.rerolls, buyer.free_rerolls, buyer.reroll_wait, buyer.reroll_blocked = 0, 0, nil, false buyer.acc_rerolls = 0
	buyer.reroll_round, buyer.reroll_spent, buyer.visit_money, buyer.cleanse_paid = nil, 0, nil, nil
	buyer.direct_parts, buyer.before_offer, buyer.review_seen = nil, nil, nil
	B.shop_rerolls_done = 0
	B.swap_tried, B.swap_disabled, B.swap_fails, B.pending_swap, B.sockets_full_sig = {}, false, 0, nil, nil
	B.deferred_loose, B.last_inv_sig, B.inv_sig_changed_at = {}, nil, nil
	B.shop_done_at, B.shard_bought_at = nil, nil
	B._in_mode_t, B._recover_next, B._upd_next, B._find_next = nil, nil, nil, nil
	B._shop_vis_t, B._shop_vis_v, B._npc_vis_t, B._npc_vis_v, B._npc_vis_p, shop._draw_c = nil, nil, nil, nil, nil, nil
	guide_cache = {at = 0}
	npc_view = {at = 0, cards = {}}
	B.seen_affixes, B.loose_queue, B.loose_grid_since, B.loose_next = nil, nil, nil, 0
	B.loose_open_tries, B.loose_open_next, B.close_grid_plan, B.match_seen_at = {}, 0, nil, nil
	B.slotted_affixes, B.shop_new_affixes = {}, {}
	B.affix_hosts, B.freed_affixes = nil, nil
	B.loose_miss = {}
	B.socket_move, B.socket_check_at, B.socket_retry_at = nil, nil, nil
	B.final_unplaced = nil
	B.unlock_parts(true)
	buyer.life_job, buyer.life_blocked = nil, nil
	B._life_visit_id, B._life_visit_floor, B._life_log_sig = nil, nil, nil
	B.locked_slots, B.pin_shown = {}, nil
	B.bot_pins = {}
	B.bot_aug_pin = nil
	B.lock_pending = {}
	B._gold_panel, B._craft_box_c, B._craft_scan_next, B._last_upd_t = nil, nil, nil, nil
	B._gold_zero_until, B._inv_grid_c, B._emp_sock_sig = nil, nil, nil
	B._npc_bg, B._npc_bg_t = nil, nil
	buyer.crafted_items, buyer.unlock, buyer.disasm = {}, nil, nil
	local cf = nil
	for k, n in pairs(B.craft_fail or {}) do
		if not tostring(k):find("^item_dc_craft_") and not (B.craft_ok and B.craft_ok[k]) then
			cf = cf or {}
			cf[k] = math.min(n, 1)
		end
	end
	B.craft_fail = cf
	B.filled_socks, B.loose_fail, B.sock_hide_until, B.affix_rows_logged = nil, nil, nil, nil
	buyer.sale, buyer.sale_blocked = nil, nil
	B.crafted_items, B.crafted_gone = buyer.crafted_items, nil
	B._gm, B._plan_pref_hk, B._plan_prefs = nil, nil, nil
	B.bp_cache = nil
	Config.WriteString("dc_shared", "shop_done", "")
end

return build
end)()}

