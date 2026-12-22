B.HERO_ROUTES_SRC = {
	arc_warden = {72, "greater_crit mjollnir", "hydras_breath butterfly", "octarine_core ultimate_scepter", "hurricane_pike"},
	axe = {32, "ultimate_scepter shivas_guard", "assault blade_mail", "octarine_core kaya_and_sange", "heart"},
	bex = {14, "ultimate_scepter octarine_core", "ristuls_devotion guardian_greaves", "bloodstone dc_spell_prism", "shivas_guard"},
	crystal_maiden = {13, "ultimate_scepter octarine_core", "guardian_greaves kaya_and_sange", "dc_spell_prism bloodstone", "black_king_bar"},
	dark_seer = {22, "ultimate_scepter shivas_guard", "assault mjollnir", "octarine_core bloodstone", "kaya_and_sange"},
	dawnbreaker = {60, "ultimate_scepter assault", "greater_crit echo_sabre", "octarine_core shivas_guard", "heart"},
	dazzle = {19, "guardian_greaves octarine_core", "mjollnir hurricane_pike", "ultimate_scepter dc_spell_prism", "shivas_guard"},
	gyrocopter = {71, "ultimate_scepter greater_crit", "hydras_breath mjollnir", "octarine_core dc_spell_prism", "satanic"},
	hoodwink = {71, "greater_crit mjollnir", "hydras_breath butterfly", "octarine_core ultimate_scepter", "hurricane_pike"},
	invoker = {23, "ultimate_scepter octarine_core", "mjollnir greater_crit", "dc_spell_prism kaya_and_sange", "shivas_guard"},
	keeper_of_the_light = {12, "octarine_core ultimate_scepter", "guardian_greaves dc_boots_of_bearing", "dc_spell_prism kaya_and_sange", "shivas_guard"},
	kez = {82, "greater_crit ultimate_scepter", "satanic butterfly", "assault sange_and_yasha", "black_king_bar"},
	kunkka = {57, "ultimate_scepter greater_crit", "assault echo_sabre", "octarine_core dc_spell_prism", "shivas_guard"},
	largo = {10, "guardian_greaves kaya_and_sange", "heart shivas_guard", "octarine_core ultimate_scepter", "heart"},
	legion_commander = {77, "assault greater_crit", "satanic echo_sabre", "ultimate_scepter ristuls_devotion", "black_king_bar"},
	lina = {57, "ultimate_scepter yasha_and_kaya", "greater_crit hydras_breath", "octarine_core dc_spell_prism", "black_king_bar"},
	marci = {78, "ultimate_scepter greater_crit", "satanic basher", "assault echo_sabre", "black_king_bar"},
	mars = {55, "ultimate_scepter assault", "greater_crit echo_sabre", "octarine_core dc_spell_prism", "shivas_guard"},
	mirana = {64, "ultimate_scepter mjollnir", "greater_crit hydras_breath", "octarine_core dc_spell_prism", "hurricane_pike"},
	muerta = {68, "greater_crit mjollnir", "hydras_breath butterfly", "octarine_core yasha_and_kaya", "black_king_bar"},
	oracle = {10, "ultimate_scepter octarine_core", "guardian_greaves kaya_and_sange", "dc_spell_prism bloodstone", "shivas_guard"},
	shredder = {12, "kaya_and_sange ultimate_scepter", "shivas_guard guardian_greaves", "bloodstone octarine_core", "eternal_shroud"},
	snapfire = {59, "greater_crit ultimate_scepter", "hydras_breath mjollnir", "octarine_core dc_spell_prism", "hurricane_pike"},
	sniper = {85, "greater_crit hydras_breath", "mjollnir butterfly", "dc_ballista ultimate_scepter", "hurricane_pike"},
	spirit_breaker = {49, "ultimate_scepter sange_and_yasha", "assault berserkers_sabatons", "octarine_core dc_spell_prism", "shivas_guard"},
	techies = {12, "ultimate_scepter octarine_core", "kaya_and_sange shivas_guard", "dc_spell_prism bloodstone", "black_king_bar"},
	troll_warlord = {84, "greater_crit satanic", "mjollnir butterfly", "ultimate_scepter sange_and_yasha", "black_king_bar"},
	ursa = {84, "greater_crit satanic", "assault basher", "ultimate_scepter sange_and_yasha", "black_king_bar"},
	venomancer = {19, "octarine_core ultimate_scepter", "ristuls_devotion dc_boots_of_bearing", "bloodstone dc_spell_prism", "shivas_guard"},
	void_spirit = {43, "ultimate_scepter octarine_core", "greater_crit echo_sabre", "kaya_and_sange dc_spell_prism", "shivas_guard"},
	windrunner = {72, "mjollnir greater_crit", "hydras_breath monkey_king_bar", "ultimate_scepter octarine_core", "hurricane_pike"},
}

function B.word_set(text)
	B._word_sets = B._word_sets or {}
	local set = B._word_sets[text]
	if not set then
		set = {}
		for w in text:gmatch("%S+") do set["item_" .. w] = true end
		B._word_sets[text] = set
	end
	return set
end

function B.skill_axes()
	if B._skill_axes then return B._skill_axes end
	local t = {}
	for kind, list in pairs(B.SKILL_AXES_SRC) do
		for prefix in list:gmatch("%S+") do t[prefix] = kind end
	end
	for _, rule in pairs(B.RELIC_BUILDS) do
		local prefix = rule[2]
		if prefix then
			local prior = t[prefix]
			t[prefix] = prior and prior ~= rule[1] and "cooldown" or rule[1]
		end
	end
	for id, kind in pairs(B.SKILL_AXES_DEFAULT) do t[id] = kind end
	B._skill_axes = t
	return t
end

function B.hero_route(hk)
	B._hero_routes = B._hero_routes or {}
	local r = B._hero_routes[hk]
	if r == nil then
		local s = B.HERO_ROUTES_SRC[hk]
		local function gear(text)
			local out = {}
			for w in text:gmatch("%S+") do out[#out + 1] = "item_" .. w end
			return out
		end
		r = s and {weight = s[1] / 100, core = gear(s[2]), attack = gear(s[3]), spell = gear(s[4]), defense = "item_" .. s[5]} or false
		B._hero_routes[hk] = r
	end
	return r or nil
end

function B.affix_axis(id)
	if id:find("attack_speed") or id:find("chance") then return "speed" end
	if id:find("attack") or id:find("crit") or id:find("agi") then return "hit" end
	if id:find("health") or id:find("armor") or id:find("resist") or id:find("strength") then return "tank" end
	if id:find("heal") or id:find("barrier") then return "heal" end
	if id:find("cooldown") or id:find("charge") or id:find("duration") then return "cooldown" end
	if id:find("mana") or id:find("intellect") then return "mana" end
	if id:find("move") or id:find("speed") then return "run" end
	if id:find("spell") or id:find("radius") or id:find("magic") then return "magic" end
end

function B.adaptive_on()
	return ui.adaptive ~= nil and ui.adaptive:Get() == true
end

function B.item_rules_on()
	return ui.item_rules == nil or ui.item_rules:Get() == true
end

function B.kunkka_sabre()
	return ui.kunkka_sabre ~= nil and ui.kunkka_sabre:Get() == true and strip_dc(hero_key()) == "kunkka"
end

B.BP_ALIASES = {
	hoodwink_bushwhack = {"hoodwink_bushwack"},
	largo_healing_song = {"largo_island_elixir", "largo_song_3", "largo_song_island_elixir"},
	largo_fight_song = {"largo_bullbelly_blitz", "largo_song_1", "largo_song_bullbelly_blitz"},
	kez_falcon_rush = {"kez_echo_slash_falcon_rush"},
	kez_talon_toss = {"kez_grappling_claw_talon_toss"},
}

function B.prefix_match(id, prefix)
	if id == prefix or id:sub(1, #prefix + 1) == prefix .. "_" then return true end
	local aliases = B.BP_ALIASES[prefix]
	if aliases then
		for _, key in ipairs(aliases) do
			if id == key or id:sub(1, #key + 1) == key .. "_" then return true end
		end
	end
	return false
end

function B.owned_affixes(hero)
	local now = os.clock()
	local c = B._aff_c
	if c and c.hero == hero and now < c.expires then return c.list end
	local list = {}
	local ok, all = pcall(Abilities.GetAll)
	for _, ab in ipairs(ok and type(all) == "table" and all or {}) do
		local short = (Entities.Contains(ab) and Ability.GetName(ab) or ""):lower():match("^item_dark_carnival_affix_(.+)$")
		local ow = short and Entity.GetOwner(ab)
		if ow and (ow == hero or (Entities.Contains(ow) and Entity.GetOwner(ow) == hero)) then list[#list + 1] = short end
	end
	B._aff_c = {hero = hero, expires = now + 3, list = list}
	return list
end

function B.learned_spells(hero)
	local out = {}
	for i = 0, 11 do
		local ab = NPC.GetAbilityByIndex(hero, i)
		local lvl = ab and Entities.Contains(ab) and Ability.GetLevel(ab) or 0
		if lvl > 0 and not Ability.IsHidden(ab) then
			out[#out + 1] = {name = strip_dc(Ability.GetName(ab) or ""), level = lvl}
		end
	end
	return out
end

function B.pick_meta(routes, hk, hero, prev)
	local pool = {}
	for _, r in ipairs(routes) do
		if (r.n or 0) >= 200 then pool[#pool + 1] = r end
	end
	if not pool[1] then pool = routes end
	if hk == "kunkka" and B.kunkka_sabre() then
		for _, r in ipairs(pool) do
			if r.skill == "kunkka_tidebringer" then return r end
		end
	end
	local held, shorts, learned = B.held_relics(), B.owned_affixes(hero), B.learned_spells(hero)
	local invested = 0
	if prev and prev.route then
		local want = {["item_" .. tostring(prev.route.boots)] = true}
		for _, n in ipairs(prev.route.core or {}) do want["item_" .. n] = true end
		for slot = 0, 8 do
			local it = NPC.GetItemByIndex(hero, slot)
			local nm = it and Ability.GetName(it)
			if nm and want[nm] then invested = invested + B.item_cost(nm, 0) end
		end
	end
	local best, score
	for _, r in ipairs(pool) do
		local n = r.n or 0
		local value = (r == routes[1] and 1.25 or 0) + B.clamp(r.d or 0, -5, 5) * 0.12 * n / (n + 400)
		for j, id in ipairs(r.souv or {}) do
			if held[id] then value = value + (j == 1 and 3.5 or 0.9 / j) end
		end
		local aff = 0
		for _, sh in ipairs(shorts) do
			if B.prefix_match(sh, r.skill) then
				local song = r.skill == "largo_healing_song" or r.skill == "largo_fight_song"
				aff = aff + (song and 1.5 or 1)
			end
		end
		value = value + math.min(aff, 4) * 1.15
		for _, ab in ipairs(learned) do
			if B.prefix_match(ab.name, r.skill) then value = value + math.min(ab.level or 0, 4) * 0.07 end
		end
		if prev and prev.route == r and invested > 0 then value = value + math.min(1.05, invested / 5000) end
		if not score or value > score then best, score = r, value end
	end
	return best
end

function B.build_bias()
	if not B.adaptive_on() then return nil end
	local hero = Heroes.GetLocal()
	if not (hero and Entities.Contains(hero)) then return nil end
	local now = os.clock()
	local c = B._bias_c
	if c and c.ent == hero and now < c.expires then return c.bias end
	local hk = strip_dc(hero_key())
	local axes = B.skill_axes()
	local out = {weights = {}, linked = {}, effects = {}, ties = {}, hero = hk, held = B.held_relics()}
	local lean = 0
	local function signal(kind, w, personal)
		if not kind or kind == "neutral" then return end
		out.weights[kind] = (out.weights[kind] or 0) + w
		local amt = personal and w or w * 0.25
		if kind == "hit" or kind == "speed" then
			lean = lean + amt
		elseif kind == "magic" or kind == "mana" or kind == "heal" or kind == "cooldown" or kind == "summon" then
			lean = lean - amt
		end
	end
	local function link(prefix, kind)
		if not prefix then return end
		out.linked[prefix] = true
		out.effects[prefix] = out.effects[prefix] or {}
		out.effects[prefix][kind] = true
	end
	local function family(id)
		local tok = id:match("^" .. hk .. "_(%w+)")
		return tok and (hk .. "_" .. tok)
	end
	local sources = {}
	for key in pairs(out.held) do
		if B.RELIC_BUILDS[key] then sources[#sources + 1] = key end
	end
	table.sort(sources)
	for _, key in ipairs(sources) do
		local r = B.RELIC_BUILDS[key]
		signal(r[1], 1, r[2])
		link(r[2], r[1])
		link(B.RELIC_ALSO[key], r[1])
		for i = 3, #r do out.ties[r[i]] = (out.ties[r[i]] or 0) + 1 end
	end
	for _, id in ipairs(B.owned_affixes(hero)) do
		local linked
		for key in pairs(out.held) do
			if id:find("relic_" .. key .. "_", 1, true) == 1 then linked = key break end
		end
		if linked then
			local r = B.RELIC_BUILDS[linked]
			if r then signal(r[1], 0.65, r[2]) end
		else
			local prefix = family(id)
			local effect = prefix and out.effects[prefix]
			if hk == "hoodwink" and prefix and prefix:find("^hoodwink_bush") then effect = out.effects.hoodwink_bush end
			if effect then
				local n = 0
				for _ in pairs(effect) do n = n + 1 end
				for kind in pairs(effect) do signal(kind, 0.55 / n, true) end
			elseif prefix then
				signal(axes[prefix] or B.affix_axis(id), 0.32, true)
			elseif id == "support_ability_hoodwink_acorn_shot" and hk == "hoodwink" then
				signal("hit", 0.32, true)
			elseif id:find("^event_npc_tonko_") or id == "event_npc_zappy_spell_amp" then
				signal(id:find("cooldown") and "cooldown" or "magic", 0.32, false)
			end
			if id:find("^mirana_leap_") then signal("speed", 0.45, true) end
		end
	end
	for _, spell in ipairs(B.learned_spells(hero)) do
		local prefix = family(spell.name)
		local kind = prefix and axes[prefix]
		if kind then signal(kind, 0.055 * math.min(4, spell.level), true) end
	end
	if out.held.conifer_caltrops then signal("hit", 1.3, true) end
	local rule = B.hero_route(hk)
	if rule then
		local base, h = rule.weight, out.held
		local hybrid = (base >= 0.40 and base <= 0.75) or h.quantum_knuckles or h.emberfall_gauntlets or h.hexbloom_orchid or h.nothl_sigil
		local low = base >= 0.76 and 0.66 or hybrid and 0.22 or 0.08
		local high = hybrid and 0.88 or base >= 0.76 and 0.92 or 0.39
		local weight = (hybrid and base < 0.40) and 0.44 or base
		out.attack = B.clamp(weight + B.clamp(lean, -2, 2) * 0.18, low, high)
		out.caster = base < 0.30 and not hybrid
		out.focus = out.attack >= 0.54 and "attack" or "spell"
	end
	B._bias_c = {ent = hero, expires = now + 2, bias = out}
	return out
end

function B.hw_mult(name, mult, a)
	if a.hero ~= "hoodwink" or mult < 0.75 then return mult end
	local proc = B.word_set(B.HW_PROC)[name]
	if a.held.conifer_caltrops then
		if proc then return mult * 1.38 end
		if name == "item_yasha" or name == "item_butterfly" or name == "item_treads_of_ermacor" then return mult * 1.18 end
		if name == "item_aether_lens" or name == "item_kaya" or name == "item_octarine_core" then return mult * 0.72 end
	elseif a.held.seed_repeater and (proc or name == "item_butterfly" or name == "item_hyperstone") then
		return mult * 1.24
	end
	return mult
end

function B.hw_affix(key, a)
	if a.hero ~= "hoodwink" then return 1 end
	local h = a.held
	if key:find("scurry", 1, true) or key:find("conifer_caltrops", 1, true) then return h.conifer_caltrops and 1.55 or 1 end
	if key:find("acorn_shot", 1, true) or key:find("seed_repeater", 1, true) then return (h.conifer_caltrops or h.seed_repeater) and 1.4 or 1 end
	if key:find("bushw", 1, true) or key:find("bandits_net", 1, true) then return h.bandits_net and 1.45 or 1 end
	if key:find("sharpshooter", 1, true) or key:find("squirrel_scope", 1, true) then return h.squirrel_scope and 1.45 or 1 end
	return 1
end

function B.route_mult(name, mult, tag, prof, counts)
	if not name or mult <= 0 then return mult, tag end
	local hk = strip_dc(hero_key())
	if hk == "oracle" then
		if B.adaptive_on() and B.word_set(B.ORACLE_ATTACK)[name] and not B.plan_index(name)
			and not B.wanted(name) and not B.target_relic(name) and not (prof and prof.meta_plan and B.trident_part({six = prof.meta_plan}, {item = name}, counts) == "finish") then return 0, "oracle_attack" end
		if B.item_rules_on() and B.word_set(B.ORACLE_CORE)[name] and mult >= 0.75 and not tag:find("^trap") then mult = math.max(mult, 1.10) end
	elseif hk == "kunkka" and B.kunkka_sabre() then
		if name == "item_harpoon" or name == "item_dragon_lance" then return 0, "keep_sabre" end
		if name == "item_echo_sabre" then mult, tag = math.max(mult, 1.30), "sabre" end
	end
	if mult < 0.75 or not B.adaptive_on() then return mult, tag end
	local a = B.build_bias()
	if not a then return mult, tag end
	local edge, listed, focus = 0, false, nil
	local rule = B.hero_route(a.hero)
	local attack_only = B.word_set(B.ROUTE_ATTACK_ONLY)
	if rule and a.attack then
		local attack = a.attack
		local meta = B.bp_plan() and B.bp_cache and B.bp_cache.route
		if meta and a.hero == "kunkka" then
			if meta.skill == "kunkka_tidebringer" then
				attack = math.max(attack, 0.60)
			elseif attack <= 0.65 then
				attack = math.min(attack, 0.48)
			end
		end
		focus = attack >= 0.54 and "attack" or "spell"
		local function prefer(id, value)
			if id == name then edge, listed = edge + value, true end
		end
		for i, id in ipairs(rule.core) do
			if not (attack < 0.5 and attack_only[id] and rule.weight >= 0.40) then prefer(id, 0.24 - 0.03 * i) end
		end
		for i, id in ipairs(rule[focus]) do prefer(id, 0.25 - 0.04 * i) end
		local held, w = a.held, a.weights
		if a.caster and (w.heal or 0) > 0 then prefer("item_guardian_greaves", 0.18) end
		if (w.summon or 0) > 0 and a.hero == "bex" then prefer("item_ristuls_devotion", 0.19) end
		if held.frogling_flippers or held.pyrebrand then prefer("item_heart", 0.24) end
		if held.raging_rotor then prefer("item_octarine_core", 0.23) end
		if held.frosty_locket then prefer("item_dc_spell_prism", 0.20) end
		if held.frenzied_whistle or held.imperators_regalia then prefer("item_berserkers_sabatons", 0.23) end
		if held.conifer_caltrops then prefer("item_treads_of_ermacor", 0.20) end
		if held.flak_bombs then prefer("item_mjollnir", 0.22) end
		if held.moonstrider_saddle then prefer("item_mjollnir", 0.18) end
	end
	for kind, n in pairs(a.weights) do
		local fit = B.ROUTE_FITS[kind]
		if fit and B.word_set(fit)[name] then edge = edge + 0.11 * math.min(2, n) end
	end
	edge = edge + 0.055 * math.min(2, a.ties[name] or 0)
	if focus and not listed and not B.plan_index(name)
		and ((focus == "spell" and attack_only[name]) or (focus == "attack" and B.word_set(B.ROUTE_SPELL_ONLY)[name])) then
		edge = math.min(0, edge) - 0.09
	end
	mult = mult * (1 + B.clamp(edge, -0.09, 0.30))
	if edge >= 0.05 then
		tag = tag .. "+route"
	elseif edge < 0 then
		tag = tag .. "-route"
	end
	return B.hw_mult(name, mult, a), tag
end

