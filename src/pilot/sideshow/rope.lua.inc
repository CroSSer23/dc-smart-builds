function sready.rope_hold(hero, pos)
	local my = Entity.GetIndex(hero)
	for _, pe in ipairs((plates.ally_info(hero))) do
		if NPC.HasModifier(pe.unit, ROPE_READY) and Entity.GetIndex(pe.unit) < my
			and (pe.pos - pos):Length2D() < 90 and math.abs(pe.pos.z - pos.z) <= 65 then return false end
	end
	return true
end

function sready.rope_bypass(hero, pos, allies, t)
	if sready.has_ready_mod(hero, {rope = true}) then
		rope.block, rope.detour = nil, nil
		return false
	end
	if rope.detour then
		if t < rope.detour.expires and (pos - rope.detour.pt):Length2D() > 36 then return true end
		rope.detour, run.path, run.last_move = nil, nil, nil
	end
	local last = run.last_move
	if t < (rope.detour_after or 0) or not last or last.attack or not last.pos
		or t - ((last.until_t or 0) - 1.5) > 1.6 or (last.pos - pos):Length2D() < 48 then
		rope.block = nil
		return false
	end
	local len = (last.pos - pos):Length2D()
	local dx, dy = (last.pos.x - pos.x) / len, (last.pos.y - pos.y) / len
	local blocker
	for _, a in ipairs(allies) do
		local x, y = a.pos.x - pos.x, a.pos.y - pos.y
		local along = x * dx + y * dy
		if math.abs(a.pos.z - pos.z) <= 65 and along >= -12 and along <= math.min(125, len + 24)
			and math.abs(x * dy - y * dx) < 70 then
			blocker = a
			break
		end
	end
	if not blocker then
		rope.block = nil
		return false
	end
	local b = rope.block
	if not b or b.idx ~= blocker.idx or (pos - b.pos):Length2D() > 28 or (b.goal - last.pos):Length2D() > 100 then
		rope.block = {pos = pos, idx = blocker.idx, since = t, goal = last.pos}
		return false
	end
	if t - b.since < 0.45 then return false end
	rope.block = nil
	local sign = Entity.GetIndex(hero) < blocker.idx and 1 or -1
	for _, offset in ipairs({112 * sign, -112 * sign, 80 * sign, -80 * sign}) do
		local pt = Vector(pos.x - dy * offset - dx * 24, pos.y + dx * offset - dy * 24, pos.z)
		if GridNav.IsTraversable(pt) and plates.clear_line_wide(pos, pt, 16)
			and not sready.spot_status(hero, pos, pt, allies, 78, 100) then
			run.path, run.nav_stick, run.last_move, run.progress = nil, nil, nil, nil
			set_task("sideshow", "balance act: sidestep")
			move_to(pt, false)
			if not run.last_move then return false end
			rope.detour, rope.detour_after = {pt = pt, expires = t + 0.55}, t + 1.1
			log("rope: sidestep around ally", blocker.idx)
			return true
		end
	end
	return false
end

function sready.rope_mount(hero)
	local pos = Entity.GetAbsOrigin(hero)
	local t = now()
	rope.bad_ents = rope.bad_ents or {}
	local allies = sready.mount_allies(hero, {rope = true})
	if (ui.ported_extra == nil or ui.ported_extra:Get()) and sready.rope_bypass(hero, pos, allies, t) then return true end
	local room_o_pre = sready.find_room_origin(hero, "rope")
	local dir = sready.rope_dir(hero, pos, rope.entry_airlock)
	local al = rope.entry_airlock
	local walking_allies, ready_allies, ledge_allies = {}, {}, {}
	for _, a in ipairs(allies) do
		local has_r = NPC.HasModifier(a.unit, ROPE_READY)
		local has_w = NPC.HasModifier(a.unit, ROPE_WALKING)
		if has_r then
			ready_allies[#ready_allies + 1] = a
		end
		if has_w then
			walking_allies[#walking_allies + 1] = a
		end
		if not has_r and not has_w and a.pos and (a.pos - pos):Length2D() < 2200
			and (not (rope.dir_confirmed and al) or ((a.pos.x - al.x) * dir >= 450 and math.abs(a.pos.y - al.y) <= 420))
			and GridNav.IsTraversable(a.pos)
			and GridNav.IsTraversable(Vector(a.pos.x - dir * 128, a.pos.y, a.pos.z))
			and not GridNav.IsTraversable(Vector(a.pos.x + dir * 180, a.pos.y, a.pos.z))
			and not GridNav.IsTraversable(Vector(a.pos.x + dir * 480, a.pos.y, a.pos.z))
			and not GridNav.IsTraversable(Vector(a.pos.x + dir * 900, a.pos.y, a.pos.z))
			and not GridNav.IsTraversable(Vector(a.pos.x + dir * 1400, a.pos.y, a.pos.z)) then
			ledge_allies[#ledge_allies + 1] = a
		end
	end
	local function lane_occupied(o)
		for _, wa in ipairs(walking_allies) do
			if math.abs(wa.pos.y - o.y) < 88 and (wa.pos.x - o.x) * dir >= -160 then
				return true
			end
		end
		for _, ra in ipairs(ready_allies) do
			if math.abs(ra.pos.y - o.y) < 88 then
				return true
			end
		end
		return false
	end
	local function is_bad_id(id)
		return id ~= nil and rope.bad_ents[id] ~= nil and t < rope.bad_ents[id]
	end
	local all_props = plates.get_scene_lists()
	local btn_props, rope_props = {}, {}
	for _, e in ipairs(all_props) do
		if Entities.Contains(e) then
			local m = plates.prop_model(e)
			if m then
				local o = Entity.GetAbsOrigin(e)
				if o and (o - pos):Length2D() < 2600 then
					if plates.is_button_model(m) then
						btn_props[#btn_props + 1] = o
					elseif m:find("tight_rope", 1, true) then
						rope_props[#rope_props + 1] = o
					end
				end
			end
		end
	end

	local function snap_ledge(o)
		if GridNav.IsTraversable(o) then return o end
		for dx = 32, 224, 32 do
			local c = Vector(o.x - dir * dx, o.y, o.z or pos.z)
			if GridNav.IsTraversable(c) then return c end
		end
		return spot.snap_walkable(o, 240)
	end

	local pre_curt_is_vestibule = rope.pre_curtain_pos ~= nil and run.stage_start_pos ~= nil
		and (rope.pre_curtain_pos - run.stage_start_pos):Length2D() <= 650

	local claimed
	local function build_list(ignore_bad, strict_reach)
		local list = {}
		claimed = {}
		local function add_cand(id, npc, o, prio, check_dz, is_verified)
			if (not ignore_bad and is_bad_id(id)) or not o then return end
			local d = (o - pos):Length2D()
			if d >= 3400 or plates.is_old_point(o, 520) then return end
			if rope.dir_confirmed and al then
				if (o.x - al.x) * dir < 420 then return end
				if math.abs(o.y - al.y) > 440 then return end
			end
			if not is_verified and run.stage_start_pos and (o - run.stage_start_pos):Length2D() < 520 then
				return
			end
			if check_dz and math.abs((o.z or pos.z) - pos.z) > 220 then return end
			for _, c in ipairs(list) do
				if (c.pos - o):Length2D() < 95 then return end
			end
			if lane_occupied(o) then return end
			for _, a in ipairs(allies) do
				local ad = (a.pos - o):Length2D()
				if ad < 85 and math.abs(a.pos.z - o.z) <= 90 and (a.mounted or d >= 85
					or ad + 12 < d or (math.abs(ad - d) <= 12 and a.idx < Entity.GetIndex(hero))) then
					claimed[a.unit] = true
					return
				end
			end
			local tk, ct = sready.spot_status(hero, pos, o, allies, 0, 105, 240)
			if tk then return end
			local wp = snap_ledge(o)
			if not wp then return end
			local reach = plates.near_path_ok(pos, wp, 180)
			if strict_reach and not reach then return end
			list[#list + 1] = {id = id, npc = npc, pos = o, wp = wp, d = d, reach = reach, taken = tk, contested = ct, prio = prio}
		end

		side.prune_fx(t)
		for bi, bo in ipairs(btn_props) do
			if plates.point_visible(bo) ~= false
				and (not pre_curt_is_vestibule or (bo - rope.pre_curtain_pos):Length2D() > 420) then
				add_cand("btn_prop_" .. bi, nil, bo, 1.0, true)
			end
		end
		for idx_p, pd in pairs(side.pads) do
			if pd.pos and plates.point_visible(pd.pos) ~= false
				and (not pre_curt_is_vestibule or (pd.pos - rope.pre_curtain_pos):Length2D() > 420) then
				add_cand("pad_fx_" .. tostring(idx_p), nil, pd.pos, 1.05, true)
			end
		end

		local room_o = room_o_pre or sready.find_room_origin(hero, "rope")
		local ready_lip_x = nil
		if #ready_allies > 0 then
			local rp = snap_ledge(ready_allies[1].pos)
			ready_lip_x = rp and rp.x or ready_allies[1].pos.x
		end
		local ref_pad_x = ready_lip_x
			or rope.cliff_x
			or ((#walking_allies == 0 and #ledge_allies > 0) and ledge_allies[1].pos.x or nil)
		if room_o then
			for i, off in ipairs(sready.MAP_OFFSETS.rope.pts) do
				local pt = sready.rope_pt(room_o, off, pos.z)
				if ref_pad_x and math.abs(ref_pad_x - pt.x) < 420 then
					pt = Vector(ref_pad_x, pt.y, pt.z)
				else
					local edge_x = nil
					for step = -320, 320, 32 do
						local px = pt.x + dir * step
						if GridNav.IsTraversable(Vector(px, pt.y, pt.z)) then
							edge_x = px
						elseif edge_x then
							break
						end
					end
					if edge_x and not GridNav.IsTraversable(Vector(edge_x + dir * 180, pt.y, pt.z)) then
						pt = Vector(edge_x, pt.y, pt.z)
					end
				end
				local best_pd, snap = 260, nil
				for _, bo in ipairs(btn_props) do
					if math.abs((bo.z or pos.z) - pos.z) <= 180 then
						local pd = (bo - pt):Length2D()
						if pd < best_pd then best_pd, snap = pd, bo end
					end
				end
				add_cand("map_rope_" .. i, nil, snap or pt, 1.2, false, true)
			end
		end

		for _, n in ipairs(fight.world()) do
			if n ~= hero and Entity.IsAlive(n) and not Entity.IsDormant(n) and not NPC.IsHero(n) and not plates.is_old_npc(n) then
				local ln = (NPC.GetUnitName(n) or ""):lower()
				if ln ~= "npc_dota_dark_carnival_tight_rope"
					and not ln:find("dagger", 1, true) and not ln:find("thinker", 1, true)
					and not ln:find("target", 1, true) and not ln:find("dummy", 1, true)
					and (ln:find("tight_rope", 1, true) or ln:find("rope", 1, true))
					and not sready.npc_is_occupied(hero, n, allies, 110) then
					add_cand(Entity.GetIndex(n), n, Entity.GetAbsOrigin(n), 1.8, true)
				end
			end
		end

		local ref_allies = (#ready_allies > 0) and ready_allies or (#walking_allies > 0 and walking_allies or ledge_allies)
		if #ref_allies > 0 then
			local launch_x = nil
			if ready_lip_x then
				launch_x = ready_lip_x
			elseif rope.cliff_x then
				launch_x = rope.cliff_x
			elseif al and rope.dir_confirmed then
				launch_x = al.x + dir * 942
			elseif #ledge_allies > 0 and #walking_allies == 0 then
				launch_x = ledge_allies[1].pos.x
			elseif rope.ready_pos and (not (al and rope.dir_confirmed) or (rope.ready_pos.x - al.x) * dir >= 450) then
				launch_x = rope.ready_pos.x
			else
				local ay0 = ref_allies[1].pos.y
				local scan_x0 = (al and rope.dir_confirmed) and (al.x + dir * 400) or pos.x
				local last_tr = nil
				for dx = 0, 1600, 48 do
					local probe = Vector(scan_x0 + dir * dx, ay0, pos.z)
					if GridNav.IsTraversable(probe) then
						last_tr = probe.x
					elseif last_tr and not GridNav.IsTraversable(Vector(last_tr + dir * 180, ay0, pos.z))
						and not GridNav.IsTraversable(Vector(last_tr + dir * 900, ay0, pos.z)) then
						launch_x = last_tr
						break
					end
				end
			end
			if launch_x then
				local min_ay, max_ay = math.huge, -math.huge
				for _, ra in ipairs(ref_allies) do
					if ra.pos.y < min_ay then min_ay = ra.pos.y end
					if ra.pos.y > max_ay then max_ay = ra.pos.y end
				end
				for ai, ra in ipairs(ref_allies) do
					for _, k in ipairs({-3, -2, -1, 1, 2, 3}) do
						local cy = ra.pos.y + k * 192
						local in_y_band = (al and math.abs(cy - al.y) <= 360)
							or (not al and ((#ref_allies < 2 and math.abs(k) <= 2) or (cy >= min_ay - 410 and cy <= max_ay + 410 and (math.max(max_ay, cy) - math.min(min_ay, cy)) <= 640)))
						if in_y_band then
							local cand = Vector(launch_x, cy, pos.z)
							if GridNav.IsTraversable(cand)
								and not GridNav.IsTraversable(Vector(cand.x + dir * 180, cy, pos.z))
								and not GridNav.IsTraversable(Vector(cand.x + dir * 900, cy, pos.z)) then
								add_cand("lane_" .. ai .. "_" .. k, nil, cand, 2.1, false, true)
							end
						end
					end
				end
			end
		end

		for ri, ro in ipairs(rope_props) do
			if (ro - pos):Length2D() < 2200 then
				add_cand("rope_prop_" .. ri, nil, ro, 2.5, true)
			end
		end

		for _, e in ipairs(fight.entities()) do
			if e ~= hero then
				local okc, cn = pcall(Entity.GetClassName, e)
				local rcm = rope.cls_rope or {}
				rope.cls_rope = rcm
				if okc and cn and rcm[cn] == nil then rcm[cn] = cn:lower():find("tight_rope", 1, true) ~= nil end
				if okc and cn and rcm[cn] then
					local owned_by_hero = false
					if Entity.GetOwner then
						local ok_ow, ow = pcall(Entity.GetOwner, e)
						if ok_ow and ow and Entity.IsEntity(ow) and Entity.IsHero(ow) then owned_by_hero = true end
					end
					if not owned_by_hero then
						local ok_o, o = pcall(Entity.GetAbsOrigin, e)
						if ok_o and o and (math.abs(o.x) > 1 or math.abs(o.y) > 1) and (o - pos):Length2D() < 2400 then
							add_cand("rope_ab_" .. tostring(Entity.GetIndex(e)), nil, o, 1.45, true)
						end
					end
				end
			end
		end
		return list
	end

	local list = build_list(false, true)
	if #list == 0 then
		list = build_list(false, false)
	end
	if #list == 0 and next(rope.bad_ents) ~= nil then
		rope.bad_ents = {}
		list = build_list(true, false)
	end
	if #list == 0 then
		rope.tgt = nil
		local enc_key = tostring(run.encounter or "?")
		if rope.mount_diag_enc ~= enc_key then
			rope.mount_diag_enc = enc_key
			log("rope: 0 mount candidates (props/pads/NPC/ab-entities all absent or taken — holding for lane)")
		end
		if t - (rope.last_nav_clear or 0) >= 1.2 then
			rope.last_nav_clear = t
			plates.clear_nav_cache()
		end
		return false
	end
	table.sort(list, function(a, b)
		if a.contested ~= b.contested then return not a.contested end
		if a.prio ~= b.prio then return a.prio < b.prio end
		return a.d < b.d
	end)
	local best = nil
	local have_free_uncontested = list[1] and not list[1].contested
	if rope.tgt then
		for _, c in ipairs(list) do
			if not c.taken and (not c.contested or not have_free_uncontested) and ((c.npc and rope.tgt.npc and c.npc == rope.tgt.npc)
				or (rope.tgt.id ~= nil and c.id == rope.tgt.id)
				or (not c.npc and rope.tgt.pos and (c.pos - rope.tgt.pos):Length2D() < 80)) then
				best = c
				break
			end
		end
	end
	if not best then
		best = list[1]
		local points, by_point = {}, {}
		for _, c in ipairs(list) do
			if c.contested == best.contested and c.prio == best.prio and c.reach == best.reach then
				points[#points + 1], by_point[c.pos] = c.pos, c
			end
		end
		best = by_point[plates.assign_spot(hero, allies, points, claimed)] or best
		rope.tgt = best and {npc = best.npc, pos = best.pos, id = best.id} or nil
		rope.mount_id, rope.mount_since = nil, nil
	end
	if not best then return false end
	if rope.dir_confirmed and al and (pos.x - al.x) * dir < 260 and not best.reach then
		if t - (rope.last_nav_clear or 0) >= 1.0 then
			rope.last_nav_clear = t
			plates.clear_nav_cache()
		end
		local door_x = rope.entry_door_x or (al.x + dir * 238)
		local door_front = Vector(door_x - dir * 90, al.y, pos.z)
		if not GridNav.IsTraversable(door_front) then
			door_front = spot.snap_walkable(door_front, 200) or Vector(al.x, al.y, pos.z)
		end
		local door_in = Vector(door_x + dir * 260, al.y, pos.z)
		set_task("sideshow", "balance act: into room")
		if (door_front - pos):Length2D() > 220 then
			walk_to(door_front, false)
		else
			move_to(door_in, false)
		end
		return true
	end
	set_task("sideshow", "balance act: onto rope")
	local d_wp = (best.wp - pos):Length2D()
	if d_wp > 140 and stalled(pos, best.wp, 2.5) then
		if t - (rope.stall_cleared or 0) > 4.0 then
			rope.stall_cleared = t
			plates.clear_nav_cache()
			run.wall_cells, run.path = nil, nil
			move_to(best.wp, false)
			return true
		end
		rope.bad_ents[best.id] = t + 8.0
		rope.tgt, rope.mount_id, rope.mount_since = nil, nil, nil
		return true
	end
	if best.npc then
		if d_wp > 140 then
			rope.mount_id, rope.mount_since = best.id, nil
			walk_to(best.wp, false)
		else
			if rope.mount_id ~= best.id or not rope.mount_since then
				rope.mount_id, rope.mount_since = best.id, t
			elseif t - rope.mount_since > 3.5 then
				rope.bad_ents[best.id] = t + 8.0
				rope.tgt, rope.mount_id, rope.mount_since = nil, nil, nil
				return true
			end
			if t >= (rope.mount_flip or 0) then
				rope.mount_flip = t + 0.65
				run.last_move = nil
				order(ORDER.DOTA_UNIT_ORDER_MOVE_TO_TARGET, best.npc, nil, nil, true)
			else
				move_to(best.wp, false)
			end
		end
		return true
	end
	if d_wp > 105 then
		rope.mount_id, rope.mount_since, rope.mount_try = best.id, nil, 0
		walk_to(best.wp, false)
	else
		if rope.mount_id ~= best.id or not rope.mount_since then
			rope.mount_id, rope.mount_since, rope.mount_try = best.id, t, 0
		elseif t - rope.mount_since > 4.0 then
			rope.bad_ents[best.id] = t + 8.0
			rope.tgt, rope.mount_id, rope.mount_since, rope.mount_try = nil, nil, nil, 0
			log("rope: skipping unresponsive pad", best.id)
			return true
		end
		if t >= (rope.mount_step_t or 0) then
			local d_pos = (best.pos - pos):Length2D()
			local step_tgt = (d_wp > 30) and best.wp or best.pos
			if d_pos <= 42 and (t - rope.mount_since) > 1.0 then
				rope.mount_try = (rope.mount_try or 0) + 1
				local probes = {{48 * dir, 0}, {88 * dir, 0}, {0, 32}, {0, -32}, {-32 * dir, 0}}
				local pr = probes[((rope.mount_try - 1) % #probes) + 1]
				local wig = Vector(best.pos.x + pr[1], best.pos.y + pr[2], best.pos.z)
				step_tgt = GridNav.IsTraversable(wig) and wig or best.wp
			end
			if (step_tgt - pos):Length2D() > 16 then
				rope.mount_step_t = t + 0.45
				run.last_move = nil
				order(ORDER.DOTA_UNIT_ORDER_MOVE_TO_POSITION, nil, step_tgt, nil, true)
			end
		end
	end
	return true
end

