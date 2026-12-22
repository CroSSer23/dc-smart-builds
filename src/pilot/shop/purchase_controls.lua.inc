B.BUY_PANEL_JS = [[
try {
  var root = $.GetContextPanel();
  if (root && root.IsValid && root.IsValid()) {
    var target = null;
    var walk = function(p, depth) {
      if (!p || depth > 5 || target) return;
      if (p.visible === false) return;
      var pid = (p.id || '').toLowerCase();
      if (pid.indexOf('pin') !== -1 || pid.indexOf('lock') !== -1) return;
      var pt = p.paneltype || '';
      if (pt === 'Button' || pt === 'TextButton' || pid.indexOf('buy') !== -1 || pid.indexOf('purchase') !== -1) {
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

function B.buy_row_by_root_js(slot_idx, row_idx, vis_idx)
	local hud = Panorama.GetPanelByName("DotaHud", false)
	if not (hud and hud:IsValid()) then return false end
	local js = string.format(
		"try{var hud=$.GetContextPanel();var c=hud&&hud.FindChildTraverse?hud.FindChildTraverse('BasicItemsContainer'):null;if(c){var card=c.GetChild(%d);var rows=card&&card.FindChildTraverse?card.FindChildTraverse('ItemComponentContainer'):null;if(rows){var row=rows.GetChild(%d);if(!row||row.visible===false){var vi=0;var n=rows.GetChildCount();for(var i=0;i<n;i++){var r=rows.GetChild(i);if(r&&r.visible!==false){if(vi===%d){row=r;break;}vi++;}}}if(row&&row.visible!==false){var btn=null;var walk=function(p,d){if(!p||d>4||btn||p.visible===false)return;var pt=p.paneltype||'';if((pt==='Button'||pt==='TextButton')&&p.enabled!==false&&(!p.BHasClass||!p.BHasClass('Disabled'))){btn=p;return;}var m=p.GetChildCount?p.GetChildCount():0;for(var j=0;j<m;j++)walk(p.GetChild(j),d+1);};walk(row,0);$.DispatchEvent('Activated',btn||row,'mouse');}}}}catch(e){}",
		math.floor(slot_idx or 0), math.floor(row_idx or 0), math.floor(vis_idx or 0)
	)
	return B.run_shop_script(js, hud)
end

function B.toggle_pin_panel(panel)
	if not panel then return false end
	local ok_v, val = pcall(panel.IsValid, panel)
	if not (ok_v and val) then return false end
	return B.run_shop_script(B.TOGGLE_PIN_JS, panel)
end

function B.card_part_counts(offer)
	local owned_all, owned_real, missing_n, non_rec_miss = 0, 0, 0, 0
	for _, pt in ipairs(offer.parts or {}) do
		if pt.owned then
			owned_all = owned_all + 1
			if pt.item ~= "item_boots" then
				owned_real = owned_real + 1
			end
		else
			missing_n = missing_n + 1
			if not pt.recipe then non_rec_miss = non_rec_miss + 1 end
		end
	end
	return owned_all, owned_real, missing_n, non_rec_miss
end

function B.settle_started(offer, counts, now)
	local started = B.crafted_items
	if not (started and started[offer.item]) or #(offer.parts or {}) == 0 then return end
	B.crafted_gone = B.crafted_gone or {}
	if B.effective_owned_parts(offer, counts) > 0 then
		B.crafted_gone[offer.item] = nil
	elseif not B.crafted_gone[offer.item] then
		B.crafted_gone[offer.item] = now
	elseif now - B.crafted_gone[offer.item] >= 2.5 then
		started[offer.item], B.crafted_gone[offer.item] = nil, nil
	end
end

function B.send_lock_item(slot_idx, item_name, want_lock)
	if slot_idx == nil then return false end
	local idx = math.floor(slot_idx)
	if idx < 0 then return false end
	B.locked_slots = B.locked_slots or {}
	local ok = pcall(net.send, "dark_carnival_lock_item", {{"item_index", idx}})
	if not ok then return false end
	B.lock_pending = B.lock_pending or {}
	B.lock_pending[idx] = {item = item_name, want = want_lock == true, until_t = os.clock() + 1.4}
	B.bot_pins = B.bot_pins or {}
	if want_lock then
		B.locked_slots[idx] = item_name or true
		if item_name then B.bot_pins[item_name] = true end
	else
		B.locked_slots[idx] = nil
		if item_name then B.bot_pins[item_name] = nil end
	end
	return true
end

function B.pin_affixes_ok(o)
	if o.aug_fit ~= "curse" then return true end
	local loss, bonus, hk = 0, 0, strip_dc(hero_key())
	for _, a in ipairs(o.augments or {}) do
		if a.fit == "curse" then
			loss = loss + math.max(0, -(a.worth or 0))
		elseif type(a.ability) == "string" and (a.fit == "great" or a.fit == "good" or (hk ~= "" and a.ability:find(hk, 1, true))) then
			bonus = bonus + math.max(0, a.worth or 0)
		end
	end
	return loss > 0 and loss <= 400 and bonus > 0 and loss - bonus <= 240
end

function B.route_boot(c)
	local p = c and c.six
	if not (p and p.core and B.adaptive_on()) then return nil end
	for id, rank in pairs(p.core) do
		if rank == 0 then return id end
	end
end

function B.boot_step(c, o, counts)
	local id = o and o.item
	local boot = B.route_boot(c)
	if not (id and boot and id ~= boot and B.is_part_of(id, boot)) or B.is_raw_component(id) then return false end
	counts = counts or shop.counts or {}
	local branch = B.owned_boot_branch(counts)
	if B.same_count(counts, boot) > 0 or B.same_count(counts, id) > 0 or branch == "t3_done"
		or B.has_finished_parent_of(id, counts) or B.is_wrong_boot_sibling(id, branch, counts)
		or B.NEVER_BUY[id] or B.excluded(id) or B.excluded(boot) then return false end
	return B.pin_affixes_ok(o)
end

function B.prism_step(c, o, counts)
	local id = o and o.item
	if id ~= "item_pers" and id ~= "item_dc_quickening_charm" then return false end
	local p = c and c.six
	if not (p and p.core and p.core.item_dc_spell_prism and B.adaptive_on() and B.is_part_of(id, "item_dc_spell_prism")) then return false end
	counts = counts or shop.counts or {}
	if B.same_count(counts, "item_dc_spell_prism") > 0 or B.same_count(counts, "item_dc_quickening_charm") > 0
		or B.same_count(counts, id) > 0 or B.excluded("item_dc_spell_prism") or B.excluded("item_dc_quickening_charm")
		or B.excluded(id) then return false end
	return B.pin_affixes_ok(o)
end

function B.priority_part(c, o, counts)
	local p = c and c.six
	local id = o and o.item
	if not (id and p and p.core and p.path and B.adaptive_on()) or B.is_raw_component(id) then return nil end
	if B.boot_step(c, o, counts) then return B.route_boot(c) end
	if p.core[id] or o.aug_fit == "curse" or B.NEVER_BUY[id] or B.excluded(id) then return nil end
	counts = counts or shop.counts or {}
	if B.same_count(counts, id) > 0 or B.has_finished_parent_of(id, counts) or B.sustain_conflict(p, id, counts) then return nil end
	local row = p.path[id]
	local parent = row and not row.done and p.core[row.id] and row.id
	if not parent or B.same_count(counts, parent) > 0 or B.excluded(parent) or B.sustain_conflict(p, parent, counts) then return nil end
	if id == "item_sange" and parent == "item_kaya_and_sange" and B.same_count(counts, "item_kaya") == 0 and p.core[parent] > 3 then return nil end
	return parent
end

function B.pin_group(c, id)
	local p = c and c.six
	if not (p and id) then return nil end
	if p.sustain_pair and (id == "item_satanic" or id == "item_vladmir" or id == "item_ristuls_devotion" or id == "item_wraith_pact") then return "lifesteal" end
	if B.REPEAT_CRAFT[id] and p.core and p.core.item_dc_vambrace then return "vambrace" end
end

function B.review_shop_pins()
	if not (ui.auto_pin and ui.auto_pin:Get()) or B.is_final_shop() or not shop.strategy or not shop.money or shop.money < 0 then return end
	local t = os.clock()
	if t < (buyer.review_next or 0) then return end
	buyer.review_next = t + 0.5
	buyer.review_seen = buyer.review_seen or {}
	B.manage_pins(shop.money, buyer.review_seen)
end

function B.manage_pins(money, review)
	if not (ui.auto_pin and ui.auto_pin:Get()) then return false end
	local t = os.clock()
	if t < (buyer.pin_next or 0) then return false end
	buyer.pin_tries = buyer.pin_tries or {}
	buyer.crafted_items = buyer.crafted_items or {}
	local save_it = shop.save_target and shop.save_target.kind ~= "craft" and shop.save_target.item or nil
	local counts = shop.counts or {}
	local v = shop.view
	local st = shop.state
	local ctx = shop.strategy
	local six = ctx and ctx.six
	local final_s = B.is_final_shop()

	local want_map, cands, meta, reserved = {}, {}, {}, {}
	for _, o in ipairs(shop.offers or {}) do
		if o.item and o.slot ~= nil then
			local owned_all, owned_real, missing_n = B.card_part_counts(o)
			local eff_owned = math.max(owned_all, B.effective_owned_parts(o, counts))
			local already_have = B.already_owned(o) or B.flexible_covered(ctx, o, counts)
			local boot_br, od = B.owned_boot_branch(counts), ITEM_DATA[o.item]
			local is_banned = B.NEVER_BUY[o.item] == true or B.excluded(o.item) or o.defer ~= nil
				or (boot_br ~= nil and ((od and od.boots and not o.is_boots_upgrade) or B.is_wrong_boot_sibling(o.item, boot_br, counts)))
				or not B.allow_partial_aura(o, money) or not B.plan_allows(ctx, o, counts) or (final_s and (o.cost or 0) > money)
			local is_curse_noncore = (o.aug_fit == "curse") and not o.is_core
			local c_parent, _, c_depth, c_boot_p = B.core_part_of(o.item, v, counts)
			local c_pair = B.owned_pair_upgrade(o.item, counts, v)
			local is_guided_boot = o.is_boots_upgrade and (o.is_core or c_boot_p or (o.mult or 0) >= 1.0)
			local started_craft = owned_real > 0 or buyer.crafted_items[o.item] == true
			local cap_ok = B.cap_allows(o.item, eff_owned, st, o.is_core, o.cost, c_pair ~= nil, o.pinned, v)
			local is_save = save_it ~= nil and o.item == save_it
			local is_ach_relic = ACH.is_target_relic(o.item) and o.aug_fit ~= "curse" and not already_have
			local ach_rp_pin, ach_rp_sib_pin = nil, 0
			if not is_ach_relic and o.aug_fit ~= "curse" then
				ach_rp_pin, ach_rp_sib_pin = B.target_relic_part(o.item, counts)
				ach_rp_sib_pin = ach_rp_sib_pin or 0
			end
			local is_ach_part = ach_rp_pin ~= nil
			local prism = B.prism_step(ctx, o, counts)
			local wind = B.wind_step(ctx, o, counts)
			local sword = B.trident_part(ctx, o, counts)
			local primary_part = not (prism or wind or sword) and B.priority_part(ctx, o, counts)
			local boot_part = primary_part and ITEM_DATA[primary_part] and ITEM_DATA[primary_part].boots
			local finish = started_craft and six and ((six.core and six.core[o.item] ~= nil) or (six.flexible and six.meta[o.item] == 2)) and B.pin_affixes_ok(o)
			local route_finish = finish and six.flexible and six.meta[o.item] == 2 and (o.defer == nil or o.defer == "horizon")
				and not B.route_blocked(ctx, o, counts) and (o.pinned or (o.cost or 0) > money)
				and (o.cost or 0) <= money + math.min(3, six.visits or 0) * (ctx.income or 1800)
			local step = prism or primary_part or wind or sword
			local premium = not final_s and not already_have and route_finish or not final_s and not already_have and step and cap_ok
				and not B.NEVER_BUY[o.item] and not B.excluded(o.item) and (o.defer == nil or o.defer == "branch" or o.defer == "timing")
				and (o.aug_fit ~= "curse" or prism or boot_part) and (wind or sword or o.pinned or started_craft or (o.cost or 0) > money)
				and (o.cost or 0) <= money + math.min(primary_part and 2 or 3, six and six.visits or 0) * (ctx and ctx.income or 1800)
			meta[o] = {
				already_have = already_have, is_banned = is_banned, is_curse_noncore = is_curse_noncore,
				started_craft = started_craft, cap_ok = cap_ok, is_save = is_save, premium = premium,
				ach_keep = (not already_have) and o.aug_fit ~= "curse" and (is_ach_relic or is_ach_part),
				why_pin = (started_craft and "начатый крафт") or (is_save and "копим") or (o.is_core and "кор") or "билд",
			}
			local rank = B.plan_rank(ctx, o)
			local paid = buyer.crafted_items[o.item] and owned_real > 0
			if review and (o.pinned or review[o.slot] == o.item or (o.cost or 0) <= money or not (finish or step)) then
				meta[o].reviewed = true
			elseif premium then
				meta[o].why_pin = route_finish and "начатый предмет Battlepass" or wind and "Eul’s для Wind Waker" or prism and "компонент Spell Prism"
					or sword and "компонент Trident" or ("компонент " .. (tostring(primary_part):gsub("^item_", "")))
				cands[#cands + 1] = {o = o, pri = (paid and 12000 or 0) + (route_finish and 8500 + rank * 260
					or (started_craft and 5000 or 0) + (wind and 3500 or prism and 3200 or sword and (sword == "finish" and 4200 or 2600)
						or boot_part and 3550 or (six.by[primary_part] and 3300) or 2200)), premium = true}
			elseif (not already_have) and (not is_banned) and (not is_curse_noncore) and (missing_n > 0 or is_save)
				and (started_craft or cap_ok or is_save or is_ach_relic or is_ach_part) and ((o.cost or 0) > money or o.pinned) then
				local gain_ok = started_craft or (o.gain == nil) or (o.gain > 0)
				local is_good_part = c_parent ~= nil and c_depth == 1 and (o.mult or 0) >= 0.90 and not B.is_raw_component(o.item)
				local is_good_upg = (o.is_upgrade and owned_real > 0 and (o.mult or 0) >= 0.85) or is_guided_boot
				local is_wanted = started_craft
					or (gain_ok and (rank > 0 or B.wanted(o.item)))
					or is_ach_relic
					or is_ach_part
					or (gain_ok and (
						(save_it ~= nil and o.item == save_it)
						or (o.is_core and (o.mult or 0) >= 0.88)
						or (c_pair ~= nil and (o.mult or 0) >= 0.85)
						or is_good_part
						or is_good_upg
						or (o.pinned and (o.mult or 0) >= 0.84)
					))
				if is_wanted then
					local pri = (started_craft and 5000 or 0) + (paid and 12000 or 0) + rank * 260
						+ (B.wanted(o.item) and 4200 or 0)
						+ (is_ach_relic and 4200 or 0)
						+ (is_ach_part and (ach_rp_sib_pin > 0 and 2700 or 1900) or 0)
						+ (o.is_core and 2900 or 0)
						+ (c_pair and 1800 or 0)
						+ (is_good_upg and 1400 or 0)
						+ (is_guided_boot and 1200 or 0)
						+ (is_good_part and 950 or 0)
						+ ((save_it and o.item == save_it) and 1100 or 0)
						+ ((o.mult or 0) * 500)
					cands[#cands + 1] = {o = o, pri = pri, force = started_craft, offbuild_relic = (is_ach_relic or is_ach_part) and not o.is_core and not started_craft}
				end
			end
		end
	end
	local cand_score = {}
	for _, c in ipairs(cands) do
		local sc = c.pri + (c.o.pinned and 1500 or 0)
		if save_it and c.o.item == save_it then sc = sc + 2600 end
		c.score = sc
		cand_score[c.o] = sc
	end
	table.sort(cands, function(a, b) return (a.score or 0) > (b.score or 0) end)
	local max_pins = 2
	local kept_pins, kept_relic_pins = 0, 0
	local user_pin = {}
	for _, o in ipairs(shop.offers or {}) do
		if o.item and (B.keep_pin(o) or (review and o.pinned)) then
			user_pin[o] = true
			kept_pins = kept_pins + 1
			if review and o.slot ~= nil then review[o.slot] = o.item end
			local group = B.pin_group(ctx, o.item)
			if group then reserved[group] = true end
		end
	end
	for _, c in ipairs(cands) do
		local group = B.pin_group(ctx, c.o.item)
		if user_pin[c.o] then
			want_map[c.o] = true
		elseif (kept_pins < max_pins or (kept_pins < 3 and (c.force or c.premium))) and not (group and reserved[group])
			and (not c.offbuild_relic or kept_relic_pins < 1) then
			want_map[c.o] = true
			if group then reserved[group] = true end
			kept_pins = kept_pins + 1
			if c.offbuild_relic then kept_relic_pins = kept_relic_pins + 1 end
		end
	end
	max_pins = math.max(max_pins, kept_pins)
	local pinned_list = {}
	for _, o in ipairs(shop.offers or {}) do
		if o.pinned then
			pinned_list[#pinned_list + 1] = {o = o, score = cand_score[o] or -math.huge}
		end
	end
	table.sort(pinned_list, function(a, b) return a.score < b.score end)
	local excess = #pinned_list - max_pins
	local forced_unpin = {}
	for _, pl in ipairs(pinned_list) do
		if excess <= 0 then break end
		if not want_map[pl.o] then
			forced_unpin[pl.o] = true
			excess = excess - 1
		end
	end

	for pass = 1, 2 do
		for _, o in ipairs(shop.offers or {}) do
			local m = meta[o]
			if m and o.item and o.slot ~= nil and not B.keep_pin(o) then
				local want_pin = want_map[o] == true
				local bot_pin = (B.bot_pins ~= nil and B.bot_pins[o.item] == true) or not B.keep_pin(o)
				local group = B.pin_group(ctx, o.item)
				local conflict = bot_pin and not want_pin and group ~= nil and reserved[group] == true and not m.started_craft and not m.ach_keep
				local hard_invalid = m.already_have or m.is_banned or conflict
				local unpin_why = nil
				if o.pinned and not review and conflict then
					unpin_why = "закреплён другой предмет группы " .. group
				elseif o.pinned and not review and not (want_pin and m.premium) and (bot_pin or m.already_have) and not (m.is_save and not m.already_have) then
					if m.already_have then unpin_why = "уже куплен"
					elseif m.is_banned then unpin_why = (o.defer == "covered" and "уже выбран другой источник вампиризма") or ((o.defer ~= nil and o.defer ~= "user_ban") and "не подходит для этого этапа") or "в бане"
					elseif m.is_curse_noncore then unpin_why = "проклятье"
					elseif forced_unpin[o] == true then unpin_why = "лимит пинов"
					elseif (not m.cap_ok) and not m.started_craft and not m.ach_keep then unpin_why = "лимит слотов"
					elseif (not want_pin) and (o.mult or 0) < 0.82 and not m.started_craft and not m.ach_keep then unpin_why = "слабый предмет"
					end
				end
				local want_unpin = unpin_why ~= nil
				local pin_k = string.format("slot:%d:%s:1", math.floor(o.slot), o.item)
				if want_unpin and (not hard_invalid) and (buyer.pin_tries[pin_k] or 0) > 0 then
					want_unpin = false
				end
				local pk = string.format("slot:%d:%s:%s", math.floor(o.slot), o.item, want_pin and "1" or "0")
				if (pass == 2 and want_pin and not o.pinned and not o.released) or (pass == 1 and want_unpin) then
					local tries = buyer.pin_tries[pk] or 0
					if tries < 1 then
						buyer.pin_tries[pk] = 1
						local opp = string.format("slot:%d:%s:%s", math.floor(o.slot), o.item, want_pin and "0" or "1")
						buyer.pin_tries[opp] = nil
						if B.send_lock_item(o.slot, o.item, want_pin) then
							if review then review[o.slot] = o.item end
							o.pinned = want_pin
							shop.next = 0
							buyer.pin_next = t + 0.45
							Log.Write(string.format("[Build] %s %s (слот %d, %s)",
								want_pin and "Закрепили" or "Открепили",
								(o.item or "?"):gsub("^item_", ""), math.floor(o.slot + 1),
								want_pin and m.why_pin or tostring(unpin_why)))
							return true
						end
					end
				end
			end
		end
	end
	if review then return false end
	local sp = shop.specials
	if sp and sp.aug_pin_panel then
		local emp = st and (st.empty_sockets or 0) or 1
		local want_aug_pin, all_weak_or_curse = false, true
		for _, sc in ipairs(final_s and {} or sp.scrolls or {}) do
			if not sc.is_curse and sc.price and sc.price > 0 and B.scroll_fits(sc, st) then
				local strong = sc.top_scroll or (sc.aug and (sc.aug.worth or 0) >= sc.price * 1.05)
				if strong and emp > 0 and sc.price > money then
					want_aug_pin = true
					all_weak_or_curse = false
				elseif strong then
					all_weak_or_curse = false
				end
			end
		end
		local apk = "aug:" .. (want_aug_pin and "1" or "0")
		if (want_aug_pin and not sp.aug_pinned) or (sp.aug_pinned and (B.bot_aug_pin or not ui.manual_pin:Get()) and all_weak_or_curse and not want_aug_pin) then
			local tries = buyer.pin_tries[apk] or 0
			if tries < 2 then
				buyer.pin_tries[apk] = tries + 1
				if B.toggle_pin_panel(sp.aug_pin_panel) then
					B.bot_aug_pin = want_aug_pin or nil
					shop.next = 0
					buyer.pin_next = t + 0.45
					Log.Write(string.format("[Build] %s слот примочек", want_aug_pin and "Закреплён" or "Откреплён"))
					return true
				end
			end
		end
	end
	return false
end

