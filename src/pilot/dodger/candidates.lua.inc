local function build_candidates(hx, hy, hull, q, ctx, spot_sz, t, tether_anchor, lanes, ms)
	local cands = {}
	local n = 0
	local function add(x, y, tag_bonus, is_commit)
		n = n + 1
		cands[n] = {x = x, y = y, bonus = tag_bonus or 0, is_commit = is_commit == true}
	end

	if D.commit then
		local cdx, cdy = D.commit.x - hx, D.commit.y - hy
		if cdx * cdx + cdy * cdy >= 14 * 14 then
			add(D.commit.x, D.commit.y, 460, true)
		end
	end
	if tether_anchor then
		add(tether_anchor.x, tether_anchor.y, 180)
		for i = 1, 8 do
			local k = (i - 1) * 3 + 1
			add(tether_anchor.x + RAY_COS[k] * 135, tether_anchor.y + RAY_SIN[k] * 135, 160)
			add(tether_anchor.x + RAY_COS[k] * 260, tether_anchor.y + RAY_SIN[k] * 260, 120)
		end
	end

	local pri = q.primary
	if not (spot_sz or tether_anchor) then
		D.exit_angles(add,hx,hy,hull,pri,ctx)
		D.volley_edges(add,hx,hy,hull,pri,ctx)
	end
	D.ball_angles(add,hx,hy,hull,pri)
	if pri and (pri.bounce or pri.burn) then
		HAZ.escape.fire_tangents(HAZ.active_list(),hx,hy,hull,t,add)
	end
	if pri and pri.time_field then HAZ.escape.time_edges(pri,hx,hy,hull,add) end
	if pri and (pri.swipe_reach or pri.trample or (pri.pulverize and pri.precaution) or ((pri.spire or pri.frost_aura) and pri.vx and pri.vy)) then HAZ.escape.candidates(pri,hx,hy,hull,add) end
	if pri and (pri.burn or pri.whip or pri.gaoler or (q.escape and q.escape.gaoler) or (pri.bounce and pri.landing)) then
		HAZ.escape.field_edges(HAZ.active_list(),hx,hy,hull,t,RAY_COS,RAY_SIN,add,ms)
	end
	if pri and (pri.acid or pri.burn or pri.gaoler or (pri.bounce and pri.landing)) then
		local edge=pri.r+hull+(pri.gaoler and 115 or 68)
		local bearing=math.atan(hy-pri.y,hx-pri.x)
		for i=-2,2 do
			local a=bearing+i*math.pi/6
			add(pri.x+edge*math.cos(a),pri.y+edge*math.sin(a),570-65*math.abs(i))
		end
	end
	if pri and pri.flop then
		local track=pri.track
		local ux,uy=pri.ux or (track and track.ux),pri.uy or (track and track.uy)
		if ux and uy then
			local side=(hy-pri.y)*ux-(hx-pri.x)*uy
			for _,sign in ipairs({1,-1}) do
				local delta=sign*(360+hull+60)-side
				add(hx-uy*delta,hy+ux*delta,950)
			end
		end
	end
	if meteor(pri) then
		local edge = (pri.r or 275) + hull + HAZ.METEOR_PAD + 36
		for i=1,RAY_N do
			add(pri.x+RAY_COS[i]*edge,pri.y+RAY_SIN[i]*edge,540)
		end
	end
	if pri and pri.infest then HAZ.infest_exits(add,hx,hy,hull,RAY_COS,RAY_SIN) end
	if pri and (pri.radial_ray or pri.pugna_warning or pri.icicle_warning) then radial_gaps(add,hx,hy,hull,t,pri) end
	local d_out = math.max(64, (q.max_dout or 120) + 40)
	if q.spread then
		local r = math.max(70,q.spread + 24)
		for i=1,RAY_N do add(hx+RAY_COS[i]*r,hy+RAY_SIN[i]*r,100) end
	end
	local sz = q.safe_zone or spot_sz

	if sz and sz.x and sz.y then
		local lx, ly, sr = spotlight_lead(sz)
		add(lx, ly, 960)
		add(sz.x, sz.y, 820)
		for i = 1, 8 do
			local k = (i - 1) * 3 + 1
			add(lx + RAY_COS[k] * sr * 0.28, ly + RAY_SIN[k] * sr * 0.28, 420)
			add(lx + RAY_COS[k] * sr * 0.62, ly + RAY_SIN[k] * sr * 0.62, 140)
		end
		if q.outside_safe then
			local angle=math.atan(ly-hy,lx-hx)
			for _,turn in ipairs({0.65,-0.65,1.10,-1.10,1.48,-1.48}) do
				for _,step in ipairs({115,210}) do
					add(hx+step*math.cos(angle+turn),hy+step*math.sin(angle+turn),-250)
				end
			end
		end
		if pri and pri.sh == "capsule" and pri.ux then
			local px, py = -pri.uy, pri.ux
			if pri.hook then
				local middle=(lx-pri.x)*px+(ly-pri.y)*py
				local along=(hx-lx)*pri.ux+(hy-ly)*pri.uy
				for _, side in ipairs({1, -1}) do
					for _,pad in ipairs({28,48}) do
						local offset=side*((pri.w or 175)+hull+pad)-middle
						if math.abs(offset)<=sr then
							local span=math.sqrt(sr*sr-offset*offset)
							local step=math.max(-span,math.min(span,along))
							add(lx+offset*px+step*pri.ux,ly+offset*py+step*pri.uy,1350)
						end
					end
				end
			end
			for _, r in ipairs({d_out, d_out + 85}) do
				for _, s in ipairs({1, -1}) do
					local cx, cy = hx + px * r * s, hy + py * r * s
					local sdx, sdy = cx - lx, cy - ly
					local sd = math.sqrt(sdx * sdx + sdy * sdy)
					if sd > sr then
						cx = lx + (sdx / sd) * sr
						cy = ly + (sdy / sd) * sr
					end
					add(cx, cy, 420)
				end
			end
		end
		return cands
	end

	if pri and pri.sh == "capsule" and pri.ux and pri.x then
		local ux, uy = pri.ux, pri.uy
		local px, py = -uy, ux
		local along = (hx-pri.x)*ux+(hy-pri.y)*uy
		local half_w = (pri.flame and HAZ.fire_width(pri,along) or HAZ.line_radius(pri,along))
			+ hull + (pri.wheel and HAZ.WHEEL_PAD or 20)
		local perp_s = (hx - pri.x) * px + (hy - pri.y) * py
		local near_s = (perp_s >= 0) and 1 or -1
		local abs_p = math.abs(perp_s)
		local d_near = math.max(56, (half_w - abs_p) + 38)
		local d_far  = math.max(64, (half_w + abs_p) + 38)
		if pri.flame or pri.charge or pri.hook or pri.ice_aim then
			if pri.flame then
				local cut=math.min(math.max(0,along),(d_near+40)*0.35355)
				local side_gap=math.max(65,HAZ.fire_width(pri,along-cut)+hull+94-abs_p)
				add(hx+px*near_s*side_gap-ux*cut,hy+py*near_s*side_gap-uy*cut,880)
				local r=math.sqrt(along*along+perp_s*perp_s)
				local tip=pri.dist+pri.w+hull+88
				if r>80 and tip>r and tip-r<d_near+175 then
					add(pri.x+(hx-pri.x)*tip/r,pri.y+(hy-pri.y)*tip/r,885)
				end
				local end_gap=pri.dist+pri.w+hull+64-along
				if end_gap>0 and end_gap<d_near+140 then
					add(hx+ux*end_gap,hy+uy*end_gap,815)
				end
				local back=math.min(math.max(0,along)+65,245)
				local side=math.max(72,HAZ.fire_width(pri,along-back)+hull+78-abs_p)
				add(hx+px*near_s*side-ux*back,hy+py*near_s*side-uy*back,790)
				add(hx-px*near_s*(side+2*abs_p)-ux*back,hy-py*near_s*(side+2*abs_p)-uy*back,630)
			end
			local side=d_near+45
			add(hx+px*near_s*side,hy+py*near_s*side,780)
			add(hx-px*near_s*(d_far+45),hy-py*near_s*(d_far+45),590)
		end

		for _, extra in ipairs({0, 95, 195}) do
			local rn = d_near + extra
			add(hx + px * near_s * rn, hy + py * near_s * rn, 320 - extra * 0.4)
			add(hx + (px * near_s * 0.92 + ux * 0.38) * rn, hy + (py * near_s * 0.92 + uy * 0.38) * rn, 200 - extra * 0.3)
			add(hx + (px * near_s * 0.92 - ux * 0.38) * rn, hy + (py * near_s * 0.92 - uy * 0.38) * rn, 200 - extra * 0.3)
		end
		for _, extra in ipairs({0, 100}) do
			local rf = d_far + extra
			add(hx - px * near_s * rf, hy - py * near_s * rf, 180)
			add(hx + (-px * near_s * 0.92 - ux * 0.38) * rf, hy + (-py * near_s * 0.92 - uy * 0.38) * rf, 110)
		end
		if pri.wheel then
			local left,right = -math.huge,math.huge
			for _,h in ipairs(HAZ.active_list()) do
				if h ~= pri and h.wheel and h.sh == "capsule" and h.x then
					local dot = ux*h.ux+uy*h.uy
					if math.abs(dot) > 0.45 then
						local offset = ((h.y-hy)*h.ux-(h.x-hx)*h.uy)/dot
						local along = (hx+px*offset-h.x)*h.ux+(hy+py*offset-h.y)*h.uy
						local eta = along/h.spd-(t-h.t0)
						if eta >= 0 and eta <= 1.6 then
							local span = (h.w+hull+HAZ.WHEEL_PAD)/math.abs(dot)
							if offset < -perp_s then left = math.max(left,offset+span)
							else right = math.min(right,offset-span) end
						end
					end
				end
			end
			for _,mid in ipairs({(left-perp_s-half_w)/2,(right-perp_s+half_w)/2}) do
				if math.abs(mid) <= 400 and math.abs(mid+perp_s) > half_w-HAZ.WHEEL_PAD then
					add(hx+px*mid,hy+py*mid,360)
				end
			end
			local offsets={}
			for _,h in ipairs(lanes) do
				local dot = ux*h.ux+uy*h.uy
				if math.abs(dot)>0.99 then
					local off = ((h.y-hy)*h.ux-(h.x-hx)*h.uy)/dot
					local eta = ((hx-h.x)*h.ux+(hy-h.y)*h.uy)/h.spd+h.t0-t
					if eta > -0.10 and eta < WHEEL_HORIZON then offsets[#offsets+1] = off end
				end
			end
			table.sort(offsets)
			for i=2,#offsets do
				local mid = (offsets[i]+offsets[i-1])/2
				if math.abs(mid)<=540 and offsets[i]-offsets[i-1]>=2*(half_w-HAZ.WHEEL_PAD) then
					add(hx+px*mid,hy+py*mid,480)
					D.crossing_gaps(add,lanes,hx,hy,t,ux,uy,mid,hull)
				end
			end
			local dense = (q.wheel_count or 0) >= 16
			for i=1,RAY_N do
				local x,y = RAY_COS[i],RAY_SIN[i]
				if dense then
					if i%2 == 1 then add(hx+x*165,hy+y*165,55) end
					add(hx+x*315,hy+y*315,35)
					if i%2 == 0 then add(hx+x*425,hy+y*425,15) end
				else
					add(hx+x*86,hy+y*86,55)
					add(hx+x*178,hy+y*178,85)
					if i%2 == 0 then add(hx+x*265,hy+y*265,70) end
					if i%2 == 1 then add(hx+x*355,hy+y*355,45) end
					if i%3 == 0 then add(hx+x*440,hy+y*440,20) end
				end
			end
			if pri.ax and pri.ay then
				local adx, ady = pri.ax - hx, pri.ay - hy
				local al = math.sqrt(adx * adx + ady * ady)
				if al > 160 then
					local aux, auy = adx / al, ady / al
					add(hx + aux * math.min(al, 220), hy + auy * math.min(al, 220), 95)
					add(hx + aux * math.min(al, 360), hy + auy * math.min(al, 360), 80)
					add(hx + aux * math.min(al, 480), hy + auy * math.min(al, 480), 55)
				end
			end
			return cands
		end
		local r_ov = math.min(460, d_near + 120)
		for i = 1, 12 do
			local k = i * 2 - 1
			add(hx + RAY_COS[k] * r_ov, hy + RAY_SIN[k] * r_ov, 40)
		end
		return cands
	end

	if pri and (pri.spire or pri.frost_aura) then
		local dx,dy=hx-pri.x,hy-pri.y
		local d = math.sqrt(dx * dx + dy * dy)
		local bearing=math.atan(dy,dx)
		local lead=math.min(pri.lead,math.max(0.12,(pri.r+hull+56-d)/math.max(100,ms)))
		for i=-3,3 do
			local a=bearing+i*math.pi/6
			local r=pri.r+hull+56
			add(pri.x+pri.vx*lead+r*math.cos(a),pri.y+pri.vy*lead+r*math.sin(a),420-45*math.abs(i))
		end
	end
	if pri and (pri.bounce or pri.spire or pri.frost_aura) and pri.sh == "moving_unit" then
		local speed = math.sqrt(pri.vx^2+pri.vy^2)
		if speed > 50 then
			local nx,ny = -pri.vy/speed,pri.vx/speed
			local offset = (hx-pri.x)*nx+(hy-pri.y)*ny
			for _, side in ipairs({1, -1}) do
				local travel = side*(pri.r+hull+42)-offset
				add(hx+nx*travel,hy+ny*travel,430)
			end
		end
	end
	local overlap_circles = 0
	if pri and (pri.sh == "circle" or pri.sh == "zone" or pri.sh == "wheel_proj") and pri.x and pri.y then
		local r_exit = (pri.sh == "wheel_proj") and 250 or ((pri.r or 240) + hull + 38)
		local dx,dy=hx-pri.x,hy-pri.y
		local dl = math.sqrt(dx * dx + dy * dy)
		if pri.icicle_warning and dl>8 then
			local a=math.atan(dy,dx)
			for i=-2,2 do
				local off=i*math.pi/8
				add(pri.x+(r_exit+60)*math.cos(a+off),pri.y+(r_exit+60)*math.sin(a+off),620-95*math.abs(i))
			end
		end
		if pri.pugna_warning and dl>8 then
			local rr=math.max(r_exit,(205+hull+18+36)/math.sin(math.pi/10))
			for _,off in ipairs({0,0.28,-0.28,0.55,-0.55}) do
				local a=math.atan(dy,dx)+off
				add(pri.x+rr*math.cos(a),pri.y+rr*math.sin(a),980-math.abs(off)*320)
			end
		end
		if pri.break_tether then
			local base_a = (dl > 8) and math.atan(dy, dx) or 0
			for _, ang_off in ipairs({0, 0.42, -0.42, 0.85, -0.85, 1.30, -1.30}) do
				local a = base_a + ang_off
				local ca, sa = math.cos(a), math.sin(a)
				local pen = math.abs(ang_off) * 140
				add(hx + ca * 240, hy + sa * 240, 260 - pen)
				add(hx + ca * 400, hy + sa * 400, 360 - pen)
				add(hx + ca * 560, hy + sa * 560, 420 - pen)
			end
		end
		if pri.ravage and pri.sh=="circle" then
			r_exit=math.max(r_exit,pri.r+hull+140)
		end
		if pri.sh ~= "wheel_proj" and dl > r_exit - 48 then
			r_exit = dl + 48
		end
		if dl > 8 then
			local ux, uy = dx / dl, dy / dl
			add(pri.x + ux * r_exit, pri.y + uy * r_exit, 380)
			add(pri.x + ux * (r_exit + 95), pri.y + uy * (r_exit + 95), 260)
		end
		for i = 1, 16 do
			local a = ((i - 1) / 16) * math.pi * 2
			add(pri.x + math.cos(a) * r_exit, pri.y + math.sin(a) * r_exit, 140)
		end
		if pri.sh == "wheel_proj" then
			for i=1,RAY_N do
				local rx, ry = RAY_COS[i], RAY_SIN[i]
				add(hx + rx * 175, hy + ry * 175, 70)
				if (i % 2) == 0 then add(hx + rx * 285, hy + ry * 285, 65) end
				if (i % 2) == 1 then add(hx + rx * 395, hy + ry * 395, 45) end
			end
			if pri.ax and pri.ay then
				local adx, ady = pri.ax - hx, pri.ay - hy
				local al = math.sqrt(adx * adx + ady * ady)
				if al > 140 then
					local aux, auy = adx / al, ady / al
					add(hx + aux * math.min(al, 240), hy + auy * math.min(al, 240), 110)
					add(hx + aux * math.min(al, 390), hy + auy * math.min(al, 390), 90)
				end
			end
		end
		if pri.sh == "circle" then
			local rep_x, rep_y = (dl > 1 and dx / dl or 0), (dl > 1 and dy / dl or 0)
			local hlist = HAZ.active_list()
			for i = 1, #hlist do
				local h2 = hlist[i]
				if h2 ~= pri and h2.sh == "circle" and h2.x and h2.y and h2.t >= TIER_HEAVY then
					local cdx, cdy = h2.x - pri.x, h2.y - pri.y
					local cd = math.sqrt(cdx * cdx + cdy * cdy)
					local r2_exit = (h2.r or 240) + hull + 44
					if cd > 20 and cd < (r_exit + r2_exit + 180) then
						overlap_circles = overlap_circles + 1
						local nx, ny = -cdy / cd, cdx / cd
						local mx, my = (pri.x + h2.x) * 0.5, (pri.y + h2.y) * 0.5
						if pri.nether_pre and h2.nether_pre then
							for _,pad in ipairs({6,32}) do
								local r1,r2=pri.r+hull+pad,h2.r+hull+pad
								local along=(r1*r1-r2*r2+cd*cd)/(2*cd)
								local height=math.sqrt(math.max(0,r1*r1-along*along))
								local x,y=pri.x+cdx*along/cd,pri.y+cdy*along/cd
								if height>0 then
									add(x+nx*height,y+ny*height,180+pad*6)
									add(x-nx*height,y-ny*height,180+pad*6)
								end
							end
						end
						local h_off = math.max(r_exit, r2_exit) + 32
						add(mx + nx * h_off, my + ny * h_off, 340)
						add(mx - nx * h_off, my - ny * h_off, 340)
						add(mx + nx * (h_off + 115), my + ny * (h_off + 115), 240)
						add(mx - nx * (h_off + 115), my - ny * (h_off + 115), 240)
						local hdx, hdy = hx - h2.x, hy - h2.y
						local hd = math.sqrt(hdx * hdx + hdy * hdy)
						if hd > 1 and hd < r2_exit + 160 then
							rep_x = rep_x + hdx / hd
							rep_y = rep_y + hdy / hd
						end
					end
				end
			end
			if overlap_circles > 0 then
				local rl = math.sqrt(rep_x * rep_x + rep_y * rep_y)
				if rl > 0.15 then
					local rux, ruy = rep_x / rl, rep_y / rl
					add(hx + rux * 260, hy + ruy * 260, 290)
					add(hx + rux * 410, hy + ruy * 410, 250)
					add(hx + rux * 540, hy + ruy * 540, 190)
				end
			end
		end
	end

	if pri and pri.sh == "cone" and pri.x then
		local dx,dy=hx-pri.x,hy-pri.y
		local dl = math.max(120, math.sqrt(dx * dx + dy * dy))
		local base_a = math.atan(dy, dx)
		local ha = (pri.ang or 0.65) + 0.36
		if HAZ.escape.cleave(pri) then
			local facing=math.atan(pri.fy or 0,pri.fx or 1)
			local radius=(pri.r or 500)+hull+32
			add(pri.x+radius*math.cos(base_a),pri.y+radius*math.sin(base_a),450)
			for _, side in ipairs({-1, 1}) do
				local a=facing+side*(pri.ang or 1.22)
				local x,y=math.cos(a),math.sin(a)
				local proj=math.max(0,dx*x+dy*y)
				add(pri.x+x*proj-side*y*(hull+38),pri.y+y*proj+side*x*(hull+38),420)
			end
		end
		for _, side in ipairs({1, -1}) do
			for _, mult in ipairs({1.0, 1.35}) do
				local a = base_a + side * ha * mult
				add(pri.x + math.cos(a) * dl, pri.y + math.sin(a) * dl, 280)
				add(pri.x + math.cos(a) * math.max(160, dl - 70), pri.y + math.sin(a) * math.max(160, dl - 70), 220)
			end
		end
	end

	if pri and pri.sh == "donut" and pri.x then
		local dx,dy=hx-pri.x,hy-pri.y
		local dl = math.max(1, math.sqrt(dx * dx + dy * dy))
		local ux, uy = dx / dl, dy / dl
		add(hx - ux * (d_out + 75), hy - uy * (d_out + 75), 260)
		add(hx + ux * (d_out + 95), hy + uy * (d_out + 95), 140)
	end

	local r1 = math.max(64, math.min(540, d_out))
	local r2 = math.min(680, r1 + 130)
	local r3 = overlap_circles > 0 and math.min(720, math.max(r2 + 160, 440)) or nil
	for i=1,RAY_N do
		local cx, sy = RAY_COS[i], RAY_SIN[i]
		add(hx + cx * r1, hy + sy * r1, 60)
		if (i % 2) == 1 then
			add(hx + cx * r2, hy + sy * r2, 0)
		end
		if r3 and (i % 2) == 0 then
			add(hx + cx * r3, hy + sy * r3, -10)
		end
	end
	return cands
end
