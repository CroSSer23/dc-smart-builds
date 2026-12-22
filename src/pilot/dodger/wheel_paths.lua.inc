function D.wheel_turn(hero,p,def,filter,lanes,spawns,blocks,lag,ux,uy)
	local ms,t,hull=def.ms,def.gt,def.hull
	local one={lag=lag,other_ms=def.other_ms,transit=true}
	local two={lag=lag,other_ms=def.other_ms}
	local function clear(x,y,X,Y)
		local ok,line=check_walkable(x,y,X,Y,p.z)
		return ok and line and not segment_bodyblocked(x,y,X,Y,hull,blocks)
	end
	local function open(s)
		return not (s.outside_safe or s.imminent_mid or s.wheel_hits or s.other_hit or s.guarded)
			and s.end_danger==0 and s.exposure==0 and (s.wheel_gap or 40)>=5
	end
	local options={}
	local len=math.max(76,math.min(183,ms*0.36))
	for i=1,RAY_N,2 do
		local dx,dy=RAY_COS[i],RAY_SIN[i]
		local x,y=p.x+dx*len,p.y+dy*len
		local facing=ux and ux*dx+uy*dy or 0
		if clear(p.x,p.y,x,y) then
			local ft=face_time(hero,x,y,p.z)
			local s=HAZ.eval_segment(p.x,p.y,x,y,t,ms,filter,ft,one)
			if open(s) then
				local safe=true
				for _,w in ipairs(lanes) do
					if w.predicted and HAZ.forecast_crossing(w,p.x,p.y,x-p.x,y-p.y,t,ft,len/ms,hull,lag) then safe=false;break end
				end
				if safe then
					options[#options+1]={i=i,x=x,y=y,dt=ft+len/ms,score=(s.wheel_gap or 40)*4+facing*82-ft*215}
				end
			end
		end
	end
	table.sort(options,function(a,b) if a.score==b.score then return a.i<b.i end return a.score>b.score end)
	local best,score
	local len2=math.max(110,math.min(ms*0.56,290))
	for i=1,math.min(4,#options) do
		local o=options[i]
		for _,k in ipairs({0,3,-3,6,-6,9,-9}) do
			local j=(o.i+k-1)%RAY_N+1
			local x,y=o.x+RAY_COS[j]*len2,o.y+RAY_SIN[j]*len2
			if clear(o.x,o.y,x,y) then
				local ft=0.04+math.abs(k)*0.016
				local at=t+o.dt
				local s=HAZ.eval_segment(o.x,o.y,x,y,at,ms,filter,ft,two)
				if open(s) then
					local late=HAZ.eval_segment(o.x,o.y,x,y,at+lag,ms,filter,ft,two)
					if open(late) then
						local future=wheel_future_risk(x,y,at+ft+len2/ms,at,hull,lanes,spawns,nil,nil,o.x,o.y,ft,lag)
						local sc=o.score+math.min(s.wheel_gap or 40,late.wheel_gap or 40)*4-math.abs(k)*6-future*0.21
						if future<1800 and (not best or sc>score) then
							score=sc
							best={x=o.x,y=o.y,z=p.z,safe=true,t_reach=o.dt,waypoint=true,
								continuation={x=x,y=y,z=p.z,ft=ft,expires=at+lag+0.23}}
						end
					end
				end
			end
		end
	end
	return best
end

function D.follow_wheel(hero,p,def,filter,c)
	local t,hull,ms=def.gt,def.hull,def.ms
	local goal=c and c.continuation
	if not goal or t>goal.expires or not c.sent then return end
	local left=math.sqrt((p.x-c.x)^2+(p.y-c.y)^2)
	if left>c.remaining+18 or left>45 and t-c.started>0.26 and left>c.initial_dist-16 then return end
	local lanes,spawns=collect_wheels(t)
	if #lanes==0 then return end
	local _,blocks=collect_enemies(hero,p,false,t,tick_scan)
	local lag=WHEEL_ORDER.lag
	local function leg(x,y,x1,y1,start,ft,transit)
		local ok,line=check_walkable(x,y,x1,y1,p.z)
		if not ok or not line or segment_bodyblocked(x,y,x1,y1,hull,blocks) then return end
		local seg=HAZ.eval_segment(x,y,x1,y1,start,ms,filter,ft,{lag=lag,other_ms=def.other_ms,transit=transit})
		if seg.wheel_hits or seg.imminent_mid or seg.end_danger>0 or seg.exposure>0
			or seg.outside_safe or seg.other_hit or seg.guarded or (seg.wheel_gap or 40)<4 then return end
		local walk=math.sqrt((x1-x)^2+(y1-y)^2)/ms
		if transit then
			for _,w in ipairs(lanes) do
				if w.predicted and HAZ.forecast_crossing(w,x,y,x1-x,y1-y,start,ft,walk,hull,lag) then return end
			end
		elseif wheel_future_risk(x1,y1,start+ft+walk,start,hull,lanes,spawns,nil,nil,x,y,ft,lag)>=1800 then return end
		return walk+ft
	end
	if left<=math.max(30,ms*0.075) then
		local dt=leg(p.x,p.y,goal.x,goal.y,t,face_time(hero,goal.x,goal.y,p.z))
		if dt then return {x=goal.x,y=goal.y,z=p.z,t_reach=dt,safe=true,second=true} end
	else
		local dt=leg(p.x,p.y,c.x,c.y,t,face_time(hero,c.x,c.y,p.z),true)
		if dt and leg(c.x,c.y,goal.x,goal.y,t+dt,goal.ft)
			and leg(c.x,c.y,goal.x,goal.y,t+dt+lag,goal.ft) then
			return {x=c.x,y=c.y,z=p.z,t_reach=dt,safe=true,continuation=goal,waypoint=true}
		end
	end
end

function D.wheel_arrival(w,x,y,t,hull)
	if not (w and w.ux and w.uy and w.spd and w.spd>0) then return end
	local rx,ry=x-w.x,y-w.y
	local side=rx*w.uy-ry*w.ux
	local r=(w.w or 70)+hull+HAZ.WHEEL_PAD+15
	if side*side>r*r then return end
	local along=rx*w.ux+ry*w.uy
	local chord=math.sqrt(r*r-side*side)
	local tail=w.t0-t+(along+chord)/w.spd
	if tail<0 or along-chord>w.dist or (t-w.t0)*w.spd>w.dist then return end
	return math.max(0,w.t0-t+(along-chord)/w.spd)
end

function D.primal_gap(hero,p,def,h,filter,blocks,ux,uy)
	local best,score
	local start=math.sqrt((p.x-h.x)^2+(p.y-h.y)^2)
	local function others(a,dt)
		if a==h or (a.src_ent and a.src_ent==h.src_ent and a.pulverize and a.precaution) then return false end
		return not filter or filter(a,dt)
	end
	for i=1,RAY_N do
		local dx,dy=RAY_COS[i],RAY_SIN[i]
		for _,stride in ipairs({148,84}) do
			local x,y=p.x+dx*stride,p.y+dy*stride
			local d=math.sqrt((x-h.x)^2+(y-h.y)^2)
			if d>start+12 and not segment_bodyblocked(p.x,p.y,x,y,math.max(1,def.hull-9),blocks) then
				local ok,line=check_walkable(p.x,p.y,x,y,p.z)
				if ok and line then
					local turn=face_time(hero,x,y,p.z)
					local travel=turn+stride/def.ms
					local lead=math.min(travel+WHEEL_ORDER.lag,h.lead or 0)
					local fx,fy=h.x+(h.vx or 0)*lead,h.y+(h.vy or 0)*lead
					local extra=math.sqrt((x-fx)^2+(y-fy)^2)-math.sqrt((p.x-fx)^2+(p.y-fy)^2)
					local val=math.min(d-start,extra)+extra*0.50-turn*240
						+(ux and 28*(dx*ux+dy*uy) or 0)+dead_end_penalty(x,y,p.z)*0.20
					if extra>8 and (not best or val>score) then
						local seg=HAZ.eval_segment(p.x,p.y,x,y,def.gt,def.ms,others,turn,WHEEL_ORDER)
						if seg.end_danger==0 and not (seg.outside_safe or seg.imminent_mid or seg.guarded or seg.other_hit) then
							local extent=math.min(d,math.sqrt((x-fx)^2+(y-fy)^2))
							score,best=val,{x=x,y=y,z=p.z,t_reach=travel,safe=extent>h.r+def.hull+32,primal_step=true}
							break
						end
					end
				end
			end
		end
	end
	return best
end

function D.wheel_gap(hero,p,def,filter,lanes,blocks,lag,pri)
    if not (pri and pri.wheel and pri.ux and pri.uy) or #lanes<2 then return end
    local nx,ny=-pri.uy,pri.ux
    local t,ms,hull=def.gt,def.ms,def.hull
    local row={}
    for _,h in ipairs(lanes) do
        local dot=h.ux*pri.ux+h.uy*pri.uy
        if dot>0.999 and not h.predicted then
            local dx,dy=h.x-p.x,h.y-p.y
            local off=(dy*h.ux-dx*h.uy)/dot
            local along=(nx*off-dx)*h.ux+(ny*off-dy)*h.uy
            local eta=h.t0-t+along/h.spd
            if eta>=-0.18 and eta<=3.55 and along<=h.dist and math.abs(off)<1450 then
                row[#row+1]={off=off,eta=eta,r=((h.w or 70)+hull)/dot}
            end
        end
    end
    if #row<2 then return end
    table.sort(row,function(a,b) return a.off<b.off end)
    local opts={}
    for i=2,#row do
        local a,b=row[i-1],row[i]
        local lo,hi=a.off+a.r,b.off-b.r
        local margin=(hi-lo)*0.5
        local mid=(lo+hi)*0.5
        if margin>=4 and margin<=HAZ.WHEEL_PAD+24 and math.abs(a.eta-b.eta)<0.56
            and math.abs(mid)<=math.min(415,ms*1.35) and math.max(a.eta,b.eta)>-0.12 then
            opts[#opts+1]={off=mid,slack=margin,score=math.abs(mid)-math.min(30,margin)*1.6}
        end
    end
    table.sort(opts,function(a,b) return a.score<b.score end)
    local opt={lag=lag,other_ms=def.other_ms,look=WHEEL_HORIZON}
    local function clear(x,y,ft,walk)
        local s=HAZ.eval_segment(p.x,p.y,x,y,t,ms,filter,ft,opt)
        local safe=not (s.outside_safe or s.other_hit or s.guarded or s.wheel_now or s.wheel_direct)
            and (s.wheel_gap or 0)>=4-HAZ.WHEEL_PAD
        if safe then
            for _,w in ipairs(lanes) do
                if w.predicted and (HAZ.forecast_crossing(w,p.x,p.y,x-p.x,y-p.y,t,ft,walk,hull,lag)
                    or D.wheel_arrival(w,x,y,t,hull)) then safe=false;break end
            end
        end
        return safe
    end
    for i=1,math.min(4,#opts) do
        local choice=opts[i]
        local hold=math.abs(choice.off)<=math.min(16,choice.slack-4)
        local d=hold and 0 or choice.off
        local x,y=p.x+nx*d,p.y+ny*d
        local ok,line=check_walkable(p.x,p.y,x,y,p.z)
        if hold or (ok and line and not segment_bodyblocked(p.x,p.y,x,y,hull,blocks)) then
            local ft=hold and 0 or face_time(hero,x,y,p.z)
            local safe=clear(x,y,ft,math.abs(d)/ms)
            if safe then return {x=x,y=y,z=p.z,safe=true,wheel_gap=true,hold=hold,t_reach=ft+math.abs(d)/ms} end
        end
    end
    local anchor
    for i,w in ipairs(row) do
        if w.eta>0 and math.abs(w.off)<w.r+HAZ.WHEEL_PAD
            and (not anchor or math.abs(w.off)<math.abs(row[anchor].off)) then anchor=i end
    end
    if not anchor then return end
    local function packed(a,b)
        return b.off-a.off<a.r+b.r+8 and math.abs(a.eta-b.eta)<0.38
    end
    local left,right=anchor,anchor
    while left>1 and packed(row[left-1],row[left]) do left=left-1 end
    while right<#row and packed(row[right],row[right+1]) do right=right+1 end
    if right-left<2 then return end
    local a,b=row[left],row[right]
    local extra=HAZ.WHEEL_PAD+20
    local lo,hi=a.off-a.r-extra,b.off+b.r+extra
    if -lo>hi then lo,hi=hi,lo end
    local ratio=math.min(0.6,ms/pri.spd)
    for _,d in ipairs({lo,hi}) do
        if math.abs(d)<=math.min(1150,ms*3.1) then
            for _,f in ipairs({0,ratio,ratio*0.55}) do
                local push=math.abs(d)*f/math.sqrt(1-f*f)
                local x,y=p.x+nx*d+pri.ux*push,p.y+ny*d+pri.uy*push
                local ok,line=check_walkable(p.x,p.y,x,y,p.z)
                if ok and line and not segment_bodyblocked(p.x,p.y,x,y,hull,blocks) then
                    local ft=face_time(hero,x,y,p.z)
                    local walk=math.sqrt(d*d+push*push)/ms
                    if clear(x,y,ft,walk) then
                        return {x=x,y=y,z=p.z,safe=true,hold=math.abs(d)<12,t_reach=ft+walk}
                    end
                end
            end
        end
    end
end

function D.pugna_path(hero,p,def,pri,blocks,lag)
	if not pri.ox or not pri.oy or not pri.launch or def.ms<120 then return end
	local dx,dy=p.x-pri.ox,p.y-pri.oy
	local radius=math.sqrt(dx*dx+dy*dy)
	if radius<3*(pri.w+def.hull) then return end
	local z=p.z or 0
	local ok,line=check_walkable(p.x,p.y,p.x+80*dx/radius,p.y+80*dy/radius,z)
	if ok and line then return end
	local nearby=false
	for _,h in ipairs(HAZ.active_list()) do
		if h.radial_ray and h.ability_name==pri.ability_name and h.launch and h.ox and h.oy then
			if (h.ox-pri.ox)^2+(h.oy-pri.oy)^2>48^2 then return end
			local dt=math.abs(pri.launch-h.launch)
			if dt>0.20 and dt<1.90 then nearby=true end
		elseif h.sh~="tracking" and not (h.pugna_warning and h.x and h.y
			and (h.x-pri.ox)^2+(h.y-pri.oy)^2<24^2 and radius>(h.r or 680)+def.hull+64) then return end
	end
	if not nearby then return end
	local angle=math.atan(dy,dx)
	local step=math.min(76,def.ms*0.205)
	local points={[0]=p}
	for _,dir in ipairs({-1,1}) do
		for i=1,4 do
			local a=angle+i*dir*step/radius
			local from=points[(i-1)*dir]
			local x,y=pri.ox+radius*math.cos(a),pri.oy+radius*math.sin(a)
			local valid,clear=check_walkable(from.x,from.y,x,y,z)
			if not valid or not clear or segment_bodyblocked(from.x,from.y,x,y,def.hull,blocks) then break end
			points[i*dir]={x=x,y=y}
		end
	end
	if not (points[1] or points[-1]) then return end
	local prev={[0]={gap=1000,cost=0,dir=0}}
	local best
	local at=def.gt
	for i = 1, 8 do
		local slots={}
		local duration=i==1 and 0.42 or 0.30
		best=nil
		for from=-4,4 do
			local last=prev[from]
			if last then
				local a=points[from]
				for dir=-1,1 do
					local dest=from+dir
					local b=points[dest]
					if b and dir*last.dir>=0 then
						local ft=dir==0 and 0 or i==1 and face_time(hero,b.x,b.y,z) or last.dir==0 and 0.09 or 0
						local walk=dir==0 and 0 or step/def.ms
						if ft+walk<=duration then
							local g=HAZ.radial_step_gap(a.x,a.y,b.x-a.x,b.y-a.y,at,ft,walk,def.hull,lag,duration)
							local gap=math.min(g,last.gap)
							local cost=last.cost+(dir==0 and 0 or 0.5)+(last.dir~=dir and 0.4 or 0)
							local score=math.min(35,gap)-cost
							if gap>=0 and (not slots[dest] or score>slots[dest].score) then
								local path={gap=gap,cost=cost,score=score,dir=dir,first=last.first or dir,
									travel=last.travel or ft+walk}
								slots[dest]=path
								if not best or score>best.score then best=path end
							end
						end
					end
				end
			end
		end
		if not best then return end
		prev,at=slots,at+duration
	end
	local first=points[best.first]
	return {x=first.x,y=first.y,z=z,hold=best.first==0,safe=false,pugna_path=true,t_reach=best.travel}
end

function D.wheel_delay(c,hero,t,turn,lag)
	if not c or not c.sent or not c.wheel_sent or not c.progress or c.hero~=hero
		or t<c.wheel_sent or t-c.wheel_sent>0.75 or not NPC.IsRunning(hero) then return turn,lag end
	local p=Entity.GetAbsOrigin(hero)
	local dx,dy = c.x-p.x,c.y-p.y
	local fx,fy=hero_forward(hero)
	if not fx or dx*fx+dy*fy < 0.92*math.sqrt(dx*dx+dy*dy) then return turn,lag end
	local elapsed = t-c.wheel_sent
	return math.max(0,turn-elapsed),math.min(lag,math.max(0.06,turn+lag-elapsed))
end

function D.edge_window(p,t)
	local e=D.edge
	if not e then return false end
	if t<e.at or t>=e.until_t then D.edge=nil;return false end
	if e.wheel then return D.wheel_pressure(p,t) end
	if e.chain then
		local h=e.chain
		if math.abs((p.x-h.x)*h.uy-(p.y-h.y)*h.ux)>=e.pad or (p.x-e.tx)^2+(p.y-e.ty)^2<=28^2 then
			D.edge=nil
			return false
		end
		return true
	end
	if e.ravage then
		for _,h in ipairs(HAZ.active_list()) do
			if h.ravage and h.sh=="circle" and h.id==e.ravage and h.cast_start==e.cast then
				return (p.x-h.x)^2+(p.y-h.y)^2<=e.pad^2
			end
		end
		D.edge=nil
		return false
	end
	if e.sx and (p.x-e.sx)^2+(p.y-e.sy)^2>=e.step^2 then
		D.edge=nil
		return false
	end
	return (p.x-e.x)^2+(p.y-e.y)^2<=e.pad^2
end

function D.note_escape(h,def,hx,hy)
	if not h then return end
	local t=def.gt
	if h.ravage and h.sh=="circle" and h.t0 and h.t0>t then
		D.edge={at=t,until_t=h.t0,ravage=h.id,cast=h.cast_start,pad=h.r+(def.hull or 24)+245}
	elseif meteor(h) and h.r and h.t_hit and h.t_hit>t then
		D.meteor_exit={h=h,at=t,hero=def.hero}
	elseif h.wheel then
		D.edge={at=t,until_t=t+0.40,wheel=true}
	elseif (h.trample or (h.pulverize and not h.precaution)) and h.x and h.y and hx and hy then
		local pad=math.min(395,(h.r or 330)+(def.hull or 24)+36)
		if (hx-h.x)^2+(hy-h.y)^2<=pad^2 then
			D.edge={at=t,until_t=t+0.32,x=h.x,y=h.y,pad=pad,sx=hx,sy=hy,step=94}
		end
	elseif h.landing and h.x and h.y and h.r and (h.cc or (h.t or 0)>=TIER_HEAVY) then
		local impact=h.eta or h.t_hit
		if impact and impact>t-0.05 then
			D.edge={at=t,until_t=math.min(t+0.61,impact+0.09),x=h.x,y=h.y,pad=h.r+(def.hull or 24)+110}
		end
	end
end
