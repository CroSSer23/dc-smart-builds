local function scan_casts_and_units(hero, t)
	if not (hero and Entity.IsEntity(hero)) then return end
	local ok_hp, hpos = pcall(Entity.GetAbsOrigin, hero)
	if not (ok_hp and hpos) then return end
	local boss=tostring(shared.boss_active_name or "").." "..tostring(shared.run_stage or "")
	local lich_room=boss:find("lich_automaton",1,true)
	local scan_range = (lich_room or boss:find("primal_beast",1,true) or boss:find("morphling",1,true) or boss:find("tidehunter",1,true)) and 3300 or 1850
	local ok_n, npcs = pcall(NPCs.InRadius, hpos, scan_range, hero_team or 2, Enum.TeamType.TEAM_ENEMY)
	if not (ok_n and type(npcs)=="table") then npcs={} end
	if #npcs > 0 then scanned_live = true end

	for i = 1, #npcs do
		local npc = npcs[i]
		if npc and Entity.IsEntity(npc) and Entity.IsAlive(npc) and not Entity.IsDormant(npc) then
			local idx = Entity.GetIndex(npc)
			local moving=moving_ents[idx]
			if not moving or moving.ent~=npc then
				if moving then moving_ents[idx],active["unit:"..idx]=nil,nil end
				local _, sp = match_moving_spec(npc)
				if sp then register_moving_ent(npc)
				elseif lich_room and H.lich_shield(npc) then register_moving_ent(npc,true) end
			end
			local ok_p, np = pcall(Entity.GetAbsOrigin, npc)
			if ok_p and np then
				local cast_hit = false
				local un_s = safe_uname(npc)
				H.elite_fire(npc,idx,np,t)
				local wounds
				if un_s=="npc_dota_tidehunter_automaton" then H.tide_slide(npc,idx,np,t,false)
				elseif un_s=="npc_dota_dark_carnival_undead_tusk" or un_s=="npc_dota_undead_tusk" then
					H.tusk_windup(npc,idx,np,t)
				end
				if un_s=="npc_dota_morphling_automaton" and NPC.HasModifier(npc,"modifier_dark_carnival_morphling_automaton_freezing_field") then
					cast_hit=H.morph_field(npc,idx,np,t)
				end
				if un_s=="npc_dota_life_stealer_automaton" and not is_ally_npc(npc) then
					H.swipe_reach(hero,npc,idx,np,hpos,t)
				end
				H.precaution(hero, npc, idx, np, un_s, hpos, t, npcs)
				local slots = slot_abilities(npc, t)
				for si = 1, #slots do
					local ok_a, ab = pcall(NPC.GetAbilityByIndex, npc, slots[si])
					if ok_a and ab and Entity.IsAbility(ab) then
						local ok_ph, in_ph = pcall(Ability.IsInAbilityPhase, ab)
						local ok_ch, in_ch = pcall(Ability.IsChannelling, ab)
						if (ok_ph and in_ph) or (ok_ch and in_ch) then
							local ok_an, anm = pcall(Ability.GetName, ab)
							if ok_an and anm==H.wounds then wounds=true end
							local kv = ok_an and cast_spec(anm, ab)
							if kv and register_cast_hazard(npc, idx, np, anm, kv, ok_ch and in_ch, t) then
								cast_hit = true
								break
							end
						end
					end
				end

				if un_s=="npc_dota_life_stealer_automaton" and not is_ally_npc(npc) then
					H.escape.leap(H,active,npc,idx,np,t,wounds)
				end
				if un_s=="npc_dota_giant_melee_clown" and not is_ally_npc(npc) then H.giant_ready(hero,npc,idx,np,hpos,t,cast_hit) end
				if un_s=="npc_dota_giga_melee_clown" and not is_ally_npc(npc) then H.clown_ready(hero,npc,idx,np,hpos,t,cast_hit) end
				if un_s=="npc_dota_sven_automaton" and not is_ally_npc(npc) then H.sven_ready(hero,npc,idx,np,hpos,t,cast_hit) end
				if not cast_hit and (un_s=="npc_dota_dark_carnival_stun_frog" or un_s=="npc_dota_dark_carnival_frog_shaman") then H.clear_tendrils(idx) end
				if not cast_hit and un_s=="npc_dota_dark_carnival_whoopie_clown" then
					local cid="cast:"..tostring(idx)
					if active[cid] and active[cid].whoopie then active[cid]=nil end
				end
				if not cast_hit and un_s == "npc_dota_ranged_clown_flamethrower" then
					if NPC.IsChannellingAbility(npc) then H.flame_lane(npc, idx, np, t, true) else active["flame:" .. idx] = nil end
				end
				if un_s == "npc_dota_pie_catapult" then
					pie_catapult_seen_t = t
				elseif cast_hit and un_s == "npc_dota_dark_carnival_undead_ogre_seal" and active["cast:"..idx]
					and active["cast:"..idx].ability_name=="dark_carnival_undead_ogre_seal_flop" then
					H.track_flop(npc,idx,np,t,true)
				elseif not cast_hit and un_s == "npc_dota_dark_carnival_undead_ogre_seal" then
					local flopping = false
					local recent_c = cast_seen[tostring(idx) .. ":dark_carnival_undead_ogre_seal_flop"]
					if recent_c and (t - recent_c) <= 2.4 and ((np.z or 0) > hero_z + 28 or (t - recent_c) <= 1.35) then
						flopping = true
					else
						local ok_ms, mods = pcall(NPC.GetModifiers, npc)
						if ok_ms and mods then
							for mi = 1, #mods do
								local ok_mn, mn = pcall(Modifier.GetName, mods[mi])
								if ok_mn and type(mn) == "string" and mn:lower():find("flop", 1, true) then
									flopping = true
									break
								end
							end
						end
					end
					if flopping then
						local fx, fy = ent_forward(npc)
						local id = "cast:" .. tostring(idx)
						active[id] = {
							id = id, layer = "cast", sh = "capsule",
							t = TIER_LETHAL, dt = "phys", bkb = false, cc = true,
							dmax = 1200,
							x = np.x, y = np.y, z = np.z or 0,
							ux = fx, uy = fy,
							dist = 560, w = 360, spd = 550,
							src_ent = npc,
							exact_tti = false,
							t0 = t, t_hit = t + 0.35, t_exp = t + 0.40,
							label = "ogre_seal_flop", ability_name="dark_carnival_undead_ogre_seal_flop", source_idx=idx,
						}
						H.track_flop(npc,idx,np,t,false)
					else
						H.flop_ready(npc,idx,np,hpos,t)
					end
				elseif un_s == "npc_dota_dark_carnival_morphling_mars_soldier" then

					local fx, fy = ent_forward(npc)
					local id = "mars:" .. tostring(idx)
					local prev = active[id]
					active[id] = {
						id = id, layer = "cast", sh = "capsule",
						t = TIER_LETHAL, dt = "magic", bkb = false, cc = true,
						dmax = 800,
						x = np.x, y = np.y, z = np.z or 0,
						ux = fx, uy = fy,
						dist = 2700, w = 130, spd = 1400,
						src_ent = npc,
						exact_tti = false,
						t0 = prev and prev.t0 or t, t_hit = (prev and prev.t0 or t) + 1.25, t_exp = t + 0.35,
						label = "mars_soldier_spear", ability_name="dark_carnival_morphling_automaton_mars_soldier_spear", source_idx=idx,
					}
				elseif un_s=="npc_dota_dark_carnival_gaoler" and not cast_hit then
					local id="cast:"..idx
					if NPC.IsChannellingAbility(npc) and NPC.GetAbility(npc,"dark_carnival_gaoler_shock") then
						H.escape.shock(active,npc,idx,np,t,true)
					elseif active[id] and active[id].gaoler then
						active[id]=nil
					end
				elseif un_s=="npc_dota_dark_carnival_bubble_frog" then
					if not cast_hit then
						if NPC.IsChannellingAbility(npc) then H.bubble_lane(npc,idx,np,t,true)
						else active["bubble_lane:"..idx]=nil end
					end
				elseif un_s=="npc_dota_jester_archer" then
					if not cast_hit then
						if NPC.IsChannellingAbility(npc) then H.archer_lane(npc,idx,np,t,true)
						else active["archer:"..idx]=nil end
					end
				elseif un_s == "npc_dota_creature_primal_beast" then
					H.onslaught(npc,idx,np,t)
					H.escape.trample(active,npc,idx,np,t,false)
					local grab=active["grab:"..idx]
					if not (cast_hit and grab and grab.t0==t) then
						local observed=grab and grab.src_ent==npc and grab.slam_at and t>=grab.slam_at
							and t-grab.slam_at<=0.91 and NPC.IsChannellingAbility(npc)
						H.escape.pulverize(active,npc,idx,np,t,observed)
					end
				end

				local boss_nm = shared.boss_active_name
				if boss_nm and boss_nm:find("life_stealer", 1, true) then
					local ok_im, imods = pcall(NPC.GetModifiers, npc)
					if ok_im and imods then
						for mi = 1, #imods do
							local m = imods[mi]
							local ok_mn, mn = pcall(Modifier.GetName, m)
							if ok_mn and type(mn) == "string" then
								local lmn = mn:lower()
								if lmn:find("infest", 1, true) and not lmn:find("cooldown", 1, true) then
									local ok_dt, die_t = pcall(Modifier.GetDieTime, m)
									local has_die = ok_dt and type(die_t) == "number" and die_t > t and die_t < t + 6.0
									local id = "infest:" .. tostring(idx)
									active[id] = {
										id = id, layer = "cast", sh = "circle",
										t = TIER_LETHAL, dt = "magic", bkb = true, cc = true,
										dmax = 750,
										x = np.x, y = np.y, z = np.z or 0,
										r = 465, src_ent = npc,
										exact_tti = has_die and (die_t - t) >= 0.85,
										t0 = t, t_hit = has_die and die_t or (t + 1.2), t_exp = t + 0.35,
										label = "ls_infest", ability_name="dark_carnival_life_stealer_automaton_infest",
									}
									break
								end
							end
						end
					end
				end
			end
		end
	end

	local boss_nm_a = shared.boss_active_name
	H.infest_party(hero, t)
	if boss_nm_a and boss_nm_a:find("life_stealer", 1, true) and Heroes and Heroes.InRadius then
		local ok_ah, ahs = pcall(Heroes.InRadius, hpos, 1600, hero_team or 2, Enum.TeamType.TEAM_FRIEND, true, true)
		if ok_ah and type(ahs) == "table" then
			for ai = 1, #ahs do
				local ah = ahs[ai]
				if ah and ah ~= hero and Entity.IsEntity(ah) and Entity.IsAlive(ah) and not Entity.IsDormant(ah) then
					local ok_im, imods = pcall(NPC.GetModifiers, ah)
					if ok_im and imods then
						for mi = 1, #imods do
							local m = imods[mi]
							local ok_mn, mn = pcall(Modifier.GetName, m)
							if ok_mn and type(mn) == "string" then
								local lmn = mn:lower()
								if lmn:find("infest", 1, true) and not lmn:find("cooldown", 1, true) then
									local ok_ap, ap = pcall(Entity.GetAbsOrigin, ah)
									if ok_ap and ap then
										local ok_dt, die_t = pcall(Modifier.GetDieTime, m)
										local has_die = ok_dt and type(die_t) == "number" and die_t > t and die_t < t + 6.0
										local id = "infest:" .. tostring(Entity.GetIndex(ah))
										active[id] = {
											id = id, layer = "cast", sh = "circle",
											t = TIER_LETHAL, dt = "magic", bkb = true, cc = true,
											dmax = 750,
											x = ap.x, y = ap.y, z = ap.z or 0,
											r = 465, src_ent = ah,
											exact_tti = has_die and (die_t - t) >= 0.85,
											t0 = t, t_hit = has_die and die_t or (t + 1.2), t_exp = t + 0.35,
											label = "ls_infest", ability_name="dark_carnival_life_stealer_automaton_infest_ally",
										}
									end
									break
								end
							end
						end
					end
				end
			end
		end
	end

	if NPC.GetModifiers then
		local ok_hm, hmods = pcall(NPC.GetModifiers, hero)
		if ok_hm and hmods then
			for mi = 1, #hmods do
				local m = hmods[mi]
				local ok_mn, mn = pcall(Modifier.GetName, m)
				if ok_mn and type(mn) == "string" then
					local lmn = mn:lower()
					if lmn:find("impending_gaze",1,true) and not lmn:find("cooldown",1,true) and not lmn:find("pull",1,true) then
						local ok_gc, gcaster = pcall(Modifier.GetCaster, m)
						local timed, expiry = pcall(Modifier.GetDieTime, m)
						if ok_gc and safe_uname(gcaster) == "npc_dota_lich_automaton" and timed and type(expiry) == "number"
							and expiry > t and expiry <= t + 4.1 and (not H.gaze_at or t > H.gaze_at + 2.1 or math.abs(expiry - H.gaze_at) < 0.42) then
							H.gaze_at, H.gaze_source = expiry, gcaster
						end
					end
					local siphon = lmn:find("spirit_siphon",1,true) and not lmn:find("cooldown",1,true)
					if not siphon and Modifier.GetAbility and not lmn:find("cooldown",1,true)
						and (lmn:find("siphon",1,true) or lmn:find("death_prophet",1,true)) then
						local ok,ab=pcall(Modifier.GetAbility,m)
						if ok and ab then
							local named,name=pcall(Ability.GetName,ab)
							siphon=named and name=="dark_carnival_death_prophet_spirit_siphon"
						end
					end
					if siphon or (lmn:find("life_drain", 1, true) and not lmn:find("cooldown", 1, true)) then
						local caster = nil
						if Modifier.GetCaster then
							local ok_c, c = pcall(Modifier.GetCaster, m)
							if ok_c and c and Entity.IsEntity(c) then caster = c end
						end
						if not (caster and is_ally_npc(caster)) then
							local src = caster
							if siphon and safe_uname(src) ~= "npc_dota_dark_carnival_death_prophet" then
								src = nil
								if lmn:find("dark_carnival",1,true) and not caster then
									local best = 700^2
									for _,n in ipairs(npcs) do
										if safe_uname(n)=="npc_dota_dark_carnival_death_prophet" and Entity.IsAlive(n) and not is_ally_npc(n) then
											local np=Entity.GetAbsOrigin(n)
											local d2=(np.x-hpos.x)^2+(np.y-hpos.y)^2
											if d2<best then best,src=d2,n end
										end
									end
								end
							elseif not siphon and not (src and Entity.IsEntity(src) and Entity.IsAlive(src)) then
								for i = 1, #npcs do
									local un_n = safe_uname(npcs[i])
									if un_n == "npc_dota_pugna_automaton" or un_n == "npc_dota_dark_carnival_pugna_automaton" then src = npcs[i]; break end
								end
							end
							if src and Entity.IsEntity(src) and Entity.IsAlive(src) then
								local ok_sp, sp = pcall(Entity.GetAbsOrigin, src)
								if ok_sp and sp then
									local s_idx = Entity.GetIndex(src)
									if siphon then
										H.siphon(src, s_idx, sp, t, false)
									elseif H.can_interrupt_drain and H.can_interrupt_drain(hero, src, t) then
										active["drain:" .. tostring(s_idx)] = nil
									else
										local is_ward = (safe_uname(src) == "npc_dota_pugna_nether_ward")
										local id = "drain:" .. tostring(s_idx)
										active[id] = {
											id = id, layer = "cast", sh = "zone",
											t = TIER_LETHAL, dt = "magic", bkb = false, cc = false,
											dmax = 1800,
											x = sp.x, y = sp.y, z = sp.z or 0,
											r = is_ward and 1260 or 1460,
											src_ent = src, break_tether = true,
											exact_tti = false,
											t0 = t, t_hit = 0, t_exp = t + 0.35,
											label = "pugna_life_drain",
											ability_name = "dark_carnival_pugna_automaton_life_drain",
										}
									end
								end
							end
						end
					end
				end
			end
		end
	end
	if t >= next_prune_t then
		next_prune_t = t + 1.5
		for ck, ts in pairs(cast_seen) do
			if t - ts > 8.0 then cast_seen[ck] = nil end
		end
	end
end

