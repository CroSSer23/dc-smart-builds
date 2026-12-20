local function contact(rx,ry,vx,vy,radius,duration,growth)
	local c=rx*rx+ry*ry-radius*radius
	if c<=0 then return 0 end
	local a,b=vx*vx+vy*vy,rx*vx+ry*vy
	if growth then a,b=a-growth*growth,b-radius*growth end
	if b>=0 and a>=0 then return nil end
	local disc=b*b-a*c
	if disc<0 then return nil end
	local denom=math.sqrt(disc)-b
	if denom>0 and c/denom<=duration then return c/denom end
end

function H.line_radius(h,along)
	if not h.ew then return h.w or 120 end
	local length=math.max(1,h.range or h.dist)
	local fraction=math.max(0,math.min(1,(length-h.dist+along)/length))
	return h.w+(h.ew-h.w)*fraction
end

local function eval_one(hz, px, py, t_eval, hull, recipient)
	local hx, hy = hz.x, hz.y
	if not hx or not hy then return false, 99, 0 end
	local sh = hz.sh

	if sh == "circle" or sh == "zone" or sh == "wheel_proj" then
		local rad = (hz.r or 200) + hull + (hz.wheel and H.WHEEL_PAD or 0)
		local dx, dy = px - hx, py - hy
		local d2 = dx * dx + dy * dy
		if d2 >= rad * rad then return false, 99, 0 end
		local dist = math.sqrt(d2)
		local tti = (sh == "zone" or not hz.t_hit or hz.t_hit <= 0) and 0 or math.max(0, hz.t_hit - t_eval)
		return true, tti, rad - dist

	elseif sh == "capsule" then
		local ux, uy = hz.ux or 1, hz.uy or 0
		local spd = hz.spd or 1000
		local total_d = hz.dist or 1200
		local is_static = (hz.layer == "cast" and not hz.whoopie) or hz.static_beam == true
		local traveled = is_static and 0 or math.max(0, (t_eval - (hz.t0 or t_eval)) * spd)
		if traveled > total_d + 120 then return false, 99, 0 end
		local rem = math.max(0, total_d - traveled)
		local cx, cy = hx + ux * traveled, hy + uy * traveled
		local rx, ry = px - cx, py - cy
		local proj = rx * ux + ry * uy

		local half_w = H.line_radius(hz,traveled+proj) + hull + (hz.wheel and H.WHEEL_PAD or 18)
		local back_lag = (is_static or hz.wheel or hz.layer == "cast") and 0 or math.min(75, spd * 0.16)
		local trail_cut = half_w + back_lag
		if proj < -trail_cut or proj > rem + half_w then return false, 99, 0 end
		local perp = math.abs(rx * (-uy) + ry * ux)
		if hz.depth then
			local depth=hz.depth+hull+18
			if perp>=half_w or proj < -depth-back_lag or proj>rem+depth then return false,99,0 end
			local arrival=math.max(0,(proj-depth)/spd)
			if arrival>2.0 then return false,99,0 end
			return true,arrival,half_w-perp
		elseif hz.ew and not is_static then
			local radius=H.line_radius(hz,traveled)+hull+18
			local growth=(hz.ew-hz.w)*spd/(hz.range or total_d)
			local hit=contact(proj,perp,-spd,0,radius,math.max(0,rem/spd),growth)
			if hit then return true,hit,math.max(0,half_w-perp) end
			if proj>=0 then return false,99,0 end
		end
		if perp > half_w or (perp == half_w and not hz.wheel) then return false, 99, 0 end
		local tti
		if is_static then
			tti = (hz.t_hit and hz.t_hit > 0) and math.max(0, hz.t_hit - t_eval) or 0
		else
			local chord = math.sqrt(math.max(0, half_w * half_w - perp * perp))
			if proj < -(chord + back_lag) or proj > rem + chord then return false, 99, 0 end
			tti = math.max(0, (proj - chord) / math.max(1, spd))
			if hz.whoopie and hz.layer=="cast" then
				tti=tti+math.max(0,hz.launch-t_eval)

				if tti>1.35 then return false,99,0 end
			end
			if hz.wheel and tti > H.WHEEL_LOOK then return false, 99, 0 end
		end
		return true, tti, half_w - perp

	elseif sh == "cone" then
		local rad = (hz.r or 500) + hull
		local dx, dy = px - hx, py - hy
		local d2 = dx * dx + dy * dy
		if d2 >= rad * rad then return false, 99, 0 end
		local dist = math.sqrt(d2)
		local fx, fy = hz.fx or 1, hz.fy or 0
		local dot = (dist > 1) and ((dx * fx + dy * fy) / dist) or 1
		local half_ang = (hz.ang or 0.65) + math.atan(hull / math.max(60, dist))
		if dot < math.cos(half_ang) then return false, 99, 0 end
		local ang_cur = math.acos(math.max(-1, math.min(1, dot)))
		local d_ang = math.max(0, half_ang - ang_cur) * math.max(80, dist)
		local d_out = math.min(rad - dist, d_ang + 20)
		local tti = math.max(0, (hz.t_hit or t_eval) - t_eval)
		return true, tti, d_out

	elseif sh == "donut" then
		local dx, dy = px - hx, py - hy
		local dist = math.sqrt(dx * dx + dy * dy)
		local max_r = (hz.r or 1200) + hull
		if dist > max_r then return false, 99, 0 end
		local spd = hz.spd or 750
		local wait = math.max(0,(hz.t0 or t_eval)-t_eval)
		local r_mid = math.max(0, (t_eval - (hz.t0 or t_eval)) * spd)
		local half_b = (hz.band or 220) * 0.5 + hull
		local r_in, r_out = math.max(0, r_mid - half_b), math.min(max_r, r_mid + half_b)
		if dist >= r_in and dist <= r_out then
			return true, wait, math.min(dist - r_in, r_out - dist) + 20
		elseif dist > r_out then
			local tti = wait + (dist - r_out) / math.max(100, spd)
			if tti <= 0.85 then
				return true, tti, half_b
			end
		end
		return false, 99, 0

	elseif sh == "moving_unit" then
		local vx, vy = hz.vx or 0, hz.vy or 0
		local lead = hz.lead or 0.4
		local elapsed = math.max(0, t_eval - (hz.t0 or t_eval))
		hx, hy = hx + vx * elapsed, hy + vy * elapsed
		local ex, ey = hx + vx * lead, hy + vy * lead
		local sx, sy = ex - hx, ey - hy
		local sl2 = sx * sx + sy * sy
		local frac = 0
		if sl2 > 4 then
			frac = ((px - hx) * sx + (py - hy) * sy) / sl2
			if frac < 0 then frac = 0 elseif frac > 1 then frac = 1 end
		end
		local cx, cy = hx + sx * frac, hy + sy * frac
		local dx, dy = px - cx, py - cy
		local rad = (hz.r or 180) + hull
		local d2 = dx * dx + dy * dy
		if d2 >= rad * rad then return false, 99, 0 end

		local speed2 = vx*vx+vy*vy
		local ax, ay = px-hx, py-hy
		local tti = 0
		if speed2 > 1 and ax*ax+ay*ay > rad*rad then
			local along = ax*vx+ay*vy
			local disc = along*along-speed2*(ax*ax+ay*ay-rad*rad)
			tti = math.max(0,(along-math.sqrt(math.max(0,disc)))/speed2)
		end
		return true, tti, rad - math.sqrt(d2)

	elseif sh == "tracking" then
		if hz.target_ent and hz.target_ent == (recipient or hero_ref) and hz.impact then
			local tti = hz.impact - t_eval
			if tti >= 0 and tti <= 1.2 then
				return true, tti, 0
			end
		end
		return false, 99, 0
	end
	return false, 99, 0
end

