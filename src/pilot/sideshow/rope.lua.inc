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
			run.path, run.last_move, run.progress = nil, nil, nil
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
	local dir = sready.rope_dir(hero, pos)
	local walking_allies, ready_allies = {}, {}
	for _, a in ipairs(allies) do
		if NPC.HasModifier(a.unit, ROPE_WALKING) then
			walking_allies[#walking_allies + 1] = a
		elseif NPC.HasModifier(a.unit, ROPE_READY) then
			ready_allies[#ready_allies + 1] = a
		end
	end
	local function lane_occupied(o)
		for _, wa in ipairs(walking_allies) do
			if math.abs(wa.pos.y - o.y) < 88 and (wa.pos.x - o.x) * dir >= -160 then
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

	local function build_list(ignore_bad)
		local list = {}
		local function add_cand(id, npc, o, prio, check_dz)
			if (not ignore_bad and is_bad_id(id)) or not o then return end
			local d = (o - pos):Length2D()
			if d >= 3200 or plates.is_old_point(o, 560) then return end
			if run.stage_start_pos and (o - run.stage_start_pos):Length2D() < 560 then
				return
			end
			if check_dz and math.abs((o.z or pos.z) - pos.z) > 220 then return end
			for _, c in ipairs(list) do
				if (c.pos - o):Length2D() < 95 then return end
			end
			if lane_occupied(o) then return end
			local tk, ct = sready.spot_status(hero, pos, o, allies, 90, 110, 155)
			if tk then return end
			local wp = GridNav.IsTraversable(o) and o or spot.snap_walkable(o, 180)
			if not wp then return end
			local reach = plates.near_path_ok(pos, wp, 160)
			if not reach then return end
			list[#list + 1] = {id = id, npc = npc, pos = o, wp = wp, d = d, reach = reach, taken = tk, contested = ct, prio = prio}
		end

		local room_o = sready.find_room_origin(hero, "rope")
		if room_o then
			for i, off in ipairs(sready.MAP_OFFSETS.rope.pts) do
				local pt = sready.rope_pt(room_o, off, pos.z)
				if #ready_allies > 0 and math.abs(ready_allies[1].pos.x - pt.x) < 350 then
					pt = Vector(ready_allies[1].pos.x, pt.y, pt.z)
				end
				local best_pd, snap = 160, nil
				for _, bo in ipairs(btn_props) do
					if math.abs((bo.z or pos.z) - pos.z) <= 180 then
						local pd = (bo - pt):Length2D()
						if pd < best_pd then best_pd, snap = pd, bo end
					end
				end
				add_cand("map_rope_" .. i, nil, snap or pt, 1.0, false)
			end
		end

		side.prune_fx(t)
		for idx_p, pd in pairs(side.pads) do
			if pd.pos and plates.point_visible(pd.pos) ~= false
				and (not rope.pre_curtain_pos or (pd.pos - rope.pre_curtain_pos):Length2D() > 420) then
				add_cand("pad_fx_" .. tostring(idx_p), nil, pd.pos, 1.3, true)
			end
		end
		for bi, bo in ipairs(btn_props) do
			if plates.point_visible(bo) ~= false
				and (not rope.pre_curtain_pos or (bo - rope.pre_curtain_pos):Length2D() > 420) then
				add_cand("btn_prop_" .. bi, nil, bo, 1.5, true)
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

		local ref_allies = (#ready_allies > 0) and ready_allies or walking_allies
		if #ref_allies > 0 then
			local launch_x = nil
			if #ready_allies > 0 then
				launch_x = ready_allies[1].pos.x
			elseif rope.ready_pos then
				launch_x = rope.ready_pos.x
			else
				local ay0 = ref_allies[1].pos.y
				for dx = 0, 1200, 48 do
					local probe = Vector(pos.x + dir * dx, ay0, pos.z)
					if GridNav.IsTraversable(probe) then
						launch_x = probe.x
					elseif launch_x then
						break
					end
				end
			end
			if launch_x then
				for ai, ra in ipairs(ref_allies) do
					for _, k in ipairs({-3, -2, -1, 1, 2, 3}) do
						local cy = ra.pos.y + k * 195
						local cand = Vector(launch_x, cy, pos.z)
						if GridNav.IsTraversable(cand) and not GridNav.IsTraversable(Vector(cand.x + dir * 180, cy, pos.z)) then
							add_cand("lane_" .. ai .. "_" .. k, nil, cand, 2.1, false)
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
				local rope_hit = false
				if okc and cn then
					local rcm = rope.cls_rope
					if not rcm then rcm = {}; rope.cls_rope = rcm end
					rope_hit = rcm[cn]
					if rope_hit == nil then rope_hit = cn:lower():find("tight_rope", 1, true) ~= nil; rcm[cn] = rope_hit end
				end
				if rope_hit then
					local ok_ow, ow = pcall(Entity.GetOwner, e)
					if ok_ow and ow and Entity.IsEntity(ow) and Entity.IsHero(ow) then rope_hit = false end
				end
				if rope_hit then
					local ok_o, o = pcall(Entity.GetAbsOrigin, e)
					if ok_o and o and (math.abs(o.x) > 1 or math.abs(o.y) > 1) and (o - pos):Length2D() < 2400 then
						add_cand("rope_ab_" .. tostring(Entity.GetIndex(e)), nil, o, 1.45, true)
					end
				end
			end
		end
		return list
	end

	local list = build_list(false)
	if #list == 0 and next(rope.bad_ents) ~= nil then
		rope.bad_ents = {}
		list = build_list(true)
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
		if math.abs(a.prio - b.prio) > 0.05 then return a.prio < b.prio end
		return a.d < b.d
	end)
	local best = sready.sticky_mount(list, rope.tgt, 80)
	if not best then
		best = list[1]
		rope.tgt = best and {npc = best.npc, pos = best.pos, id = best.id} or nil
		rope.mount_id, rope.mount_since = nil, nil
	end
	if not best then return false end
	set_task("sideshow", "balance act: onto rope")
	local d_wp = (best.wp - pos):Length2D()
	if d_wp > 140 and stalled(pos, best.wp, 2.5) then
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
		rope.mount_id, rope.mount_since = best.id, nil
		walk_to(best.wp, false)
	else
		local is_map_pad = type(best.id) == "string" and best.id:sub(1, 9) == "map_rope_"
		if rope.mount_id ~= best.id or not rope.mount_since then
			rope.mount_id, rope.mount_since = best.id, t
		elseif t - rope.mount_since > (is_map_pad and not rope.curtain_open and 9.0 or 3.6) then
			rope.bad_ents[best.id] = t + 8.0
			rope.tgt, rope.mount_id, rope.mount_since = nil, nil, nil
			return true
		end
		if d_wp > 35 then
			move_to(best.wp, false)
		elseif (best.pos - pos):Length2D() > 30 then
			move_to(best.pos, false)
		end
	end
	return true
end

