function D.draw_preview()
	if not cfg.show_preview then return end
	if font and HAZ.coverage then
		local det, miss, pct = HAZ.coverage()
		if det + miss > 0 then
			local txt = string.format("Coverage %s (%d/%d)", pct and string.format("%.0f%%", pct) or "N/A", det, det + miss)
			local scr = Render.ScreenSize()
			local sz = Render.TextSize(font, 12, txt)
			if scr and sz then
				local x = math.floor((scr.x - sz.x) * 0.5)
				Render.FilledRect(Vec2(x - 10, 118), Vec2(x + sz.x + 10, 126 + sz.y), Color(18, 18, 22, 200), 5, Enum.DrawFlags.RoundCornersAll)
				Render.Text(font, 12, txt, Vec2(x, 122), (miss == 0 or (pct or 0) >= 95) and COL_PREVIEW or COL_TANK)
			end
		end
	end
	local pv = D.last_preview
	if not pv or (os.clock() - (pv.t or 0)) > 0.25 then return end
	local p0, v0 = Render.WorldToScreen(Vector(pv.hx, pv.hy, (pv.hz or 0) + 25))
	if pv.gx and pv.gy then
		local p1, v1 = Render.WorldToScreen(Vector(pv.gx, pv.gy, (pv.gz or pv.hz or 0) + 25))
		if (v0 or v1) and p0 and p1 then
			Render.Line(p0, p1, pv.col or COL_PREVIEW, 3.0)
			Render.FilledCircle(p1, 5.5, pv.col or COL_PREVIEW)
			if font and pv.tag then
				Render.Text(font, 12, pv.tag, Vec2(p1.x + 8, p1.y - 8), pv.col or COL_PREVIEW)
			end
		end
	elseif v0 and p0 and font and pv.tag then
		Render.Text(font, 12, pv.tag, Vec2(p0.x - 36, p0.y - 34), pv.col or COL_TANK)
	end
end

function D.reset()
	D.prec_hit, D.prec_block_t, D.prec_last, D.prec_free_until = false, nil, nil, nil
	D.issued_step = false
	D.step_order, D.step_dest = nil, nil
	D.running = false
	shared.dc_dodger_native_active = false
	detour_side, detour_until = 0, 0
	D.state = "idle"
	D.active = false
	D.pending = nil
	D.last_reason = ""
	D.last_preview = nil
	D.commit = nil
	shared.dc_dodger_pending = nil
	D.recentering = false
	shared.dc_spotlight_active = false
	last_hold = false
	last_move_t, last_move_x, last_move_y = 0, nil, nil
	last_move_log_t, last_move_defer_t = 0, 0
	last_escape_t = 0
	escape_sent = {}
	enemy_vel = {}
	tick_scan = {}
	stall_dirs = {}
	stall_streak = {n = 0, x = 0, y = 0, last_t = 0, yield_until = 0}
	def_cache = setmetatable({}, {__mode = "k"})
	D.light_source = nil
end

function D.set_preview(on)
	cfg.show_preview = on == true
end

function D.release()
	D.reset()
end

function D.can_cast_at(hero, ab, pt)
	if not shared.dc_dodger_native_active or not pt then return true end
	local p = Entity.GetAbsOrigin(hero)
	local dx, dy = pt.x-p.x, pt.y-p.y
	local dist = math.sqrt(dx*dx+dy*dy)
	if dist < 1 then return true end
	local range = Ability.GetCastRange and Ability.GetCastRange(ab) or 0
	if range > 0 then range = range + (NPC.GetCastRangeBonus and NPC.GetCastRangeBonus(hero) or 0) end
	if dist <= range - 8 then return true end
	if D.active or D.pending or #HAZ.safe_zones()>0 then return false end
	if #HAZ.active_list() == 0 and #HAZ.safe_zones() == 0 then return true end
	local fraction = math.min(1, math.max(32, dist-range+24)/dist)
	local x,y = p.x+dx*fraction,p.y+dy*fraction
	local def = hero_defenses(hero)
	local seg = HAZ.eval_segment(p.x,p.y,x,y,def.gt,def.ms,nil,face_time(hero,x,y,p.z),WHEEL_ORDER)
	if seg.max_danger > 0 or seg.imminent_mid or seg.outside_safe or seg.exposure > 0 then return false end
	local ok, clear = check_walkable(p.x,p.y,x,y,p.z)
	return ok and clear
end

function D.light_attack_ok(hero,sz,hx,hy)
	if not sz then return true end
	local dx,dy=hx-sz.x,hy-sz.y
	local vx,vy=sz.vx or 0,sz.vy or 0
	local r=math.max(45,(sz.r or 305)-math.max(60,(NPC.GetHullRadius(hero) or 24)+36))
	if dx*dx+dy*dy>r*r then return false end
	if vx*vx+vy*vy<=45^2 then return true end
	local limit=math.min(r,light_core(sz)+48)
	return (dx-vx*0.36)^2+(dy-vy*0.36)^2<=limit*limit
end

function D.melee_pressure(x,y,enemies,hp)
	local cost=0
	for _,e in ipairs(enemies or {}) do
		if not e.is_anchor and not e.ranged then
			local r=math.min(375,(e.reach or 175)+80)
			local d2=math.min((x-e.x)^2+(y-e.y)^2,(x-(e.px or e.x))^2+(y-(e.py or e.y))^2)
			if d2<r*r then cost=cost+80+200*(1-d2/(r*r)) end
		end
	end
	return -math.min(950,cost*((hp or 1)<0.6 and 1.5 or 1))
end

function D.cm_exit_path(hero,p,land,delay)
	if D.active or D.pending or #HAZ.safe_zones()>0 then return false end
	local t=gt_now()
	if not land then
		local here=HAZ.query(p.x,p.y,t,nil,30)
		return here.danger<=0 and not here.outside_safe and HAZ.query(p.x,p.y,t+delay,nil,30).danger<=0
	end
	local ok,line=check_walkable(p.x,p.y,land.x,land.y,p.z)
	if not (ok and line) then return false end
	local length=math.sqrt((p.x-land.x)^2+(p.y-land.y)^2)
	local turn=face_time(hero,land.x,land.y,p.z)+WHEEL_ORDER.lag
	local function avoid(hz) return hz.sh~="tracking" end
	local seg=HAZ.eval_segment(p.x,p.y,land.x,land.y,t,length/math.max(0.06,delay),avoid,turn)
	if seg.imminent_mid or seg.end_danger>0 or seg.guarded or seg.outside_safe or seg.other_hit then return false end
	local arrival=t+delay+turn
	for _,at in ipairs({arrival,arrival+0.22}) do
		local c=HAZ.query(land.x,land.y,at,avoid,24)
		if c.danger>0 or c.outside_safe then return false end
	end
	return true
end

function D.spotlight_action(hero, tx, ty, target)
	local p = Entity.GetAbsOrigin(hero)
	local sz = nearest_spotlight(p.x,p.y)
	if not sz or not tx or not ty then return "wait" end
	local def = hero_defenses(hero)
	local dx,dy = tx-p.x,ty-p.y
	local dist = math.sqrt(dx*dx+dy*dy)
	local melee = not NPC.IsRanged(hero)
	local range = (NPC.GetAttackRange(hero) or 150) + (NPC.GetAttackRangeBonus and NPC.GetAttackRangeBonus(hero) or 0)
	if melee and target and Entity.IsNPC(target) then range = range + (NPC.GetHullRadius(hero) or 24) + (NPC.GetHullRadius(target) or 24) end
	if not D.light_attack_ok(hero,sz,p.x,p.y) then return "wait" end
	if dist <= range-8 then return "attack" end
	local moving = (sz.vx or 0)^2+(sz.vy or 0)^2>45^2
	if def.hp_frac<0.42 or D.recentering and moving then return "wait" end
	local radius = math.max(24,light_core(sz)-20)
	if not melee and math.sqrt((tx-sz.x)^2+(ty-sz.y)^2)>radius+range-8 then return "wait" end
	local step = math.min(dist,math.max(28,dist-range+24),def.ms*0.52)
	local best, gain = nil, 12
	local enemies,blockers = collect_enemies(hero,p,false,def.gt)
	local bearing = math.atan(dy,dx)
	for _,angle in ipairs({0,0.42,-0.42,0.85,-0.85,1.25,-1.25}) do
		local x,y = p.x+step*math.cos(bearing+angle),p.y+step*math.sin(bearing+angle)
		local rx,ry = x-sz.x,y-sz.y
		local r = math.sqrt(rx*rx+ry*ry)
		if r > radius then x,y = sz.x+radius*rx/r,sz.y+radius*ry/r end
		local progress = dist-math.sqrt((tx-x)^2+(ty-y)^2)
		local score = progress
		if enemies and #enemies>=3 then score = score+D.melee_pressure(x,y,enemies,def.hp_frac)*0.16 end
		if score > gain and (melee or dist-progress<=range-8 or (not moving and progress>24)) then
			local ok,clear = check_walkable(p.x,p.y,x,y,p.z)
			if ok and clear and not segment_bodyblocked(p.x,p.y,x,y,def.hull,blockers) then
				local turn = face_time(hero,x,y,p.z)
				local dt = math.min(0.65,turn+math.sqrt((x-p.x)^2+(y-p.y)^2)/def.ms+0.12)
				local fx,fy = x-sz.x-(sz.vx or 0)*dt,y-sz.y-(sz.vy or 0)*dt
				local seg = HAZ.eval_segment(p.x,p.y,x,y,def.gt,def.ms,nil,turn,WHEEL_ORDER)
				if fx*fx+fy*fy <= radius*radius and not seg.outside_safe and not seg.imminent_mid
					and seg.max_danger == 0 and seg.exposure == 0 then
					best,gain = Vector(x,y,p.z),score
				end
			end
		end
	end
	if best then return "move",best end
	return "wait"
end

return D
end
