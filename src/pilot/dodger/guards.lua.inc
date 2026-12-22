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
