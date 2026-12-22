local cached = {}
local function find(id, prefer_custom)
	local panel = cached[id]
	local t_now = os.clock()
	B._find_next = B._find_next or {}
	if panel then
		local ok, valid = pcall(B._pvalid, panel)
		if not (ok and valid) then
			cached[id], panel = nil, nil
		elseif not prefer_custom then
			return panel
		end
	end
	if t_now < (B._find_next[id] or 0) then return panel end
	B._find_next[id] = t_now + 0.25
	local hud = Panorama.GetPanelByName("DotaHud", false)
	if not hud or not B._pvalid(hud) then return panel end
	local function inspect(p)
		if not B._pvalid(p) or p:GetID() ~= id then return false end
		if not prefer_custom then return true, true end
		local custom, visible = false, true
		for _ = 1, 18 do
			if p == hud then return custom, visible end
			if not B._pvalid(p) then return false end
			visible = visible and B._pvis(p)
			custom = custom or p:GetID() == "CustomUIRoot"
			p = p:GetParent()
		end
		return false
	end
	local fallback
	local function accept(p)
		if not p then return false end
		local ok, valid, visible = pcall(inspect, p)
		if not (ok and valid) then return false end
		if visible then
			cached[id] = p
			return true
		end
		fallback = fallback or p
		return false
	end
	if accept(panel) then return panel end
	local cached_fallback = fallback
	fallback = nil
	if prefer_custom then
		local ok_cr, croot = pcall(B._pfind, hud, "CustomUIRoot")
		if ok_cr and croot and B._pvalid(croot) then
			local ok_cf, cf = pcall(B._pfind, croot, id)
			if ok_cf and accept(cf) then return cf end
		end
	end
	local ok_f, hf = pcall(B._pfind, hud, id)
	if ok_f and accept(hf) then return hf end
	if prefer_custom and type(XHelpers) == "table" then
		local success, panels = pcall(function()
			local api = XHelpers.XPanorama
			if not api or type(api.GetPanelsByPath) ~= "function" then return end
			local path = "DotaHud/CustomUIRoot"
			return api:GetPanelsByPath(id == "CustomUIRoot" and path or path .. "/" .. id, false)
		end)
		if success and type(panels) == "table" then
			for _, candidate in pairs(panels) do
				if accept(candidate) then return candidate end
			end
		end
	end
	cached[id] = fallback or cached_fallback
	return cached[id]
end

local function each_child(panel, fn, depth)
	if not panel then return end
	depth = depth or 0
	if depth > 14 then return end
	local ok_v, valid = pcall(B._pvalid, panel)
	if not (ok_v and valid) then return end
	local ok_n, count = pcall(B._pchild_cnt, panel)
	if not (ok_n and type(count) == "number") then return end
	for i = 0, count - 1 do
		local ok_c, child = pcall(B._pchild_at, panel, i)
		if ok_c and child then
			local ok_cv, cvalid = pcall(B._pvalid, child)
			if ok_cv and cvalid then
				local ok_f, res = pcall(fn, child)
				if ok_f and res ~= false then each_child(child, fn, depth + 1) end
			end
		end
	end
end

local function text_of(panel)
	if not panel then return nil end
	local ok_t, txt = pcall(B._ptext, panel)
	return ok_t and txt or nil
end

local function bounds(panel)
	if not panel then return nil end
	local ok_b, b = pcall(B._pbounds, panel)
	if not (ok_b and b) then return nil end
	return b
end

local function item_from_src(src)
	if not src then return nil end
	local name = src:match("items/dark_carnival_game_mode/([%w_]+)%.png") or src:match("items/([%w_]+)%.png")
	return name and ("item_" .. name) or nil
end

local function image_src(panel)
	if not panel then return nil end
	local ok_t, pt = pcall(panel.GetPanelType, panel)
	if ok_t and pt == "Image" then
		local ok_s, src = pcall(panel.GetImageSrc, panel)
		return ok_s and src or nil
	end
	if ok_t and pt == "DOTAItemImage" then
		local ok_s, src = pcall(panel.GetImageSrc, panel)
		if ok_s and type(src) == "string" and item_from_src(src) then return src end
		local ok_n, nm = pcall(function() return panel:GetAttributeString("itemname", "") end)
		if ok_n and type(nm) == "string" and nm ~= "" then return "items/" .. (nm:gsub("^item_", "")) .. ".png" end
	end
end

local function upper(text)
	text = text:gsub("[a-z]", string.upper)
	text = text:gsub("\xD0([\xB0-\xBF])", function(c) return "\xD0" .. string.char(c:byte() - 0x20) end)
	text = text:gsub("\xD1([\x80-\x8F])", function(c) return "\xD0" .. string.char(c:byte() + 0x20) end)
	return (text:gsub("\xD1\x91", "\xD0\x81"))
end

local ITEM_IDS = __require("assets.dc_item_ids")

local function item_by_title(text)
	if not text or text == "" then return nil end
	return ITEM_BY_TITLE[text] or ITEM_BY_TITLE[upper(text)]
end

local function number_of(text)
	if not text then return nil end
	local digits = text:gsub("[^%d]", "")
	return tonumber(digits)
end

local function is_number(text)
	if not text then return false end
	local clean = text:gsub("\194\160", " "):gsub("\226\128\175", " "):gsub("\226\128[\128-\139]", " ")
	return clean:find("%d") ~= nil and clean:match("^%s*[%d%., ]+%s*$") ~= nil
end

local function gold()
	local gp = B._gold_panel
	if gp then
		local ok_v, valid = pcall(B._pvalid, gp)
		local ok_vis, vis = false, false
		if ok_v and valid then ok_vis, vis = pcall(B._pvis, gp) end
		if ok_vis and vis then
			local gn = number_of(text_of(gp))
			if gn and gn > 0 then
				B.last_gold_src = "cached_gold"
				return gn
			end
		else
			B._gold_panel = nil
		end
	end
	if os.clock() < (B._gold_zero_until or 0) then
		B.last_gold_src = "zero_vis"
		return 0
	end
	local best_pos, best_panel, saw_zero, src_tag = nil, nil, false, "none"
	local function scan_panel(panel, tag)
		if not panel then return end
		local ok_vis, pvis = pcall(B._pvis, panel)
		local is_vis = ok_vis and pvis and true or false
		local own_t = text_of(panel)
		if own_t and own_t:match("%d") then
			local n = number_of(own_t)
			if n then
				if n > 0 and (is_vis or best_pos == nil) and (best_pos == nil or n > best_pos) then
					best_pos, best_panel, src_tag = n, (is_vis and panel or best_panel), tag
				elseif n == 0 and is_vis then
					saw_zero = true
				end
			end
		end
		each_child(panel, function(p)
			local t = text_of(p)
			if t and t:match("%d") then
				local n = number_of(t)
				if n then
					local ok_cv, cvis = pcall(B._pvis, p)
					local vis = is_vis and (not ok_cv or cvis)
					if n > 0 and (vis or best_pos == nil) and (best_pos == nil or n > best_pos) then
						best_pos, best_panel, src_tag = n, (vis and p or best_panel), tag
					elseif n == 0 and vis then
						saw_zero = true
					end
				end
			end
		end)
	end
	local ids = {"Currency", "ShopCurrency", "GoldLabel", "CurrencyLabel", "PlayerGold"}
	local frame = find("ShopFrame", true)
	if frame then
		for _, pid in ipairs(ids) do
			local ok_f, sp = pcall(B._pfind, frame, pid)
			if ok_f and sp then scan_panel(sp, "shop:" .. pid) end
		end
	end
	if not best_pos then
		for _, pid in ipairs(ids) do
			local cp = find(pid, true)
			if cp then scan_panel(cp, "ui:" .. pid) end
			if best_pos then break end
		end
	end
	if not best_pos and frame then
		local skip_sub = {
			BasicItemsContainer = true, EnchantmentScrollsContainer = true,
			LimitedTimeOffersContainer = true, LifeItem = true, RerollItem = true,
		}
		each_child(frame, function(p)
			local ok_id, pid = pcall(B._pid, p)
			if ok_id and pid then
				if skip_sub[pid] then return false end
				local lp = pid:lower()
				if lp:find("currency", 1, true) or lp == "gold" or lp:find("goldlabel", 1, true)
					or lp:find("goldamount", 1, true) or lp:find("playergold", 1, true) then
					local t = text_of(p)
					if t and t:match("%d") and is_number(t) then
						local n = number_of(t)
						if n and n > 0 and (best_pos == nil or n > best_pos) then
							best_pos, best_panel, src_tag = n, p, "hdr:" .. pid
						end
					end
				end
			end
		end)
	end
	if not best_pos and not saw_zero and Players and Players.GetLocal and Player and Player.GetTotalGold then
		local ok_g, pg = pcall(function()
			local lp = Players.GetLocal()
			return lp and Player.GetTotalGold(lp) or nil
		end)
		if ok_g and type(pg) == "number" and pg > 0 then
			best_pos, src_tag = math.floor(pg), "player_api"
		end
	end
	if best_panel then B._gold_panel = best_panel end
	if not best_pos then
		cached["Currency"] = nil
		B.last_gold_src = saw_zero and "zero_vis" or src_tag
		if saw_zero then B._gold_zero_until = os.clock() + 0.5 end
		return 0
	end
	B.last_gold_src = src_tag
	return best_pos
end

local function read_augment(details)
	local aug = {lines = {}}
	local ok_cl, det_eld = pcall(function()
		return details:HasClass("Eldritch") or details:HasClass("IsEldritch") or details:HasClass("Cursed") or details:HasClass("IsCurse") or details:HasClass("Negative")
	end)
	if ok_cl and det_eld then aug.rarity = -3 end
	each_child(details, function(q)
		if not q:IsVisible() then return false end
		local id = q:GetID() or ""
		if id == "AugmentDetailsEldritch" or ((id:lower():find("eldritch", 1, true) or id:lower():find("curse", 1, true)) and not B.false_curse(id)) then
			aug.rarity = -3
			each_child(q, function(r)
				local t = text_of(r)
				if t and t ~= "" then aug.lines[#aug.lines + 1] = t end
			end)
			return false
		end
		if q:HasClass("Eldritch") or q:HasClass("IsEldritch") or q:HasClass("Cursed") or q:HasClass("AffixEldritch") then
			aug.rarity = -3
		end
		local parent = q:GetParent()
		if parent and parent:GetID() == "AugmentDetailsSocket" and id ~= "" then aug.ability = id end
		if id == "AugmentAbilityImage" and not aug.icon then aug.icon = image_src(q) end
		if id == "AugmentDetailsRarityLabel" then
			local word = q:GetText() or ""
			local trimmed = word:match("^%s*(.-)%s*$") or word
			local rval = RARITY[trimmed] or RARITY[upper(trimmed)]
			if not rval then
				local uw = upper(trimmed)
				if uw:find("ELDRITCH", 1, true) or uw:find("CURS", 1, true)
					or trimmed:find("Жутк", 1, true) or trimmed:find("ЖУТК", 1, true)
					or trimmed:find("Проклят", 1, true) or trimmed:find("ПРОКЛЯТ", 1, true)
					or trimmed:find("Потусторон", 1, true) or trimmed:find("ПОТУСТОРОН", 1, true) then
					rval = -3
				elseif uw:find("IMMORTAL", 1, true) or trimmed:find("Бессмерт", 1, true) or trimmed:find("БЕССМЕРТ", 1, true) then
					rval = 8
				elseif uw:find("DIVINE", 1, true) or trimmed:find("Божеств", 1, true) or trimmed:find("БОЖЕСТВ", 1, true) then
					rval = 7
				elseif uw:find("ANCIENT", 1, true) or trimmed:find("Древн", 1, true) or trimmed:find("ДРЕВН", 1, true) then
					rval = 6
				elseif uw:find("LEGEND", 1, true) or trimmed:find("Легенд", 1, true) or trimmed:find("ЛЕГЕНД", 1, true) then
					rval = 5
				elseif uw:find("EPIC", 1, true) or uw:find("MYTH", 1, true)
					or trimmed:find("Эпичес", 1, true) or trimmed:find("ЭПИЧЕС", 1, true)
					or trimmed:find("Мифичес", 1, true) or trimmed:find("МИФИЧЕС", 1, true) then
					rval = 4
				elseif uw:find("RARE", 1, true) or trimmed:find("Редк", 1, true) or trimmed:find("РЕДК", 1, true) then
					rval = 3
				elseif uw:find("UNCOMMON", 1, true) or trimmed:find("Необыч", 1, true) or trimmed:find("НЕОБЫЧ", 1, true) then
					rval = 2
				end
			end
			if rval and rval < 0 then
				aug.rarity = rval
			else
				aug.rarity = aug.rarity or rval or 1
			end
		elseif q:HasClass("AffixName") then
			aug.title = q:GetText()
		elseif q:HasClass("AffixBodyLine") then
			aug.lines[#aug.lines + 1] = q:GetText() or ""
		end
	end)
	if (aug.rarity or 1) > 0 and #aug.lines > 0 then
		local neg_lines, pos_lines = 0, 0
		for _, ln in ipairs(aug.lines) do
			local ul = upper(ln)
			local is_cd = ul:find("COOLDOWN", 1, true) or ul:find("ПЕРЕЗАР", 1, true)
				or ul:find("MANA COST", 1, true) or ul:find("РАСХОД МАН", 1, true)
				or ul:find("INTERVAL", 1, true) or ul:find("ИНТЕРВАЛ", 1, true)
				or ul:find("DELAY", 1, true) or ul:find("ЗАДЕРЖ", 1, true)
			local is_dmg_taken = ul:find("DAMAGE TAKEN", 1, true) or ul:find("INCOMING DAMAGE", 1, true)
				or ul:find("ПОЛУЧАЕМ", 1, true) or ul:find("SHOP COST", 1, true) or ul:find("GOLD COST", 1, true)
				or ul:find("СТОИМОСТ", 1, true)
			if ln:find("^%s*%-") or ln:find("%s%-%d") then
				if is_cd or is_dmg_taken then pos_lines = pos_lines + 1 else neg_lines = neg_lines + 1 end
			elseif ln:find("^%s*%+") or ln:find("%s%+%d") then
				local reduced = ul:find("REDUCTION", 1, true) or ul:find("СОКРАЩ", 1, true)
					or ul:find("УМЕНЬШ", 1, true) or ul:find("СНИЖЕН", 1, true)
				if not reduced and (is_dmg_taken or ul:find("COOLDOWN", 1, true) or ul:find("ПЕРЕЗАР", 1, true)) then
					neg_lines = neg_lines + 1
				else
					pos_lines = pos_lines + 1
				end
			end
		end
		if neg_lines > 0 and pos_lines == 0 then
			aug.rarity = -3
		end
	end
	if not aug.ability and aug.icon then
		local stem = aug.icon:match("([^/\\]+)_png")
		if stem and stem ~= "" then aug.ability = stem end
	end
	if not aug.ability and aug.title and aug.title ~= "" then
		local up_t = upper(aug.title)
		if up_t:find("BASE STATS", 1, true) or up_t:find("БАЗОВЫЕ ХАРАКТЕР", 1, true) or up_t:find("ХАРАКТЕРИСТИКИ ПРЕДМЕТА", 1, true)
			or up_t:find("БАЗОВЫЕ БОНУСЫ ПРЕДМЕТА", 1, true) then
			aug.ability = "item_stat_bonus"
		elseif up_t:find("EXTRA CHARGE", 1, true) or up_t:find("ДОП. ЗАРЯД", 1, true) or up_t:find("ЗАРЯД", 1, true) then
			aug.ability = "item_extra_charge"
		elseif up_t:find("ACTIVE", 1, true) or up_t:find("АКТИВН", 1, true) then
			aug.ability = "item_active_bonus"
		else
			local key = hero_key()
			local norm = up_t:gsub("[^%w%s]", " "):gsub("%s+", "_")
			for _, ab in ipairs(plan().abilities or {}) do
				if norm:find(ab:upper(), 1, true) then
					aug.ability = key .. "_" .. ab
					break
				end
			end
			if not aug.ability then
				local hero = Heroes.GetLocal()
				if hero then
					for i = 0, 15 do
						local a = NPC.GetAbilityByIndex(hero, i)
						if a then
							local an = strip_dc(Ability.GetName(a) or "")
							if an:sub(1, #key + 1) == key .. "_" then
								local suffix = an:sub(#key + 2):upper()
								if #suffix >= 4 and norm:find(suffix, 1, true) then
									aug.ability = an
									break
								end
							end
						end
					end
				end
			end
		end
	end
	if aug.ability or (aug.rarity or 1) < 0 or (aug.title and aug.title ~= "") or #aug.lines > 0 then
		return aug
	end
end

