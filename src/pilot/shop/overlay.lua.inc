local function draw_shop()
	if not B.shop_panel_visible() then return end
	local profile_started = shop.profile_start()
	local tc = os.clock()
	local dc = shop._draw_c
	if not dc or tc >= dc.at then
		local frame = find("ShopFrame", true)
		dc = {
			at = tc + 0.20,
			c = {accent = Menu.Style("primary"), bg = Menu.Style("additional_background"), shadow = Menu.Style("shadow")},
			v = stats_view(),
			fr = frame and bounds(frame) or nil,
			show_guide = (ui.custom_guide and ui.custom_guide:Get()) == true,
		}
		shop._draw_c = dc
	end
	local c, v = dc.c, dc.v
	for _, offer in ipairs(shop.offers) do draw_card(offer, c, v) end
	for _, e in ipairs(shop.specials.scrolls or {}) do draw_special(e, v) end
	for _, e in ipairs(shop.specials.offers or {}) do draw_special(e, v) end
	if dc.fr and dc.show_guide then draw_guide(dc.fr, v) end
	if dc.fr and ui.plan_panel and ui.plan_panel:Get() and B.draw_plan_panel then B.draw_plan_panel(dc.fr) end
	shop.profile_finish("draw", profile_started)
end

local function npc_choice(npc)
	local short = npc:gsub("^npc_dota_dark_carnival_funhouse_event_npc_", "")
	local hero = Heroes.GetLocal()
	local ranged = hero and NPC.IsRanged(hero)
	local hints = S.npc_hint
	if short == "tubby" then return ranged and hints.tubby_ranged or hints.tubby_melee, ranged and "tubby_gold" or "tubby_grow" end
	if short == "tonko" then
		return is_caster() and hints.tonko_caster or hints.tonko_other, is_caster() and "tonko_aoe_bonus" or "tonko_cooldown_reduction"
	end
	if short == "zappy" then
		return is_caster() and hints.zappy_caster or hints.zappy_other, is_caster() and "zappy_spell_amp" or "zappy_magic_resistance"
	end
	local keys = {
		scroll_dealer = "scroll_dealer_random_affix", ogre_magi = "ogre_magi_random_gold", bashy = "bashy_gold",
		splashy = "splashy_gold", augment_smith = "augment_smith_fill", augment_tuner = "augment_tuner_reroll",
		ditto = "ditto_duplicate", doozy = "doozy_universal_amplifier", egg_keeper = "egg_keeper_take_egg",
		rubick = "rubick_buy_item_dark_carnival_tome_of_aghanim",
	}
	return hints[short], keys[short]
end

local SOUVENIR_BY_TITLE = {
	["BLOCK OF CHEESE"] = "block_of_cheese",
	["БЛОК СЫРА"] = "block_of_cheese",
	["СЫРНЫЙ БЛОК"] = "block_of_cheese",
	["FLIGHTLESS TACHI"] = "kazurai_katana",
	["PHOENIX ASH"] = "supernova",
	["ПЕПЕЛ ФЕНИКСА"] = "supernova",
	["PYREBRAND"] = "pyrebrand",
}

local function card_souvenir(card)
	local has_picture, relic, src_relic = false, nil, nil
	each_child(card, function(p)
		if not p:IsVisible() then return false end
		if p:GetID() == "EventOptionSouvenirImage" then has_picture = true end
		if not src_relic and p:GetPanelType() == "Image" then
			local src = image_src(p)
			if type(src) == "string" and src ~= "" then
				local m = src:lower():match("dark_carnival_relic_([%w_]+)")
				if m and m ~= "" then src_relic = m:gsub("_png$", "") end
			end
		end
		if relic then return end
		local text = text_of(p)
		local title = text and upper(text:match("^%s*(.-)%s*$"))
		relic = title and SOUVENIR_BY_TITLE[title]
		local item = not relic and (item_by_title(title) or item_by_title(text))
		if item and item:find("^item_dark_carnival_relic_") then relic = item:gsub("^item_dark_carnival_relic_", "") end
	end)
	return has_picture and (relic or src_relic) or nil
end

do
	local shared = __require("assets.dc_shared")
	function shared.wr_sv_dialog(npc, ent, index)
		if not dialog or not ent or dialog.entindex ~= ent or dialog.npc ~= npc then return end
		local panel = find("EventNPCDialog")
		if not B.npc_panel_visible(panel, true) then return end
		local offered, selected = {}
		each_child(panel, function(card)
			if not card:IsVisible() then return false end
			local slot = tonumber((card:GetID() or ""):match("^EventOption(%d+)$"))
			if not slot then return end
			local id = card_souvenir(card)
			if id and id ~= "satchel" then
				offered[#offered + 1] = id
				if slot == index then selected = id end
			end
			return false
		end)
		if selected then return shared.wr_sv_prepare(offered, selected, npc) end
	end

	function B.wr_sv_offer(pick)
		if pick.kind ~= "offer" or not pick.item then return end
		local selected = pick.item:match("^item_dark_carnival_relic_([%w_]+)$")
		if not selected or selected == "satchel" then return end
		local offered, found = {}
		for _, entry in ipairs(shop.specials.offers) do
			local id = entry.item and entry.item:match("^item_dark_carnival_relic_([%w_]+)$")
			if id and id ~= "satchel" then
				offered[#offered + 1] = id
				if entry.index == pick.index and id == selected then found = true end
			end
		end
		if found then return shared.wr_sv_prepare(offered, selected, "limited_time_offer") end
	end
end

local function souvenir_stats(v, relic)
	if not v then return nil end
	local kind = dialog and STATS.npc_kind(dialog.npc)
	local o = (kind and v.dialogs[kind] or {})[relic] or (v.dialogs.DoorPrize or {})[relic]
	local held = v.souvenirs[relic]
	local st = {wr = held and held.wr, runs = held and held.n or 0, pick = o and o.offered >= 3 and o.pick_rate or nil}
	if st.runs < 2 and not st.pick then return nil end
	return st
end

local function best_souvenir(dialog_panel)
	local best, best_points, best_panel
	local best_new, best_new_points, best_new_panel
	local v = stats_view()
	local ach_sv = ACH.souvenir_mode()
	each_child(dialog_panel, function(p)
		if not p:IsValid() or not p:IsVisible() then return false end
		if not (p:GetID() or ""):match("^EventOption%d+$") then return end
		local relic = card_souvenir(p)
		local tier = relic and SOUVENIR_TIER[relic]
		local points = tier and TIER_POINTS[tier] or (relic and 1) or 0
		local st = relic and souvenir_stats(v, relic)
		if st then
			points = points + (st.pick or 0) * 5
			if st.wr and st.runs >= 2 then points = points + (st.wr - v.data.wr) * 100 * st.runs / (st.runs + 25) end
			points = math.max(0.5, points)
		end
		local bp_rank = relic and B.bp_souv(relic)
		if bp_rank then points = points + 3 - bp_rank * 0.5 end
		if relic then
			if not best_points or points > best_points then best, best_points, best_panel = relic, points, p end
			if ach_sv and not ACH.has_souvenir(relic) and (not best_new_points or points > best_new_points) then
				best_new, best_new_points, best_new_panel = relic, points, p
			end
		end
		return false
	end)
	if ach_sv and best_new then return best_new, best_new_points, best_new_panel end
	return best, best_points, best_panel
end

local function option_panel(dialog_panel, key)
	local titles = key and OPTION_TITLES[key]
	if not titles then return nil end
	local exact, partial
	each_child(dialog_panel, function(p)
		local t = text_of(p)
		if not t or t == "" then return end
		local ut = upper(t)
		for _, want in ipairs(titles) do
			if want and want ~= "" then
				if t == want or ut == upper(want) then
					exact = p
					return false
				elseif not partial and #want >= 4 and ut:find(upper(want), 1, true) then
					partial = p
				end
			end
		end
	end)
	local found = exact or partial
	for _ = 1, 16 do
		if not found then break end
		local ok_v, val = pcall(B._pvalid, found)
		if not (ok_v and val) then found = nil; break end
		local ok_id, fid = pcall(B._pid, found)
		if ok_id and type(fid) == "string" and fid:match("^EventOption%d+$") then break end
		local ok_p, par = pcall(B._pparent, found)
		found = ok_p and par or nil
	end
	if found then
		local ok_id, fid = pcall(B._pid, found)
		if not (ok_id and type(fid) == "string" and fid:match("^EventOption%d+$")) then found = nil end
	end
	return found
end

