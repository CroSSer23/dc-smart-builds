local spot = {
	boss = nil, boss_next = 0, radius = 230,
	lights = {}, tracks = {}, particles = {}, hooks = {},
	active = false, aim = nil, best = nil, logged_far = 0, last_phase = 0,
}

function spot.reset()
	spot.boss, spot.boss_next, spot.radius = nil, 0, 230
	spot.lights, spot.tracks, spot.particles, spot.hooks = {}, {}, {}, {}
	spot.active, spot.aim, spot.best, spot.logged_far, spot.last_phase = false, nil, nil, 0, 0
	spot._any_boss, run.front_boss = nil, nil
	run.cog_wheels_next, run.cog_wheels_until = nil, nil
	run.cog_owner, run.boss_orbit, shared.cog_until = nil, nil, 0
end

spot.BOSS_DANGER_CASTS = {
	dark_carnival_smashy_crush = {r = 700},
	dark_carnival_bashy_crush = {r = 265},
	dark_carnival_axe_automaton_berserkers_call = {r = 460},
	dark_carnival_tidehunter_automaton_anchor_smash = {r = 450, channel = true},
	dark_carnival_sven_automaton_cleaving_strike = {r = 510, cone = true},
	dark_carnival_life_stealer_automaton_swipe = {r = 500, cone = true},
	dark_carnival_primal_beast_pulverize = {r = 610, channel = true},
	dark_carnival_aghanim_summon_portals = {r = 430, channel = true},
	dark_carnival_gaoler_shock = {r = 470, channel = true},
	dark_carnival_gaoler_melee_smash = {r = 370},
	sandstinger_tail_slam = {r = 460},
	sandstinger_stinger = {r = 360},
	sandstinger_burrow = {r = 360},
	giga_clown_melee_smash = {r = 490},
	giga_clown_jump_smash = {r = 450},
	giga_frog_melee_smash = {r = 420},
	dark_carnival_undead_ogre_seal_flop = {r = 430},
	dark_carnival_undying_clown_zombie_bite = {r = 290},
	dark_carnival_morphling_automaton_str_adaptive_strike = {r = 460},
	dark_carnival_morphling_automaton_largo_bullbelly_blitz = {r = 610},
	dark_carnival_morphling_automaton_tidal_wave = {r = 610, channel = true},
	dark_carnival_morphling_automaton_kez_raptor_dance = {r = 760},
	dark_carnival_morphling_automaton_crystal_maiden_freezing_field = {r = 980, channel = true},
	dark_carnival_morphling_automaton_techies_suicide = {r = 490},
	dark_carnival_morphling_automaton_ursa_earthshock = {r = 460},
	dark_carnival_morphling_automaton_axe_culling_blade = {r = 420},
}

spot.BOSS_PROFILES = {
	{key = "lich_automaton", style = "caster", pref_r = 540, frost_aura = 420, no_front_pen = true},
	{key = "pugna_automaton", style = "caster", pref_r = 620, no_front_pen = true},
	{key = "morphling_automaton", style = "caster", pref_r = 540, no_front_pen = true},
	{key = "boss_cogliacci", style = "caster", pref_r = 520, no_front_pen = true},
	{key = "practice_cogliacci", style = "caster", pref_r = 520, no_front_pen = true},
	{key = "boss_aghanim", style = "caster", pref_r = 540, no_front_pen = true},
	{key = "sandstinger", style = "hybrid", ranged_min = 475, aoe_r = 350},
	{key = "dark_carnival_gaoler", style = "hybrid", ranged_min = 470, aoe_r = 350},
	{key = "axe_automaton", style = "melee", ranged_min = 445, aoe_r = 360, cull_hp = 0.32, cull_r = 450},
	{key = "sven_automaton", style = "melee", ranged_min = 490, aoe_r = 460, enrage_mod = "gods_strength", enrage_r = 670, flank_heavy = true},
	{key = "tidehunter_automaton", style = "melee", ranged_min = 475, aoe_r = 440},
	{key = "life_stealer_automaton", style = "melee", ranged_min = 475, aoe_r = 500, life_stealer = true, enrage_r = 650, flank_heavy = true},
	{key = "dark_carnival_smashy", style = "melee", ranged_min = 500, aoe_r = 450, enrage_mod = "enrag", enrage_r = 580},
	{key = "dark_carnival_bashy", style = "melee", ranged_min = 455, aoe_r = 280, enrage_mod = "enrag", enrage_r = 580},
	{key = "primal_beast", style = "melee", ranged_min = 465, aoe_r = 360, trample_mod = "trample", trample_r = 395},
	{key = "undying_clown", style = "melee", ranged_min = 430, aoe_r = 280},
	{key = "broodmother", style = "melee", ranged_min = 455, aoe_r = 280},
	{key = "giga_melee_clown", style = "melee", ranged_min = 475, aoe_r = 420},
	{key = "giga_melee_frog", style = "melee", ranged_min = 455, aoe_r = 390},
	{key = "undead_ogre_seal", style = "melee", ranged_min = 470, aoe_r = 360},
	{key = "faceless_void", style = "melee", ranged_min = 425, aoe_r = 240},
}

spot.BOSS_AOE_KEYS = {"crush_radius", "splash_radius", "radius", "impact_radius", "aoe_radius", "damage_radius", "slam_radius", "area_of_effect", "explosion_radius"}

do
	local kv = __require("assets.dc_hazard").KV_ABILITIES
	local smashes = {
		giga_melee_clown = "giga_clown_melee_smash",
		giga_melee_frog = "giga_frog_melee_smash",
		dark_carnival_gaoler = "dark_carnival_gaoler_melee_smash",
	}
	for _, profile in ipairs(spot.BOSS_PROFILES) do
		local name = smashes[profile.key]
		local spell = name and kv[name]
		if spell and spell.cast_range and spell.r then
			profile.smash_reach = spell.cast_range + spell.r
			spot.BOSS_DANGER_CASTS[name].r = profile.smash_reach
		end
	end
end

function spot.boss_profile(name)
	if not name or name == "" then return nil end
	local ln = name:lower()
	local profs = spot.BOSS_PROFILES
	for i = 1, #profs do
		if ln:find(profs[i].key, 1, true) then return profs[i] end
	end
	return nil
end

function spot.boss_live_state(npc, name, t_now)
	local cache = run._boss_st
	if not cache or cache._n > 80 then cache = {_n = 0}; run._boss_st = cache end
	local idx = Entity.GetIndex(npc)
	local c = cache[idx]
	local t = t_now or now()
	if c and c.npc == npc and t < c.until_t then return c.st end
	local prof = spot.boss_profile(name)
	local hazards = __require("assets.dc_hazard")
	local st = {enraged = false, aura_r = 0, extra_r = 0, cast_r = 0, cast_cone = false, cast_name = nil}
	local ok_m, mods = pcall(NPC.GetModifiers, npc)
	if ok_m and mods then
		for i = 1, #mods do
			local ok_mn, mn = pcall(Modifier.GetName, mods[i])
			if ok_mn and mn and mn ~= "" then
				local lmn = mn:lower()
				if prof and prof.frost_aura and (lmn:find("frost_shield", 1, true) or lmn:find("frost_armor", 1, true)) then
					st.aura_r = math.max(st.aura_r, prof.frost_aura)
				end
				if prof and prof.trample_mod and lmn:find(prof.trample_mod, 1, true) then
					st.aura_r = math.max(st.aura_r, prof.trample_r or 395)
					st.enraged = true
				end
				if prof and ((prof.life_stealer and hazards.ls_rage(lmn, mods[i]))
					or (prof.enrage_mod and lmn:find(prof.enrage_mod, 1, true))) then
					st.enraged = true
					st.extra_r = math.max(st.extra_r, prof.enrage_r or 560)
				end
			end
		end
	end
	local dc = spot.BOSS_DANGER_CASTS
	for i = 0, hazards.EXTRA_SLOTS[name or NPC.GetUnitName(npc)] or 9 do
		local ok_a, ab = pcall(NPC.GetAbilityByIndex, npc, i)
		if ok_a and ab and Entity.IsAbility(ab) and not Ability.IsPassive(ab) then
			local active = false
			local ok_p, ip = pcall(Ability.IsInAbilityPhase, ab)
			if ok_p and ip then active = true end
			local ok_ch, ich = pcall(Ability.IsChannelling, ab)
			if not active and ok_ch and ich then active = true end
			if active then
				local ok_nm, anm = pcall(Ability.GetName, ab)
				if ok_ch and ich and anm == "dark_carnival_pugna_automaton_life_drain" then st.life_drain = true end
				local spec = ok_nm and anm and dc[anm] or nil
				if spec and (not ich or spec.channel or ip) then
					if spec.r > st.cast_r then
						st.cast_r = spec.r
						st.cast_cone = spec.cone == true
						st.cast_name = anm
					end
				end
			end
		end
	end
	if not c then cache._n = cache._n + 1 end
	cache[idx] = {npc = npc, st = st, until_t = t + 0.10}
	return st
end

function spot.boss_aoe_radius(npc, name)
	local prof = spot.boss_profile(name)
	if prof then
		return prof.aoe_r or 0
	end
	local cache = run._boss_aoe
	if not cache or cache._n > 120 then cache = {_n = 0}; run._boss_aoe = cache end
	local idx = Entity.GetIndex(npc)
	local c = cache[idx]
	if c and c.npc == npc then return c.r end
	local best = 0
	for i = 0, 7 do
		local ok, ab = pcall(NPC.GetAbilityByIndex, npc, i)
		if ok and ab and Entity.IsAbility(ab) and not Ability.IsPassive(ab) and not Ability.IsHidden(ab) then
			local okb, b = pcall(Ability.GetBehavior, ab)
			if okb and type(b) == "number" and math.floor(b / 4) % 2 == 1 then
				for _, k in ipairs(spot.BOSS_AOE_KEYS) do
					local okv, v = pcall(Ability.GetLevelSpecialValueFor, ab, k)
					if okv and type(v) == "number" and v > 60 and v < 900 then
						if v > best then best = v end
						break
					end
				end
				if best == 0 then
					local oka, ar = pcall(Ability.GetAOERadius, ab)
					if oka and type(ar) == "number" and ar > 60 and ar < 900 and ar > best then best = ar end
				end
			end
		end
	end
	if best == 0 and name then
		local ln = name:lower()
		if ln:find("centaur", 1, true) or ln:find("earthshaker", 1, true) then
			best = 375
		end
	end
	if not c then cache._n = cache._n + 1 end
	cache[idx] = {npc = npc, r = best}
	return best
end

function spot.boss_front_dot(boss_npc, px, py)
	if not boss_npc or not Entity.IsEntity(boss_npc) then return 0 end
	local ok_r, rot = pcall(Entity.GetRotation, boss_npc)
	if not (ok_r and rot and rot.GetForward) then return 0 end
	local ok_f, fwd = pcall(rot.GetForward, rot)
	if not (ok_f and fwd) then return 0 end
	local fl = math.sqrt(fwd.x * fwd.x + fwd.y * fwd.y)
	if fl < 0.001 then return 0 end
	local bp = Entity.GetAbsOrigin(boss_npc)
	local vx, vy = px - bp.x, py - bp.y
	local vl = math.sqrt(vx * vx + vy * vy)
	if vl < 1 then return 0 end
	return (vx * fwd.x + vy * fwd.y) / (vl * fl)
end

function spot.is_stage_boss(npc, name)
	if (not name or name == "") and npc and Entity.IsEntity(npc) then name = NPC.GetUnitName(npc) end
	return fight.stage_name(name)
end

function spot.is_boss_unit(name, npc)
	if name and name ~= "" then
		local ln = name:lower()
		if ln:find("dagger", 1, true) or ln:find("bounce_ball", 1, true) or ln:find("thinker", 1, true)
			or ln:find("box_clown", 1, true) or ln:find("summon_box", 1, true)
			or ln:find("crate", 1, true) or ln:find("vase", 1, true) or ln:find("chest", 1, true)
			or ln:find("crowd", 1, true) or ln:find("minion", 1, true)
			or ln:find("tonic_vessel", 1, true) or ln:find("howling_mass", 1, true)
			or ln:find("ice_spire", 1, true) or ln:find("nether_ward", 1, true) or ln:find("plague_ward", 1, true)
			or ln:find("homing_missile", 1, true) or ln:find("tombstone", 1, true) or ln:find("crystal", 1, true)
			or ln:find("spear", 1, true) or ln:find("egg", 1, true) or ln:find("shield", 1, true)
			or ln:find("anchor", 1, true) then
			return false
		end
		if ln == "npc_dota_boss_cogliacci" or ln == "npc_dota_practice_cogliacci"
			or ln:find("_automaton$")
			or ln:find("^npc_dota_boss_")
			or ln:find("dark_carnival_boss", 1, true)
			or ln:find("puppet_king", 1, true)
			or ln:find("showstopper", 1, true)
			or spot.boss_profile(ln) ~= nil then
			return true
		end
	end
	if npc and Entity.IsEntity(npc) and not NPC.IsHero(npc) then
		if NPC.IsBoss and NPC.IsBoss(npc) then return true end
	end
	return false
end

function spot.find_any_boss(hero, pos)
	if not hero then return nil, nil, false end
	local t_now = now()
	local inv_s = Enum.ModifierState and Enum.ModifierState.MODIFIER_STATE_INVULNERABLE or 8
	local c = spot._any_boss
	if c and c.room == run.encounter and c.stage == run.stage_start_at and t_now >= c.at and t_now < c.next_scan then
		local cb = c.npc
		if cb and Entities.Contains(cb) and Entity.IsAlive(cb) and not Entity.IsDormant(cb)
			and not Entity.IsSameTeam(hero, cb) and fight.room_boss(NPC.GetUnitName(cb), run.encounter) then
			local o = Entity.GetAbsOrigin(cb)
			if o and math.abs((o.z or pos.z) - pos.z) <= 520 and (o - pos):Length2D() <= 16000 then
				local inv = NPC.HasState(cb, inv_s) or (NPC.IsVisible and not NPC.IsVisible(cb))
				run.last_boss_pos = Vector(o.x, o.y, o.z)
				run.last_boss_seen = t_now
				return cb, o, inv
			end
		elseif not cb then
			return nil, nil, false
		end
	end
	local my_team = Entity.GetTeamNum(hero)
	local want_boss = wants("DefeatBoss") or run.had_boss_obj
	local best, best_pos, best_inv, best_d = nil, nil, false, math.huge
	for _, npc in ipairs(fight.world()) do
		if npc ~= hero and Entities.Contains(npc) and Entity.IsAlive(npc) and not Entity.IsDormant(npc)
			and not NPC.IsHero(npc) and Entity.GetTeamNum(npc) ~= my_team then
			local un = NPC.GetUnitName(npc) or ""
			local allowed = fight.room_boss(un, run.encounter)
			local is_b = allowed and spot.is_boss_unit(un, npc)
			if allowed and not is_b and want_boss then
				local mh = Entity.GetMaxHealth(npc) or 0
				if mh >= 18000 and un ~= "npc_dota_thinker" and not un:find("rescue_prison", 1, true)
					and not un:find("cogliacci_", 1, true) and not un:find("summon_box", 1, true) then
					is_b = true
				end
			end
			if is_b then
				local o = Entity.GetAbsOrigin(npc)
				if o and math.abs((o.z or pos.z) - pos.z) <= 520 then
					local d = (o - pos):Length2D()
					if d <= 16000 and d < best_d then
						best, best_pos, best_d = npc, o, d
						best_inv = NPC.HasState(npc, inv_s) or (NPC.IsVisible and not NPC.IsVisible(npc))
					end
				end
			end
		end
	end
	spot._any_boss = {npc = best, room = run.encounter, stage = run.stage_start_at, at = t_now, next_scan = t_now + (want_boss and 0.25 or 0.50)}
	if best_pos then
		run.last_boss_pos = Vector(best_pos.x, best_pos.y, best_pos.z)
		run.last_boss_seen = t_now
	end
	return best, best_pos, best_inv
end

function spot.on_particle_create(data)
	if not data or not data.fullName or data.index == nil then return end
	spot.hooks[data.index], spot.particles[data.index] = nil, nil
	local fn = data.fullName:lower()
	if fn:find("cogliacci_spotlight_hook", 1, true) then
		spot.particles[data.index] = {kind = "hook", created = now()}
	elseif fn:find("cogliacci_spotlight_lightshaft", 1, true)
		or (fn:find("cogliacci_spotlight", 1, true) and not fn:find("spotlight_arena", 1, true)
			and not fn:find("hook", 1, true) and not fn:find("damage", 1, true)
			and not fn:find("hit", 1, true) and not fn:find("burn", 1, true)
			and not fn:find("impact", 1, true) and not fn:find("death", 1, true)
			and not fn:find("spark", 1, true) and not fn:find("dust", 1, true)
			and not fn:find("debuff", 1, true) and not fn:find("chain", 1, true)) then
		spot.particles[data.index] = {kind = "light", created = now(), seen = now()}
	end
end

function spot.on_particle_update(data)
	local p = data and spot.particles[data.index]
	if not p or not data.position then return end
	local cp, pos = data.controlPoint, data.position
	if p.kind == "light" then
		if cp == 0 then
			p.pos = Vector(pos.x, pos.y, pos.z)
			p.seen = now()
		elseif cp == 1 and pos.x and pos.x >= 90 and pos.x <= 650 then
			p.radius = pos.x
		end
	elseif p.kind == "hook" then
		if cp == 0 then
			p.from = Vector(pos.x, pos.y, pos.z)
		elseif cp == 1 then
			p.aim = Vector(pos.x, pos.y, pos.z)
		elseif cp == 2 then
			p.speed, p.range, p.radius = pos.x, pos.y, pos.z
		end
		if not p.added and p.from and p.aim and p.speed and p.speed > 0 then
			local dx, dy = p.aim.x - p.from.x, p.aim.y - p.from.y
			local d = math.sqrt(dx * dx + dy * dy)
			local reach = math.min(d, (p.range and p.range > 0) and p.range or d)
			if d > 1 and reach > 1 then
				p.added = true
				local ux, uy = dx / d, dy / d
				local t0 = p.created or now()
				spot.hooks[data.index] = {
					fx = p.from.x, fy = p.from.y,
					ux = ux, uy = uy, reach = reach,
					half = math.max(90, p.radius or 145),
					speed = p.speed, t0 = t0,
					ends = t0 + reach / p.speed + 0.35,
				}
			end
		end
	end
end

function spot.on_particle_destroy(data)
	if not data or data.index == nil then return end
	spot.particles[data.index] = nil
	spot.hooks[data.index] = nil
end

function spot.is_spotlight_thinker(npc)
	if NPC.HasModifier(npc, "modifier_dark_carnival_cogliacci_spotlight_thinker") then return true end
	for _, m in ipairs(NPC.GetModifiers(npc) or {}) do
		local mn = (Modifier.GetName(m) or ""):lower()
		if mn:find("spotlight_thinker", 1, true) or mn:find("safe_zone_thinker", 1, true) or mn:find("safe_circle_thinker", 1, true)
			or (mn:find("cogliacci", 1, true) and mn:find("spotlight", 1, true)
				and not mn:find("hook", 1, true) and not mn:find("damage", 1, true)
				and not mn:find("burn", 1, true) and not mn:find("debuff", 1, true)) then
			return true
		end
	end
	return false
end

local function cog_wheel_signal(hero)
	local pos = Entity.GetAbsOrigin(hero)
	if not pos then return false end
	for _, npc in ipairs(fight.world()) do
		if npc and Entities.Contains(npc) and Entity.IsEntity(npc) and not Entity.IsDormant(npc) then
			local name = NPC.GetUnitName(npc) or ""
			if name == "npc_dota_thinker" and NPC.HasModifier(npc, "modifier_dark_carnival_cogliacci_wheel_of_wonder_thinker") then
				local p = Entity.GetAbsOrigin(npc)
				if p and (p - pos):Length2D() < 700 then return true end
			elseif name:find("cogliacci", 1, true) and spot.is_boss_unit(name, npc) and Entity.IsAlive(npc)
				and Entity.GetTeamNum(npc) ~= Entity.GetTeamNum(hero) then
				local p = Entity.GetAbsOrigin(npc)
				if p and (p - pos):Length2D() <= 3400 then
					if (p - pos):Length2D() <= 900 and NPC.HasModifier(npc, "modifier_dark_carnival_cogliacci_unicycle_move") then return true end
					local wheel = NPC.GetAbility(npc, "dark_carnival_cogliacci_wheel_of_wonder")
					local move = NPC.GetAbility(npc, "dark_carnival_cogliacci_unicycle_move")
					if (wheel and Entities.Contains(wheel) and Ability.IsInAbilityPhase(wheel)) or (move and Entities.Contains(move) and Ability.IsInAbilityPhase(move)) then return true end
				end
			end
		end
	end
	return false
end

function shared.cog_wheels(hero, t)
	if not Engine.IsInGame() or Engine.GetLevelNameShort() ~= "camp" or not hero or not Entities.Contains(hero)
		or not Entity.IsEntity(hero) or Entity.IsDormant(hero) or not Entity.IsAlive(hero) then
		return false
	end
	if ext.custom_live then shared.cog_until = 0 return false end
	if run.cog_owner ~= hero or (run.cog_wheels_next or 0) > t + 0.23 then
		run.cog_owner, run.cog_wheels_next, run.cog_wheels_until, shared.cog_until = hero, nil, nil, 0
	end
	if not run.cog_wheels_next or t >= run.cog_wheels_next then
		run.cog_wheels_next = t + ((run.encounter or ""):find("cogliacci", 1, true) and 0.1 or 0.2)
		if cog_wheel_signal(hero) then run.cog_wheels_until = t + 0.45 end
	end
	if t >= (run.cog_wheels_until or 0) then
		if run.cog_wheels_until then
			run.cog_wheels_until, run.boss_orbit, run.boss_block_until = nil, nil, nil
			run.path, run.progress, run.walk_detour, run.spot_mv = nil, nil, nil, nil
			run.focus, spot._any_boss = nil, nil
		end
		run.cog_since, run.cog_pos = nil, nil
		shared.cog_until = 0
		return false
	end
	ext.probe_umbrella()
	local function disabled(sw)
		if not sw then return false end
		local ok, on = pcall(sw.Get, sw)
		return ok and on == false
	end
	if (disabled(ext.umb_dodge) and not ext.chg_off) or (not ext.umb_dodge and (disabled(ext.umb_main) or ext.running_dodger(t) == false)) then
		shared.cog_until = 0
		return false
	end
	if t < (run.cog_release_until or 0) and run.cog_release_until - t <= 1.6 then
		shared.cog_until = 0
		return false
	end
	local cpos = Entity.GetAbsOrigin(hero)
	local ds_all = type(DODGER_SLEEPS) == "table" and tonumber(DODGER_SLEEPS.ALL) or 0
	if not run.cog_since or not run.cog_pos or t < run.cog_since or (cpos - run.cog_pos):Length2D() > 60 then
		run.cog_since, run.cog_pos = t, cpos
	elseif t - run.cog_since >= 1.5 and ds_all <= t then
		local near = false
		for _, npc in ipairs(fight.world()) do
			if npc and Entities.Contains(npc) and Entity.IsEntity(npc) and not Entity.IsDormant(npc)
				and NPC.GetUnitName(npc) == "npc_dota_thinker" and NPC.HasModifier(npc, "modifier_dark_carnival_cogliacci_wheel_of_wonder_thinker") then
				local p = Entity.GetAbsOrigin(npc)
				if p and (p - cpos):Length2D() < 500 then
					near = true
					break
				end
			end
		end
		if near then
			run.cog_since = t - 1.2
		else
			run.cog_since, run.cog_pos = nil, nil
			run.cog_release_until = t + 1.5
			log("cog wheels: idle 1.5s without dodger activity, resuming for 1.5s")
			shared.cog_until = 0
			return false
		end
	end
	if ds_all <= t and t - (ext.last_trigger or -10) >= 0.3 and t >= (shared.dodge_until or 0) then
		shared.cog_until = 0
		return false
	end
	shared.cog_until = run.cog_wheels_until
	ext.last_cmd, shared.goal = nil, nil
	run.last_move, run.mv, run.spot, run.flee_lock, run.swing = nil, nil, nil, nil, nil
	return true
end

function spot.hook_dist(h, x, y, t)
	local rx, ry = x - h.fx, y - h.fy
	local along = rx * h.ux + ry * h.uy
	local head = (t - h.t0) * h.speed
	if along < head - 180 or along > h.reach + 80 then return math.huge, 0 end
	local side = rx * -h.uy + ry * h.ux
	return math.abs(side), side
end

function spot.in_hook(pos, t, pad)
	local margin = pad or 32
	for _, h in pairs(spot.hooks) do
		if t <= h.ends then
			local ad, side = spot.hook_dist(h, pos.x, pos.y, t)
			if ad <= h.half + margin then return h, side end
		end
	end
	return nil, 0
end

function spot.update_track(key, pos, t)
	local tr = spot.tracks[key]
	if tr and t > tr.t and t - tr.t < 0.8 then
		local dt = t - tr.t
		local vx, vy = (pos.x - tr.x) / dt, (pos.y - tr.y) / dt
		local spd = math.sqrt(vx * vx + vy * vy)
		if spd <= 900 then
			tr.vx = tr.vx * 0.45 + vx * 0.55
			tr.vy = tr.vy * 0.45 + vy * 0.55
		else
			tr.vx, tr.vy = 0, 0
		end
		tr.x, tr.y, tr.z, tr.t = pos.x, pos.y, pos.z, t
	else
		tr = {x = pos.x, y = pos.y, z = pos.z, vx = 0, vy = 0, t = t}
		spot.tracks[key] = tr
	end
	return tr.vx, tr.vy
end

