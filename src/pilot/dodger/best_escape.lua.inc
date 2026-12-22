local function find_best_escape(hero, hpos, def, q, filter_fn, ctx, spot_sz)
	local hx, hy, hz_z = hpos.x, hpos.y, hpos.z or 0
	local t = def.gt
	local ms = def.ms
	local pull, pull_in = HAZ.lich_pull(t)
	if ctx and (ctx.manual_play or ctx.exit_run or ctx.rush_door) then pull = nil end
	local w_lag = math.max(WHEEL_DELAY, math.min(0.18, auto_latency() + 0.05))
	local seg_fn = ctx and ctx.exit_roshan and function(h, tti) return h.roshan or filter_fn(h, tti) end or filter_fn
	local wheels = {lag=w_lag,look=volley_window(q),other_ms=def.other_ms}
	local flying_w, spawn_w, w_ax, w_ay = collect_wheels(t)
	local has_wheels = (#flying_w > 0) or (#spawn_w > 0)
	local enemies, blockers, close_m, tether_anchor, pack_info, enraged_boss = collect_enemies(hero, hpos, def.tethered, t, tick_scan)
	if has_wheels and not (def.manual_roshan or spot_sz or q.outside_safe or def.tethered or tether_anchor or q.spread) then
        local slot=D.wheel_gap(hero,hpos,def,filter_fn,flying_w,blockers,w_lag,q.primary)
        if slot then return slot,slot.t_reach end
    end
    local cands = build_candidates(hx, hy, def.hull, q, ctx, spot_sz, t, tether_anchor, flying_w, ms)
	local tx, ty = ctx and ctx.target_x, ctx and ctx.target_y
	local is_boss = (ctx and ctx.is_boss) == true
	local kiting = (ctx and ctx.kiting) == true
	local kx, ky = ctx and ctx.kite_x, ctx and ctx.kite_y
	local atk_r = (ctx and ctx.attack_range) or (NPC.GetAttackRange and NPC.GetAttackRange(hero)) or 180
	local is_ranged = (NPC.IsRanged and NPC.IsRanged(hero)) == true or atk_r >= 320
	local is_wheel = (q.primary and q.primary.wheel) == true
    local crossing=is_wheel and #flying_w>1 and not (spot_sz or def.tethered or tether_anchor or q.outside_safe)
    if crossing and q.min_tti<=0.24 then
        wheels.look=math.max(HAZ.WHEEL_LOOK,math.min(2.65,1.25+260/ms))
    end
	local radial = q.primary and (q.primary.radial_ray or q.primary.pugna_warning or q.primary.icicle_warning)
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

	local spray = D.lane_volley(q.primary) and not (spot_sz or is_wheel or has_wheels or q.outside_safe or def.tethered or tether_anchor)
	local lane_shot = ctx and ctx.exit_lane and q.primary and (q.primary.whoopie or D.lane_volley(q.primary))
		and not (spot_sz or is_wheel or has_wheels or q.outside_safe or def.tethered or tether_anchor)
	local rolling=q.primary and q.primary.rolling and not (spot_sz or has_wheels or def.tethered)
	local swinging=HAZ.escape.cleave(q.primary)
	local moving=NPC.IsRunning and NPC.IsRunning(hero)
	if moving and (q.escape or is_wheel or (q.primary and q.primary.landing=="smash")) then
		local fx,fy=hero_forward(hero)
		if fx and fy then cur_ux,cur_uy=fx,fy end
		if cur_ux then
			for i=1,2 do
				local len=math.max(150,math.min(580,ms*(i==1 and 0.56 or 0.95)))
				cands[#cands+1]={x=hx+cur_ux*len,y=hy+cur_uy*len,bonus=265}
			end
		end
	end
	if swinging and cur_ux and NPC.IsRunning and NPC.IsRunning(hero) then
		local len=math.max(135,math.min(430,ms*(q.min_tti or 0)+65))
		cands[#cands+1]={x=hx+cur_ux*len,y=hy+cur_uy*len,bonus=380}
	end
	local stuck=stall_dirs[#stall_dirs]
	if stuck and stuck.until_t>clock_now and (hx-stuck.x)^2+(hy-stuck.y)^2<=115^2
		and not (spot_sz or is_wheel or q.outside_safe or def.tethered) then
		local step=math.max(76,math.min(128,ms*0.28))
		for _, side in ipairs({1, -1}) do
			for i=1,2 do
				local turn=i==1 and 0.6 or 0
				local x=stuck.ux*turn-side*stuck.uy
				local y=stuck.uy*turn+side*stuck.ux
				cands[#cands+1]={x=hx+x*step,y=hy+y*step,bonus=250}
			end
		end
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
		local hull=lane_shot and math.max(1,def.hull-8) or def.hull
		if dest_ok and line_clear and not segment_bodyblocked(hx,hy,cx,cy,hull,blockers) then
			local dx, dy = cx - hx, cy - hy
			local dist = math.sqrt(dx * dx + dy * dy)
			if not ((q.danger > 0 or q.outside_safe) and not is_wheel and not spot_sz and dist < 10) then
			local ft = face_time(hero, cx, cy, hz_z)
			wheels.lag = w_lag
			if c.is_commit and is_wheel then ft,wheels.lag=D.wheel_delay(D.commit,hero,t,ft,w_lag) end
			local t_reach = dist / ms + ft
			wheels.safe_only = best_rank == 3
				wheels.dot=moving and cur_ux and dist>10 and (dx*cur_ux+dy*cur_uy)/dist or nil
				wheels.straight=swinging and wheels.dot and wheels.dot>0.98 and ft<0.05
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
			local reach_w = radial and 750 or (spot_sz and q.danger <= 0) and 150 or (is_tether_break and 320 or ((is_wheel or has_wheels) and 520 or (multi_whip and 950 or 1850)))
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
			if strictly_safe and q.primary and q.primary.cog_speed then
				sc=sc-HAZ.escape.scuttle_risk(q.primary,hx,hy,dx,dy,t,ft+w_lag,dist/ms,def.hull)
			end
			if spray and not seg.cleave_gap and not seg.bounce_gap and q.primary.bubble_lane then
				local gap=HAZ.escape.cleave_gap(q.primary,cx,cy,def.hull)
				if gap<0 then rank=math.min(rank,1.94) end
				sc=sc+math.min(48,math.max(-85,gap))*12-ft*580
			end
			if rolling and dist>10 then
				local h = q.primary
				local dt=math.min(t_reach+w_lag,h.lead or 1.25)
				local bx,by=h.x+(h.vx or 0)*dt,h.y+(h.vy or 0)*dt
				local gap=math.sqrt((cx-bx)^2+(cy-by)^2)-(h.r or 220)-def.hull-25*dt
				sc=sc+math.min(100,gap)*9-ft*1300
				if cur_ux then sc=sc+920*(cur_ux*dx+cur_uy*dy)/dist end
			end
			if seg.cleave_gap then
					sc=sc+math.min(60,seg.cleave_gap)*27-ft*1350
					if seg.cleave_gap<0 then rank=math.min(rank,1.92) end
					if cur_ux and dist>10 then sc=sc+680*(dx*cur_ux+dy*cur_uy)/dist end
				end
				if seg.fan_gap and q.primary and q.primary.frog_fan then
					sc=sc+math.min(65,seg.fan_gap)*11-ft*1200
					if seg.fan_gap<22 then rank=math.min(rank,2.88) end
					if wheels.dot then sc=sc+470*wheels.dot end
				end
				local urgent=q.escape or HAZ.escape.urgent(q.primary) or swinging
			if urgent then
				sc=sc-seg.exposure*2600-ft*1350
				if seg.escape_gap then
					sc=sc+math.min(74,seg.escape_gap)*7
					if strictly_safe and seg.escape_gap<math.min(52,ms*0.10)
						and not seg.outside_safe and not spot_sz then rank=2.92 end
				end
				if cur_ux and dist>10 then
					local dot=(cur_ux*dx+cur_uy*dy)/dist
					if dot<0 then sc=sc+dot*960 end
				end
			end
			if seg.bounce_gap then
					sc=sc+math.min(58,seg.bounce_gap)*28
					if wheels.dot and wheels.dot<0 and seg.bounce_gap<42 then sc=sc+wheels.dot*1800 end
				end
				if seg.bounce_slack then
				sc=sc+math.min(0.20,seg.bounce_slack)*2900
				if strictly_safe and seg.bounce_slack<0 then rank,strictly_safe=2.8,false end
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
			if radial then
				sc = sc + 32*radial_margin(cx,cy,t+t_reach,def.hull)
				if not strictly_safe and not seg.outside_safe and seg.first_hit and seg.first_hit.radial_ray then
					rank=2
					local gap=HAZ.radial_step_gap(hx,hy,dx,dy,t,ft,dist/ms,def.hull,w_lag)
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
				sc = sc + dot_h * 220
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
						rank=2
						sc = sc + math.min(1.6,seg.min_tti)*18000
					end
					sc = sc - seg.wheel_hits*1600
				end
			end
			local overlap=crossing and seg.wheel_now and not (seg.outside_safe or seg.other_hit or seg.guarded)
            if overlap then
                local hits=seg.wheel_direct or 0
                rank=hits==0 and 2.46 or 2-math.min(6,hits)*0.10
                local margin=seg.wheel_next_gap or HAZ.WHEEL_GAP
                sc=sc+margin*125+math.min(2.5,seg.wheel_next_tti or 2.5)*1300-ft*1400
                if margin>=0 then sc=sc+1450 end
            elseif seg.wheel_gap then
                sc=sc-(HAZ.WHEEL_GAP-seg.wheel_gap)*(rank==2.5 and 240 or 65)
            end
			if is_wheel and not spot_sz and wheels.dot and dist>10 then
					if dist<94 then sc=sc-(94-dist)*14 end
					if wheels.dot<0 then sc=sc+wheels.dot*(q.min_tti<0.7 and 2150 or 1000) end
				end
				if is_wheel and dist<48 and not spot_sz then
					sc=sc-1300*(1-dist/48)
				end
				if is_wheel and q.primary.sh=="wheel_proj" and not spot_sz and #spawn_w>0 then
				local dist0=math.sqrt((hx-q.primary.x)^2+(hy-q.primary.y)^2)
				local dist1=math.sqrt((cx-q.primary.x)^2+(cy-q.primary.y)^2)
				sc=sc+math.min(125,dist1-dist0)*14
				if #spawn_w==1 and dist0>1 then
					local lateral=math.abs(dx*(hy-q.primary.y)-dy*(hx-q.primary.x))/dist0
					sc=sc+math.min(150,lateral)*36
				end
			end
			if has_wheels and (rank == 3 or (overlap and not seg.wheel_direct)) then
				sc = sc - wheel_future_risk(cx,cy,t+t_reach,t,def.hull,flying_w,spawn_w,w_ax,w_ay,hx,hy,ft,wheels.lag)
			end
			if is_wheel and rank>=2.5 and dist>10 and cur_ux then
					local dot=(dx*cur_ux+dy*cur_uy)/dist
					sc=sc+dot*410-ft*600
					if dot<0 then sc=sc+dot*520 end
				end
				if seg.wheel_hits and not overlap and not seg.other_hit and not seg.outside_safe and best_rank < 3 then
				local f = math.min(1,0.40/math.max(0.01,t_reach))
				local step = HAZ.eval_segment(hx,hy,hx+dx*f,hy+dy*f,t,ms,seg_fn,ft,{lag=w_lag,transit=true,other_ms=def.other_ms})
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
			if strictly_safe and not is_wheel and not spot_sz and not seg.cleave_gap and not seg.bounce_gap
				and (spray or (ctx and ctx.exit_swarm)) then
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
                    if (lane_shot or ctx.exit_stalled) and strictly_safe and not (seg.cleave_gap or seg.bounce_gap)
                        and not (q.outside_safe or def.tethered or has_wheels) and d_ex0>190 then
                        sc = sc + math.max(-900, math.min(1550, gain * (ctx.exit_stalled and 8 or 4)))
                        if ctx.exit_stalled and gain < 48 and dist < 125 then
                            sc = sc - 1200
                            rank = math.min(rank, 2.78)
                        end
                    end
					if (lane_shot or ctx.exit_flow) and strictly_safe and gain< -40 and not seg.cleave_gap and not seg.bounce_gap then
						rank = math.min(rank, 2.83)
					elseif gain< -95 and strictly_safe and not seg.cleave_gap and not seg.bounce_gap then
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
				local suppress_pull = urgent or radial or (q.primary and (q.primary.nether_pre or q.primary.open_wounds)) or kiting or (enraged_boss ~= nil) or is_wheel or has_wheels or is_tether_break
					or (not is_boss and is_ranged and ((close_m or 0) >= 1 or (pack_info and pack_info.has_heavy)))
				if not suppress_pull then
					local uptime = dt <= atk_r-20 and 700 or -math.min(700,(dt-atk_r)*1.3)
					local up_scale = is_boss and (multi_whip and 0.25 or 1.0) or 0.35
					if crowd_pen < -180 and uptime > 0 then uptime = 0 end
					sc = sc + uptime * up_scale * (spot_sz and 0.20 or 1)
				end
				if is_boss and is_ranged and q.primary and q.primary.whip and type(ctx.encounter)=="string"
					and ctx.encounter:find("cogliacci",1,true) and not (suppress_pull or q.spread or ctx.exit_x or tether_anchor)
					and strictly_safe and rank==3 and seg.exposure==0 and crowd_pen>=-180 and dt>=465
					and (q.min_tti or 0)>t_reach+w_lag+0.07 then
					local old=math.sqrt((hx-tx)^2+(hy-ty)^2)
					local goal=math.min(800,math.max(540,atk_r-70))
					local gain=math.max(0,old-goal)-math.max(0,dt-goal)
					sc=sc+math.min(830,math.max(0,gain)*2.5)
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
					elseif rank>1.5 and not (urgent and rank>=2.8) then rank=1.5 end
				elseif back and not urgent and not spot_sz and not q.outside_safe and not is_wheel then
					sc = sc-650
				end
			end
			if def.tethered and not tether_anchor and dist > math.max(150, ms * 1.25) then
				sc = sc - (dist - math.max(150, ms * 1.25)) * 12
			end
			sc = sc + dead_end_penalty(cx, cy, hz_z)

			if anti_clump > 0 then
				local f = math.max(0,math.min(1,(q.track_tti-ft)/math.max(0.001,dist/ms)))
				local ad = nearest_ally_dist(q.allies, hx+dx*f, hy+dy*f)
				if ad < anti_clump then sc = sc - (anti_clump - ad) * 14 end
			end

			if q.primary and q.primary.ravage and q.primary.sh=="circle" then
				local pri = q.primary
				local clearance=math.sqrt((cx-pri.x)^2+(cy-pri.y)^2)-pri.r-def.hull
				sc=sc+math.min(140,clearance)*17
			end
			if meteor(q.primary) then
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
			if seg.bounce_gap and seg.bounce_gap<0 then
					rank,strictly_safe=math.min(rank,0.92),false
				end
				if rank > best_rank or (rank == best_rank and sc > best_sc) then
				best_rank, best_sc = rank, sc
				best_t_reach = t_reach
				best = {
					x = cx, y = cy, z = hz_z,
					safe = strictly_safe and (not seg.pie_slack or seg.pie_slack>=0),
                    overlap=overlap, direct=seg.wheel_direct, impact=seg.min_tti,

					t_reach = t_reach, sc = sc, blocked = stalled,
				}
			end
			end
		end
	end
	local pri = q.primary
	if best_rank<3 and pri and pri.radial_ray and pri.ability_name=="dark_carnival_pugna_automaton_decrepify"
		and not (spot_sz or has_wheels or q.outside_safe or q.spread or def.tethered or tether_anchor or def.other_ms)
		and #stall_dirs==0 then
		local arc=D.pugna_path(hero,hpos,def,pri,blockers,w_lag)
		if arc then return arc,arc.t_reach end
	end
	if pri and pri.trample and best_rank<1.6 and not (spot_sz or has_wheels or q.spread or def.tethered or tether_anchor) then
		local gap=D.primal_gap(hero,hpos,def,pri,filter_fn,blockers,cur_ux,cur_uy)
		if gap then return gap,gap.t_reach end
	end
	if is_wheel and best_rank<2.8 and #flying_w>1 and not (spot_sz or tether_anchor or q.spread or (best and best.overlap))
		and (not D.turn_checked or t<D.turn_checked or t-D.turn_checked>=0.105) then
		D.turn_checked=t
		local turn=D.wheel_turn(hero,hpos,def,filter_fn,flying_w,spawn_w,blockers,w_lag,cur_ux,cur_uy)
		if turn then return turn,turn.t_reach end
	end
    if is_wheel and best and best.direct and best.direct>0 and #flying_w>=3 and D.commit
        and not (spot_sz or q.outside_safe or def.tethered or tether_anchor or q.spread or best.overlap) then
        local x,y=D.commit.x,D.commit.y
        local dist=math.sqrt((x-hx)^2+(y-hy)^2)
        if dist>56 and dist<950 and D.commit.wheel_row and not D.commit.retried then
            local ft=face_time(hero,x,y,hz_z)
            local opt={lag=w_lag,other_ms=def.other_ms,look=WHEEL_HORIZON}
            local seg=HAZ.eval_segment(hx,hy,x,y,t,ms,filter_fn,ft,opt)
            if not (seg.other_hit or seg.outside_safe or seg.guarded or seg.wheel_now)
                and (seg.wheel_direct or 0)<=1 and seg.min_tti>=math.min(0.52,best.impact or 0)
                and not segment_bodyblocked(hx,hy,x,y,def.hull,blockers) then
                local ok,line=check_walkable(hx,hy,x,y,hz_z)
                if ok and line then return {x=x,y=y,z=hz_z,safe=false,t_reach=ft+dist/ms},ft+dist/ms end
            end
        end
    end
    if best_rank < 3 and pri and (pri.sh == "circle" or pri.sh == "zone")
		and not (best and (pri.bounce or pri.burn or pri.whip or pri.gaoler or pri.time_field) and best_rank>=2.8)
		and (not meteor(pri) or not best or (best.x-pri.x)^2+(best.y-pri.y)^2 < ((pri.r or 275)+def.hull+HAZ.METEOR_PAD)^2)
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
					local timed=pri.nether_pre or meteor(pri) or pri.bounce or pri.landing=="smash" or pri.landing=="frog" or (pri.whip and deadline>0)
					local early=travel+w_lag+((meteor(pri) or pri.bounce) and 0.09 or 0.03)<deadline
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
