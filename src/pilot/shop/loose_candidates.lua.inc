	if shop_open() or dialog ~= nil then return end
	local cur_sig = B.inv_signature()
	if cur_sig == "" then return end
	B.deferred_loose = B.deferred_loose or {}
	for didx in pairs(B.deferred_loose) do
		if not cur[didx] or B.slotted_affixes[didx] then B.deferred_loose[didx] = nil end
	end
	if B.last_inv_sig == nil then
		B.inv_sig_changed_at = t
	elseif B.last_inv_sig ~= cur_sig then
		B.sockets_full_sig = nil
		B.inv_sig_changed_at = t
		local qset = {}
		for _, qidx in ipairs(B.loose_queue or {}) do qset[qidx] = true end
		for didx in pairs(B.deferred_loose) do
			if cur[didx] and not B.slotted_affixes[didx] and not qset[didx] then
				B.loose_queue[#B.loose_queue + 1] = didx
				qset[didx] = true
			end
		end
	end
	B.last_inv_sig = cur_sig
	if B.sockets_full_sig and B.sockets_full_sig == cur_sig then return end
	if gview and #available == 0 and t >= (B.sock_hide_until or 0) then
		for _, qidx in ipairs(B.loose_queue or {}) do
			if cur[qidx] and not B.slotted_affixes[qidx] then B.deferred_loose[qidx] = true end
		end
		B.sockets_full_sig = cur_sig
		return
	end
	if t < (B.loose_open_next or 0) then return end

	if #available == 0 then
		if not gview and hero_pref then
			for _, qidx in ipairs(B.loose_queue or {}) do
				if (cur[qidx] or ""):sub(1, #hero_pref) == hero_pref then B.open_loose_ui("hud#" .. qidx, t) break end
			end
		end
		return
	end

	local ally_prefs = {}
	local ok_hl, all_heroes = pcall(Heroes.GetAll)
	if ok_hl and type(all_heroes) == "table" then
		for _, h in ipairs(all_heroes) do
			if h and h ~= hero then
				local un = (NPC.GetUnitName(h) or ""):gsub("^npc_dota_hero_", ""):lower()
				if un ~= "" and un ~= hk then
					ally_prefs[#ally_prefs + 1] = "item_dark_carnival_affix_" .. un .. "_"
				end
			end
		end
	end

	local mgr_slotted, mgr_ok = {}, false
	if Entity.GetField then
		if not (B._gm and Entities.Contains(B._gm)) then B.current_round() end
		local gm_ent = (B._gm and Entities.Contains(B._gm)) and B._gm or nil
		if gm_ent then
			pcall(function()
				local mgr = Entity.GetField(gm_ent, "m_hAffixManager")
				if type(mgr) == "number" and mgr > 0 and mgr ~= 16777215 and mgr ~= 4294967295 then
					mgr = Entity.Get(mgr & 0x3fff)
				end
				if type(mgr) == "userdata" then
					local n_it = tonumber(Entity.GetField(mgr, "m_vecItemState"))
					if not n_it or n_it < 0 then return end
					for ii = 0, math.min(n_it - 1, 64) do
						local base = string.format("m_vecItemState.%04d.m_vecSocketState", ii)
						local n_sk = tonumber(Entity.GetField(mgr, base)) or 0
						for jj = 0, math.min(n_sk - 1, 6) do
							local ah = Entity.GetField(mgr, string.format("%s.%04d.m_hAffix", base, jj))
							if type(ah) == "userdata" then
								local ai = Entity.GetIndex(ah)
								if ai and ai > 0 then mgr_slotted[ai] = true end
							elseif type(ah) == "number" and ah > 0 and ah ~= 16777215 then
								mgr_slotted[ah & 0x3fff] = true
							end
						end
					end
					mgr_ok = true
				end
			end)
		end
	end

	local in_queue = {}
	for _, qidx in ipairs(B.loose_queue or {}) do in_queue[qidx] = true end

	if type(HERO_PLAN) == "table" and B._plan_pref_hk ~= hk then
		B._plan_pref_hk = hk
		local pp = {}
		for ohk in pairs(HERO_PLAN) do
			if ohk ~= hk and type(ohk) == "string" then
				pp[#pp + 1] = "item_dark_carnival_affix_" .. ohk:lower() .. "_"
			end
		end
		B._plan_prefs = pp
	end

	local mgr_has_data = next(mgr_slotted) ~= nil or (mgr_ok and filled_total == 0)
	local filled_generic = math.max(0, filled_total - filled_hero_total)
	local recent_inv_chg = B.inv_sig_changed_at ~= nil and (t - B.inv_sig_changed_at) < 45.0
	local has_deferred = next(B.deferred_loose or {}) ~= nil
	local allow_unqueued_gen = mgr_has_data
		or (gview and filled_generic == 0)
		or (gview and #available > 0 and (recent_inv_chg or has_deferred))
		or (not gview and (next(B.slotted_affixes) == nil or has_deferred))
	local in_inv, any_inv = {}, false
	for s = 0, 14 do
		local it_s = NPC.GetItemByIndex(hero, s)
		if it_s then in_inv[Entity.GetIndex(it_s)] = true end
	end
	local hero_affs, generic_affs, hero_sock = {}, {}, {}
	local gen_out = 0
	for idx, nm in pairs(cur) do
		if not B.block_auto_affix(nm)
			and not nm:find("^item_dark_carnival_affix_relic_") then
			local ent = B.live_affix(idx, handles[idx], nm)
			local ow = ent and Entity.GetOwner(ent)
			if ow and ow ~= hero and hero_pref and nm:sub(1, #hero_pref) == hero_pref
				and Entities.Contains(ow) and Entity.GetOwner(ow) == hero then
				hero_sock[#hero_sock + 1] = nm
			end
			local mine = hero_pref and nm:sub(1, #hero_pref) == hero_pref
			if ent and (ow == nil or ow == hero) and not mgr_slotted[idx] and not in_inv[idx] and not mine then
				B.slotted_affixes[idx] = handles[idx]
				gen_out = gen_out + 1
			elseif ent and (ow == nil or ow == hero) and not mgr_slotted[idx] then
				if in_inv[idx] and ((B.loose_miss or {})[idx] or 0) < 6 then B.slotted_affixes[idx] = nil end
				if mine then
					hero_affs[#hero_affs + 1] = {idx = idx, name = nm, queued = in_queue[idx] == true}
				elseif (in_queue[idx] or (B.deferred_loose and B.deferred_loose[idx]) or allow_unqueued_gen)
					and (not B.slotted_affixes[idx]) and ((B.loose_fail or {})[idx] or 0) <= t then
					local is_ally = false
					for _, ap in ipairs(ally_prefs) do
						if nm:sub(1, #ap) == ap then is_ally = true break end
					end
					if not is_ally and B._plan_prefs then
						for _, op in ipairs(B._plan_prefs) do
							if nm:sub(1, #op) == op then is_ally = true break end
						end
					end
					if not is_ally then
						generic_affs[#generic_affs + 1] = {idx = idx, name = nm, queued = in_queue[idx] == true or (B.deferred_loose and B.deferred_loose[idx] == true)}
					end
				end
			end
		end
	end
	if #generic_affs > 1 then
		table.sort(generic_affs, function(a, b)
			if a.queued ~= b.queued then return a.queued end
			return a.idx < b.idx
		end)
	end

	for _, af in ipairs(hero_affs) do
		if in_inv[af.idx] then any_inv = true break end
	end
	local target_aff = nil
	if #hero_affs > 0 then
		local ab_left = {}
		for k, cnt in pairs(filled_by_ab) do ab_left[k] = cnt end
		for _, af in ipairs(hero_affs) do
			if B.slotted_affixes[af.idx] then
				local norm = af.name:gsub("_dc_", "_")
				for ab_k, rem in pairs(ab_left) do
					if rem > 0 and norm:find(ab_k, 1, true) then
						ab_left[ab_k] = rem - 1
						break
					end
				end
			end
		end
		for _, sn in ipairs(hero_sock) do
			local snorm = sn:gsub("_dc_", "_")
			for ab_k, rem in pairs(ab_left) do
				if rem > 0 and snorm:find(ab_k, 1, true) then
					ab_left[ab_k] = rem - 1
					break
				end
			end
		end
		local unmatched, fallback = {}, {}
		for _, af in ipairs(hero_affs) do
			if (not B.slotted_affixes[af.idx]) and ((B.loose_fail or {})[af.idx] or 0) <= t then
				local norm = af.name:gsub("_dc_", "_")
				local cov = nil
				if not mgr_has_data and not in_inv[af.idx] then
					for ab_k, rem in pairs(ab_left) do
						if rem > 0 and norm:find(ab_k, 1, true) then cov = ab_k break end
					end
				end
				if cov then
					ab_left[cov] = ab_left[cov] - 1
					fallback[#fallback + 1] = af
				else
					unmatched[#unmatched + 1] = af
				end
			end
		end
		table.sort(unmatched, function(a, b)
			if a.queued ~= b.queued then return a.queued end
			return a.idx < b.idx
		end)
		target_aff = unmatched[1]
		if (not target_aff) and (any_inv or (gview and (#hero_affs + #hero_sock > filled_hero_total))) then
			target_aff = fallback[1]
		end
	end
	if not target_aff and #generic_affs > 0 then
		for _, aff in ipairs(generic_affs) do
			local hint = {ability = aff.name}
			for _, slot in ipairs(available) do
				if slot.item ~= handles[aff.idx] and B.socket_score(0, hint, slot.sockets, slot.sock) then
					target_aff = aff
					break
				end
			end
			if target_aff then break end
		end
	end

	if target_aff then
		local best_sock, best_keep
		local v = B.stats_view()
		local prof = hero_profile(v)
		local hint = {ability = target_aff.name, lines = {}}
		for _, candidate in ipairs(available) do
			if candidate.item ~= handles[target_aff.idx] then
				local keep = B.keep_score(Ability.GetName(candidate.item), prof, v, hint)
				local score = B.socket_score(keep, hint, candidate.sockets, candidate.sock, Ability.GetName(candidate.item), true)
				if score and (not best_sock or score > best_keep) then best_sock, best_keep = candidate, score end
			end
		end
		if not best_sock then return end
		local ent = B.live_affix(target_aff.idx, handles[target_aff.idx], target_aff.name)
		local ent_ow = ent and Entity.GetOwner(ent)
		if ent and (ent_ow == nil or ent_ow == hero) then
			if ((B.loose_miss or {})[target_aff.idx] or 0) > 0 and selfplay_on() and not grid_open() and B.open_loose_ui("loose#" .. target_aff.idx, t) then return end
			B.place_socket(nil, hint, ent, best_sock.item, best_sock.sock, nil, t)
		end
		return
	end
	if gview and #available > 0 and gen_out > filled_generic and not grid_open() and t >= (B.tray_next or 0) then
		B.tray_next = t + 20
		if B.open_loose_ui("tray@" .. cur_sig, t) then return end
	end
	local loose_n = 0
	for _, af in ipairs(hero_affs) do
		if not B.slotted_affixes[af.idx] then loose_n = loose_n + 1 end
	end
	if loose_n > 0 and t >= (B.loose_diag_next or 0) then
		B.loose_diag_next = t + 10
		Log.Write(string.format("[Build] Loose hero affix idle: hero_affs=%d hero_sock=%d filled_hero=%d mgr=%s avail=%d inv=%s",
			#hero_affs, #hero_sock, filled_hero_total, tostring(mgr_has_data), #available, tostring(any_inv)))
	end
	B.loose_open_next = t + 1.5
end

