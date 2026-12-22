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
			local impact, at_end, exposure, gap, clearance
			if h.sh=="wheel_proj" and wheels and wheels.forecast_hold and not seg.wheel_hits
				and (not h.t_exp or h.t_exp>t0) then
				local lane=H.wheel_forecast(h,t0)
				if lane and (not filter_fn or filter_fn(lane,lane.t0-t0))
					and H.forecast_crossing(lane,x0,y0,dx,dy,t0,turn,walk,hull,lag,wheels.forecast_hold) then
					seg.wheel_hits=1
					seg.forecast_hit=true
				end
			end
			if h.swipe_reach or h.trample or ((h.spire or h.frost_aura) and h.vx and h.vy) then
				impact,at_end,exposure,clearance=H.escape.sweep(h,x0,y0,dx,dy,t0,turn,walk,hull,lag)
			elseif h.time_field then
				impact,at_end,exposure,clearance=H.escape.time_path(h,x0,y0,dx,dy,t0,turn,walk,hull,lag)
			elseif h.gaoler then
				impact,at_end,exposure=H.escape.shock_contact(h,x0,y0,dx,dy,t0,turn,walk,hull,lag)
			elseif H.escape.cleave(h) and h.t_hit and h.t_hit+(h.sweep_pad and 0.10 or 0)>=t0 then
				local eta=math.max(0,h.t_hit-t0)
				if not filter_fn or filter_fn(h,eta) then
					local latency=(wheels and wheels.straight) and math.min(lag,0.025) or lag
					local f=math.max(0,math.min(1,(eta-turn-latency-0.02)/math.max(0.001,walk)))
					local g=H.escape.cleave_gap(h,x0+dx*f,y0+dy*f,hull)
					if h.sweep_pad then
						local last=math.max(0,math.min(1,(h.t_hit+0.10-t0-turn-latency)/math.max(0.001,walk)))
						g=math.min(g,H.escape.cleave_gap(h,x0+dx*last,y0+dy*last,hull))
					end
					if g<100 then seg.cleave_gap=math.min(seg.cleave_gap or 100,g) end
					if g<0 then
						impact=eta
						at_end=H.escape.cleave_gap(h,x1,y1,hull)<0
						if not at_end then seg.imminent_mid=true end
					end
				end
			elseif h.wheel and h.sh == "capsule" then
				impact,gap = wheel_contact(h,x0,y0,dx,dy,t0,turn,walk,hull,lag,wheels and wheels.look,wheels and wheels.transit)
				if wheels and wheels.other_ms and walk>0 then
					local earlier,margin=wheel_contact(h,x0,y0,dx,dy,t0,turn,dist/wheels.other_ms,hull,lag,wheels.look,wheels.transit)
					if earlier and (not impact or earlier<impact) then impact=earlier end
					if margin and (not gap or margin<gap) then gap=margin end
				end
				at_end = impact and impact >= arrive
			elseif h.sh == "zone" or h.sh == "circle" or h.sh == "wheel_proj"
				or (h.sh == "moving_unit" and not h.rolling and (h.lead == 0 or ((h.vx or 0)^2+(h.vy or 0)^2 < 1))) then
				if (h.bounce or h.flop or h.lob or h.hammer or h.landing=="smash" or h.landing=="frog") and h.landing and (not filter_fn or filter_fn(h,math.max(0,(h.eta or t0)-t0))) then
					local g=H.escape.impact_gap(h,x0,y0,dx,dy,t0,turn,walk,hull,lag,wheels and wheels.dot)
					if g then seg.bounce_gap=math.min(seg.bounce_gap or 128,g) end
				end
				local spare
				local travel=walk
				if h.jelly and wheels and wheels.other_ms and wheels.other_ms>0 then
					travel=math.max(walk,dist/wheels.other_ms)
				end
				impact,at_end,exposure,spare = area_contact(h,x0,y0,dx,dy,t0,turn,travel,hull,lag)
				if h.jelly and spare then
					seg.jelly_slack=math.min(seg.jelly_slack or math.huge,spare)
				elseif spare and (not filter_fn or filter_fn(h,h.t_hit-t0)) then
					seg.blast_slack=math.min(seg.blast_slack or math.huge,spare)
				end
			elseif h.sh == "moving_unit" or (h.sh == "capsule" and (h.layer ~= "cast" or h.windup or h.whoopie) and not h.static_beam) then
				impact = moving_contact(h,x0,y0,dx,dy,t0,turn,walk,hull,lag)
				if h.frog_fan then
					local delay=math.min(0.20,lag+0.035)
					local late=moving_contact(h,x0,y0,dx,dy,t0,turn+delay,walk,hull,lag)
					if late and (not impact or late<impact) then impact=late end
					local gap=H.escape.fan_gap(h,x1,y1,t0,hull)
					if gap then seg.fan_gap=math.min(seg.fan_gap or math.huge,gap) end
				end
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
			if h.flame then
				local dist_to_edge=H.fire_gap(h,x1,y1,hull)
				if dist_to_edge<125 then
					local future=math.max(arrive,(h.t_hit or 0)-t0)
					if not filter_fn or filter_fn(h,future) then
						clearance=dist_to_edge
						if clearance<0 then
							at_end=true
							impact=impact or future
						end
					end
				end
			elseif ((h.acid and (not h.jelly or impact or t0>=h.t_hit)) or h.burn or h.gaoler or (h.bounce and h.landing)) and (not h.t_exp or t0<h.t_exp) then
				local dist2=(x1-h.x)^2+(y1-h.y)^2
				local r=h.gaoler and H.escape.shock_radius(h,t0+arrive) or h.r
				if dist2<(r+hull+150)^2 then clearance=math.sqrt(dist2)-r-hull end
			end
			if clearance and (not filter_fn or filter_fn(h,impact or arrive)) then
				seg.escape_gap=math.min(seg.escape_gap or math.huge,clearance)
			end
			if at_end and impact and filter_fn and impact < arrive and not filter_fn(h,impact) then
				impact = arrive
			end
			if exposure and (not filter_fn or filter_fn(h,exposure)) then
				if (h.bounce or h.flop or h.lob or h.hammer or h.landing=="frog" or h.landing=="smash") and h.eta and h.eta>=t0 then
					local slack=h.eta-t0-exposure-lag-0.09
					seg.bounce_slack=math.min(seg.bounce_slack or math.huge,slack)
				end
				if h.pie_size and h.eta and h.eta>=t0 then
					local slack=h.eta-t0-exposure-lag-0.08
					seg.pie_slack=math.min(seg.pie_slack or math.huge,slack)
				end
				seg.exposure = math.max(seg.exposure,exposure)
			end
			local relevant = (impact or gap) and (not filter_fn or filter_fn(h,impact or arrive))
			if gap and relevant then
				seg.wheel_gap = math.min(seg.wheel_gap or H.WHEEL_GAP,gap)
            local inside=false
            if impact and impact<=0.001 and h.wheel and h.sh=="capsule" and h.t0<=t0 then
                local dt=t0-h.t0
                inside=(x0-h.x-h.vx*dt)^2+(y0-h.y-h.vy*dt)^2<=(h.w+hull)^2
            end
            if inside then
                seg.wheel_now=(seg.wheel_now or 0)+1
            else
                seg.wheel_next_gap=math.min(seg.wheel_next_gap or H.WHEEL_GAP,gap)
                if impact and gap<=-H.WHEEL_PAD then
                    seg.wheel_direct=(seg.wheel_direct or 0)+1
                    seg.wheel_next_tti=math.min(seg.wheel_next_tti or 99,impact)
                end
            end
				if impact and wheels and wheels.safe_only then
					seg.imminent_mid = true
					return seg
				end
			end
			if impact and relevant then
				if h.roshan or h.acid_pool or h.label=="gaoler_shock" then seg.live_area=true end
				if h.label=="elite_meteoric_target" or h.label=="elite_meteoric" then seg.meteor_late=true end
				if h.landing then seg.landing = true end
				if h.nether_pre then seg.blast_hit = true end
				if h.bounce then seg.bounce = true end
				if h.guarded then seg.guarded = true end
				if h.wheel then seg.wheel_hits = (seg.wheel_hits or 0)+1 end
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
