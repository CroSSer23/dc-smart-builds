local function creep_crowd_penalty(cx, cy, hx, hy, enemies, is_ranged, hp_frac, pack, kiting, is_boss)
	if not enemies then return 0 end
	local pen = 0
	local near_m = 0
	local low_mul = (hp_frac and hp_frac < 0.55) and 1.45 or 1.0
	for i = 1, #enemies do
		local e = enemies[i]
		if not e.is_anchor then
			local dx, dy = cx - e.x, cy - e.y
			local d2 = dx * dx + dy * dy

			local pdx, pdy = cx - (e.px or e.x), cy - (e.py or e.y)
			local pd2 = pdx * pdx + pdy * pdy
			local min_d2 = math.min(d2, pd2)
			if e.elite_range and min_d2 < e.elite_range ^ 2 then
				local weight = is_ranged and 650 or 175
				pen = pen - weight * (1 - math.sqrt(min_d2) / e.elite_range) * low_mul
			end
			if not e.ranged then
				local safe_r
				if e.enraged then
					safe_r = is_ranged and 640 or 540
				elseif is_ranged then
					safe_r = math.max(e.heavy and 440 or 350, (e.reach or 175) + (e.heavy and 210 or 155))
				else
					safe_r = math.max(185, (e.reach or 165) + 45)
				end
				if min_d2 < safe_r * safe_r then
					near_m = near_m + 1
					local d = math.sqrt(min_d2)
					local dep = (safe_r - d) / safe_r
					local hmul = e.enraged and 2.1 or (e.heavy and 1.55 or 1.0)
					if is_ranged or e.enraged then
						pen = pen - (540 * dep + (d < (e.enraged and 380 or 220) and 480 or 0)) * low_mul * hmul
					else
						if near_m >= 3 or (hp_frac and hp_frac < 0.45) then
							pen = pen - (340 * dep + (d < 130 and 220 or 0)) * low_mul * hmul
						else
							pen = pen - 85 * dep
						end
					end
				end
			elseif is_ranged then

				if min_d2 < 310 * 310 then
					pen = pen - 380 * (1 - math.sqrt(min_d2) / 310) * low_mul
				end
			end

			if e.channeling and e.fx and d2 > 16 and d2 < 740 * 740 then
				local d = math.sqrt(d2)
				local dot = (dx * e.fx + dy * e.fy) / d
				if dot > 0.70 then
					pen = pen - 950 * (dot - 0.65) / 0.35
				end
			end

			if (e.ready_cone_r or 0) > 0 and e.fx and d2 > 16 and d2 < (e.ready_cone_r * e.ready_cone_r) then
				local d = math.sqrt(d2)
				local dot = (dx * e.fx + dy * e.fy) / d
				if dot > 0.52 then
					local enr_w = e.enraged and 1150 or 680
					pen = pen - enr_w * ((dot - 0.50) / 0.50) * (1 - 0.35 * d / e.ready_cone_r)
				elseif dot < 0.15 and not e.enraged then
					pen = pen + 190
				end
			end
		end
	end

	if near_m >= 3 then
		pen = pen - (near_m - 2) * (is_ranged and 400 or 260) * low_mul
	end

	if is_ranged and not is_boss and pack and hx and hy and (kiting or pack.w >= 2.2 or pack.has_heavy) then
		local d0 = math.sqrt((hx - pack.x)^2 + (hy - pack.y)^2)
		local d1 = math.sqrt((cx - pack.x)^2 + (cy - pack.y)^2)
		local delta = d1 - d0
		if delta < -25 then
			pen = pen + math.max(-900, delta * (kiting and 3.6 or 2.6)) * low_mul
		elseif delta > 25 then
			pen = pen + math.min(340, delta * (kiting and 1.35 or 0.75))
		end
	end
	return pen
end

local function segment_bodyblocked(hx, hy, cx, cy, hero_hull, blockers)
	if not blockers then return false end
	local sx, sy = cx - hx, cy - hy
	local sl2 = sx * sx + sy * sy
	if sl2 < 100 then return false end
	for i = 1, #blockers do
		local b = blockers[i]
		local frac = ((b.x - hx) * sx + (b.y - hy) * sy) / sl2
		if frac > 0 then
			frac = math.min(1, frac)
			local px, py = hx + sx * frac, hy + sy * frac
			local dx, dy = b.x - px, b.y - py
			local rad = hero_hull + b.r + 12
			if dx * dx + dy * dy < rad * rad then
				return true
			end
		end
	end
	return false
end

local function nearest_spotlight(hx, hy)
	local szs = HAZ.safe_zones and HAZ.safe_zones() or nil
	if not (szs and #szs > 0) then return nil, 99999 end
	local best, best_d, best_cost = nil, 99999, math.huge
	for i = 1, #szs do
		local sz = szs[i]
		if sz.x and sz.y then
			local dx, dy = hx - sz.x, hy - sz.y
			local d = math.sqrt(dx * dx + dy * dy)
			local cost = d
			if #szs > 1 then
				local x, y = dx - (sz.vx or 0) * 0.20, dy - (sz.vy or 0) * 0.20
				cost = 0.55 * d + 0.45 * math.sqrt(x * x + y * y)
				if d > (sz.r or 305) - 45 then cost = cost + 160 end
				if sz == D.light_source then cost = cost - 48 end
			end
			if cost < best_cost then best_cost, best_d, best = cost, d, sz end
		end
	end
	return best, best_d
end

local function light_core(sz,hero)
	local hp=hero_defenses(hero).hp_frac
	if hp<0.42 then return math.max(45,math.min(65,(sz.r or 305)*0.27)) end
	if not NPC.IsRanged(hero) then
		if (sz.vx or 0)^2+(sz.vy or 0)^2>45^2 then return math.max(45,math.min(128,(sz.r or 305)*0.43)) end
		return math.max(45,(sz.r or 305)-math.max(64,(NPC.GetHullRadius(hero) or 24)+42))
	end
	if hp>=0.58 and (sz.vx or 0)^2+(sz.vy or 0)^2<=45^2 then return math.max(45,(sz.r or 305)-math.max(92,(NPC.GetHullRadius(hero) or 24)+68)) end
	return math.max(45,math.min(100,(sz.r or 305)*0.32))
end

