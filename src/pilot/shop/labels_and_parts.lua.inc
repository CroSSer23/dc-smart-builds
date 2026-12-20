local function visible_labels(panel)
	local out = {}
	each_child(panel, function(p)
		if not p:IsVisible() then return false end
		local t = text_of(p)
		if t and t ~= "" then out[#out + 1] = t end
	end)
	return out
end


local function match_craftable_from_inv(price, counts, used_names)
	if not (counts and price and price >= 0) then return nil, {} end
	local match_name, match_parts, weak_name, weak_parts, weak_dup
	for cname, d in pairs(ITEM_DATA) do
		if d and not d.offer_only and d.parts and #d.parts >= 1
			and B.same_count(counts, cname) == 0 and not (used_names and used_names[cname]) then
			local need = {}
			local non_rec = 0
			local parts_cost = 0
			local has_recipe = false
			for _, p in ipairs(B.recipe_parts(cname, counts)) do
				if p:find("^item_recipe_") then
					has_recipe = true
				else
					non_rec = non_rec + 1
					need[p] = (need[p] or 0) + 1
					parts_cost = parts_cost + B.item_cost(p, 0)
				end
			end
			if non_rec >= 1 and (has_recipe or non_rec >= 2) then
				local ok_all = true
				local consumed = {}
				for pn, q in pairs(need) do
					if B.same_count(counts, pn) < q then ok_all = false break end
					for _ = 1, q do consumed[#consumed + 1] = pn end
				end
				if ok_all then
					local full_c = B.item_cost(cname, 0)
					local rec_c = math.max(0, full_c - parts_cost)
					local eligible = price == 0 and not has_recipe and non_rec >= 2
					if price > 0 then
						local err = math.min(
							math.abs(rec_c - price),
							math.abs(rec_c * 0.80 - price),
							math.abs(rec_c * 1.15 - price)
						)
						eligible = (rec_c > 0 and err <= math.max(450, price * 0.45))
							or (rec_c == 0 and non_rec >= 2 and price <= 2500)
					end
					if eligible and price > 0 and rec_c == 0 then
						weak_dup = weak_name ~= nil
						weak_name, weak_parts = cname, consumed
					elseif eligible then
						if match_name then return nil, {} end
						match_name, match_parts = cname, consumed
					end
				end
			end
		end
	end
	if not match_name and weak_name then
		if weak_dup then return nil, {} end
		match_name, match_parts = weak_name, weak_parts
	end
	return match_name, match_parts or {}
end

local function read_craftable_specials(specials, counts)
	specials.crafts = {}
	local basic = find("BasicItemsContainer")
	if not basic then return end
	local shop_root = basic
	for _ = 1, 5 do
		local par = shop_root:GetParent()
		if not par then break end
		local pid = (par:GetID() or ""):lower()
		shop_root = par
		if pid:find("shop", 1, true) and not pid:find("container", 1, true) then break end
	end

	local skip_ids = {
		BasicItemsContainer = true,
		EnchantmentScrollsContainer = true,
		LimitedTimeOffersContainer = true,
		LifeItem = true,
		RerollItem = true,
	}
	local function is_non_craft_str(s)
		if not s or s == "" then return false end
		local us = upper(s)
		return us:find("LIFE", 1, true) ~= nil or us:find("REROLL", 1, true) ~= nil
			or us:find("REFRESH", 1, true) ~= nil or us:find("TOME", 1, true) ~= nil
			or us:find("SOCKET", 1, true) ~= nil or us:find("SCROLL", 1, true) ~= nil
			or us:find("ENCHANT", 1, true) ~= nil or us:find("LOCK", 1, true) ~= nil
			or us:find("PIN", 1, true) ~= nil or us:find("TOOL", 1, true) ~= nil
			or us:find("ЖИЗН", 1, true) ~= nil or us:find("ОБНОВ", 1, true) ~= nil
			or us:find("СВИТОК", 1, true) ~= nil or us:find("СВИТК", 1, true) ~= nil
			or us:find("СОКЕТ", 1, true) ~= nil or us:find("ЯЧЕЙК", 1, true) ~= nil
			or us:find("РЕРОЛЛ", 1, true) ~= nil or us:find("КНИГ", 1, true) ~= nil
			or us:find("ФОЛИАНТ", 1, true) ~= nil or us:find("ПРИМОЧК", 1, true) ~= nil
			or us:find("ЗАКРЕП", 1, true) ~= nil or us:find("ЗАМЕНИТ", 1, true) ~= nil
			or us:find("ПЕРЕБРОС", 1, true) ~= nil or us:find("СМЕНИТ", 1, true) ~= nil
			or us:find("REPLACE", 1, true) ~= nil
	end
	local cand_btns, seen_p = {}, {}
	local function extract_craft_btn(btn)
		if not btn or seen_p[btn] or not btn:IsVisible() then return end
		if btn == specials.reroll_panel or (specials.life and btn == specials.life.panel) then return end
		local bid = btn:GetID() or ""
		if skip_ids[bid] or is_non_craft_str(bid) then return end
		if btn:HasClass("Purchased") or btn:HasClass("Hidden") or btn:HasClass("Empty") then return end
		local has_icon, price, title_item, rejected = false, nil, nil, false
		local icon_item = nil
		each_child(btn, function(p)
			if rejected or not p:IsVisible() then return false end
			if p == specials.reroll_panel or (specials.life and p == specials.life.panel) then rejected = true return false end
			local pid = p:GetID() or ""
			if skip_ids[pid] or is_non_craft_str(pid) then rejected = true return false end
			local pt = p:GetPanelType() or ""
			if pt == "DOTAItemImage" then
				has_icon = true
			elseif pt == "Image" then
				local src = image_src(p)
				local itn = item_from_src(src)
				if itn then has_icon = true; icon_item = icon_item or itn end
			elseif pt == "Label" then
				local txt = p:GetText()
				if txt and txt ~= "" then
					if is_non_craft_str(txt) then rejected = true return false end
					if is_number(txt) then
						local n = number_of(txt)
						if n and ((n == 0 and txt:match("^%s*0%s*$")) or (n >= 50 and n <= 15000)) then
							if price ~= nil then rejected = true return false end
							price = n
						end
					elseif not title_item then
						title_item = item_by_title(txt)
					end
				end
			end
		end)
		if not rejected and has_icon and price then
			seen_p[btn] = true
			cand_btns[#cand_btns + 1] = {
				panel = btn,
				rect = bounds(btn),
				price = price,
				hint_item = title_item or icon_item,
			}
		end
	end

	local CRAFT_BOX_IDS = {
		CraftableItemsContainer = true, CraftableFromInventory = true, CraftableContainer = true,
		InventoryCraftContainer = true, CraftableRecipesContainer = true, CraftableItems = true,
		RecipeUpgradesContainer = true, UpgradeItemsContainer = true, InventoryUpgradesContainer = true,
		AvailableUpgradesContainer = true, AvailableRecipesContainer = true, CombineItemsContainer = true,
		QuickCraftContainer = true, QuickUpgradeContainer = true, OwnedRecipesContainer = true,
		ShopCraftableContainer = true, BottomCraftContainer = true, CraftableRow = true, CraftableRecipes = true,
		RecipeBar = true, CraftableBar = true,
	}
	local craft_box, craft_lbl = nil, nil
	local cb_c = B._craft_box_c
	if cb_c then
		local ok_cv, cval = pcall(B._pvalid, cb_c)
		local ok_cs, cvis = false, false
		if ok_cv and cval then ok_cs, cvis = pcall(B._pvis, cb_c) end
		if ok_cs and cvis then craft_box = cb_c else B._craft_box_c = nil end
	end
	local t_cb = os.clock()
	if not craft_box and t_cb >= (B._craft_scan_next or 0) then
		B._craft_scan_next = t_cb + 0.85
		each_child(shop_root, function(p)
			if craft_box or not p:IsVisible() then return false end
			local pid = p:GetID() or ""
			if skip_ids[pid] then return false end
			if CRAFT_BOX_IDS[pid] then
				craft_box = p
				return false
			end
			if not craft_lbl and (p:GetPanelType() or "") == "Label" then
				local u = upper(p:GetText() or "")
				if u:find("CRAFTABLE", 1, true) or u:find("FROM INVENTORY", 1, true)
					or u:find("READY TO CRAFT", 1, true) or u:find("CAN BE CRAFTED", 1, true)
					or u:find("AVAILABLE RECIPE", 1, true) or u:find("AVAILABLE UPGRADE", 1, true)
					or u:find("МОЖНО СОБРАТ", 1, true) or u:find("МОЖНО СКРАФТ", 1, true)
					or u:find("МОЖНО СОЗДАТ", 1, true) or u:find("МОЖНО УЛУЧШ", 1, true)
					or u:find("ИЗ ИНВЕНТАР", 1, true) or u:find("ИЗ ПРЕДМЕТОВ", 1, true)
					or u:find("ДОСТУПНЫЕ РЕЦЕПТ", 1, true) or u:find("ДОСТУПНЫЕ УЛУЧШ", 1, true)
					or u:find("ДОСТУПНО ДЛЯ СБОРК", 1, true) or u:find("ГОТОВО К СБОРК", 1, true)
					or u:find("СОБРАТЬ ИЗ", 1, true) or u:find("СБОРКА ИЗ", 1, true)
					or u:find("КРАФТ ИЗ", 1, true) or u:find("РЕЦЕПТЫ ИЗ", 1, true) then
					craft_lbl = p
					return false
				end
			end
		end)
		if not craft_box and craft_lbl then craft_box = craft_lbl:GetParent() end
		if not craft_box then
			local fc = find("CraftableItemsContainer")
			local ok_fv, fvis = false, false
			if fc then ok_fv, fvis = pcall(B._pvis, fc) end
			if ok_fv and fvis then craft_box = fc end
		end
		if craft_box then B._craft_box_c = craft_box end
	end

	if craft_box then
		local sr = bounds(shop_root)
		local max_w = (sr and sr.w and sr.w > 400) and math.max(460, sr.w * 0.44) or 760
		local max_h = (sr and sr.h and sr.h > 300) and math.max(150, sr.h * 0.24) or 260
		local function scan_box(box, depth)
			if not box or depth > 4 or not box:IsVisible() then return end
			local bxid = box:GetID() or ""
			if skip_ids[bxid] then return end
			for i = 0, box:GetChildCount() - 1 do
				local ch = box:GetChild(i)
				if ch and ch:IsVisible() then
					local cid = ch:GetID() or ""
					if not skip_ids[cid] then
						local before = #cand_btns
						local pt = ch:GetPanelType() or ""
						local cr = bounds(ch)
						if cr and cr.w >= 55 and cr.w <= max_w and cr.h >= 22 and cr.h <= max_h then
							if pt == "Button" or pt == "TextButton" or pt == "ToggleButton" or ch:GetChildCount() >= 2 then
								extract_craft_btn(ch)
							end
						end
						if #cand_btns == before then
							scan_box(ch, depth + 1)
						end
					end
				end
			end
		end
		scan_box(craft_box, 0)
		if #cand_btns == 0 and craft_lbl and craft_box ~= shop_root then
			local gp = craft_box:GetParent()
			if gp and gp ~= shop_root and not skip_ids[gp:GetID() or ""] then
				local gpr = bounds(gp)
				local ok_gp = not (sr and gpr and sr.h > 300 and gpr.h > sr.h * 0.55)
				if ok_gp then scan_box(gp, 0) end
			end
		end
	end


	table.sort(cand_btns, function(a, b)
		local ax = a.rect and a.rect.x or 0
		local bx = b.rect and b.rect.x or 0
		return ax < bx
	end)
	local used_names, price_counts, named_counts = {}, {}, {}
	for _, cb in ipairs(cand_btns) do
		price_counts[cb.price] = (price_counts[cb.price] or 0) + 1
		if cb.hint_item then
			used_names[cb.hint_item] = true
			local key = cb.hint_item .. ":" .. cb.price
			named_counts[key] = (named_counts[key] or 0) + 1
		end
	end
	for idx, cb in ipairs(cand_btns) do
		local item_name, consumed = cb.hint_item, {}
		local unique_price = price_counts[cb.price] == 1
		if not unique_price and (not item_name or named_counts[item_name .. ":" .. cb.price] ~= 1) then goto next_craft end
		if item_name and ITEM_DATA[item_name] and ITEM_DATA[item_name].parts then
			local used = {}
			for _, pp in ipairs(B.recipe_parts(item_name, counts or {})) do
				if not pp:find("^item_recipe_") and B.same_count(counts, pp) > (used[pp] or 0) then
					consumed[#consumed + 1] = pp
					if B.RECIPE_VARIANTS[item_name] then used[pp] = (used[pp] or 0) + 1 end
				end
			end
		elseif not item_name then
			item_name, consumed = match_craftable_from_inv(cb.price, counts, used_names)
		end
		local unknown_craft = false
		if item_name then
			used_names[item_name] = true
		else
			item_name = "item_dc_craft_" .. tostring(idx - 1)
			unknown_craft = true
		end
		specials.crafts[#specials.crafts + 1] = {
			kind = "craft",
			index = idx - 1,
			item = item_name,
			consumed = consumed,
			unknown_craft = unknown_craft,
			unique_price = unique_price,
			price = cb.price,
			cost = cb.price,
			panel = cb.panel,
			rect = cb.rect,
		}
		::next_craft::
	end
	if counts and next(counts) and type(ITEM_DATA) == "table" and type(ITEM_IDS) == "table" then
		local have_craft = {}
		for _, cr in ipairs(specials.crafts) do
			if cr.item then have_craft[cr.item] = true end
		end
		local boot_br = B.owned_boot_branch and B.owned_boot_branch(counts) or nil
		local sv = B.stats_view()
		for cname, d in pairs(ITEM_DATA) do
			if d and not d.offer_only and d.parts and #d.parts >= 2 and not have_craft[cname]
				and not (B.NEVER_BUY and B.NEVER_BUY[cname])
				and not (B.EARLY_JUNK and B.EARLY_JUNK[cname])
				and not (B.DUAL_SWORDS[cname] and B.dual_blocks_trident(cname, sv))
				and not (B.DISASM_FOR.item_satanic[cname] and B.dual_blocks_trident(cname, sv))
				and not (cname == "item_trident" and ITEM_DATA.item_dc_trident)
				and not B.eats_reserved(cname, sv)
				and not (B.same_count and B.same_count(counts, cname) > 0)
				and not (boot_br and B.is_wrong_boot_sibling and B.is_wrong_boot_sibling(cname, boot_br, counts)) then
				local rec_p, need_ok, non_rec_n, parts_sum = nil, true, 0, 0
				local rem = {}
				for ok, oc in pairs(counts) do rem[ok] = oc end
				local parts = B.recipe_parts(cname, counts)
				for _, p in ipairs(parts) do
					if p:find("^item_recipe_") then
						if rec_p then need_ok = false; break end
						rec_p = p
					else
						non_rec_n = non_rec_n + 1
						local fk = nil
						for ok, oc in pairs(rem) do
							if oc > 0 and (ok == p or (B.same_item and B.same_item(ok, p))) then
								fk = ok; break
							end
						end
						if fk then
							rem[fk] = rem[fk] - 1
							parts_sum = parts_sum + ((ITEM_DATA[p] and ITEM_DATA[p].c) or 0)
						else
							need_ok = false; break
						end
					end
				end
				if need_ok and non_rec_n >= 2 then
					local rid, rprice, no_rec = nil, nil, false
					if rec_p then
						rid = ITEM_IDS[rec_p]
						if not rid then
							local sh = cname:gsub("^item_", "")
							rid = ITEM_IDS["item_recipe_" .. sh]
								or (sh:find("^dc_") and ITEM_IDS["item_recipe_" .. sh:gsub("^dc_", "")])
								or ITEM_IDS["item_recipe_dc_" .. sh]
						end
						rprice = math.max(50, (d.c or 0) - parts_sum)
					else
						rid = ITEM_IDS[cname]
						rprice = 0
						no_rec = true
					end
					if rid then
						local cons = {}
						for _, p in ipairs(parts) do
							if not p:find("^item_recipe_") then cons[#cons + 1] = p end
						end
						have_craft[cname] = true
						specials.crafts[#specials.crafts + 1] = {
							kind = "craft",
							index = #specials.crafts,
							item = cname,
							consumed = cons,
							unknown_craft = false,
							synthetic = true,
							no_recipe = no_rec,
							price = rprice,
							cost = rprice,
						}
					end
				end
			end
		end
	end
	for _, uc in ipairs(specials.crafts) do
		if uc.unknown_craft then
			local hit, n_hit = nil, 0
			for _, sc in ipairs(specials.crafts) do
				if sc.synthetic and not sc.dup_of_button and not sc.no_recipe and math.abs((sc.price or 0) - (uc.price or -1000)) <= 25 then
					hit, n_hit = sc, n_hit + 1
				end
			end
			if n_hit == 1 then
				uc.item, uc.consumed, uc.unknown_craft = hit.item, hit.consumed, false
				hit.dup_of_button = true
			end
		end
	end
	local kept_cr = {}
	for _, cr in ipairs(specials.crafts) do
		if not cr.dup_of_button and not (cr.item and B.craft_fail and (B.craft_fail[cr.item] or 0) >= (cr.unknown_craft and 1 or 2)) then kept_cr[#kept_cr + 1] = cr end
	end
	specials.crafts = kept_cr
end

