function sready.gather(hero, pos, anchor, opts)
	local t = now()
	local want_cannon = opts and opts.cannon
	sready.ref_pos = pos
	sready.mystery_mode = (opts and opts.mystery) == true
	sready.brawl_mode = (opts and opts.brawl) == true
	sready.rope_mode = (opts and opts.rope) == true
	sready.globe_mode = (opts and opts.globe) == true
	local rope_from_old = (opts and opts.rope) and run.stage_start_pos ~= nil and plates.is_old_point(run.stage_start_pos, 650)
	sready.exclude_start = (not run.in_airlock) and (not backstage_open()) and (rope_from_old or plates.start_is_old())
	sready.max_dz = 520
	local peers, ready_peers, still_peers = sready.update_peers(hero, t, opts)
	local strict = opts and opts.strict
	local out = {}
	local saw_signal = (#ready_peers > 0) or wants("StandOnPressurePlate")

	local individual_pads = false
	for i = 1, #ready_peers do
		for j = i + 1, #ready_peers do
			if (ready_peers[j].pos - ready_peers[i].pos):Length2D() > 120 then
				individual_pads = true
				break
			end
		end
		if individual_pads then break end
	end

	side.prune_fx(t)
	for _, pd in pairs(side.pads) do
		if pd.pos and (pd.pos - pos):Length2D() < 3800 and not sready.occupied(peers, pd.pos, 118) then
			saw_signal = true
			sready.push_pt(out, pd.pos, 1.15, nil, false, 85)
		end
	end

	local mbox_pts = {}
	for _, npc in ipairs(fight.world()) do
		if npc ~= hero and Entity.IsAlive(npc) and not Entity.IsDormant(npc) and not NPC.IsHero(npc) and not plates.is_old_npc(npc) then
			local name = (NPC.GetUnitName(npc) or ""):lower()
			local o = Entity.GetAbsOrigin(npc)
			local d = (o - pos):Length2D()
			if sready.mystery_mode and name == "npc_dota_dark_carnival_ringmaster_box" and d < 5200 then
				mbox_pts[#mbox_pts + 1] = o
			elseif d < 4200 then
				if want_cannon and (name:find("cannon", 1, true) or name:find("launcher", 1, true))
					and name ~= "npc_dota_dark_carnival_hero_cannonball"
					and not name:find("target", 1, true) and not name:find("duck", 1, true)
					and not name:find("ring", 1, true) and not name:find("balloon", 1, true)
					and not name:find("dummy", 1, true) then
					saw_signal = true
					if not sready.occupied(peers, o, 115) then
						sready.push_pt(out, o, 0.75, npc, true, 85)
					end
				elseif sready.is_button_unit(name) then
					saw_signal = true
					if not sready.occupied(peers, o, 118) then
						sready.push_pt(out, o, 1, npc, true, 85)
					end
				elseif name == "npc_dota_thinker" then
					local mod = (first_modifier(npc) or ""):lower()
					if mod:find("plate", 1, true) or mod:find("button", 1, true)
						or mod:find("start_pad", 1, true) or mod:find("ready_pad", 1, true)
						or mod:find("start_zone", 1, true) or (mod:find("ready", 1, true) and mod:find("dark_carnival", 1, true)) then
						saw_signal = true
						if not sready.occupied(peers, o, 118) then
							sready.push_pt(out, o, 1.35, nil, false, 85)
						end
					end
				end
			end
		end
	end

	local props = {}
	local _, _, team_c = plates.ally_info(hero)
	local all_props = plates.get_scene_lists()
	for _, e in ipairs(all_props) do
		if Entities.Contains(e) then
			local o = Entity.GetAbsOrigin(e)
			if (o - pos):Length2D() < 4600 then
				local m = sready.prop_model(e)
				props[#props + 1] = {pos = o, model = m}
				local is_cannon_prop = want_cannon and m ~= nil
					and (m:find("canival_cannon", 1, true) or m:find("cannon", 1, true) or m:find("launcher", 1, true))
					and not m:find("target", 1, true) and not m:find("duck", 1, true)
					and not m:find("ring", 1, true) and not m:find("balloon", 1, true)
					and not m:find("debris", 1, true) and not m:find("projectile", 1, true)
				if is_cannon_prop then
					saw_signal = true
					if not sready.occupied(peers, o, 110) then
						local stand_p = GridNav.IsTraversable(o) and o or spot.snap_walkable(o, 180)
						if stand_p then sready.push_pt(out, stand_p, 0.95, nil, false, 80) end
					end
				elseif sready.is_button_model(m) and (not strict or saw_signal or #still_peers >= 2) then
					local btn_old_r = sready.rope_mode and 560 or (sready.mystery_mode and 430 or 320)
					local btn_is_old = plates.is_old_point(o, btn_old_r)
						or (sready.exclude_start and run.stage_start_pos and (o - run.stage_start_pos):Length2D() < (sready.rope_mode and 560 or 200))
					if not btn_is_old then
						local occ = sready.occupied(peers, o, sready.brawl_mode and 105 or 90)
						if occ then
							saw_signal = true
						else
							local pad_ok = nil
							if sready.rope_mode and not GridNav.IsTraversable(o) then pad_ok = true end
							local b_prio = 1.5
							if sready.mystery_mode and #mbox_pts > 0 then
								local min_d2 = math.huge
								for _, bp in ipairs(mbox_pts) do
									local dx, dy = o.x - bp.x, o.y - bp.y
									local d2 = dx * dx + dy * dy
									if d2 < min_d2 then min_d2 = d2 end
								end
								if min_d2 <= 1450 * 1450 then
									b_prio = 0.75 + math.sqrt(min_d2) / 12000
								end
							end
							if #ready_peers > 0 then
								for _, rp in ipairs(ready_peers) do
									if math.abs((o.z or rp.pos.z) - rp.pos.z) <= 65 and (o - rp.pos):Length2D() <= 950 then
										b_prio = 0.40
										break
									end
								end
							elseif sready.mystery_mode and b_prio > 0.60 then
								if team_c and #peers >= 2 and math.abs((o.z or team_c.z) - team_c.z) <= 85 and (o - team_c):Length2D() <= 950 then
									b_prio = 0.55
								else
									for _, sp in ipairs(still_peers) do
										if math.abs((o.z or sp.pos.z) - sp.pos.z) <= 65 and (o - sp.pos):Length2D() <= 950 then
											b_prio = 0.55
											break
										end
									end
								end
							end
							if sready.push_pt(out, o, b_prio, nil, false, 80, pad_ok) then
								saw_signal = true
							end
						end
					end
				end
			end
		end
	end

	local learned_models = {}
	for _, rp in ipairs(ready_peers) do
		local best_d, best_m, best_z = 110, nil, rp.pos.z
		for _, pr in ipairs(props) do
			if pr.model and math.abs(pr.pos.z - rp.pos.z) <= 55 then
				local d = (pr.pos - rp.pos):Length2D()
				if d < best_d then best_d, best_m, best_z = d, pr.model, pr.pos.z end
			end
		end
		if best_m then learned_models[best_m] = best_z end
	end
	if not next(learned_models) and #still_peers >= 2 then
		local seen_m, seen_z = {}, {}
		for _, sp in ipairs(still_peers) do
			local best_d, best_m, best_z = 95, nil, sp.pos.z
			for _, pr in ipairs(props) do
				if pr.model and math.abs(pr.pos.z - sp.pos.z) <= 55 then
					local d = (pr.pos - sp.pos):Length2D()
					if d < best_d then best_d, best_m, best_z = d, pr.model, sp.pos.z end
				end
			end
			if best_m then
				seen_m[best_m] = (seen_m[best_m] or 0) + 1
				seen_z[best_m] = best_z
			end
		end
		for m, cnt in pairs(seen_m) do
			if cnt >= 2 then learned_models[m] = seen_z[m] end
		end
	end
	if next(learned_models) then
		local model_counts = {}
		for _, pr in ipairs(props) do
			local ref_z = pr.model and learned_models[pr.model]
			if ref_z and math.abs(pr.pos.z - ref_z) <= 60 then
				model_counts[pr.model] = (model_counts[pr.model] or 0) + 1
			end
		end
		for _, pr in ipairs(props) do
			local ref_z = pr.model and learned_models[pr.model]
			local cnt = pr.model and model_counts[pr.model] or 0
			if ref_z and cnt >= 2 and cnt <= 6 and math.abs(pr.pos.z - ref_z) <= 60 and not sready.occupied(peers, pr.pos, 90) then
				saw_signal = true
				sready.push_pt(out, pr.pos, 1.3, nil, false, 80)
			end
		end
	end

	if (opts and (opts.brawl or opts.quad_ok)) or wants("StandOnPressurePlate") then
		local by_m = {}
		local q_max_d = (opts and opts.brawl) and 3200 or 4400
		local q_near = sready.brawl_mode or sready.globe_mode
		local q_old_r = sready.rope_mode and 560 or (sready.mystery_mode and 430 or (q_near and 240 or (sready.exclude_start and 560 or 420)))
		local q_start_ban = sready.rope_mode and 560 or (sready.mystery_mode and 200 or (q_near and 160 or 560))
		for _, pr in ipairs(props) do
			if pr.model and math.abs(pr.pos.z - pos.z) <= 520 and (pr.pos - pos):Length2D() <= q_max_d
				and GridNav.IsTraversable(pr.pos) and not plates.is_old_point(pr.pos, q_old_r)
				and not (sready.exclude_start and run.stage_start_pos and (pr.pos - run.stage_start_pos):Length2D() < q_start_ban) then
				local g = by_m[pr.model]
				if not g then g = {}; by_m[pr.model] = g end
				g[#g + 1] = pr.pos
			end
		end
		local min_r = (opts and opts.brawl) and 240 or 75
		local min_e = (opts and opts.brawl) and 280 or 95
		for _, g in pairs(by_m) do
			if #g == 4 then
				local cx = (g[1].x + g[2].x + g[3].x + g[4].x) * 0.25
				local cy = (g[1].y + g[2].y + g[3].y + g[4].y) * 0.25
				local rmin, rmax = math.huge, 0
				local zmin, zmax = math.huge, -math.huge
				for _, p4 in ipairs(g) do
					local rd = math.sqrt((p4.x - cx) ^ 2 + (p4.y - cy) ^ 2)
					if rd < rmin then rmin = rd end
					if rd > rmax then rmax = rd end
					if p4.z < zmin then zmin = p4.z end
					if p4.z > zmax then zmax = p4.z end
				end
				if (zmax - zmin) <= 65 and rmin >= min_r and rmax <= 1550 and rmax <= rmin * 1.24 then
					local min_edge = math.huge
					for a = 1, 4 do
						for b = a + 1, 4 do
							local ed = (g[a] - g[b]):Length2D()
							if ed < min_edge then min_edge = ed end
						end
					end
					if min_edge >= min_e then
						saw_signal = true
						for _, p4 in ipairs(g) do
							if not sready.occupied(peers, p4, 92) then
								sready.push_pt(out, p4, 1.42, nil, false, 80)
							end
						end
					end
				end
			end
		end
	end

	if strict and not saw_signal then
		if opts and opts.rect_ok and #still_peers >= 3 then
			if sready.add_rect_extrapolation(out, still_peers, peers, props, 2.0) then
				table.sort(out, function(a, b)
					if math.abs(a.prio - b.prio) > 0.05 then return a.prio < b.prio end
					return (a.pos - pos):Length2D() < (b.pos - pos):Length2D()
				end)
				return out, true, peers, ready_peers
			end
		end
		return out, false, peers, ready_peers
	end

	if opts and opts.brawl then
		local brawl_o = sready.find_room_origin(hero, "brawl")
		if brawl_o then
			for _, off in ipairs(sready.MAP_OFFSETS.brawl.pts) do
				local pt = sready.offset_pt(brawl_o, off, pos.z)
				if math.abs((pt.z or pos.z) - pos.z) > 120 then pt = Vector(pt.x, pt.y, pos.z) end
				local best_pd, snap = 180, nil
				for _, pr in ipairs(props) do
					if sready.is_button_model(pr.model) and math.abs(pr.pos.z - pos.z) <= 260 then
						local pd = (pr.pos - pt):Length2D()
						if pd < best_pd then best_pd, snap = pd, pr.pos end
					end
				end
				local target = snap or pt
				local wp = GridNav.IsTraversable(target) and target or spot.snap_walkable(target, 160)
				if wp and not sready.occupied(peers, wp, 105) then
					saw_signal = true
					sready.push_pt(out, wp, snap and 1.38 or 1.75, nil, false, 80)
				end
			end
		end
		if run.last_ping and run.last_ping.pos and (t - (run.last_ping.at or 0)) < 18.0 then
			local lp = run.last_ping.pos
			if (lp - pos):Length2D() < 2800 and not sready.occupied(peers, lp, 95) then
				local best_pd, snap = 220, nil
				for _, pr in ipairs(props) do
					if math.abs(pr.pos.z - pos.z) <= 85 then
						local pd = (pr.pos - lp):Length2D()
						if pd < best_pd then best_pd, snap = pd, pr.pos end
					end
				end
				sready.push_pt(out, snap or Vector(lp.x, lp.y, pos.z), 1.60, nil, false, 80)
			end
		end
	end
	if opts and opts.rope then
		local rope_o = sready.find_room_origin(hero, "rope")
		if rope_o then
			for _, off in ipairs(sready.MAP_OFFSETS.rope.pts) do
				local pt = sready.rope_pt(rope_o, off, pos.z)
				local best_pd, snap = 160, nil
				for _, pr in ipairs(props) do
					if sready.is_button_model(pr.model) and math.abs(pr.pos.z - pt.z) <= 85 then
						local pd = (pr.pos - pt):Length2D()
						if pd < best_pd then best_pd, snap = pd, pr.pos end
					end
				end
				local target = snap or pt
				local wp = GridNav.IsTraversable(target) and target or spot.snap_walkable(target, 150)
				if wp and not sready.occupied(peers, wp, 86) then
					saw_signal = true
					sready.push_pt(out, wp, snap and 1.10 or 1.45, nil, false, 75)
				end
			end
		end
	end
	if not (opts and opts.rope) then
		if #ready_peers >= 3 then
			sready.add_rect_extrapolation(out, ready_peers, peers, props, 1.65)
		end
		if #still_peers >= 3 then
			sready.add_rect_extrapolation(out, still_peers, peers, props, #ready_peers > 0 and 1.9 or 2.8)
		elseif #ready_peers > 0 and #ready_peers + #still_peers >= 3 then
			local combo_peers, seen_u = {}, {}
			for _, rp in ipairs(ready_peers) do combo_peers[#combo_peers + 1] = rp; seen_u[rp.unit] = true end
			for _, sp in ipairs(still_peers) do if not seen_u[sp.unit] then combo_peers[#combo_peers + 1] = sp end end
			if #combo_peers >= 3 then
				sready.add_rect_extrapolation(out, combo_peers, peers, props, 1.85)
			end
		end
	end

	local ref_group = #ready_peers >= 2 and ready_peers or ((not (opts and opts.rope) and #still_peers >= 2) and still_peers or {})
	if #ref_group >= 2 then
		local line_prio = (opts and opts.rope and #ready_peers >= 2) and 0.85 or (#ready_peers >= 2 and 2.2 or 4.2)
		sready.add_line_extrapolation(out, ref_group, peers, line_prio)
	end

	local cl_avoid = sready.exclude_start and run.stage_start_pos or nil
	local cl_avoid_r = cl_avoid and (sready.mystery_mode and 220 or ((sready.brawl_mode or sready.rope_mode or sready.globe_mode) and 200 or 680)) or nil
	local has_good_btn = false
	for _, c in ipairs(out) do
		if c.prio <= 1.6 and (c.vis ~= false or sready.mystery_mode) then has_good_btn = true break end
	end
	if not has_good_btn then
		local cluster = plates.find_cluster(hero, (ready_peers[1] and ready_peers[1].pos) or anchor or team_c, 4600, cl_avoid, cl_avoid_r)
		if #cluster >= 3 then
			local base_p = (#ready_peers > 0) and 2.3 or (team_c and 3.1 or 3.8)
			for ci, pt in ipairs(cluster) do
				local occ = sready.occupied(peers, pt, 88)
				if not occ then
					sready.push_pt(out, pt, base_p + ci * 0.05, nil, false, 78)
				end
			end
		end
	end

	local hubs = {}
	if not has_good_btn and not (opts and opts.rope) then
		for _, rp in ipairs(ready_peers) do hubs[#hubs + 1] = {pos = rp.pos, p = 2.9} end
		if anchor then hubs[#hubs + 1] = {pos = anchor, p = 3.6} end
		if #hubs == 0 then
			for _, sp in ipairs(still_peers) do hubs[#hubs + 1] = {pos = sp.pos, p = 4.8} end
			if #hubs == 0 and team_c and (team_c - pos):Length2D() > 450 then
				hubs[#hubs + 1] = {pos = team_c, p = 5.2}
			end
		end
	end
	if #hubs > 0 then
		for _, pr in ipairs(props) do
			local pm = pr.model and pr.model:lower() or ""
			local skip_decor = pm:find("door", 1, true) or pm:find("filler", 1, true) or pm:find("pipe", 1, true)
				or pm:find("crumpy", 1, true) or pm:find("wagon", 1, true) or pm:find("closet", 1, true)
				or pm:find("banner", 1, true) or pm:find("fence", 1, true) or pm:find("wall", 1, true)
			if not skip_decor then
				local o = pr.pos
				for _, h in ipairs(hubs) do
					local d = (o - h.pos):Length2D()
					if d >= 80 and d <= 1650 and math.abs(o.z - h.pos.z) <= 65 then
						if not sready.occupied(peers, o, 88) then
							sready.push_pt(out, o, h.p + d / 2600, nil, false, 80)
						end
						break
					end
				end
			end
		end
	end

	if not has_good_btn and not (opts and opts.rope) then
		if not individual_pads and #ready_peers == 1 then
			sready.push_pt(out, ready_peers[1].pos, 8.8, nil, false, 70)
		end
		if anchor and not sready.occupied(peers, anchor, 88) then
			sready.push_pt(out, anchor, 5.6, nil, false, 70)
		end

		local center = (ready_peers[1] and ready_peers[1].pos) or anchor or (still_peers[1] and still_peers[1].pos)
		if center then
			for _, r in ipairs({180, 300, 440}) do
				for k = 0, 7 do
					local ang = k * math.pi / 4
					local pt = Vector(center.x + math.cos(ang) * r, center.y + math.sin(ang) * r, center.z)
					if not sready.occupied(peers, pt, 88) then
						sready.push_pt(out, pt, 7.2 + r / 500, nil, false, 95)
					end
				end
			end
		end
	end

	if opts and opts.rope and rope.dir_confirmed and rope.entry_airlock then
		local ral, inside = rope.entry_airlock, {}
		for _, c in ipairs(out) do
			if (c.pos.x - ral.x) * (rope.dir or 1) >= 420 and math.abs(c.pos.y - ral.y) <= 460 then inside[#inside + 1] = c end
		end
		out = inside
	end

	if opts and (opts.rope or opts.mystery) and #ready_peers > 0 then
		local filtered, max_rp_d = {}, opts.mystery and 1050 or 900
		for _, c in ipairs(out) do
			local near_rp = false
			for _, rp in ipairs(ready_peers) do
				if (c.pos - rp.pos):Length2D() <= max_rp_d then near_rp = true break end
			end
			local stale_entry = run.stage_start_pos and (c.pos - run.stage_start_pos):Length2D() < 360
				and (ready_peers[1].pos - run.stage_start_pos):Length2D() > 500
			if near_rp and not stale_entry then filtered[#filtered + 1] = c end
		end
		if #filtered > 0 then out = filtered end
	end

	table.sort(out, function(a, b)
		if sready.mystery_mode and a.prio ~= b.prio then return a.prio < b.prio end
		if (a.vis ~= false) ~= (b.vis ~= false) then return a.vis ~= false end
		if math.abs(a.prio - b.prio) > 0.05 then return a.prio < b.prio end
		return (a.pos - pos):Length2D() < (b.pos - pos):Length2D()
	end)
	return out, saw_signal or (#out > 0), peers, ready_peers
end

