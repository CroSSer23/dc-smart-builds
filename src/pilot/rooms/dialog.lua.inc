local function published_pick(entindex)
	local text = Config.ReadString("dc_shared", "npc_pick", "")
	local idx, option = text:match("^(%-?%d+):(%-?%d+)$")
	if tonumber(idx) == entindex then return tonumber(option) end
	return nil
end

function ext.shop_working(ent)
	local a = shared.shop_work
	if not a or a.done or (ent and a.ent and a.ent ~= -1 and a.ent ~= ent) then return end
	local age = os.clock() - a.at
	if age >= 0 and age < 3 and os.clock() - a.started < 74 then return a end
end

function ext.shop_early_close(d, t, sd)
	local done = sd ~= "" and (sd == tostring(d.entindex) or sd == "-1")
	local work = ext.shop_working(d.entindex)
	local interrupted = work and (not work.planned or (not work.gear and (work.money or 0) >= 1500))
	if work then work.done = true end
	if done or d.review or not run.in_airlock or not run.airlock_at or (t - (d.opened or t) >= 3.5 and not interrupted)
		or next(run.shop_finishes or {}) ~= nil or run.shop_retry_used == run.airlock_at then return end
	run.shop_premature, run.shop_retry_used, run.shop_closed = run.airlock_at, run.airlock_at, t - 2.6
	log("shop: early close, one retry", d.entindex)
end

function ext.shop_retry(hero)
	if not run.in_airlock or not run.shop_premature or run.shop_premature ~= run.airlock_at then return false end
	if NPC.HasModifier(hero, PLATE) or (run.objectives and run.objectives.StandOnPressurePlate == true) or (phase_left() or 99) <= 15 then
		run.shop_premature = nil
		return false
	end
	return true
end

function ext.shop_reviewing(hero, d)
	run.shop_premature = nil
	if d.review == nil then
		d.review = (run.in_airlock and NPC.HasModifier(hero, PLATE) and (run.shop_finishes and run.shop_finishes[d.entindex] or 0) > 0) or false
		if d.review then log("shop: player reopened finished shop, leaving it open", d.entindex) end
	end
	if d.review then set_task("shop", "player") end
	return d.review
end

function ext.chest_before_shop(hero, d, t, sd)
	if sd ~= "" or run.chest_detour == run.airlock_at or not ui.objectives:Get()
		or not run.in_airlock or not run.airlock_at or run.al_suspect or run.al_wave or next(run.shop_finishes or {}) ~= nil
		or not run.chest_opened or t - run.chest_opened > 12 or t - (d.opened or t) > 7
		or (run.manual_until and run.manual_until > t) then return false end
	if NPC.IsChannellingAbility(hero) or NPC.IsStunned(hero) then return false end
	local item, info = plates.chest_drop(hero, phase_left())
	if not item or not info or (info.kind ~= "life" and not run.chest_site) then return false end
	if ext.loot_unsafe(hero, fight.enemies(hero, Entity.GetAbsOrigin(hero), 650)) then return false end
	run.chest_detour = run.airlock_at
	log("shop: first collect chest drop", info.kind, info.idx)
	net.pick_option(0, d.entindex)
	shared.shop_entindex, run.dialog = nil, nil
	run.shop_premature, run.shop_retry_used, run.shop_closed = run.airlock_at, run.airlock_at, t - 2.8
	Config.WriteString("dc_shared", "shop_done", "")
	plates.approach_pickup(hero, item, info, 6.0)
	return true
end

local function handle_dialog(hero)
	local d = run.dialog
	if not d then return false end
	local t = now()
	if d.npc == SHOPKEEPER then
		set_task("shop")
		local ui_root = hud_panel("CustomUIRoot")
		local ok_so, shop_vis = false, true
		if ui_root then ok_so, shop_vis = pcall(ui_root.HasClass, ui_root, "ShopIsOpen") end
		if ok_so and not shop_vis and t - d.opened > 2.2 then
			local sd0 = Config.ReadString("dc_shared", "shop_done", "")
			if sd0 ~= "" and (sd0 == tostring(d.entindex) or sd0 == "-1") then
				run.shop_finishes = run.shop_finishes or {}
				run.shop_finishes[d.entindex] = (run.shop_finishes[d.entindex] or 0) + 1
				Config.WriteString("dc_shared", "shop_done", "")
			end
			shared.shop_entindex = nil
			run.dialog = nil
			run.shop_closed = t
			ext.shop_early_close(d, t, sd0)
			return false
		end
		if ext.shop_reviewing(hero, d) then return true end
		local sd = Config.ReadString("dc_shared", "shop_done", "")
		if ext.chest_before_shop(hero, d, t, sd) then return true end
		local done = sd ~= "" and (sd == tostring(d.entindex) or sd == "-1")
		local shop_busy = shared.shop_active_at and (os.clock() - shared.shop_active_at < 9.0)
		if run._build_en == nil then run._build_en = PAGES.find(PAGES.shop, "Build Helper", "Enable") or false end
		local work = ext.shop_working(d.entindex)
		local shop_limit = work and 74 or (shop_busy and 54 or ((run._build_en and not run._build_en:Get()) and 1.5 or 26))
		if (done and t - d.opened > 1.2) or t - d.opened > shop_limit then
			if work then work.done = true end
			net.pick_option(0, d.entindex)
			run.shop_finishes = run.shop_finishes or {}
			run.shop_finishes[d.entindex] = (run.shop_finishes[d.entindex] or 0) + 1
			Config.WriteString("dc_shared", "shop_done", "")
			shared.shop_entindex = nil
			run.dialog = nil
			run.shop_closed = t
			if ok_so and shop_vis and not NPC.HasModifier(hero, PLATE) and not (run.objectives and run.objectives.StandOnPressurePlate == true) then
				local hpos = Entity.GetAbsOrigin(hero)
				move_to(hpos + Vector(140, 0, 0), false)
			end
		end
		return true
	end
	set_task("talk", d.npc:gsub("^" .. NPC_PREFIX, ""))
	if d.picked then
		if t - d.picked > 0.72 then
			run.dialog = nil
			run.last_dialog_end = t
		end
		return true
	end
	local safe_only = d.npc:find("scrappy", 1, true) ~= nil or d.npc:find("life_broker", 1, true) ~= nil
	local is_tuner = d.npc:find("augment_tuner", 1, true) ~= nil
	local splashy = d.npc:find("splashy", 1, true) ~= nil
	local souvenir = d.npc:find("door_prize", 1, true) or d.npc:find("crumpy", 1, true) or d.npc:find("souvenir_dealer", 1, true)
	local pick = published_pick(d.entindex)
	if not pick and souvenir and t - d.opened > 2.4 then pick = -1 end
	if pick == -1 and t - d.opened > 0.55 then
		log("pick safe walk-away", d.npc)
		run.talked[d.entindex] = "walked"
		run.last_dialog_end = t
		local pos = Entity.GetAbsOrigin(hero)
		move_to(pos + Vector(260, 0, 0), false)
		run.dialog = nil
		return true
	end
	if not pick and safe_only and t - d.opened > (d.visit > 1 and 0.85 or 1.15) then
		pick = 0
	end
	local need_talk = wants("TalkToEventNPC") or wants("ClaimDoorPrize")
	if not pick and not souvenir and not safe_only and not splashy and (need_talk or is_tuner or d.visit > 1) and t - d.opened > 1.10 then
		pick = 0
	end
	if not pick and not souvenir and not safe_only then
		local ln = d.npc:lower()
		local free = ln:find("zappy", 1, true) or ln:find("tonko", 1, true) or ln:find("bashy", 1, true)
			or ln:find("tubby", 1, true) or ln:find("ogre_magi", 1, true)
			or ln:find("ditto", 1, true) or ln:find("doozy", 1, true) or ln:find("scroll_dealer", 1, true)
			or ln:find("egg_keeper", 1, true) or ln:find("egg", 1, true)
		if free and t - d.opened > (d.visit > 1 and 1.0 or 1.35) then
			pick = 0
		end
	end
	if pick and pick >= 0 and t - d.opened > 0.45 then
		log("pick", pick, d.npc, shared.npc_opts and shared.npc_opts.ent == d.entindex and shared.npc_opts[pick] or "?")
		local ok_sv, record_sv = pcall(shared.wr_sv_dialog, d.npc, d.entindex, pick)
		net.pick_option(pick, d.entindex)
		if ok_sv and record_sv then pcall(record_sv) end
		d.picked = t
		run.talked[d.entindex] = ((safe_only or is_tuner) and pick == 0) and "dismiss" or true
		run.last_dialog_end = t
	elseif not souvenir and t - d.opened > 1.45 then
		if splashy or not need_talk then
			run.talked[d.entindex] = "walked"
		end
		run.last_dialog_end = t
		local pos = Entity.GetAbsOrigin(hero)
		move_to(pos + Vector(250, 0, 0), false)
		run.dialog = nil
	end
	return true
end

local function allowed_item(name, spec)
	spec = spec or fight.ITEMS[name]
	return spec ~= nil and not spec.dodge and (not spec.meteor or ui.meteor_auto:Get())
end

local fight_step, sustain

local function engage_limit(hero, hp)
	local level = NPC.GetCurrentLevel(hero)
	local limit = 2.5 + level * 0.5 + Entity.GetMaxHealth(hero) / 800
	if fight.brawl then limit = limit * 1.95 end
	if NPC.IsRanged(hero) then
		local pe = HERO_PLAN[hero_key(hero)]
		local is_caster = not (pe and pe.attacker)
		limit = limit * (is_caster and 0.64 or 0.76)
	elseif ui.arena_tactics and ui.arena_tactics:Get() and ext.is_melee_brawler(hero) then
		limit = limit * (run.frontline and 1.65 or 1.25)
	end
	limit = limit * math.min(DC_COMBAT.careful() and 0.78 or 1, (fight.brawl or not (ui.exp_tactics and ui.exp_tactics:Get())) and 1 or ext.diff_cfg().engage)
	return limit * (0.4 + 0.6 * hp)
end

local function crowd_weight(hero, units, radius)
	local pos = Entity.GetAbsOrigin(hero)
	local total = 0
	for _, u in ipairs(units) do
		if fight.dist(pos.x, pos.y, u.x, u.y) < radius then total = total + u.weight end
	end
	return total
end


local RING = {cos = {}, sin = {}}
for i = 0, 11 do
	local a = math.rad(i * 30)
	RING[i + 1] = a
	RING.cos[i + 1] = math.cos(a)
	RING.sin[i + 1] = math.sin(a)
end

local function hp_frac(npc)
	return Entity.GetHealth(npc) / math.max(1, Entity.GetMaxHealth(npc))
end

function ext.loot_unsafe(hero, near)
	if not near or #near == 0 then return false end
	local hp = hp_frac(hero)
	if hp > 0.40 and crowd_weight(hero, near, 650) < engage_limit(hero, hp) then return false end
	if run.task == "pickup" or run.task == "chest" or run.pickup_watch or run.chest_watch then
		run.pickup_watch, run.chest_watch, run.chest_stick, run.chest_loot_until = nil, nil, nil, nil
		run.path, run.last_move = nil, nil
	end
	return true
end

function ext.can_break_crate(hero, boss_stage, left)
	return not boss_stage and (not left or left > 12) and not fight.kk_ship_pending(hero, TAG)
end

function ext.has_relic(hero, key)
	local stem = "dark_carnival_relic_" .. key
	return NPC.HasModifier(hero, "modifier_item_" .. stem) or NPC.HasModifier(hero, "modifier_" .. stem)
		or NPC.GetItem(hero, "item_" .. stem, true) ~= nil
end

local CASTER_REACH = {
	npc_dota_dark_carnival_stun_frog = 650,
	npc_dota_dark_carnival_death_prophet = 750,
}

local SHOOTERS = {
	npc_dota_dark_carnival_bubble_frog = true,
}

local DECOY_KEYS = {"coffin", "casket", "tombstone", "crypt", "summon_box", "summoning", "ringmaster_box"}

local DANGER_W = {
	{"death_prophet", 2.0},
	{"frog_shaman", 1.8},
	{"giga_melee_frog", 2.0},
	{"giga_frog", 1.8},
	{"bubble_frog", 1.6},
	{"bubble_cannon", 1.6},
	{"cosmic_horror", 1.6},
	{"side_gunner", 1.35},
	{"stun_frog", 1.5},
	{"undead_ogre_seal", 1.9},
	{"undead_tusk", 1.7},
	{"pugna_automaton", 1.2},
	{"sven_automaton", 1.55},
	{"tidehunter_automaton", 1.45},
	{"automaton", 1.5},
}

local function size_up(units, hero)
	local hmax = (hero and Entity.GetMaxHealth(hero)) or 700
	local hlvl = (hero and NPC.GetCurrentLevel(hero)) or 1
	local dmg_div = math.max(30, (hmax / 24) * (1 + math.min(hlvl, 30) * 0.04))
	local hero_hit = 55
	local hfrac_big = 1
	if hero then
		hero_hit = math.max(45, ((NPC.GetMinDamage(hero) or 0) + (NPC.GetBonusDamage(hero) or 0)))
		hfrac_big = (Entity.GetHealth(hero) or hmax) / math.max(1, hmax)
	end
	local big_push_base = (hmax < 1500) and 1.8 or ((hfrac_big < 0.35) and 1.5 or 1.0)
	local danger = not fight.brawl and ui.exp_tactics and ui.exp_tactics:Get() and ext.diff_cfg().danger or 1
	local t_now = now()
	local sc = run._unit_stat_c
	if not sc or sc.n > 450 then sc = {n = 0}; run._unit_stat_c = sc end
	for i = 1, #units do
		local u = units[i]
		local npc = u.npc
		local name = u.name or NPC.GetUnitName(npc)
		local lname = name and name:lower() or ""
		u.decoy = false
		if not u.prio_destroy then
			for _, k in ipairs(DECOY_KEYS) do
				if lname:find(k, 1, true) then u.decoy = true break end
			end
		end
		local idx = Entity.GetIndex(npc)
		local st = sc[idx]
		local dmg, ranged, atk_rng
		if st and st.npc == npc and t_now < st.until_t then
			dmg, ranged, atk_rng = st.dmg, st.ranged, st.atk_rng
		else
			dmg = (NPC.GetMinDamage(npc) or 0) + (NPC.GetBonusDamage(npc) or 0)
			atk_rng = NPC.GetAttackRange(npc) or 100
			ranged = NPC.IsRanged(npc) or SHOOTERS[name] == true or not u.big and (atk_rng >= 320 or lname:find("tendril", 1, true) ~= nil)
			if not st then sc.n = sc.n + 1 end
			sc[idx] = {npc = npc, dmg = dmg, ranged = ranged, atk_rng = atk_rng, until_t = t_now + 0.75}
		end
		local base_w = u.hero and 4 or u.big and 2.8 or 1
		local big_push = u.big and big_push_base or 1.0
		local w = math.max(base_w, math.min(u.big and 9.0 or 5.5, dmg / dmg_div)) * big_push
		local uhp = u.hp or Entity.GetHealth(npc) or 0
		local htk = (uhp > 0) and (uhp / hero_hit) or 1
		u.hits_to_kill = htk
		if not u.hero and not u.big then
			if htk <= 1.6 then w = w * 0.38
			elseif htk <= 2.2 then w = w * 0.55
			elseif htk <= 4.2 then w = w * 0.76 end
		end
		if not u.hero and not u.big and htk >= 8 and dmg >= dmg_div * 1.1 then w = w * 1.6 end
		if ranged then w = w * 0.6 end
		local dw = 1
		for _, kw in ipairs(DANGER_W) do
			if name and name:find(kw[1], 1, true) then dw = kw[2] break end
		end
		if dw ~= 1 then w = w * dw * danger end
		w = math.min(w, u.big and 10.5 or 9.0)
		u.reach = atk_rng + (u.hull or 24) + (ranged and 0 or 60)
		local cast = CASTER_REACH[name]
		if cast then
			u.reach = math.max(u.reach, cast)
			w = math.max(w, 2.5 * danger)
		end
		u.aoe_r, u.boss_prof, u.boss_state, u.boss_style, u.caster_boss = 0, nil, nil, nil, false
		if u.big and not u.hero then
			local bprof = spot.boss_profile(name)
			local bst = spot.boss_live_state(npc, name, t_now)
			u.boss_prof, u.boss_state = bprof, bst
			local hero_rng = hero and ((NPC.GetAttackRange(hero) or 150) + (NPC.GetAttackRangeBonus(hero) or 0) + (NPC.GetHullRadius(hero) or 24)) or 150
			local hero_ranged = hero and NPC.IsRanged(hero)
			if bprof and bprof.style == "caster" then
				u.boss_style = "caster"
				u.caster_boss = true
				ranged = true
				u.reach = bst.aura_r > 0 and bst.aura_r or 0
				u.aoe_r = math.max(bst.aura_r or 0, bst.cast_r or 0)
				w = bst.aura_r > 0 and 2.8 or 1.1
			elseif bprof and bprof.style == "hybrid" then
				u.boss_style = "hybrid"
				ranged = true
				u.aoe_r = math.max(bprof.aoe_r or 0, bst.cast_r or 0)
				u.reach = hero_ranged and math.min(bprof.ranged_min or 470, math.max(360, hero_rng - 20)) or (bst.cast_r or 0)
				w = math.min(w, 2.4)
			else
				u.boss_style = (bprof and bprof.style) or (not ranged and "melee" or nil)
				local ar = math.max(spot.boss_aoe_radius(npc, name), bst.aura_r or 0, bst.cast_r or 0)
				u.aoe_r = ar
				if hero_ranged and not ranged then
					local min_r = (bprof and bprof.ranged_min) or 0
					if bst.enraged and (bst.extra_r or 0) > min_r then min_r = bst.extra_r end
					if ar > 0 then
						min_r = math.max(min_r, ar + (u.hull or 48) + 45)
					end
					if min_r > 0 then
						local cap_r = bst.enraged and math.max(min_r, hero_rng) or math.max(hero_rng - 15, 380)
						u.reach = math.max(u.reach, math.min(min_r, cap_r))
					end
				elseif not hero_ranged and bst.enraged and bprof and bprof.flank_heavy then
					u.reach = math.max(u.reach, 560)
				elseif not hero_ranged and bprof and bprof.cull_hp and hfrac_big < bprof.cull_hp then
					u.reach = math.max(u.reach, bprof.cull_r or 450)
				elseif not hero_ranged and bst.aura_r > 0 then
					u.reach = math.max(u.reach, bst.aura_r)
				end
				if bst.enraged then w = math.min(10.5, w * 1.35) end
			end
		end
		u.threat, u.ranged, u.caster = w, ranged, cast ~= nil
		if u.prio_destroy then
			u.hits_to_kill = u.attack_only and ((Entity.GetMaxHealth(npc) or uhp) <= 30 and uhp or 4) or htk
			u.reach, u.aoe_r, u.threat, u.ranged, u.caster = 0, 0, 0.25, true, false
		elseif u.decoy then
			u.reach, u.aoe_r, u.threat, u.ranged, u.caster = 0, 0, 0, false, false
		end
		if u.caster_boss then run.jl("j_caster_boss", 10, (lname:gsub("^npc_dota_", "")), string.format("threat %.1f reach %.0f", w, u.reach)) end
	end
	if not hero then return end
	fight.i3_unit_intent({hero = hero, units = units})
	for _, u in ipairs(units) do
		if not (u.prio_destroy or u.decoy) then
			local st = u.boss_state
			if u.big and not u.hero and not u.ranged and not u.on_me and not u.closing
				and not (st and (st.enraged or (st.cast_r or 0) > 0 or (st.aura_r or 0) > 0)) then
				u.reach = math.min(u.reach, (NPC.GetAttackRange(u.npc) or 100) + (u.hull or 48) + 65)
			end
			u.threat = u.threat * (u.aggro_w or 1)
		end
	end
end

