local function read_shop(skip_life, light)
	if not Engine.IsInGame() or Engine.GetLevelNameShort() ~= "camp" then return end
	local container = find("BasicItemsContainer", true)
	if not container then return end
	local v = B.stats_view()
	local sparse = v and v.data and (v.data.games or 0) < 40 and HERO_PLAN[hero_key()]
	local prof = hero_profile(not sparse and v or nil)
	shop.prof, shop.view = prof, v
	shop.money = gold()
	local state = inventory_state(prof, v)
	state.money = shop.money
	shop.state = state
	shop.counts = {}
	for name, n in pairs(state.counts) do shop.counts[name] = n end

	local autoplay = PAGES.find(PAGES.main, "Self-Play", "Enable")
	local is_bot = autoplay ~= nil and autoplay:Get()

	local options = {}
	local offers = {}
	for i = 0, container:GetChildCount() - 1 do
		local card = container:GetChild(i)
		if card and card:IsVisible() then
			local offer = read_offer(card)
			offer.slot = i
			B.locked_slots = B.locked_slots or {}
			B.lock_pending = B.lock_pending or {}
			local tracked = B.locked_slots[i]
			local pend = B.lock_pending[i]
			B.pin_shown = B.pin_shown or {}
			local shown = B.pin_shown[i]
			if shown and shown.item ~= offer.item then shown = nil end
			if pend and os.clock() >= (pend.until_t or 0) then
				B.lock_pending[i] = nil
				pend = nil
			end
			if B.bot_pins and type(tracked) == "string" and tracked ~= offer.item then B.bot_pins[tracked] = nil end
			if offer.item then
				B.settle_started(offer, state.counts, os.clock())
				if pend and pend.item == offer.item then
					offer.pinned = pend.want
					if shown then shown.gone = nil end
					if pend.want then B.locked_slots[i] = offer.item else B.locked_slots[i] = nil end
				elseif offer.pinned then
					B.locked_slots[i], shown = offer.item, {item = offer.item}
				elseif tracked == offer.item then
					if shown then shown.gone = shown.gone or os.clock() end
					if shown and os.clock() - shown.gone >= 0.5 then
						B.locked_slots[i], shown.released = nil, true
						if B.bot_pins then B.bot_pins[offer.item] = nil end
					else
						offer.pinned = true
					end
				elseif tracked ~= nil and tracked ~= offer.item then
					B.locked_slots[i] = nil
				end
				B.pin_shown[i], offer.released = shown, shown and shown.released
				if not pend then B.remember_pin(i, offer.pinned and offer.item) end
				offer.manual_pin = offer.pinned == true and not (B.bot_pins and B.bot_pins[offer.item])
				offers[#offers + 1] = card_option(offer, prof, v, state)
				options[#options + 1] = offer
			elseif tracked ~= nil then
				B.locked_slots[i] = nil
			end
		end
	end
	if light then
		shop.offers = offers
		return
	end
	local specials = read_specials(state.counts)
	B.room_profile(prof)
	for _, entry in ipairs(specials.crafts or {}) do options[#options + 1] = B.craft_option(entry, prof, v, state) end
	for _, entry in ipairs(specials.scrolls) do options[#options + 1] = scroll_option(entry, prof, v, state) end
	for _, entry in ipairs(specials.offers) do options[#options + 1] = lto_option(entry, prof, v, is_bot) end
	if specials.life and is_bot and not skip_life and (ui.max_lives:Get() or B.boss_lives_only()) then options[#options + 1] = life_option(specials.life) end

	local picked, left, lam = plan_shop(options, shop.money, state, prof)
	shop.offers, shop.specials, shop.picked, shop.left, shop.lambda = offers, specials, picked, left, lam
end

local GOOD, BAD, GOLD = Color(110, 210, 110, 255), Color(230, 85, 80, 255), Color(255, 200, 90, 255)
local images = {}

local function image(path)
	local handle = images[path]
	if handle == nil then
		local bud = B.img_budget or 4
		if bud <= 0 then return nil end
		B.img_budget = bud - 1
		local ok_i, h = pcall(Render.LoadImage, path)
		handle = ok_i and h and h ~= 0 and h or false
		images[path] = handle
	end
	return handle
end

local function load_item_icon(item)
	if item:find("^item_recipe_") then return image("panorama/images/items/recipe_png.vtex_c") end
	local relic = item:match("^item_dark_carnival_relic_(.+)$")
	if relic then
		return image("panorama/images/items/dark_carnival_game_mode/dark_carnival_relic_" .. relic .. "_png.vtex_c")
			or image("panorama/images/dota_plus/relic_icon_png.vtex_c")
	end
	local data = ITEM_DATA[item]
	local tex = data and data.tex or item:sub(6):gsub("^dc_", "")
	return image("panorama/images/items/" .. tex .. "_png.vtex_c")
end

local item_icons = {}
local function item_icon(item)
	if not item then return nil end
	local handle = item_icons[item]
	if handle == nil then
		handle = load_item_icon(item)
		if handle == nil or (B.img_budget or 1) <= 0 then return handle or nil end
		item_icons[item] = handle
	end
	return handle or nil
end

local function draw_image(handle, x, y, w, h, alpha, gray)
	if not handle then return end
	Render.Image(handle, Vec2(x, y), Vec2(w, h), Color(255, 255, 255, alpha or (gray and 215) or 255), 4,
		Enum.DrawFlags.RoundCornersAll, Vec2(0, 0), Vec2(1, 1), false)
end

local function fmt(n)
	local s = tostring(round(n))
	local sign, digits = s:match("^(-?)(%d+)$")
	if not digits then return s end
	return sign .. digits:reverse():gsub("(%d%d%d)", "%1 "):reverse():gsub("^ ", "")
end

local function fill(x, y, w, h, color, r)
	Render.FilledRect(Vec2(x, y), Vec2(x + w, y + h), color, r or 6, Enum.DrawFlags.RoundCornersAll)
end

local function glow(x, y, w, h, color, radius)
	for i = 1, 3 do
		local d = i * 2
		Render.Rect(Vec2(x - d, y - d), Vec2(x + w + d, y + h + d), Color(color.r, color.g, color.b, 70 - i * 20), radius + d,
			Enum.DrawFlags.RoundCornersAll, 2)
	end
end

local function frame_rect(x, y, w, h, color, r, thick)
	Render.Rect(Vec2(x, y), Vec2(x + w, y + h), color, r or 6, Enum.DrawFlags.RoundCornersAll, thick or 1)
end

local TAG_H = 20

local function tag_tail(tag)
	if tag[2] and tag.note then
		local tail = tag.tail
		if not tail then tail = tag[2] .. " · " .. tag.note; tag.tail = tail end
		return tail
	end
	return tag[2] or tag.note
end

local function tag_width(tag)
	if tag.w then return tag.w end
	local w = 16 + measure(12, tag[1]).x
	local tail = tag_tail(tag)
	if tail then w = w + 5 + measure(11, tail).x end
	tag.w = w
	return w
end

local function tag_row(x, y, tags, bg, right, max_w)
	local lines, line, used = {}, {}, 0
	for _, tag in ipairs(tags) do
		local w = tag_width(tag)
		if #line > 0 and max_w and used + w > max_w then
			lines[#lines + 1], line, used = line, {}, 0
		end
		line[#line + 1] = tag
		used = used + w + 4
	end
	if #line > 0 then lines[#lines + 1] = line end
	for i, row in ipairs(lines) do
		local ly = y - (#lines - i) * (TAG_H + 4)
		local total = 0
		for _, tag in ipairs(row) do total = total + tag_width(tag) + 4 end
		local lx = right and (x - total + 4) or x
		for _, tag in ipairs(row) do
			local w = tag_width(tag)
			local color = tag[3] or GOLD
			fill(lx, ly, w, TAG_H, Color(bg.r, bg.g, bg.b, 235), 5)
			frame_rect(lx, ly, w, TAG_H, Color(color.r, color.g, color.b, 60), 5, 1)
			local vs = measure(12, tag[1])
			Render.Text(font, 12, tag[1], Vec2(lx + 8, ly + TAG_H / 2 - vs.y / 2), color)
			local tail = tag_tail(tag)
			if tail then
				local ts = measure(11, tail)
				Render.Text(font, 11, tail, Vec2(lx + 13 + vs.x, ly + TAG_H / 2 - ts.y / 2), Color(165, 165, 175, 255))
			end
			lx = lx + w + 4
		end
	end
end

local function ribbon(r, label)
	local s = measure(12, label)
	local w, h = s.x + 20, s.y + 8
	local x, y = r.x + r.w / 2 - w / 2, r.y - h + 3
	fill(x, y, w, h, GOLD, h / 2)
	Render.Text(font, 12, label, Vec2(x + 10, y + 4), Color(30, 22, 10, 255))
end

local function stats_view()
	local hero = Heroes.GetLocal()
	return hero and STATS.view(NPC.GetUnitName(hero)) or nil
end

local SCALE = {
	Color(95, 215, 105, 255), Color(170, 225, 120, 255), Color(235, 235, 240, 255), Color(240, 170, 90, 255), Color(235, 95, 90, 255),
}

local function wr_color(wr, base)
	local d = (wr - (base or 0.5)) * 100
	if d >= 5 then return SCALE[1] end
	if d >= 2 then return SCALE[2] end
	if d > -2 then return SCALE[3] end
	if d > -5 then return SCALE[4] end
	return SCALE[5]
end

local function pick_color(rate)
	if rate >= 0.4 then return SCALE[1] end
	if rate >= 0.2 then return SCALE[2] end
	if rate >= 0.1 then return SCALE[3] end
	if rate >= 0.05 then return SCALE[4] end
	return SCALE[5]
end

local function offer_tags(v, row, tags)
	if row and row.wr and row.bought >= 2 then
		tags[#tags + 1] = {STATS.pct(row.wr), S.win_word, wr_color(row.wr, v.data.wr), note = string.format(S.runs, row.bought)}
	end
	if row and row.take_rate and row.offered >= 5 then
		tags[#tags + 1] = {STATS.pct(row.take_rate), S.picked_word, pick_color(row.take_rate)}
	end
	return tags
end

local function core_of(v, item)
	if not item then return nil end
	local direct = B.path_step(v, item)
	if direct then return direct, false end
	local parent, pshare, pdepth = B.core_part_of(item, v, shop.counts)
	if parent and (pdepth or 99) <= 2 then
		local step = B.path_step(v, parent) or {item = parent, share = pshare or 0.35}
		return step, true
	end
	return nil
end

local function item_tags(v, item, row)
	local tags = {}
	if not (v and item) then return tags end
	offer_tags(v, row or v.shop[item], tags)
	return tags
end

local function special_row(v, e)
	if not v then return nil end
	if e.aug then
		local name = STATS.match_augment(v, B.affix_name(e.aug) or e.aug.ability, e.aug.lines or {})
		return name and v.scrolls[name]
	end
	return v.lto[e.item] or v.shop[e.item]
end

local function draw_card(offer, c, v)
	local r = offer.rect
	if not (r and r.w > 0) then return end
	local visual = offer.visual
	if not visual or visual.view ~= v or visual.aug_fit ~= offer.aug_fit then
		local core, part = core_of(v, offer.item)
		local label = core and (part and S.core_part .. " " .. upper(item_title(core.item))
			or string.format(S.core_share, math.floor(core.share * 100 + 0.5)))
		local tags = item_tags(v, offer.item)
		if offer.aug_fit == "great" then
			tags[#tags + 1] = {"+", S.aug_great, Color(120, 225, 120, 255)}
		elseif offer.aug_fit == "good" then
			tags[#tags + 1] = {"+", S.aug_good, GOLD}
		elseif offer.aug_fit == "curse" then
			tags[#tags + 1] = {"!", S.aug_curse, Color(235, 105, 100, 255)}
		elseif offer.aug_fit == "weak" and (offer.augments and #offer.augments > 0) then
			tags[#tags + 1] = {"·", S.aug_weak, Color(165, 165, 178, 255)}
		end
		visual = {view = v, aug_fit = offer.aug_fit, core = core, part = part, label = label, tags = tags}
		offer.visual = visual
	end
	local core, part = visual.core, visual.part
	if core then
		if visual.counts_ref ~= shop.counts then
			visual.counts_ref = shop.counts
			visual.owned_zero = (B.same_count(shop.counts, offer.item) == 0)
		end
		if visual.owned_zero then
			if part then
				frame_rect(r.x + 1, r.y + 1, r.w - 2, r.h - 2, Color(GOLD.r, GOLD.g, GOLD.b, 130), 8, 1.5)
				ribbon(r, visual.label)
			else
				glow(r.x, r.y, r.w, r.h, GOLD, 8)
				frame_rect(r.x + 1, r.y + 1, r.w - 2, r.h - 2, GOLD, 8, 2.5)
				ribbon(r, visual.label)
			end
		end
	end
	local tags = visual.tags
	if #tags > 0 then tag_row(r.x + 12, r.y + r.h - 32, tags, c.bg, false, r.w - 24) end
	if offer.pinned and S.pinned_badge then
		local ps = measure(10, S.pinned_badge)
		local pw, ph = ps.x + 12, ps.y + 4
		local px, py = r.x + r.w - pw - 8, r.y + 8
		local pin_col = Color(115, 210, 255, 255)
		fill(px, py, pw, ph, Color(c.bg.r, c.bg.g, c.bg.b, 230), 4)
		frame_rect(px, py, pw, ph, pin_col, 4, 1)
		Render.Text(font, 10, S.pinned_badge, Vec2(px + 6, py + 2), pin_col)
	end
end

local function corner_cell(x, y, big, small, color, right)
	local bs = measure(12, big)
	local ss = measure(10, small)
	local w = math.max(bs.x, ss.x) + 12
	local cx = right and (x - w) or x
	fill(cx, y, w, 30, Color(14, 12, 18, 215), 5)
	Render.Text(font, 12, big, Vec2(cx + 6, y + 2), color)
	Render.Text(font, 10, small, Vec2(cx + 6, y + 16), Color(160, 160, 170, 255))
end

local function draw_special(e, v)
	local r = e.rect
	if not (r and r.w > 0) then return end
	local visual = e.visual
	if not visual or visual.view ~= v then
		local row = special_row(v, e)
		visual = {view = v, row = row}
		if row then
			if row.wr and row.bought >= 2 then
				visual.wr_pct = STATS.pct(row.wr)
				visual.wr_sub = S.win_word .. " · " .. string.format(S.runs, row.bought)
				visual.wr_col = wr_color(row.wr, v.data.wr)
			end
			if row.take_rate and row.offered >= 5 then
				visual.pk_pct = STATS.pct(row.take_rate)
				visual.pk_col = pick_color(row.take_rate)
			end
		end
		e.visual = visual
	end
	if not visual.row then return end
	local y = r.y + r.h - 36
	if visual.wr_pct then
		corner_cell(r.x + 8, y, visual.wr_pct, visual.wr_sub, visual.wr_col)
	end
	if visual.pk_pct then
		corner_cell(r.x + r.w - 8, y, visual.pk_pct, S.picked_word, visual.pk_col, true)
	end
end

local GUIDE_W, GUIDE_PAD = 300, 12

