function plates.item_name(e)
	local function read(get)
		if not get then return nil end
		local ok, it = pcall(get, e)
		if not (ok and it) then return nil end
		local ok_n, n = pcall(Ability.GetName, it)
		if ok_n and type(n) == "string" and n ~= "" then return n:lower() end
	end
	return read(PhysicalItem and PhysicalItem.GetItem) or read(PhysicalItems and PhysicalItems.GetItem) or ""
end

function plates.pickup_desc(e)
	local parts = {}
	local cn = Entity.GetClassName(e)
	if cn and cn ~= "" then parts[#parts + 1] = cn:lower() end
	local un = Entity.GetUnitName and Entity.GetUnitName(e)
	if type(un) == "string" and un ~= "" then parts[#parts + 1] = un:lower() end
	local inm = plates.item_name(e)
	if inm ~= "" then parts[#parts + 1] = inm end
	if Entity.GetModelName then
		local ok_m, m = pcall(Entity.GetModelName, e)
		if ok_m and type(m) == "string" and m ~= "" then parts[#parts + 1] = m:lower() end
	end
	if Entity.GetField then
		for _, fld in ipairs({"m_szPickupName", "m_strPickupName", "m_iszPickupName", "m_szItemName", "m_hItem"}) do
			local ok_f, fv = pcall(Entity.GetField, e, fld, false)
			if ok_f and fv then
				if type(fv) == "string" and fv ~= "" then
					parts[#parts + 1] = fv:lower()
				elseif type(fv) == "userdata" and Entity.IsEntity and Entity.IsEntity(fv) then
					local ok_an, an = pcall(Ability.GetName, fv)
					if ok_an and type(an) == "string" and an ~= "" then parts[#parts + 1] = an:lower() end
				end
			end
		end
	end
	return table.concat(parts, " ")
end

function plates.is_regen(e)
	if not (Rune and Rune.GetRuneType and ext.rune_class(e)) then return false end
	local ok, kind = pcall(Rune.GetRuneType, e)
	return ok and kind == (Enum.RuneType and Enum.RuneType.DOTA_RUNE_REGENERATION or 4)
end

function plates.classify_pickup(e)
	local s = plates.pickup_desc(e)
	if ext.rune_class(e) then
		return "rune", s
	end
	if s:find("extra_life", 1, true) or s:find("bonus_life", 1, true) or s:find("life_pickup", 1, true)
		or s:find("item_dark_carnival_life", 1, true) or s:find("revive", 1, true) or s:find("aegis", 1, true)
		or s:find("1up", 1, true) or s:find("heart001.vmdl", 1, true) or s:find("heart_container", 1, true) or s:find("phoenix_ash", 1, true) then
		return "life", s
	end
	if s:find("affix", 1, true) or s:find("scroll", 1, true) or s:find("augment", 1, true)
		or s:find("socket_tool", 1, true) or s:find("relic_", 1, true) or s:find("souvenir", 1, true) then
		return "affix", s
	end
	if s:find("coin", 1, true) or s:find("gold", 1, true) or s:find("bag_of_gold", 1, true)
		or s:find("goblins_greed", 1, true) or s:find("treasure", 1, true) or s:find("jackpot", 1, true)
		or s:find("ticket", 1, true) or s:find("cog", 1, true) or s:find("gem", 1, true)
		or s:find("bounty", 1, true) or s:find("dollar", 1, true) or s:find("money", 1, true)
		or s:find("token", 1, true) or s:find("medal", 1, true) or s:find("currency", 1, true)
		or s:find("candy_corn", 1, true) or s:find("pouch", 1, true) or s:find("sack", 1, true)
		or s:find("stash", 1, true) or s:find("crown", 1, true) then
		return "coin", s
	end
	if s:find("tome", 1, true) or s:find("aghanim", 1, true) or s:find("shard", 1, true)
		or s:find("xp_pickup", 1, true) or s:find("wisdom", 1, true) or s:find("book", 1, true)
		or s:find("attribute", 1, true) or s:find("star", 1, true) or s:find("cheese", 1, true) then
		return "tome", s
	end
	if s:find("mana", 1, true) or s:find("mp_orb", 1, true) or s:find("mp_pot", 1, true)
		or s:find("clarity", 1, true) or s:find("mango", 1, true) or s:find("famango", 1, true)
		or s:find("blue_potion", 1, true) or s:find("potion_blue", 1, true) or s:find("orb_blue", 1, true)
		or s:find("bottle_mp", 1, true) or s:find("arcane_orb", 1, true) or s:find("soda", 1, true) then
		return "mana", s
	end
	if s:find("health", 1, true) or s:find("heal", 1, true) or s:find("hp_orb", 1, true) or s:find("hp_pot", 1, true)
		or s:find("salve", 1, true) or s:find("flask", 1, true) or s:find("tango", 1, true)
		or s:find("faerie", 1, true) or s:find("meat", 1, true) or s:find("drumstick", 1, true)
		or s:find("turkey", 1, true) or s:find("chicken", 1, true) or s:find("ham", 1, true)
		or s:find("apple", 1, true) or s:find("cake", 1, true) or s:find("food", 1, true)
		or s:find("candy_heal", 1, true) or s:find("lollipop", 1, true) or s:find("popcorn", 1, true)
		or s:find("hotdog", 1, true) or s:find("pretzel", 1, true) or s:find("red_potion", 1, true)
		or s:find("potion_red", 1, true) or s:find("potion_green", 1, true) or s:find("green_potion", 1, true)
		or s:find("orb_red", 1, true) or s:find("orb_green", 1, true) or s:find("cube_green", 1, true)
		or s:find("green_cube", 1, true) or s:find("heal_box", 1, true) or s:find("hp_box", 1, true)
		or s:find("medkit", 1, true) or s:find("candy", 1, true) or s:find("berry", 1, true)
		or s:find("lotus", 1, true) or s:find("cookie", 1, true) or s:find("donut", 1, true)
		or s:find("elixir", 1, true) or s:find("present", 1, true) or s:find("gift", 1, true)
		or s:find("regen", 1, true) or s:find("heart_small", 1, true) or s:find("bottle_hp", 1, true) then
		return "hp", s
	end
	if s:find("banana", 1, true) or s:find("peel", 1, true) or s:find("bomb", 1, true)
		or s:find("mine", 1, true) or s:find("trap", 1, true) or s:find("hazard", 1, true) then
		return "hazard", s
	end
	if s:find("life", 1, true) then return "life", s end
	return "other", s
end

function plates.is_other_owner(hero, e)
	if not (Entity.GetField and hero and e) then return false end
	local my_pid = nil
	if Hero and Hero.GetPlayerID then
		local ok_p, pid = pcall(Hero.GetPlayerID, hero)
		if ok_p and type(pid) == "number" and pid >= 0 then my_pid = pid end
	end
	if not my_pid then
		local ok_p, pid = pcall(Entity.GetField, hero, "m_iPlayerID", false)
		if ok_p and type(pid) == "number" and pid >= 0 then my_pid = pid end
	end
	if my_pid then
		for _, fld in ipairs({"m_iOwnerPlayerID", "m_nPlayerOwnerID", "m_nTargetPlayerID", "m_iPlayerOwnerID", "m_iPlayerID"}) do
			local ok_f, ov = pcall(Entity.GetField, e, fld, false)
			if ok_f and type(ov) == "number" and ov >= 0 and ov ~= my_pid then
				return true
			end
		end
	end
	return false
end

function plates.mana_frac(hero)
	local mm = NPC.GetMaxMana and NPC.GetMaxMana(hero) or 0
	if not mm or mm <= 1 then return 1.0 end
	local m = NPC.GetMana and NPC.GetMana(hero) or 0
	return m / mm
end

function plates.exit_drop(pos, pt, kind, hp, exit, left, speed)
	if not exit or not left or left > 14 then return true end
	local direct = (exit - pos):Length2D()
	local d = (pt - pos):Length2D()
	local remaining = (pt - exit):Length2D()
	local need = kind == "hp" and hp < 0.44 or kind == "life"
	if d <= 105 then return true end
	if remaining > direct + (need and 95 or 32) then return false end
	local room = math.max(0, (left - 2.1) * math.max(160, speed or 300) - 1.22 * direct)
	return d + remaining - direct <= math.min(need and 270 or 135, room + 28)
end

local function nearest_pickup(hero, radius, opts)
	local t = now()
	local scan_interval = (opts and opts.fast) and 0.35 or 0.75
	if t >= (run.next_pickup_scan or 0) then
		run.next_pickup_scan = t + scan_interval
		local list, seen = {}, {}
		local all_e = fight.entities()
		if type(all_e) == "table" then
			for _, e in pairs(all_e) do
				if e and Entity.IsEntity(e) then
					local cn = Entity.GetClassName(e) or ""
					local is_phys = (cn == "CDOTA_Item_Physical" or cn == "C_DOTA_Item_Physical")
					local is_rune = (cn == "CDOTA_Item_Rune" or cn == "C_DOTA_Item_Rune")
					if cn == "CDOTA_DarkCarnival_Pickup" or cn == "C_DOTA_DarkCarnival_Pickup" or is_phys or is_rune then
						local idx = Entity.GetIndex(e)
						if not seen[idx] then
							seen[idx] = true
							list[#list + 1] = {e = e, idx = idx, phys = is_phys, rune = is_rune}
						end
					end
				end
			end
		end
		if Runes and Runes.GetAll then
			local ok_r, rlist = pcall(Runes.GetAll)
			if ok_r and type(rlist) == "table" then
				for _, r in pairs(rlist) do
					if ext.rune_class(r) then
						local idx = Entity.GetIndex(r)
						if not seen[idx] then
							seen[idx] = true
							list[#list + 1] = {e = r, idx = idx, phys = false, rune = true}
						end
					end
				end
			end
		end
		local plist = fight.physical_items()
		if type(plist) == "table" then
			for _, pi in pairs(plist) do
				if pi and Entity.IsEntity(pi) then
					local idx = Entity.GetIndex(pi)
					if not seen[idx] then
						seen[idx] = true
						list[#list + 1] = {e = pi, idx = idx, phys = true}
					end
				end
			end
		end
		run.pickups = list
	end
	run.pickup_skip = run.pickup_skip or {}
	run.pickup_skip_temp = run.pickup_skip_temp or {}
	run.pickup_meta = run.pickup_meta or {}
	local pos = Entity.GetAbsOrigin(hero)
	local hp = Entity.GetHealth(hero) / math.max(1, Entity.GetMaxHealth(hero))
	local mp = plates.mana_frac(hero)
	local include_phys = opts == nil or opts.include_physical ~= false
	local coins_only = opts and opts.coins_only == true
	local boss_sweep = opts and opts.boss_sweep == true
	local heal_priority = opts and opts.heal_priority == true
	local heal_only = opts and opts.heal_only == true
	local check_path = opts and opts.check_path == true
	local safe_only = opts and opts.safe_only == true
	local allow_hp_t = (opts and opts.hp_thresh) or 0.86
	local allow_mp_t = (opts and opts.mp_thresh) or 0.86
	local best_sc, pick, pick_info = math.huge, nil, nil
	for _, rec in ipairs(run.pickups or {}) do
		local e, idx = rec.e, rec.idx
		if (include_phys or not rec.phys)
			and Entities.Contains(e) and not Entity.IsDormant(e)
			and (not rec.rune or ext.rune_class(e))
			and run.pickup_skip[idx] ~= e
			and not (run.pickup_skip_temp[idx] and t < run.pickup_skip_temp[idx]) then
			local o = Entity.GetAbsOrigin(e)
			if o and math.abs((o.z or pos.z) - pos.z) <= 280 then
				local d = (o - pos):Length2D()
				if d <= radius then
					local meta = run.pickup_meta[idx]
					if not meta or meta.e ~= e or (meta.retry and t >= meta.retry) then
						local other_own = (not rec.rune) and plates.is_other_owner(hero, e) or false
						local k_p, d_p = nil, nil
						if rec.rune then
							k_p, d_p = "rune", "cdota_item_rune"
						elseif not other_own then
							k_p, d_p = plates.classify_pickup(e)
						end
						meta = {e = e, other = other_own, kind = k_p, desc = d_p, retry = k_p == "other" and t + 0.25 or nil}
						run.pickup_meta[idx] = meta
					end
					if meta.other then
						run.pickup_skip[idx] = e
					elseif plates.is_old_point(o, 220) then
						run.pickup_skip[idx] = e
					else
						local kind, desc = meta.kind, meta.desc
						if kind == "other" and ui.debug and ui.debug:Get() then
							run.pickup_seen_dbg = run.pickup_seen_dbg or {}
							if not run.pickup_seen_dbg[desc] then
								run.pickup_seen_dbg[desc] = true
								log("pickup dbg", desc:sub(1, 90))
							end
						end
						local site = run.chest_site
						local fresh_drop = kind == "other" and run.in_airlock and site and t >= site.at and t - site.at <= 22
							and t < (run.chest_loot_until or 0) and (o - site.p):Length2D() <= 440
						local skip_kind = (kind == "hazard")
							or (opts and opts.chest_only and kind ~= "life" and not fresh_drop)
							or (kind == "hp" and (hp >= allow_hp_t or (not heal_only and TEAM.should_yield_hp_orb(hero, o))))
							or (kind == "mana" and mp >= allow_mp_t)
							or ((not boss_sweep) and not fresh_drop and kind == "other" and not rec.phys and hp >= 0.84 and mp >= 0.78 and d > 180)
							or (heal_only and kind ~= "hp" and kind ~= "life" and kind ~= "rune" and not (kind == "other" and hp < 0.45 and not rec.phys))
							or (coins_only and kind ~= "coin" and kind ~= "life" and kind ~= "tome" and kind ~= "affix" and kind ~= "rune" and (kind ~= "other" or (not rec.phys and not boss_sweep)))
							or (coins_only and not boss_sweep and kind == "other" and hp >= 0.90 and mp >= 0.85 and not rec.phys and d > 220)
						if not skip_kind and heal_only and safe_only and #fight.enemies(hero, o, 350) > 0 then skip_kind = true end
						if not skip_kind and opts and opts.exit_pos and ((kind == "hp" and hp >= 0.72) or (kind == "mana" and mp >= 0.5) or (kind == "other" and hp >= 0.72 and mp >= 0.5)) then
							local d_me_ex = (pos - opts.exit_pos):Length2D()
							local d_it_ex = (o - opts.exit_pos):Length2D()
							if d_it_ex > d_me_ex + 200 and d > 180 then
								skip_kind = true
							end
						end
						if not skip_kind and opts and opts.exit_left and not plates.exit_drop(pos, o, kind, hp, opts.exit_pos, opts.exit_left, NPC.GetMoveSpeed(hero)) then
							skip_kind = true
						end
						if not skip_kind and rec.phys and kind == "affix" then
							local has_free = false
							for sl = 0, 8 do
								if not NPC.GetItemByIndex(hero, sl) then has_free = true; break end
							end
							if not has_free then skip_kind = true end
						end
						if not skip_kind and safe_only and shared.danger_at and (shared.danger_at(o.x, o.y) or 0) > 0.25 then
							skip_kind = true
						end
						if not skip_kind and check_path then
							if not plates.near_path_ok(pos, o, 110) then
								skip_kind = true
							end
						end
						if not skip_kind then
							local bonus
							if heal_priority and hp < 0.58 then
								bonus = (kind == "hp" and -1400)
									or (kind == "rune" and -850)
									or (kind == "life" and -900)
									or (kind == "other" and -480)
									or (kind == "coin" and -160)
									or 0
							else
								bonus = (kind == "rune" and -850)
									or (kind == "life" and -420)
									or (kind == "coin" and -90)
									or (kind == "affix" and -220)
									or (kind == "tome" and -200)
									or (kind == "hp" and hp < 0.48 and -520)
									or 0
							end
							if rec.rune and hp < 0.85 and plates.is_regen(e) then bonus = bonus - 450 end
							local sc = d + bonus - ((run.in_airlock and kind == "life") and 3000 or 0)
							if sc < best_sc then
								best_sc, pick, pick_info = sc, e, {idx = idx, phys = rec.phys, rune = rec.rune, kind = kind, pos = o, d = d}
							end
						end
					end
				end
			end
		end
	end
	return pick, pick_info
end


function plates.chest_drop(hero, left)
	if not run.in_airlock or run.al_suspect or run.al_wave or run.minigame
		or (left and left <= 15) or NPC.HasModifier(hero, PLATE)
		or (run.objectives and run.objectives.StandOnPressurePlate == true) then return end
	local t = now()
	if t - (run.airlock_at or t) > 70 and t >= (run.chest_loot_until or 0) then return end
	return nearest_pickup(hero, 2400, {fast = t < (run.chest_loot_until or 0),
		chest_only = true, check_path = true, safe_only = true, include_physical = true})
end
