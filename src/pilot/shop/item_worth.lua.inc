local function item_worth(item, prof, copies, fallback_cost)
	if not item or B.NEVER_BUY[item] then return 0, 0, 0 end
	local data = ITEM_DATA[item]
	if not data then return nil end
	local c = B.item_cost(item, fallback_cost)
	if c <= 0 then return 0, 0, 0 end
	local stats, raw = 0, 0
	for kind, n in pairs(data.s or {}) do
		local g = (GOLD_PER[kind] or 0) * n
		raw = raw + g
		stats = stats + g * (prof.w[kind] or 0.8)
	end
	local max_raw = c * 1.20
	if raw > max_raw and raw > 0 then
		stats = stats * (max_raw / raw)
		raw = max_raw
	end
	local effect = math.max(0, c - raw) * (prof.effect[data.e or "n"] or 1)
	if data.mob then effect = effect * 1.15 end
	if copies and copies > 0 then effect = effect * 0.15 end
	local total = B.clamp(stats + effect, c * 0.50, c * 1.15)
	return total, stats, effect
end

B.TOGGLE_ONLY_ACT = {
	item_berserkers_sabatons = true,
	item_power_treads = true,
	item_treads_of_ermacor = true,
	item_armlet = true,
	item_radiance = true,
}
function B.active_affix(name, id)
	return not B.TOGGLE_ONLY_ACT[name] or (name == "item_treads_of_ermacor" and id:find("active_bonus", 1, true) ~= nil)
end
function B.keep_score(name, prof, v, aug)
	if not name or B.is_banned_item(name, v) then return 0 end
	local c = B.item_cost(name, 1500)
	local bw, st, ef = item_worth(name, prof, 0, c)
	local score = bw or c
	if name == "item_echo_sabre" and B.kunkka_sabre() and not aug then return math.max(score, 6500) end
	if name == "item_moon_shard" then return score * 0.22 end
	if name == "item_ultimate_scepter" then score = math.max(score, c * 1.45) end
	local is_t2_boot = (name == "item_power_treads" or name == "item_phase_boots" or name == "item_arcane_boots" or name == "item_tranquil_boots")
	local parent = B.core_part_of(name, v, nil)
	if v and v.path and v.path[name] then
		score = score * (is_t2_boot and 1.12 or (1.45 + 0.3 * math.min(v.path[name].share or 0.3, 0.85)))
	elseif B.EARLY_JUNK[name] or B.is_raw_component(name) then
		score = score * 0.35
	elseif B.SEMI_COMPONENTS[name] then
		score = score * 0.55
	elseif parent then
		score = score * (is_t2_boot and 1.04 or 1.15)
	elseif name == "item_boots" then
		score = score * 0.95
	elseif B.plan_index(name) then
		score = score * (is_t2_boot and 1.08 or 1.38)
	end
	if aug then
		local id = B.affix_name(aug) or aug.ability or ""
		if id:find("stat_bonus", 1, true) then
			score = score + (st or 0) * 0.8
		elseif id:find("active_bonus", 1, true) or id:find("extra_charge", 1, true) then
			local d = ITEM_DATA[name]
			if name == "item_echo_sabre" and id:find("extra_charge", 1, true) and B.kunkka_sabre() then score = score + 7500
			elseif d and d.act and B.active_affix(name, id) then score = score + (ef or 0) * 0.7 + 1200 else score = score * 0.25 end
		elseif v and v.augments then
			local matched = STATS.match_augment(v, B.affix_name(aug) or aug.ability, aug.lines or {})
			local arow = matched and v.augments[matched]
			if arow and arow.hosts then
				for hi, hname in ipairs(arow.hosts) do
					if hname == name then score = score + (4 - math.min(hi, 3)) * (is_t2_boot and 350 or 900) break end
				end
			end
		end
	end
	local wr_row = v and v.shop and v.shop[name]
	if wr_row and type(wr_row.wr) == "number" and (wr_row.bought or 0) >= 50 then
		local wr = wr_row.wr
		score = score * math.max(0.78, math.min(1.45, 1 + (wr - 0.5) * 1.6))
	end
	if wr_row and type(wr_row.take_rate) == "number" and (wr_row.offered or 0) >= 40 then
		local tr = math.max(0.0, math.min(0.95, wr_row.take_rate))
		score = score * (0.80 + math.min(tr / 0.35, 1.6) * 0.30)
	end
	return score
end

function B.is_other_hero_ability(id)
	if not id or id == "" then return false end
	local short = strip_dc(id)
	if short:find("^item_") or short:find("^relic_") or short:find("^support") or short:find("^dark_carnival_") or short:find("^special_") then
		return false
	end
	local key = hero_key()
	if key and key ~= "" and short:sub(1, #key + 1) == key .. "_" then return false end
	for hk in pairs(HERO_PLAN) do
		if short:sub(1, #hk + 1) == hk .. "_" then return true end
	end
	return false
end

function B.curse_id(id)
	if type(id) ~= "string" or id == "" then return false end
	local key = id:lower():gsub("^item_dark_carnival_affix_", "")
	return key == "eldritch" or key == "curse" or key == "cursed"
		or (key:find("^eldritch_") ~= nil and not key:find("^eldritch_grasp"))
		or (key:find("^cursed?_") ~= nil and not key:find("^curse_whistle"))
end

function B.false_curse(id)
	local n = tostring(id or ""):lower()
	return n:find("eldritch_grasp", 1, true) ~= nil or n:find("curse_whistle", 1, true) ~= nil
end

function B.block_auto_affix(name, host)
	local n = tostring(name or ""):lower()
	return B.curse_id(n) or B.inactive_affix(n, host)
		or (n:find("eldritch", 1, true) ~= nil and not B.false_curse(n))
		or n:find("glass_cannon", 1, true) ~= nil or n:find("tiny_shrink", 1, true) ~= nil
		or n:match("splashy_plunge_%a+_str$") ~= nil or n:match("splashy_splash_%a+_str$") ~= nil
end

function B.splashy_trade(blob)
	local s = upper(tostring(blob or ""):gsub("<[^>]+>", " "):gsub("–", "-"):gsub("−", "-"):gsub("—", "-"):gsub("\u{a0}", " "):gsub("\u{202f}", " "))
	local plunge = s:find("PLUNGE", 1, true) or s:find("ПОГРУЖ", 1, true)
	if not (plunge or s:find("%f[%a]SPLASH%f[%A]") or s:find("ВСПЛЕСК", 1, true)) then return end
	s = s:gsub("ПОТЕРЯТЬ%s+", "-"):gsub("LOSE%s+", "-"):gsub("GAIN%s+", "+")
		:gsub("([^%s:]+)%s*:%s*([%+%-]%s*%d+)", "%2 %1"):gsub("(%d)%s+К%s+", "%1 ")
	local gain, loss, plus, minus
	for sign, num, word in s:gmatch("([%+%-])%s*(%d+)%s*([^%s,%.;:]+)") do
		local key
		if word == "STR" or word == "STRENGTH" or word:find("^СИЛ") then key = "str"
		elseif word == "AGI" or word == "AGILITY" or word:find("^ЛОВКОСТ") then key = "agi"
		elseif word == "INT" or word:find("^INTELL") or word:find("^ИНТЕЛЛЕКТ") then key = "int" end
		if not key then return true end
		if sign == "+" and not gain then gain, plus = key, tonumber(num)
		elseif sign == "-" and not loss then loss, minus = key, tonumber(num)
		else return true end
	end
	return true, gain, loss, not plunge and plus == 10 and minus == 5
end

function B.block_auto_card(aug, host)
	if not aug then return false end
	if B.AUG.classify(aug) == "curse" then return true end
	local ab = tostring(aug.ability or "")
	if B.block_auto_affix(ab, host) then return true end
	local swap, _, loss = B.splashy_trade((aug.title or "") .. " " .. table.concat(aug.lines or {}, " "))
	if swap then return not loss or loss == "str" end
	return false
end

function B.orb_affix(aug)
	if not aug then return nil end
	local o = B.ORB_AFFIX[B.affix_name(aug) or ""]
	if o then return o end
	local k = (aug.ability or ""):lower():match("invoker_(%a+)")
	return (k == "quas" or k == "wex" or k == "exort") and k or nil
end

function B.orb_on()
	return ui.orb_pump ~= nil and ui.orb_pump:Get() == true and hero_key() == "invoker"
end

local function augment_worth(aug, host, prof, v, state)
	aug.orb = ((B.autotest or B.orb_on()) and (aug.rarity or 1) >= 0 and B.orb_affix(aug) ~= nil) or nil
	if aug.orb then aug.fit = "great" return 60000, false, true end
	local rarity = aug.rarity or 1
	if rarity < 0 then
		local loss = 0
		for _, line in ipairs(aug.lines) do loss = loss + line_gold(line, prof) end
		aug.fit = "curse"
		return -math.max(loss, 240), false, false
	end
	if not aug.assume_active and B.inactive_affix(B.affix_name(aug) or aug.ability, host) then aug.fit = "bad"; return 0, false, false end
	local is_scroll = (host == nil and aug.scroll_price ~= nil and aug.scroll_price > 0)
	local tier_g = LEVEL_GOLD[rarity] or (rarity >= 8 and 2500 or 280)
	local base = is_scroll and math.max(aug.scroll_price * 0.72, tier_g) or tier_g
	local id = aug.ability or ""
	local pct = 0
	for _, line in ipairs(aug.lines) do
		local n = tonumber(line:match("(%d+)%%")) or 0
		pct = math.max(pct, line_factor(line) < 0 and -n or n)
	end

	local stat_mult, has_stat, top_scroll = 1.0, false, false
	if v and (v.scrolls or v.augments) and (aug.title or aug.ability or #(aug.lines or {}) > 0) then
		local matched = STATS.match_augment(v, B.affix_name(aug) or aug.ability, aug.lines or {})
		local row = matched and v.scrolls and v.scrolls[matched]
		if row and (row.offered or 0) >= 12 and (row.bought or 0) >= 3 then
			has_stat = true
			local tr = row.take_rate or 0
			stat_mult = 0.62 + B.clamp(tr * 2.25, 0, 0.92)
			if row.wr and v.data and v.data.wr then
				local delta = (row.wr - v.data.wr) * (row.bought / (row.bought + 25))
				aug.wr_delta = delta
				stat_mult = stat_mult + B.clamp(delta * 1.8, -0.18, 0.25)
			end
			if tr >= 0.30 and (not row.wr or row.wr >= (v.data.wr or 0.5) - 0.01) then top_scroll = true end
		elseif matched and v.augments and v.augments[matched] then
			local arow = v.augments[matched]
			if (arow.n or 0) >= 10 and arow.wr and v.data and v.data.wr then
				has_stat = true
				local delta = (arow.wr - v.data.wr) * (arow.n / (arow.n + 30))
				aug.wr_delta = delta
				local rate = arow.rate or 0.15
				stat_mult = B.clamp(0.82 + rate * 1.15 + delta * 2.4, 0.58, 1.55)
				if rate >= 0.22 and arow.wr >= v.data.wr then top_scroll = true end
			end
		end
	end

	if id:find("stat_bonus", 1, true) then
		local best_st = 0
		if host then
			local _, stats = item_worth(host, prof)
			best_st = stats or 0
		elseif state and state.equipped then
			for _, e in ipairs(state.equipped) do
				local _, st = item_worth(e.name, prof, 0, e.cost)
				if (st or 0) > best_st then best_st = st end
			end
			best_st = math.max(best_st, 1200)
		end
		local w = best_st * math.max(pct, 10) / 100
		if has_stat then
			w = is_scroll and math.max(w, base * stat_mult * 0.95) or (w * B.clamp(0.75 + 0.25 * stat_mult, 0.65, 1.30))
		end
		aug.fit = (pct >= 20 and best_st >= 1800) and "great" or (w >= 260 and "good" or "weak")
		return w, false, top_scroll and best_st >= 2400
	elseif id:find("active_bonus", 1, true) or id:find("extra_charge", 1, true) then
		local host_data = host and ITEM_DATA[host]
		local best_ef, has_act = 0, false
		if host then
			if not (host_data and host_data.act and B.active_affix(host, id)) then aug.fit = "bad"; return 0, false, false end
			local _, _, effect = item_worth(host, prof)
			best_ef, has_act = effect or 0, true
		elseif state and state.equipped then
			for _, e in ipairs(state.equipped) do
				local ed = ITEM_DATA[e.name]
				if ed and ed.act and B.active_affix(e.name, id) and e.cost >= 1800 then
					local _, _, ef = item_worth(e.name, prof, 0, e.cost)
					if (ef or 0) > best_ef then best_ef, has_act = ef, true end
				end
			end
		end
		if not has_act then aug.fit = "bad"; return is_scroll and base * 0.30 or 0, false, false end
		local share = id:find("extra_charge", 1, true) and 0.4 or (math.max(pct, 10) / 100)
		local w = best_ef * share
		if has_stat then
			w = is_scroll and math.max(w, base * stat_mult * 0.90) or (w * B.clamp(0.75 + 0.25 * stat_mult, 0.65, 1.30))
		end
		aug.fit = w >= 420 and "great" or (w >= 220 and "good" or "weak")
		return w, false, false
	elseif id:find("support", 1, true) then
		aug.fit = (has_stat and stat_mult >= 1.1) and "good" or "weak"
		return base * (has_stat and stat_mult * 0.78 or 0.48), false, false
	end

	if B.is_other_hero_ability(id) then
		aug.fit = "bad"
		return 0, false, false
	end

	local factor, main = ability_factor(id)
	aug.is_main = main == true
	local kinds = 0
	for _, line in ipairs(aug.lines) do
		local lf = line_factor(line)
		local up = upper(line)
		if prof and prof.attacker then
			if up:find("SPELL AMP", 1, true) or up:find("УСИЛЕН", 1, true) then lf = lf * 0.78 end
		elseif prof then
			if up:find("ATTACK SPEED", 1, true) or up:find("СКОРОСТЬ АТАК", 1, true) or up:find("CRIT", 1, true) or up:find("КРИТ", 1, true) then
				lf = lf * 0.72
			end
		end
		kinds = kinds + lf
	end
	kinds = #aug.lines > 0 and kinds / #aug.lines or 1

	local f = factor or (id:find("relic_", 1, true) and 1.05 or 0.78)
	local is_great = top_scroll or (main and kinds >= 1.12) or (has_stat and stat_mult >= 1.24 and kinds >= 0.90)
		or (factor ~= nil and factor >= 1.2 and kinds >= 1.25) or (rarity >= 4 and f >= 1.0 and kinds >= 1.05)
	if is_great then
		aug.fit = "great"
	elseif f >= 0.85 and kinds >= 0.82 and (not has_stat or stat_mult >= 0.85) then
		aug.fit = "good"
	else
		aug.fit = "weak"
	end

	if has_stat and is_scroll then
		local heur = B.clamp((factor or 0.95) * kinds, 0.72, 1.38)
		return base * stat_mult * (0.76 + 0.24 * heur), main, top_scroll
	end
	if is_scroll then
		local sc_base = math.max(aug.scroll_price * 0.64, tier_g)
		return sc_base * f * kinds, main, (main and kinds >= 1.25)
	end
	local fit_val = base * f * kinds
	if has_stat then
		local heur = B.clamp(f * kinds, 0.65, 1.45)
		fit_val = base * stat_mult * (0.68 + 0.32 * heur)
	end
	if (not aug.premium or aug.discounted) and is_great then
		fit_val = fit_val * 1.12
	end
	return fit_val, main, is_great
end

B.augment_worth_raw = augment_worth
