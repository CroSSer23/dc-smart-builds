function B.affix_fit(aug)
	local key = ((B.affix_name(aug) or aug.ability or ""):lower():gsub("^item_dark_carnival_affix_", ""))
	local gain, mul = 0, 1
	local a = B.build_bias()
	if a then
		local tok = key:match("^" .. a.hero .. "_(%w+)")
		local kind = tok and B.skill_axes()[a.hero .. "_" .. tok]
		if kind then
			local attack = kind == "hit" or kind == "speed"
			if (attack and a.focus == "attack") or (not attack and a.focus == "spell") then gain = 0.08 end
		end
		for prefix in pairs(a.linked) do
			if key:sub(1, #prefix) == prefix then gain = 0.28 break end
		end
		if a.hero == "mirana" then
			if key:find("^mirana_leap_") then gain = gain + 0.12 end
			if key:find("^mirana_celestial_") and a.held.sunburst_quiver then gain = 0.28 end
		end
		for relic in pairs(a.held) do
			if key:find("relic_" .. relic .. "_", 1, true) == 1 then gain = 0.33 break end
		end
		mul = B.hw_affix(key, a)
	end
	local bp = B.bp_plan()
	local route = bp and bp.bp_route
	if route and B.prefix_match(key, route.skill) then
		local conf = bp.confidence
		gain = math.max(gain, 0.22 * conf) + 0.06 * conf
	end
	return (1 + gain) * mul
end

function B.repeat_part(name, counts)
	if not B.REPEAT_CRAFT[name] or B.same_count(counts, name) ~= 1 or B.same_count(counts, "item_dc_vambrace") > 0 then return false end
	return B.plan_index("item_dc_vambrace") ~= nil or B.target_relic_part(name, counts) == "item_dc_vambrace"
end

function B.bp_plan()
	if not (ui.bp_src and ui.bp_src:Get() == 1) then return nil end
	local hero = Heroes.GetLocal()
	if not hero then return nil end
	local c = B.bp_cache
	local now = os.clock()
	if c and c.hero == hero and (c.locked or now < c.retry) then return c.plan end
	local hk = hero_key()
	local routes = BP and BP.heroes and BP.heroes[hk]
	if not (routes and routes[1]) then
		B.bp_cache = {hero = hero, locked = true}
		return nil
	end
	local pick = B.pick_meta(routes, hk, hero, c and c.hero == hero and c or nil)
	local tries = (c and c.hero == hero and c.tries or 0) + 1
	local locked = false
	for _, sh in ipairs(B.owned_affixes(hero)) do
		if B.prefix_match(sh, pick.skill) then locked = true break end
	end
	if not locked then
		local want, spent = {}, 0
		for _, n in ipairs(pick.core or {}) do want["item_" .. n] = true end
		for slot = 0, 8 do
			local it = NPC.GetItemByIndex(hero, slot)
			local nm = it and Ability.GetName(it)
			if nm and want[nm] then spent = spent + B.item_cost(nm, 0) end
		end
		locked = spent >= 2500
	end
	if c and c.hero == hero and c.route == pick then
		c.tries, c.retry, c.locked = tries, now + 3, locked
	else
		local base = HERO_PLAN[hk] or {}
		local items, seen, souv = {}, {}, {}
		local function add(n)
			local id = type(n) == "string" and ("item_" .. n) or nil
			if id and ITEM_DATA[id] and not seen[id] then
				seen[id] = true
				items[#items + 1] = id
			end
		end
		add(pick.boots)
		for _, n in ipairs(pick.open or {}) do
			if not B.is_raw_component("item_" .. n) then add(n) end
		end
		for _, n in ipairs(pick.core or {}) do add(n) end
		for i, n in ipairs(pick.souv or {}) do souv[n] = souv[n] or i end
		local n = pick.n or 0
		local confidence = pick.d and 0.65 + 0.35 * n / (n + 500) or 0.55
		c = {hero = hero, route = pick, tries = tries, retry = now + 3, locked = locked, souv = souv,
			plan = #items > 0 and {items = items, abilities = base.abilities or {}, attacker = base.attacker,
				bp_route = pick, confidence = confidence} or nil}
		B.bp_cache = c
	end
	if not c.logged then
		c.logged = true
		Log.Write(string.format("[Build] Battlepass route %s n=%d", tostring(pick.skill), pick.n or 0))
	end
	return c.plan
end

function B.bp_souv(relic)
	return relic and B.bp_plan() and B.bp_cache.souv[relic] or nil
end

function B.item_cost(name, fallback)
	local d = name and ITEM_DATA[name]
	if not d then return fallback or 0 end
	if d.c and d.c > 0 then return d.c end
	local sum = 0
	for _, p in ipairs(d.parts or {}) do
		local pd = ITEM_DATA[p]
		if pd and pd.c and pd.c > 0 then sum = sum + pd.c end
	end
	return sum > 0 and sum or (fallback or 0)
end

B.SEMI_COMPONENTS = {
	item_soul_booster = true, item_pers = true, item_oblivion_staff = true,
	item_cornucopia = true, item_headdress = true, item_buckler = true,
	item_ring_of_basilius = true, item_voodoo_mask = true, item_pavise = true,
}

B.KEY_RAW_COMPONENTS = {
	item_point_booster = true, item_vitality_booster = true, item_energy_booster = true,
	item_tiara_of_selemene = true, item_relic = true, item_mystic_staff = true,
	item_reaver = true, item_eagle = true, item_hyperstone = true,
	item_platemail = true, item_talisman_of_evasion = true, item_demon_edge = true,
	item_mithril_hammer = true, item_ultimate_orb = true, item_lifesteal = true,
	item_ogre_axe = true, item_blade_of_alacrity = true, item_staff_of_wizardry = true,
	item_diadem = true, item_claymore = true, item_broadsword = true,
	item_javelin = true, item_blitz_knuckles = true, item_helm_of_iron_will = true,
}

function B.is_raw_component(name)
	local d = name and ITEM_DATA[name]
	if not d then return false end
	return (not d.parts or #d.parts == 0) and not B.STANDALONE_NO_PARTS[name] and not d.boots
end

function B.is_semi_component(name)
	return B.is_raw_component(name) or (name ~= nil and B.SEMI_COMPONENTS[name] == true)
end

B.SAME_NORM = {}
function B.norm_item(n)
	local r = B.SAME_NORM[n]
	if not r then
		r = n:gsub("^item_dc_", "item_")
		B.SAME_NORM[n] = r
	end
	return r
end

function B.same_item(a, b)
	if not a or not b then return false end
	if a == b then return true end
	return B.norm_item(a) == B.norm_item(b)
end

function B.same_count(counts, name)
	if not (counts and name) then return 0 end
	local n = counts[name] or 0
	if n > 0 or type(name) ~= "string" then return n end
	local base = B.norm_item(name)
	n = counts[base] or 0
	if n > 0 then return n end
	n = counts[(base:gsub("^item_", "item_dc_", 1))] or 0
	return n > 0 and n or 0
end

function B.recipe_parts(id, counts, candidate)
	local d = ITEM_DATA[id]
	local variants = B.RECIPE_VARIANTS[id]
	if not variants or not d or not d.parts then return d and d.parts or {} end
	local best, complete, paid, preferred, key
	local stock = counts or {}
	local function consider(parts, tag)
		local used, full, cost, match = {}, true, 0, false
		for _, part in ipairs(parts) do
			if not part:find("^item_recipe_") then
				local n = (used[part] or 0) + 1
				used[part] = n
				if not counts and stock[part] == nil then stock[part] = B.count_owned(part) end
				local have = B.same_count(stock, part)
				if have >= n then cost = cost + B.item_cost(part, 0) else full = false end
				if candidate and B.same_item(part, candidate) then match = true end
			end
		end
		if best then
			if full ~= complete then
				if not full then return end
			elseif cost ~= paid then
				if cost < paid then return end
			elseif match ~= preferred then
				if not match then return end
			elseif tag >= key then return end
		end
		best, complete, paid, preferred, key = parts, full, cost, match, tag
	end
	consider(d.parts, "")
	for tag, parts in pairs(variants) do consider(parts, tag) end
	return best
end

function B.is_part_of(part, parent, depth, counts)
	depth = depth or 1
	if depth > 4 or not (part and parent) then return false, nil end
	local d = ITEM_DATA[parent]
	if not (d and d.parts) then return false, nil end
	local parts = B.recipe_parts(parent, counts, part)
	for _, p in ipairs(parts) do
		if B.same_item(p, part) then return true, depth end
	end
	if depth < 4 then
		for _, p in ipairs(parts) do
			if not p:find("^item_recipe_") then
				local ok, found_d = B.is_part_of(part, p, depth + 1, counts)
				if ok then return true, found_d end
			end
		end
	end
	return false, nil
end

B.DUAL_SWORDS = {item_yasha_and_kaya = true, item_kaya_and_sange = true, item_sange_and_yasha = true}

function B.part_wanted(name)
	for _, id in ipairs(plan().items or {}) do
		if B.same_item(id, name) then return true end
		for _, p in ipairs(B.recipe_parts(id, nil, name)) do
			if p == name then return true end
		end
	end
	return false
end

function B.plan_index(name)
	local list = plan().items or {}
	for i, it in ipairs(list) do
		if B.same_item(it, name) then return i end
	end
	return nil
end

function B.alias_lookup(rows, name)
	if not (rows and name) then return nil end
	local hit = rows[name]
	if hit ~= nil or type(name) ~= "string" then return hit end
	local base = B.norm_item(name)
	hit = rows[base]
	if hit ~= nil then return hit end
	return rows[(base:gsub("^item_", "item_dc_", 1))]
end

function B.path_step(v, name)
	return B.alias_lookup(v and v.path, name)
end

function B.smart_step(v, name)
	return B.alias_lookup(v and v.smart_core, name)
end

function B.item_stat(v, name)
	return B.alias_lookup(v and v.items, name)
end

function B.best_t3_boot_wr(v)
	if not (v and v.items) then return nil, nil end
	local games = (v.data and v.data.games) or 0
	local bwr = (v.data and v.data.wr) or 0.5
	local min_n = math.max(25, math.floor(games * 0.05))
	local best_sc, best_wr, best_nm = nil, nil, nil
	for nm, it in pairs(v.items) do
		local id = ITEM_DATA[nm]
		local n = it.n or 0
		local rate = it.rate or 0
		if id and id.boots and B.item_cost(nm, 0) >= 2400 and n >= min_n and rate >= 0.08 and it.wr then
			local post_wr = (it.wr * n + bwr * 80.0) / (n + 80.0)
			local pr = math.min(rate, 0.60) / 0.60
			local wr_norm = math.max(-1, math.min(1, (post_wr - 0.5) / 0.20))
			local sc = wr_norm * 0.60 + pr * 0.40
			if (not best_sc) or sc > best_sc then
				best_sc, best_wr, best_nm = sc, post_wr, nm
			end
		end
	end
	return best_wr, best_nm
end

function B.caster_pair(name, counts)
	if name ~= "item_sange" and name ~= "item_kaya" then return false end
	local bias = B.build_bias()
	if strip_dc(hero_key()) ~= "oracle" and not (bias and bias.caster) then return false end
	if B.wanted("item_dc_trident") or B.wanted("item_sange_and_yasha") or B.wanted("item_yasha_and_kaya")
		or B.purchase_block("item_kaya_and_sange") then return false end
	for _, id in ipairs({"item_sange_and_yasha", "item_yasha_and_kaya", "item_kaya_and_sange", "item_dc_trident"}) do
		if B.same_count(counts or {}, id) > 0 then return false end
	end
	return true
end

function B.core_part_of(name, v, counts)
	if B.caster_pair(name, counts) then return "item_kaya_and_sange", 0.5, 1, false end
	local best_parent, best_share, best_depth, best_boot = nil, 0, 99, false
	local owned_boot_name, owned_boot_c = nil, 0
	for on, cnt in pairs(counts or {}) do
		if cnt > 0 then
			local od = ITEM_DATA[on]
			if od and od.boots then
				local oc = B.item_cost(on, 0)
				if oc > owned_boot_c then owned_boot_name, owned_boot_c = on, oc end
			end
		end
	end
	local function consider(cname, sh)
		if B.same_count(counts, cname) > 0 or B.dazzle_crit(cname) then return end
		if B.route_skip({item = cname, part_item = name}, true) then return end
		local ok, depth = B.is_part_of(name, cname, 1, counts)
		if not ok then return end
		local cd = ITEM_DATA[cname]
		if cd and cd.offer_only then return end
		local is_boot = cd and cd.boots == true or false
		if is_boot and owned_boot_c >= 900 and owned_boot_name and not B.is_part_of(owned_boot_name, cname, 1, counts) then
			return
		end
		local eff = sh * (depth == 1 and 1.0 or (depth == 2 and 0.62 or 0.40)) + (is_boot and 0.08 or 0)
		local cur_eff = best_share * (best_depth == 1 and 1.0 or (best_depth == 2 and 0.62 or 0.40)) + (best_boot and 0.08 or 0)
		if not best_parent or eff > cur_eff then
			best_parent, best_share, best_depth, best_boot = cname, sh, depth, is_boot
		end
	end
	local has_brain = v and v.data and (v.data.games or 0) >= 20
	local bwr = (v and v.data and v.data.wr) or 0.5
	if v and v.path then
		for cname, step in pairs(v.path) do
			consider(cname, step.share or 0.35)
		end
	end
	if v and v.smart_core then
		for cname, sc in pairs(v.smart_core) do
			if (sc.rank or 99) <= 9 and (sc.rate or 0) >= 0.08 and B.item_cost(cname, 0) >= 2200 then
				local supp_skip = B.SUPPORT_AURA[cname]
					and not (v.path and B.path_step(v, cname))
					and not ((sc.rank or 99) <= 3 and (sc.rate or 0) >= 0.16 and (sc.delta or 0) >= 0.07)
				if not supp_skip then
					local eff_sh = math.max(0.20, (sc.rate or 0) * 1.10 + B.clamp((sc.safe_delta or sc.delta or 0) * 1.10, 0.02, 0.22) - ((sc.rank or 1) - 1) * 0.018)
					consider(cname, eff_sh)
				end
			end
		end
	end
	if v and v.items then
		local games_v = (v.data and v.data.games) or 0
		local min_inum = math.max(22, math.floor(games_v * 0.05))
		for cname, it in pairs(v.items) do
			local irate = it.rate or 0
			local inum = it.n or 0
			local iwr = it.wr
			local delta = iwr and ((iwr - bwr) * (inum / (inum + 80.0))) or 0
			local supp_skip = B.SUPPORT_AURA[cname] and not (v.path and B.path_step(v, cname))
			if not supp_skip and B.item_cost(cname, 0) >= 2200 and inum >= min_inum
				and irate >= 0.10 and delta >= 0.015 then
				local eff_sh = irate + B.clamp(delta * 0.95, 0, 0.22)
				consider(cname, eff_sh)
			end
		end
	end
	for i, cname in ipairs(plan().items or {}) do
		local supp_skip = has_brain and B.SUPPORT_AURA[cname] and not (v and v.path and B.path_step(v, cname))
		if not supp_skip then
			local sh = has_brain
				and math.max(0.14, 0.28 - (i - 1) * 0.025)
				or math.max(0.28, 0.52 - (i - 1) * 0.04)
			consider(cname, sh)
		end
	end
	return best_parent, best_share, best_depth, best_boot
end

