local DIAG_SAVE_ITEMS = {
	item_black_king_bar = true, item_satanic = true, item_manta = true,
	item_ghost = true, item_wind_waker = true, item_book_of_shadows = true,
	item_dc_force_boots = true, item_force_boots = true, item_crimson_guard = true,
	item_pipe = true, item_guardian_greaves = true, item_mekansm = true,
	item_glimmer_cape = true, item_lotus_orb = true, item_disperser = true,
	item_cheese = true, item_royale_with_cheese = true, item_faerie_fire = true,
	item_greater_faerie_fire = true, item_magic_wand = true, item_holy_locket = true,
	item_blade_mail = true, item_bloodstone = true, item_dark_carnival_health_potion = true,
}
local DIAG_SAVE_SPELLS = {
	"shallow_grave", "false_promise", "time_lapse", "enrage", "shadow_dance",
	"fates_edict", "press_the_attack", "frost_shield", "shadow_wave", "snakekiss",
	"reactive_tazer", "windrun", "resonant_pulse", "cold_embrace", "blade_fury",
	"blur", "guardian_angel", "battle_trance", "dissimilate",
}
local DIAG_TEAM_AURAS = {
	item_pipe = true, item_crimson_guard = true, item_vladmir = true,
	item_guardian_greaves = true, item_assault = true, item_shivas_guard = true,
	item_veil_of_discord = true, item_desolator = true, item_dc_stygian_desolator = true,
	item_ristuls_devotion = true, item_boots_of_bearing = true, item_dc_boots_of_bearing = true,
	item_wraith_pact = true, item_mekansm = true, item_lotus_orb = true,
	item_solar_crest = true, item_pavise = true, item_radiance = true,
}

local function record_incoming_hurt(data)
	if not (data and data.damage and data.damage > 0) then return end
	local src_name = "?"
	if data.source and Entity.IsEntity(data.source) then
		if Entity.IsNPC(data.source) then
			local ok_u, un = pcall(NPC.GetUnitName, data.source)
			if ok_u and type(un) == "string" and un ~= "" then
				src_name = un:gsub("^npc_dota_", ""):gsub("^dark_carnival_", "")
			end
		else
			local ok_c, cn = pcall(Entity.GetClassName, data.source)
			if ok_c and type(cn) == "string" and cn ~= "" then src_name = cn end
		end
	end
	if data.ability and is_ab(data.ability) then
		local ok_a, an = pcall(Ability.GetName, data.ability)
		if ok_a and type(an) == "string" and an ~= "" then
			src_name = src_name .. "/" .. an:gsub("^dark_carnival_", "")
		end
	end
	local t_now = os.clock()
	local buf = match.in_hurt
	buf[#buf + 1] = { t = t_now, src = src_name, dmg = data.damage }

	if #buf > 64 then
		local pruned = {}
		local cut = t_now - 6.5
		for i = math.max(1, #buf - 48), #buf do
			if buf[i].t >= cut then pruned[#pruned + 1] = buf[i] end
		end
		match.in_hurt = pruned
	end
end

local function scan_unused_saves(hero)
	local out = {}
	if not (hero and Entity.IsEntity(hero)) then return out end
	local ok_m, mana = pcall(NPC.GetMana, hero)
	mana = (ok_m and type(mana) == "number") and mana or 0
	local seen = {}
	for _, slot in ipairs({0, 1, 2, 3, 4, 5, 16}) do
		local it = NPC.GetItemByIndex(hero, slot)
		if it and is_ab(it) then
			local ok_n, nm = pcall(Ability.GetName, it)
			if ok_n and type(nm) == "string" and DIAG_SAVE_ITEMS[nm] and not seen[nm] then
				local ok_cd, cd = pcall(Ability.GetCooldown, it)
				local ok_mc, mc = pcall(Ability.GetManaCost, it)
				if ok_cd and (cd or 0) <= 0.1 and mana >= ((ok_mc and mc) or 0) then
					local short = nm:gsub("^item_", "")
					seen[nm] = true
					out[#out + 1] = short
				end
			end
		end
	end
	for i = 0, 15 do
		local ab = NPC.GetAbilityByIndex(hero, i)
		if ab and is_ab(ab) then
			local ok_lv, lv = pcall(Ability.GetLevel, ab)
			local ok_h, hid = pcall(Ability.IsHidden, ab)
			if ok_lv and (lv or 0) > 0 and not (ok_h and hid) then
				local ok_n, nm = pcall(Ability.GetName, ab)
				if ok_n and type(nm) == "string" and nm ~= "" then
					local lo = nm:lower()
					for _, kw in ipairs(DIAG_SAVE_SPELLS) do
						if lo:find(kw, 1, true) and not seen[lo] then
							local ok_cd, cd = pcall(Ability.GetCooldown, ab)
							local ok_mc, mc = pcall(Ability.GetManaCost, ab)
							if ok_cd and (cd or 0) <= 0.1 and mana >= ((ok_mc and mc) or 0) then
								seen[lo] = true
								out[#out + 1] = lo:gsub("_dc$", "")
							end
							break
						end
					end
				end
			end
		end
	end
	table.sort(out)
	return out
end

local function capture_death_diag(hero)
	local t_now = os.clock()
	local cut = t_now - 6.0
	local by_src = {}
	for i = 1, #(match.in_hurt or {}) do
		local e = match.in_hurt[i]
		if e and e.t >= cut then
			by_src[e.src] = (by_src[e.src] or 0) + (e.dmg or 0)
		end
	end
	local rows = {}
	for k, v in pairs(by_src) do rows[#rows + 1] = { k = k, v = v } end
	table.sort(rows, function(a, b) return a.v > b.v end)
	local top3 = {}
	for i = 1, math.min(3, #rows) do
		top3[#top3 + 1] = string.format("%s:%d", rows[i].k, math.floor(rows[i].v + 0.5))
	end
	local unused = scan_unused_saves(hero)
	local stg = (shared.run_stage and shared.run_stage ~= "" and shared.run_stage) or match.stage or ""
	match.death_stage = stg
	match.death_cause = top3
	match.unused_saves = unused
	local dlog = match.death_log
	dlog[#dlog + 1] = {
		stage = stg,
		t_sec = math.floor(math.max(match.max_play_time or 0, match.max_dota_time or 0)),
		cause = top3,
		unused_saves = unused,
	}
	if #dlog > 6 then table.remove(dlog, 1) end
	Log.Write(string.format("[DC-Diag] Смерть #%d (%s) | причины=[%s] | не нажаты сейвы=[%s]",
		match.real_deaths or #dlog, stg ~= "" and stg or "?",
		#top3 > 0 and table.concat(top3, ", ") or "-",
		#unused > 0 and table.concat(unused, ", ") or "нет"))
end

local function scan_team_auras(hero)
	if not (hero and Entity.IsEntity(hero) and Heroes and Heroes.GetAll) then return end
	local ok_t, team = pcall(Entity.GetTeamNum, hero)
	if not ok_t then return end
	local ok_all, all_h = pcall(Heroes.GetAll)
	if not (ok_all and type(all_h) == "table") then return end
	local set = {}
	for _, prev in ipairs(match.team_auras or {}) do set[prev] = true end
	for _, h in ipairs(all_h) do
		if h and Entity.IsEntity(h) and not NPC.IsIllusion(h) and Entity.GetTeamNum(h) == team then
			for slot = 0, 8 do
				local it = NPC.GetItemByIndex(h, slot)
				if it and is_ab(it) then
					local ok_n, nm = pcall(Ability.GetName, it)
					if ok_n and type(nm) == "string" and DIAG_TEAM_AURAS[nm] then
						set[nm:gsub("^item_", "")] = true
					end
				end
			end
		end
	end
	local list = {}
	for k in pairs(set) do list[#list + 1] = k end
	table.sort(list)
	match.team_auras = list
end

local function reset_match()
	match.active = false
	match.want_hurt = false
	match.local_hero = nil
	match.in_game_outcome = nil
	match.lobby_outcome = nil
	match.lobby_outcome_mid = ""
	match.gr_ent = nil
	match.saw_in_progress = false
	match.logged = false
	match.match_id = 0
	match.start_gt = nil
	match.start_wall = nil
	match.max_dota_time = 0
	match.max_play_time = 0
	match.post_seen_at = nil
	match.hero = ""
	match.diff = 0
	match.diff_hud = false
	match.stage = ""
	match.hurt_dmg = 0
	match.tp_dmg = 0
	match.healing = 0
	match.kills = 0
	match.lasthits = 0
	match.deaths = 0
	match.real_deaths = 0
	match.was_alive = nil
	match.was_post_game = false
	match.assists = 0
	match.networth = 0
	match.teammates = {}
	match.next_aura_scan = 0
	match.in_hurt = {}
	match.death_stage = ""
	match.death_cause = {}
	match.unused_saves = {}
	match.death_log = {}
	match.team_auras = {}
	match.boss_cur = nil
	shared.boss_hazards = nil
	match.boss_stats = {}
	match.next_boss_tick = 0
	shared.tg_safe_leave = nil
	shared.run_stage = nil
	shared.final_boss_killed, shared.match_final_clear, shared.stage_boss_killed = nil, nil, nil
	shared.boss_active_name,shared.stage_boss,shared.dodge_resume_at = nil,nil,nil
	shared.last_attack_t = nil
	shared.last_cast_t = nil
end

