B.REMOVED_742 = {
	item_javelin = true,
	item_helm_of_the_overlord = true,
}

B.BOOT_SIBLING_BRANCH = {
	item_ancient_janggo = "tranquil",
	item_mekansm = "arcane",
	item_dc_vambrace = "treads",
}
function B.owned_boot_branch(counts)
	if not counts then return nil, false end
	for on, cnt in pairs(counts) do
		if cnt > 0 then
			if on == "item_guardian_greaves" or on == "item_boots_of_bearing" or on == "item_dc_boots_of_bearing"
				or on == "item_berserkers_sabatons" or on == "item_slippers_of_the_abyss"
				or on == "item_dc_mistwoods_striders" or on == "item_dc_crusaders_sabatons" or on == "item_dc_demolitionists_boots"
				or on == "item_treads_of_ermacor" or on == "item_dc_force_boots" or on == "item_travel_boots_2" then
				return "t3_done", true
			end
		end
	end
	for on, cnt in pairs(counts) do
		if cnt > 0 then
			if on == "item_arcane_boots" then return "arcane", false end
			if on == "item_tranquil_boots" or on == "item_dc_tranquil_boots" then return "tranquil", false end
			if on == "item_phase_boots" then return "phase", false end
			if on == "item_power_treads" then return "treads", false end
			if on == "item_travel_boots" then return "travel", false end
		end
	end
	return nil, false
end
B.NON_STACK_BASE = {
	item_dragon_lance = {"item_hydras_breath", "item_hurricane_pike", "item_dc_ballista", "item_abyssal_blade"},
	item_specialists_array = {"item_hydras_breath"},
	item_lesser_crit = {"item_greater_crit", "item_bloodthorn"},
	item_maelstrom = {"item_mjollnir", "item_gungir"},
	item_basher = {"item_abyssal_blade"},
	item_echo_sabre = {"item_harpoon"},
	item_sange = {"item_sange_and_yasha", "item_kaya_and_sange", "item_dc_trident"},
	item_yasha = {"item_sange_and_yasha", "item_yasha_and_kaya", "item_dc_trident"},
	item_kaya = {"item_kaya_and_sange", "item_yasha_and_kaya", "item_dc_trident"},
}
function B.has_finished_parent_of(name, counts)
	local list = name and counts and B.NON_STACK_BASE[name]
	if not list then return nil end
	for _, p in ipairs(list) do
		if B.same_count(counts, p) > 0 then return p end
	end
	return nil
end
function B.phase_sub_branch(counts)
	if not counts or B.owned_boot_branch(counts) == "t3_done" then return nil end
	local slippers_off = B.purchase_block("item_slippers_of_the_abyss") ~= nil
	if slippers_off and strip_dc(hero_key()) == "snapfire" and B.owned_boot_branch(counts) == "phase" then return "sabatons" end
	local has_mom = B.same_count(counts, "item_mask_of_madness") > 0
	local has_arm = B.same_count(counts, "item_armlet") > 0
	if has_mom and not has_arm and not slippers_off then return "slippers" end
	if has_arm and not has_mom then return "sabatons" end
	return nil
end
function B.is_wrong_boot_sibling(name, branch, counts)
	if not branch or not name then return false end
	local req = B.BOOT_SIBLING_BRANCH[name]
	if req then return branch == "t3_done" or branch ~= req end
	local sub = counts and B.phase_sub_branch(counts)
	if name == "item_mask_of_madness" or name == "item_armlet" then
		if sub == (name == "item_armlet" and "slippers" or "sabatons") then return true end
		if B.plan_index(name) then return false end
		return branch == "t3_done" or branch == "arcane" or branch == "tranquil" or branch == "treads"
	end
	if name == "item_berserkers_sabatons" then return sub == "slippers" end
	if name == "item_slippers_of_the_abyss" then return sub == "sabatons" end
	return false
end

function B.owned_boots(counts)
	local id, cost = nil, 0
	for on, cnt in pairs(counts or {}) do
		local d = cnt > 0 and ITEM_DATA[on]
		if d and d.boots then
			local c = B.item_cost(on, 0)
			if c > cost then id, cost = on, c end
		end
	end
	return id, cost
end

function B.pair_upgrade_info(name, counts, v)
	if not (name and counts) then return nil, false, nil, 0 end
	if B.caster_pair(name, counts) then
		local sibling = name == "item_sange" and "item_kaya" or "item_sange"
		if B.same_count(counts, sibling) > 0 then return "item_kaya_and_sange", true, sibling, 0 end
		return nil, false, nil, 0
	end
	local is_raw = B.is_raw_component(name)
	local self_c = B.item_cost(name, 0)
	if is_raw and not (B.KEY_RAW_COMPONENTS and B.KEY_RAW_COMPONENTS[name]) and self_c < 650 then
		return nil, false, nil, 0
	end
	local owned_boot, owned_boot_c = B.owned_boots(counts)
	local function eval_parent(cname)
		if not cname or B.NEVER_BUY[cname] or B.EARLY_JUNK[cname] or B.REMOVED_742[cname] then return false end
		if B.route_skip({item = cname, part_item = name}, true) then return false end
		if cname == "item_trident" and ITEM_DATA.item_dc_trident then return false end
		if B.same_count(counts, cname) > 0 then return false end
		local d = ITEM_DATA[cname]
		if not (d and d.parts and #d.parts >= 2) or d.offer_only then return false end
		if d.boots and owned_boot_c >= 900 and owned_boot and not B.is_part_of(owned_boot, cname, 1, counts) then
			return false
		end
		local rem = {}
		for k, cnt in pairs(counts) do if cnt > 0 then rem[k] = cnt end end
		local matched_self = false
		local has_real_sib, best_sib, best_sib_c = false, nil, 0
		local missing_other, has_recipe = 0, false
		for _, p in ipairs(B.recipe_parts(cname, counts, name)) do
			if p:find("^item_recipe_") then
				has_recipe = true
			elseif not matched_self and B.same_item(p, name) then
				matched_self = true
			else
				local found_k = nil
				for ok, ocnt in pairs(rem) do
					if ocnt > 0 and B.same_item(ok, p) then found_k = ok; break end
				end
				if found_k then
					rem[found_k] = rem[found_k] - 1
					local pc = B.item_cost(p, 0)
					if not B.is_raw_component(p) and pc >= 900 then
						has_real_sib = true
						if pc > best_sib_c then best_sib, best_sib_c = p, pc end
					end
				else
					missing_other = missing_other + 1
				end
			end
		end
		if not (matched_self and has_real_sib) then return false end
		if is_raw and missing_other > 0 then return false end
		local auto_comb = (missing_other == 0) and (not has_recipe)
		return true, auto_comb, best_sib, missing_other, (d.c or B.item_cost(cname, 0)), best_sib_c
	end
	local has_brain = v and v.data and (v.data.games or 0) >= 20
	local bwr = (v and v.data and v.data.wr) or 0.5
	local best_p, best_auto, best_sib, best_miss, best_rank = nil, false, nil, 99, -1
	local function consider(cname, tier_score)
		local ok, auto_comb, sib, miss, pc = eval_parent(cname)
		if not ok then return end
		local rk = tier_score + (auto_comb and 4000 or 0) - miss * 600 + (pc or 0) * 0.05
		if rk > best_rank then
			best_p, best_auto, best_sib, best_miss, best_rank = cname, auto_comb, sib, miss, rk
		end
	end
	if v and v.path then
		for cname in pairs(v.path) do consider(cname, 3000) end
	end
	if v and v.smart_core then
		for cname, sc in pairs(v.smart_core) do
			local supp_skip = B.SUPPORT_AURA[cname] and not (v.path and B.path_step(v, cname))
			if not supp_skip and (sc.rank or 99) <= 10 then
				consider(cname, 2600 - (sc.rank or 1) * 40)
			end
		end
	end
	if v and v.items then
		for cname, it in pairs(v.items) do
			local supp_skip = B.SUPPORT_AURA[cname] and not (v.path and B.path_step(v, cname))
			local delta = it.wr and (it.wr - bwr) * ((it.n or 0) / ((it.n or 0) + 30)) or 0
			if not supp_skip and (it.n or 0) >= 8 and (it.rate or 0) >= 0.05 and delta >= -0.04 then
				consider(cname, 2000 + (it.rate or 0) * 400)
			end
		end
	end
	for _, cname in ipairs(plan().items or {}) do
		local supp_skip = has_brain and B.SUPPORT_AURA[cname] and not (v and v.path and B.path_step(v, cname))
		if not supp_skip then consider(cname, 1800) end
	end
	if not best_p then
		for cname, pd in pairs(ITEM_DATA) do
			local pc = (pd and pd.c) or 0
			if pd and pd.parts and pc >= 3400 and not (B.SUPPORT_AURA[cname] and cname ~= "item_guardian_greaves" and not (v and v.path and B.path_step(v, cname))) then
				local ok, auto_comb, sib, miss, _, sib_c = eval_parent(cname)
				if ok and (auto_comb or (miss == 0 and (sib_c or 0) >= 1200 and pc >= (sib_c or 0) + 1200)) then
					consider(cname, 1000)
				end
			end
		end
	end
	return best_p, best_auto, best_sib, best_miss
end

