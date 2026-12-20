function sready.post_round_loot(hero, pos)
	if hp_frac(hero) <= 0.35 then return false end
	if #fight.enemies(hero, pos, 550) > 0 then return false end
	local t = now()
	side.post_loot_since = side.post_loot_since or t
	if t - side.post_loot_since > 5.5 then return false end
	local drop, info = nearest_pickup(hero, 1500, {fast = true, coins_only = true, safe_only = true, include_physical = true, check_path = true})
	if drop and info then
		if plates.approach_pickup(hero, drop, info, 2.8) then
			set_task("sideshow", "loot coins")
			return true
		end
	end
	local rewards = side.scan_pickups_and_hazards(hero, pos, 1400)
	if rewards and #rewards > 0 then
		local best_r = rewards[1]
		if best_r and best_r.pos and (best_r.val or 0) >= 35 and plates.near_path_ok(pos, best_r.pos, 110) then
			set_task("sideshow", "loot coins")
			walk_to(best_r.pos, false)
			return true
		end
	end
	return false
end

function sready.add_rect_extrapolation(out, group, peers, props, prio)
	if #group < 3 then return false end
	local added = false
	for i = 1, #group do
		for j = i + 1, #group do
			for k = j + 1, #group do
				local pts = {group[i].pos, group[j].pos, group[k].pos}
				for ci = 1, 3 do
					local c = pts[ci]
					local a = pts[ci == 1 and 2 or 1]
					local b = pts[ci == 3 and 2 or 3]
					if math.abs(a.z - c.z) <= 65 and math.abs(b.z - c.z) <= 65 then
						local dax, day = a.x - c.x, a.y - c.y
						local dbx, dby = b.x - c.x, b.y - c.y
						local la = math.sqrt(dax * dax + day * day)
						local lb = math.sqrt(dbx * dbx + dby * dby)
						if la >= 95 and la <= 1900 and lb >= 95 and lb <= 1900 then
							local cos_ang = (dax * dbx + day * dby) / (la * lb)
							if math.abs(cos_ang) <= 0.40 then
								local dpt = Vector(a.x + b.x - c.x, a.y + b.y - c.y, (a.z + b.z) * 0.5)
								local best_pd, snap = 280, nil
								for _, pr in ipairs(props) do
									if math.abs(pr.pos.z - dpt.z) <= 65 then
										local pd = (pr.pos - dpt):Length2D()
										if pd < best_pd then best_pd, snap = pd, pr.pos end
									end
								end
								local target = snap or dpt
								if not sready.occupied(peers, target, 95) then
									local score = prio + math.abs(cos_ang) * 0.5 - (snap and 0.15 or 0)
									sready.push_pt(out, target, score, nil, false, 85)
									added = true
								end
							end
						end
					end
				end
			end
		end
	end
	return added
end

function sready.add_line_extrapolation(out, group, peers, prio)
	if #group < 2 then return end
	local best_d, a, b = math.huge, nil, nil
	for i = 1, #group do
		for j = i + 1, #group do
			local d = (group[j].pos - group[i].pos):Length2D()
			if d >= 90 and d <= 480 and d < best_d then
				best_d, a, b = d, group[i].pos, group[j].pos
			end
		end
	end
	if not a then return end
	local dx, dy = b.x - a.x, b.y - a.y
	local z = a.z
	if best_d >= 250 then
		local mid = Vector((a.x + b.x) * 0.5, (a.y + b.y) * 0.5, z)
		if not sready.occupied(peers, mid, 80) then sready.push_pt(out, mid, prio, nil, false, 75) end
	end
	for _, k in ipairs({-1, 2, -2, 3}) do
		local p = Vector(a.x + dx * k, a.y + dy * k, z)
		if not sready.occupied(peers, p, 80) then sready.push_pt(out, p, prio + math.abs(k) * 0.1, nil, false, 75) end
	end
	if best_d >= 95 and best_d <= 440 then
		local px, py = -dy, dx
		for _, pt in ipairs({
			Vector(a.x + px, a.y + py, z),
			Vector(a.x - px, a.y - py, z),
			Vector(b.x + px, b.y + py, z),
			Vector(b.x - px, b.y - py, z),
			Vector((a.x + b.x) * 0.5 + px * 0.5, (a.y + b.y) * 0.5 + py * 0.5, z),
			Vector((a.x + b.x) * 0.5 - px * 0.5, (a.y + b.y) * 0.5 - py * 0.5, z),
		}) do
			if not sready.occupied(peers, pt, 80) then
				sready.push_pt(out, pt, prio + 0.08, nil, false, 75)
			end
		end
	end
end

