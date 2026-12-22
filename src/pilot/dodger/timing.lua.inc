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

local function volley_window(q)
	if q.primary and q.primary.wheel then return math.min(HAZ.WHEEL_LOOK, math.max(1.10, q.min_tti + 0.60)) end
end
local function wheel_phase(ctx)
	local name=tostring((ctx and ctx.encounter) or shared.run_stage)
	if name:find("cogliacci_transformed",1,true) then return 2 end
	if name:find("cogliacci",1,true) then return 1 end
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

local function find_best_escape(hero, hpos, def, q, filter_fn, ctx, spot_sz)
	local hx, hy, hz_z = hpos.x, hpos.y, hpos.z or 0
	local t = def.gt
	local ms = def.ms
	local pull, pull_in = HAZ.lich_pull(t)
	if ctx and (ctx.manual_play or ctx.exit_run or ctx.rush_door) then pull = nil end
	local seg_fn = ctx and ctx.exit_roshan and function(h, tti) return h.roshan or filter_fn(h, tti) end or filter_fn
	local w_lag = math.max(WHEEL_DELAY, math.min(0.18, auto_latency() + 0.05))
	local wheels = {lag=w_lag,look=volley_window(q)}
	local flying_w, spawn_w, w_ax, w_ay = collect_wheels(t)
	local has_wheels = (#flying_w > 0) or (#spawn_w > 0)
	local phase=has_wheels and wheel_phase(ctx)
	local center_d=w_ax and math.sqrt((hx-w_ax)^2+(hy-w_ay)^2)
	local enemies, blockers, close_m, tether_anchor, pack_info, enraged_boss = collect_enemies(hero, hpos, def.tethered, t, tick_scan)
	local cands = build_candidates(hx, hy, def.hull, q, ctx, spot_sz, t, tether_anchor, flying_w, ms)
	local tx, ty = ctx and ctx.target_x, ctx and ctx.target_y
	local is_boss = (ctx and ctx.is_boss) == true
	local kiting = (ctx and ctx.kiting) == true
	local kx, ky = ctx and ctx.kite_x, ctx and ctx.kite_y
	local atk_r = (ctx and ctx.attack_range) or (NPC.GetAttackRange and NPC.GetAttackRange(hero)) or 180
	local is_ranged = (NPC.IsRanged and NPC.IsRanged(hero)) == true or atk_r >= 320
	local is_wheel = (q.primary and q.primary.wheel) == true
	local pugna = q.primary and (q.primary.pugna_ray or q.primary.pugna_warning)
	local is_tether_break = (q.primary and q.primary.break_tether) == true
	local tb_x, tb_y, tb_d0 = nil, nil, 0
	if is_tether_break and q.primary.x and q.primary.y then
		tb_x, tb_y = q.primary.x, q.primary.y
		tb_d0 = math.sqrt((hx - tb_x)^2 + (hy - tb_y)^2)
	end
	local multi_whip = false
	if q.primary and q.primary.label and q.primary.label:find("whip_aoe", 1, true) then
		local wc = 0
		local hlist = HAZ.active_list()
		for i = 1, #hlist do
			local h = hlist[i]
			if h.label and h.label:find("whip_aoe", 1, true) then wc = wc + 1 end
		end
		multi_whip = (wc >= 2)
	end
	local anti_clump = q.anti_clump or 0
	local enr_allies = nil
	if enraged_boss and anti_clump == 0 then
		enr_allies = ally_positions(hero)
	end
	local best_rank = -1
	local clock_now = os.clock()

	local cur_ux, cur_uy = nil, nil
	if D.commit then
		local hdx, hdy = D.commit.x - hx, D.commit.y - hy
		local hl = math.sqrt(hdx * hdx + hdy * hdy)
		if hl > 16 then cur_ux, cur_uy = hdx / hl, hdy / hl end
	elseif NPC.IsRunning and NPC.IsRunning(hero) then
		cur_ux, cur_uy = hero_forward(hero)
	end

	if def.manual_roshan then
		local r = def.manual_roshan
		local dx, dy = hx - r.x, hy - r.y
		local len = math.max(1, math.sqrt(dx * dx + dy * dy))
		local stride = math.max(190, math.min(460, (r.r or 540) + def.hull + 75 - len))
		for _, turn in ipairs({0, -0.83, 0.83, -1.35, 1.35}) do
			local c, s = math.cos(turn) * stride / len, math.sin(turn) * stride / len
			cands[#cands + 1] = {x = hx + c * dx - s * dy, y = hy + s * dx + c * dy, bonus = 250}
		end
	end
	local best, best_sc, best_t_reach = nil, -math.huge, 99
	local lane_shot = ctx and ctx.exit_lane and q.primary and (q.primary.whoopie or D.lane_volley(q.primary))
		and not (spot_sz or is_wheel or has_wheels or q.outside_safe or def.tethered or tether_anchor)
	local spray = D.lane_volley(q.primary) and not (spot_sz or is_wheel or has_wheels or q.outside_safe or def.tethered or tether_anchor)
	local stall_urgent = q.escape or HAZ.escape_urgent(q.primary) or HAZ.escape_cleave(q.primary)
	for i = 1, #cands do
		local c = cands[i]
		local cx, cy = c.x, c.y
		local in_leash, roshan_bonus = D.roshan_path(def, hx, hy, cx, cy)
		if tether_anchor then
			local adx, ady = cx - tether_anchor.x, cy - tether_anchor.y
			if adx * adx + ady * ady > tether_anchor.r * tether_anchor.r then
				in_leash = false
			end
		end
		local dest_ok, line_clear = false, false
		if in_leash then
			dest_ok, line_clear = check_walkable(hx, hy, cx, cy, hz_z)
		end
		if dest_ok and line_clear and not segment_bodyblocked(hx,hy,cx,cy,def.hull,blockers) then
			local dx, dy = cx - hx, cy - hy
			local dist = math.sqrt(dx * dx + dy * dy)

			if not ((q.danger > 0 or q.outside_safe) and not is_wheel and not spot_sz and dist < 10) then
			local ft = face_time(hero, cx, cy, hz_z)
				wheels.lag = w_lag
				if c.is_commit and is_wheel then ft,wheels.lag=remaining_delay(ft,w_lag,t,hero) end
			local t_reach = dist / ms + ft
			wheels.safe_only = best_rank == 3
			local seg = HAZ.eval_segment(hx,hy,cx,cy,t,ms,seg_fn,ft,wheels)

			local bonus = c.bonus
			if (q.danger > 0 or q.outside_safe) and not is_wheel and not spot_sz and not c.is_commit and dist < 32 then
				bonus = bonus - 550
			end
			if c.is_commit and (seg.outside_safe or (seg.end_danger > 0 and (seg.end_tti or 0) <= 0.45)) then
				bonus = 0
			end

			local strictly_safe = seg.end_danger == 0 and not seg.outside_safe and not seg.imminent_mid
			local rank = strictly_safe and 3 or (seg.outside_safe and 0 or (seg.end_danger > 0 and 1 or 2))
			local reach_w = pugna and 750 or (spot_sz and q.danger <= 0) and 150 or (is_tether_break and 320 or ((is_wheel or has_wheels) and 520 or (multi_whip and 950 or 1850)))
			local sc = bonus + roshan_bonus - t_reach*reach_w - seg.exposure*2000
			if strictly_safe and not pull and dist > 10 and q.primary and q.primary.chain_frost
				and q.primary.layer == "cast" and not (ctx and (ctx.manual_play or ctx.exit_run or ctx.rush_door)) then
				local rx, ry = hx - q.primary.x, hy - q.primary.y
				local radius = math.sqrt(rx * rx + ry * ry)
				if radius > 150 then sc = sc - 180 * math.abs(rx * dx + ry * dy) / (radius * dist) end
			end
			if strictly_safe and pull and dist > 10 and def.bkb_rem < pull_in + 0.14 then
				local f = math.min(1, math.max(0, pull_in - ft - w_lag) * ms / dist)
				local ox, oy = hx - pull.x, hy - pull.y
				local gain = math.sqrt((ox + dx * f)^2 + (oy + dy * f)^2) - math.sqrt(ox^2 + oy^2)
				sc = sc + math.min(180, gain) * 5
			end
			if HAZ.is_meteor(q.primary) then
				local h = q.primary
				local margin = math.sqrt((cx - h.x)^2 + (cy - h.y)^2) - (h.r or 275) - def.hull
				if margin < HAZ.METEOR_PAD then
					rank, strictly_safe = math.min(rank, 1), false
					sc = sc - 5000 + margin * 15
				elseif seg.meteor_late then
					rank, strictly_safe = math.min(rank, 2), false
					sc = sc - t_reach * 1800
				end
			end
			if seg.blast_slack then

				sc=sc+math.min(0.28,seg.blast_slack)*3600
			end
			if seg.blast_hit and not seg.outside_safe and seg.first_hit and seg.first_hit.nether_pre then

				rank=2
				sc=sc+math.min(1.6,seg.min_tti)*6500
			end
			if q.primary and q.primary.open_wounds then

				sc=sc-ft*3800-seg.exposure*2400
			end
			if seg.pie_slack then
				sc=sc+math.min(0.35,seg.pie_slack)*2600
				if seg.pie_slack<0 then sc=sc-6500 end
			end
			if pugna then
				sc = sc + 32*pugna_margin(cx,cy,t+t_reach,def.hull)
				if not strictly_safe and not seg.outside_safe and seg.first_hit and seg.first_hit.pugna_ray then

					rank = 2
					local gap=HAZ.pugna_step_gap(hx,hy,dx,dy,t,ft,dist/ms,def.hull,w_lag)
					sc = sc + math.min(1.6,seg.min_tti)*8000 + math.min(35,gap)*260
					if cur_ux and dist>10 then sc=sc+1800*(dx*cur_ux+dy*cur_uy)/dist end
					if seg.min_tti < t_reach then sc = sc-3200 end
				end
			end
			if is_tether_break and tb_x then

				local d_tb = math.sqrt((cx - tb_x)^2 + (cy - tb_y)^2)
				sc = sc + (d_tb - tb_d0) * 8.5
			end
			if cur_ux and cur_uy and dist > 24 and not spot_sz and not c.is_commit then
				local dot_h = (dx * cur_ux + dy * cur_uy) / dist

				local expanding = D.commit and D.commit.progress and q.primary and
					(q.primary.label=="gaoler_shock" or q.primary.label=="razor_plasmafield")
					and D.commit.source==(q.primary.id or q.primary)
				sc = sc + dot_h * (expanding and 720 or 220)
			end

			if spot_sz and spot_sz.x and spot_sz.y then
				local slx, sly = spotlight_lead(spot_sz)
				local dc = math.sqrt((cx - slx)^2 + (cy - sly)^2)
				sc = sc - dc * ((q.primary and q.primary.hook) and 0.9 or 4.5)
			end
			if seg.wheel_hits then

				if not seg.outside_safe and not seg.other_hit and seg.wheel_gap and seg.wheel_gap > -HAZ.WHEEL_PAD then
					rank = 2.5
				else
					if not seg.other_hit and not seg.outside_safe then

						rank = 2
						sc = sc + math.min(1.6,seg.min_tti)*18000
					end
					sc = sc - seg.wheel_hits*1600
				end
			end

			if seg.wheel_gap then sc = sc - (HAZ.WHEEL_GAP-seg.wheel_gap)*(rank == 2.5 and 240 or 65) end
			if has_wheels and rank == 3 then
				sc = sc - wheel_future_risk(cx,cy,t+t_reach,t,def.hull,flying_w,spawn_w,w_ax,w_ay,hx,hy,ft,wheels.lag)

				if not spot_sz and not (ctx and ctx.exit_x) then
					if phase==1 then sc=sc-math.max(0,dist-180)*4 end
					if center_d and center_d<=3600 then
						local dc=math.sqrt((cx-w_ax)^2+(cy-w_ay)^2)
						if phase==2 then
							local gain=math.max(0,center_d-360)-math.max(0,dc-360)
							sc=sc+math.min(380,gain)*4.2
						else
							sc=sc-math.max(0,dc-540)*1.15
						end
					end
				end
			end
			if seg.wheel_hits and not seg.other_hit and not seg.outside_safe and best_rank < 3 then
				local f = math.min(1,0.40/math.max(0.01,t_reach))
				local step = HAZ.eval_segment(hx,hy,hx+dx*f,hy+dy*f,t,ms,seg_fn,ft,{lag=w_lag})
				if step.wheel_gap then
					sc = sc - math.max(0,12-step.wheel_gap)*320
					if step.wheel_gap < -12 then rank = math.min(rank,1.9) end
				end
				if cur_ux and dist > 24 then
					sc = sc + (dx*cur_ux+dy*cur_uy)/dist*1800
				end
			end
			if rank < 2.5 then
				sc = sc - seg.max_danger*1200 - seg.end_danger*1500 + math.min(1,seg.min_tti)*650
			end

			local crowd_pen = is_wheel and (rank==3 and D.melee_pressure(cx,cy,enemies,def.hp_frac) or 0)
				or creep_crowd_penalty(cx, cy, hx, hy, enemies, is_ranged, def.hp_frac, pack_info, kiting, is_boss)
			sc = sc + crowd_pen
			if strictly_safe and not is_wheel and not spot_sz and (spray or (ctx and ctx.exit_swarm)) then
				local risk = D.melee_pressure(cx, cy, enemies, def.hp_frac)
				if risk < -320 then
					sc = sc + 2 * risk
					rank = math.min(rank, 2.86)
				end
			end

			if enr_allies and #enr_allies > 0 and not spot_sz then
				local ad_e = nearest_ally_dist(enr_allies, cx, cy)
				if ad_e < 360 then sc = sc - (360 - ad_e) * 2.2 end
			end

			if ctx and ctx.exit_x and ctx.exit_y and not is_wheel then
				local d_ex0 = math.sqrt((hx - ctx.exit_x)^2 + (hy - ctx.exit_y)^2)
				local d_ex1 = math.sqrt((cx - ctx.exit_x)^2 + (cy - ctx.exit_y)^2)
				local gain = d_ex0 - d_ex1
				if (ctx.exit_lane or ctx.exit_flow) and not spot_sz then
					sc = sc + math.max(-1800, math.min(1200, gain * 4.8))
					if (lane_shot or ctx.exit_stalled) and strictly_safe and not (q.outside_safe or def.tethered or has_wheels) and d_ex0 > 190 then
						sc = sc + math.max(-900, math.min(1550, gain * (ctx.exit_stalled and 8 or 4)))
						if ctx.exit_stalled and gain < 48 and dist < 125 then
							sc = sc - 1200
							rank = math.min(rank, 2.78)
						end
					end
					if (lane_shot or ctx.exit_flow) and strictly_safe and gain < -40 then
						rank = math.min(rank, 2.83)
					elseif gain < -95 and strictly_safe then
						rank = math.min(rank, 2.88)
					end
				else
					sc = sc + math.max(-600, math.min(600, gain * 2.2))
				end
			end

			if kiting and kx and ky and not is_wheel and not spot_sz then
				local dk0 = math.sqrt((hx - kx)^2 + (hy - ky)^2)
				local dk1 = math.sqrt((cx - kx)^2 + (cy - ky)^2)
				sc = sc + math.max(-420, math.min(420, (dk0 - dk1) * 1.9))
			end

			if tx and ty and not spot_sz then
				local dtx, dty = cx - tx, cy - ty
				local dt = math.sqrt(dtx * dtx + dty * dty)

				local suppress_pull = stall_urgent or pugna or (q.primary and (q.primary.nether_pre or q.primary.open_wounds)) or kiting or (enraged_boss ~= nil) or is_wheel or has_wheels or is_tether_break
					or (not is_boss and is_ranged and ((close_m or 0) >= 1 or (pack_info and pack_info.has_heavy)))
				if not suppress_pull then
					local uptime = dt <= atk_r-20 and 700 or -math.min(700,(dt-atk_r)*1.3)
					local up_scale = is_boss and (multi_whip and 0.25 or 1.0) or 0.35

					if crowd_pen < -180 and uptime > 0 then uptime = 0 end
					sc = sc + uptime * up_scale * (spot_sz and 0.20 or 1)
				end

				local min_r_stand = enraged_boss and 580 or (is_boss and 300 or 320)
				if is_ranged and dt < min_r_stand then
					sc = sc - (min_r_stand - dt) * 4.8
				end
			end

			local stalled = false
			if #stall_dirs>0 and dist>20 then
				local dot,back = stall_lane(hx,hy,dx,dy,dist,clock_now)
				if dot>0.55 then
					stalled = true
					sc = sc-4200
					if dot>0.92 and not spot_sz and not q.outside_safe and not is_wheel then
						local blocked = spray and (stall_streak.n>=2 or q.primary.ranged_shot)
						rank = math.min(rank,blocked and 1.45 or 2.67)
						strictly_safe = false
					elseif rank>1.5 and not (stall_urgent and rank>=2.8) then rank=1.5 end
				elseif back and not stall_urgent and not spot_sz and not q.outside_safe and not is_wheel then
					sc = sc-650
				end
			end

			if def.tethered and not tether_anchor and dist > math.max(150, ms * 1.25) then
				sc = sc - (dist - math.max(150, ms * 1.25)) * 12
			end
			if strictly_safe and blockers then
				sc = sc - crossing_cost(blockers, hx, hy, dx, dy, dist / ms, ft + w_lag, def.hull)
			end

			if anti_clump > 0 then
				local f = math.max(0,math.min(1,(q.track_tti-ft)/math.max(0.001,dist/ms)))
				local ad = nearest_ally_dist(q.allies, hx+dx*f, hy+dy*f)
				if ad < anti_clump then sc = sc - (anti_clump - ad) * 14 end
			end

			if rank > best_rank or (rank == best_rank and sc > best_sc) then
				sc = sc + dead_end_penalty(cx, cy, hz_z)
			end
			if rank > best_rank or (rank == best_rank and sc > best_sc) then
				best_rank,best_sc,best_t_reach = rank,sc,t_reach
				best = {x=cx,y=cy,z=hz_z,safe=strictly_safe and (not seg.pie_slack or seg.pie_slack>=0),t_reach=t_reach,sc=sc,
					blocked=stalled,exposure=seg.exposure,crowd=crowd_pen}
			end
			end
		end
	end

	local pri = q.primary
	if best_rank < 3 and pri and (pri.sh == "circle" or pri.sh == "zone")
		and not (best and (pri.bounce or pri.burn or pri.whip or pri.gaoler or pri.time_field) and best_rank>=2.8)
		and (not HAZ.is_meteor(pri) or not best or (best.x-pri.x)^2+(best.y-pri.y)^2 < ((pri.r or 275)+def.hull+HAZ.METEOR_PAD)^2)
		and not has_wheels and not spot_sz and not def.tethered and not q.spread
		and pri.x and pri.y and q.count == 1 and (hx-pri.x)^2+(hy-pri.y)^2 < ((pri.r or 200)+def.hull)^2 then
		local shortest = math.huge
		local radius = ((pri.r or 200) + def.hull + 38)*(pri.time_field and 1.414214 or 1)
		for i=1,RAY_N,2 do
			local ax,ay = hx+RAY_COS[i]*96, hy+RAY_SIN[i]*96
			local ok, clear = check_walkable(hx,hy,ax,ay,hz_z)
			if #stall_dirs>0 and stall_lane(hx,hy,ax-hx,ay-hy,96,clock_now)>0.55 then clear=false end
			if ok and clear and not segment_bodyblocked(hx,hy,ax,ay,def.hull,blockers) then
				local first = 96/ms + face_time(hero,ax,ay,hz_z)
				for j=1,RAY_N,2 do
					local ux,uy = RAY_COS[j],RAY_SIN[j]
					local rx,ry = ax-pri.x,ay-pri.y
					local proj = rx*ux+ry*uy
					local length = math.sqrt(math.max(0,proj*proj+radius*radius-rx*rx-ry*ry))-proj
					local bx,by = ax+ux*length,ay+uy*length
					local dx,dy = bx-ax,by-ay
					local travel = first + 0.12 + math.sqrt(dx*dx+dy*dy)/ms
					local deadline=pri.bounce and pri.eta and pri.eta-t or q.min_tti
					local timed=pri.nether_pre or HAZ.is_meteor(pri) or pri.bounce or pri.landing=="smash" or pri.landing=="frog" or (pri.whip and deadline>0)
					local early=travel+w_lag+((HAZ.is_meteor(pri) or pri.bounce) and 0.09 or 0.03)<deadline
					local detour_ok=not (pri.burn or pri.gaoler or pri.time_field) or not best or travel<best_t_reach-0.09
					if (not timed or early) and detour_ok and length > 0 and travel < shortest and dx*RAY_COS[i]+dy*RAY_SIN[i] > -12 then
						local dst,line = check_walkable(ax,ay,bx,by,hz_z)
						if dst and line and not segment_bodyblocked(ax,ay,bx,by,def.hull,blockers) then
							local function other(h,tti) return h ~= pri and filter_fn(h,tti) end
							local a = HAZ.eval_segment(hx,hy,ax,ay,t,ms,other,first-96/ms)
							local b = HAZ.eval_segment(ax,ay,bx,by,t+first,ms,other,0.12)
							if a.max_danger == 0 and b.max_danger == 0 and not a.outside_safe and not b.outside_safe then
								shortest = travel

								best, best_t_reach = {x=ax,y=ay,z=hz_z,safe=false,t_reach=travel,corner=true}, travel
							end
						end
					end
				end
			end
		end
	end
	return best, best_t_reach
end

