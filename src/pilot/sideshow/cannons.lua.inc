function sready.cannon_unit_name(nm)
	if nm ~= "npc_dota_dark_carnival_hero_cannonball"
		and (nm:find("cannon", 1, true) or nm:find("launcher", 1, true))
		and not nm:find("target", 1, true) and not nm:find("duck", 1, true)
		and not nm:find("ring", 1, true) and not nm:find("balloon", 1, true)
		and not nm:find("dummy", 1, true) and not nm:find("gold", 1, true)
		and not nm:find("button", 1, true) and not nm:find("plate", 1, true)
		and not nm:find("debris", 1, true) and not nm:find("projectile", 1, true) then
		return true
	end
	return false
end

function sready.mount_order(a, b)
	if a.contested ~= b.contested then return not a.contested end
	if a.reach ~= b.reach then return a.reach end
	if a.prio ~= b.prio then return a.prio < b.prio end
	return a.d < b.d
end

function sready.sticky_mount(list, tgt, same_r)
	if not tgt then return nil end
	local have_free_uncontested = list[1] and not list[1].contested
	for _, c in ipairs(list) do
		if not c.taken and (not c.contested or not have_free_uncontested) and ((c.npc and tgt.npc and c.npc == tgt.npc)
			or (tgt.id ~= nil and c.id == tgt.id)
			or (not c.npc and tgt.pos and (c.pos - tgt.pos):Length2D() < same_r)) then
			return c
		end
	end
	return nil
end

function sready.mount_nav_clear(t)
	if t - (sready.last_mount_nav_clear or 0) >= 1.2 or t < (sready.last_mount_nav_clear or 0) then
		sready.last_mount_nav_clear = t
		plates.clear_nav_cache()
	end
end

function sready.cannon_hill_fallback(hero, pos)
	local best, best_sc = nil, math.huge
	for _, npc in ipairs(fight.world()) do
		if npc ~= hero and Entity.IsAlive(npc) and not Entity.IsDormant(npc) and not NPC.IsHero(npc) and not plates.is_old_npc(npc) then
			local nm = (NPC.GetUnitName(npc) or ""):lower()
			if sready.cannon_unit_name(nm) then
				local o = Entity.GetAbsOrigin(npc)
				local d = (o - pos):Length2D()
				if d > 110 and d < 3600 and plates.point_visible(o) ~= false and not plates.is_old_point(o, 500) then
					local wp = GridNav.IsTraversable(o) and o or spot.snap_walkable(o, 210)
					if wp then
						local sc = d - math.max(0, (wp.z or pos.z) - pos.z) * 2.5 - 300
						if sc < best_sc then best, best_sc = wp, sc end
					end
				end
			end
		end
	end
	local all_props = plates.get_scene_lists()
	for _, e in ipairs(all_props) do
		if Entities.Contains(e) then
			local m = sready.prop_model(e)
			if m and (m:find("canival_cannon", 1, true) or m:find("cannon", 1, true) or m:find("launcher", 1, true))
				and not m:find("target", 1, true) and not m:find("duck", 1, true)
				and not m:find("ring", 1, true) and not m:find("balloon", 1, true)
				and not m:find("dummy", 1, true) and not m:find("gold", 1, true)
				and not m:find("button", 1, true) and not m:find("plate", 1, true)
				and not m:find("debris", 1, true) and not m:find("projectile", 1, true) then
				local o = Entity.GetAbsOrigin(e)
				local d = (o - pos):Length2D()
				if d > 110 and d < 4600 and not plates.is_old_point(o, 240) then
					local wp = GridNav.IsTraversable(o) and o or spot.snap_walkable(o, 220)
					if wp then
						local sc = d - math.max(0, (wp.z or pos.z) - pos.z) * 2.5
						if sc < best_sc then best, best_sc = wp, sc end
					end
				end
			end
		end
	end
	if not best then
		local room_o = sready.find_room_origin(hero, "cannon")
		if room_o then
			for _, off in ipairs(sready.MAP_OFFSETS.cannon.pts) do
				local o = sready.offset_pt(room_o, off, pos.z)
				local d = (o - pos):Length2D()
				if d > 110 and d < 4800 and not plates.is_old_point(o, 240) then
					local wp = GridNav.IsTraversable(o) and o or spot.snap_walkable(o, 220)
					if wp then
						local sc = d - math.max(0, (wp.z or pos.z) - pos.z) * 2.5
						if sc < best_sc then best, best_sc = wp, sc end
					end
				end
			end
		end
	end
	if not best then
		for _, e in ipairs(all_props) do
			if Entities.Contains(e) then
				local o = Entity.GetAbsOrigin(e)
				if o and (o.z or pos.z) >= pos.z + 96 then
					local d = (o - pos):Length2D()
					if d > 180 and d < 3800 and not plates.is_old_point(o, 240) then
						local wp = GridNav.IsTraversable(o) and o or spot.snap_walkable(o, 220)
						if wp and plates.near_path_ok(pos, wp, 160) then
							local sc = d - math.max(0, (o.z or pos.z) - pos.z) * 3.0
							if sc < best_sc then best, best_sc = wp, sc end
						end
					end
				end
			end
		end
	end
	if not best then
		local t_now = now()
		local peers = sready.update_peers(hero, t_now, {cannon = true})
		for _, pr in ipairs(peers) do
			if pr.pos and (pr.pos.z or pos.z) >= pos.z + 48 and (pr.pos - pos):Length2D() > 140 then
				local wp = spot.snap_walkable(pr.pos, 180)
				if wp then
					local d = (wp - pos):Length2D()
					if d < best_sc then best, best_sc = wp, d end
				end
			end
		end
	end
	if best and (best - pos):Length2D() > 110 then
		set_task("sideshow", "cannonball: to cannons")
		walk_to(best)
		return true
	end
	return false
end

function sready.cannon_mount(hero, only_reachable)
	local pos = Entity.GetAbsOrigin(hero)
	local t = now()
	side.cannon_bad = side.cannon_bad or {}
	local allies = sready.mount_allies(hero, {cannon = true})
	local function is_bad_id(id)
		return id ~= nil and side.cannon_bad[id] ~= nil and t < side.cannon_bad[id]
	end
	local occupied_cannons, live_cannons = {}, {}
	local raw_cannons = plates.get_cannons()
	if #raw_cannons == 0 and t - (side.cannon_ent_refresh or 0) >= 0.65 then
		side.cannon_ent_refresh = t
		raw_cannons = plates.get_cannons(true)
	end
	for _, can in ipairs(raw_cannons) do
		if Entities.Contains(can) and not Entity.IsDormant(can) then
			local co = Entity.GetAbsOrigin(can)
			if co and (co - pos):Length2D() < 5200 and not plates.is_old_point(co, 240) then
				local occ = false
				for _, a in ipairs(allies) do
					if (a.pos - co):Length2D() < 105 and math.abs((a.pos.z or co.z) - co.z) <= 110 then
						occ = true
						break
					end
				end
				if not occ and Entity.GetField then
					for _, rf in ipairs({"m_hRider", "m_hHero", "m_hOwnerEntity"}) do
						local ok_r, rv = pcall(Entity.GetField, can, rf, false)
						if ok_r and rv and rv ~= hero and Entity.IsEntity(rv) and Entity.IsHero(rv) then
							occ = true
							break
						end
					end
				end
				if occ then
					occupied_cannons[#occupied_cannons + 1] = co
				else
					live_cannons[#live_cannons + 1] = {ent = can, pos = co, id = Entity.GetIndex(can)}
				end
			end
		end
	end
	local function scan(npc)
		return sready.cannon_unit_name((NPC.GetUnitName(npc) or ""):lower())
	end
	local function build_list(ignore_bad)
		local out_l = {}
		local function add_cand(id, npc, o, prio, ent)
			if (not ignore_bad and is_bad_id(id)) or not o then return end
			local d = (o - pos):Length2D()
			if d >= 5200 or plates.is_old_point(o, 240) then return end
			for _, oc in ipairs(occupied_cannons) do
				if (oc - o):Length2D() < 115 then return end
			end
			for _, c in ipairs(out_l) do
				if (c.pos - o):Length2D() < 95 then
					if ent and not c.ent then c.ent = ent end
					return
				end
			end
			local tk, ct = sready.spot_status(hero, pos, o, allies, 105, 115, 165)
			if tk then return end
			local wp = GridNav.IsTraversable(o) and o or spot.snap_walkable(o, 140)
			if not wp then return end
			local reach = plates.near_path_ok(pos, wp, 140)
				or (GridNav.IsTraversableFromTo ~= nil and GridNav.IsTraversableFromTo(pos, wp, false) == true)
			out_l[#out_l + 1] = {id = id, npc = npc, ent = ent, pos = o, wp = wp, d = d, reach = reach, taken = tk, contested = ct, prio = prio}
		end
		for _, lc in ipairs(live_cannons) do
			add_cand(lc.id, nil, lc.pos, 0.5, lc.ent)
		end
		local all_props = plates.get_scene_lists()
		local by_m = {}
		for _, e in ipairs(all_props) do
			if Entities.Contains(e) then
				local eid = Entity.GetIndex(e)
				local m = (ignore_bad or not is_bad_id(eid)) and sready.prop_model(e) or nil
				local o = Entity.GetAbsOrigin(e)
				if m and o and (o - pos):Length2D() < 4800 then
					if (m:find("canival_cannon", 1, true) or m:find("cannon", 1, true) or m:find("launcher", 1, true))
						and not m:find("target", 1, true) and not m:find("duck", 1, true)
						and not m:find("ring", 1, true) and not m:find("balloon", 1, true)
						and not m:find("dummy", 1, true) and not m:find("gold", 1, true)
						and not m:find("button", 1, true) and not m:find("plate", 1, true)
						and not m:find("debris", 1, true) and not m:find("projectile", 1, true) then
						add_cand(eid, nil, o, 1.0)
					else
						local g = by_m[m]
						if not g then g = {}; by_m[m] = g end
						g[#g + 1] = {id = eid, pos = o}
					end
				end
			end
		end
		for _, g in pairs(by_m) do
			if #g == 4 then
				local cx = (g[1].pos.x + g[2].pos.x + g[3].pos.x + g[4].pos.x) * 0.25
				local cy = (g[1].pos.y + g[2].pos.y + g[3].pos.y + g[4].pos.y) * 0.25
				local rmin, rmax, zmin, zmax = math.huge, 0, math.huge, -math.huge
				for _, p4 in ipairs(g) do
					local rd = math.sqrt((p4.pos.x - cx) ^ 2 + (p4.pos.y - cy) ^ 2)
					if rd < rmin then rmin = rd end
					if rd > rmax then rmax = rd end
					if p4.pos.z < zmin then zmin = p4.pos.z end
					if p4.pos.z > zmax then zmax = p4.pos.z end
				end
				if (zmax - zmin) <= 40 and rmin >= 140 and rmax <= 230 and rmax <= rmin * 1.20 then
					local min_edge = math.huge
					for a = 1, 4 do
						for b = a + 1, 4 do
							local ed = (g[a].pos - g[b].pos):Length2D()
							if ed < min_edge then min_edge = ed end
						end
					end
					if min_edge >= 200 and min_edge <= 320 then
						for _, p4 in ipairs(g) do
							add_cand("sq_cannon_" .. tostring(p4.id), nil, p4.pos, 1.3)
						end
					end
				end
			end
		end
		local room_o = sready.find_room_origin(hero, "cannon")
		if room_o then
			for i, off in ipairs(sready.MAP_OFFSETS.cannon.pts) do
				local o = sready.offset_pt(room_o, off, pos.z)
				add_cand("map_cannon_" .. i, nil, o, 1.8)
			end
		end
		for _, npc in ipairs(fight.world()) do
			if npc ~= hero and Entity.IsAlive(npc) and not Entity.IsDormant(npc) and not NPC.IsHero(npc) and not plates.is_old_npc(npc) then
				if scan(npc) and not sready.npc_is_occupied(hero, npc, allies, 135) then
					add_cand(Entity.GetIndex(npc), npc, Entity.GetAbsOrigin(npc), 2.5)
				end
			end
		end
		return out_l
	end
	local list = build_list(false)
	if #list == 0 and next(side.cannon_bad) ~= nil then
		side.cannon_bad = {}
		list = build_list(true)
	end
	if #list == 0 then
		side.cannon_tgt = nil
		sready.mount_nav_clear(t)
		if ui.debug:Get() and not side.cannon_diag_logged then
			side.cannon_diag_logged = true
			local hi = {}
			for _, e in ipairs(plates.get_scene_lists()) do
				if Entities.Contains(e) and #hi < 8 then
					local o = Entity.GetAbsOrigin(e)
					local m = sready.prop_model(e)
					if o and m and (o - pos):Length2D() < 4500 and (o.z or 0) >= (pos.z or 0) + 64 then
						hi[#hi + 1] = string.format("%s@%.0f,%.0f,%.0f", m:match("([^/\\]+)$") or m, o.x, o.y, o.z)
					end
				end
			end
			log("cannonball diag: 0 candidates", string.format("me=%.0f,%.0f,%.0f hi=[%s]", pos.x, pos.y, pos.z, table.concat(hi, ",")))
		end
		return false
	end
	table.sort(list, sready.mount_order)
	local best = sready.sticky_mount(list, side.cannon_tgt, 80)
	if not best then
		best = list[1]
		side.cannon_tgt = best and {npc = best.npc, pos = best.pos, id = best.id} or nil
		side.cannon_try = 0
		side.cannon_mount_id, side.cannon_mount_since = nil, nil
	end
	if not best or (only_reachable and not best.reach) then
		if only_reachable then sready.mount_nav_clear(t) end
		return false
	end
	local d_wp = (best.wp - pos):Length2D()
	if d_wp > 140 and stalled(pos, best.wp, 4.5) then
		side.cannon_bad[best.id] = t + 7.0
		side.cannon_tgt, side.cannon_mount_id, side.cannon_mount_since = nil, nil, nil
		return true
	end
	set_task("sideshow", "cannonball: enter cannon")
	if best.npc then
		if best.d <= 220 then
			if side.cannon_mount_id ~= best.id or not side.cannon_mount_since then
				side.cannon_mount_id, side.cannon_mount_since = best.id, t
			elseif t - side.cannon_mount_since > 4.8 then
				side.cannon_bad[best.id] = t + 8.0
				side.cannon_tgt, side.cannon_mount_id, side.cannon_mount_since = nil, nil, nil
				log("cannonball: skipping unresponsive cannon", best.id)
				return true
			end
			if t >= (side.cannon_click_t or 0) then
				side.cannon_click_t = t + 0.65
				side.cannon_try = (side.cannon_try or 0) + 1
				local mode = (side.cannon_try - 1) % 3
				run.last_move = nil
				if mode == 0 then
					order(ORDER.DOTA_UNIT_ORDER_MOVE_TO_TARGET, best.npc, nil, nil, true)
				elseif mode == 1 then
					order(ORDER.DOTA_UNIT_ORDER_ATTACK_TARGET, best.npc, nil, nil, true)
				else
					move_to(best.wp, false)
				end
			end
			return true
		end
		side.cannon_mount_id, side.cannon_mount_since = best.id, nil
		walk_to(best.wp, false)
		return true
	end
	if d_wp > 105 then
		side.cannon_mount_id, side.cannon_mount_since = best.id, nil
		walk_to(best.wp, false)
	else
		if side.cannon_mount_id ~= best.id or not side.cannon_mount_since then
			side.cannon_mount_id, side.cannon_mount_since = best.id, t
		elseif t - side.cannon_mount_since > 3.8 then
			side.cannon_bad[best.id] = t + 8.0
			side.cannon_tgt, side.cannon_mount_id, side.cannon_mount_since = nil, nil, nil
			log("cannonball: skipping unresponsive trigger", best.id)
			return true
		end
		if best.ent and Entities.Contains(best.ent) and t >= (side.cannon_click_t or 0) then
			side.cannon_click_t = t + 0.65
			side.cannon_try = (side.cannon_try or 0) + 1
			local mode = (side.cannon_try - 1) % 3
			run.last_move = nil
			if mode == 0 then
				move_to((d_wp > 30) and best.wp or best.pos, false)
			elseif mode == 1 then
				order(ORDER.DOTA_UNIT_ORDER_MOVE_TO_TARGET, best.ent, nil, nil, true)
			else
				if not order_interact(best.ent) then
					move_to(best.pos, false)
				end
			end
		elseif d_wp > 35 then
			move_to(best.wp, false)
		elseif (best.pos - pos):Length2D() > 30 then
			move_to(best.pos, false)
		end
	end
	return true
end

