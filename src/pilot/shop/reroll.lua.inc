function B.trigger_reroll(way, cost)
	if cost then
		local now = {}
		B.read_reroll(now)
		if not now.reroll_ready or now.reroll ~= cost or now.free_left ~= (shop.specials and shop.specials.free_left)
			or not B.roll_enabled(cost, gold()) then return false end
	end
	local panel = shop.specials and shop.specials.reroll_panel
	if not (panel and panel:IsValid()) then
		panel = Panorama.GetPanelByName("DotaHud", false)
	end
	if not (panel and panel:IsValid()) then return false end
	local js = (way == 2) and B.REROLL_JS_2 or B.REROLL_JS_1
	return B.run_shop_script(js, panel)
end

B.CLICK_SOCKET_JS = [[
try {
  var p = $.GetContextPanel();
  if (p && p.IsValid && p.IsValid() && p.visible !== false) {
    var target = p;
    var pt = p.paneltype || '';
    if (pt !== 'Button' && pt !== 'TextButton' && p.GetChildCount) {
      var n = p.GetChildCount();
      for (var i = 0; i < n; i++) {
        var ch = p.GetChild(i);
        if (ch && ch.visible !== false && (ch.paneltype === 'Button' || ch.paneltype === 'TextButton')) {
          target = ch; break;
        }
      }
    }
    $.DispatchEvent('Activated', target, 'mouse');
  }
} catch (e) {}
]]

B.CLICK_CELL_JS = [[
try {
  var p = $.GetContextPanel();
  for (var c = p ? p.GetParent() : null, d = 0; c && d < 6; c = c.GetParent(), d++) {
    if (!c.IsValid() || c.visible === false || c.enabled === false || c.BHasClass('EmptySlot')) break;
    if (c.BHasClass('InventoryCell') || c.BHasClass('AutoSocketTarget')) {
      if (c.BHasClass('AutoSocketTarget') && !c.BHasClass('InvalidTarget')) $.DispatchEvent('Activated', c, 'mouse');
      break;
    }
  }
} catch (e) {}
]]

B.CLOSE_GRID_JS = [[
try {
  var grid = $.GetContextPanel();
  if (grid && grid.IsValid && grid.IsValid()) {
    var closed = false;
    var ids = ['CloseButton', 'CancelButton', 'ExitButton', 'DismissButton', 'Close'];
    for (var i = 0; i < ids.length; i++) {
      var b = grid.FindChildTraverse ? grid.FindChildTraverse(ids[i]) : null;
      if (b && b.IsValid && b.IsValid() && b.visible !== false && b.enabled !== false) {
        $.DispatchEvent('Activated', b, 'mouse');
        closed = true;
        break;
      }
    }
    if (!closed) {
      var gp = grid.GetParent ? grid.GetParent() : null;
      var searchRoot = gp || grid;
      var gr = grid.GetPositionWithinWindow ? grid.GetPositionWithinWindow() : {x: 0, y: 0};
      var gw = grid.actuallayoutwidth || 0;
      var bestBtn = null, bestScore = -1e9;
      var walk = function(p, d) {
        if (!p || d > 4 || p.visible === false) return;
        var pid = (p.id || '').toLowerCase();
        var pt = p.paneltype || '';
        if (pid === 'inventorygrid') return;
        if ((pt === 'Button' || pt === 'TextButton') || pid.indexOf('close') !== -1 || pid.indexOf('cancel') !== -1) {
          var pw = p.actuallayoutwidth || 0, ph = p.actuallayoutheight || 0;
          if (pw >= 16 && pw <= 88 && ph >= 16 && ph <= 88 && p.enabled !== false) {
            var pos = p.GetPositionWithinWindow ? p.GetPositionWithinWindow() : {x: 0, y: 0};
            var isClose = (pid.indexOf('close') !== -1 || pid.indexOf('cancel') !== -1) ? 5000 : 0;
            var sc = isClose + (pos.x - gr.x) - (pos.y - gr.y) * 2;
            if (isClose > 0 || (gw > 200 && pos.x >= gr.x + gw * 0.72 && pos.y <= gr.y + 120)) {
              if (sc > bestScore) { bestScore = sc; bestBtn = p; }
            }
          }
        }
        var n = p.GetChildCount ? p.GetChildCount() : 0;
        for (var i = 0; i < n; i++) walk(p.GetChild(i), d + 1);
      };
      walk(grid, 0);
      if (!bestBtn && searchRoot !== grid) walk(searchRoot, 0);
      if (bestBtn) {
        $.DispatchEvent('Activated', bestBtn, 'mouse');
        closed = true;
      }
    }
    if (!closed) {
      try { $.DispatchEvent('Cancel', grid); } catch (e2) {}
      try { $.DispatchEvent('UIPopupButtonClicked', grid); } catch (e3) {}
    }
  }
} catch (e) {}
]]

B.HIDE_GRID_JS = [[
try {
  var grid = $.GetContextPanel();
  if (grid && grid.IsValid && grid.IsValid() && grid.BHasClass && grid.BHasClass('ShowGrid')) {
    grid.RemoveClass('ShowGrid');
  }
} catch (e) {}
]]

B.OPEN_LOOSE_AUG_JS = [[
(function() {
  var hud = $.GetContextPanel(), idx = __DC_IDX__, skip = [__DC_SKIP__];
  try {
    function has(p, c) { return p && p.BHasClass && p.BHasClass(c); }
    function visible(p) {
      for (var q = p; q && q !== hud; q = q.GetParent()) {
        if (!q.IsValid() || q.visible === false || q.actualopacity <= 0.05 ||
            has(q,'EmptyStash') || has(q,'NoStash') || has(q,'EmptyAugment') ||
            has(q,'Hidden') || has(q,'Collapsed') || has(q,'IsTool') ||
            has(q,'Eldritch') || has(q,'Empty') || has(q,'ShopPanel') ||
            q.id === 'InventoryAugmentGrid' || q.id === 'NPCDialogPanel') return false;
      }
      return p.enabled !== false && p.actuallayoutwidth !== 0 && p.actuallayoutheight !== 0;
    }
    function children(root, cls) {
      return root.FindChildrenWithClassTraverse ? root.FindChildrenWithClassTraverse(cls) : [];
    }
    function add(p) {
      if (p && visible(p) && !children(p,'Eldritch').length && !children(p,'EmptyAugment').length &&
          !children(p,'IsTool').length && list.indexOf(p) < 0) list.push(p);
    }
    var list = [];
    children(hud,'StashEntry').forEach(function(p) {
      if (has(p,'IsAugment')) add(p);
    });
    if (!list.length) {
      children(hud,'AugmentStashPile').forEach(function(pile) {
        children(pile,'StashPileImage').forEach(add);
      });
    }
    if (!list.length) {
      ['LooseAugment','PendingAugment','FreeAugment','UnassignedAugment','HeldAugment','AugmentPickup'].forEach(function(id) {
        add(hud.FindChildTraverse(id));
        children(hud,id).forEach(add);
      });
    }
    list = list.filter(function(p, i) { return skip.indexOf(i) < 0; });
    if (!list.length) return;
    $.DispatchEvent('Activated', list[idx % list.length], 'mouse');
  } catch (e) {}
})();
]]

function B.loose_aug_js(idx, fresh)
	local skip = {}
	for pos, state in pairs(B.stash_seen or {}) do
		if not fresh or state == "cursed" then skip[#skip + 1] = pos end
	end
	table.sort(skip)
	return (B.OPEN_LOOSE_AUG_JS:gsub("__DC_IDX__", tostring(math.floor(idx or 0)), 1):gsub("__DC_SKIP__", table.concat(skip, ","), 1))
end

function B.open_loose_ui(key, t, fresh)
	B.loose_open_tries = B.loose_open_tries or {}
	local n = B.loose_open_tries[key] or 0
	if n >= 3 then return false end
	if t < (B.loose_ui_next or 0) then return true end
	local ok_h, hud = pcall(Panorama.GetPanelByName, "DotaHud", false)
	if not (ok_h and hud) then return false end
	B.loose_open_tries[key] = n + 1
	B.loose_ui_next = t + 2.5
	local seen = B.stash_seen or {}
	B.stash_seen = seen
	if B.stash_open and not B.stash_open.shown then seen[B.stash_open.pos] = seen[B.stash_open.pos] or "silent" end
	pcall(Engine.RunScript, B.loose_aug_js(fresh and n or 0, fresh), hud)
	local pos = 0
	while seen[pos] do pos = pos + 1 end
	B.stash_open = not fresh and {pos = pos, t = t} or nil
	Log.Write(string.format("[Build] Opening loose affix UI (%d/3) for %s", n + 1, tostring(key)))
	return true
end

function B.schedule_close_grid(t, delay)
	B.close_grid_plan = {at = (t or os.clock()) + (delay or 0.35), tries = 0}
end

function B.close_socket_grid(force_hide)
	local grid = find("InventoryAugmentGrid")
	if not grid then return false end
	local ok_v, val = pcall(grid.IsValid, grid)
	if not (ok_v and val) then return false end
	if not grid_open() then return true end
	if shop_open() then
		pcall(Engine.RunScript, B.HIDE_GRID_JS, grid)
	else
		pcall(Engine.RunScript, B.CLOSE_GRID_JS, grid)
		if force_hide then
			pcall(Engine.RunScript, B.HIDE_GRID_JS, grid)
		end
	end
	sockets.next = 0
	B._emp_sock_sig = nil
	return true
end

function B.tick_close_grid()
	local plan = B.close_grid_plan
	if not plan then return end
	local t = os.clock()
	if not grid_open() then
		B.close_grid_plan = nil
		sockets.view = nil
		return
	end
	if t < plan.at then return end
	plan.tries = (plan.tries or 0) + 1
	B.close_socket_grid(plan.tries >= 3)
	if plan.tries >= 4 then
		B.close_grid_plan = nil
	else
		plan.at = t + 0.45
	end
end

function B.affix_name(aug)
	if not aug then return nil end
	local name = item_by_title(aug.title)
	if not name and aug.ability then
		if aug.ability:find("^item_dark_carnival_affix_[%w_]+$") then return aug.ability end
		name = "item_dark_carnival_affix_" .. aug.ability:gsub("^item_dark_carnival_affix_", "")
	end
	if name and name:find("^item_dark_carnival_affix_") and ITEM_IDS[name] then return name end
end

function B.same_augment(a, b)
	if not a or not b or (a.rarity and b.rarity and a.rarity ~= b.rarity) then return false end
	local lines = table.concat(a.lines or {}, "\n")
	local other = table.concat(b.lines or {}, "\n")
	if lines:find("%S") and other:find("%S") and lines ~= other then return false end
	local an, bn = B.affix_name(a), B.affix_name(b)
	if an and bn then return an == bn end
	if a.title and b.title and a.title:find("%S") then
		return a.title == b.title and a.ability ~= nil and a.ability == b.ability
	end
	if not a.ability or a.ability == "" or a.ability ~= b.ability then return false end
	return lines:find("%S") ~= nil and lines == other
end

B.SCROLL_ICONS = {
	largo_song_fight_song = "largo_fight_song", largo_song_good_vibrations = "largo_healing_song",
	largo_song_double_time = "largo_double_time", troll_warlord_whirling_axes_melee = "troll_warlord_whirling_axes",
	troll_warlord_whirling_axes_ranged = "troll_warlord_whirling_axes", tiny_grow = "event_npc_tiny_grow",
	tubby_grow = "event_npc_tiny_grow", zappy_spell_amp = "event_npc_zappy_spell_amp",
	doozy_item_extra_charge = "item_extra_charge", doozy_universal_amplifier = "support_all",
}
B.SCROLL_STATS = {
	damage = {"DAMAGE", "УРОН"}, radius = {"RADIUS", "РАДИУС"}, width = {"WIDTH", "ШИРИН"},
	level = {"LEVEL", "УРОВ"}, additional_charges = {"CHARGE", "ЗАРЯД"},
	abilitycooldown_abilitymanacost = {"COOLDOWN", "ПЕРЕЗАРЯД"},
	duration = {"DURATION", "ДЛИТЕЛЬНОСТ"}, damage_per_stack = {"DAMAGE PER STACK", "УРОН ЗА ЭФФЕКТ"},
	range_radius = {"RANGE", "RADIUS", "ДАЛЬНОСТ", "РАДИУС"},
	max_swipe_stack = {"MAX STACK", "МАКСИМУМ ЭФФЕКТ"}, bonus_reset_time = {"RESET TIME", "ВРЕМЯ СБРОСА"},
}

function B.scroll_key(name)
	local key = (name or ""):lower():gsub("^item_dark_carnival_affix_", ""):gsub("^dark_carnival_affix_", "")
		:gsub("^item_dark_carnival_relic_", "relic_"):gsub("_dc$", ""):gsub("_dc_", "_")
		:gsub("^hoodwink_bushwack%f[%A]", "hoodwink_bushwhack")
	return B.SCROLL_ICONS[key] or key
end

function B.scroll_tail(name, ability)
	local key, stem = B.scroll_key(name), B.scroll_key(ability)
	if key == stem then return "" end
	if key:sub(1, #stem + 1) == stem .. "_" then return key:sub(#stem + 2) end
	if hero_key():lower() ~= "kez" or key:sub(1, 4) ~= "kez_" or stem:sub(1, 4) ~= "kez_" then return nil end
	local _, last = key:find("_" .. stem:sub(5) .. "_", 4, true)
	return last and key:sub(last + 1)
end

function B.scroll_variant(items, aug)
	if not (aug and aug.ability and aug.lines and #aug.lines > 0) then return nil end
	local text = upper((table.concat(aug.lines, " "):gsub("<[^>]*>", "")))
	local best
	for _, it in ipairs(items) do
		local words = B.SCROLL_STATS[B.scroll_tail(Ability.GetName(it), aug.ability)]
		if not words then return nil end
		for _, word in ipairs(words) do
			if text:find(word, 1, true) then
				if best then return nil end
				best = it
				break
			end
		end
	end
	return best
end

function B.local_scroll(hero, aug, before)
	local name = B.affix_name(aug)
	if not hero or not (name or before) then return nil end
	local found, many
	for slot = 0, 8 do
		local it = NPC.GetItemByIndex(hero, slot)
		local nm = it and Ability.GetName(it)
		if nm and (nm == name or (not name and nm:find("^item_dark_carnival_affix_"))) and not (before and before[Entity.GetIndex(it)]) then
			if found and not name then
				many = many or {found}
				many[#many + 1] = it
			end
			found = found or it
		end
	end
	if many then return B.scroll_variant(many, aug) end
	return found
end

function B.live_affix(idx, expected, name)
	local ent = Entity.Get(idx)
	if not ent or ent ~= expected or not Entities.Contains(ent) then return nil end
	local actual = Ability.GetName(ent)
	if actual and (actual == name or (not name and actual:find("^item_dark_carnival_affix_"))) then return ent end
end

function B.prune_socket_queue(hero, idx, affix)
	local queue = B.loose_queue or {}
	local slotted = {}
	if affix then
		slotted[idx] = affix
	elseif #queue > 0 and B.seen_affixes then
		local equipped, checked = {}, {}
		for slot = 0, 5 do
			local item = NPC.GetItemByIndex(hero, slot)
			if item and Entities.Contains(item) then equipped[item] = true end
		end
		for _, queued in ipairs(queue) do
			if not checked[queued] then
				checked[queued] = true
				local ent = B.live_affix(queued, B.seen_affixes[queued])
				if ent and equipped[Entity.GetOwner(ent)] then slotted[queued] = ent end
			end
		end
	end
	if not next(slotted) then return end
	B.slotted_affixes = B.slotted_affixes or {}
	for key, ent in pairs(slotted) do
		B.slotted_affixes[key] = ent
		if B.guessed_affixes then B.guessed_affixes[key] = nil end
	end
	for i = #queue, 1, -1 do
		if slotted[queue[i]] then table.remove(queue, i) end
	end
end

