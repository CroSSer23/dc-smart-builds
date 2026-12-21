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

local function crossing_cost(blockers, x, y, dx, dy, walk, delay, hull)
	if not blockers or walk < 0.04 or delay >= 0.45 then return 0 end
	local stop = math.min(walk, 0.45 - delay)
	for i = 1, #blockers do
		local b = blockers[i]
		if b.vx * b.vx + b.vy * b.vy > 80 ^ 2 then
			local rx, ry = b.x - x + b.vx * delay, b.y - y + b.vy * delay
			local vx, vy = b.vx - dx / walk, b.vy - dy / walk
			local tc = -(rx * vx + ry * vy) / math.max(1, vx * vx + vy * vy)
			if tc > 0 then
				tc = math.min(stop, tc)
				if (rx + tc * vx) ^ 2 + (ry + tc * vy) ^ 2 < (hull + b.r + 8) ^ 2 then return 1250 end
			end
		end
	end
	return 0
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

local function spotlight_lead(sz)
	local sr = math.max(65, (sz.r or 305) - 54)
	local ox, oy = (sz.vx or 0) * 0.28, (sz.vy or 0) * 0.28
	local ol = math.sqrt(ox * ox + oy * oy)
	local cap = sr * 0.42
	if ol > cap and ol > 0.001 then
		ox, oy = ox * (cap / ol), oy * (cap / ol)
	end
	return sz.x + ox, sz.y + oy, sr
end

local function pugna_gaps(add,hx,hy,hull,t,pri)
	local waves = {}
	for _,h in ipairs(HAZ.active_list()) do
		if h.pugna_ray then
			local wave
			for _,g in ipairs(waves) do
				if math.abs(g.t-h.launch)<0.20 and (g.x-h.ox)^2+(g.y-h.oy)^2<100^2 then wave=g; break end
			end
			if not wave then
				wave={x=h.ox,y=h.oy,t=h.launch,w=h.w,speed=h.spd}
				waves[#waves+1]=wave
			end
			wave[#wave+1]=math.atan(h.uy,h.ux)
		end
	end

	local count=#waves
	local sampled_x,sampled_y
	for i=1,count do
		local a=waves[i]
		for k=i+1,count do
			local b=waves[k]
			if (a.x-b.x)^2+(a.y-b.y)^2<48^2 and math.abs(a.t-b.t)<1.9 then
				local pair={x=a.x,y=a.y,t=math.min(a.t,b.t),w=math.max(a.w,b.w),speed=a.speed,pair=true}
				for _,angle in ipairs(a) do pair[#pair+1]=angle end
				for _,angle in ipairs(b) do pair[#pair+1]=angle end
				waves[#waves+1]=pair
			end
		end
	end
	for _,g in ipairs(waves) do
		local dx,dy=hx-g.x,hy-g.y
		local d=math.sqrt(dx*dx+dy*dy)
		if #g>=2 and (t-g.t)*g.speed<d+g.w+hull+90 then
			table.sort(g)
			if d>1 and not g.pair and (g.x~=sampled_x or g.y~=sampled_y) then
				sampled_x,sampled_y=g.x,g.y
				for _,side in ipairs({-1,1}) do
					for _,step in ipairs({90,165,255}) do
						add(hx-side*step*dy/d,hy+side*step*dx/d,260)
					end
				end
				for _,dr in ipairs({-240,-110,120,320}) do
					add(hx+dr*dx/d,hy+dr*dy/d,100)
				end
			end
			for i,a in ipairs(g) do
				local b=g[i+1] or g[1]+2*math.pi
				local half=math.min(math.pi/2,(b-a)/2)
				if g.pair and half>0.15 then
					local mid=(a+b)/2
					local r=math.max(d,(g.w+hull+31)/math.sin(half))
					local x,y=g.x+r*math.cos(mid),g.y+r*math.sin(mid)
					if (x-hx)^2+(y-hy)^2<=650^2 then add(x,y,940) end
				elseif not g.pair and half>0.08 then
					local clear=g.w+hull+18
					local r=math.max(d,(clear+36)/math.sin(half))
					if pri.pugna_warning then r=math.max(r,pri.r+hull+54) end
					local mid=(a+b)/2
					local bearing=math.atan(dy,dx)
					local delta=math.atan(math.sin(bearing-mid),math.cos(bearing-mid))
					local slack=math.max(0,(b-a)/2-math.asin((clear+34)/r))
					local near=mid+math.max(-slack,math.min(slack,delta))
					for _,angle in ipairs({mid,near}) do
						local x,y=g.x+r*math.cos(angle),g.y+r*math.sin(angle)
						if (x-hx)^2+(y-hy)^2<=700^2 then
							add(x,y,880)
							add(x+240*math.cos(angle),y+240*math.sin(angle),320)
						end
					end
				end
			end
		end
	end
end

