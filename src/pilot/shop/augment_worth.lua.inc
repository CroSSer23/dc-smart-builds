augment_worth = function(aug, host, prof, v, state)
	local w, main, great = B.augment_worth_raw(aug, host, prof, v, state)
	if (aug.rarity or 1) < 0 then return w, main, great end
	local id = aug.ability or ""
	if id:find("extra_charge", 1, true) and B.kunkka_sabre()
		and (host == "item_echo_sabre" or (host == nil and B.count_owned("item_echo_sabre") > 0)) then
		aug.fit = "great"
		return math.max(w, 3200), main, true
	end
	if w <= 0 or id:find("stat_bonus", 1, true) or id:find("active_bonus", 1, true) or id:find("extra_charge", 1, true) or id:find("support", 1, true) then
		return w, main, great
	end
	return w * B.affix_fit(aug), main, great
end

local function shard_worth()
	if B.shard_bought_at then return 0, S.why_have_shard end
	local hero = Heroes.GetLocal()
	if hero and (NPC.GetItem(hero, "item_aghanims_shard", true) or NPC.GetItem(hero, "item_aghanims_shard_roshan", true)
		or (NPC.HasShard and NPC.HasShard(hero)) or NPC.HasModifier(hero, "modifier_item_aghanims_shard")
		or NPC.HasModifier(hero, "modifier_item_aghanims_shard_consumed")) then return 0, S.why_have_shard end
	local targets = SHARD_OF[hero_key()]
	if not targets then return 1400, nil end
	local factor, best = 0.8, targets[1]
	for _, ability in ipairs(targets) do
		local f = ability_factor(hero_key() .. "_" .. ability)
		if f and f > factor then factor, best = f, ability end
	end
	return 1400 * factor, title_case((best:gsub("_", " ")))
end

function B.shard_option(o)
	local worth
	worth, o.note = shard_worth()
	if worth > 0 and B.plan_index(o.item) then worth = math.max(worth, 1750) end
	o.tag = "shard"
	o.worth = function() return worth end
	o.apply = function() end
	return o
end

B.CAP_EXEMPT = {
	item_dark_carnival_health_potion = true,
	item_dark_carnival_mana_potion = true,
	item_dark_carnival_goblins_greed_bag_of_gold = true,
	item_dark_carnival_fragile_egg = true,
	item_dark_carnival_socket_tool_upgrade = true,
	item_dark_carnival_socket_tool_duplicate = true,
	item_dark_carnival_socket_tool_extract = true,
	item_dark_carnival_socket_tool_cleanse = true,
	item_dark_carnival_aghanims_tome = true,
	item_dark_carnival_tome_of_aghanim = true,
	item_aghanims_shard = true,
	item_tango = true,
	item_tango_single = true,
	item_flask = true,
	item_clarity = true,
	item_enchanted_mango = true,
	item_faerie_fire = true,
	item_greater_faerie_fire = true,
	item_cheese = true,
	item_block_of_cheese = true,
	item_royale_with_cheese = true,
	item_aegis = true,
	item_refresher_shard = true,
	item_tpscroll = true,
	item_bottle = true,
	item_blood_grenade = true,
	item_dust = true,
	item_smoke_of_deceit = true,
	item_ward_observer = true,
	item_ward_sentry = true,
	item_ward_dispenser = true,
	item_famango = true,
	item_great_famango = true,
	item_greater_famango = true,
	item_madstone_bundle = true,
	item_furion_gold_bag = true,
	item_halloween_candy_corn = true,
}

function B.current_round()
	if not Engine.IsInGame() or Engine.GetLevelNameShort() ~= "camp" then return 0 end
	local sh = __require("assets.dc_shared")
	local t = os.clock()
	if not (B._gm and Entities.Contains(B._gm)) and t >= (B._gm_scan or 0) then
		B._gm_scan = t + 4
		B._gm, B._plan_pref_hk, B._plan_prefs = nil, nil, nil
		for _, e in pairs(__require("assets.dc_fight").entities()) do
			if Entities.Contains(e) and Entity.GetClassName(e) == "CDOTA_DarkCarnival_GameMode" then B._gm = e break end
		end
	end
	local r = (B._gm and Entities.Contains(B._gm)) and Entity.GetField(B._gm, "m_nCurrentRoundNumber") or nil
	if type(r) == "number" and r > 0 then
		if sh then sh.round_num = r end
		return r
	end
	return sh and type(sh.round_num) == "number" and sh.round_num or 0
end

function B.is_final_shop()
	return B.current_round() >= 13
end

function B.is_late_shop()
	return B.current_round() >= 10
end

function B.max_items_cap()
	return 6
end

function B.is_cap_item(name, item_ent)
	if not name or name == "" then return false end
	if B.CAP_EXEMPT[name] then return false end
	if name:find("^item_dark_carnival_relic_")
		or name:find("^item_dark_carnival_affix_")
		or name:find("^item_dark_carnival_souvenir_")
		or name:find("^item_dark_carnival_enchantment")
		or name:find("^item_dark_carnival_.*scroll")
		or name:find("^item_dc_.*scroll")
		or name:find("^item_dark_carnival_.*potion")
		or name:find("^item_dark_carnival_.*socket_tool")
		or name:find("^item_dark_carnival_.*tome")
		or name:find("^item_dc_.*tome")
		or name:find("^item_tome_")
		or name:find("^item_tier%d+_token")
		or name:find("^item_recipe_") then
		return false
	end
	if item_ent then
		local ok_r, is_rec = pcall(Item.IsRecipe, item_ent)
		if ok_r and is_rec then return false end
	end
	return true
end

function B.socket_host(name)
	return name ~= nil and name ~= "" and name ~= "item_moon_shard" and name ~= "item_ultimate_scepter_roshan"
		and name ~= "item_dark_carnival_fragile_egg" and name ~= "item_dark_carnival_souvenir_activator"
		and B.is_cap_item(name)
end

function B.owned_cap_count(state)
	if state and state.cap_items ~= nil then return state.cap_items end
	local hero = Heroes.GetLocal()
	if not hero then return 0 end
	local n = 0
	for slot = 0, 5 do
		local it = NPC.GetItemByIndex(hero, slot)
		if it and B.is_cap_item(Ability.GetName(it), it) then
			n = n + 1
		end
	end
	return n
end

function B.has_pending_upgrades(state, v)
	local counts = state and state.counts
	if not counts then return false, 0 end
	local bwr = (v and v.data and v.data.wr) or 0.5
	local upg_cnt = 0
	local boot_br = B.owned_boot_branch(counts)
	for owned, cnt in pairs(counts) do
		if cnt > 0 and B.is_cap_item(owned) then
			local oc = B.item_cost(owned, 0)
			local od = ITEM_DATA[owned]
			local is_boot = od and od.boots == true
			local is_raw_or_semi = B.is_raw_component(owned) or (B.SEMI_COMPONENTS and B.SEMI_COMPONENTS[owned] == true)
			local found_upg = false
			for parent, pd in pairs(ITEM_DATA) do
				if parent ~= owned and pd and not pd.offer_only and pd.parts and #pd.parts > 0
					and not B.NEVER_BUY[parent] and not B.EARLY_JUNK[parent]
					and not (B.REMOVED_742 and B.REMOVED_742[parent])
					and not (parent == "item_trident" and ITEM_DATA.item_dc_trident) then
					local pc = B.item_cost(parent, 0)
					if pc > oc + 250 then
						local boot_conflict = pd.boots == true and boot_br ~= nil
							and (B.is_wrong_boot_sibling(owned, boot_br, counts) or B.is_wrong_boot_sibling(parent, boot_br, counts))
						local uses_owned = false
						if not boot_conflict then
							for _, part in ipairs(B.recipe_parts(parent, counts, owned)) do
								if B.same_item(part, owned) then uses_owned = true; break end
							end
						end
						if uses_owned then
							local in_path = v and v.path and B.path_step(v, parent) ~= nil
							local in_smart = v and v.smart_core and B.smart_step(v, parent) ~= nil
							local in_plan = B.plan_index(parent) ~= nil
							local it = v and B.item_stat(v, parent)
							local solid_stat = it and (it.n or 0) >= 20 and (it.rate or 0) >= 0.08
								and (it.wr or 0) >= bwr - 0.025
							local boot_upg = (is_boot or owned == "item_mask_of_madness" or owned == "item_armlet") and pd.boots == true and pc >= 2400
							if in_path or in_smart or in_plan or solid_stat or boot_upg or (is_raw_or_semi and pc >= 2000) or (oc < 2400 and pc >= 3400) then
								found_upg = true
								break
							end
						end
					end
				end
			end
			if found_upg then upg_cnt = upg_cnt + 1 end
		end
	end
	return upg_cnt > 0, upg_cnt
end

function B.build_phase(state, v)
	if state and state._ph then return state._ph, state._ph_n end
	local ph, n = "affixes", 0
	if B.owned_cap_count(state) < B.max_items_cap() then
		ph = "build"
	else
		local has_upg, upg_cnt = B.has_pending_upgrades(state, v)
		if has_upg then ph, n = "upgrade", upg_cnt end
	end
	if state then state._ph, state._ph_n = ph, n end
	return ph, n
end

function B.effective_owned_parts(offer, counts)
	local row_n = 0
	local inv_n = 0
	local rem = {}
	if counts then
		for k, v in pairs(counts) do if v > 0 then rem[k] = v end end
	end
	for _, pt in ipairs((offer and offer.parts) or {}) do
		if pt.owned then row_n = row_n + 1 end
		if pt.item and not pt.recipe and counts then
			for oname, cnt in pairs(rem) do
				if cnt > 0 and B.same_item(oname, pt.item) then
					rem[oname] = cnt - 1
					inv_n = inv_n + 1
					break
				end
			end
		end
	end
	return math.max(row_n, inv_n)
end

local ACH = __require("assets.dc_ach")

function B.relic_part_map()
	local n = 0
	for _ in pairs(ACH.RELIC_ITEMS) do n = n + 1 end
	if B._relic_part_map and B._relic_part_map_n == n then return B._relic_part_map end
	local map = {}
	for relic in pairs(ACH.RELIC_ITEMS) do
		local rd = ITEM_DATA[relic]
		if rd and type(rd.parts) == "table" then
			local seen_p = {}
			local rows = {rd.parts}
			for _, row in pairs(B.RECIPE_VARIANTS[relic] or {}) do rows[#rows + 1] = row end
			for _, row in ipairs(rows) do
				for _, p in ipairs(row) do
					if not p:find("^item_recipe_") and not seen_p[p] then
						seen_p[p] = true
						local lst = map[p]
						if not lst then lst = {}; map[p] = lst end
						lst[#lst + 1] = relic
					end
				end
			end
		end
	end
	B._relic_part_map, B._relic_part_map_n = map, n
	return map
end

function B.target_relic_part(item, counts)
	if not (ACH.relic_mode() and item) then return nil, 0, 0 end
	if item:find("^item_recipe_") or B.NEVER_BUY[item] then return nil, 0, 0 end
	local rmap = B.relic_part_map()
	local rel_list = rmap[item]
	if not rel_list then
		local alt = item:find("^item_dc_") and ("item_" .. item:sub(9)) or nil
		rel_list = alt and rmap[alt] or nil
		if not rel_list then return nil, 0, 0 end
	end
	local best_relic, best_sib, best_tot = nil, -1, 99
	for _, relic in ipairs(rel_list) do
		local owned_rel = counts and (B.same_count(counts, relic) > 0) or (B.count_owned(relic) > 0)
		local rd = ITEM_DATA[relic]
		if ACH.is_target_relic(relic) and not owned_rel and rd and type(rd.parts) == "table" then
			local need_this, sib_owned, non_rec = 0, 0, 0
			for _, p in ipairs(B.recipe_parts(relic, counts, item)) do
				if not p:find("^item_recipe_") then
					non_rec = non_rec + 1
					if B.same_item(p, item) then
						need_this = need_this + 1
					elseif counts and B.same_count(counts, p) > 0 then
						sib_owned = sib_owned + 1
					end
				end
			end
			local have_this = counts and B.same_count(counts, item) or B.count_owned(item)
			if need_this > 0 and have_this < need_this
				and (B.item_cost(item, 0) >= 600 or item:find("^item_dc_") or sib_owned > 0)
				and (sib_owned > best_sib or (sib_owned == best_sib and (non_rec < best_tot
					or (non_rec == best_tot and B.item_cost(relic, 0) < B.item_cost(best_relic, 0))))) then
				best_relic, best_sib, best_tot = relic, sib_owned, non_rec
			end
		end
	end
	return best_relic, math.max(0, best_sib), best_tot
end

function B.cap_allows(item, consumed_n, state, is_core, cost, has_pair, is_pinned, view)
	if not B.is_cap_item(item) then return true end
	local bp_free0 = (state and state.bp_free) or 0
	if ACH.is_target_relic(item) and B.count_owned(item) == 0
		and ((state and (state.free or 0) > 0) or bp_free0 >= 1 or B.is_final_shop()) then
		return true
	end
	local cap = B.max_items_cap()
	local cur = B.owned_cap_count(state)
	local cn = consumed_n or 0
	if cn >= 1 then return true end
	local rp_relic, rp_sib = B.target_relic_part(item, state and state.counts)
	if rp_relic and (cur < cap or (bp_free0 >= 1 and (rp_sib > 0 or item:find("^item_dc_") ~= nil))) then
		return true
	end
	if cur >= cap then
		local pair_p, auto_comb, _, miss_other = B.pair_upgrade_info(item, state and state.counts, view)
		if auto_comb then return true end
		local bp_free = (state and state.bp_free) or 0
		if cur <= cap and bp_free >= 1 and ((pair_p ~= nil and (miss_other or 0) <= 1) or has_pair) then
			return true
		end
		return false
	end
	if cur == cap - 1 then
		local d = ITEM_DATA[item]
		local full_c = B.item_cost(item, cost)
		if is_core or has_pair or is_pinned or (full_c or 0) >= 1800 or (cost or 0) >= 1800 or (d and d.boots) then
			return true
		end
		return false
	end
	return true
end

function B.count_equipped(state, name, c, item)
	if B.is_cap_item(name, item) then state.cap_items = state.cap_items + 1 end
	if B.SURVIVAL[name] and c >= 1400 then state.surv_owned = state.surv_owned + 1 end
	if c >= 1200 and not B.EARLY_JUNK[name] and not B.is_raw_component(name) then
		state.real_items = state.real_items + 1
	end
end

