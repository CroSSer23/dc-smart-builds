local function remaining_delay(turn, lag, t, hero)
	local c = D.commit
	if not c or not c.sent or not c.wheel_sent or not c.progress or (hero and c.hero~=hero) or not c.hero
		or t<c.wheel_sent or t-c.wheel_sent>0.75 or not NPC.IsRunning(c.hero) then return turn,lag end
	local p = Entity.GetAbsOrigin(c.hero)
	local dx,dy = c.x-p.x,c.y-p.y
	local fx,fy = hero_forward(c.hero)
	if not fx or dx*fx+dy*fy < 0.92*math.sqrt(dx*dx+dy*dy) then return turn,lag end
	local elapsed = t-c.wheel_sent
	return math.max(0,turn-elapsed),math.min(lag,math.max(0.06,turn+lag-elapsed))
end

local function wheel_phase(ctx)
	local name=tostring((ctx and ctx.encounter) or shared.run_stage)
	if name:find("cogliacci_transformed",1,true) then return 2 end
	if name:find("cogliacci",1,true) then return 1 end
end

local function volley_window(q)
	if q.primary and q.primary.wheel then
        return math.min(WHEEL_HORIZON,math.max(HAZ.WHEEL_LOOK,(q.min_tti or 0)+0.96))
    end
end


local function collect_wheels(t, landing)
	local flying, spawning, ax, ay = {}, {}, nil, nil
	local list = HAZ.active_list()
	for i = 1, #list do
		local h = list[i]
		if h.wheel and h.x and h.y and (not h.t_exp or t < h.t_exp) then
			if not ax and h.ax and h.ay then ax, ay = h.ax, h.ay end
			if h.sh == "capsule" and h.vx and h.vy and (h.spd or 0) > 100 then
				flying[#flying + 1] = h
			elseif h.sh == "wheel_proj" or (landing and h.sh == "circle") then
				spawning[#spawning + 1] = h
				local guess = HAZ.wheel_forecast(h,t)
				if guess then flying[#flying+1] = guess end
			end
		end
	end
	return flying, spawning, ax, ay
end

local function wheel_future_risk(cx,cy,t_arrive,t_now,hull,flying,spawning,ax,ay,hx,hy,turn,lag)
	local risk,primary,peak = 0,nil,0
	for i = 1, #flying do
		local w = flying[i]
		local begin = math.max(t_arrive,w.t0)
		local dt0 = begin-w.t0
		local spd = w.spd
		local rem = math.min(WHEEL_HORIZON-(begin-t_now),w.dist/spd-dt0)
		if hx and w.predicted and HAZ.forecast_crossing(w,hx,hy,cx-hx,cy-hy,t_now,turn,t_arrive-t_now-turn,hull,lag) then
			risk = risk+3200
		end
		if rem > 0 then
			local wx = w.x + w.vx * dt0
			local wy = w.y + w.vy * dt0
			local rx, ry = cx - wx, cy - wy
			local u = (rx * w.vx + ry * w.vy) / (spd * spd)
			if u < 0 then u = 0 elseif u > rem then u = rem end
			local dx, dy = rx - w.vx * u, ry - w.vy * u
			local d2 = dx * dx + dy * dy
			local r_safe = (w.w or 70) + hull + HAZ.WHEEL_PAD + 64
			if d2 < r_safe * r_safe then
				local eta = begin-t_arrive+u
				local pen = (1-math.sqrt(d2)/r_safe)*(1150/math.max(0.28,eta))
				if w.predicted then pen = pen*0.85 end
				if pen > peak then primary,peak = w,pen end
				risk = risk+pen
			end
		end
	end
	for i = 1, #spawning do
		local sw = spawning[i]
		local dx, dy = cx - sw.x, cy - sw.y
		local d2 = dx * dx + dy * dy
		if d2 < 340 * 340 then
			risk = risk + (340 - math.sqrt(d2)) * 9.5
		end
	end
	if (#spawning > 0 or #flying > 0) and ax and ay then
		local dc = math.sqrt((cx - ax) ^ 2 + (cy - ay) ^ 2)
		if dc > 540 then
			risk = risk + (dc - 540) * 1.15
		end
	end
	return risk,primary
end

local function stall_lane(hx,hy,dx,dy,dist,t)
	local dot,back = 0,false
	if dist <= 20 then return dot,back end
	for i=1,#stall_dirs do
		local s = stall_dirs[i]
		if t < s.until_t then
			local ax,ay = s.x-hx,s.y-hy
			if ax*ax+ay*ay <= 115*115 then
				dot = math.max(dot,(dx*s.ux+dy*s.uy)/dist)
			else
				local along = ax*dx+ay*dy
				if along > 0 then
					local f = math.min(1,along/(dist*dist))
					if (ax-f*dx)^2+(ay-f*dy)^2 <= 115*115 then back=true end
				end
			end
		end
	end
	return dot,back
end

