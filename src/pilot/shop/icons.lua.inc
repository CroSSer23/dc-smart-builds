local spell_icons = {}
local function spell_icon(ability)
	local handle = spell_icons[ability]
	if handle == nil then
		handle = image("panorama/images/spellicons/" .. ability:gsub("_dc$", "") .. "_png.vtex_c")
		if handle == nil then return nil end
		spell_icons[ability] = handle
	end
	return handle or nil
end

local function guide_title(x, y, w, text, caption)
	local s = measure(12, text)
	local cs = caption and measure(11, " · " .. caption) or Vec2(0, 0)
	local total = s.x + cs.x
	local left = x + w / 2 - total / 2
	Render.Text(font, 12, text, Vec2(left, y), Color(205, 205, 215, 255))
	if caption then Render.Text(font, 11, " · " .. caption, Vec2(left + s.x, y + 1), Color(140, 140, 150, 255)) end
	local ly = y + s.y / 2
	Render.Line(Vec2(x, ly), Vec2(left - 8, ly), Color(255, 255, 255, 30), 1)
	Render.Line(Vec2(left + total + 8, ly), Vec2(x + w, ly), Color(255, 255, 255, 30), 1)
	return 22
end

local function guide_items(x, y, w, list, draw, clip_bottom)
	local iw, ih, gap, row_h = 44, 32, 5, 50
	local per = math.max(1, math.floor((w + gap) / (iw + gap)))
	for i, e in ipairs(list) do
		local col, row = (i - 1) % per, math.floor((i - 1) / per)
		local ix, iy = x + col * (iw + gap), y + row * row_h
		if draw and (not clip_bottom or iy < clip_bottom) then
			local owned = (shop.counts[e.item] or 0) > 0
			local dx, dw = e.square and (iw - ih) / 2 or 0, e.square and ih or iw
			draw_image(item_icon(e.item), ix + dx, iy, dw, ih, owned and 110 or 255)
			if owned then frame_rect(ix, iy, iw, ih, GOOD, 4, 1.5) end
			if e.note then
				local ns = measure(11, e.note)
				Render.Text(font, 11, e.note, Vec2(ix + iw / 2 - ns.x / 2, iy + ih + 2), e.color or Color(175, 175, 185, 255))
			end
		end
	end
	return math.ceil(#list / per) * row_h
end

local function guide_lists(v)
	local d = v.data
	local core = {}
	for _, step in pairs(v.path) do core[#core + 1] = step end
	table.sort(core, function(a, b) return a.round < b.round end)
	local core_items = {}
	for i = 1, math.min(#core, 12) do
		core_items[i] = {item = core[i].item, note = string.format("%d%%", math.floor(core[i].share * 100 + 0.5)), color = GOLD}
	end
	local extra = {}
	for _, it in ipairs(d.items or {}) do
		if not v.path[it.item] and it.n >= 2 and not it.item:find("^item_dark_carnival_") then extra[#extra + 1] = it end
	end
	table.sort(extra, function(a, b) return a.wr > b.wr end)
	local situational = {}
	for i = 1, math.min(#extra, 6) do
		local it = extra[i]
		situational[i] = {item = it.item, note = STATS.pct(it.wr), color = STATS.tone(it.wr, d.wr)}
	end
	local souvenirs = {}
	for _, sv in ipairs(d.souvenirs or {}) do
		if #souvenirs < 6 and sv.n >= 2 then
			souvenirs[#souvenirs + 1] = {item = "item_dark_carnival_relic_" .. sv.souvenir, note = STATS.pct(sv.wr), color = STATS.tone(sv.wr, d.wr),
				square = true}
		end
	end
	local augments = {}
	for _, a in ipairs(d.augments or {}) do
		if #augments < 4 and a.ability and a.n >= 2 then augments[#augments + 1] = a end
	end
	return core_items, situational, souvenirs, augments
end

local function guide_skills(hero, v)
	local steps, seen, spent = {}, {}, 0
	for _, name in ipairs(v.data.skill_order or {}) do
		local base = name:gsub("_dc$", "")
		local ability = STATS.bar[base] and NPC.GetAbility(hero, name)
		if ability and #steps < 20 then
			steps[#steps + 1] = name
			if not seen[name] then
				seen[name] = true
				spent = spent + Ability.GetLevel(ability)
			end
		end
	end
	return steps, spent
end

local guide_cache = {at = 0}

local function draw_guide(fr, v)
	local hero = Heroes.GetLocal()
	if not (v and hero) then return end
	local screen = Render.ScreenSize()
	local x = fr.x + fr.w + 14
	local w = math.min(GUIDE_W, screen.x - x - 10)
	if w < 220 then return end
	local inner = w - GUIDE_PAD * 2
	local now = os.clock()
	local g = guide_cache
	if now >= g.at or g.v ~= v or g.x ~= x or g.inner ~= inner then
		g = {at = now + 0.5, v = v, x = x, inner = inner}
		g.core, g.situational, g.souvenirs, g.augments = guide_lists(v)
		g.steps, g.spent = guide_skills(hero, v)
		local diff = v.key == "all" and S.all_diff or STATS.difficulty_name(v.key, S == TEXT.ru)
		g.sub = string.format("%s · %s %s · " .. S.games_n, diff, STATS.pct(v.data.wr), S.win_word, v.data.games)
		g.aug_rows = {}
		for _, a in ipairs(g.augments) do
			local host = a.hosts and a.hosts[1]
			local text_w = inner - 34 - (host and 40 or 0)
			local label = a.label or a.augment
			while #label > 1 and measure(12, label).x > text_w do label = label:sub(1, (utf8.offset(label, -1) or #label + 1) - 1) end
			g.aug_rows[#g.aug_rows + 1] = {
				ability = a.ability, host = host, label = label,
				wr_text = STATS.pct(a.wr) .. " " .. S.win_word,
				wr_col = STATS.tone(a.wr, v.data.wr),
			}
		end
		guide_cache = g
	end
	local core, situational, souvenirs, aug_rows, steps, spent = g.core, g.situational, g.souvenirs, g.aug_rows or {}, g.steps, g.spent

	local function layout(draw, clip_bottom)
		local y = fr.y + GUIDE_PAD
		local ix = x + GUIDE_PAD
		if draw and y < clip_bottom then
			Render.Text(font, 15, S.guide, Vec2(ix, y), GOLD)
			Render.Text(font, 11, g.sub, Vec2(ix, y + 20), Color(165, 165, 175, 255))
		end
		y = y + 42
		if #core > 0 then
			if draw and y < clip_bottom then guide_title(ix, y, inner, S.core_items, S.of_winners) end
			y = y + 22
			y = y + guide_items(ix, y, inner, core, draw, clip_bottom) + 4
		end
		if #situational > 0 then
			if draw and y < clip_bottom then guide_title(ix, y, inner, S.situational, S.wr_caption) end
			y = y + 22
			y = y + guide_items(ix, y, inner, situational, draw, clip_bottom) + 4
		end
		if #aug_rows > 0 then
			if draw and y < clip_bottom then guide_title(ix, y, inner, S.augments_title) end
			y = y + 22
			for _, a in ipairs(aug_rows) do
				if draw and y < clip_bottom then
					draw_image(spell_icon(a.ability), ix, y, 26, 26)
					Render.Text(font, 12, a.label, Vec2(ix + 34, y + 1), Color(225, 225, 230, 255))
					Render.Text(font, 11, a.wr_text, Vec2(ix + 34, y + 15), a.wr_col)
					if a.host then draw_image(item_icon(a.host), ix + inner - 36, y + 1, 36, 26) end
				end
				y = y + 32
			end
			y = y + 4
		end
		if #souvenirs > 0 then
			if draw and y < clip_bottom then guide_title(ix, y, inner, S.souvenirs_title, S.wr_caption) end
			y = y + 22
			y = y + guide_items(ix, y, inner, souvenirs, draw, clip_bottom) + 4
		end
		if #steps > 0 then
			if draw and y < clip_bottom then guide_title(ix, y, inner, S.skills_title) end
			y = y + 22
			local size, gap = 24, 3
			local per = math.min(10, math.floor((inner + gap) / (size + gap)))
			for i, name in ipairs(steps) do
				local col, row = (i - 1) % per, math.floor((i - 1) / per)
				local sx, sy = ix + col * (size + gap), y + row * (size + 16)
				if draw and sy < clip_bottom then
					local done = i <= spent
					draw_image(spell_icon(name), sx, sy, size, size, done and 90 or 255)
					if i == spent + 1 then frame_rect(sx - 1, sy - 1, size + 2, size + 2, GOLD, 4, 2) end
					local n = tostring(i)
					local ns = measure(10, n)
					Render.Text(font, 10, n, Vec2(sx + size / 2 - ns.x / 2, sy + size + 1), Color(150, 150, 160, 255))
				end
			end
			y = y + math.ceil(#steps / per) * (size + 16)
		end
		return y + GUIDE_PAD - fr.y
	end

	if not g.h then g.h = math.min(layout(false), fr.h - 70) end
	local h = g.h
	if h <= 0 then return end
	fill(x, fr.y, w, h, Color(18, 16, 24, 242), 10)
	frame_rect(x, fr.y, w, h, Color(255, 255, 255, 22), 10, 1)
	Render.PushClip(Vec2(x, fr.y), Vec2(x + w, fr.y + h), true)
	layout(true, fr.y + h)
	Render.PopClip()
end

local GEAR_RARITY = {Common = 1, Uncommon = 2, Rare = 3, Epic = 4, Mythical = 4, Legendary = 5, Ancient = 6, Divine = 7, Immortal = 8, Eldritch = -3}
local sockets = {next = 0, view = nil}

local function grid_open()
	local grid = find("InventoryAugmentGrid")
	if not grid then return false end
	local ok_val, val = pcall(grid.IsValid, grid)
	if not (ok_val and val) then return false end
	local ok_v, vis = pcall(grid.IsVisible, grid)
	local ok_s, shown = pcall(grid.HasClass, grid, "ShowGrid")
	return ok_v and vis and ok_s and shown
end

local function read_grid(force)
	local grid = find("InventoryAugmentGrid")
	if not grid or not (force or grid_open()) then return nil end
	local rows = grid:FindChildTraverse("InventoryGrid")
	if not rows or rows:GetChildCount() == 0 then return nil end
	local cells, slot = {}, 0
	local fs_hero = Heroes.GetLocal()
	local fs_now, filled = os.clock(), B.filled_socks or {}
	local names, _, _, taken = B.AUG.read_affix_manager(B.game_mode())
	local memory, held, free = B.sock_memory or {}, {}, false
	local roomy = fs_now >= (B.no_fit_until or 0)
	for r = 0, rows:GetChildCount() - 1 do
		local row = rows:GetChild(r)
		for c = 0, row and row:GetChildCount() - 1 or -1 do
			local cell = row:GetChild(c)
			if cell then
				local entry = {slot = slot, rect = bounds(cell), sockets = {}}
				local fs_item = fs_hero and slot <= 8 and NPC.GetItemByIndex(fs_hero, slot)
				local fs_id = fs_item and Entities.Contains(fs_item) and Entity.GetIndex(fs_item) or nil
				local holder = cell:FindChildTraverse("CellSockets")
				for s = 0, holder and holder:GetChildCount() - 1 or -1 do
					local gear = holder:GetChild(s)
					if gear and gear:IsVisible() then
						local sock = {index = s, rect = bounds(gear), empty = gear:HasClass("EmptySocket"), panel = gear}
						each_child(gear, function(p)
							if p:GetID() == "AugmentGear" then
								for name, level in pairs(GEAR_RARITY) do
									if p:HasClass(name) then sock.rarity = level end
								end
							elseif p:IsVisible() and p:HasClass("AffixName") then
								sock.title = text_of(p)
							elseif p:IsVisible() and p:HasClass("AffixBodyLine") then
								sock.lines = sock.lines or {}
								sock.lines[#sock.lines + 1] = text_of(p) or ""
							elseif p:GetID() == "AugmentAbilityImage" and not sock.ability then
								local src = image_src(p)
								sock.ability = src and src:match("spellicons/([%w_]+)%.png")
							end
						end)
						local key = fs_id and (fs_id .. ":" .. s)
						local kept = key and memory[key]
						for i = 0, kept and kept.affix and 14 or -1 do
							if NPC.GetItemByIndex(fs_hero, i) == kept.affix then memory[key], kept = nil, nil break end
						end
						if kept and kept.item ~= fs_item then memory[key], kept = nil, nil end
						if sock.empty and fs_id then
							if taken[fs_id] and taken[fs_id][s] then
								sock.empty, sock.ability = false, sock.ability or names[fs_id][s]
							elseif kept then
								sock.empty, sock.held, held[key] = false, true, sock
							elseif fs_now < (filled[fs_id .. ":" .. s] or 0) and not grid_open() then
								sock.empty = false
							end
						end
						free = free or (roomy and fs_id and sock.empty and slot <= 5 and B.socket_host(Ability.GetName(fs_item)))
						entry.sockets[#entry.sockets + 1] = sock
					end
				end
				cells[#cells + 1] = entry
				slot = slot + 1
			end
		end
	end
	for key, kept in pairs(memory) do
		local sock = not free and held[key]
		kept.since = sock and (kept.since or fs_now) or nil
		if sock and fs_now - kept.since >= 60 and (grid_open() or fs_now >= (filled[key] or 0)) then
			memory[key], sock.empty, sock.held, B.sockets_full_sig = nil, true, nil, nil
			if kept.idx and B.guessed_affixes then B.guessed_affixes[kept.idx] = kept.affix end
			Log.Write(string.format("[Build] Socket %d on %s stays empty, remembered augment dropped", sock.index, Ability.GetName(kept.item)))
		end
	end
	local title = grid:FindChildTraverse("TitleAugmentDetails")
	local placing = title and title:IsVisible() and read_augment(title) or nil
	return {cells = cells, placing = placing, rect = bounds(grid)}
end
B.read_grid = read_grid

function B.kind_score(kind, keep, sockets, target, host, equipped, item)
	local lib = B.AUG
	local reserve = lib.sabre_space(host, {slot = equipped and 0 or 9, sockets = sockets})
	local charge = kind == "extra_charge"
	if reserve == 1 and not charge then return false end
	if (charge or kind == "active_bonus") and not (lib.active_host(host, item, ITEM_DATA, kind) or (charge and reserve > 0)) then return false end
	if kind == "hero_ability" or kind == "curse" then return nil end
	local all, near, charged, near_worth, worth = false, false, false, 0, 0
	local prof, v
	for _, other in ipairs(sockets) do
		if other ~= target and not other.empty then
			local other_kind = lib.socket_kind(other)
			local adjacent = math.abs(other.index - target.index) == 1
			if other_kind == "support_all" then all = true
			elseif other_kind == "support_adjacent" then near = near or adjacent
			elseif other_kind == "extra_charge" then charged = true end
			if (kind == "support_all" or kind == "support_adjacent") and other_kind ~= "curse" and other_kind ~= "support_all" and other_kind ~= "support_adjacent" then
				v = v or B.stats_view()
				prof = prof or hero_profile(v)
				local w = math.max(0, augment_worth({ability = other.ability or "", rarity = other.rarity or 1, lines = {}}, host, prof, v) or 450)
				worth = worth + w
				if adjacent then near_worth = near_worth + w end
			end
		end
	end
	if charge then
		return math.min(500, math.max(0, keep) * 0.06) + lib.charge_priority(host, charged) * 100 + (all and 320 or 0) + (near and 250 or 0)
	elseif kind == "active_bonus" then
		return keep * 0.65 + (lib.ACTIVE_BONUS_SCORE[host] or 52) * 45 + (all and 900 or 0) + (near and 1200 or 0)
	elseif kind == "stat_bonus" then
		return keep * 0.85 + (lib.STAT_STICK_BONUS[host] or 0) + (all and 1100 or 0) + (near and 1400 or 0)
	end
	return nil, kind == "support_all" and worth * 1.35 or near_worth * 1.9
end

function B.socket_score(keep, aug, sockets, target, host, equipped, item)
	if not aug then return nil end
	local adjacent = "item_dark_carnival_affix_support_adjacent"
	local universal = "item_dark_carnival_affix_support_all"
	local name = B.affix_name(aug)
	local relic = host and (B.augment_relic(name) or B.augment_relic(aug.ability))
	local n, neighbors, boosted, all, edge = #sockets, 0, false, false, false
	local matching, foreign = 0, 0
	if n < 2 and (name == adjacent or name == universal) then return nil end
	local boost = 0
	if host then
		local score, extra = B.kind_score(B.AUG.classify(aug, name), keep, sockets, target, host, equipped, item)
		local kind = B.AUG.classify(aug, name)
		local crit = equipped and B.AUG.CRIT_HOST[host]
		if crit and kind == "stat_bonus" then score = score and score + 100000 end
		if score == false then return nil elseif score then return score end
		boost = extra or 0
		if crit and kind == "hero_ability" and not relic then keep = keep - 100000 end
	end
	for i, other in ipairs(sockets) do
		if other ~= target then
			local near = math.abs(other.index - target.index) == 1
			if near then neighbors = neighbors + 1 end
			if other.empty then
				edge = edge or i == 1 or i == n
			else
				local id = B.affix_name(other)
				all = all or id == universal
				boosted = boosted or (near and id == adjacent)
				if relic and id ~= universal and id ~= adjacent then
					if (other.rarity or 1) >= 0 and (B.augment_relic(id) or B.augment_relic(other.ability)) == relic then matching = matching + 1 else foreign = foreign + 1 end
				end
			end
		end
	end
	if name == adjacent then
		if neighbors == 0 then return nil end
		return 0.60 * keep + boost + (neighbors == 2 and 1500 or -500) + 280 * math.min(n, 4)
	end
	if name == universal then return 0.55 * keep + boost + 580 * (n - 1) + (all and -1400 or equipped and host and B.AUG.CRIT_HOST[host] and 100000 or 0) end
	if relic and equipped and n >= 3 and foreign == 0 then
		local data = ITEM_DATA[host]
		if data and (data.c or 0) >= 3800 then keep = keep + 800 + 1000 * matching end
	end
	if boosted then keep = keep + 2400 end
	if all then keep = keep + 1700 end
	if not boosted and neighbors == 2 and edge then keep = keep - 320 end
	return keep
end

local function socket_advice(view, prof)
	local hero = Heroes.GetLocal()
	local v = B.stats_view()
	local new = view.placing and augment_worth(view.placing, nil, prof, v, inventory_state(prof, v)) or nil
	local place, place_keep, park, park_keep, swap
	for _, cell in ipairs(view.cells) do
		local item = hero and NPC.GetItemByIndex(hero, cell.slot)
		local name = item and Ability.GetName(item)
		local keep = name and B.keep_score(name, prof, v, view.placing) or 0
		local equipped = cell.slot <= 5
		cell.inactive = false
		for _, sock in ipairs((not name or B.socket_host(name)) and cell.sockets or {}) do
			if sock.empty then
				local score = B.socket_score(keep, view.placing, cell.sockets, sock, name, equipped, item)
				if score and equipped and (not place or score > place_keep) then place, place_keep = {cell = cell, sock = sock}, score end
				if score and not equipped and (not park or score > park_keep) then park, park_keep = {cell = cell, sock = sock}, score end
			else
				if not equipped then cell.inactive = true end
				if equipped and new and B.socket_score(keep, view.placing, cell.sockets, sock) then
					sock.worth = augment_worth({ability = sock.ability or "", title = sock.title, rarity = sock.rarity or 1, lines = sock.lines or {}}, name, prof, v)
					if sock.worth < new and (not swap or sock.worth < swap.sock.worth) then swap = {cell = cell, sock = sock} end
				end
			end
		end
	end
	if not new then return nil end
	if place then return {kind = "place", target = place} end
	if swap then return {kind = "swap", target = swap} end
	if park then return {kind = "park", target = park} end
	return {kind = "keep"}
end

local function update_sockets()
	local now = os.clock()
	if now < sockets.next then return end
	sockets.next = now + 0.25
	local view = read_grid()
	if view then view.advice = socket_advice(view, hero_profile(B.stats_view())) end
	sockets.view = view
end

local function pill(x, y, text, color, bg)
	local s = measure(12, text)
	local w, h = s.x + 14, s.y + 6
	fill(x - w / 2, y, w, h, Color(bg.r, bg.g, bg.b, 245), h / 2)
	frame_rect(x - w / 2, y, w, h, color, h / 2, 1.5)
	Render.Text(font, 12, text, Vec2(x - s.x / 2, y + 3), color)
end

local function draw_sockets()
	local view = sockets.view
	if not view then return end
	if not grid_open() then sockets.view = nil; return end
	local c = view._c
	if not c then
		c = {accent = Menu.Style("primary"), bg = Menu.Style("additional_background")}
		view._c = c
	end
	for _, cell in ipairs(view.cells) do
		local r = cell.rect
		if cell.inactive and r then pill(r.x + r.w / 2, r.y + r.h - 22, S.sock_inactive, BAD, c.bg) end
	end
	local usual = view._usual
	if usual == nil then
		local stats = view.placing and stats_view()
		local key = stats and STATS.match_augment(stats, B.affix_name(view.placing) or view.placing.ability, view.placing.lines)
		usual = key and stats.augments[key] or false
		view._usual = usual
	end
	local host = usual and usual.hosts and usual.hosts[1]
	local hero = host and Heroes.GetLocal()
	for _, cell in ipairs(hero and view.cells or {}) do
		local item = cell.slot <= 5 and NPC.GetItemByIndex(hero, cell.slot)
		local r = cell.rect
		if r and item and Ability.GetName(item) == host then
			glow(r.x, r.y, r.w, r.h, GOLD, 8)
			Render.Rect(Vec2(r.x - 3, r.y - 3), Vec2(r.x + r.w + 3, r.y + r.h + 3), GOLD, 8, Enum.DrawFlags.RoundCornersAll, 2)
			for _, sock in ipairs(cell.sockets) do
				local sr = sock.empty and sock.rect
				if sr then
					Render.Circle(Vec2(sr.x + sr.w / 2, sr.y + sr.h / 2), sr.w / 2 + 3, GOOD, 2.5)
					break
				end
			end
			pill(r.x + r.w / 2, r.y - 26, S.usually_on .. " · W " .. STATS.pct(usual.wr), GOLD, c.bg)
			return
		end
	end
	local advice = view.advice
	if not advice then return end
	if advice.kind == "keep" then
		local r = view.rect
		if r then pill(r.x + r.w / 2, r.y + r.h + 8, S.sock_keep, GOLD, c.bg) end
		return
	end
	local sock = advice.target.sock
	local r = sock.rect
	if not r then return end
	local color = advice.kind == "place" and GOOD or advice.kind == "swap" and GOLD or c.accent
	local cx, cy = r.x + r.w / 2, r.y + r.h / 2
	Render.Shadow(Vec2(r.x, r.y), Vec2(r.x + r.w, r.y + r.h), Color(color.r, color.g, color.b, 220), 18, r.w / 2,
		Enum.DrawFlags.ShadowCutOutShapeBackground)
	Render.Circle(Vec2(cx, cy), r.w / 2 + 3, color, 2.5)
	local label = advice.kind == "place" and S.sock_place or advice.kind == "swap" and S.sock_swap or S.sock_park
	pill(cx, r.y - 26, label, color, c.bg)
end

