local function item_title(item)
	if not item then return "?" end
	if TITLE_OF_ITEM[item] then return TITLE_OF_ITEM[item] end
	local text = item:gsub("^item_", ""):gsub("^dc_", ""):gsub("^dark_carnival_relic_", ""):gsub("_", " ")
	return title_case(text)
end


local shop = {offers = {}, specials = {scrolls = {}, offers = {}}, counts = {}, next = 0, money = 0, lines = {}, profile_enabled = false,
	profile = {report_at = 0, read_total = 0, read_peak = 0, read_count = 0, draw_total = 0, draw_peak = 0, draw_count = 0}}

do
	local function profile_start()
		if not shop.profile_enabled then return nil end
		if shop.profile.report_at == 0 then shop.profile.report_at = os.clock() + 5 end
		return os.clock()
	end

	local function profile_finish(kind, started)
		if not started then return end
		local profile = shop.profile
		local elapsed = os.clock() - started
		local total_key, peak_key, count_key = kind .. "_total", kind .. "_peak", kind .. "_count"
		profile[total_key] = profile[total_key] + elapsed
		profile[peak_key] = math.max(profile[peak_key], elapsed)
		profile[count_key] = profile[count_key] + 1
		local now = os.clock()
		if now >= profile.report_at then
			local reads, draws = math.max(profile.read_count, 1), math.max(profile.draw_count, 1)
			print(string.format("[Build Helper Perf] read avg %.2f max %.2f ms (%d), draw avg %.2f max %.2f ms (%d)",
				profile.read_total / reads * 1000, profile.read_peak * 1000, profile.read_count,
				profile.draw_total / draws * 1000, profile.draw_peak * 1000, profile.draw_count))
			profile.report_at = now + 5
			profile.read_total, profile.read_peak, profile.read_count = 0, 0, 0
			profile.draw_total, profile.draw_peak, profile.draw_count = 0, 0, 0
		end
	end

	shop.profile_start, shop.profile_finish = profile_start, profile_finish
end

function B.shop_panel_visible(force)
	local tc = os.clock()
	if not force and B._shop_vis_t and tc < B._shop_vis_t then return B._shop_vis_v end
	local root = find("CustomUIRoot")
	local vis = false
	if root then
		local ok_sh, shop_is_open = pcall(B._pclass, root, "ShopIsOpen")
		if ok_sh and shop_is_open then
			vis = true
			local frame = find("ShopFrame", true)
			if frame then
				local ok_v, fv = pcall(B._pvis, frame)
				if ok_v and not fv then vis = false end
			end
		end
	end
	B._shop_vis_v = vis
	B._shop_vis_t = tc + ((vis or dialog ~= nil) and 0.06 or 0.14)
	return vis
end

function B.npc_panel_visible(panel, force)
	local tc = os.clock()
	if not force and B._npc_vis_t and tc < B._npc_vis_t and (panel == nil or panel == B._npc_vis_p) then
		return B._npc_vis_v
	end
	panel = panel or find("EventNPCDialog")
	local vis = false
	if type(panel) == "userdata" or type(panel) == "table" then
		local ok_val, val = pcall(B._pvalid, panel)
		if ok_val and val then
			local ok_v, pvis = pcall(B._pvis, panel)
			local ok_a, act = pcall(B._pclass, panel, "EventDialogActive")
			if ok_v and pvis and ok_a and act then
				local pr = bounds(panel)
				if not pr or (pr.w > 4 and pr.h > 4) then vis = true end
			end
		end
	end
	B._npc_vis_p = panel
	B._npc_vis_v = vis
	B._npc_vis_t = tc + ((vis or dialog ~= nil) and 0.06 or 0.14)
	return vis
end

local function recover_dialog()
	local t_now = os.clock()
	if t_now < (B._recover_next or 0) then return end
	B._recover_next = t_now + (dialog and 0.10 or 0.14)
	local shop_vis = B.shop_panel_visible()
	if dialog and dialog.npc == SHOPKEEPER then
		if not shop_vis and t_now - (dialog.opened or 0) > 0.35 then
			dialog = nil
			shop.offers, shop.specials, shop.picked = {}, {scrolls = {}, offers = {}}, {}
		end
		return
	end
	local panel = find("EventNPCDialog")
	local npc_vis = B.npc_panel_visible(panel)
	if dialog then
		if not npc_vis and t_now - (dialog.opened or 0) > 0.35 then
			dialog = nil
			Config.WriteString("dc_shared", "npc_pick", "")
		end
		return
	end
	if shop_vis then
		if B.shop_done_at and t_now - B.shop_done_at < 3.8 then return end
		local sh = __require("assets.dc_shared")
		dialog = {npc = SHOPKEEPER, entindex = sh and sh.shop_entindex or nil, opened = t_now}
		return
	end
	if not npc_vis or not panel then return end
	local ok_c, classes = pcall(panel.GetClassList, panel)
	for _, class in ipairs(ok_c and classes or {}) do
		if class:find("^npc_dota_dark_carnival_") then dialog = {npc = class, opened = t_now} end
	end
end

local function shop_open()
	recover_dialog()
	return dialog ~= nil and dialog.npc == SHOPKEEPER and B.shop_panel_visible()
end

function B.target_relic(name)
	return ACH.is_target_relic(name) and not B.purchase_block(name)
end

local function card_option(offer, prof, v, init_state)
	local consumed, parts_sum, unowned_all_priced, inv_matched_any = {}, 0, true, false
	local rem_inv, owned_rows = {}, {}
	if init_state and init_state.counts then
		for k, cnt in pairs(init_state.counts) do if cnt > 0 then rem_inv[k] = cnt end end
	end
	for _, part in ipairs(offer.parts) do
		if part.owned and part.item then
			consumed[#consumed + 1] = part.item
			for key, n in pairs(rem_inv) do
				if n > 0 and B.same_item(key, part.item) then rem_inv[key] = n - 1; break end
			end
		end
	end
	for _, part in ipairs(offer.parts) do
		if not part.owned then
			local inv_match = nil
			if part.item and not part.recipe then
				for ok, ocnt in pairs(rem_inv) do
					if ocnt > 0 and B.same_item(ok, part.item) then inv_match = ok; break end
				end
			end
			if inv_match then
				rem_inv[inv_match] = rem_inv[inv_match] - 1
				consumed[#consumed + 1] = part.item
				part.owned = true
				inv_matched_any = true
			elseif part.price and part.price > 0 then
				parts_sum = parts_sum + part.price
			else
				unowned_all_priced = false
			end
		end
		if part.owned and part.index ~= nil then owned_rows[part.index] = true end
	end
	local cost = parts_sum
	if offer.price and offer.price > 0 then
		if inv_matched_any and unowned_all_priced and parts_sum > 0 and parts_sum < offer.price then
			cost = parts_sum
		else
			cost = offer.price
			if unowned_all_priced and parts_sum > cost then cost = parts_sum end
		end
	end
	offer.parts_sum = unowned_all_priced and parts_sum or cost

	local aug_pos, aug_neg, has_great_aug, best_fit = 0, 0, false, nil
	local fit_rank = {curse = 4, great = 3, good = 2, weak = 1, bad = 0}
	offer.orb = nil
	offer.signature_aug = nil
	for _, aug in ipairs(offer.augments) do
		if owned_rows[aug.row] then
			aug.worth, aug.fit = 0, nil
		else
			local aw, main, is_great = augment_worth(aug, offer.item, prof, v, init_state)
			if aug.orb then offer.orb = true end
			if aw > 0 and (main or (aug.rarity or 0) >= 4) then offer.signature_aug = true end
			aug.worth = aw
			if aw >= 0 then
				aug_pos = aug_pos + aw
				if is_great or aug.fit == "great" then has_great_aug = true end
			else
				aug_neg = aug_neg + aw
			end
			if aug.fit and (not best_fit or (fit_rank[aug.fit] or 0) > (fit_rank[best_fit] or 0)) then
				best_fit = aug.fit
			end
		end
	end
	offer.cost, offer.aug_total, offer.aug_fit = cost, aug_pos + aug_neg, best_fit
	offer.worth = function(state)
		offer.aug_credit = nil
		B.cap_orb = offer.orb and offer.item or nil
		local gain, _, replaced, _, _, _, mult, tag, is_core, used_n = slot_change(offer.item, consumed, state, prof, v, cost, offer.pinned)
		B.cap_orb = nil
		local pair_p_co, pair_auto_co = B.pair_upgrade_info(offer.item, state and state.counts, v)
		offer.tag, offer.mult, offer.is_core = tag, mult, is_core
		offer.pair_target = pair_p_co
		offer.is_upgrade = (used_n or 0) > 0 or pair_auto_co == true
		offer.is_boots_upgrade = offer.is_upgrade and ((ITEM_DATA[offer.item] and ITEM_DATA[offer.item].boots == true) or (pair_p_co ~= nil and ITEM_DATA[pair_p_co] and ITEM_DATA[pair_p_co].boots == true) or false)
		local min_m = offer.is_upgrade and (B.is_final_shop() and 0.55 or 0.68) or (has_great_aug and 0.74 or 0.78)
		local ach_relic = B.target_relic(offer.item) and offer.aug_fit ~= "curse" and B.count_owned(offer.item) == 0
		local ach_rp, ach_rp_sib = nil, 0
		if not ach_relic and offer.aug_fit ~= "curse" then
			ach_rp, ach_rp_sib = B.target_relic_part(offer.item, state and state.counts)
		end
		offer.is_ach_relic = ach_relic
		offer.is_ach_relic_part = ach_rp ~= nil
		if ach_relic then
			min_m = 0.0
			offer.tag = "ach_relic"
		elseif ach_rp then
			min_m = 0.35
			offer.tag = "ach_part->" .. tostring(ach_rp):gsub("^item_dc_", ""):gsub("^item_", "")
		end
		if offer.orb then min_m = 0.0 end
		if mult < min_m then return gain + aug_neg * 1.65, replaced end
		if aug_neg < 0 and not is_core and mult < 1.15 then
			return gain + aug_pos * 0.45 + aug_neg * 1.95 - 450, replaced
		end
		local commit_bonus = 0
		if gain > -5000 and (mult or 0) >= 0.82 then
			local _, owned_real_c = B.card_part_counts(offer)
			local is_started = (owned_real_c or 0) > 0 or (B.crafted_items and B.crafted_items[offer.item] == true)
			if is_started then commit_bonus = commit_bonus + 420 end
			if offer.pinned then
				commit_bonus = commit_bonus + 360
				if state and (state.free or 0) == 1 then commit_bonus = commit_bonus + 280 end
			end
			local item_d = ITEM_DATA[offer.item]
			if item_d and item_d.boots == true and (mult or 0) >= 1.25 and B.item_cost(offer.item, 0) >= 900 then
				local cur_boot_c = 0
				for on, cnt in pairs((state and state.counts) or {}) do
					if cnt > 0 and ITEM_DATA[on] and ITEM_DATA[on].boots then
						local oc = B.item_cost(on, 0)
						if oc > cur_boot_c then cur_boot_c = oc end
					end
				end
				if cur_boot_c <= 550 then commit_bonus = commit_bonus + 520 end
			end
		end
		if ach_relic then
			local rnd = B.current_round() or 0
			local real_n = state and (state.real_items or 0) or 0
			if B.is_final_shop() then
				commit_bonus = commit_bonus + 4200
			elseif not replaced then
				commit_bonus = commit_bonus + ((rnd >= 3 or real_n >= 1 or offer.is_upgrade or offer.pinned) and 3200 or 1650)
			elseif rnd >= 5 then
				commit_bonus = commit_bonus + 2400
			end
		elseif ach_rp then
			commit_bonus = commit_bonus + (ach_rp_sib > 0 and 2100 or 1250)
		end
		local aug_scale
		if mult >= 1.05 then
			aug_scale = has_great_aug and 1.20 or 1.02
		elseif mult >= 0.85 then
			aug_scale = has_great_aug and 0.88 or 0.78
		elseif has_great_aug or offer.is_upgrade then
			aug_scale = 0.55
		else
			aug_scale = 0.15
		end
		offer.aug_credit = aug_pos * aug_scale
		return gain + commit_bonus + offer.aug_credit + aug_neg * 1.45, replaced
	end
	offer.apply = function(state) return apply_purchase(offer.item, consumed, state, prof, v, cost) end
	return offer
end

