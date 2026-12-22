local function scroll_option(entry, prof, v, init_state)
	entry.cost = entry.price
	local is_curse = entry.aug and (entry.aug.rarity or 1) < 0
	local w, main_s, top_scroll = augment_worth(entry.aug, nil, prof, v, init_state)
	local aid = B.affix_name(entry.aug) or entry.aug.ability or ""
	local inactive = B.inactive_affix(aid)
	entry.extra_charge = aid:find("extra_charge", 1, true) ~= nil
	entry.needs_active = aid:find("active_bonus", 1, true) ~= nil or entry.extra_charge
	local s_tier = not is_curse and not inactive and B.scroll_s_tier(entry.aug, v, top_scroll, main_s)
	if is_curse then w = math.min(w or -1500, -1500); top_scroll = false end
	entry.aug.worth = w
	entry.top_scroll = top_scroll
	entry.is_curse, entry.orb = is_curse, entry.aug.orb == true and not is_curse
	entry.tag = inactive and "inactive" or is_curse and "curse_scroll" or (top_scroll and "top_scroll" or "scroll")
	local rkey = inactive and B.augment_relic(aid)
	entry.relic_need = rkey or nil
	local w_on = w
	if rkey and not is_curse then
		local fit = entry.aug.fit
		entry.aug.assume_active = true
		w_on = augment_worth(entry.aug, nil, prof, v, init_state)
		entry.aug.assume_active, entry.aug.fit = nil, fit
	end
	entry.worth = function(state)
		local off = inactive and not (rkey and state and state.relics and state.relics[rkey] and not B.skip_souvenir(rkey))
		if is_curse or off or (entry.needs_active and not (state and B.charge_room(state, aid) > 0)) then return -9999 end
		local w = inactive and w_on or w
		if state and #state.equipped == 0 then return 0 end
		if state and (state.sabre_socket or 0) > 0 then
			if entry.extra_charge then return w end
			if (state.empty_sockets or 0) <= 1 then return -9999 end
		end
		local emp = state and (state.empty_sockets or 0) or 0
		local phase = B.build_phase(state, v)
		local rem_gold = (state and state.money) or 0
		local final_s = B.is_final_shop()
		if phase == "affixes" then
			local mult_s = emp >= 6 and 1.72 or (emp >= 2 and 1.58 or 1.42)
			return w * mult_s
		end
		local rerolls_done = B.shop_rerolls_done or 0
		if final_s and emp > 0 then
			if phase == "upgrade" and rem_gold >= 2600 and rerolls_done < 4 then
				if rem_gold >= 8500 then return w * (top_scroll and 1.24 or 0.92) end
				return w * (top_scroll and 0.88 or 0.48)
			end
			return w * (top_scroll and 1.48 or 1.26)
		end
		if emp > 0 then
			local miss_s = math.max(0, B.max_items_cap() - B.owned_cap_count(state))
			if miss_s <= 1 and rem_gold - (entry.cost or 0) >= 2500 then
				return w * 1.2
			end
		end
		if phase == "upgrade" then
			if rem_gold >= 10000 then return w * 1.20 end
			if s_tier and emp >= 2 and (state and #state.equipped or 0) >= 2 and rem_gold >= (entry.cost or 0) + 500 then return w * 1.12 end
			if rem_gold >= 6000 then return w * (top_scroll and 1.08 or 0.86) end
			if top_scroll and rem_gold >= 4200 then return w * 0.88 end
			return w * 0.46
		end
		local cap_n1 = B.owned_cap_count(state)
		if cap_n1 < B.max_items_cap() then
			if s_tier and emp >= 2 and (state and #state.equipped or 0) >= 2 and rem_gold - (entry.cost or 0) >= 2600 then return w * 0.96 end
			local missing = B.max_items_cap() - cap_n1
			if missing >= 2 then return w * (top_scroll and 0.58 or 0.38) end
			return w * (top_scroll and 0.72 or 0.52)
		end
		return w * (top_scroll and 0.85 or 0.62)
	end
	entry.apply = function(state)
		if state and (state.empty_sockets or 0) > 0 then
			if entry.extra_charge and state.charge_sockets ~= nil and (state.sabre_socket or 0) > 0 then
				state.sabre_socket = 0
			elseif entry.needs_active then
				if select(2, B.charge_room(state, aid)) > 0 then state.ermacor_used = (state.ermacor_used or 0) + 1 else state.charge_used = (state.charge_used or 0) + 1 end
			end
			state.empty_sockets = state.empty_sockets - 1
		end
		local best, best_k
		for _, e in ipairs(state.equipped) do
			local k = B.keep_score(e.name, prof, v, entry.aug)
			if entry.needs_active then
				local d = ITEM_DATA[e.name]
				if not (((d and d.act and B.active_affix(e.name, aid)) or (e.name == "item_echo_sabre" and B.kunkka_sabre())) and (e.cost or 0) >= 1800) then k = k - 1e6 end
			end
			if not best or k > best_k then best, best_k = e, k end
		end
		entry.host = best and best.name
	end
	return entry
end

local function lto_option(entry, prof, v, is_bot)
	entry.cost = entry.price
	local item = entry.item
	if item == "item_aghanims_shard" then
		local worth, note, ability = shard_worth()
		if B.plan_index(item) then worth = math.max(worth, 1750) end
		entry.note, entry.shard_ability, entry.tag = note, ability, "shard"
		entry.worth = function() return worth end
		entry.apply = function() end
	elseif item:find("^item_dark_carnival_relic_") then
		local relic = item:gsub("^item_dark_carnival_relic_", "")
		local tier = SOUVENIR_TIER[relic] or "C"
		local val = TIER_GOLD[tier] or 900
		if v and v.souvenirs and v.souvenirs[relic] and (v.souvenirs[relic].n or 0) >= 8 and v.souvenirs[relic].wr then
			local sv = v.souvenirs[relic]
			local delta = (sv.wr - (v.data.wr or 0.5)) * (sv.n / (sv.n + 25))
			val = val * B.clamp(1 + delta * 3.0, 0.55, 1.55)
		end
		local bp_rank = B.bp_souv(relic)
		if bp_rank then val = val * (1.35 - bp_rank * 0.05) end
		entry.note, entry.tag = string.format(S.why_tier, tier), "relic_" .. tier
		local ach_sv = ACH.souvenir_mode() and not ACH.has_souvenir(relic) and not B.held_relics()[relic]
		local fit, extra = ach_sv and 1 or B.souvenir_fit(relic, prof), 0
		for _, aug in ipairs(entry.augments or {}) do
			if fit <= 0 then break end
			aug.lines = aug.lines or {}
			local aw = augment_worth(aug, item, prof, v, nil)
			aug.worth = aw
			if aw >= 0 then extra = extra + aw elseif not ach_sv then fit = 0 end
		end
		val = val * fit + math.min(val * 0.25, extra)
		if fit <= 0 then entry.tag = "skip_souvenir" end
		if fit > 0 and ACH.souvenir_mode() and not ACH.has_souvenir(relic) then
			val = val + ((B.current_round() or 0) >= 4 and 4600 or 2800)
			entry.tag = "ach_souvenir"
		end
		entry.worth = function(st)
			if fit <= 0 or B.souvenir_conflict(relic, st and st.relics) then return -9999 end
			return val
		end
		entry.apply = function(st)
			if not st then return end
			st.relics = st.relics or {}
			st.relics[relic] = true
		end
	elseif TOOL_GOLD[item] then
		entry.tag = "tool"
		entry.worth = function(state)
			local value, target = B.socket_value(item, prof, v, state, entry.price)
			entry.tool_target = target
			if target then return value end
			return (is_bot or item == "item_dark_carnival_socket_tool_cleanse") and 0 or TOOL_GOLD[item]
		end
		entry.apply = function() end
	else
		local aug_pos, aug_neg, has_great_aug = 0, 0, false
		entry.orb = nil
		entry.signature_aug = nil
		for _, aug in ipairs(entry.augments or {}) do
			local aw, main, is_great = augment_worth(aug, item, prof, v, nil)
			if aug.orb then entry.orb = true end
			if aw > 0 and (main or (aug.rarity or 0) >= 4) then entry.signature_aug = true end
			if aug.fit == "curse" then entry.aug_fit = "curse" end
			aug.worth = aw
			if aw >= 0 then
				aug_pos = aug_pos + aw
				if is_great or aug.fit == "great" then has_great_aug = true end
			else
				aug_neg = aug_neg + aw
			end
		end
		entry.worth = function(state)
			B.cap_orb = entry.orb and item or nil
			local gain, _, replaced, _, _, _, mult, tag, is_core = slot_change(item, {}, state, prof, v, entry.price)
			B.cap_orb = nil
			entry.aug_credit = nil
			local lto_ach_r = ACH.is_target_relic(item) and B.count_owned(item) == 0 and aug_neg >= 0
			local lto_ach_p, lto_ach_sib = nil, 0
			if not lto_ach_r and aug_neg >= 0 then
				lto_ach_p, lto_ach_sib = B.target_relic_part(item, state and state.counts)
			end
			entry.is_ach_relic = lto_ach_r
			entry.is_ach_relic_part = lto_ach_p ~= nil
			entry.tag, entry.mult, entry.is_core = lto_ach_r and "lto:ach_relic" or ("lto:" .. (tag or "")), mult, is_core
			if mult < ((lto_ach_r or entry.orb) and 0.0 or (lto_ach_p and 0.35 or 0.76)) then return gain + aug_neg * 1.65, replaced end
			if aug_neg < 0 and not is_core and mult < 1.15 then
				return gain + aug_pos * 0.45 + aug_neg * 1.95 - 450, replaced
			end
			local ach_b = lto_ach_r and 3400 or (lto_ach_p and (lto_ach_sib > 0 and 1900 or 1150) or 0)
			local aug_scale = mult >= 1.05 and (has_great_aug and 1.18 or 1.00) or (mult >= 0.85 and 0.74 or 0.35)
			entry.aug_credit = aug_pos * aug_scale
			return gain + ach_b + entry.aug_credit + aug_neg * 1.45, replaced
		end
		entry.apply = function(state) return apply_purchase(item, {}, state, prof, v, entry.price) end
	end
	return entry
end

function B.item_set(list)
	local out = {}
	for name in list:gmatch("%S+") do out["item_" .. name] = true end
	return out
end

B.STRAT = {
	modes = {"current", "strict", "adaptive", "survival", "damage", "collection"},
	physical = B.item_set("greater_crit lesser_crit satanic desolator butterfly mjollnir maelstrom bfury armlet monkey_king_bar echo_sabre harpoon sange_and_yasha mask_of_madness basher abyssal_blade hydras_breath dc_ballista"),
	spell = B.item_set("kaya kaya_and_sange octarine_core aether_lens veil_of_discord bloodstone dc_timeless_relic wand_of_the_brine"),
	clear = B.item_set("maelstrom mjollnir bfury radiance shivas_guard veil_of_discord"),
	late = B.item_set("greater_crit butterfly satanic skadi octarine_core heart mjollnir hydras_breath assault bloodthorn"),
	defense = B.item_set("black_king_bar shivas_guard heart eternal_shroud pipe vanguard blade_mail crimson_guard sange kaya_and_sange"),
	mana_branch = B.item_set("soul_booster octarine_core bloodstone tiara_of_selemene kaya"),
	mana_parents = {
		item_soul_booster = {"item_octarine_core", "item_bloodstone"},
		item_tiara_of_selemene = {"item_octarine_core"},
		item_kaya = {"item_yasha_and_kaya", "item_kaya_and_sange", "item_dc_trident"},
	},
	ranged_only = B.item_set("dragon_lance hydras_breath dc_ballista"),
	melee_only = B.item_set("echo_sabre basher bfury harpoon abyssal_blade"),
	alt_ranged = "maelstrom lesser_crit yasha dragon_lance desolator",
	alt_melee = "echo_sabre armlet lesser_crit basher yasha sange",
	alt_magic = "kaya aether_lens veil_of_discord",
	tank = B.item_set("vanguard blade_mail sange"),
	crits = {item_greater_crit = 1.375, item_lesser_crit = 1.18},
	boss_keys = {"life_stealer", "tidehunter", "pugna", "sven", "morphling", "lich", "cogliacci", "aghanim"},
	bosses = {
		life_stealer = B.item_set("hurricane_pike force_staff skadi butterfly halberd heavens_halberd"),
		tidehunter = B.item_set("black_king_bar satanic heart sange_and_yasha"),
		pugna = B.item_set("pipe glimmer_cape black_king_bar eternal_shroud"),
		sven = B.item_set("shivas_guard assault ghost hurricane_pike butterfly"),
		morphling = B.item_set("black_king_bar sphere hurricane_pike force_staff"),
		lich = B.item_set("pipe glimmer_cape black_king_bar eternal_shroud"),
		cogliacci = B.item_set("force_staff hurricane_pike cyclone wind_waker dc_force_boots satanic"),
		aghanim = B.item_set("black_king_bar pipe hurricane_pike force_staff"),
	},
	boss_any = B.item_set("black_king_bar force_staff hurricane_pike satanic"),
	flex = {
		arc_warden = {"hurricane_pike", "mjollnir", "octarine_core", "hurricane_pike"},
		axe = {"heart", "assault", "octarine_core", "wind_waker"},
		bex = {"shivas_guard", "ristuls_devotion", "dc_spell_prism", "wind_waker"},
		crystal_maiden = {"black_king_bar", "ultimate_scepter", "dc_spell_prism", "force_staff"},
		dark_seer = {"shivas_guard", "assault", "octarine_core", "wind_waker"},
		dawnbreaker = {"satanic", "echo_sabre", "ultimate_scepter", "black_king_bar"},
		dazzle = {"guardian_greaves", "ultimate_scepter", "octarine_core", "wind_waker"},
		gyrocopter = {"satanic", "greater_crit", "ultimate_scepter", "hurricane_pike"},
		hoodwink = {"hurricane_pike", "mjollnir", "ultimate_scepter", "hurricane_pike"},
		invoker = {"shivas_guard", "bloodthorn", "octarine_core", "wind_waker"},
		keeper_of_the_light = {"guardian_greaves", "ultimate_scepter", "dc_spell_prism", "wind_waker"},
		kez = {"satanic", "greater_crit", "ultimate_scepter", "black_king_bar"},
		kunkka = {"heart", "echo_sabre", "octarine_core", "wind_waker"},
		largo = {"guardian_greaves", "ristuls_devotion", "ultimate_scepter", "wind_waker"},
		legion_commander = {"satanic", "assault", "ultimate_scepter", "black_king_bar"},
		lina = {"satanic", "greater_crit", "ultimate_scepter", "hurricane_pike"},
		marci = {"satanic", "greater_crit", "ultimate_scepter", "black_king_bar"},
		mars = {"shivas_guard", "assault", "ultimate_scepter", "wind_waker"},
		mirana = {"hurricane_pike", "mjollnir", "ultimate_scepter", "hurricane_pike"},
		muerta = {"hurricane_pike", "greater_crit", "ultimate_scepter", "hurricane_pike"},
		oracle = {"shivas_guard", "ultimate_scepter", "octarine_core", "wind_waker"},
		shredder = {"bloodstone", "shivas_guard", "octarine_core", "wind_waker"},
		snapfire = {"satanic", "greater_crit", "ultimate_scepter", "hurricane_pike"},
		sniper = {"satanic", "greater_crit", "mjollnir", "hurricane_pike"},
		spirit_breaker = {"shivas_guard", "assault", "octarine_core", "wind_waker"},
		techies = {"black_king_bar", "ultimate_scepter", "octarine_core", "wind_waker"},
		troll_warlord = {"satanic", "greater_crit", "ultimate_scepter", "black_king_bar"},
		ursa = {"black_king_bar", "greater_crit", "ultimate_scepter", "cyclone"},
		venomancer = {"guardian_greaves", "ristuls_devotion", "octarine_core", "wind_waker"},
		void_spirit = {"shivas_guard", "greater_crit", "octarine_core", "wind_waker"},
		windrunner = {"satanic", "greater_crit", "ultimate_scepter", "hurricane_pike"},
	},
}

