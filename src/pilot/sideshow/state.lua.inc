local side = {
	next_scan = 0,
	hazards = {},
	rewards = {},
	pads = {},
	projs = {},
	seen_fx = {},
	pick_ents = {},
	prop_ents = {},
	globe = {enc = nil, center = nil, min_x = 0, max_x = 0, min_y = 0, max_y = 0, safe_r = 680, grid_ok = true, mounted_cal = false, prev_pos = nil, prev_t = 0, vel_x = 0, vel_y = 0, wind_x = 0, wind_y = 0, cmd_dx = 0, cmd_dy = 0, cmd_t = 0, logged = false, mount_flip = 0, fx_spots = {}, room_o = nil, explore_pt = nil, explored = {}, mount_try = 0, mount_step_t = 0},
}

function side.reset_fx()
	if side.release_globe then side.release_globe() end
	side.hazards, side.rewards, side.pads, side.projs, side.seen_fx = {}, {}, {}, {}, {}
	side.pick_ents, side.prop_ents, side.next_ent_scan = {}, {}, 0
	side.cannon_ready_since, side.rope_still_since, side.rope_last_pos, side.mbox_ready_since = nil, nil, nil, nil
	side.cannon_open, side.cannon_mounted, side.cannon_done, side.globe_done, side.uni_done, side.rope_done, side.brawl_done = false, false, false, false, false, false, false
	side.cannon_was_ready, side.cannon_ready_pos, side.cannon_ready_last_t, side.cannon_prev_pos = false, nil, nil, nil
	side.cannon_click_t, side.cannon_try, side.cannon_tgt, side.cannon_bad, side.cannon_mount_id, side.cannon_mount_since, side.cannon_diag_logged, side.cannon_ent_refresh = 0, 0, nil, {}, nil, nil, false, nil
	side.uni_open, side.uni_was_ready, side.uni_ready_pos, side.uni_ready_last_t, side.uni_prev_pos = false, false, nil, nil, nil
	side.uni_bad, side.uni_tgt, side.uni_mount_id, side.uni_mount_since, side.uni_mount_flip = {}, nil, nil, nil, 0
	side.post_loot_since, side.uni_exit_open_t, side.uni_exit_pos, side.uni_exit_still_t = nil, nil, nil, nil
	side.live_enc = nil
	side.mbox_tries, side.mbox_bad, side.mbox_pos, side.mbox_last_move, side.mbox_saw_move = nil, nil, nil, nil, nil
	side.mbox_started, side.mbox_saw_boxes, side.mbox_done, side.mbox_wait, side.mbox_mode, side.mbox_saw_spell, side.mbox_spell_has_charges = false, false, false, nil, nil, false, false
	run.rope_fresh = true
	run.had_crystal_at, run.crystal_yield_until, run.crystal_click_t = nil, nil, nil
	run.mbox_picking = false
	side.globe = {enc = nil, center = nil, min_x = 0, max_x = 0, min_y = 0, max_y = 0, safe_r = 680, grid_ok = true, mounted_cal = false, prev_pos = nil, prev_t = 0, vel_x = 0, vel_y = 0, wind_x = 0, wind_y = 0, cmd_dx = 0, cmd_dy = 0, cmd_t = 0, logged = false, mount_flip = 0, open = false, mounted_ever = false, was_ready = false, ready_pos = nil, ready_last_t = nil, prev_scan_pos = nil, bad_mounts = {}, tgt = nil, mount_id = nil, mount_since = nil, fx_spots = {}, room_o = nil, explore_pt = nil, explored = {}, mount_try = 0, mount_step_t = 0}
end
run.side_reset = side.reset_fx
run.mbox_on_notif = function(nt)
	side.mbox_started = true
	if nt == 18 then
		side.mbox_done = false
		side.mbox_wait, side.mbox_tries, side.mbox_bad = nil, nil, nil
	elseif nt == 7 then
		side.mbox_done = false
		side.mbox_wait = nil
	end
end

local function side_resolve_ent(ent, id)
	if ent and Entity.IsEntity and Entities.Contains(ent) and Entity.IsEntity(ent) then
		return ent
	end
	if type(id) == "number" and math.floor(id) == id and id >= 0 and id < 32768 and Entity.Get then
		local ok, e = pcall(Entity.Get, id)
		if ok and e and Entities.Contains(e) and Entity.IsEntity(e) and Entity.GetIndex(e) == id then
			return e
		end
	end
	return nil
end

local function side_ent_pos(entry)
	if not entry then return nil end
	local e = side_resolve_ent(entry.entity, entry.ent_id)
	if e and not Entity.IsDormant(e) then
		entry.entity = e
		local ok, o = pcall(Entity.GetAbsOrigin, e)
		if ok and o and (o.x ~= 0 or o.y ~= 0) and o:Length() < math.huge then
			return o
		end
	end
	if entry.land_pos then return entry.land_pos end
	return entry.pos
end

local function side_is_globe_drop_fx(nm)
	return nm:find("rolling_globe_drop", 1, true) ~= nil
		or nm:find("globe_drop", 1, true) ~= nil
		or nm:find("globe_prize", 1, true) ~= nil
		or nm:find("globe_reward", 1, true) ~= nil
		or nm:find("globe_pickup", 1, true) ~= nil
end

local function side_is_reward_fx(nm)
	if side_is_globe_drop_fx(nm) then return true end
	return nm:find("coin", 1, true) ~= nil or nm:find("tome", 1, true) ~= nil
		or nm:find("life_pickup", 1, true) ~= nil or nm:find("gold_pickup", 1, true) ~= nil
		or nm:find("gold_bag", 1, true) ~= nil or nm:find("bag_of_gold", 1, true) ~= nil
		or nm:find("xp_pickup", 1, true) ~= nil or nm:find("attribute_tome", 1, true) ~= nil
		or nm:find("jackpot", 1, true) ~= nil or nm:find("prize", 1, true) ~= nil
		or nm:find("reward", 1, true) ~= nil or nm:find("treasure", 1, true) ~= nil
		or nm:find("loot_drop", 1, true) ~= nil or nm:find("bonus_drop", 1, true) ~= nil
		or nm:find("star_pickup", 1, true) ~= nil or nm:find("candy", 1, true) ~= nil
		or (nm:find("pickup", 1, true) ~= nil and not nm:find("bomb", 1, true) and not nm:find("hazard", 1, true))
end

local function side_decode_globe_cp2(v)
	if not v then return 50, nil, false end
	local x, y = v.x, v.y
	if math.abs(x - 3) < 0.08 then return 180, "life", false end
	if math.abs(x - 2) < 0.08 then return 135, "tome+3", false end
	if math.abs(x) < 0.08 and y >= 1.2 then return 120, "gold500", false end
	if math.abs(x) < 0.08 and y >= 0.3 then return 72, "gold150", false end
	if math.abs(x - 1) < 0.08 then return 60, "drop_xp", false end
	if x < -0.1 or x > 3.5 then return 0, "unknown_cp2", true end
	return 52, "globe_drop", false
end

function side.on_particle_create(data)
	if not (data and data.index) then return end
	local nm = ((data.fullName or data.name) or ""):lower()
	if nm == "" then return end
	local t = now()
	local enc = run.encounter or ""
	if run.in_airlock or enc:find("^bonus_") then
		if nm:find("pressure_plate", 1, true) or nm:find("start_pad", 1, true) or nm:find("ready_pad", 1, true)
			or nm:find("press_button", 1, true) or (nm:find("dark_carnival", 1, true) and (nm:find("button", 1, true) or nm:find("plate", 1, true) or nm:find("pad", 1, true))) then
			side.pads[data.index] = {pos = data.position or nil, expires = t + 30, name = nm}
			return
		end
	end
	local is_gdrop = side_is_globe_drop_fx(nm)
	if is_gdrop then side.hazards[data.index] = nil end
	if enc == "bonus_player_battle" or enc == "bonus_mystery_box" then return end
	if not enc:find("^bonus_") and not (is_gdrop and not run.in_airlock) then return end
	if ui.debug:Get() and not side.seen_fx[nm] then
		side.seen_fx[nm] = true
		log("bonus fx", enc, nm)
	end
	local ent = side_resolve_ent(data.entity, data.entity_id) or side_resolve_ent(data.entityForModifiers, data.entity_for_modifiers_id)
	local eid = data.entity_id or data.entity_for_modifiers_id
	local init_pos = (data.position and (data.position.x ~= 0 or data.position.y ~= 0)) and Vector(data.position.x, data.position.y, data.position.z) or nil
	if enc:find("rolling_globe", 1, true) and nm:find("calldown_marker", 1, true) then
		side.rewards[data.index] = nil
		side.hazards[data.index] = {pos = init_pos, r = 355, expires = t + 4.9, name = nm, globe_marker = true}
		return
	end
	if side_is_reward_fx(nm) and not nm:find("bomb", 1, true) and not nm:find("hazard", 1, true) and not nm:find("trap", 1, true) then
		local val = nm:find("life", 1, true) and 170
			or (nm:find("tome", 1, true) and 125
			or ((nm:find("gold_bag", 1, true) or nm:find("bag_of_gold", 1, true) or nm:find("jackpot", 1, true)) and 95
			or (is_gdrop and 65 or (nm:find("gold", 1, true) and 60 or 40))))
		side.rewards[data.index] = {
			pos = init_pos, land_pos = nil, val = val,
			expires = t + (is_gdrop and 35 or 18),
			name = nm, entity = ent, ent_id = eid,
			is_globe_drop = is_gdrop, bad = false,
		}
		side.live_enc = enc
		return
	end
	if nm:find("bomb", 1, true) or nm:find("meteor", 1, true) or nm:find("warning", 1, true)
		or nm:find("telegraph", 1, true) or nm:find("target_ground", 1, true) or nm:find("ground_marker", 1, true)
		or nm:find("marker_red", 1, true) or nm:find("danger", 1, true) or nm:find("explosion", 1, true)
		or nm:find("anvil", 1, true) or nm:find("aoe_indicator", 1, true) or nm:find("hazard", 1, true)
		or nm:find("ring_red", 1, true) or nm:find("fire_patch", 1, true) or nm:find("lava", 1, true)
		or nm:find("spike", 1, true) or nm:find("mine", 1, true) or nm:find("saw", 1, true)
		or nm:find("pie_splat", 1, true) or nm:find("banana", 1, true) or nm:find("whoopee", 1, true) then
		if not nm:find("wind", 1, true) and not nm:find("dust", 1, true) and not nm:find("confetti", 1, true)
			and not nm:find("green", 1, true) and not nm:find("arrow", 1, true) and not nm:find("drop", 1, true) then
			side.hazards[data.index] = {pos = init_pos, r = 190, expires = t + 3.2, name = nm, entity = ent, ent_id = eid}
			return
		end
	end
	if (enc:find("globe", 1, true) or enc:find("ball", 1, true)) and side.globe then
		local is_ball_fx = (nm:find("globe", 1, true) or nm:find("carnival_ball", 1, true) or nm:find("player_ball", 1, true)
			or nm:find("arrow", 1, true) or nm:find("interact", 1, true) or nm:find("mount", 1, true)
			or nm:find("ring_green", 1, true) or nm:find("overhead", 1, true) or nm:find("start_marker", 1, true))
			and not nm:find("drop", 1, true) and not nm:find("wind", 1, true) and not nm:find("dust", 1, true)
			and not nm:find("confetti", 1, true) and not nm:find("trail", 1, true) and not nm:find("dash", 1, true)
			and not nm:find("firework", 1, true) and not nm:find("balloon", 1, true) and not nm:find("pie", 1, true)
		if is_ball_fx then
			side.globe.fx_spots = side.globe.fx_spots or {}
			side.globe.fx_spots[data.index] = {pos = init_pos, expires = t + 45, name = nm, entity = ent, ent_id = eid}
		end
	end
end

function side.on_particle_update(data)
	if not (data and data.index and data.position) then return end
	local cp = data.controlPoint
	if cp ~= nil and cp ~= 0 and cp ~= 1 and cp ~= 2 then return end
	local p = data.position
	local h = side.hazards[data.index]
	if h and h.globe_marker then
		if cp == 0 and (p.x ~= 0 or p.y ~= 0 or p.z ~= 0) then
			h.pos = Vector(p.x, p.y, p.z)
		elseif cp == 1 and p.x >= 150 and p.x <= 440 and math.abs(p.y) <= p.x + 2 and math.abs(p.z) <= p.x + 2 then
			h.r = math.max(355, p.x + 80)
		end
		return
	end
	if h then
		if p.x == 0 and p.y == 0 and p.z == 0 then return end
		if cp == 1 and p.x > 60 and p.x < 520 and p.y == 0 and p.z == 0 then
			h.r = math.max(125, math.min(340, p.x))
		elseif cp == 0 or not h.pos then
			h.pos = Vector(p.x, p.y, p.z)
		end
		return
	end
	local rw = side.rewards[data.index]
	if rw then
		if cp == 2 and rw.is_globe_drop then
			local val, lbl, bad = side_decode_globe_cp2(p)
			if (run.encounter or ""):find("rolling_globe", 1, true) then
				local ix = math.floor(p.x + 0.5)
				local kind = math.abs(p.x - ix) <= 0.08 and ({[0] = "gold", "bomb", "tome", "life"})[ix] or nil
				rw.kind = kind
				val, lbl, bad = ({gold = 30, tome = 115, life = 175})[kind] or 0, kind, not kind or kind == "bomb"
			end
			rw.val, rw.bad = val, bad
			if lbl then rw.name = "globe_drop:" .. lbl end
			if ui.debug:Get() and bad and rw.kind ~= "bomb" then
				log("globe drop unknown cp2", string.format("x=%.2f y=%.2f z=%.2f", p.x, p.y, p.z))
			end
			return
		end
		if p.x == 0 and p.y == 0 and p.z == 0 then return end
		if cp == 0 then
			if rw.is_globe_drop then side.sample_drop(rw, p, now()) end
			rw.pos = Vector(p.x, p.y, p.z)
			rw.expires = now() + (rw.is_globe_drop and 35 or 18)
		elseif cp == 1 and rw.is_globe_drop then
			if math.abs(p.x) > 120 or math.abs(p.y) > 120 then
				rw.land_pos = Vector(p.x, p.y, p.z)
			end
		elseif not rw.pos and cp ~= 2 then
			rw.pos = Vector(p.x, p.y, p.z)
		end
		return
	end
	if p.x == 0 and p.y == 0 and p.z == 0 then return end
	local pd = side.pads[data.index]
	if pd and (cp == 0 or not pd.pos) then pd.pos = Vector(p.x, p.y, p.z) end
	local gf = side.globe and side.globe.fx_spots and side.globe.fx_spots[data.index]
	if gf and (cp == 0 or not gf.pos) then
		gf.pos = Vector(p.x, p.y, p.z)
		gf.expires = now() + 45
	end
end

function side.on_particle_update_ent(data)
	if not (data and data.index) then return end
	if data.controlPoint ~= nil and data.controlPoint ~= 0 then return end
	local entry = side.rewards[data.index] or side.hazards[data.index]
		or (side.globe and side.globe.fx_spots and side.globe.fx_spots[data.index])
	if not entry then return end
	local e = side_resolve_ent(data.entity, data.entIdx or data.entity_id)
	if e then
		entry.entity = e
		entry.ent_id = Entity.GetIndex(e)
	elseif data.entIdx or data.entity_id then
		entry.ent_id = data.entIdx or data.entity_id
	end
end

function side.on_entity_destroy(ent)
	if not ent then return end
	for k, v in pairs(side.rewards) do
		if v.entity == ent then side.rewards[k] = nil end
	end
	for k, v in pairs(side.hazards) do
		if v.entity == ent then side.hazards[k] = nil end
	end
	if side.globe and side.globe.fx_spots then
		for k, v in pairs(side.globe.fx_spots) do
			if v.entity == ent then side.globe.fx_spots[k] = nil end
		end
	end
end

function side.on_particle_destroy(data)
	if not (data and data.index) then return end
	local old = side.hazards[data.index]
	if old and old.globe_marker and old.pos then
		old.expires = math.min(old.expires, now() + 0.28)
	else
		side.hazards[data.index] = nil
	end
	local drop = side.rewards[data.index]
	if drop and drop.kind == "bomb" and drop.pos and side.globe and side.globe.center
		and drop.pos.z - side.globe.center.z <= 380 then
		side.hazards[data.index] = {pos = drop.land_pos or drop.pos, r = 355, expires = now() + 0.40, name = "globe_impact"}
	end
	side.rewards[data.index] = nil
	side.pads[data.index] = nil
	if side.globe and side.globe.fx_spots then
		side.globe.fx_spots[data.index] = nil
	end
end

function side.prune_fx(t)
	for k, v in pairs(side.hazards) do if t > v.expires then side.hazards[k] = nil end end
	for k, v in pairs(side.rewards) do if t > v.expires then side.rewards[k] = nil end end
	for k, v in pairs(side.pads) do if t > v.expires then side.pads[k] = nil end end
	for k, v in pairs(side.projs) do if t - v.t > v.life then side.projs[k] = nil end end
	if side.globe and side.globe.fx_spots then
		for k, v in pairs(side.globe.fx_spots) do if t > v.expires then side.globe.fx_spots[k] = nil end end
	end
end

function side.has_unicycle_race_mod(npc, include_extra)
	for _, m in ipairs(NPC.GetModifiers(npc) or {}) do
		local mn = (Modifier.GetName(m) or ""):lower()
		if mn ~= ""
			and not mn:find("item_", 1, true)
			and not mn:find("relic", 1, true)
			and not mn:find("souvenir", 1, true)
			and not mn:find("affix", 1, true)
			and not mn:find("cooldown", 1, true)
			and not mn:find("ready", 1, true)
			and not mn:find("ambient", 1, true)
			and not mn:find("watcher", 1, true)
			and not mn:find("reward", 1, true)
			and not mn:find("complete", 1, true)
			and not mn:find("finished", 1, true)
			and not mn:find("cogliacci", 1, true) then
			if mn:find("unicycle_race", 1, true)
				or mn:find("motorcycle", 1, true)
				or mn:find("motorbike", 1, true) then
				return true
			end
			if include_extra and (mn:find("unicycle", 1, true) or mn:find("chopper", 1, true)
				or mn:find("scooter", 1, true) or mn:find("trike", 1, true)
				or mn:find("kart", 1, true) or mn:find("vehicle", 1, true)
				or mn:find("derby", 1, true)) then
				return true
			end
		end
	end
	return false
end

side.mods_cache = side.mods_cache or {n = 0}
function side.all_mods_str(npc)
	local t = now()
	local key = Entity.GetIndex and Entity.GetIndex(npc) or tostring(npc)
	local cache = side.mods_cache
	local hit = cache[key]
	if hit and hit.e == npc and t < hit.until_t then return hit.s end
	local ok, ms = pcall(NPC.GetModifiers, npc)
	local s = ""
	if ok and ms then
		local out = {}
		for _, m in ipairs(ms) do
			local mn = Modifier.GetName(m)
			if mn and mn ~= "" then
				mn = mn:lower()
				if not (mn:find("relic", 1, true) or mn:find("souvenir", 1, true) or mn:find("affix", 1, true)
					or mn:find("modifier_item_", 1, true)) then
					out[#out + 1] = mn
				end
			end
		end
		s = table.concat(out, " ")
	end
	cache[key] = {s = s, e = npc, until_t = t + 0.30}
	cache.n = (cache.n or 0) + 1
	if cache.n > 420 then side.mods_cache = {n = 0} end
	return s
end

