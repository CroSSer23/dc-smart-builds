function D.keep_sidestep(prev,hero,p,dest_x,dest_y,def,blockers,filter)
	if not (prev and prev.pos and prev.start) then return false end
	local age=def.gt-prev.at
	if age<0 or age>=0.33 or (age>=0.15 and not NPC.IsRunning(hero)) then return false end
	local a,b=prev.pos,prev.start
	local dx,dy=a.x-p.x,a.y-p.y
	local len2=dx*dx+dy*dy
	if len2<68^2 or len2>390^2 or dx*(a.x-b.x)+dy*(a.y-b.y)<=0 then return false end
	if age>=0.23 and (b.x-p.x)^2+(b.y-p.y)^2<23^2 then return false end
	if not prev.target and prev.requested then
		local x,y=prev.requested.x-p.x,prev.requested.y-p.y
		local nx,ny=dest_x-p.x,dest_y-p.y
		if x*nx+y*ny<0.82*math.sqrt((x*x+y*y)*(nx*nx+ny*ny)) then return false end
	end
	local ok,clear=check_walkable(p.x,p.y,a.x,a.y,p.z)
	if not ok or not clear or segment_bodyblocked(p.x,p.y,a.x,a.y,def.hull,blockers) then return false end
	local s=HAZ.eval_segment(p.x,p.y,a.x,a.y,def.gt,def.ms,filter,face_time(hero,a.x,a.y,p.z),WHEEL_ORDER)
	return s.end_danger==0 and not (s.imminent_mid or s.outside_safe or s.other_hit or s.guarded
		or s.wheel_hits or s.bounce or s.blast_hit or s.landing)
end

function D.jelly_path(hero,p,x,y,def,filter_fn)
	local dx,dy=x-p.x,y-p.y
	local len=math.sqrt(dx*dx+dy*dy)
	if len<1 or def.ms<=0 then return false end
	local look=math.min(len,def.ms*1.25+32)
	local a,b=p.x+dx*look/len,p.y+dy*look/len
	local seg=HAZ.eval_segment(p.x,p.y,a,b,def.gt,def.ms,filter_fn,face_time(hero,a,b,p.z),
		{lag=math.max(WHEEL_DELAY,auto_latency()+0.05),hull=def.hull,other_ms=def.other_ms})
	if not seg.jelly_slack or seg.other_hit or seg.imminent_mid or seg.guarded or seg.wheel_hits
		or seg.end_danger>0 or seg.outside_safe or seg.exposure>0 then return false end
	local ok,direct=check_walkable(p.x,p.y,a,b,p.z)
	return ok and direct
end

function D.chain_return(hero,p,x,y,def,filter)
	local e=D.chain_exit
	if not e then return false end
	local h=e.h
	if def.gt<e.at or def.gt>=e.until_t or hero~=e.hero or shared.in_airlock
		or (h.src_ent and (not Entity.IsEntity(h.src_ent) or not Entity.IsAlive(h.src_ent))) then
		D.chain_exit=nil
		return false
	end
	for _,shot in ipairs(HAZ.active_list()) do
		if shot.chain_frost and shot.layer=="lin" and shot.source_idx==h.source_idx and (shot.launch or shot.t0)>=e.at-0.09 then
			D.chain_exit=nil
			return false
		end
	end
	local dx,dy=x-p.x,y-p.y
	local len=math.sqrt(dx*dx+dy*dy)
	if len<1 then return false end
	local rx,ry=p.x-h.x,p.y-h.y
	local side=rx*h.uy-ry*h.ux
	local drift=dx*h.uy-dy*h.ux
	if side*drift>=0 then return false end
	local f=math.min(1,def.ms*(e.until_t-def.gt)/len,math.abs(side/drift))
	local ahead=(rx+dx*f)*h.ux+(ry+dy*f)*h.uy
	return ahead>=-def.hull and ahead<=h.dist+def.hull and math.abs(side+drift*f)<e.pad
		and filter(h,math.max(0,h.t_hit-def.gt))
end

function D.returns_to_hazard(hero,p,x,y,def,filter)
	if D.chain_exit and D.chain_return(hero,p,x,y,def,filter) then return true end
	local dx,dy=x-p.x,y-p.y
	local len2=dx*dx+dy*dy
	if len2<1 then return false end
	local function crosses(h,until_t)
		local left=until_t-def.gt
		if left<=0 then return false end
		local rx,ry=p.x-h.x,p.y-h.y
		local toward=-(rx*dx+ry*dy)
		if toward<=0 then return false end
		local f=math.min(1,toward/len2,def.ms*left/math.sqrt(len2))
		local radius=h.r+def.hull+(h.ravage and 48 or HAZ.METEOR_PAD)
		return (rx+dx*f)^2+(ry+dy*f)^2<radius^2 and filter(h,math.max(0,h.t_hit-def.gt))
	end
	local prev=D.meteor_exit
	if prev then
		local h=prev.h
		local deadline=h.meteor_timer and h.meteor_timer+0.25 or h.t_hit+0.95
		if def.gt<prev.at or def.gt>=deadline or (prev.hero and hero~=prev.hero) then D.meteor_exit=nil
		elseif crosses(h,deadline) then return true end
	end
	for _,h in ipairs(HAZ.active_list()) do
		if h.sh=="circle" and (h.ravage or meteor(h)) and h.x and h.y and h.r and h.t_hit
			and crosses(h,h.ravage and h.t_hit or (h.t_exp or h.t_hit)) then return true end
	end
	return false
end

function D.light_entry(hero,p,sz,def,filter_fn)
	if not sz or def.tethered then return end
	local lx,ly=spotlight_lead(sz)
	local a=math.atan(ly-p.y,lx-p.x)
	local d=math.sqrt((lx-p.x)^2+(ly-p.y)^2)
	local gap=math.sqrt((sz.x-p.x)^2+(sz.y-p.y)^2)
	local best,score,reason
	local function test(x,y,route)
		local left=math.sqrt((sz.x-x)^2+(sz.y-y)^2)
		if left>=gap-18 then return end
		if not route then
			local ok,line=check_walkable(p.x,p.y,x,y,p.z)
			if not ok or not line then reason="lane";return end
		else
			local dest=Vector(x,y,p.z)
			if GridNav and GridNav.IsTraversable and not GridNav.IsTraversable(dest) then reason="grid";return end
			if World and World.GetGroundZ then
				local z=World.GetGroundZ(x,y)
				if z and math.abs(z-p.z)>64 then reason="height";return end
			end
		end
		local turn=face_time(hero,x,y,p.z)
		local seg=HAZ.eval_segment(p.x,p.y,x,y,def.gt,def.ms,filter_fn,turn,WHEEL_ORDER)
		if seg.end_danger>0 or seg.imminent_mid or seg.guarded or seg.wheel_hits or seg.blast_hit
			or seg.bounce or seg.other_hit or seg.landing or (seg.bounce_slack and seg.bounce_slack<0)
			or (seg.pie_slack and seg.pie_slack<0) or (seg.wheel_gap and seg.wheel_gap<0) then
			reason=seg.first_hit and seg.first_hit.label or "impact"
			return
		end
		local value=gap-left+((not seg.outside_safe) and 500 or 0)-(seg.exposure or 0)*370-turn*90
		if not best or value>score then
			best={x=x,y=y,z=p.z,safe=not seg.outside_safe,light_route=true,
				approach=route and "engine" or "step",t_reach=turn+math.sqrt((x-p.x)^2+(y-p.y)^2)/math.max(1,def.ms)}
			score=value
		end
	end
	for _,off in ipairs({0,0.44,-0.44,0.91,-0.91,1.22,-1.22}) do
		local length=math.min(d,math.max(116,def.ms*0.52))
		test(p.x+length*math.cos(a+off),p.y+length*math.sin(a+off),false)
	end
	if not best then
		test(lx,ly,true)
		if not best and (lx~=sz.x or ly~=sz.y) then test(sz.x,sz.y,true) end
		if not best then
			local r=math.max(32,(sz.r or 305)-math.max(98,(def.hull or 24)+74))
			local dir=math.atan(p.y-sz.y,p.x-sz.x)
			for i=0,7 do
				local angle=dir+i*math.pi/4
				test(sz.x+r*math.cos(angle),sz.y+r*math.sin(angle),true)
			end
		end
	end
	return best,reason
end

function D.boss_approach(hero,u,reach,previous)
	local p=Entity.GetAbsOrigin(hero)
	local dx,dy=u.x-p.x,u.y-p.y
	local d=math.sqrt(dx*dx+dy*dy)
	if d<=reach or D.active or D.pending or nearest_spotlight(p.x,p.y) then return end
	local def=hero_defenses(hero)
	local _,blocks=collect_enemies(hero,p,false,def.gt)
	local angle=math.atan(dy,dx)
	local length=math.min(280,d-reach+35)
	local sign=previous and previous.npc==u.npc and previous.until_t>def.gt and previous.side or 1
	local function route(a,step,sideways)
		local x,y=p.x+math.cos(a)*step,p.y+math.sin(a)*step
		if not sideways and (x-u.x)^2+(y-u.y)^2>=(d-6)^2 then return end
		local ok,clear=check_walkable(p.x,p.y,x,y,p.z)
		if not ok or not clear or segment_bodyblocked(p.x,p.y,x,y,def.hull,blocks) then return end
		local seg=HAZ.eval_segment(p.x,p.y,x,y,def.gt,def.ms,nil,face_time(hero,x,y,p.z),WHEEL_ORDER)
		if seg.imminent_mid or seg.outside_safe or seg.guarded or seg.wheel_hits or seg.blast_hit
			or seg.bounce or seg.end_danger>0 or seg.exposure>0 then return end
		return Vector(x,y,p.z)
	end
	local direct=route(angle,length)
	if direct then return direct end
	for _,offset in ipairs({0.52,0.95,1.25}) do
		for _,side in ipairs({sign,-sign}) do
			local step=math.min(length,185,d*math.cos(offset))
			local dest=route(angle+offset*side,step)
			if dest then return dest,{npc=u.npc,side=side,until_t=def.gt+0.45} end
		end
	end
	if not (previous and previous.npc==u.npc and previous.until_t>def.gt and previous.sideways) then
		for _,side in ipairs({sign,-sign}) do
			local dest=route(angle+side*math.pi/2,112,true)
			if dest then return dest,{npc=u.npc,side=side,until_t=def.gt+0.45,sideways=true} end
		end
	end
end
