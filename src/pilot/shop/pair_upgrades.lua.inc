function B.owned_pair_upgrade(name, counts, v)
	local p, auto_comb, sib, miss = B.pair_upgrade_info(name, counts, v)
	return p, auto_comb, sib, miss
end

B.SWORDS = {item_yasha = true, item_sange = true, item_kaya = true}

function B.sword_redundant(name, counts)
	if not (name and counts) then return false end
	local mine = B.SWORDS[name] and {name} or B.DUAL_SWORDS[name] and (ITEM_DATA[name] or {}).parts
	if not mine then return false end
	if B.same_count(counts, "item_dc_trident") > 0 or B.same_count(counts, "item_trident") > 0 then return true end
	local have = {}
	for k, cnt in pairs(counts) do
		if cnt > 0 then
			if B.SWORDS[k] and not B.DUAL_SWORDS[name] then have[k] = true
			elseif B.DUAL_SWORDS[k] then
				for _, p in ipairs((ITEM_DATA[k] or {}).parts or {}) do have[p] = true end
			end
		 end
	end
	for _, p in ipairs(mine) do
		if have[p] then return true end
	end
	return false
end

function B.dazzle_crit(id)
	return (id=="item_greater_crit" or id=="item_lesser_crit" or id=="item_recipe_greater_crit"
		or id=="item_recipe_lesser_crit") and hero_key()=="dazzle"
end

function B.build_mult(name, v, counts, free_slots, surv_owned, prof, fallback_cost, is_upgrade, consumed_max_c, base_worth)
	if not name or B.NEVER_BUY[name] or B.dazzle_crit(name) then return 0, "banned", false end
	local route = prof and prof.meta_plan
	local grade = route and route.meta[name]
	local mask = grade == 2 and name == "item_mask_of_madness"
	if prof and not prof.attacker and not mask and (name == "item_mask_of_madness" or name == "item_morbid_mask") then
		return 0, "banned_caster", false end
	if B.same_count(counts, name) > 0 and not B.repeat_part(name, counts) then return 0.25, "copy", false end
	if name == "item_moon_shard" then
		local hero = Heroes.GetLocal()
		if hero and NPC.HasModifier(hero, "modifier_item_moon_shard_consumed") then return 0.15, "consumed", false end
		local full = B.owned_cap_count(nil) >= B.max_items_cap()
		if not full or B.has_pending_upgrades({counts = counts}, v) or gold() < (B.is_final_shop() and 5500 or 9000) then
			return 0.25, "late_only", false
		end
	end
	if B.sword_redundant(name, counts) and not (route and B.brine_kaya(route, name, counts)) then return 0, "dup_sword", false end
	local d = ITEM_DATA[name]
	local c = B.item_cost(name, fallback_cost)
	local raw_comp = B.is_raw_component(name)
	local parent, pshare, pdepth, is_boot_parent = B.core_part_of(name, v, counts)
	local pair_parent, pair_auto_bm, pair_sib = B.owned_pair_upgrade(name, counts, v)
	local dup_fin = B.has_finished_parent_of(name, counts)
	if dup_fin and route and B.open_component(route, name, counts) then dup_fin = nil end
	if dup_fin and not is_upgrade and not (pair_parent and pair_sib and not B.same_item(pair_parent, dup_fin)) then
		return 0.30, "dup_base", false
	end
	if pair_parent and not parent then
		parent, pshare, pdepth = pair_parent, pair_auto_bm and 0.55 or 0.45, 1
		is_boot_parent = ITEM_DATA[pair_parent] and ITEM_DATA[pair_parent].boots == true or false
	end
	if pair_auto_bm then is_upgrade = true end
	local pidx = B.plan_index(name)
	local is_core = false
	local best_boot_c = 0

	if counts then
		for owned_name, cnt in pairs(counts) do
			if cnt > 0 then
				local od = ITEM_DATA[owned_name]
				if od and od.boots then
					best_boot_c = math.max(best_boot_c, B.item_cost(owned_name, 0))
				end
			end
		end
	end
	if d and d.boots and best_boot_c >= 900 and not is_upgrade then
		return 0.25, "dup_boots", false
	end
	if d and d.boots and best_boot_c >= 1300 and c <= best_boot_c + 800 then
		local builds_t3_boot = is_boot_parent and pdepth == 1 and parent and B.item_cost(parent, 0) >= best_boot_c + 1200
		if not builds_t3_boot then
			return 0.30, "sidegrade_boots", false
		end
	end
	local boot_branch = B.owned_boot_branch(counts)
	local phase_sub = B.phase_sub_branch(counts)
	local for_apex = name == "item_dc_vambrace" and route and route.meta.item_dc_apex == 2 and B.open_component(route, name, counts)
	if B.is_wrong_boot_sibling(name, boot_branch, counts) and not (mask and boot_branch ~= "phase") and not for_apex then
		return 0.34, "wrong_boot_part", false
	end
	if d and d.boots and best_boot_c <= 550 and c >= 900 and counts then
		local has_drums = B.same_count(counts, "item_ancient_janggo") > 0
		local has_mek = B.same_count(counts, "item_mekansm") > 0
		local has_vam = B.same_count(counts, "item_dc_vambrace") > 0 and not (route and route.meta.item_dc_apex == 2)
		if has_drums and name ~= "item_tranquil_boots" and name ~= "item_dc_tranquil_boots"
			and name ~= "item_boots_of_bearing" and name ~= "item_dc_boots_of_bearing" then
			return 0.45, "boot_vs_drums", false
		elseif has_mek and name ~= "item_arcane_boots" and name ~= "item_guardian_greaves" then
			return 0.48, "boot_vs_mek", false
		elseif has_vam and name ~= "item_power_treads" and name ~= "item_treads_of_ermacor" then
			return 0.48, "boot_vs_vam", false
		elseif phase_sub == "slippers" and not (route and route.meta.item_mask_of_madness == 2) and name ~= "item_phase_boots" and name ~= "item_slippers_of_the_abyss" and not B.plan_index(name) then
			return 0.46, "boot_vs_mom", false
		elseif phase_sub == "sabatons" and name ~= "item_phase_boots" and name ~= "item_berserkers_sabatons" and not B.plan_index(name) then
			return 0.46, "boot_vs_armlet", false
		end
	end
	local no_boots_yet = d and d.boots == true and best_boot_c == 0
	local upgrades_brown_boots = d and d.boots == true and best_boot_c > 0 and best_boot_c <= 550 and c >= 900
	local no_new_slot = is_upgrade == true or upgrades_brown_boots

	local mult, tag = 0.85, "neutral"
	local games = v and v.data and v.data.games or 0
	if v and games >= 12 then
		local bwr = v.data.wr or 0.5
		local pstep = B.path_step(v, name)
		local sstep = B.smart_step(v, name)
		local sstep_ok = sstep ~= nil and c >= 2200 and (sstep.rank or 99) <= 12
			and (not B.SUPPORT_AURA[name] or ((sstep.rank or 99) <= 3 and (sstep.delta or 0) >= 0.08))
		if pstep then
			local sh = pstep.share or 0.3
			local confidence = B.clamp(games * sh / 20, 0, 1)
			local prior = pidx and 1.40 or 1.12
			mult = prior + confidence * (1.44 + 0.32 * math.min(sh, 0.85) - prior)
			tag = string.format("core %d%%", math.floor(sh * 100 + 0.5))
			is_core = true
		elseif sstep_ok then
			local wd = sstep.safe_delta or sstep.delta or 0
			local sr = sstep.rate or 0
			local rk = sstep.rank or 10
			local proven = (sstep.proven_core == true or (rk <= 7 and sr >= 0.14)) and (sstep.n or 0) >= 18
			mult = B.clamp((proven and 1.32 or 1.22) + math.min(sr, 0.60) * 0.34 + math.max(0, wd) * 1.15 - (rk - 1) * 0.016, 1.18, 1.62)
			tag = string.format("%s#%d %d%%p", proven and "core" or "meta", math.floor(rk), math.floor(sr * 100 + 0.5))
			is_core = proven
		elseif parent then
			if not raw_comp then
				local semi = B.SEMI_COMPONENTS[name] == true
				local attacker_sb = (name == "item_soul_booster") and prof and prof.attacker
					and not B.plan_index("item_octarine_core") and not B.plan_index("item_bloodstone")
					and not (v and v.path and (B.path_step(v, "item_octarine_core") or B.path_step(v, "item_bloodstone")))
				if attacker_sb then
					mult = (free_slots or 0) >= 3 and 0.90 or 0.72
					tag = "part_sb"
				elseif (is_boot_parent or pair_parent) and pdepth == 1 and (no_new_slot or (free_slots or 0) >= 1) then
					mult = 1.34 + 0.18 * math.min(pshare, 0.85)
					tag = (is_boot_parent and "boot_part->" or "pair->") .. parent:gsub("^item_", "")
					is_core = true
				elseif (not no_new_slot) and (free_slots or 0) <= 1 and c < 2800 then
					mult = semi and 0.86 or 0.96
					tag = "late_part->" .. parent:gsub("^item_", "")
				elseif (not no_new_slot) and (free_slots or 0) == 2 and pdepth and pdepth >= 3 and c < 2200 then
					mult = 0.90
					tag = "deep_part->" .. parent:gsub("^item_", "")
				else
					local depth_scale = (pdepth == 1) and 1.0 or (pdepth == 2 and 0.95 or 0.88)
					local early_trident_sword = (parent == "item_dc_trident")
						and (name == "item_yasha" or name == "item_sange")
						and not (prof and prof.attacker)
						and B.count_owned("item_kaya") == 0
						and B.count_owned("item_kaya_and_sange") == 0
						and B.count_owned("item_yasha_and_kaya") == 0
						and (free_slots or 0) >= 4
					if early_trident_sword then
						mult = 0.92
						tag = "late_part->dc_trident"
						is_core = false
					else
						mult = ((semi and 1.16 or 1.24) + 0.22 * math.min(pshare, 0.85)) * depth_scale
						tag = "part->" .. parent:gsub("^item_", "")
						is_core = pdepth == 1 and (pshare >= 0.22 or c >= 2200)
					end
				end
			elseif (name == "item_lifesteal" and prof and prof.attacker and (free_slots or 0) >= 2)
				or (d and d.boots and no_boots_yet)
				or (B.KEY_RAW_COMPONENTS[name] and (pdepth or 99) <= 2 and (free_slots or 0) >= 2 and (c >= 800 or pshare >= 0.25))
				or (c >= 1600 and (free_slots or 0) >= 2) then
				if d and d.boots and no_boots_yet then
					mult, tag = 1.26, "first_boots"
				else
					mult = (c >= 1600 and 1.14 or 1.06) + 0.08 * math.min(pshare, 0.6)
					tag = "raw->" .. parent:gsub("^item_", "")
				end
			else
				mult = (free_slots or 0) >= 4 and (pdepth == 1) and 0.88 or 0.56
				tag = "small_raw"
			end
		else
			local s = v.shop and v.shop[name]
			local it = B.item_stat(v, name)
			local has_data = false
			if s and (s.offered or 0) >= 40 and (s.bought or 0) >= 15 then
				has_data = true
				local tr = s.take_rate or 0
				if tr >= 0.28 then
					mult = 1.14 + math.min(0.16, (tr - 0.28) * 0.60)
				elseif tr >= 0.15 then
					mult = 0.95 + (tr - 0.15) * 1.40
				elseif tr >= 0.08 then
					mult = 0.78 + (tr - 0.08) * 2.4
				else
					mult = 0.52
				end
				if s.wr then
					local delta = (s.wr - bwr) * (s.bought / (s.bought + 80.0))
					mult = mult + B.clamp(delta * 1.9, -0.22, 0.20)
				end
				tag = string.format("shop %d%%", math.floor(tr * 100 + 0.5))
			end
			local min_end_n = math.max(18, math.floor(games * 0.03))
			if it and (it.n or 0) >= min_end_n and c >= 2200 then
				local irate = it.rate or 0
				local delta = it.wr and ((it.wr - bwr) * (it.n / (it.n + 80.0))) or 0
				if delta < 0.008 and (it.n or 0) >= 25 then
					mult = math.min(mult, B.clamp(0.70 + delta * 1.8, 0.44, 0.70))
					tag = string.format("trap %+d%%", math.floor(delta * 100 + 0.5))
					is_core = false
				elseif irate >= 0.06 then
					local end_m = 0.94 + math.min(0.32, irate * 0.85) + B.clamp(delta * 1.85, -0.24, 0.28)
					if not has_data or end_m > mult or delta < 0.020 then
						mult = end_m
						tag = string.format("end %d%%", math.floor(irate * 100 + 0.5))
						if delta >= 0.035 and irate >= 0.16 then
							is_core = true
						end
					end
				end
				has_data = true
			elseif (not it) and c >= 2400 and games >= 50 and not pidx and not (d and d.boots) then
				mult = math.min(mult, 0.56)
				tag = "offmeta_end"
				is_core = false
				has_data = true
			end
			if pidx and not tag:find("^trap") then
				local samples = math.max(it and it.n or 0, s and s.bought or 0)
				local confidence = B.clamp(math.min(games / 60, samples / 30), 0, 1)
				local prior = math.max(1.34, 1.56 - (pidx - 1) * 0.04)
				if not has_data then
					mult, tag = 1.12, "plan_nodata"
					confidence = B.clamp(games / 80, 0, 1)
				end
				mult = mult + (prior - mult) * (1 - confidence)
				if confidence < 0.5 then is_core = true end
			elseif not has_data and games >= 40 then
				mult, tag = 0.42, "offmeta"
			end
			if not pidx and not (d and d.boots and no_boots_yet) and c < 1500 and (B.EARLY_JUNK[name] or raw_comp) then
				mult = math.min(mult, 0.40)
				tag = "offbuild_junk"
			end
		end
	else
		if pidx then
			mult = math.max(1.34, 1.56 - (pidx - 1) * 0.04)
			tag = "plan#" .. tostring(pidx)
			is_core = true
		elseif parent then
			if not raw_comp then
				if (is_boot_parent or pair_parent) and pdepth == 1 and (no_new_slot or (free_slots or 0) >= 1) then
					mult, tag, is_core = 1.36, "boot_part->" .. parent:gsub("^item_", ""), true
				elseif (not no_new_slot) and (free_slots or 0) <= 1 and c < 2800 then
					mult, tag = B.SEMI_COMPONENTS[name] and 0.86 or 0.96, "plan_part_late"
				else
					mult, tag, is_core = (B.SEMI_COMPONENTS[name] and 1.18 or 1.28), "plan_part->" .. parent:gsub("^item_", ""), (pdepth == 1)
				end
			elseif (name == "item_lifesteal" and prof and prof.attacker and (free_slots or 0) >= 2)
				or (d and d.boots and no_boots_yet)
				or (B.KEY_RAW_COMPONENTS[name] and (pdepth or 99) <= 2 and (free_slots or 0) >= 2 and c >= 800) then
				mult = (d and d.boots and no_boots_yet) and 1.26 or (c >= 1600 and 1.14 or 1.06)
				tag = (d and d.boots and no_boots_yet) and "first_boots" or ("plan_raw->" .. parent:gsub("^item_", ""))
			else
				mult, tag = 0.56, "plan_raw"
			end
		elseif d and d.boots and (no_boots_yet or c >= 900) then
			mult, tag, is_core = c >= 900 and 1.32 or 1.24, no_boots_yet and "first_boots" or "boots", c >= 900
		elseif c < 1500 then
			mult, tag = 0.40, "offbuild_junk"
		elseif c < 2200 then
			mult, tag = 0.54, "cheap"
		end
	end

	local arc_greaves = (name == "item_mekansm" or name == "item_guardian_greaves") and counts ~= nil and B.same_count(counts, "item_arcane_boots") > 0
	local greaves_planned = arc_greaves or (v and v.path and B.path_step(v, "item_guardian_greaves") ~= nil) or B.plan_index("item_guardian_greaves") ~= nil
	if no_boots_yet then
		local is_atk = prof and prof.attacker == true
		local fav = parent ~= nil
			or name == "item_travel_boots"
			or ((not is_atk) and (name == "item_dc_boots_of_bearing" or name == "item_boots_of_bearing"
				or name == "item_dc_tranquil_boots" or name == "item_tranquil_boots"
				or name == "item_dc_force_boots" or name == "item_arcane_boots"
				or (greaves_planned and name == "item_guardian_greaves")))
			or (is_atk and (name == "item_power_treads" or name == "item_phase_boots" or name == "item_berserkers_sabatons" or name == "item_treads_of_ermacor" or name == "item_slippers_of_the_abyss"))
		local floor_m = c >= 900 and (fav and 1.34 or 1.14) or 1.22
		if mult < floor_m then
			mult = floor_m
			tag = "first_boots"
		end
		if c >= 900 and fav then is_core = true end
	elseif upgrades_brown_boots then
		local is_atk = prof and prof.attacker == true
		local fav_caster = name == "item_dc_boots_of_bearing" or name == "item_boots_of_bearing"
			or name == "item_dc_tranquil_boots" or name == "item_tranquil_boots"
			or name == "item_dc_force_boots" or name == "item_arcane_boots"
			or (greaves_planned and name == "item_guardian_greaves")
		local fav_atk = name == "item_power_treads" or name == "item_phase_boots" or name == "item_berserkers_sabatons" or name == "item_treads_of_ermacor" or name == "item_slippers_of_the_abyss"
		if parent ~= nil or name == "item_travel_boots" or (is_atk and fav_atk) or ((not is_atk) and fav_caster) then
			if mult < 1.36 then
				mult = 1.36
				if tag == "neutral" or tag == "offmeta" or tag == "cheap" or tag:find("^shop") then tag = "boot_upg" end
			end
			is_core = true
		elseif not (B.SUPPORT_AURA[name] and not greaves_planned) then
			local has_t3_boot_plan = (v and games >= 40 and B.best_t3_boot_wr(v) ~= nil)
				or B.plan_index("item_dc_boots_of_bearing") ~= nil
				or B.plan_index("item_treads_of_ermacor") ~= nil
				or B.plan_index("item_dc_force_boots") ~= nil
				or B.plan_index("item_berserkers_sabatons") ~= nil
				or B.plan_index("item_slippers_of_the_abyss") ~= nil
			if parent == nil and has_t3_boot_plan then
				mult = math.min(mult, 0.62)
				tag = "wrong_boot"
				is_core = false
			elseif mult < 1.12 then
				mult = 1.12
				if tag == "offmeta" or tag == "cheap" or tag == "neutral" then tag = "boot_upg" end
			end
		end
	elseif d and d.boots and (is_upgrade or (is_boot_parent and pdepth == 1)) and best_boot_c >= 900 and c >= best_boot_c + 1000 then
		local ok_t3 = not (name == "item_guardian_greaves" and ((prof and prof.attacker) or not greaves_planned))
		local phase_match = (phase_sub == "slippers" and name == "item_slippers_of_the_abyss")
			or (phase_sub == "sabatons" and name == "item_berserkers_sabatons")
		local t3_floor = phase_match and 1.48 or 1.32
		if ok_t3 and mult < t3_floor then
			mult = t3_floor
			tag = phase_match and "boot_finish" or "boot_t3"
			is_core = true
		end
	elseif phase_sub == "slippers" and name == "item_talisman_of_evasion" and boot_branch == "phase" then
		mult = math.max(mult, 1.36)
		tag = "boot_part->slippers"
		is_core = true
	elseif pair_parent and not raw_comp and (free_slots or 0) >= 1 and mult < 1.26 then
		mult = 1.26
		tag = "pair->" .. pair_parent:gsub("^item_", "")
		is_core = true
	end

	if d and d.boots and c >= 2400 and v and games >= 40 then
		local top_bwr, top_bnm = B.best_t3_boot_wr(v)
		local my_bit = B.item_stat(v, name)
		if top_bwr and top_bnm and not B.same_item(name, top_bnm) and my_bit and (my_bit.n or 0) >= 20 and my_bit.wr then
			local gap = top_bwr - my_bit.wr
			if gap >= 0.05 then
				mult = mult * (gap >= 0.10 and 0.72 or 0.80)
				tag = tag .. "+weak_boot"
				is_core = false
			end
		end
	end

	if is_upgrade and (consumed_max_c or 0) >= 1000 and not raw_comp and not B.EARLY_JUNK[name] and c >= 2200
		and not tag:find("^trap") and tag ~= "offmeta_end" then
		local fit = (not base_worth) or c <= 0 or (base_worth >= c * 0.68)
		if fit then
			local floor_m = (c >= 4000 and (consumed_max_c or 0) >= 2000) and 1.10 or 1.00
			if mult < floor_m then
				mult = floor_m
				if tag == "offmeta" or tag == "neutral" or tag:find("^shop") then
					tag = floor_m >= 1.10 and "upg_finish" or "upg_part"
				end
			end
		end
	end

	if B.EARLY_JUNK[name] and not parent and not (v and v.path and v.path[name]) then
		mult = math.min(mult, 0.45)
		tag = tag .. "+junk"
		is_core = false
	end
	if raw_comp and not parent then
		mult = math.min(mult, 0.45)
		tag = tag .. "+raw"
		is_core = false
	end
	if name == "item_black_king_bar" and pidx then
		mult = math.max(mult, 1.05)
	end
	if B.SUPPORT_AURA[name] and not grade then
		local in_replay_core = v and v.path and B.path_step(v, name) ~= nil
		local is_part_of_core = parent ~= nil and pdepth == 1 and (
			(v and v.path and B.path_step(v, parent) ~= nil)
			or (not B.SUPPORT_AURA[parent] and not (prof and prof.attacker))
		)
		local greaves_upg_ok = (name == "item_guardian_greaves") and is_upgrade and greaves_planned and not (prof and prof.attacker)
		if not in_replay_core and not is_part_of_core and not greaves_upg_ok and not arc_greaves
			and not B.team_aura_wanted(name, prof, counts) then
			local pen = (prof and prof.attacker) and 0.45 or 0.62
			mult = mult * pen
			is_core = false
			tag = tag .. "+supp"
		end
	end
	if route and not raw_comp and not dup_fin and not B.EARLY_JUNK[name] and not tag:find("^trap") and not tag:find("^wrong_boot")
		and not (d and d.boots) then
		if prof.opening and prof.opening[name] and mult < 1.10 and c >= 1200 and c <= 3100 then
			mult, tag = 1.10, "opening"
		elseif mult < 1.03 and prof.need and prof.need[name] then
			mult, tag = 1.03, "alternative"
		end
	end
	if grade and not dup_fin and not raw_comp and mult > 0 and not tag:find("trap")
		and (grade == 2 or ((free_slots or 0) >= 2 and route.visits > 0 and route.required[name])) then
		local floor = grade == 2 and 1.08 or 0.96
		if mult < floor then mult, tag = floor, grade == 2 and "meta" or "meta_part" end
	end
	mult, tag, is_core = B.team_aura_adjust(name, mult, tag, is_core, parent, prof, counts)
	local rank = 0
	if name == "item_sange" and grade == 1 then
		for i, core in ipairs((plan().bp_route or {}).core or {}) do
			if core == "kaya_and_sange" then rank = i end
		end
	end
	if rank > 3 and parent == "item_kaya_and_sange"
		and not route.meta.item_dc_trident and not route.meta.item_sange_and_yasha
		and B.same_count(counts, "item_kaya") == 0 and not B.wanted(name) then
		mult, tag, is_core = math.min(mult, 1.0), "part->kaya_and_sange/optional", false
	else
		mult, tag = B.ehp_survival_boost(name, mult, tag, surv_owned)
	end
	mult = B.run_synergy_mult(name, mult)
	mult, tag = B.route_mult(name, mult, tag, prof, counts)
	local favor_surv = ui.survivability ~= nil and ui.survivability:Get() == true
	if favor_surv and B.SURVIVAL[name] and mult >= 0.90 then
		local owned_n = 0
		for _, cnt in pairs(counts or {}) do owned_n = owned_n + cnt end
		if (surv_owned or 0) == 0 and owned_n >= 1 then
			mult = mult * 1.09
		elseif (surv_owned or 0) == 1 then
			mult = mult * 1.04
		end
	end
	mult = B.history_mult(name, mult)
	return mult, tag, is_core
end

