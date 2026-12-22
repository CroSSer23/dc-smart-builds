local function rope_setup(hero, pos, is_ready)
	if (is_ready or NPC.HasModifier(hero, ROPE_READY)) and (ui.ported_extra ~= nil and not ui.ported_extra:Get() or sready.rope_hold(hero, pos)) then
		if rope.logic and not rope_pad_offset then
			rope_pad_offset = pos - rope.logic
		end
		if not rope.ready_logged then
			rope.ready_logged = true
			log("rope ready at", string.format("%.0f,%.0f", pos.x, pos.y))
		end
		set_task("sideshow", "balance act: ready")
		return true
	end
	if not rope.surveyed and ui.debug:Get() then
		rope.surveyed = true
		local count, near = {}, {}
		for _, e in ipairs(fight.entities()) do
			local class = Entity.GetClassName(e) or "?"
			local o = Entity.GetAbsOrigin(e)
			local d = (o - pos):Length2D()
			if d < 3000 then
				count[class] = (count[class] or 0) + 1
				if not near[class] or d < near[class].d then near[class] = {d = d, p = o} end
			end
		end
		for class, n in pairs(count) do
			log("rope survey", class, n, string.format("nearest %.0f,%.0f", near[class].p.x, near[class].p.y))
		end
	end
	local room_o = sready.find_room_origin(hero, "rope")
	if room_o then sready.rope_dir(hero, pos) end
	local entry_anchor = room_o and sready.rope_pt(room_o, {-3520, 0, 0}, pos.z) or nil
	local anchor = entry_anchor or (rope.logic and rope_pad_offset and (rope.logic + rope_pad_offset)) or nil
	if sready.rope_mount(hero) then return true end
	if sready.step(hero, "balance act", anchor, {rope = true, strict = true, quad_ok = true}) then return true end
	if sready.advance_into_room(hero, "balance act", {rope = true, fallback_pos = anchor}) then return true end
	set_task("sideshow", "balance act")
	return true
end

function selfplay.OnLinearProjectileCreate(data)
	if not run._ui_en or not run._in_mode_v then return end
	local enc = run.encounter or ""
	if not enc:find("^bonus_") or enc == "bonus_player_battle" then return end
	local name = (data and (data.fullName or data.name) or ""):lower()
	if side_is_reward_fx(name) or name:find("wind", 1, true) or name:find("confetti", 1, true)
		or name:find("balloon", 1, true) or name:find("firework", 1, true) or name:find("gold", 1, true)
		or name:find("bag", 1, true) or name:find("xp", 1, true) or name:find("drop", 1, true)
		or name:find("unicycle", 1, true) then
		return
	end
	local o, v = data.origin, data.velocity
	if not o or not v then return end
	local speed = math.sqrt(v.x * v.x + v.y * v.y)
	if speed < 50 then return end
	local distance = (data.distance and data.distance > 0) and data.distance or 3000
	local entry = {x = o.x, y = o.y, vx = v.x, vy = v.y, t = now(), life = distance / speed}
	side.projs[data.handle or (#side.projs + 1)] = entry
end

function selfplay.OnLinearProjectileDestroy(data)
	if data and data.handle then
		side.projs[data.handle] = nil
	end
end

function side.detect_kind(hero)
	local enc = (run.encounter or ""):lower()
	if enc:find("cannon", 1, true) then return "cannon" end
	if enc:find("unicycle", 1, true) or enc:find("motorcycle", 1, true) or enc:find("motorbike", 1, true)
		or enc:find("bike", 1, true) or enc:find("race", 1, true) or enc:find("derby", 1, true) then
		return "unicycle"
	end
	if enc:find("globe", 1, true) or enc:find("balloon", 1, true)
		or (enc:find("ball", 1, true) and not enc:find("cannon", 1, true) and not enc:find("ball_park", 1, true)) then
		return "globe"
	end
	if enc:find("tight_rope", 1, true) or enc:find("rope", 1, true) then return "rope" end
	if enc:find("mystery", 1, true) or enc:find("shuffle", 1, true) then return "mystery" end
	if enc == "bonus_player_battle" or enc:find("brawl", 1, true) or enc:find("player_battle", 1, true) then
		return "brawl"
	end
	if NPC.GetAbility(hero, "dark_carnival_hero_cannonball_fire")
		or side.find_ability_matching(hero, {"cannonball_fire", "cannon_fire"}) then
		return "cannon"
	end
	if NPC.GetAbility(hero, "dark_carnival_mystery_box_open")
		or NPC.HasModifier(hero, "modifier_dark_carnival_mystery_box_in_box") then
		return "mystery"
	end
	if NPC.GetAbility(hero, "dark_carnival_rolling_globe_mad_dash") then
		return "globe"
	end
	if NPC.GetAbility(hero, "unicycle_race_speed_boost") or NPC.GetAbility(hero, "unicycle_race_slow_down")
		or NPC.GetAbility(hero, "unicycle_race_bananas") or NPC.GetAbility(hero, "unicycle_race_summon_unicycle")
		or side.find_ability_matching(hero, {"unicycle_race", "motorcycle_race", "bike_boost"}) then
		return "unicycle"
	end
	local hmods = side.all_mods_str(hero)
	if hmods:find("tight_rope", 1, true) then return "rope" end
	if hmods:find("rolling_globe", 1, true) or hmods:find("globetrot", 1, true) then return "globe" end
	if side.has_unicycle_race_mod(hero, false) then
		return "unicycle"
	end
	if enc:find("^bonus_") or enc:find("^sideshow_") or enc:find("^minigame_") then
		return "other"
	end
	return nil
end

local function sideshow_dump(hero, kind)
	local t = now()
	if side.dump_force then side.dump_force = false elseif t < (side.dump_next or 0) then return end
	side.dump_next = t + 5.0
	local pos = Entity.GetAbsOrigin(hero)
	local round_txt, phase_txt = "?", "?"
	if run.gamemode and Entities.Contains(run.gamemode) then
		local rn = Entity.GetField(run.gamemode, "m_nCurrentRoundNumber")
		if type(rn) == "number" then round_txt = tostring(rn) end
		local left = Entity.GetField(run.gamemode, "m_nPhaseTimeLeft")
		if type(left) == "number" then phase_txt = tostring(left) end
	end
	Log.Write(string.format("[dump] %s enc=%s round=%s phase=%s pos=(%.0f,%.0f,%.0f)", tostring(kind), tostring(run.encounter), round_txt, phase_txt, pos.x, pos.y, pos.z or 0))
	local hmods = {}
	for _, m in ipairs(NPC.GetModifiers(hero) or {}) do
		local ok_mn, mn = pcall(Modifier.GetName, m)
		mn = ok_mn and mn and tostring(mn) or ""
		if mn ~= "" then hmods[#hmods + 1] = mn end
	end
	Log.Write("[dump] hero mods=" .. (#hmods > 0 and table.concat(hmods, ",") or "(none)"))
	local entries = {}
	for _, e in ipairs(fight.entities()) do
		if e ~= hero then
			local ok_cn, cn = pcall(Entity.GetClassName, e)
			cn = ok_cn and cn and tostring(cn) or "?"
			local skip_cls = cn == "C_DOTAWearableItem" or cn == "C_DOTA_MapTree" or cn == "C_EnvDeferredLightClientOnly"
				or cn:sub(1, 15) == "C_DOTA_Ability_" or cn:sub(1, 14) == "CDOTA_Ability_"
				or cn:sub(1, 12) == "C_DOTA_Item_" or cn:sub(1, 11) == "CDOTA_Item_"
			if not skip_cls then
				local ok_o, o = pcall(Entity.GetAbsOrigin, e)
				if ok_o and o then
					local d = (o - pos):Length2D()
					if d <= 4600 then
						local un = ""
						if Entity.GetUnitName then
							local ok_n, u = pcall(Entity.GetUnitName, e)
							un = (ok_n and type(u) == "string") and u or ""
						elseif Entity.IsNPC and Entity.IsNPC(e) then
							local ok_n, u = pcall(NPC.GetUnitName, e)
							un = (ok_n and type(u) == "string") and u or ""
						end
						local dn = ""
						if Entity.GetUnitDesignerName then
							local ok_d, dd = pcall(Entity.GetUnitDesignerName, e)
							dn = (ok_d and type(dd) == "string") and dd or ""
						end
						local mdl = plates.prop_model(e) or ""
						local mods = ""
						if Entity.IsNPC and Entity.IsNPC(e) then
							local ok_ms, ms = pcall(NPC.GetModifiers, e)
							if ok_ms and ms then
								local mout = {}
								for _, m in ipairs(ms) do
									local ok_mn, mn = pcall(Modifier.GetName, m)
									mn = ok_mn and mn and tostring(mn) or ""
									if mn ~= "" then mout[#mout + 1] = mn end
								end
								mods = table.concat(mout, ",")
							end
						end
						local line = string.format("%s d=%.0f pos=(%.0f,%.0f,%.0f) unit=%s des=%s model=%s mods=%s",
							cn, d, o.x, o.y, o.z or 0, un:sub(1, 64), dn:sub(1, 48), mdl:sub(1, 90), mods:sub(1, 220))
						entries[#entries + 1] = {d = d, s = line}
					end
				end
			end
		end
	end
	table.sort(entries, function(a, b) return a.d < b.d end)
	local maxn = 60
	for i = 1, math.min(#entries, maxn) do
		Log.Write(string.format("[dump] %d. %s", i, entries[i].s))
	end
	if #entries > maxn then Log.Write(string.format("[dump] ... and %d more entities (truncated)", #entries - maxn)) end
	Log.Write(string.format("[dump] end of %s survey", tostring(kind)))
end

