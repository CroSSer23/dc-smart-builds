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

function H.fire_width(h,along)
	return h.w+0.4142*math.max(0,math.min(h.dist,along))
end


function H.fire_gap(h,x,y,hull)
	local dx,dy=x-h.x,y-h.y
	local reach=h.dist+h.w+hull+18
	local r2=dx*dx+dy*dy
	if r2>(reach+125)^2 then return 125 end
	local a=dx*h.ux+dy*h.uy
	local side=math.abs(dy*h.ux-dx*h.uy)-H.fire_width(h,a)-hull-18
	return math.max(side*0.924,-a-h.w-hull-18,math.sqrt(r2)-reach)
end

local function ball_contact(x,y,vx,vy,r,dt,cap)
	if r>=cap then return contact(x,y,vx,vy,cap,dt) end
	local span=math.min(dt,(cap-r)/25)
	local hit=contact(x,y,vx,vy,r,span,25)
	if hit or span>=dt then return hit end
	local late=contact(x+vx*span,y+vy*span,vx,vy,cap,dt-span)
	if late then return span+late end
end


local function eval_one(hz, px, py, t_eval, hull, recipient)
	local hx, hy = hz.x, hz.y
	if not hx or not hy or (hz.gaoler and t_eval>=hz.ends)
		or (not hz.gaoler and hz.t_exp and t_eval>=hz.t_exp and (hz.sh=="zone"
			or (hz.sh=="circle" and hz.layer~="cast" and not hz.landing and hz.exact_tti))) then return false,99,0 end
	local sh = hz.sh

	if hz.time_field then
		local g=H.escape.time_gap(hz,px,py,hull)
		if g<=0 then return true,0,-g end
		return false,99,0
	end
	if sh == "circle" or sh == "zone" or sh == "wheel_proj" then
		local rad = (hz.gaoler and H.escape.shock_radius(hz,t_eval) or hz.r or 200) + hull + (hz.wheel and H.WHEEL_PAD or 0)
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
		local is_static = (hz.layer == "cast" and not hz.windup and not hz.whoopie) or hz.static_beam == true
		local traveled = is_static and 0 or math.max(0, (t_eval - (hz.t0 or t_eval)) * spd)
		if traveled > total_d + (hz.wheel and 0 or 120) then return false, 99, 0 end
		local rem = math.max(0, total_d - traveled)
		local cx, cy = hx + ux * traveled, hy + uy * traveled
		local rx, ry = px - cx, py - cy
		local proj = rx * ux + ry * uy
		if hz.flame and rx*rx+ry*ry>(total_d+hz.w+hull+18)^2 then return false,99,0 end
		local half_w = (hz.flame and t_eval>=(hz.t_hit or 0) and H.fire_width(hz,proj)
			or H.line_radius(hz,traveled+proj)) + hull + (hz.wheel and H.WHEEL_PAD or 18)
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
			if hz.cog_speed then
				local over=math.max(0,-proj,proj-rem)
				if over*over+perp*perp>half_w*half_w then return false,99,0 end
			end
			tti = (hz.t_hit and hz.t_hit > 0) and math.max(0, hz.t_hit - t_eval) or 0
		else
			local chord = math.sqrt(math.max(0, half_w * half_w - perp * perp))
			if proj < -(chord + back_lag) or proj > rem + chord then return false, 99, 0 end
			tti = math.max(0, (proj - chord) / math.max(1, spd))
			if hz.slide or hz.windup or (hz.whoopie and hz.layer=="cast") then
				tti=tti+math.max(0,hz.launch-t_eval)
				if tti>1.35 then return false,99,0 end
			end
			if hz.wheel and tti > H.WHEEL_LOOK then return false, 99, 0 end
		end
		return true, tti, half_w - perp

	elseif sh == "cone" then
		if hz.bubble_lane or H.escape.cleave(hz) then
			local gap=H.escape.cleave_gap(hz,px,py,hull)
			if gap>=0 then return false,99,0 end
			return true,math.max(0,(hz.t_hit or t_eval)-t_eval),-gap
		end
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
		if hz.bounce then
			lead=lead-elapsed
			if lead<=0 then return false,99,0 end
		end
		hx, hy = hx + vx * elapsed, hy + vy * elapsed
		if hz.rolling then
			local life=math.min(lead,(hz.t_exp or t_eval+lead)-t_eval)
			if life<=0 then return false,99,0 end
			local rad=(hz.r or 220)+hull+elapsed*25
			local cap=math.max(320,hz.r or 0)+hull
			local rx,ry=px-hx,py-hy
			local hit=ball_contact(rx,ry,-vx,-vy,rad,life,cap)
			if not hit then return false,99,0 end
			local near=math.max(hit,math.min(life,(rx*vx+ry*vy)/math.max(1,vx*vx+vy*vy)))
			return true,hit,math.max(0,math.min(cap,rad+25*near)-math.sqrt((rx-vx*near)^2+(ry-vy*near)^2))
		end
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

function H.imminent_hits(unit,x,y,t,hull)
	local hits
	for i=1,#active_list do
		local h=active_list[i]
		local kv=h.ability_name and KV_ABILITIES[h.ability_name]
		local damage=kv and kv.dmax and math.min(h.dmax or kv.dmax,kv.dmax)
		if (damage or h.hp_pct) and (h.dt=="phys" or h.dt=="magic" or h.dt=="pure")
			and not (h.precaution or h.sh=="zone" or h.wheel_warning or h.predicted)
			and (not h.target_ent or h.target_ent==unit)
			and (not h.t_exp or t<h.t_exp) then
			local dt
			if h.sh=="tracking" and h.target_ent==unit and h.impact then dt=h.impact-t
			elseif h.exact_tti and (h.layer=="lin" or h.sh=="circle" or (h.wheel and h.sh=="capsule")) then
				local pad=h.wheel and H.WHEEL_PAD or (h.layer=="lin" and 18 or 0)
				local hit,eta=eval_one(h,x,y,t,hull-pad)
				if hit then dt=eta end
			end
			if dt and dt>0 and dt<=0.55 then
				hits=hits or {}
				local k=#hits+1
				while k>1 and hits[k-1].tti>dt do hits[k]=hits[k-1];k=k-1 end
				hits[k]={h=h,tti=dt,damage=damage}
			end
		end
	end
	return hits
end

function H.ball_ahead(x,y,tx,ty,t,ms,hull,turn,lag)
	if not in_cogliacci() then return false end
	local dx,dy=tx-x,ty-y
	local walk=math.sqrt(dx*dx+dy*dy)/math.max(1,ms)
	if walk<0.01 then return false end
	for _,m in pairs(moving_ents) do
		if m.spec.ground_only and m.ground_since and t>=m.pt and t-m.pt<0.12 then
			local vx,vy=m.vx,m.vy
			local age=t-m.ground_since
			local rx,ry=m.px-x,m.py-y
			local v2=vx*vx+vy*vy
			if age>=0 and age<(v2>=300^2 and 0.085 or 0.22) and v2>=100^2
				and rx*dx+ry*dy>0 and rx*vx+ry*vy<0 then
				local radius=(m.spec.r or 210)+hull
				for i=0,1 do
					local start=t-m.pt+turn+i*lag
					if contact(rx+vx*start,ry+vy*start,vx-dx/walk,vy-dy/walk,radius,math.min(walk,0.85)) then
						return true
					end
				end
			end
		end
	end
	return false
end
