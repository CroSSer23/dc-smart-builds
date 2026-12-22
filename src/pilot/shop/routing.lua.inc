B.ROUTE_RANGED_ONLY = B.word_set("hydras_breath dc_ballista")
B.ROUTE_MELEE_ONLY = B.word_set("echo_sabre bfury")
B.ROUTE_MELEE_HEROES = {axe = true, dark_seer = true, dawnbreaker = true, kez = true, kunkka = true, largo = true,
	legion_commander = true, marci = true, mars = true, shredder = true, spirit_breaker = true, ursa = true, void_spirit = true}

function B.route_reject(id, bias)
	if not bias or not id or not B.hero_route(bias.hero) then return false end
	local h = bias.hero
	local melee = B.ROUTE_MELEE_HEROES[h]
	if h ~= "troll_warlord" and ((melee and B.ROUTE_RANGED_ONLY[id]) or (not melee and B.ROUTE_MELEE_ONLY[id])) then return true end
	if bias.caster and B.word_set(B.ROUTE_ATTACK_ONLY)[id] then return true end
	if h == "axe" and (id == "item_greater_crit" or id == "item_lesser_crit" or id == "item_maelstrom" or id == "item_mjollnir") then return true end
	if B.hero_route(h).weight >= 0.76 and B.word_set(B.ROUTE_SPELL_ONLY)[id] then return true end
	return false
end

function B.route_skip(o, partial)
	local id = o.item
	local bias = B.build_bias()
	if not bias or not id then return false end
	local avoid = B.route_reject(id, bias) or B.route_reject(o.part_item, bias)
		or (partial and bias.caster and (id == "item_dc_trident" or id == "item_trident"))
	if not avoid or o.is_ach_relic or o.is_ach_relic_part or B.keep_pin(o)
		or B.wanted(id) or (o.part_item and B.wanted(o.part_item)) or B.target_relic(id) then return false end
	return true
end

function B.trident_part(c, o, counts)
	local p = c and c.six
	local id = o.item
	if not (id == "item_yasha" or id == "item_kaya" or id == "item_sange") then return end
	if not (p and p.flexible and p.meta and (p.meta.item_dc_trident == 2 or p.by.item_dc_trident))
		or o.aug_fit == "curse" or B.purchase_block("item_dc_trident") then return end
	counts = counts or p.counts
	if B.same_count(counts, "item_dc_trident") > 0 then return end
	local need, missing = false, 0
	for _, key in ipairs(B.recipe_parts("item_dc_trident", counts)) do
		if not key:find("^item_recipe_") and B.same_count(counts, key) == 0 then
			if key == id then need = true end
			missing = missing + 1
		end
	end
	if not need then return end
	return missing == 1 and "finish" or "hold"
end

function B.route_blocked(c, o, counts, partial)
	if not B.route_skip(o, partial) then return false end
	return not B.trident_part(c, o, counts)
end

function B.plan_allows(c, o, counts)
	return not B.sustain_conflict(c and c.six, o.item, counts or shop.counts)
end

function B.plan_rank(c, o)
	local p = c and c.six
	if not p or not o.item or o.aug_fit == "curse" or o.defer then return 0 end
	if not p.by[o.item] and B.is_raw_component(o.item) then return 0 end
	local row = p.by[o.item] or p.path[o.item]
	if not row then return 0 end
	if row.done then return 0 end
	return (row == p.next and 8 or 0) + 7 - (row.index or 7)
end
