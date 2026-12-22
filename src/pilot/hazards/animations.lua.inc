function H.on_unit_animation(data)
	if shared.in_airlock or not (data and data.unit) then return end
	local npc = data.unit
	if not (Entity.IsEntity(npc) and Entity.IsNPC(npc) and Entity.IsAlive(npc)) then return end
	if is_ally_npc(npc) then return end
	local ok_p, np = pcall(Entity.GetAbsOrigin, npc)
	if not (ok_p and np) then return end
	local dx, dy = np.x - hero_x, np.y - hero_y
	local un=safe_uname(npc)
	local scan_range = (un=="npc_dota_morphling_automaton" or un=="npc_dota_lich_automaton") and 3200 or 1900
	if dx * dx + dy * dy > scan_range^2 then return end
	local idx = Entity.GetIndex(npc)
	local t = gt_now()
	local slots = slot_abilities(npc, t)
	for si = 1, #slots do
		local ok_a, ab = pcall(NPC.GetAbilityByIndex, npc, slots[si])
		if ok_a and ab and Entity.IsAbility(ab) then
			local ok_ph, in_ph = pcall(Ability.IsInAbilityPhase, ab)
			local ok_ch, in_ch = pcall(Ability.IsChannelling, ab)
			if (ok_ph and in_ph) or (ok_ch and in_ch) then
				local ok_an, anm = pcall(Ability.GetName, ab)
				if ok_an and anm==H.wounds and un=="npc_dota_life_stealer_automaton" then
					H.escape.leap(H,active,npc,idx,np,t,true)
				end
				if hero_ref and (un=="npc_dota_boss_cogliacci" or un=="npc_dota_practice_cogliacci")
					and (anm=="dark_carnival_cogliacci_wheel_of_wonder" or anm=="dark_carnival_cogliacci_bounce_attack") then
					H.finale_clearance(hero_ref,npc,idx,np,t)
				end
				local kv = ok_an and cast_spec(anm, ab, npc)
				if kv and register_cast_hazard(npc, idx, np, anm, kv, ok_ch and in_ch, t) then
					return
				end
			end
		end
	end
end

function H.release_icicle(idx,t)
	local key="cast:"..idx
	local h=active[key]
	if not (h and h.ice_direct) then return end
	active[key]=nil
	if t<h.launch-0.11 or t>h.launch+0.38 or not Entity.IsEntity(h.src_ent)
		or not Entity.IsAlive(h.src_ent) or t-(cast_seen["lich_shot:"..idx] or -99)<0.25 then return end
	h.id,h.layer="ice_lane:"..idx,"predict"
	h.vx,h.vy=h.ux*h.spd,h.uy*h.spd
	h.radial_ray=true
	h.t_hit,h.t_exp=0,h.launch+h.dist/math.max(h.spd,1)+0.1
	h.src_ent=nil
	active[h.id]=h
end

function H.on_unit_animation_end(data)
	if not (data and data.unit) then return end
	local u = data.unit
	local ok_i, idx = pcall(Entity.GetIndex, u)
	if not (ok_i and idx) then return end
	if moving_ents[idx] and moving_ents[idx].ent~=u then return end
	local exact_id = "cast:" .. tostring(idx)
	local slide=active["slide:"..tostring(idx)]
	if slide and not slide.moved and gt_now()<slide.launch-0.1 then active[slide.id]=nil end
	local release_ice=false
	local pref = exact_id .. ":"
	for id, hz in pairs(active) do
		if hz.layer == "cast" and (id == exact_id or id:sub(1, #pref) == pref) then
			local still_busy = false
			if Entity.IsEntity(u) and Entity.IsAlive(u) then
				local slots = slot_abilities(u, gt_now())
				for si = 1, #slots do
					local ok_a, ab = pcall(NPC.GetAbilityByIndex, u, slots[si])
					if ok_a and ab and Entity.IsAbility(ab) then
						local ok_ph, in_ph = pcall(Ability.IsInAbilityPhase, ab)
						local ok_ch, in_ch = pcall(Ability.IsChannelling, ab)
						if (ok_ph and in_ph) or (ok_ch and in_ch) then still_busy = true; break end
					end
				end
			end
			if not still_busy and hz.series_until and gt_now()>=hz.t_hit-0.06 then
				hz.t_exp=hz.series_until
			elseif not still_busy and hz.ice_direct then release_ice=true
			elseif not still_busy and not ((hz.sh=="donut" or hz.ability_name==RAVAGE) and gt_now()>=hz.t0-0.05) then active[id] = nil end
		end
	end
	if release_ice then H.release_icicle(idx,gt_now()) end
end

function H.on_npc_dying(npc)
	if not npc then return end
	local ok_i, idx = pcall(Entity.GetIndex, npc)
	if not (ok_i and idx) then return end
	elite_death(npc, idx)
	if H.leaps[idx] and H.leaps[idx].unit==npc then H.leaps[idx]=nil end
	if moving_ents[idx] and moving_ents[idx].ent~=npc then return end
	if recent_area and recent_area.idx==idx then recent_area=nil end
	if safe_uname(npc)=="npc_dota_dark_carnival_cosmic_jelly" and not is_ally_npc(npc) then
		local ok,p=pcall(Entity.GetAbsOrigin,npc)
		if ok and p then
			local got,ab=pcall(NPC.GetAbility,npc,"dark_carnival_cosmic_jelly_acid_burst")
			local radius,delay
			if got and ab then
				local read,v=pcall(Ability.GetLevelSpecialValueFor,ab,"radius")
				if read then radius=v end
				read,v=pcall(Ability.GetLevelSpecialValueFor,ab,"min_delay_time")
				if read then delay=v end
			end
			H.escape.jelly(active,idx,p,gt_now(),radius,delay)
		end
	end
	moving_ents[idx] = nil
	active["unit:" .. tostring(idx)] = nil
	active["aura:" .. tostring(idx)] = nil
	active["song:"..tostring(idx)]=nil
	active["kidnap:"..idx],active["flame:"..idx],active["onslaught:"..idx]=nil,nil,nil
	active["infest:" .. tostring(idx)] = nil
	active["drain:" .. tostring(idx)] = nil
	local exact_id = "cast:" .. tostring(idx)
	local pref = exact_id .. ":"
	for id, hz in pairs(active) do
		if hz.layer == "cast" and (id == exact_id or id:sub(1, #pref) == pref) then
			active[id] = nil
		end
	end
end

function H.siphon_reach(hero, npc, idx, p, hpos, t)
	local key = "siphon_reach:" .. idx
	local ab = NPC.GetAbility(npc, "dark_carnival_death_prophet_spirit_siphon")
	local d2 = (p.x - hpos.x) ^ 2 + (p.y - hpos.y) ^ 2
	if d2 > 932 ^ 2 or active["drain:" .. idx] or not (ab and Entity.IsAbility(ab)) or Ability.IsHidden(ab)
		or NPC.IsStunned(npc) or NPC.HasState(npc, Enum.ModifierState.MODIFIER_STATE_SILENCED)
		or NPC.HasState(npc, Enum.ModifierState.MODIFIER_STATE_HEXED) or (Ability.GetLevel(ab) or 0) < 1 then
		active[key] = nil
		return
	end
	local healthy = Entity.GetHealth(hero) > 0.58 * Entity.GetMaxHealth(hero)
	local cd = Ability.GetCooldown(ab) or 0
	local ranged = NPC.IsRanged(hero)
	local reach = ranged and (NPC.GetAttackRange(hero) or 0) or 0
	local ms = math.max(145, math.min(650, NPC.GetMoveSpeed(hero) or 330))
	local warn = math.max(0.27, math.min(1.70, 0.18 + (552 - math.sqrt(d2)) / ms))
	local h = active[key]
	local retreat = h and h.src_ent == npc and t >= h.t0 and t <= h.t_exp and cd <= 1.70 and d2 <= 567 ^ 2
	if not Ability.IsInAbilityPhase(ab) and ((cd > warn and not retreat) or (healthy and not ranged)
		or (healthy and reach < 525 and d2 > 360 ^ 2 and not retreat)) then
		active[key] = nil
		return
	end
	if not h or h.src_ent ~= npc then
		h = {id = key, layer = "guard", sh = "zone", t = TIER_HEAVY, dt = "magic", bkb = false, cc = false, dmax = 0,
			src_ent = npc, source_idx = idx, guarded = true, precaution = true, siphon_reach = true, exact_tti = false, t_hit = 0, label = "siphon_range"}
		active[key] = h
	end
	h.r, h.x, h.y, h.z, h.t0, h.t_exp = healthy and 496 or 537, p.x, p.y, p.z or 0, t, t + 0.18
end

function H.kidnap_reach(hero, npc, idx, p, hpos, t, npcs)
	local key = "kidnap:" .. idx
	local ab = NPC.GetAbility(npc, "dark_carnival_broodmother_kidnap")
	if (p.x - hpos.x) ^ 2 + (p.y - hpos.y) ^ 2 > 710 ^ 2 or not (ab and Entity.IsAbility(ab))
		or NPC.IsStunned(npc) or NPC.HasState(npc, Enum.ModifierState.MODIFIER_STATE_SILENCED)
		or (Ability.GetLevel(ab) or 0) < 1 or (Ability.GetCooldown(ab) or 0) > 0.22 then
		active[key] = nil
		return
	end
	local melee = not NPC.IsRanged(hero) or (NPC.GetAttackRange(hero) or 0) < 350
	if melee and Entity.GetHealth(hero) >= Entity.GetMaxHealth(hero) * 0.52 then
		local adds = 0
		for i = 1, #npcs do
			local u = npcs[i]
			if u ~= npc and Entity.IsEntity(u) and Entity.IsAlive(u) and not Entity.IsDormant(u) then
				local q = Entity.GetAbsOrigin(u)
				if q and (q.x - hpos.x) ^ 2 + (q.y - hpos.y) ^ 2 < 550 ^ 2 and not (NPC.GetUnitName(u) or ""):find("broodmother_egg", 1, true) then
					adds = adds + 1
					if adds >= 3 then break end
				end
			end
		end
		if adds < 3 then active[key] = nil return end
	end
	local h = active[key]
	if not h or h.src_ent ~= npc or t < h.t0 or t > h.t_exp then
		h = {id = key, layer = "guard", sh = "zone", t = TIER_HEAVY, dt = "phys", bkb = true, cc = true, dmax = 0, precaution = true,
			r = 288, src_ent = npc, source_idx = idx, guarded = true, kidnap = true, exact_tti = false, t0 = t, t_hit = 0, label = "kidnap_range"}
		active[key] = h
	end
	if not h.sample then h.vx, h.vy, h.sx, h.sy, h.sample = 0, 0, p.x, p.y, t
	else H.escape.sample_motion(h, p, t) end
	h.sh, h.lead, h.t0 = "moving_unit", 0.34, t
	h.r = melee and 348 or 288
	h.x, h.y, h.z, h.t_exp = p.x, p.y, p.z or 0, t + 0.17
end

function H.siphon(src, idx, p, t, hit)
	active["siphon_reach:" .. idx] = nil
	local key = "drain:" .. idx
	local h = active[key]
	if not h or h.src_ent ~= src or t < h.t0 or h.t_exp < t or not h.siphon then
		h = {id = key, layer = "cast", sh = "zone", t = TIER_LETHAL, dt = "magic", bkb = false, cc = false, dmax = 1800,
			r = 650, src_ent = src, source_idx = idx, break_tether = true, siphon = true, guarded = true,
			exact_tti = false, t0 = t, t_hit = 0, label = "spirit_siphon",
			ability_name = "dark_carnival_death_prophet_spirit_siphon"}
		active[key] = h
	end
	h.x, h.y, h.z = p.x, p.y, p.z or 0
	if hit then h.tick_until = t + 0.42 end
	h.t_exp = math.max(h.tick_until or 0, t + 0.12)
end

function H.boss_drop(h, p, t)
	local key = "cog_drop:" .. h.source_idx
	local prev = h.drop_sample
	if not h.bounce_until or t > h.bounce_until or not p.z then
		active[key], h.drop_sample = nil, nil
		return
	end
	local dt = prev and t - prev.t or 0
	if prev and dt >= 0 and dt < 0.035 then return end
	local sample = {x = p.x, y = p.y, z = p.z, t = t}
	h.drop_sample = sample
	if not prev or dt <= 0 or dt > 0.25 then active[key] = nil return end
	local floor = h.floor or 0
	local height = p.z - floor
	if height < 32 or height > 2800 then active[key] = nil return end
	sample.vz, sample.dt = (p.z - prev.z) / dt, dt
	local vx, vy = (p.x - prev.x) / dt, (p.y - prev.y) / dt
	if not prev.vz or vx * vx + vy * vy > 1800 ^ 2 then active[key] = nil return end
	local g = 2 * (prev.vz - sample.vz) / (dt + prev.dt)
	if g < 500 or g > 9000 then return end
	local vz = sample.vz - g * dt * 0.5
	local left = (vz + math.sqrt(vz * vz + 2 * g * height)) / g
	if left <= 0 or left > 1.45 then return end
	active[key] = {id = key, label = "cog_bounce_landing", layer = "unit", sh = "circle", r = 232,
		x = p.x + vx * left, y = p.y + vy * left, z = floor, t0 = t, t_hit = t + left, eta = t + left, t_exp = t + math.min(0.23, left + 0.1),
		src_ent = h.src_ent, source_idx = h.source_idx, bounce = true, landing = "marker", guarded = true,
		t = TIER_LETHAL, dt = "magic", dmax = 2500, cc = true, ability_name = "dark_carnival_cogliacci_bounce_attack"}
end

function H.finale_clearance(hero, npc, idx, p, t, spell, hit)
	local key = "cog_center:" .. idx
	local h = active[key]
	if h and (h.src_ent ~= npc or t < h.t0) then active[key], h = nil, nil end
	local volley = hit and spell and true or false
	local wheel = NPC.GetAbility(npc, "dark_carnival_cogliacci_wheel_of_wonder")
	local ball = NPC.GetAbility(npc, "dark_carnival_cogliacci_bounce_attack")
	local balling = not hit and ball and (Ability.IsInAbilityPhase(ball) or Ability.IsChannelling(ball))
	if not hit and ((wheel and (Ability.IsInAbilityPhase(wheel) or Ability.IsChannelling(wheel))) or balling) then volley = true end
	if not volley then
		for i = 1, #active_list do
			local w = active_list[i]
			if (w.wheel or w.wheel_warning or w.bounce) and w.x and w.y and (not w.t_exp or t < w.t_exp) then
				local el = math.max(0, t - (w.t0 or t))
				local dx, dy = w.x + (w.vx or 0) * el - p.x, w.y + (w.vy or 0) * el - p.y
				local spent = w.wheel and w.sh == "capsule" and w.spd and w.dist and el * w.spd > w.dist
				if not spent and dx * dx + dy * dy <= 820 ^ 2 then volley = true break end
			end
		end
	end
	if not volley and (not h or t >= h.t_exp) then active[key] = nil return end
	if not h then
		h = {id = key, layer = "guard", sh = "zone", t = TIER_HEAVY, dt = "pure", bkb = true, dmax = 0, precaution = true,
			src_ent = npc, source_idx = idx, guarded = true, finale_center = true, exact_tti = false, t0 = t, t_hit = 0, label = "cog_clearance"}
		active[key] = h
	end
	if volley then
		local tail = hit and (spell == "dark_carnival_cogliacci_bounce_attack" and 3.2 or 1.15) or 0.26
		h.t_exp = math.max(h.t_exp or 0, t + tail)
	end
	h.r = NPC.IsRanged(hero) and math.min(390, math.max(235, (NPC.GetAttackRange(hero) or 400) - 125)) or 196
	if balling then
		if not h.bounce_until or t >= h.bounce_until then
			h.floor = p.z or 0
			if World and World.GetGroundZ then
				local ok_z, z = pcall(World.GetGroundZ, p.x, p.y)
				if ok_z and type(z) == "number" then h.floor = z end
			end
		end
		h.bounce_until = t + 0.9
	end
	H.boss_drop(h, p, t)
	if t < (h.bounce_until or 0) then
		h.r = math.max(h.r, 410)
		h.t_exp = math.max(h.t_exp or 0, h.bounce_until)
	end
	h.x, h.y, h.z = p.x, p.y, p.z or 0
end

function H.precaution(hero, npc, idx, p, un_s, hpos, t, npcs)
	if carriers[npc] == nil then H.elite_threat(npc) end
	if un_s == "npc_dota_dark_carnival_death_prophet" then
		H.siphon_reach(hero, npc, idx, p, hpos, t)
	elseif un_s == "npc_dota_dark_carnival_broodmother" then
		H.kidnap_reach(hero, npc, idx, p, hpos, t, npcs)
	elseif un_s == "npc_dota_boss_cogliacci" or un_s == "npc_dota_practice_cogliacci" then
		H.finale_clearance(hero, npc, idx, p, t)
	end
end

function H.infest_mod(l)
	return l:find("infest", 1, true) and not l:find("cooldown", 1, true) and not l:find("ready", 1, true)
		and not l:find("intrinsic", 1, true) and not l:find("immunity", 1, true) and not l:find("counter", 1, true)
end

function H.infest_host(u)
	local ok_m, mods = pcall(NPC.GetModifiers, u)
	if ok_m and type(mods) == "table" then
		for i = 1, #mods do
			local ok_n, n = pcall(Modifier.GetName, mods[i])
			local l = ok_n and type(n) == "string" and n:lower() or ""
			if H.infest_mod(l) and not l:find("modifier_life_stealer_infest", 1, true) then
				return true
			end
		end
	end
	return false
end

function H.infest_party(hero, t)
	local nxt = H.infest_next or 0
	if t < nxt and nxt - t <= 0.25 then return end
	local stage, boss = tostring(shared.run_stage or ""), tostring(shared.boss_active_name or "")
	local encounter = stage:find("life_stealer", 1, true) or boss:find("life_stealer", 1, true)
	local mine = H.infest_host(hero)
	local zones = H.infest_zones
	if not zones then zones = {}; H.infest_zones = zones end
	local gen = (H.infest_gen or 0) + 1
	H.infest_gen = gen
	local seen = false
	local oog = Enum.ModifierState.MODIFIER_STATE_OUT_OF_GAME
	if Heroes and Heroes.GetAll then
		for _, mate in ipairs(Heroes.GetAll() or {}) do
			if mate ~= hero and Entity.IsEntity(mate) and Entity.IsAlive(mate) and not Entity.IsDormant(mate)
				and Entity.GetTeamNum(mate) == hero_team and not NPC.IsIllusion(mate)
				and not (oog and NPC.HasState(mate, oog)) and (mine or H.infest_host(mate)) then
				local mp = Entity.GetAbsOrigin(mate)
				local id = "infest_party:" .. tostring(Entity.GetIndex(mate))
				local z = zones[id] or {id = id, layer = "cast", sh = "zone", t = TIER_LETHAL, guarded = true, infest = true, cc = true, bkb = true,
					exact_tti = false, t_hit = 0, ability_name = "dark_carnival_life_stealer_automaton_infest"}
				z.x, z.y, z.z, z.r = mp.x, mp.y, mp.z or 0, 500
				z.src_ent, z.t0, z.t_exp = mate, t, t + 0.35
				z.self_host, z.gen = mine, gen
				z.label = mine and "ls_infest_self" or "ls_infest_ally"
				z.dt, z.dmax = mine and "none" or "magic", mine and 0 or 750
				zones[id], active[id], seen = z, z, true
			end
		end
	end
	for id, z in pairs(zones) do
		if z.gen ~= gen then active[id], zones[id] = nil, nil end
	end
	H.infest_next = t + ((mine or seen or encounter) and 0.045 or 0.24)
end

function H.infest_exits(add, x, y, hull, cosines, sines)
	local zones = H.infest_zones or {}
	for i = 1, #cosines do
		local dx, dy = cosines[i], sines[i]
		local leave = 0
		for _, z in pairs(zones) do
			local rx, ry = x - z.x, y - z.y
			local r = z.r + hull + 32
			local c = rx * rx + ry * ry - r * r
			if c < 0 then
				local dot = rx * dx + ry * dy
				leave = math.max(leave, math.sqrt(dot * dot - c) - dot)
			end
		end
		if leave > 0 and leave <= 1050 then
			add(x + dx * leave, y + dy * leave, 600)
		end
	end
end

