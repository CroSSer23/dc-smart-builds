function H.query(px, py, t_eval, filter_fn, extra_pad, recipient, radius, samples, replay)
	local t = t_eval or gt_now()
	local hull = (radius or hero_hull or 24) + (extra_pad or 0)
	local danger, max_tier, min_tti, max_dout = 0, 0, 99, 0
	local primary, has_cc, count, wheel_count = nil, false, 0, 0
	local tracking_soon, live_area, escape = nil,nil,nil
	local all_exact_tti = true
	local prec_only = true

	for i = 1, #active_list do
		local hz = active_list[i]
		local hit, tti, d_out
		if replay and samples then
			tti, d_out = samples[2 * i - 1], samples[2 * i]
			hit = tti ~= false
		else
			hit, tti, d_out = eval_one(hz, px, py, t, hull, recipient)
			if samples then samples[2 * i - 1], samples[2 * i] = hit and tti or false, d_out end
		end
		if hit then

			if hz.pie_size and hz.eta then tti=math.max(0,hz.eta-t) end
			if (not filter_fn) or filter_fn(hz, tti) then
				count = count + 1
				if not hz.precaution then prec_only = false end
				if H.escape_urgent(hz) then escape = hz end

				if (hz.acid_pool or hz.roshan or hz.label=="gaoler_shock")
					and (not live_area or (hz.r or 0) > (live_area.r or 0)) then live_area=hz end
				if hz.wheel and hz.sh == "capsule" then wheel_count = wheel_count+1 end
				if not (hz.exact_tti == true and tti > 0) then
					all_exact_tti = false
				end
				local w = hz.t == TIER_LETHAL and 3.0 or (hz.t == TIER_HEAVY and 1.8 or 0.9)
				if hz.cc then has_cc = true; w = math.max(w, 2.2) end
				if w > danger then danger = w end
				if hz.t > max_tier then max_tier = hz.t end
				if tti < min_tti or (tti == min_tti and (not primary or hz.t > primary.t)) then
					min_tti = tti
					primary = hz
				end
				if d_out > max_dout then max_dout = d_out end
				if hz.sh == "tracking" and (not tracking_soon or tti < tracking_soon.tti) then
					tracking_soon = {hz = hz, tti = tti}
				end
			end
		end
	end

	local outside_safe, best_sz = false, nil
	if #safe_zones > 0 then
		local inside_any = false
		local best_d2 = math.huge
		for i = 1, #safe_zones do
			local sz = safe_zones[i]
			if sz.x and sz.y then
				local dx, dy = px - sz.x, py - sz.y
				local d2 = dx * dx + dy * dy
				local lim = math.max(80, (sz.r or 305) - 35)
				if d2 <= lim * lim then inside_any = true end
				if d2 < best_d2 then best_d2 = d2; best_sz = sz end
			end
		end
		if not inside_any and best_sz then
			outside_safe = true
			all_exact_tti = false
			if danger < 3.0 then danger = 3.0 end
			if max_tier < TIER_LETHAL then max_tier = TIER_LETHAL end
			if not primary then primary = best_sz end
		end
	end

	return {
		danger = danger,
		max_tier = max_tier,
		min_tti = min_tti,
		all_exact_tti = (count > 0) and all_exact_tti or false,
		max_dout = max_dout,
		primary = primary,
		count = count, wheel_count = wheel_count,
		has_cc = has_cc, live_area = live_area,
		outside_safe = outside_safe,
		precaution_only = count > 0 and prec_only and not outside_safe,
		safe_zone = best_sz,
		tracking_soon = tracking_soon, escape = escape,
	}
end

function H.escape_urgent(h)
	return h and (h.smash_ready or h.ice_aim or h.frog_fan or h.landing=="frog" or h.frost_aura or h.finale_center or h.siphon_reach or h.siphon or h.kidnap or h.swipe_reach or h.trample or h.pulverize or h.kick or h.flop_ready or h.flop or h.volley or h.burn or h.bounce or h.hammer or h.lob or h.acid or h.gaoler or h.flame or h.time_field)
end

function H.escape_cleave(h)
	return h and h.sh=="cone" and (h.label=="cleave_warning" or h.cleave_ready
		or h.ability_name=="dark_carnival_sven_automaton_cleaving_strike"
		or h.ability_name=="dark_carnival_life_stealer_automaton_swipe"
		or h.ability_name=="dark_carnival_frog_shaman_swing")
end

local function clip_axis(p,v,r,lo,hi)
	if math.abs(v)<0.0001 then
		if math.abs(p)<=r then return lo,hi end
		return
	end
	local a,b=(-r-p)/v,(r-p)/v
	lo,hi=math.max(lo,math.min(a,b)),math.min(hi,math.max(a,b))
	if lo<=hi then return lo,hi end
end

local function phase_contact(h,x,y,vx,vy,radius,duration,growth)
	if not h.depth then return contact(x,y,vx,vy,radius,duration,growth) end
	local ux,uy=h.ux,h.uy
	local a,b=clip_axis(x*ux+y*uy,vx*ux+vy*uy,radius-h.w+h.depth,0,duration)
	if a then return clip_axis(y*ux-x*uy,vy*ux-vx*uy,radius,a,b) end
end

local function moving_contact_at(h, x, y, dx, dy, vx, vy, age, radius, life, turn, walk, settle)
	if life <= 0 then return nil end
	local rx, ry = x - h.x - vx*age, y - h.y - vy*age
	local growth
	if h.ew then
		growth=(h.ew-h.w)*h.spd/(h.range or h.dist)
		radius=radius-h.w+H.line_radius(h,h.spd*age)
	end
	local hit = phase_contact(h,rx,ry,-vx,-vy,radius,math.min(turn,life),growth)
	if hit then return hit end
	if life <= turn then return nil end
	rx, ry = rx - vx*turn, ry - vy*turn
	if walk > 0 then
		hit = phase_contact(h,rx,ry,dx/walk-vx,dy/walk-vy,radius+(growth or 0)*turn,math.min(walk,life-turn),growth)
		if hit then return turn + hit end
	end
	local arrive = turn + walk
	if life <= arrive then return nil end
	hit = phase_contact(h,rx+dx-vx*walk,ry+dy-vy*walk,-vx,-vy,radius+(growth or 0)*arrive,math.min(settle,life-arrive),growth)
	if hit then return arrive + hit end
	return nil
end

local function moving_contact(h, x, y, dx, dy, t, turn, walk, hull, lag)
	local linear = h.sh == "capsule"
	local speed = h.spd or 1000
	local vx = linear and (h.ux or 1)*speed or h.vx or 0
	local vy = linear and (h.uy or 0)*speed or h.vy or 0
	local age = math.max(0, t - (h.t0 or t))
	local radius = hull + (linear and ((h.w or 120) + 18) or (h.r or 180))
	local total_t = linear and ((h.dist or 1200) / math.max(1, speed)) or nil
	local life = linear and (total_t - age) or math.max(0.5, h.lead or 0)
	local settle = (linear and lag and lag > 0) and ((speed <= 500) and 1.35 or 0.90) or 0.50

	if h.bounce and not linear then
		life,settle = math.max(life,turn+walk+1.15),1.15
	end
	if h.pugna_ray and lag then settle = 2.8 end
	if h.depth then settle=2.0 end

	if h.whoopie and h.layer=="cast" and t<h.launch then
		local delay=h.launch-t
		local walked=math.min(walk,math.max(0,delay-turn))
		local f=walk>0 and walked/walk or 0
		local rest=settle-math.max(0,delay-turn-walk)
		if rest<0 then return nil end
		local hit=moving_contact_at(h,x+dx*f,y+dy*f,dx*(1-f),dy*(1-f),vx,vy,0,radius,life,
			math.max(0,turn-delay),walk-walked,rest)
		if hit then return delay+hit end
		return nil
	end
	local hit = moving_contact_at(h, x, y, dx, dy, vx, vy, age, radius, life, turn, walk, settle)
	if (h.pugna_ray or h.depth or h.ew) and lag and lag > 0 then
		local late = moving_contact_at(h,x,y,dx,dy,vx,vy,age,radius,life,turn+lag,walk,settle)
		if late and (not hit or late<hit) then hit = late end
	end
	if linear and not h.wheel and lag and lag > 0 then
		local lag_s = math.min(0.20, lag)

		if h.pugna_ray then lag_s = math.max(lag_s,0.16) end
		local age_back = math.max(h.pugna_ray and h.launch and h.launch-h.t0 or 0, age - lag_s)
		if age_back < age - 0.001 then
			local hit_back = moving_contact_at(h, x, y, dx, dy, vx, vy, age_back, radius, total_t - age_back, turn, walk, settle)
			if hit_back and (not hit or hit_back < hit) then hit = hit_back end
		end
	end
	return hit
end

local function wheel_phase(x,y,vx,vy,r,dt)
	local a = vx*vx+vy*vy
	local u = a > 0 and math.min(dt,math.max(0,-(x*vx+y*vy)/a)) or 0
	local px,py = x+vx*u,y+vy*u
	local d2 = px*px+py*py
	if d2 <= r*r then return d2,contact(x,y,vx,vy,r,dt) end
	return d2,nil
end

local function wheel_path(x,y,vx,vy,dx,dy,r,life,turn,walk,finish)
	local best,hit = x*x+y*y,nil
	if turn > 0 then best,hit = wheel_phase(x,y,-vx,-vy,r,math.min(turn,life)) end
	if life <= turn then return best,hit end
	x,y = x-vx*turn,y-vy*turn
	if walk > 0 then
		local d2,dt = wheel_phase(x,y,dx/walk-vx,dy/walk-vy,r,math.min(walk,life-turn))
		best = math.min(best,d2)
		if dt and not hit then hit = turn+dt end
	end
	local arrive = turn+walk
	if life > arrive then
		local d2,dt = wheel_phase(x+dx-vx*walk,y+dy-vy*walk,-vx,-vy,r,math.min(life,finish)-arrive)
		best = math.min(best,d2)
		if dt and not hit then hit = arrive+dt end
	end
	return best,hit
end

function H.wheel_impact(x,y,t,hull,vx,vy,horizon,delay,run,overlap)
	local earliest,blade
	horizon=horizon or H.WHEEL_LOOK
	hull=hull or 24
	vx,vy=vx or 0,vy or 0
	delay,run=delay or 0,run or horizon
	for i=1,#active_list do
		local h=active_list[i]
		if h.wheel and h.sh=="capsule" and not (h.predicted or h.static_beam or h.precaution)
			and h.x and h.y and h.t0 and t>=h.t0 and h.vx and h.vy and h.dist and (h.spd or 0)>100 then
			local age=t-h.t0
			local life=math.min(earliest or horizon,h.dist/h.spd-age)
			if h.t_exp then life=math.min(life,h.t_exp-t) end
			if life>0 then
				local rx,ry=x-h.x-h.vx*age,y-h.y-h.vy*age
				local r=(h.w or 70)+hull
				if overlap and rx*rx+ry*ry<=r*r then return 0,h end
				if rx*rx+ry*ry>r*r then
					local hit
					if delay<=0 and run>=life then
						hit=contact(rx,ry,vx-h.vx,vy-h.vy,r,life)
					else
						local _,eta=wheel_path(rx,ry,h.vx,h.vy,vx*run,vy*run,r,life,delay,run,life)
						hit=eta
					end
					if hit and (not earliest or hit<earliest) then earliest,blade=hit,h end
				end
			end
		end
	end
	return earliest,blade
end

function H.pugna_step_gap(x,y,dx,dy,t,turn,walk,hull,lag)
	local best=1000
	for _,h in ipairs(active_list) do
		if h.pugna_ray then
			local r=h.w+hull+18
			local rx,ry=x-h.x,y-h.y
			local side=rx*h.uy-ry*h.ux
			local last=side+dx*h.uy-dy*h.ux
			local reach=r+35
			if math.min(side,last)<reach and math.max(side,last)>-reach then
				for i=1,3 do
					local age=t-h.t0
					if i==3 then age=math.max(h.launch-h.t0,age-0.16) end
					local life=math.min(0.9,h.dist/h.spd-age)
					if life>0 then
						local d2=wheel_path(x-h.x-h.vx*age,y-h.y-h.vy*age,h.vx,h.vy,dx,dy,r,
							life,turn+(i==2 and lag or 0),walk,life)
						best=math.min(best,math.sqrt(d2)-r)
					end
				end
			end
		end
	end
	return best
end

local function wheel_contact(h,x,y,dx,dy,t,turn,walk,hull,lag,look)
	local age = math.max(0,t-h.t0)
	local life = h.dist/h.spd-age
	if life <= 0 then return end
	local rx,ry = x-h.x-h.vx*age,y-h.y-h.vy*age
	local r = h.w+hull+H.WHEEL_PAD
	local reach = r+H.WHEEL_GAP

	local side = ry*h.ux-rx*h.uy
	local last = side+dy*h.ux-dx*h.uy
	if (side > reach and last > reach) or (side < -reach and last < -reach) then return end
	local finish = math.max(look or H.WHEEL_LOOK,turn+lag+walk+0.55)
	local front = rx*h.ux+ry*h.uy
	local back = front+dx*h.ux+dy*h.uy
	if math.max(front,back) < -reach or math.min(front,back) > h.spd*math.min(life,finish)+reach then return end
	local d2,hit = wheel_path(rx,ry,h.vx,h.vy,dx,dy,r,life,turn,walk,finish)

	if lag > 0 and walk > 0 and d2 <= (reach+lag*math.sqrt(dx*dx+dy*dy)/walk)^2 then
		for i=1,2 do
			local late,dt = wheel_path(rx,ry,h.vx,h.vy,dx,dy,r,life,turn+lag*i/2,walk,finish)
			d2 = math.min(d2,late)
			if dt and (not hit or dt < hit) then hit = dt end
		end
	end
	if d2 < reach*reach then return hit,math.sqrt(d2)-r end
end

function H.forecast_crossing(h,x,y,dx,dy,t,turn,walk,hull,lag,settle)
	local wait = h.t0-t
	if walk <= 0 and settle then walk,dx,dy = 0.001,0,0 end
	if walk <= 0 or wait >= turn+walk+lag+(settle or 0) then return false end
	for i=0,2 do
		local start = turn+lag*i/2
		local f = math.max(0,(wait-start)/walk)
		if f < 1 and wheel_contact(h,x+dx*f,y+dy*f,dx*(1-f),dy*(1-f),h.t0,
			math.max(0,start-wait),walk*(1-f),hull,0,0) then return true end
		if f>=1 and settle and wait<start+walk+settle and
			wheel_contact(h,x+dx,y+dy,0,0,h.t0,0,0,hull,0,start+walk+settle-wait) then return true end
	end
	return false
end

local function area_contact(h,x,y,dx,dy,t,turn,walk,hull,lag)
	local rx,ry = x-h.x,y-h.y
	local radius = (h.r or 200)+hull+(h.wheel and H.WHEEL_PAD or 0)
	local a,b,c = dx*dx+dy*dy,rx*dx+ry*dy,rx*rx+ry*ry-radius*radius
	local enter,leave = 0,1
	if a < 0.001 then
		if c >= 0 then return end
	else
		local disc = b*b-a*c
		if disc <= 0 then return end
		local root = math.sqrt(disc)
		enter,leave = math.max(0,(-b-root)/a),math.min(1,(-b+root)/a)
		if enter >= leave then return end
	end

	if h.guarded and c >= 0 and (not h.t_exp or t < h.t_exp) then
		return turn+walk*enter, leave == 1
	end
	local start = c < 0 and 0 or turn+walk*enter
	local finish = turn+walk*leave
	local delay = (h.sh == "zone" or h.landing) and 0 or math.max(0,(h.t_hit or 0)-t)

	local expires = not h.roshan and h.layer ~= "cast" and h.t_exp and h.t_exp-t or math.huge

	if h.landing and t < h.t_exp then expires = math.huge end
	if h.nether_pre then

		if start>=expires then return end
		if leave==1 then return math.max(start,delay),true end
		local spare=delay-finish-lag-0.03
		if spare>=0 then return nil,false,nil,spare end
		if c<0 and delay==0 then return nil,false,math.min(finish,expires) end
		return math.min(finish,math.max(start,delay)),false
	end
	if c < 0 and delay == 0 and (leave < 1 or expires <= finish) then
		return nil,false,math.min(finish,expires)
	end
	local hit = math.max(start,delay)
	if hit >= expires then return end

	if leave == 1 then return hit,true end
	if hit < finish then return hit,false end
end

