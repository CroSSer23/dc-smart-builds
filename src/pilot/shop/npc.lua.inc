local function npc_target(panel)
	local dnpc = (dialog and type(dialog.npc) == "string") and dialog.npc or ""
	if dnpc == "" then return nil, nil, false end
	local hint, key, want_item, safe_dismiss = npc_choice(dnpc)
	if safe_dismiss then return nil, hint, true end
	local relic, points, souvenir_panel
	if dnpc:find("door_prize", 1, true) or dnpc:find("crumpy", 1, true) or dnpc:find("souvenir_dealer", 1, true) then
		local rarity
		relic, points, souvenir_panel, rarity = best_souvenir(panel, dnpc)
		if rarity then return souvenir_panel, language_code == "ru" and "Улучшить сувенир" or "Upgrade souvenir", false end
		if not relic then return nil, nil, false end
	end
	if relic and points and points > 0 then
		local tier = SOUVENIR_TIER[relic]
		hint = string.format(S.npc_hint.souvenir, item_title(relic), tier or "?")
		local target = souvenir_panel
		for _ = 1, 16 do
			if not target then break end
			local ok_v, val = pcall(B._pvalid, target)
			if not (ok_v and val) then target = nil; break end
			local ok_id, tid = pcall(B._pid, target)
			if ok_id and type(tid) == "string" and tid:match("^EventOption%d+$") then break end
			local ok_p, par = pcall(B._pparent, target)
			target = ok_p and par or nil
		end
		if target then
			local ok_id, tid = pcall(B._pid, target)
			if not (ok_id and type(tid) == "string" and tid:match("^EventOption%d+$")) then target = nil end
		end
		return target, hint, false
	end
	if dnpc:find("augment_smith", 1, true) then
		local col = option_panel(panel, "augment_smith_collect")
		if col then return col, hint, false end
	end
	if want_item then
		local item_card = B.find_item_option_card(panel, want_item)
		if item_card then return item_card, hint, false end
	end
	if dnpc:find("splashy", 1, true) then
		local sp_card = B.pick_splashy_card(panel, Heroes.GetLocal())
		return sp_card or option_panel(panel, "splashy_gold"), sp_card and text_of(sp_card) or hint, false
	end
	if dnpc:find("egg_keeper", 1, true) then
		local egg_opt = option_panel(panel, "egg_keeper_turn_in_egg") or option_panel(panel, "egg_keeper_take_egg")
		if egg_opt then return egg_opt, hint, false end
		local leave_w = {"LEAVE", "DECLINE", "NO THANKS", "NEVERMIND", "NEVER MIND", "CANCEL", "CLOSE", "REFUSE", "PASS",
			"УЙТИ", "ОТКАЗАТЬСЯ", "НЕ НАДО", "ОТМЕНА", "ЗАКРЫТЬ", "ПОКИНУТЬ", "ОСТАВИТЬ", "НЕТ"}
		local danger_w = {"SCRAP", "DISMANTLE", "DESTROY", "SALVAGE", "SACRIFICE", "SELL",
			"РАЗОБРА", "СЛОМА", "УНИЧТОЖ", "УТИЛИЗ", "ПРОДА", "ПОЖЕРТВ"}
		local fallback_opt
		each_child(panel, function(p)
			if fallback_opt then return false end
			local ok_vis, vis = pcall(B._pvis, p)
			if not (ok_vis and vis) then return false end
			local ok_id, pid = pcall(B._pid, p)
			if not (ok_id and type(pid) == "string" and pid:match("^EventOption%d+$")) then return end
			local bad = false
			each_child(p, function(c)
				if bad then return false end
				local ok_cv, cvis = pcall(B._pvis, c)
				if not (ok_cv and cvis) then return false end
				local t = text_of(c)
				if not t or t == "" then return end
				local ut = " " .. (upper(t):gsub("[%s%p]+", " ")) .. " "
				for _, w in ipairs(leave_w) do
					if ut:find(" " .. w .. " ", 1, true) then bad = true return false end
				end
				for _, w in ipairs(danger_w) do
					if ut:find(w, 1, true) then bad = true return false end
				end
			end)
			if not bad then fallback_opt = p end
			return false
		end)
		if fallback_opt then return fallback_opt, hint, false end
	end
	local opt = option_panel(panel, key)
	if not opt and dnpc:find("doozy", 1, true) then
		opt = option_panel(panel, key == "doozy_item_extra_charge" and "doozy_universal_amplifier" or "doozy_item_extra_charge")
	elseif not opt and dnpc:find("scroll_dealer", 1, true) and key == "scroll_dealer_cleanse" then
		opt = option_panel(panel, "scroll_dealer_random_affix")
	end
	return opt, hint, false
end

local function souvenir_npc()
	local npc = dialog.npc
	return npc:find("door_prize", 1, true) or npc:find("crumpy", 1, true) or npc:find("souvenir_dealer", 1, true)
end

function B.unknown_prize(panel)
	local found
	each_child(panel, function(p)
		if found ~= nil or not p:IsVisible() then return false end
		local idx = tonumber((p:GetID() or ""):match("^EventOption(%d+)$"))
		if not idx then return end
		local relic, picture = card_souvenir(p)
		if picture and not relic then found = idx end
		return false
	end)
	return found
end

local published = nil
local publish_next = 0
function B.safe_dismiss_index(panel, explicit_only)
	local leave_words = {"LEAVE", "DECLINE", "WALK AWAY", "NO THANKS", "NEVERMIND", "NEVER MIND",
		"NOTHING", "CANCEL", "SKIP", "CLOSE", "PASS", "BACK", "GOODBYE", "KEEP",
		"УЙТИ", "ОТКАЗА", "НИЧЕГО", "НЕ НАДО", "ОТМЕНА", "ПРОПУСТ", "ЗАКРЫТЬ", "НАЗАД",
		"ПОКИНУТЬ", "НЕ ТРОГАТЬ", "ОСТАВИТЬ", "ДО СВИД"}
	local danger_words = {"SCRAP", "DISMANTLE", "DESTROY", "SALVAGE", "TRADE", "SACRIFICE", "SELL",
		"РАЗОБРА", "СЛОМА", "УНИЧТОЖ", "УТИЛИЗ", "ОБМЕН", "ПРОДА", "ОТДАТЬ ЖИЗН", "ПОЖЕРТВ"}
	local opt0_danger = false
	local leave_idx
	each_child(panel, function(p)
		if not p:IsVisible() then return false end
		local id = p:GetID() or ""
		local idx = tonumber(id:match("^EventOption(%d+)$"))
		if not idx then return end
		if explicit_only and card_souvenir(p) then return false end
		local has_leave, has_danger = false, false
		each_child(p, function(c)
			if not c:IsVisible() then return false end
			local t = text_of(c)
			if not t or t == "" then return end
			local ut = upper(t)
			local uw = " " .. (ut:gsub("[%s%p]+", " ")) .. " "
			if item_by_title(t) then has_danger = true end
			for _, w in ipairs(danger_words) do
				if ut:find(w, 1, true) then has_danger = true break end
			end
			for _, w in ipairs(leave_words) do
				local hit
				if w:find("^[%u ]+$") then hit = uw:find(" " .. w .. " ", 1, true) else hit = ut:find(w, 1, true) end
				if hit then has_leave = true break end
			end
		end)
		if idx == 0 and has_danger and not has_leave then opt0_danger = true end
		if has_leave and not has_danger and not leave_idx then leave_idx = idx end
		return false
	end)
	if leave_idx ~= nil then return leave_idx end
	return (explicit_only or opt0_danger) and -1 or 0
end

function B.dialog_opts(panel)
	local out = {}
	each_child(panel, function(p)
		if not p:IsVisible() then return false end
		local idx = tonumber((p:GetID() or ""):match("^EventOption(%d+)$"))
		if not idx then return end
		local first, nm
		each_child(p, function(c)
			if not c:IsVisible() then return false end
			local t = text_of(c)
			if not t or t == "" then return end
			first = first or t
			if not nm and item_by_title(t) then nm, first = true, t end
		end)
		out[idx] = first and first:gsub("%s+", " "):sub(1, 60)
		return false
	end)
	return out
end

local function publish_npc_pick()
	local now = os.clock()
	if now < publish_next then return end
	publish_next = now + 0.25
	local panel = find("EventNPCDialog")
	local text = ""
	if dialog and B.npc_panel_visible(panel) then
		local npc_name = dialog.npc or ""
		local opts = B.dialog_opts(panel)
		opts.ent = dialog.entindex
		__require("assets.dc_shared").npc_opts = opts
		if npc_name:find("scrappy", 1, true) or npc_name:find("life_broker", 1, true) then
			text = string.format("%d:%d", dialog.entindex or -1, B.safe_dismiss_index(panel))
		else
			local target, _, want_dismiss = npc_target(panel)
			local index = target and tonumber((target:GetID() or ""):match("^EventOption(%d+)$"))
			if want_dismiss then
				text = string.format("%d:%d", dialog.entindex or -1, B.safe_dismiss_index(panel))
			elseif index then
				text = string.format("%d:%d", dialog.entindex or -1, index)
			elseif souvenir_npc() then
				if now - (dialog.opened or now) > 1.8 then
					text = string.format("%d:%d", dialog.entindex or -1,
						npc_name:find("door_prize", 1, true) and B.unknown_prize(panel) or B.safe_dismiss_index(panel, true))
				end
			elseif npc_name:find("augment_tuner", 1, true) and (now - (dialog.opened or now)) >= 0.65 then
				text = string.format("%d:%d", dialog.entindex or -1, B.safe_dismiss_index(panel))
			end
		end
	end
	if text ~= published then
		published = text
		Config.WriteString("dc_shared", "npc_pick", text)
	end
end

local function option_stats(panel)
	local v = stats_view()
	local kind, short = STATS.npc_kind(dialog.npc)
	local options = v and v.dialogs[kind] or {}
	local out = {}
	for key in pairs(OPTION_TITLES) do
		if key:sub(1, #short + 1) == short .. "_" then
			local card = option_panel(panel, key)
			local o = card and options[key:sub(#short + 2)]
			if o then
				out[card:GetID()] = {wr = o.wr, runs = o.picked or 0, pick = o.offered >= 3 and o.pick_rate or nil}
			end
		end
	end
	if souvenir_npc() then
		each_child(panel, function(p)
			if not (p:GetID() or ""):match("^EventOption%d+$") then return end
			local relic = card_souvenir(p)
			if relic then out[p:GetID()] = souvenir_stats(v, relic) or {none = true} end
			return false
		end)
	end
	return out, v
end

local function option_strip(r, st, v, bg)
	if st.none then
		local text = S.no_data
		local ts = measure(12, text)
		local x, y = r.x + r.w / 2 - ts.x / 2 - 10, r.y + r.h - ts.y - 26
		fill(x, y, ts.x + 20, ts.y + 10, Color(bg.r, bg.g, bg.b, 200), 6)
		Render.Text(font, 12, text, Vec2(x + 10, y + 5), Color(150, 150, 160, 255))
		return
	end
	local cells = {}
	if st.wr and st.runs >= 2 then
		local sure = st.runs >= STATS.MIN_BUYS
		cells[#cells + 1] = {big = STATS.pct(st.wr), small = string.format(S.win_runs, st.runs),
			color = sure and v and STATS.tone(st.wr, v.data.wr) or STATS.PLAIN}
	end
	if st.pick then cells[#cells + 1] = {big = STATS.pct(st.pick), small = S.picked_word, color = GOLD} end
	if #cells == 0 then return end
	local h = 44
	local x, y, w = r.x + 10, r.y + r.h - h - 14, r.w - 20
	fill(x, y, w, h, Color(bg.r, bg.g, bg.b, 235), 8)
	local cw = w / #cells
	for i, cell in ipairs(cells) do
		local cx = x + (i - 0.5) * cw
		local bs = measure(17, cell.big)
		Render.Text(font, 17, cell.big, Vec2(cx - bs.x / 2, y + 5), cell.color)
		local ss = measure(11, cell.small)
		Render.Text(font, 11, cell.small, Vec2(cx - ss.x / 2, y + 27), Color(165, 165, 175, 255))
		if i > 1 then Render.Line(Vec2(x + (i - 1) * cw, y + 9), Vec2(x + (i - 1) * cw, y + h - 9), Color(255, 255, 255, 25), 1) end
	end
end

local function mark_best(r)
	glow(r.x, r.y, r.w, r.h, GOLD, 10)
	frame_rect(r.x - 2, r.y - 2, r.w + 4, r.h + 4, GOLD, 10, 2.5)
	local s = measure(13, S.best_pick)
	local w, h = s.x + 26, s.y + 10
	local x, y = r.x + r.w / 2 - w / 2, r.y - h / 2
	fill(x, y, w, h, GOLD, h / 2)
	Render.Text(font, 13, S.best_pick, Vec2(x + 13, y + 5), Color(30, 22, 10, 255))
end

local npc_view = {at = 0, cards = {}}

local function read_npc_view(panel)
	local now = os.clock()
	if now < npc_view.at and npc_view.panel == panel then
		local all_ok = true
		for _, c in ipairs(npc_view.cards or {}) do
			local ok_v, valid = pcall(B._pvalid, c.panel)
			if not (ok_v and valid) then all_ok = false; break end
		end
		if all_ok and npc_view.target then
			local ok_t, tvalid = pcall(B._pvalid, npc_view.target)
			if not (ok_t and tvalid) then all_ok = false end
		end
		if all_ok then return npc_view end
	end
	local target, hint = npc_target(panel)
	local stats, v = option_stats(panel)
	local cards = {}
	each_child(panel, function(p)
		local id = p:GetID() or ""
		if not id:match("^EventOption%d+$") then return end
		if p:IsVisible() then cards[#cards + 1] = {id = id, panel = p} end
		return false
	end)
	local ok_tid, tid = false, nil
	if target then ok_tid, tid = pcall(B._pid, target) end
	npc_view = {at = now + 0.25, panel = panel, target = target, target_id = ok_tid and tid or nil, hint = hint, stats = stats, v = v, cards = cards}
	return npc_view
end

local function draw_npc()
	local panel = find("EventNPCDialog")
	if not B.npc_panel_visible(panel) then npc_view = {at = 0, cards = {}}; return end
	local tc = os.clock()
	if not B._npc_bg or tc >= (B._npc_bg_t or 0) then
		B._npc_bg, B._npc_bg_t = Menu.Style("additional_background"), tc + 0.50
	end
	local bg = B._npc_bg
	local view = read_npc_view(panel)
	local target_id, hint = view.target_id, view.hint
	for _, card in ipairs(view.cards) do
		local r = bounds(card.panel)
		if r and r.w > 0 then
			if target_id and card.id ~= target_id then fill(r.x, r.y, r.w, r.h, Color(0, 0, 0, 110), 8) end
			if view.stats[card.id] then option_strip(r, view.stats[card.id], view.v, bg) end
		end
	end
	local r = view.target and bounds(view.target)
	if r and r.w > 0 then mark_best(r) end
	if hint and not souvenir_npc() then
		local pr = bounds(panel)
		if pr then
			local line = S.advice .. ": " .. hint
			local s = measure(14, line)
			local x, y = pr.x + pr.w / 2 - s.x / 2, pr.y + pr.h + 8
			fill(x - 10, y - 5, s.x + 20, s.y + 10, Color(bg.r, bg.g, bg.b, 235), 6)
			Render.Text(font, 14, line, Vec2(x, y), GOLD)
		end
	end
end

local buyer = {next = 0, gold = nil, key = nil, misses = 0, way = 1, done = false, visit = nil, skip = {}, bought_at = {}, crafted_items = {}}
B.crafted_items = buyer.crafted_items

local function selfplay_on()
	local w = PAGES.find(PAGES.main, "Self-Play", "Enable")
	return w ~= nil and w:Get()
end

local function row_affix(part, way)
	local aug = part.augments and part.augments[1]
	if not aug or way > 1 then return -1, 0 end
	local name = aug.title and ITEM_BY_TITLE[upper(aug.title)]
	local id = name and ITEM_IDS[name]
	if not id then return -1, 0 end
	local lvl = (aug.rarity and aug.rarity > 0) and math.floor(aug.rarity) or 1
	return id, lvl
end

B.BUY_ROW_JS = [[
try {
  var root = $.GetContextPanel();
  if (root && root.IsValid && root.IsValid()) {
    var target = null;
    var walk = function(p, depth) {
      if (!p || depth > 5 || target) return;
      if (p.visible === false) return;
      var pt = p.paneltype || '';
      var pid = (p.id || '').toLowerCase();
      if (p !== root && (pt === 'Button' || pt === 'TextButton' || pid.indexOf('buy') !== -1 || pid.indexOf('purchase') !== -1 || pid.indexOf('button') !== -1)) {
        if (p.enabled !== false && (!p.BHasClass || !p.BHasClass('Disabled'))) {
          target = p;
          return;
        }
      }
      var n = p.GetChildCount ? p.GetChildCount() : 0;
      for (var i = 0; i < n; i++) walk(p.GetChild(i), depth + 1);
    };
    walk(root, 0);
    $.DispatchEvent('Activated', target || root, 'mouse');
  }
} catch (e) {}
]]

local function affix_set(handles)
	local set = {}
	for _, ab in ipairs(Abilities.GetAll()) do
		local name = Entities.Contains(ab) and Ability.GetName(ab) or ""
		if name:find("^item_dark_carnival_affix_") then
			local idx = Entity.GetIndex(ab)
			set[idx] = name:lower()
			if handles then handles[idx] = ab end
		end
	end
	return set
end

function B.inv_signature()
	local hero = Heroes.GetLocal()
	if not hero then return "" end
	local parts = {}
	for slot = 0, 8 do
		local it = NPC.GetItemByIndex(hero, slot)
		parts[#parts + 1] = it and (slot .. ":" .. Ability.GetName(it)) or ""
	end
	return table.concat(parts, "|")
end

