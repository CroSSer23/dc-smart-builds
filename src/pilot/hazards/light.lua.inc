local function in_light(x,y,dt)
	local t_lead = dt or 0
	for i=1,#safe_zones do
		local z = safe_zones[i]
		local zx = z.x + (z.vx or 0) * t_lead
		local zy = z.y + (z.vy or 0) * t_lead
		if (x-zx)^2 + (y-zy)^2 <= math.max(80,(z.r or 305)-42)^2 then return true end
	end
	return false
end

function H.landing_in_light(x,y,dt)
	return #safe_zones==0 or (in_light(x,y,math.min(0.65,dt))
		and in_light(x,y,math.min(0.75,dt+0.18)))
end

function H.eval_segment(x0, y0, x1, y1, t0, ms, filter_fn, turn, wheels)
	turn = turn or 0
	local dx, dy = x1-x0, y1-y0
	local dist = math.sqrt(dx*dx+dy*dy)
	local walk = dist / math.max(1, ms or 350)
	local arrive = turn + walk
	local lag = wheels and wheels.lag or 0
	local steps = math.max(2, math.min(32, math.ceil(dist/40)))
	local hull = (wheels and wheels.hull) or hero_hull or 24
	local seg = {max_danger=0, end_danger=0, end_tti=99, imminent_mid=false,
		max_tier=0, min_tti=99, outside_safe=false, exposure=0}
	if #safe_zones > 0 then

		local entered = in_light(x0,y0,0)
		for k=1,steps do
			local frac = k/steps
			local dt_s = math.min(0.65, turn + walk*frac)
			local inside = in_light(x0+dx*frac,y0+dy*frac,dt_s)
			if entered and not inside then seg.imminent_mid,seg.other_hit = true,true end
			entered = inside
		end
		seg.outside_safe = not entered
	end
	for i=1,#active_list do
		local h = active_list[i]
		if h.x and h.y and h.sh ~= "tracking" then
			local impact, at_end, exposure, gap
			if h.wheel and h.sh == "capsule" then
				impact,gap = wheel_contact(h,x0,y0,dx,dy,t0,turn,walk,hull,lag,wheels and wheels.look)
				at_end = impact and impact >= arrive
			elseif h.sh == "zone" or h.sh == "circle" or h.sh == "wheel_proj"
				or (h.sh == "moving_unit" and (h.lead == 0 or ((h.vx or 0)^2+(h.vy or 0)^2 < 1))) then
				local spare
				impact,at_end,exposure,spare = area_contact(h,x0,y0,dx,dy,t0,turn,walk,hull,lag)
				if spare and (not filter_fn or filter_fn(h,h.t_hit-t0)) then
					seg.blast_slack=math.min(seg.blast_slack or math.huge,spare)
				end
			elseif h.sh == "moving_unit" or (h.sh == "capsule" and (h.layer ~= "cast" or h.whoopie) and not h.static_beam) then
				impact = moving_contact(h,x0,y0,dx,dy,t0,turn,walk,hull,lag)
				at_end = impact and impact >= arrive
				if h.roshan then

					local disk,stop,leaving=area_contact(h,x0,y0,dx,dy,t0,turn,walk,hull,lag)
					local lead=math.min(arrive,h.lead or 0)
					local ex,ey=x1-h.x-(h.vx or 0)*lead,y1-h.y-(h.vy or 0)*lead
					if ex*ex+ey*ey<=((h.r or 180)+hull)^2 then

						impact,at_end=impact or disk or arrive,true
					elseif leaving then

						impact,at_end,exposure=nil,false,leaving
					elseif disk then
						impact,at_end=math.min(impact or disk,disk),at_end or stop
					end
				end
			else
				local delay = math.max(0,(h.t_hit or 0)-t0)
				local initial = eval_one(h,x0,y0,t0,hull) and delay == 0
				local escaping = initial

				if delay > 0 and delay <= arrive then
					local f = math.max(0,math.min(1,(delay-turn)/math.max(0.001,walk)))
					if eval_one(h,x0+dx*f,y0+dy*f,t0+delay,hull) then impact = delay end
				end
				for k=1,steps do
					local dt = turn + walk*k/steps
					local hit, tti = eval_one(h,x0+dx*k/steps,y0+dy*k/steps,t0+dt,hull)
					if not hit then
						escaping = false
					elseif tti <= 0.001 then
						if escaping then
							exposure = dt
						elseif not impact or dt < impact then
							impact = dt
						end
					end
					if k == steps and hit and (h.sh ~= "donut" or tti <= 0.50) then
						at_end = true
						impact = impact or (dt+tti)
					end
				end
				if h.sh == "donut" then
					for j=1,2 do
						local dt = arrive + j*0.25
						local hit, tti = eval_one(h,x1,y1,t0+dt,hull)
						if hit and tti == 0 then at_end = true; impact = impact or dt end
					end
				end
			end
			if at_end and impact and filter_fn and impact < arrive and not filter_fn(h,impact) then

				impact = arrive
			end
			if exposure and (not filter_fn or filter_fn(h,exposure)) then

				if h.pie_size and h.eta and h.eta>=t0 then
					local slack=h.eta-t0-exposure-lag-0.08
					seg.pie_slack=math.min(seg.pie_slack or math.huge,slack)
				end
				seg.exposure = math.max(seg.exposure,exposure)
			end
			local relevant = (impact or gap) and (not filter_fn or filter_fn(h,impact or arrive))
			if gap and relevant then
				seg.wheel_gap = math.min(seg.wheel_gap or H.WHEEL_GAP,gap)
				if impact and wheels and wheels.safe_only then

					seg.imminent_mid = true
					return seg
				end
			end
			if impact and relevant then
				if h.roshan or h.acid_pool or h.label=="gaoler_shock" then seg.live_area=true end
				if h.landing then seg.landing = true end
				if h.nether_pre then seg.blast_hit = true end
				if h.bounce then seg.bounce = true end
				if h.guarded then seg.guarded = true end
				if h.wheel then seg.wheel_hits = (seg.wheel_hits or 0)+1 end
				if h.label == "elite_meteoric_target" or h.label == "elite_meteoric" then seg.meteor_late = true end
				if not gap then seg.other_hit = true end
				local w = h.t == TIER_LETHAL and 3 or (h.t == TIER_HEAVY and 1.8 or 0.9)
				if h.cc then w = math.max(w,2.2) end
				seg.max_danger = math.max(seg.max_danger,w)
				seg.max_tier = math.max(seg.max_tier,h.t)
				if impact < seg.min_tti then
					seg.min_tti,seg.first_hit = impact,h
				end
				if impact < arrive then seg.imminent_mid = true end
				if at_end then
					seg.end_danger = math.max(seg.end_danger,w)
					seg.end_tti = math.min(seg.end_tti,math.max(0,impact-arrive))
				end
			end
		end
	end
	return seg
end

