function side.find_ability_matching(hero, pats)
	for i = 0, 23 do
		local ab = NPC.GetAbilityByIndex(hero, i)
		if ab and not Ability.IsHidden(ab) and Ability.IsActivated(ab) then
			local an = (Ability.GetName(ab) or ""):lower()
			for _, pat in ipairs(pats) do
				if an:find(pat, 1, true) then return ab, an end
			end
		end
	end
	return nil, nil
end


local function scan_field(hero)
	local t = now()
	if not ui.debug:Get() or t < side.next_scan then return end
	side.next_scan = t + 6
	local pos = Entity.GetAbsOrigin(hero)
	local seen = {}
	for _, npc in ipairs(fight.world()) do
		if npc ~= hero and (Entity.GetAbsOrigin(npc) - pos):Length2D() < 2500 then
			local key = NPC.GetUnitName(npc) .. "/" .. first_modifier(npc)
			seen[key] = (seen[key] or 0) + 1
		end
	end
	local parts = {}
	for key, n in pairs(seen) do parts[#parts + 1] = n .. "x " .. key end
	table.sort(parts)
	log("field", run.encounter, table.concat(parts, ", "))
	local spells = {}
	for i = 0, 23 do
		local ab = NPC.GetAbilityByIndex(hero, i)
		if ab and not Ability.IsHidden(ab) then spells[#spells + 1] = Ability.GetName(ab) end
	end
	log("spells", table.concat(spells, ","))
end




local rope = {logic = nil, surveyed = false, ready_logged = false, start_seen = nil, curtain_open = nil, on_since = nil, was_ready = nil, ready_pos = nil, ready_last_t = nil, enter_since = nil, prev_scan_pos = nil, open_logged = nil, exit_seen = nil, axis = nil, daggers = {}, last_pos = nil, still_since = nil, logged = {}}
local ROPE_WALKING = "modifier_dark_carnival_walking_tight_rope"
local ROPE_READY = "modifier_dark_carnival_tight_rope_ready"


local rope_pad_offset

local sready = {enc = "", started = 0, cur = nil, arrived = nil, clicked = false, tried = {}, still = {}, logged = false}
side.sready = sready

function sready.reset(enc)
	sready.enc = enc or ""
	sready.started = now()
	sready.cur = nil
	sready.arrived = nil
	sready.hold_sent = nil
	sready.clicked = false
	sready.tried = {}
	sready.bad_wall = {}
	sready.cooldown = {}
	sready.still = {}
	sready.logged = false
	sready.ref_pos = nil
	sready.holdout_bad = {}
	sready.holdout_cur = nil
	sready.holdout_overlap_since = nil
	sready.holdout_entered_at = nil
end
run.sready_reset = sready.reset

function sready.plate_fresh(unit, old_r)
	if not NPC.HasModifier(unit, PLATE) then return false end
	local upos = Entity.GetAbsOrigin(unit)
	if not upos then return false end
	if plates.is_old_point(upos, old_r) then return false end
	if run.stage_start_pos and (upos - run.stage_start_pos):Length2D() < 180
		and (now() - (run.stage_start_at or 0)) < 2.0 then
		return false
	end
	return true
end

function sready.has_ready_mod(unit, opts)
	if not (unit and Entity.IsAlive(unit)) then return false end
	if opts and opts.rope then
		if NPC.HasModifier(unit, ROPE_READY) or NPC.HasModifier(unit, ROPE_WALKING) then return true end
		if rope.curtain_open then return false end
		if NPC.HasModifier(unit, PLATE) then
			local upos = Entity.GetAbsOrigin(unit)
			if not upos then return false end
			if plates.is_old_point(upos, 560) then return false end
			if run.stage_start_pos and (upos - run.stage_start_pos):Length2D() < 560 then
				return false
			end
			return true
		end
		return false
	end
	if opts and opts.mystery then
		return sready.plate_fresh(unit, 430)
	end
	if opts and opts.cannon then
		local spell_c = NPC.GetAbility(unit, "dark_carnival_hero_cannonball_fire")
		if spell_c and not Ability.IsHidden(spell_c) and Ability.IsActivated(spell_c) then return true end
		for _, m in ipairs(NPC.GetModifiers(unit) or {}) do
			local mn = (Modifier.GetName(m) or ""):lower()
			if (mn:find("cannonball", 1, true) or mn:find("in_cannon", 1, true))
				and not mn:find("cooldown", 1, true) then
				return true
			end
		end
		if side.cannon_open then return false end
		local upos = Entity.GetAbsOrigin(unit)
		local stale_tp = run.stage_start_pos and upos and (upos - run.stage_start_pos):Length2D() < 260
			and (now() - (run.stage_start_at or 0)) < 2.5
		if stale_tp then return false end
	end
	if opts and opts.globe then
		if NPC.HasModifier(unit, "modifier_dark_carnival_rolling_globe_on_ball") then
			return true
		end
		local dash_ab = NPC.GetAbility(unit, "dark_carnival_rolling_globe_mad_dash")
		if dash_ab and not Ability.IsHidden(dash_ab) and Ability.IsActivated(dash_ab) then
			return true
		end
		local upos_g = Entity.GetAbsOrigin(unit)
		if upos_g then
			for _, ball in ipairs(plates.get_globe_balls()) do
				if Entities.Contains(ball) then
					local bo = Entity.GetAbsOrigin(ball)
					if bo and (upos_g - bo):Length2D() < 120 and ((upos_g.z or 0) - (bo.z or 0)) >= 70 then
						return true
					end
				end
			end
		end
		for _, m in ipairs(NPC.GetModifiers(unit) or {}) do
			local mn = (Modifier.GetName(m) or ""):lower()
			if mn ~= "" and not mn:find("cooldown", 1, true) and not mn:find("ready", 1, true)
				and not mn:find("souvenir", 1, true) and not mn:find("affix", 1, true)
				and not mn:find("relic", 1, true) and not mn:find("ambient", 1, true)
				and not mn:find("watcher", 1, true) and not mn:find("reward", 1, true)
				and not mn:find("complete", 1, true) and not mn:find("finished", 1, true)
				and not mn:find("snowball", 1, true) and not mn:find("gyroshell", 1, true)
				and not mn:find("rolling_thunder", 1, true) then
				if mn:find("globe", 1, true) or mn:find("rolling", 1, true)
					or mn:find("balance", 1, true) or mn:find("mount", 1, true) or mn:find("vehicle", 1, true) then
					return true
				end
			end
		end
		if side.globe and (side.globe.open or side.globe.mounted_ever) then return false end
		return sready.plate_fresh(unit, 240)
	end
	if opts and opts.brawl then
		if run.brawl_done or side.brawl_done or (run.brawl_state and (run.brawl_state.started or run.brawl_state.done)) then
			return false
		end
		return sready.plate_fresh(unit, 240)
	end
	if not run.in_airlock and not backstage_open() and not (opts and opts.rope) then
		local upos = Entity.GetAbsOrigin(unit)
		if upos then
			if plates.is_old_point(upos, 520) then return false end
			if plates.start_is_old() and run.stage_start_pos and (upos - run.stage_start_pos):Length2D() < 560 then
				return false
			end
			if run.stage_teleported and run.stage_start_pos and (upos - run.stage_start_pos):Length2D() < 260
				and (now() - (run.stage_start_at or 0)) < 2.5 then
				return false
			end
		end
	end
	if NPC.HasModifier(unit, PLATE) or NPC.HasModifier(unit, ROPE_READY) then return true end
	for _, m in ipairs(NPC.GetModifiers(unit) or {}) do
		local mn = (Modifier.GetName(m) or ""):lower()
		if mn ~= "" and not mn:find("unready", 1, true) and not mn:find("not_ready", 1, true)
			and not mn:find("already", 1, true) and not mn:find("cooldown", 1, true) then
			if mn:find("pressure_plate", 1, true) or mn:find("tight_rope_ready", 1, true)
				or mn:find("ready_pad", 1, true) or mn:find("start_pad", 1, true)
				or mn:find("on_button", 1, true) or mn:find("on_plate", 1, true)
				or mn:find("button_stand", 1, true) or mn:find("plate_stand", 1, true)
				or (mn:find("dark_carnival", 1, true) and (mn:find("ready", 1, true) or mn:find("stand", 1, true))) then
				return true
			end
		end
	end
	return false
end

function sready.was_tried(pt, radius)
	local r = radius or 95
	local t = now()
	for _, tp in ipairs(sready.tried) do
		if (tp - pt):Length2D() < r then return true end
	end
	local keep, hit = {}, false
	for _, cd in ipairs(sready.cooldown or {}) do
		if t < cd.until_t then
			keep[#keep + 1] = cd
			if (cd.pos - pt):Length2D() < (cd.r or r) then hit = true end
		end
	end
	sready.cooldown = keep
	return hit
end

function sready.mark_cooldown(pt, ttl, rad)
	sready.cooldown = sready.cooldown or {}
	sready.cooldown[#sready.cooldown + 1] = {pos = Vector(pt.x, pt.y, pt.z), until_t = now() + (ttl or 6.0), r = rad}
end

function sready.occupied(others, pt, radius)
	local r = radius or 118
	for _, o in ipairs(others) do
		if (o.pos - pt):Length2D() < r then return true end
	end
	return false
end

function sready.is_button_unit(name)
	if not name or name == "" then return false end
	if name:find("shopkeeper", 1, true) or name:find("shrine", 1, true) or name:find("thinker", 1, true) then return false end
	return name == "npc_dota_dark_carnival_press_button"
		or name:find("press_button", 1, true) ~= nil
		or name:find("pressure_plate", 1, true) ~= nil
		or name:find("start_pad", 1, true) ~= nil
		or name:find("ready_pad", 1, true) ~= nil
		or name:find("start_button", 1, true) ~= nil
		or name:find("ready_button", 1, true) ~= nil
		or name:find("trigger_pad", 1, true) ~= nil
		or name:find("pedestal", 1, true) ~= nil
		or name:find("lever", 1, true) ~= nil
		or (name:find("dark_carnival", 1, true) ~= nil and (name:find("button", 1, true) ~= nil or name:find("plate", 1, true) ~= nil))
end

function sready.update_peers(hero, t, opts)
	local peers, ready_peers, still_peers = {}, {}, {}
	for _, u in ipairs(fight.world()) do
		if u ~= hero and Entity.IsAlive(u) and NPC.IsHero(u) and not NPC.IsIllusion(u) then
			local idx = Entity.GetIndex(u)
			local p = Entity.GetAbsOrigin(u)
			local is_r = sready.has_ready_mod(u, opts)
			local st = sready.still[idx]
			if not st or (st.pos - p):Length2D() > 35 then
				sready.still[idx] = {pos = p, since = t}
				st = sready.still[idx]
			end
			local info = {unit = u, pos = p, ready = is_r, still_s = t - st.since}
			peers[#peers + 1] = info
			if is_r then ready_peers[#ready_peers + 1] = info end
			if info.still_s >= 2.2 then still_peers[#still_peers + 1] = info end
		end
	end
	return peers, ready_peers, still_peers
end

function sready.is_bad_wall(pt, t)
	if not (sready.bad_wall and pt) then return false end
	local now_t = t or now()
	for _, bw in ipairs(sready.bad_wall) do
		if now_t < bw.until_t and (bw.pos - pt):Length2D() < 115 then return true end
	end
	return false
end

function sready.push_pt(out, pt, prio, npc, click, min_sep, pad_ok)
	if not pt then return end
	if not GridNav.IsTraversable(pt) then
		if pad_ok or sready.rope_mode then
			if not spot.snap_walkable(pt, 150) then return end
		else
			return
		end
	end
	local vis = plates.point_visible(pt) ~= false
	local near_room = sready.brawl_mode or sready.globe_mode
	local old_r = sready.globe_mode and 620
		or (sready.rope_mode and (vis and 560 or 820)
		or (sready.mystery_mode and (vis and 430 or 480)
		or (near_room and (vis and 240 or 750)
		or (sready.exclude_start and (vis and 560 or 900) or (vis and 420 or 820)))))
	if plates.is_old_point(pt, old_r) then return false end
	if sready.exclude_start and run.stage_start_pos then
		local start_ban = (sready.mystery_mode and 200) or (sready.rope_mode and 560) or ((near_room and vis) and 160 or 560)
		if (pt - run.stage_start_pos):Length2D() < start_ban then return false end
	end
	local rpos = sready.ref_pos
	if rpos then
		local max_dz = sready.max_dz or 520
		if math.abs((pt.z or rpos.z) - rpos.z) > max_dz then return false end
		local d = (pt - rpos):Length2D()
		if d > 130 then
			local ok_p, plen = plates.near_path_ok(rpos, pt, 105)
			if not ok_p then return false end
			local max_plen = vis and (d * 4.5 + 1600) or (d * 3.0 + 900)
			if plen > max_plen then return false end
		end
		if not vis then
			local is_mbox_btn = sready.mystery_mode and prio <= 0.90
			if not is_mbox_btn and run.stage_start_pos and (pt - run.stage_start_pos):Length2D() < 680 then return false end
			prio = prio + (sready.mystery_mode and prio <= 0.60 and 0.05 or is_mbox_btn and 0.3 or 6.5)
		end
	end
	if sready.is_bad_wall(pt) then return false end
	if sready.was_tried(pt, min_sep or 90) then return false end
	for _, c in ipairs(out) do
		if (c.pos - pt):Length2D() < (min_sep or 75) then return false end
	end
	out[#out + 1] = {pos = pt, prio = prio, npc = npc, click = click == true, vis = vis, pad = pad_ok == true or nil}
	return true
end

