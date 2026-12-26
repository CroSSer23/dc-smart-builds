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

function B.npc_board_summary()
	local t = os.clock()
	local c = B._npc_board_c
	local hero = Heroes.GetLocal()
	if c and c.hero == hero and c.changed == B.tool_revision and t < c.until_t then return c.board end
	local v = stats_view()
	local prof = hero_profile(v)
	local view = B.read_grid and B.read_grid(true) or nil
	local by_item, _, counts, ids = B.AUG.read_affix_manager(B.game_mode())
	view = B.AUG.charge_grid(hero, counts, by_item, ids, view)
	local board = B.AUG.board_summary(hero, view, {
		affix_by_item = by_item, keep_score = B.keep_score, eval_worth = augment_worth,
		item_data = ITEM_DATA, prof = prof, v = v, state = inventory_state(prof, v),
	})
	B._npc_board_c = {until_t = t + 0.5, board = board, hero = hero, changed = B.tool_revision}
	return board
end

function B.find_item_option_card(panel, want_item)
	if not (panel and want_item and want_item ~= "") then return nil end
	local want_short = want_item:gsub("^item_", ""):lower()
	local found = nil
	each_child(panel, function(p)
		if found or not p:IsVisible() then return false end
		local id = p:GetID() or ""
		if not id:match("^EventOption%d+$") then return end
		local matched = false
		each_child(p, function(c)
			if matched or not c:IsVisible() then return false end
			local txt = text_of(c)
			if txt and txt ~= "" and item_by_title(txt) == want_item then matched = true; return false end
			if c:GetPanelType() == "Image" then
				local src = image_src(c)
				if type(src) == "string" and src:lower():find(want_short, 1, true) then matched = true; return false end
			end
		end)
		if matched then found = p end
		return false
	end)
	return found
end

function B.pick_splashy_card(panel, hero)
	if not (panel and hero and Hero and Hero.GetPrimaryAttribute) then return nil end
	local ok_a, pa = pcall(Hero.GetPrimaryAttribute, hero)
	if not (ok_a and type(pa) == "number") then return nil end
	if pa < 0 or pa > 2 then return nil end
	local want = ({"str", "agi", "int"})[pa + 1]
	local best = nil
	each_child(panel, function(p)
		if best or not p:IsVisible() then return false end
		local id = p:GetID() or ""
		if not id:match("^EventOption%d+$") then return end
		local blob = ""
		each_child(p, function(c)
			if not c:IsVisible() then return false end
			local t = text_of(c)
			if t and t ~= "" then blob = blob .. " " .. t end
		end)
		local swap, gain, loss, small = B.splashy_trade(blob)
		if swap and small and gain == want and loss and loss ~= "str" and loss ~= gain then best = p end
		return false
	end)
	return best
end

local function npc_choice(npc)
	local short = npc:gsub("^npc_dota_dark_carnival_funhouse_event_npc_", "")
	local hero = Heroes.GetLocal()
	local hints = S.npc_hint
	local v = stats_view()
	local diff = B.match_difficulty() or 1
	local board = B.npc_board_summary()
	local dec_key, want_item, safe_dismiss = B.AUG.npc_decision(short, hero, hero_key(), diff, is_caster(), board, v)
	if safe_dismiss then return hints[short] or "", nil, nil, true end
	if dec_key then
		local h = hints[short]
		if short == "doozy" then
			h = dec_key == "doozy_item_extra_charge" and (hints.doozy_charge or "+1 Item Charge") or hints.doozy
		elseif short == "tonko" then
			h = dec_key == "tonko_aoe_bonus" and hints.tonko_caster or (dec_key == "tonko_cooldown_reduction" and hints.tonko_other or hints.tubby_ranged)
		elseif short == "zappy" then
			h = dec_key == "zappy_spell_amp" and hints.zappy_caster or (dec_key == "zappy_magic_resistance" and hints.zappy_other or hints.tubby_ranged)
		elseif short == "tubby" then
			h = dec_key == "tubby_grow" and hints.tubby_melee or hints.tubby_ranged
		end
		return h, dec_key, want_item, false
	end
	local keys = {
		ogre_magi = "ogre_magi_random_gold", egg_keeper = "egg_keeper_take_egg",
		rubick = "rubick_buy_item_dark_carnival_tome_of_aghanim",
	}
	return hints[short], keys[short], nil, false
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
	return has_picture and (relic or src_relic) or nil, has_picture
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

B.SOUVENIR_REWARDS = {
	["LEGENDARY SOUVENIR AUGMENT"] = 2, ["ЛЕГЕНДАРНАЯ ПРИМОЧКА ДЛЯ СУВЕНИРА"] = 2,
	["RARE SOUVENIR AUGMENT"] = 1, ["РЕДКАЯ ПРИМОЧКА ДЛЯ СУВЕНИРА"] = 1,
}

function B.souvenir_reward_kind(card)
	local rarity, trade
	each_child(card, function(p)
		if not p:IsVisible() then return false end
		local t = text_of(p)
		if not t or t == "" then return end
		local name = upper(t):match("^%s*(.-)%s*$")
		if name:find("^TRADE YOUR ") or name:find("^ЗАМЕНИТЬ ") then trade = true end
		rarity = B.SOUVENIR_REWARDS[name] or rarity
	end)
	if trade then return -1 end
	if rarity and not card:HasClass("Disabled") and not card:HasClass("CannotAfford") then return rarity end
end

function B.meta_rank(prof, key)
	local route = prof and prof.bias and prof.bias.meta
	if route then
		for i, id in ipairs(route.relics) do if id == key then return i end end
	end
end

function B.prefer_augment(prof, rarity, key, fit, extra, st)
	local bias = prof and prof.bias
	if not (rarity and bias and bias.meta) then return false end
	local n, sum = 0, 0
	for id, owned in pairs(bias.held or {}) do
		if owned then
			n = n + 1
			local rank = B.meta_rank(prof, id)
			if not B.skip_souvenir(id) then sum = sum + (rank == 1 and 1 or rank and 0.8 or 0.35) end
		end
	end
	if n == 0 or sum == 0 then return false end
	if not key then return true end
	local rank = B.meta_rank(prof, key)
	if rank == 1 or (key == "kraken_shell" and B.kunkka_sabre()) then return false end
	local quality = rank and (rank == 2 and 0.92 or 0.77) or (TIER_POINTS[SOUVENIR_TIER[key]] or 2) * 0.14
	local stats = st and st.pick and math.min(0.15, st.pick * 0.15) or 0
	local gain = (rarity == 2 and 0.54 or 0.19) + (sum / n) * 0.45
	return gain > quality * (fit or 1) + math.min(0.20, (extra or 0) * 0.15) + stats
end

local function best_souvenir(dialog_panel, npc)
	local upgrade, rarity, best_fit, best_extra, best_stats
	local crumpy = npc and (npc:find("crumpy", 1, true) or npc:find("souvenir_dealer", 1, true))
	local best, best_points, best_panel
	local best_new, best_new_points, best_new_panel
	local v = stats_view()
	local prof = hero_profile(v)
	B.room_profile(prof)
	local ach_sv = ACH.souvenir_mode()
	each_child(dialog_panel, function(p)
		if not p:IsValid() or not p:IsVisible() then return false end
		if not (p:GetID() or ""):match("^EventOption%d+$") then return end
		if crumpy then
			local kind = B.souvenir_reward_kind(p)
			if kind then
				if kind > 0 and kind > (rarity or 0) then upgrade, rarity = p, kind end
				return false
			end
		end
		local relic = card_souvenir(p)
		local fit = relic and B.souvenir_fit(relic, prof) or 0
		if fit <= 0 then return false end
		local host, extra, blocked = "item_dark_carnival_relic_" .. relic, 0, false
		each_child(p, function(d)
			if blocked or not d:IsVisible() then return false end
			if d:GetPanelType() ~= "DOTADarkCarnivalAugmentDetails" then return end
			local aug = read_augment(d)
			if aug then
				local w = not B.block_auto_card(aug, host) and augment_worth(aug, host, prof, v) or -1
				if w < 0 then blocked = true else extra = extra + w / 1000 end
			end
			return false
		end)
		if blocked then return false end
		extra = math.min(1.25, extra)
		local tier = SOUVENIR_TIER[relic]
		local points = tier and TIER_POINTS[tier] or 1
		local st = souvenir_stats(v, relic)
		if st then
			points = 10 + (st.pick or 0) * 5
			if v and v.data and v.data.wr and st.wr and st.runs >= 2 then points = points + (st.wr - v.data.wr) * 100 * st.runs / (st.runs + 25) end
		end
		points = math.max(0.1, points + extra) * fit
		local bp_rank = B.bp_souv(relic)
		if bp_rank then points = points + 3 - bp_rank * 0.5 end
		if relic == "kraken_shell" and B.kunkka_sabre() then points = points + 20 end
		local rank = B.meta_rank(prof, relic)
		if rank and fit >= 0.9 then points = points + (rank == 1 and 17 or 7 / rank) * prof.bias.confidence end
		if not best_points or points > best_points then
			best, best_points, best_panel = relic, points, p
			best_fit, best_extra, best_stats = fit, extra, st
		end
		if ach_sv and not ACH.has_souvenir(relic) and (not best_new_points or points > best_new_points) then
			best_new, best_new_points, best_new_panel = relic, points, p
		end
		return false
	end)
	if ach_sv and best_new then return best_new, best_new_points, best_new_panel end
	if upgrade and ((ui and ui.souvenir_focus and ui.souvenir_focus:Get() and next(B.held_relics()) ~= nil)
		or B.prefer_augment(prof, rarity, best, best_fit, best_extra, best_stats)) then
		return nil, nil, upgrade, rarity
	end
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

