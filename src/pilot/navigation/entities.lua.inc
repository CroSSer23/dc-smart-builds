function plates.entity_tag(e)
	if not e then return "" end
	local parts = {}
	if Entity.GetUnitName then
		local ok, un = pcall(Entity.GetUnitName, e)
		if ok and type(un) == "string" and un ~= "" then parts[#parts + 1] = un:lower() end
	elseif Entity.IsNPC and Entity.IsNPC(e) then
		local ok, un = pcall(NPC.GetUnitName, e)
		if ok and type(un) == "string" and un ~= "" then parts[#parts + 1] = un:lower() end
	end
	if Entity.GetUnitDesignerName then
		local ok, dn = pcall(Entity.GetUnitDesignerName, e)
		if ok and type(dn) == "string" and dn ~= "" then
			local ldn = dn:lower()
			if parts[1] ~= ldn then parts[#parts + 1] = ldn end
		end
	end
	local mdl = plates.prop_model(e)
	if mdl and mdl ~= "" and parts[1] ~= mdl and parts[2] ~= mdl then
		parts[#parts + 1] = mdl
	end
	return table.concat(parts, " ")
end

function plates.is_button_model(m)
	if not m then return false end
	return m:find("pressure_trigger", 1, true) ~= nil
		or m:find("ancient_trigger", 1, true) ~= nil
		or m:find("button", 1, true) ~= nil
		or m:find("pressure_plate", 1, true) ~= nil
		or m:find("floor_plate", 1, true) ~= nil
		or m:find("ready_pad", 1, true) ~= nil
		or m:find("start_pad", 1, true) ~= nil
		or m:find("star_pad", 1, true) ~= nil
end

function plates.get_scene_lists(force)
	local t = now()
	local ec = run.ent_cache
	if not force and ec and t < ec.until_t then
		return ec.props, ec.airlocks
	end
	local props, airlocks, globe_balls, cannons, holdout_logic = {}, {}, {}, {}, nil
	for _, e in ipairs(fight.entities()) do
		local cls = Entity.GetClassName(e)
		if cls == "C_DynamicProp" then
			props[#props + 1] = e
		elseif cls == "CDOTA_DarkCarnival_Logic_Airlock" then
			airlocks[#airlocks + 1] = e
		elseif cls == "CDOTA_DarkCarnival_RollingGlobeBall" then
			globe_balls[#globe_balls + 1] = e
		elseif cls == "CDOTA_DarkCarnival_HeroCannonballCannon" then
			cannons[#cannons + 1] = e
		elseif cls and cls:lower():find("holdout", 1, true) then
			holdout_logic = e
		end
	end
	run.ent_cache = {props = props, airlocks = airlocks, globe_balls = globe_balls, cannons = cannons, holdout_logic = holdout_logic, until_t = t + 1.5}
	return props, airlocks
end

function plates.get_globe_balls(force)
	plates.get_scene_lists(force)
	return (run.ent_cache and run.ent_cache.globe_balls) or {}
end

function plates.get_cannons(force)
	plates.get_scene_lists(force)
	return (run.ent_cache and run.ent_cache.cannons) or {}
end

function plates.find_cluster(hero, prefer_pos, max_dist, avoid_pos, avoid_r)
	local hpos = Entity.GetAbsOrigin(hero)
	local peers, ready, team_c = plates.ally_info(hero)
	local ref = (ready[1] and ready[1].pos) or prefer_pos or team_c or hpos
	local rad = max_dist or 3800
	local all_props = plates.get_scene_lists()
	local btn_props, any_props = {}, {}
	for _, e in ipairs(all_props) do
		if Entities.Contains(e) then
			local o = Entity.GetAbsOrigin(e)
			if (o - hpos):Length2D() <= rad or (o - ref):Length2D() <= 1400 then
				if GridNav.IsTraversable(o) then
					local m = plates.prop_model(e)
					if plates.is_button_model(m) then
						btn_props[#btn_props + 1] = o
					end
					any_props[#any_props + 1] = o
				end
			end
		end
	end
	local props = (#btn_props >= 3) and btn_props or any_props
	local n = #props
	if n < 3 then return {} end
	local pxs, pys, pzs = {}, {}, {}
	for i = 1, n do
		local p = props[i]
		pxs[i], pys[i], pzs[i] = p.x, p.y, p.z
	end
	local visited = {}
	local best_pts, best_score = nil, math.huge
	for i = 1, n do
		if not visited[i] then
			local comp = {i}
			visited[i] = true
			local head = 1
			while head <= #comp do
				local ci = comp[head]
				head = head + 1
				local x0, y0, z0 = pxs[ci], pys[ci], pzs[ci]
				for j = 1, n do
					if not visited[j] then
						if math.abs(pzs[j] - z0) < 40 then
							local ddx, ddy = pxs[j] - x0, pys[j] - y0
							local d = math.sqrt(ddx * ddx + ddy * ddy)
							if d >= 85 and d <= 340 then
								visited[j] = true
								comp[#comp + 1] = j
							end
						end
					end
				end
			end
			if #comp >= 3 and #comp <= 6 then
				local pts = {}
				local cx, cy, cz = 0, 0, 0
				for _, idx in ipairs(comp) do
					local p = props[idx]
					pts[#pts + 1] = p
					cx, cy, cz = cx + p.x, cy + p.y, cz + p.z
				end
				cx, cy, cz = cx / #pts, cy / #pts, cz / #pts
				local cvec = Vector(cx, cy, cz)
				local spread = 0
				for _, p in ipairs(pts) do
					local sd = (p - cvec):Length2D()
					if sd > spread then spread = sd end
				end
				if spread <= 460 then
					local skip = avoid_pos and avoid_r and (cvec - avoid_pos):Length2D() < avoid_r
					local has_ready = false
					for _, rp in ipairs(ready) do
						if (rp.pos - cvec):Length2D() <= 550 then has_ready = true break end
					end
					local any_path = true
					if not skip and not has_ready then
						local old_r = run.in_airlock and 290 or ((not backstage_open()) and 520 or 0)
						if old_r > 0 and plates.is_old_point and plates.is_old_point(cvec, old_r) then skip = true end
						if not skip and run.in_airlock and plates.path_ok then
							any_path = false
							for _, pt in ipairs(pts) do
								if plates.path_ok(hpos, pt) then any_path = true break end
							end
						end
					end
					if not skip then
						local sc = (cvec - ref):Length2D()
						if #pts == 4 then sc = sc - 950 end
						if has_ready then sc = sc - 4200 end
						if not any_path then sc = sc + 3800 end
						if run.in_airlock and not has_ready and plates.point_visible then
							local vis = plates.point_visible(cvec)
							if vis == false then sc = sc + 2600 end
						end
						if team_c and (team_c - cvec):Length2D() <= 680 then sc = sc - 1400 end
						if not run.in_airlock and run.safe and (cvec - run.safe):Length2D() < 700 then sc = sc + 1600 end
						if sc < best_score then best_score, best_pts = sc, pts end
					end
				end
			end
		end
	end
	if not best_pts then return {} end
	table.sort(best_pts, function(a, b)
		local oa, ob = false, false
		for _, pe in ipairs(peers) do
			if (pe.pos - a):Length2D() < 88 then oa = true end
			if (pe.pos - b):Length2D() < 88 then ob = true end
		end
		if oa ~= ob then return not oa end
		return (a - hpos):Length2D() < (b - hpos):Length2D()
	end)
	return best_pts
end

function plates.mark_entry_airlock(entry_pos)
	run.entry_airlocks = run.entry_airlocks or {}
	if not entry_pos then return end
	for _, e in ipairs(fight.entities()) do
		if Entity.GetClassName(e) == "CDOTA_DarkCarnival_Logic_Airlock" then
			local o = Entity.GetAbsOrigin(e)
			if o and (o - entry_pos):Length2D() < 560 then
				run.entry_airlocks[Entity.GetIndex(e)] = o
			end
		end
	end
end

function plates.is_entry_airlock(e, o)
	if not run.in_airlock or not e then return false end
	o = o or Entity.GetAbsOrigin(e)
	if not o then return false end
	if run.entry_airlocks then
		local prev = run.entry_airlocks[Entity.GetIndex(e)]
		if prev and (o - prev):Length2D() < 280 then return true end
	end
	return run.airlock_entry ~= nil and (o - run.airlock_entry):Length2D() < 560
end

function plates.point_visible(o)
	if not o then return nil end
	local fow = FogOfWar
	if fow and fow.IsPointVisible then
		local ok, res = pcall(fow.IsPointVisible, o)
		if ok and type(res) == "boolean" then return res end
	end
	return nil
end

local function push_old_pt(list, o, min_sep)
	if not o then return end
	local sep = min_sep or 110
	for _, p in ipairs(list) do
		if (o.x - p.x) ^ 2 + (o.y - p.y) ^ 2 < sep * sep and math.abs((o.z or 0) - (p.z or 0)) < 120 then
			return
		end
	end
	list[#list + 1] = {x = o.x, y = o.y, z = o.z or 0}
end

function plates.is_old_point(o, rad)
	if not o then return false end
	local r2 = (rad or 210) ^ 2
	if run.old_npc_pts then
		for _, p in ipairs(run.old_npc_pts) do
			local dx, dy = o.x - p.x, o.y - p.y
			if dx * dx + dy * dy <= r2 and math.abs((o.z or 0) - p.z) < 160 then
				return true
			end
		end
	end
	if run.old_plate_pts then
		for _, p in ipairs(run.old_plate_pts) do
			local dx, dy = o.x - p.x, o.y - p.y
			if dx * dx + dy * dy <= 110 * 110 and math.abs((o.z or 0) - p.z) < 160 then
				return true
			end
		end
	end
	if run.old_al_pts then
		for _, p in ipairs(run.old_al_pts) do
			local dx, dy = o.x - p.x, o.y - p.y
			if dx * dx + dy * dy <= r2 and math.abs((o.z or 0) - p.z) < 820 then
				return true
			end
		end
	end
	return false
end

function plates.is_old_npc(npc)
	if not npc then return false end
	local o = Entity.GetAbsOrigin(npc)
	if not o then return false end
	if run.old_npcs then
		local old = run.old_npcs[Entity.GetIndex(npc)]
		if old and (o - old):Length2D() < 280 then return true end
	end
	if run.old_npc_pts then
		for _, p in ipairs(run.old_npc_pts) do
			local dx, dy = o.x - p.x, o.y - p.y
			if dx * dx + dy * dy <= 210 * 210 and math.abs((o.z or 0) - p.z) < 160 then
				return true
			end
		end
	end
	return false
end

