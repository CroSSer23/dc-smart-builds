function side.is_hazard_str(s)
	if not s or s == "" then return false end
	local m = side._hz_memo
	if not m or side._hz_n > 4096 then m = {}; side._hz_memo = m; side._hz_n = 0 end
	local v = m[s]
	if v == nil then
		v = side._is_hazard_raw(s)
		m[s] = v
		side._hz_n = side._hz_n + 1
	end
	return v
end

function side._is_hazard_raw(s)
	if s:find("rolling_globe_drop", 1, true) or s:find("globe_drop", 1, true)
		or s:find("coin", 1, true) or s:find("tome", 1, true) or s:find("life_pickup", 1, true)
		or s:find("gold_bag", 1, true) or s:find("bag_of_gold", 1, true) or s:find("xp_pickup", 1, true)
		or s:find("reward", 1, true) or s:find("prize", 1, true) or s:find("shield", 1, true)
		or s:find("boost", 1, true) or s:find("speed_pad", 1, true) or s:find("checkpoint", 1, true) then
		return false
	end
	return s:find("banana", 1, true) ~= nil or s:find("peel", 1, true) ~= nil
		or s:find("slip", 1, true) ~= nil or s:find("trip_", 1, true) ~= nil
		or s:find("bomb", 1, true) ~= nil
		or s:find("barrel", 1, true) ~= nil or s:find("cone", 1, true) ~= nil
		or s:find("spike", 1, true) ~= nil or s:find("mine", 1, true) ~= nil
		or s:find("trap", 1, true) ~= nil or s:find("hazard", 1, true) ~= nil
		or s:find("pie_splat", 1, true) ~= nil or s:find("pie_", 1, true) ~= nil
		or s:find("oil", 1, true) ~= nil or s:find("slime", 1, true) ~= nil
		or s:find("puddle", 1, true) ~= nil or s:find("saw", 1, true) ~= nil
		or s:find("wheel", 1, true) ~= nil or s:find("meteor", 1, true) ~= nil
		or s:find("anvil", 1, true) ~= nil or s:find("obstacle", 1, true) ~= nil
		or s:find("danger", 1, true) ~= nil or s:find("warning", 1, true) ~= nil
		or s:find("explod", 1, true) ~= nil or s:find("fire_", 1, true) ~= nil
		or s:find("lava", 1, true) ~= nil or s:find("poison", 1, true) ~= nil
		or s:find("laser", 1, true) ~= nil or s:find("stun", 1, true) ~= nil
		or s:find("boulder", 1, true) ~= nil or s:find("rock_", 1, true) ~= nil
		or s:find("dummy_block", 1, true) ~= nil or s:find("barricade", 1, true) ~= nil
		or s:find("bumper", 1, true) ~= nil or s:find("hay_bale", 1, true) ~= nil
		or s:find("mud", 1, true) ~= nil or s:find("red_ring", 1, true) ~= nil
		or s:find("whoopee", 1, true) ~= nil or s:find("skull", 1, true) ~= nil
		or s:find("curse", 1, true) ~= nil
end

function side.reward_value(s)
	if not s or s == "" then return 0 end
	local m = side._rv_memo
	if not m or side._rv_n > 4096 then m = {}; side._rv_memo = m; side._rv_n = 0 end
	local v = m[s]
	if v == nil then
		v = side._reward_raw(s)
		m[s] = v
		side._rv_n = side._rv_n + 1
	end
	return v
end

function side._reward_raw(s)
	if side.is_hazard_str(s) then return 0 end
	if s:find("life", 1, true) or s:find("aegis", 1, true) or s:find("heart", 1, true) then return 165 end
	if s:find("tome", 1, true) or s:find("attribute", 1, true) or s:find("book", 1, true) then return 125 end
	if s:find("jackpot", 1, true) or s:find("chest", 1, true) or s:find("big_coin", 1, true) or s:find("mega", 1, true) or s:find("treasure", 1, true) or s:find("cheese", 1, true) then return 105 end
	if s:find("gold_bag", 1, true) or s:find("bag_of_gold", 1, true) or s:find("big_gold", 1, true) then return 95 end
	if s:find("rolling_globe_drop", 1, true) or s:find("globe_drop", 1, true) then return 72 end
	if s:find("gold", 1, true) or s:find("star", 1, true) or s:find("gem", 1, true) or s:find("ticket", 1, true) or s:find("crown", 1, true) or s:find("trophy", 1, true) or s:find("cog", 1, true) then return 62 end
	if s:find("xp_pickup", 1, true) or s:find("_xp", 1, true) or s:find("xp_", 1, true) or s:find("wisdom", 1, true) or s:find("rune", 1, true) then return 55 end
	if s:find("boost", 1, true) or s:find("turbo", 1, true) or s:find("speed_pad", 1, true) or s:find("magnet", 1, true) or s:find("shield_pick", 1, true) then return 46 end
	if s:find("coin", 1, true) or s:find("ring", 1, true) or s:find("pickup", 1, true) or s:find("candy", 1, true) or s:find("prize", 1, true) or s:find("reward", 1, true) or s:find("loot", 1, true) or s:find("gift", 1, true) or s:find("present", 1, true) or s:find("bag", 1, true) or s:find("_drop", 1, true) or s:find("checkpoint", 1, true) then return 42 end
	return 0
end

local function side_add_reward(rewards, o, val, tag)
	if not o or val <= 0 then return end
	for _, r in ipairs(rewards) do
		local dx, dy = r.pos.x - o.x, r.pos.y - o.y
		if dx * dx + dy * dy <= 65 * 65 then
			if val > r.val then r.val, r.tag, r.pos = val, tag, o end
			return
		end
	end
	rewards[#rewards + 1] = {pos = o, val = val, tag = tag}
end

function side.scan_pickups_and_hazards(hero, pos, max_r)
	local t = now()
	local sc = side.scan_cache
	if sc and (t - sc.t) < 0.12 and (pos.x - sc.px) ^ 2 + (pos.y - sc.py) ^ 2 < 70 * 70
		and sc.enc == (run.encounter or "") and sc.max_r == max_r then
		local rw2, hz2 = {}, {}
		for i = 1, #sc.rewards do rw2[i] = sc.rewards[i] end
		for i = 1, #sc.hazards do hz2[i] = sc.hazards[i] end
		return rw2, hz2
	end
	side.prune_fx(t)
	local rewards, hazards = {}, {}
	local team = Entity.GetTeamNum(hero)
	local enc = (run.encounter or ""):lower()
	local is_globe_enc = enc:find("globe", 1, true) ~= nil or enc:find("ball", 1, true) ~= nil
	for _, npc in ipairs(fight.world()) do
		if npc ~= hero and Entities.Contains(npc) and not NPC.IsHero(npc) and not Entity.IsDormant(npc) then
			local o = Entity.GetAbsOrigin(npc)
			if o and (o - pos):Length2D() <= max_r and math.abs((o.z or pos.z) - pos.z) <= 450 then
				local un = (NPC.GetUnitName(npc) or ""):lower()
				local ms = side.all_mods_str(npc)
				local mdl = ""
				if Entity.GetModelName then
					local ok_m, m_res = pcall(Entity.GetModelName, npc)
					if ok_m and type(m_res) == "string" then mdl = m_res:lower() end
				end
				local both = un .. " " .. ms .. " " .. mdl
				local skip_npc = un:find("shopkeeper", 1, true) or un:find("event_npc", 1, true)
					or un:find("ringmaster_box", 1, true) or un:find("press_button", 1, true)
					or un:find("airlock", 1, true) or un:find("crowd", 1, true) or un:find("audience", 1, true)
				local is_mount_unit = un:find("unicycle", 1, true) or un:find("cannon", 1, true)
					or un:find("balloon", 1, true)
					or ((un:find("globe", 1, true) or un:find("sphere", 1, true) or un:find("ball", 1, true))
						and not un:find("drop", 1, true) and not un:find("pickup", 1, true) and not un:find("bomb", 1, true))
				local foe = Entity.IsAlive(npc) and Entity.GetTeamNum(npc) ~= team and un ~= "npc_dota_thinker"
					and not un:find("drop", 1, true) and not un:find("pickup", 1, true)
				local rv = (not skip_npc and not is_mount_unit and not (foe and spot.is_boss_unit(un, npc)))
					and side.reward_value(foe and (un .. " " .. mdl) or both) or 0
				if rv > 0 then
					side_add_reward(rewards, o, rv, un ~= "" and un or "npc_rw")
				elseif side.is_hazard_str(both) and not is_mount_unit then
					local vx, vy = 0, 0
					if Entity.IsAlive(npc) then
						local _, _, mvx, mvy = fight.motion(npc)
						vx, vy = mvx or 0, mvy or 0
					end
					hazards[#hazards + 1] = {pos = o, vx = vx, vy = vy, r = both:find("bomb", 1, true) and 205 or 150, tag = un}
				elseif not is_globe_enc and Entity.IsAlive(npc) and Entity.GetTeamNum(npc) ~= team
					and un ~= "npc_dota_thinker" and not skip_npc and not is_mount_unit
					and not un:find("drop", 1, true) and not un:find("pickup", 1, true) then
					local st_inv = Enum.ModifierState and Enum.ModifierState.MODIFIER_STATE_INVULNERABLE
					local st_uns = Enum.ModifierState and Enum.ModifierState.MODIFIER_STATE_UNSELECTABLE
					local invuln = st_inv ~= nil and NPC.HasState(npc, st_inv)
					local unsel = st_uns ~= nil and NPC.HasState(npc, st_uns)
					if not (invuln and unsel) then
						local _, _, mvx, mvy = fight.motion(npc)
						hazards[#hazards + 1] = {pos = o, vx = mvx or 0, vy = mvy or 0, r = 150, tag = un}
					end
				end
			end
		end
	end
	if t >= (side.next_ent_scan or 0) then
		side.next_ent_scan = t + 0.25
		local plist, props, hprops, mcounts, hmcounts = {}, {}, {}, {}, {}
		local ckind = side._cls_kind
		if not ckind then ckind = {}; side._cls_kind = ckind end
		local pkind = side._prop_kind
		if not pkind or side._prop_kind_n > 4096 then pkind = {}; side._prop_kind = pkind; side._prop_kind_n = 0 end
		for _, e in ipairs(fight.entities()) do
			local cn = Entities.Contains(e) and Entity.GetClassName(e) or ""
			local ck = ckind[cn]
			if ck == nil then
				local lcn = cn:lower()
				if cn == "CDOTA_DarkCarnival_Pickup" or cn == "C_DOTA_DarkCarnival_Pickup"
					or cn == "CDOTA_Item_Physical" or cn == "C_DOTA_Item_Physical"
					or cn == "CDOTA_Item_Rune" or cn == "C_DOTA_Item_Rune"
					or lcn:find("pickup", 1, true) or lcn:find("goldbag", 1, true)
					or lcn:find("globedrop", 1, true) or lcn:find("treasure", 1, true)
					or lcn:find("banana", 1, true) or lcn:find("hazard", 1, true) then
					ck = 1
				elseif cn == "CDynamicProp" or cn == "C_DynamicProp" or cn == "CBaseModelEntity" or cn == "C_BaseModelEntity" then
					ck = 2
				else
					ck = 0
				end
				ckind[cn] = ck
			end
			if ck == 1 then
				plist[#plist + 1] = e
			elseif ck == 2 and Entity.GetModelName and not Entity.IsDormant(e) then
				local ok_m, mn = pcall(Entity.GetModelName, e)
				if ok_m and type(mn) == "string" and mn ~= "" then
					local lmn = mn:lower()
					local kind = pkind[lmn]
					if kind == nil then
						local is_bg = lmn:find("tree", 1, true) or lmn:find("wall", 1, true)
							or lmn:find("banner", 1, true) or lmn:find("lamp", 1, true)
							or lmn:find("tent", 1, true) or lmn:find("fence", 1, true)
							or lmn:find("bridge", 1, true) or lmn:find("floor", 1, true)
							or lmn:find("gear", 1, true) or lmn:find("arrow", 1, true)
							or lmn:find("crowd", 1, true) or lmn:find("arch", 1, true)
						if not is_bg and (lmn:find("banana", 1, true) or lmn:find("peel", 1, true)
							or lmn:find("bomb", 1, true) or lmn:find("cone", 1, true)
							or lmn:find("whoopee", 1, true) or lmn:find("oil", 1, true)
							or lmn:find("puddle", 1, true) or lmn:find("spike", 1, true)
							or lmn:find("mine", 1, true) or lmn:find("hay_bale", 1, true)
							or lmn:find("pie_splat", 1, true) or lmn:find("barricade", 1, true)) then
							kind = 1
						elseif not is_bg and not lmn:find("wheel", 1, true) and side.reward_value(lmn) > 0 then
							kind = 2
						else
							kind = 0
						end
						pkind[lmn] = kind
						side._prop_kind_n = side._prop_kind_n + 1
					end
					if kind == 1 then
						hmcounts[lmn] = (hmcounts[lmn] or 0) + 1
						hprops[#hprops + 1] = {e = e, m = lmn}
					elseif kind == 2 then
						mcounts[lmn] = (mcounts[lmn] or 0) + 1
						props[#props + 1] = {e = e, m = lmn}
					end
				end
			end
		end
		local filtered_props, filtered_hprops = {}, {}
		for _, pr in ipairs(props) do
			if (mcounts[pr.m] or 0) <= 14 then filtered_props[#filtered_props + 1] = pr end
		end
		for _, hp in ipairs(hprops) do
			if (hmcounts[hp.m] or 0) <= 60 then filtered_hprops[#filtered_hprops + 1] = hp end
		end
		side.pick_ents = plist
		side.prop_ents = filtered_props
		side.haz_props = filtered_hprops
	end
	for _, pe in ipairs(side.pick_ents or {}) do
		if Entities.Contains(pe) and not Entity.IsDormant(pe) then
			local o = Entity.GetAbsOrigin(pe)
			if o and (o - pos):Length2D() <= max_r and math.abs((o.z or pos.z) - pos.z) <= 420 then
				local val, tag = 58, "dc_pickup"
				local cn_l = (Entity.GetClassName(pe) or ""):lower()
				local ok_in, inm = pcall(function()
					local pn = cn_l:find("item_physical", 1, true) and plates.item_name(pe) or ""
					if pn ~= "" then return pn end
					if Entity.GetModelName then return Entity.GetModelName(pe) or "" end
					return ""
				end)
				local mdl_l = ""
				if Entity.GetModelName then
					local ok_mm, mm = pcall(Entity.GetModelName, pe)
					if ok_mm and type(mm) == "string" then mdl_l = mm:lower() end
				end
				local full_s = cn_l .. " " .. ((ok_in and type(inm) == "string") and inm:lower() or "") .. " " .. mdl_l
				if side.is_hazard_str(full_s) then
					local hr = full_s:find("bomb", 1, true) and 205 or 150
					hazards[#hazards + 1] = {pos = o, vx = 0, vy = 0, r = hr, tag = "haz_pick:" .. full_s:sub(1, 32)}
				else
					if ok_in and type(inm) == "string" and inm ~= "" then
						local rv = side.reward_value(inm:lower())
						if rv > val then val = rv end
						tag = inm:lower()
					end
					side_add_reward(rewards, o, val, tag)
				end
			end
		end
	end
	if PhysicalItems and PhysicalItems.GetAll then
		local ok_pi, pilist = pcall(PhysicalItems.GetAll)
		if ok_pi and type(pilist) == "table" then
			for _, pi in ipairs(pilist) do
				if pi and Entities.Contains(pi) and not Entity.IsDormant(pi) then
					local o = Entity.GetAbsOrigin(pi)
					if o and (o - pos):Length2D() <= max_r and math.abs((o.z or pos.z) - pos.z) <= 420 then
						local rv, tag, is_hz = 65, "phys_item", false
						local nm = plates.item_name(pi)
						local mdl_l = ""
						if Entity.GetModelName then
							local ok_mm, mm = pcall(Entity.GetModelName, pi)
							if ok_mm and type(mm) == "string" then mdl_l = mm:lower() end
						end
						if side.is_hazard_str(nm .. " " .. mdl_l) then
							is_hz = true
						elseif nm ~= "" then
							tag = nm
							local v2 = side.reward_value(nm)
							if v2 > 0 then rv = v2 end
						end
						if is_hz then
							hazards[#hazards + 1] = {pos = o, vx = 0, vy = 0, r = 155, tag = nm ~= "" and nm or "phys_haz"}
						else
							side_add_reward(rewards, o, rv, tag)
						end
					end
				end
			end
		end
	end
	if Runes and Runes.GetAll then
		local ok_rn, rlist = pcall(Runes.GetAll)
		if ok_rn and type(rlist) == "table" then
			for _, rn in ipairs(rlist) do
				if rn and Entities.Contains(rn) and not Entity.IsDormant(rn) then
					local o = Entity.GetAbsOrigin(rn)
					if o and (o - pos):Length2D() <= max_r and math.abs((o.z or pos.z) - pos.z) <= 380 then
						side_add_reward(rewards, o, 68, "rune")
					end
				end
			end
		end
	end
	for _, pr in ipairs(side.prop_ents or {}) do
		if Entities.Contains(pr.e) and not Entity.IsDormant(pr.e) then
			local o = Entity.GetAbsOrigin(pr.e)
			if o and (o - pos):Length2D() <= max_r and math.abs((o.z or pos.z) - pos.z) <= 220 then
				side_add_reward(rewards, o, side.reward_value(pr.m), pr.m)
			end
		end
	end
	for _, hp in ipairs(side.haz_props or {}) do
		if Entities.Contains(hp.e) and not Entity.IsDormant(hp.e) then
			local o = Entity.GetAbsOrigin(hp.e)
			if o and (o - pos):Length2D() <= max_r and math.abs((o.z or pos.z) - pos.z) <= 240 then
				local hr = hp.m:find("bomb", 1, true) and 195 or ((hp.m:find("banana", 1, true) or hp.m:find("peel", 1, true)) and 145 or 130)
				hazards[#hazards + 1] = {pos = o, vx = 0, vy = 0, r = hr, tag = "prop_haz"}
			end
		end
	end
	for _, rw in pairs(side.rewards) do
		if not rw.bad then
			local ro = (rw.is_globe_drop and rw.land_pos) or side_ent_pos(rw)
			local max_dz = rw.is_globe_drop and 3200 or 700
			if ro and (ro - pos):Length2D() <= max_r and math.abs((ro.z or pos.z) - pos.z) <= max_dz then
				side_add_reward(rewards, ro, rw.val or 55, rw.name or "fx_rw")
			end
		end
	end
	for _, hz in pairs(side.hazards) do
		local ho = side_ent_pos(hz)
		if ho and (ho - pos):Length2D() <= max_r then
			hazards[#hazards + 1] = {pos = ho, vx = 0, vy = 0, r = hz.r or 185, tag = hz.name}
		end
	end
	for _, pr in pairs(side.projs) do
		local dt = t - pr.t
		local cx, cy = pr.x + pr.vx * dt, pr.y + pr.vy * dt
		if fight.dist(cx, cy, pos.x, pos.y) <= max_r then
			hazards[#hazards + 1] = {pos = Vector(cx, cy, pos.z), vx = pr.vx, vy = pr.vy, r = 135, tag = "proj"}
		end
	end
	side.scan_cache = {t = t, px = pos.x, py = pos.y, enc = (run.encounter or ""), max_r = max_r, rewards = rewards, hazards = hazards}
	return rewards, hazards
end

