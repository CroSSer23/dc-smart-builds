B.AUG = B.AUG or {}
do
	local M = B.AUG
	local ACTIVE_CHARGE_SCORE = {
		item_black_king_bar = 100, item_satanic = 98,
		item_slippers_of_the_abyss = 97, item_dc_slippers_of_the_abyss = 97,
		item_refresher = 96, item_dagon_5 = 95, item_dagon_4 = 90, item_dagon_3 = 84,
		item_bloodthorn = 94, item_shivas_guard = 92, item_bloodstone = 91, item_pipe = 89,
		item_crimson_guard = 89, item_guardian_greaves = 87, item_ethereal_blade = 86,
		item_mjollnir = 84, item_blade_mail = 83, item_wind_waker = 82,
		item_necronomicon_4 = 81, item_necronomicon_3 = 76, item_dc_force_boots = 79, item_force_boots = 79,
		item_manta = 77, item_gungir = 76, item_crellas_crozier = 75,
		item_dc_boots_of_bearing = 75, item_boots_of_bearing = 73, item_lotus_orb = 74, item_disperser = 74,
		item_veil_of_discord = 72, item_sheepstick = 72, item_orchid = 71, item_abyssal_blade = 71,
		item_silver_edge = 70, item_nullifier = 68, item_glimmer_cape = 66, item_solar_crest = 65,
		item_mekansm = 64, item_hurricane_pike = 62,
		item_arcane_blink = 65, item_swift_blink = 65, item_overwhelming_blink = 65,
		item_ghost = 58, item_phase_boots = 35, item_arcane_boots = 38,
	}
	local ACTIVE_BONUS_SCORE = {
		item_treads_of_ermacor = 105, item_dagon_5 = 100, item_dagon_4 = 94, item_dagon_3 = 86,
		item_shivas_guard = 96, item_bloodthorn = 95, item_satanic = 94, item_bloodstone = 93,
		item_pipe = 92, item_crimson_guard = 92, item_guardian_greaves = 90, item_ethereal_blade = 89,
		item_mjollnir = 88, item_blade_mail = 86, item_black_king_bar = 85, item_crellas_crozier = 84,
		item_gungir = 82, item_veil_of_discord = 80, item_dc_boots_of_bearing = 79, item_boots_of_bearing = 77,
		item_wind_waker = 76, item_dc_force_boots = 75, item_force_boots = 75, item_disperser = 74,
		item_manta = 73, item_parasma = 72, item_lotus_orb = 71, item_necronomicon_4 = 75, item_necronomicon_3 = 70,
		item_orchid = 70, item_mekansm = 68, item_solar_crest = 66, item_glimmer_cape = 64,
		item_abyssal_blade = 64, item_silver_edge = 62, item_phase_boots = 36, item_arcane_boots = 40,
	}
	local PASSIVE_ONLY_ITEMS = {
		item_heart = true, item_skadi = true, item_butterfly = true, item_greater_crit = true,
		item_assault = true, item_octarine_core = true, item_kaya_and_sange = true,
		item_yasha_and_kaya = true, item_sange_and_yasha = true, item_dc_trident = true,
		item_monkey_king_bar = true, item_desolator = true, item_dc_stygian_desolator = true,
		item_eternal_shroud = true, item_ultimate_scepter = true, item_radiance = true,
		item_boots = true, item_power_treads = true, item_tranquil_boots = true,
		item_aether_lens = true, item_kaya = true, item_sange = true, item_yasha = true,
		item_mage_slayer = true, item_echo_sabre = true, item_harpoon = false,
		item_basher = true, item_crystalys = true, item_maelstrom = true, item_hyperstone = true,
		item_moon_shard = true, item_vladmir = true, item_vanguard = true,
		item_dc_giants_ring = true, item_parasma = true,
	}
	local TONKO_AOE_HEROES = {
		axe = true, mars = true, tidehunter = true, shredder = true, kunkka = true,
		dawnbreaker = true, crystal_maiden = true, venomancer = true, gyrocopter = true,
		snapfire = true, hoodwink = true, muerta = true, dark_seer = true, techies = true,
		lina = true, mirana = true, largo = true, bex = true,
	}
	local TONKO_CDR_HEROES = {
		invoker = true, oracle = true, dazzle = true, keeper_of_the_light = true,
		arc_warden = true, void_spirit = true, marci = true, legion_commander = true, windrunner = true,
	}
	local ZAPPY_SPELL_HEROES = {
		invoker = true, lina = true, crystal_maiden = true, venomancer = true,
		shredder = true, muerta = true, bex = true, techies = true,
		keeper_of_the_light = true, dark_seer = true, gyrocopter = true,
		snapfire = true, hoodwink = true, mirana = true,
	}
	local TUBBY_TANK_HEROES = {
		axe = true, mars = true, legion_commander = true, dawnbreaker = true,
		kunkka = true, shredder = true, largo = true, spirit_breaker = true, ursa = true,
	}
	M.ACTIVE_BONUS_SCORE = ACTIVE_BONUS_SCORE

	local function lower(s)
		if not s:find("[\xD0\xD1]") then return s:lower() end
		s = s:gsub("[A-Z]", string.lower)
		s = s:gsub("\xD0([\x90-\x9F])", function(c) return "\xD0" .. string.char(c:byte() + 32) end)
		s = s:gsub("\xD0([\xA0-\xAF])", function(c) return "\xD1" .. string.char(c:byte() - 32) end)
		return (s:gsub("\xD0\x81", "\xD1\x91"))
	end

	function M.curse_id(id) return B.curse_id(id) end

	function M.classify(aug, raw_name)
		local rar = (type(aug) == "table" and tonumber(aug.rarity)) or 1
		local ab = (type(aug) == "table" and tostring(aug.ability or "")) or ""
		local title = (type(aug) == "table" and tostring(aug.title or "")) or ""
		local icon = (type(aug) == "table" and tostring(aug.icon or "")) or ""
		local lines = (type(aug) == "table" and aug.lines) or {}
		local blob = lower(tostring(raw_name or "") .. " " .. ab .. " " .. title .. " " .. icon .. " " .. table.concat(lines, " "))
		if rar < 0 or (type(aug) == "table" and aug.eldritch)
			or M.curse_id(raw_name) or M.curse_id(ab) or M.curse_id(title)
			or icon:lower():find("/eldritch[._]") or blob:find("weakens you", 1, true)
			or blob:find("жуткая примочка", 1, true) or lower(title):find("^проклят") or lower(title):find("^жутк") then
			return "curse"
		end
		if blob:find("extra_charge", 1, true) or blob:find("second charge", 1, true)
			or blob:find("extra charge", 1, true) or blob:find("второй заряд", 1, true) or blob:find("доп. заряд предмета", 1, true)
			or blob:find("+1 заряд", 1, true) or blob:find("дополнительный заряд", 1, true) then
			return "extra_charge"
		end
		if blob:find("active_bonus", 1, true) or blob:find("active ability", 1, true)
			or blob:find("active values", 1, true) or blob:find("активной способност", 1, true)
			or blob:find("активных способност", 1, true) then
			return "active_bonus"
		end
		if blob:find("stat_bonus", 1, true) or blob:find("stat bonuses and passive", 1, true)
			or blob:find("бонусы характеристик", 1, true) or blob:find("пассивных способност", 1, true) then
			return "stat_bonus"
		end
		if blob:find("support_adjacent", 1, true) or blob:find("adjacent amplifier", 1, true)
			or blob:find("above and below", 1, true) or blob:find("выше и ниже", 1, true)
			or blob:find("соседн", 1, true) then
			return "support_adjacent"
		end
		if blob:find("support_all", 1, true) or blob:find("universal_amplifier", 1, true)
			or blob:find("augment amplifier", 1, true) or blob:find("every other augment", 1, true)
			or blob:find("всех остальных примочек", 1, true) or blob:find("усилитель примочек", 1, true)
			or blob:find("усилитель улучшений", 1, true) then
			return "support_all"
		end
		return "hero_ability"
	end

	local function handle_index(h)
		if type(h) == "userdata" or type(h) == "table" then
			local ok, id = pcall(Entity.GetIndex, h)
			if ok and id and id > 0 then return id end
		elseif type(h) == "number" and h > 0 and h ~= 16777215 and h ~= 4294967295 then
			local id = h & 0x3fff
			if id > 0 then return id end
		end
	end

	local function resolve_handle(h, id)
		if type(h) == "userdata" or type(h) == "table" then return h end
		if id and Entity.Get then
			local ok, ent = pcall(Entity.Get, id)
			if ok and ent then return ent end
		end
	end

	local function vector(v, limit)
		if type(v) ~= "table" then return tonumber(v) end
		local offset = v[0] ~= nil and 0 or 1
		local n = 0
		for k in pairs(v) do
			if type(k) ~= "number" or k % 1 ~= 0 or k < offset or k >= limit + offset then return nil end
			n = math.max(n, k - offset + 1)
		end
		return n, offset
	end

	local function read_item(mgr, ii, by_item, slotted, counts, ids, row)
		local key = string.format("m_vecItemState.%04d", ii)
		local base = key .. ".m_vecSocketState"
		local h, sockets
		if row then h, sockets = row.m_hItem, row.m_vecSocketState
		else h, sockets = Entity.GetField(mgr, key .. ".m_hItem"), Entity.GetField(mgr, base) end
		local item = handle_index(h)
		local n, offset = vector(sockets, 7)
		if not n or n % 1 ~= 0 or n < 0 or n > 7 then return end
		local complete = true
		for j = 0, n - 1 do
			local handle
			if offset then
				local socket = sockets[j + offset]
				handle = socket and socket.m_hAffix
			else
				handle = Entity.GetField(mgr, string.format("%s.%04d.m_hAffix", base, j))
			end
			local id = handle_index(handle)
			if not id and handle ~= 0 and handle ~= -1 and handle ~= 16777215 and handle ~= 4294967295 then complete = false end
			if id then
				slotted[id] = true
				if item then
					ids[item] = ids[item] or {}
					ids[item][j] = id
					by_item[item] = by_item[item] or {}
					by_item[item][j] = ""
					local ent = resolve_handle(handle, id)
					if ent then
						local ok, name = pcall(Ability.GetName, ent)
						if ok and type(name) == "string" then by_item[item][j] = name end
					end
				end
			end
		end
		if item and complete then counts[item] = n end
	end

	function M.read_affix_manager(gm_ent)
		local by_item, slotted, counts, ids = {}, {}, {}, {}
		if gm_ent and Entity and Entity.GetField and Entities and Entities.Contains and Entities.Contains(gm_ent) then
			pcall(function()
				local h = Entity.GetField(gm_ent, "m_hAffixManager")
				local mgr = resolve_handle(h, handle_index(h))
				if not mgr then
					local sig = type(h) .. " " .. tostring(h)
					if B.affix_mgr_sig ~= sig then
						B.affix_mgr_sig = sig
						Log.Write("[Build] Affix manager unavailable: " .. sig)
					end
					return
				end
				local rows = type(mgr) == "table" and mgr.m_vecItemState or Entity.GetField(mgr, "m_vecItemState")
				if not B.affix_rows_logged then
					B.affix_rows_logged = true
					Log.Write("[Build] Affix manager item state type: " .. type(rows))
				end
				local n, offset = vector(rows, 256)
				for i = 0, math.min(n or 0, 256) - 1 do
					pcall(read_item, mgr, i, by_item, slotted, counts, ids, offset and rows[i + offset])
				end
			end)
		end
		return by_item, slotted, counts, ids
	end

	function B.game_mode()
		if not (B._gm and Entities.Contains(B._gm)) then B.current_round() end
		return (B._gm and Entities.Contains(B._gm)) and B._gm or nil
	end

	local function is_active_item(name, item_data, kind)
		if not name or name == "" then return false end
		if name == "item_treads_of_ermacor" then return kind == "active_bonus" end
		if PASSIVE_ONLY_ITEMS[name] or name == "item_armlet"
			or name == "item_dc_armlet" or name == "item_dc_radiance" then return false end
		if ACTIVE_CHARGE_SCORE[name] or ACTIVE_BONUS_SCORE[name] then return true end
		local d = item_data and item_data[name]
		return d ~= nil and d.act == true
	end

	local function active_host(name, item, data, kind)
		if not is_active_item(name, data, kind) then return false end
		if item and Ability.IsPassive then
			local ok, passive = pcall(Ability.IsPassive, item)
			if ok and passive then return false end
		end
		if item and Ability.GetBehavior then
			local ok, flags = pcall(Ability.GetBehavior, item, true)
			if ok and type(flags) == "number" and flags > 0 and ((flags & 512) ~= 0 or ((flags & 2) ~= 0 and (flags & 28) == 0)) then return false end
		end
		return true
	end
	M.active_host = active_host

	local function sabre_space(name, cell, affs)
		if name ~= "item_echo_sabre" or not B.kunkka_sabre() or (cell.slot or 9) > 5 then return 0 end
		local free = 0
		for _, s in ipairs(cell.sockets or {}) do
			local raw = affs and affs[s.index]
			if s.empty and not raw and not s.affix then
				free = free + 1
			else
				local id = raw or s.ability
				if not id or id == "" or M.classify({ability = id, rarity = s.rarity or 1}, id) == "extra_charge" then return 0 end
			end
		end
		return free
	end

	M.sabre_space = sabre_space

	local function charge_priority(name, charged)
		if name == "item_echo_sabre" then return 180 end
		local rating = ACTIVE_CHARGE_SCORE[name] or 55
		return charged and rating - 64 or rating
	end

	M.charge_priority = charge_priority

	M.STAT_STICK_BONUS = {
		item_dc_trident = 2200, item_skadi = 2000, item_heart = 1950, item_butterfly = 1850, item_greater_crit = 1800,
		item_bloodthorn = 1750, item_satanic = 1700, item_octarine_core = 1700, item_assault = 1650, item_shivas_guard = 1600,
		item_kaya_and_sange = 1550, item_yasha_and_kaya = 1550, item_sange_and_yasha = 1550, item_parasma = 1550,
		item_dc_giants_ring = 1650, item_monkey_king_bar = 1500, item_mjollnir = 1450, item_desolator = 1400,
		item_dc_stygian_desolator = 1750, item_bloodstone = 1450, item_eternal_shroud = 1350, item_ultimate_scepter = 1200,
		item_manta = 1300, item_berserkers_sabatons = 1350, item_slippers_of_the_abyss = 1350, item_treads_of_ermacor = 1300,
		item_boots = -1400, item_blink = -1400, item_refresher = -1400, item_glimmer_cape = -1400, item_force_staff = -1400,
	}

	M.CRIT_HOST = {item_greater_crit = true, item_lesser_crit = true}

	function M.socket_host(name) return B.socket_host(name) end

	function M.charge_grid(hero, counts, by_item, ids, panorama)
		local view = {cells = {}}
		if not hero then return view end
		local shown = {}
		for _, cell in ipairs(panorama and panorama.cells or {}) do
			if cell.slot then shown[cell.slot] = cell.sockets end
		end
		for slot = 0, 5 do
			local item = NPC.GetItemByIndex(hero, slot)
			local idx = item and Entity.GetIndex(item)
			local n = idx and counts and counts[idx]
			if idx and M.socket_host(Ability.GetName(item)) and ((n and n > 0) or (not n and shown[slot])) then
				local visible = {}
				for _, socket in ipairs(shown[slot] or {}) do
					if socket.index then visible[socket.index] = socket end
				end
				local sockets = {}
				for i = 0, n and math.min(6, n - 1) or 6 do
					local ui_s = visible[i]
					if n or ui_s then
						local raw = by_item and by_item[idx] and by_item[idx][i]
						local id = ids and ids[idx] and ids[idx][i]
						local empty = not raw and not id and (not ui_s or ui_s.empty == true)
						sockets[#sockets + 1] = {index = i, empty = empty, ability = (raw ~= "" and raw) or (ui_s and ui_s.ability),
							rarity = ui_s and ui_s.rarity, affix = id}
					end
				end
				if #sockets > 0 then view.cells[#view.cells + 1] = {slot = slot, sockets = sockets, item_idx = idx} end
			end
		end
		return view
	end

	function M.free_sockets(hero, view, counts, by_item, ids, item_data)
		if not hero then return 0, 0, false, 0, 0, 0 end
		view = M.charge_grid(hero, counts, by_item, ids, view)
		local empty, active, known, amplifier, sabre, ermacor = 0, 0, true, 0, 0, 0
		for slot = 0, 5 do
			local it = NPC.GetItemByIndex(hero, slot)
			if it and M.socket_host(Ability.GetName(it)) and not (counts and counts[Entity.GetIndex(it)] ~= nil) then known = false; break end
		end
		for _, cell in ipairs(view.cells or {}) do
			local slot = cell.slot
			local it = slot and slot >= 0 and slot <= 5 and NPC.GetItemByIndex(hero, slot)
			if it and M.socket_host(Ability.GetName(it)) then
				local name = Ability.GetName(it)
				local valid = active_host(name, it, item_data)
				local selected = name == "item_treads_of_ermacor" and active_host(name, it, item_data, "active_bonus")
				if sabre_space(name, cell, by_item and by_item[Entity.GetIndex(it)]) > 0 then sabre = 1 end
				for _, sock in ipairs(cell.sockets or {}) do
					if sock.empty then
						empty = empty + 1
						if valid then active = active + 1 elseif selected then ermacor = ermacor + 1 end
						if #cell.sockets > 1 then amplifier = amplifier + 1 end
					end
				end
			end
		end
		return empty, active, known, amplifier, sabre, ermacor
	end

	local function socket_kind(sock, raw_aff)
		if raw_aff and raw_aff ~= "" then
			return M.classify({rarity = sock.rarity or 1, ability = sock.ability or ""}, raw_aff)
		end
		return M.classify({rarity = sock.rarity or 1, ability = sock.ability or ""}, nil)
	end
	M.socket_kind = socket_kind

	function M.board_summary(hero, view, ctx)
		local out = {
			empty_eq = 0, filled_eq = 0, has_curse = false, weak_count = 0, god_count = 0,
			best_dup_item = nil, best_dup_score = 0, best_fill_item = nil, best_fill_score = 0,
			best_tune_item = nil, best_tune_score = 0, best_active_item = nil, best_active_score = 0,
			best_amp_item_worth = 0, best_amp_item_sockets = 0,
		}
		if not (hero and view and view.cells) then return out end
		local by_item = ctx.affix_by_item or {}
		local keep_fn, eval_worth = ctx.keep_score, ctx.eval_worth
		local prof, v, state = ctx.prof, ctx.v, ctx.state
		for _, cell in ipairs(view.cells) do
			if (cell.slot or 9) <= 5 then
				local item = NPC.GetItemByIndex(hero, cell.slot)
				local iname = item and Ability.GetName(item) or nil
				if item and M.socket_host(iname) then
					local iidx = Entity.GetIndex(item)
					local cell_affs = by_item[iidx]
					local keep = keep_fn and keep_fn(iname, prof, v, nil) or 1000
					local socks = cell.sockets or {}
					local ns = #socks
					local emp, fil, charged, amped = 0, 0, false, false
					local item_aug_w, item_god, item_weak, item_curse = 0, 0, 0, false
					local unresolved = false
					for _, sk in ipairs(socks) do
						if sk.empty and not (cell_affs and cell_affs[sk.index]) then
							emp = emp + 1
						else
							fil = fil + 1
							local raw_a = cell_affs and cell_affs[sk.index] or nil
							if raw_a == "" or (sk.affix and not sk.ability) then unresolved = true end
							local sk_kind = socket_kind(sk, raw_a)
							if sk_kind == "extra_charge" then charged = true end
							if sk_kind == "support_all" then amped = true end
							local rar = sk.rarity or 1
							if sk_kind == "curse" or rar < 0 then
								item_curse = true
								out.has_curse = true
								item_weak = item_weak + 2
							else
								local aw, is_main, is_top = 400, false, false
								if eval_worth then
									aw, is_main, is_top = eval_worth({ability = sk.ability or (raw_a or ""), rarity = rar, lines = {}}, iname, prof, v, state)
								end
								aw = aw or 400
								item_aug_w = item_aug_w + math.max(0, aw)
								if rar >= 5 or is_top or sk_kind == "extra_charge" or sk_kind == "support_all" then
									item_god = item_god + 1
									out.god_count = out.god_count + 1
								elseif rar <= 2 and not is_main and aw < 550 then
									item_weak = item_weak + 1
									out.weak_count = out.weak_count + 1
								end
							end
						end
					end
					out.empty_eq = out.empty_eq + emp
					out.filled_eq = out.filled_eq + fil
					local copy_value = fil > 0 and item_aug_w / fil or 0
					if not unresolved and copy_value > out.best_dup_score then
						out.best_dup_score = copy_value
						out.best_dup_item = iname
					end
					if emp > 0 then
						local fill_sc = emp * 1800 + keep * 0.45
						if fill_sc > out.best_fill_score then
							out.best_fill_score = fill_sc
							out.best_fill_item = iname
						end
					end
					if not unresolved and (item_curse or item_weak >= 1) and item_god == 0 and fil > 0 then
						local tune_sc = (item_curse and 5000 or 0) + item_weak * 900 - item_aug_w * 0.25
						if tune_sc > out.best_tune_score then
							out.best_tune_score = tune_sc
							out.best_tune_item = iname
						end
					end
					if emp > 0 and (active_host(iname, item, ctx.item_data) or sabre_space(iname, cell, cell_affs) > 0) then
						local acs = charge_priority(iname, charged)
						if acs > out.best_active_score then
							out.best_active_score = acs
							out.best_active_item = iname
						end
					end
					if ns >= 2 and emp > 0 and not amped and M.CRIT_HOST[iname] then out.crit_open = true end
					if ns >= 2 and emp > 0 and item_aug_w > out.best_amp_item_worth then
						out.best_amp_item_worth = item_aug_w
						out.best_amp_item_sockets = ns
					end
				end
			end
		end
		return out
	end

	function M.best_dialog_stat(v, npc_kind, allowed_keys)
		local opts = v and v.dialogs and v.dialogs[npc_kind]
		if not opts then return nil end
		local best_k, best_sc = nil, -math.huge
		local base_wr = (v.data and v.data.wr) or 0.5
		for _, k in ipairs(allowed_keys) do
			local o = opts[k]
			if o and (o.picked or 0) >= 20 and type(o.wr) == "number" then
				local adj_wr = base_wr + (o.wr - base_wr) * (o.picked / (o.picked + 25))
				if adj_wr > best_sc then
					best_sc = adj_wr
					best_k = k
				end
			end
		end
		return best_k
	end

	function M.npc_decision(short_npc, hero, hkey, diff, caster, board, v)
		local hk = (hkey or ""):lower()
		local ranged = hero and NPC.IsRanged(hero) or false
		if short_npc == "doozy" then
			local loaded_stack = board and board.best_amp_item_sockets >= 3 and board.best_amp_item_worth >= 2200
			if board and board.crit_open and board.best_active_item ~= "item_echo_sabre" then return "doozy_universal_amplifier", nil, false end
			if board and board.best_active_score >= 82 and (not loaded_stack or board.best_active_item == "item_echo_sabre") then
				return "doozy_item_extra_charge", nil, false
			end
			local stat_k = M.best_dialog_stat(v, "Doozy", {"item_extra_charge", "universal_amplifier"})
			if stat_k == "item_extra_charge" and board and board.best_active_score >= 70 then
				return "doozy_item_extra_charge", nil, false
			end
			return "doozy_universal_amplifier", nil, false
		end
		if short_npc == "ditto" then return "ditto_duplicate", board and board.best_dup_item or nil, false end
		if short_npc == "augment_smith" then return "augment_smith_fill", board and board.best_fill_item or nil, false end
		if short_npc == "augment_tuner" then
			if board and board.best_tune_item then return "augment_tuner_reroll", board.best_tune_item, false end
			if board and (board.has_curse or (board.weak_count >= 2 and board.god_count == 0)) then
				return "augment_tuner_reroll", nil, false
			end
			return nil, nil, true
		end
		if short_npc == "scroll_dealer" then
			if board and board.has_curse then return "scroll_dealer_cleanse", nil, false end
			return "scroll_dealer_random_affix", nil, false
		end
		if short_npc == "tonko" then
			local stat_k = M.best_dialog_stat(v, "Tonko", {"aoe_bonus", "cooldown_reduction", "gold"})
			if stat_k then return "tonko_" .. stat_k, nil, false end
			if TONKO_AOE_HEROES[hk] then return "tonko_aoe_bonus", nil, false end
			if TONKO_CDR_HEROES[hk] then return "tonko_cooldown_reduction", nil, false end
			if caster then return "tonko_aoe_bonus", nil, false end
			return "tonko_gold", nil, false
		end
		if short_npc == "zappy" then
			local stat_k = M.best_dialog_stat(v, "Zappy", {"spell_amp", "magic_resistance", "gold"})
			if stat_k and (diff < 4 or stat_k ~= "gold") then return "zappy_" .. stat_k, nil, false end
			if ZAPPY_SPELL_HEROES[hk] then return "zappy_spell_amp", nil, false end
			if diff >= 3 or not caster then return "zappy_magic_resistance", nil, false end
			return "zappy_spell_amp", nil, false
		end
		if short_npc == "tubby" then
			if ranged then return "tubby_gold", nil, false end
			if TUBBY_TANK_HEROES[hk] then return "tubby_grow", nil, false end
			local stat_k = M.best_dialog_stat(v, "Tubby", {"grow", "gold"})
			if stat_k then return "tubby_" .. stat_k, nil, false end
			return "tubby_gold", nil, false
		end
		if short_npc == "bashy" then return "bashy_gold", nil, false end
		if short_npc == "splashy" then return "splashy_gold", nil, false end
		return nil, nil, false
	end
end
