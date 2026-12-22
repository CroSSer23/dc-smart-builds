local function read_offer(card)
	local offer = {augments = {}, parts = {}, discount = 0, pinned = false, rect = bounds(card)}
	local after_total = false
	local rows
	local card_ok, card_pin = pcall(function()
		return card:HasClass("Pinned") or card:HasClass("IsPinned") or card:HasClass("Locked") or card:HasClass("IsLocked") or card:HasClass("is_locked")
			or card:HasClass("ItemLocked") or card:HasClass("CardLocked") or card:HasClass("ShopItemLocked")
			or card:HasClass("ShopItemPinned") or card:HasClass("PinActive") or card:HasClass("Frozen")
	end)
	if card_ok and card_pin then offer.pinned = true end

	local fallback_hdr_btn
	local card_r = offer.rect
	local function check_pin_active(p)
		if p:HasClass("Pinned") or p:HasClass("IsPinned") or p:HasClass("Locked") or p:HasClass("IsLocked")
			or p:HasClass("is_locked") or p:HasClass("ItemLocked") or p:HasClass("CardLocked") or p:HasClass("ShopItemLocked")
			or p:HasClass("Selected") or p:HasClass("Active") or p:HasClass("Checked") or p:HasClass("Toggled")
			or p:HasClass("ShopItemPinned") or p:HasClass("PinActive") or p:HasClass("Frozen") then
			return true
		end
		if p.IsSelected then
			local ok_sel, sel = pcall(p.IsSelected, p)
			if ok_sel and sel == true then return true end
		end
		if (p:GetPanelType() or "") == "Image" then
			local isrc = image_src(p)
			if isrc then
				local lsrc = isrc:lower()
				if (lsrc:find("locked", 1, true) and not lsrc:find("unlocked", 1, true))
					or (lsrc:find("pinned", 1, true) and not lsrc:find("unpinned", 1, true)) then
					return true
				end
			end
		end
		return false
	end
	each_child(card, function(p)
		if not p:IsVisible() then return false end
		local pid = p:GetID() or ""
		if pid == "ItemComponentContainer" then rows = p return false end
		local lpid = pid:lower()
		local pt = p:GetPanelType() or ""
		local is_pin_img = false
		if pt == "Image" then
			local src_i = image_src(p)
			if src_i and (src_i:lower():find("pin", 1, true) or src_i:lower():find("lock", 1, true)) then
				is_pin_img = true
			end
		end
		if lpid:find("pin", 1, true) or lpid:find("lock", 1, true)
			or lpid:find("freeze", 1, true) or lpid:find("keep", 1, true)
			or p:HasClass("PinButton") or p:HasClass("LockButton") or p:HasClass("PinIcon")
			or p:HasClass("PinToggle") or p:HasClass("FreezeButton") or is_pin_img then
			local tgt = p
			if is_pin_img or pt == "Image" then
				local par = p:GetParent()
				if par and par ~= card then
					local ppt = par:GetPanelType() or ""
					local plid = (par:GetID() or ""):lower()
					if ppt == "Button" or ppt == "ToggleButton" or plid:find("pin", 1, true) or plid:find("lock", 1, true) then
						tgt = par
					end
				end
			end
			offer.pin_panel = tgt
			if check_pin_active(tgt) or check_pin_active(p) then
				offer.pinned = true
			end
		elseif not offer.pin_panel and pt ~= "DOTAItemImage" and pt ~= "Label" then
			local pr = bounds(p)
			local near_top = (not card_r) or (pr and pr.y <= card_r.y + 165)
			local is_btn = (pt == "Button" or pt == "ToggleButton" or pt == "TextButton")
			local is_centered_round = card_r and pr and pr.w >= 18 and pr.w <= 48 and pr.h >= 18 and pr.h <= 48
				and math.abs(pr.w - pr.h) <= 10
				and math.abs((pr.x + pr.w * 0.5) - (card_r.x + card_r.w * 0.5)) <= card_r.w * 0.25
				and pr.y >= card_r.y + 18 and pr.y <= card_r.y + 115
			if pr and near_top and ((is_btn and pr.w >= 14 and pr.w <= 68 and pr.h >= 14 and pr.h <= 68) or is_centered_round) then
				local lbl = text_of(p)
				if not lbl or lbl == "" then
					if is_btn or not fallback_hdr_btn then
						fallback_hdr_btn = p
					end
					if check_pin_active(p) then offer.pinned = true end
				end
			end
		end
		if not offer.icon_item and pt == "DOTAItemImage" then offer.icon_item = item_from_src(image_src(p)) end
		if not offer.item and (p:GetPanelType() or "") == "Image" then
			local itn = item_from_src(image_src(p))
			if itn and not itn:find("pin", 1, true) and not itn:find("lock", 1, true) then
				offer.item = itn
			end
		end
		local t = text_of(p)
		if t and t ~= "" then
			if not offer.item and item_by_title(t) then
				offer.item = item_by_title(t)
			elseif t:find(":") then
				local tail = t:match(":%s*(.+)$")
				if tail and not offer.price and is_number(tail) then
					offer.price = number_of(tail)
				elseif not t:find("%d") then
					after_total = true
				end
			elseif after_total and not offer.price and is_number(t) then
				offer.price = number_of(t)
			end
		end
	end)
	if not offer.pin_panel and fallback_hdr_btn then
		offer.pin_panel = fallback_hdr_btn
	end
	offer.item = offer.item or offer.icon_item
	if not offer.item and rows and not B.offer_id_diag then
		B.offer_id_diag = true
		local seen = {}
		each_child(card, function(p)
			if #seen < 24 then seen[#seen + 1] = string.format("%s#%s=%s", p:GetPanelType() or "?", p:GetID() or "", tostring(text_of(p) or image_src(p) or "")) end
		end)
		Log.Write("[Build] Card item not identified: " .. table.concat(seen, " | "))
	end

	local vis_i = 0
	for i = 0, rows and rows:GetChildCount() - 1 or -1 do
		local row = rows:GetChild(i)
		if row and row:IsVisible() then
			local recipe = row:HasClass("IsRecipe")
			local disabled = row:HasClass("Disabled") or row:HasClass("RecipeLocked") or row:HasClass("Locked")
			local part = {owned = row:HasClass("OwnedItem") and not recipe, recipe = recipe, disabled = disabled, augments = {}, index = i, vis_index = vis_i, panel = row, rect = bounds(row)}
			vis_i = vis_i + 1
			local numbers, saw_recipe_lbl = {}, false
			each_child(row, function(p)
				if not p:IsVisible() then return false end
				local pt = p:GetPanelType()
				if pt == "DOTADarkCarnivalAugmentDetails" then
					local aug = read_augment(p)
					if aug then part.augments[#part.augments + 1] = aug end
					return false
				end
				if not part.item and pt == "Image" then
					local itn = item_from_src(image_src(p))
					if itn then part.item = itn end
				end
				local t = pt == "Label" and p:GetText() or nil
				if not t or t == "" then return end
				if t:find("%%") and t:find("-") then
					offer.discount = math.max(offer.discount, number_of(t) or 0)
				elseif is_number(t) then
					numbers[#numbers + 1] = number_of(t)
				else
					local up_t = upper(t)
					if up_t:find("RECIPE", 1, true) or up_t:find("РЕЦЕПТ", 1, true) then
						saw_recipe_lbl = true
					elseif not part.recipe and (up_t == "OWNED" or up_t == "ЕСТЬ"
						or up_t:find("ЕСТЬ У ВАС", 1, true) or up_t:find("ИМЕЕТСЯ", 1, true)
						or up_t:find("В НАЛИЧИИ", 1, true) or up_t:find("КУПЛЕНО", 1, true)
						or up_t:find("ПРИОБРЕТЕНО", 1, true)) then
						part.owned = true
					end
					if not part.item then
						part.item = item_by_title(t)
					end
				end
			end)
			part.price = numbers[#numbers]
			part.old = numbers[1]
			if not part.recipe and not part.item and part.price and rows and i == rows:GetChildCount() - 1 then
				local od = offer.item and ITEM_DATA[offer.item]
				local expects_recipe = not (od and od.parts)
				if od and od.parts then
					for _, cp in ipairs(od.parts) do
						if cp:find("^item_recipe_") then expects_recipe = true break end
					end
				end
				if expects_recipe then saw_recipe_lbl = true end
			end
			if saw_recipe_lbl and not part.recipe then
				part.recipe = true
				part.owned = false
			end
			if part.recipe and not part.item and offer.item then
				local base = offer.item:gsub("^item_", "")
				local rname = "item_recipe_" .. base
				if not ITEM_IDS[rname] then
					local dcr = "item_recipe_dc_" .. base:gsub("^dc_", "")
					if ITEM_IDS[dcr] then rname = dcr end
				end
				part.item = rname
			end
			if not part.owned then
				local row_disc = (part.price and part.old and part.price < part.old) or (offer.discount or 0) > 0
				for _, aug in ipairs(part.augments) do
					if #part.augments == 1 and part.price and part.old and part.price > part.old then
						aug.premium = part.price - part.old
					end
					if row_disc then aug.discounted = true end
					aug.row = i
					offer.augments[#offer.augments + 1] = aug
				end
			end
			offer.parts[#offer.parts + 1] = part
		end
	end

	local odata = offer.item and ITEM_DATA[offer.item]
	if odata and odata.parts then
		local unresolved = {}
		for _, p in ipairs(offer.parts) do
			if not p.item and not p.recipe then unresolved[#unresolved + 1] = p end
		end
		if #unresolved > 0 then
			local function remaining(parts)
				local rem = {}
				for _, id in ipairs(parts) do
					if not id:find("^item_recipe_") then rem[#rem + 1] = id end
				end
				for _, p in ipairs(offer.parts) do
					if p.item and not p.recipe then
						local found
						for i, id in ipairs(rem) do
							if B.same_item(id, p.item) then found = i break end
						end
						if not found then return end
						table.remove(rem, found)
					end
				end
				return rem
			end
			local rem = remaining(odata.parts)
			for _, parts in pairs(B.RECIPE_VARIANTS[offer.item] or {}) do
				local other = remaining(parts)
				if rem and other then rem = nil break end
				rem = rem or other
			end
			rem = rem or {}
			local left = {}
			for _, p in ipairs(unresolved) do
				local ref = p.old or p.price
				local hit_i
				if ref and ref > 0 then
					for ri, cname in ipairs(rem) do
						local cd = ITEM_DATA[cname]
						if cd and cd.c == ref then
							if hit_i then hit_i = nil break end
							hit_i = ri
						end
					end
				end
				if hit_i then
					p.item = table.remove(rem, hit_i)
				else
					left[#left + 1] = p
				end
			end
			if #left > 0 and #left == #rem then
				for i, p in ipairs(left) do p.item = rem[i] end
			end
		end
	end

	offer.rect = bounds(card)
	offer.panel = card
	return offer
end

