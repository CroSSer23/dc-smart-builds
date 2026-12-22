local function recover_plate(hero, pos, peers, ready, buttons, t, valid)
	if not run.in_airlock or not wants("StandOnPressurePlate") or NPC.HasModifier(hero,PLATE) then
		run.plate_watch=nil
		return false
	end
	local w=run.plate_watch
	if not w or t<w.since or t-w.tick>0.6 or (pos-w.pos):Length2D()>45 then
		w={pos=pos,since=t}
		run.plate_watch=w
	end
	w.tick=t
	if t-w.since<0.7 or (#ready==0 and #buttons==0) then return false end
	local best,score
	local function consider(pt,penalty)
		local d=(pt-pos):Length2D()
		if d<90 or d>790 or not valid(pt) or math.abs(pt.z-pos.z)>100 or not GridNav.IsTraversable(pt)
			or plates.is_old_point(pt,220) or (run.airlock_entry and (pt-run.airlock_entry):Length2D()<260) then return end
		for _,a in ipairs(peers) do
			if (a.pos-pt):Length2D()<115 then return end
		end
		local cost=d+penalty
		if (not score or cost<score) and plates.near_path_ok(pos,pt,80) then best,score=pt,cost end
	end
	for _,pt in ipairs(buttons) do consider(pt,0) end
	if not best and #ready==3 then
		for i=1,3 do
			local a,b,c=ready[i].pos,ready[i%3+1].pos,ready[(i+1)%3+1].pos
			local dx,dy=b.x-a.x,b.y-a.y
			local len=math.sqrt(dx*dx+dy*dy)
			if len>100 and len<300 then
				local offset=((c.x-a.x)*dx+(c.y-a.y)*dy)/len
				local side=math.abs((c.x-a.x)*dy-(c.y-a.y)*dx)/len
				if (offset<-70 or offset>len+70) and side<205 then
					local k=1-2*offset/len
					consider(Vector(c.x+k*dx,c.y+k*dy,c.z),side*0.25)
				end
			end
		end
	end
	if not best then return false end
	local dest=best
	local delta=best-pos
	local d=delta:Length2D()
	for _,a in ipairs(peers) do
		local diff=a.pos-pos
		local along=(diff.x*delta.x+diff.y*delta.y)/d
		if along>0 and along<d and math.abs(diff.x*delta.y-diff.y*delta.x)<82*d then
			for _,off in ipairs({125,-125,175,-175}) do
				local p=Vector(pos.x-delta.y*off/d,pos.y+delta.x*off/d,pos.z)
				local free=GridNav.IsTraversable(p) and plates.clear_line_wide(pos,p,18)
				for _,other in ipairs(peers) do if (p-other.pos):Length2D()<90 then free=false end end
				if free and plates.clear_line_wide(p,best,18) then dest=p break end
			end
			break
		end
	end
	run.path,run.nav_stick,run.last_move,run.progress=nil,nil,nil,nil
	run.plate_spot,run.plate_arrived,run.plate_spot_advance=best,nil,nil
	run.plate_lock_until,run.plate_since=t+1.5,t
	run.plate_avoid=run.plate_avoid or {}
	run.plate_avoid[#run.plate_avoid+1]={pos=pos,until_t=t+4}
	run.plate_bypass=dest~=best and {pt=dest,until_t=t+0.4} or nil
	w.since=t
	set_task("plate_go","retry")
	log("plate: unconfirmed, retry",string.format("%.0f,%.0f -> %.0f,%.0f",pos.x,pos.y,best.x,best.y))
	move_to(dest,false)
	return true
end

local function hold_button(hero,pos,pad,t)
    if run.in_airlock then
        local c=run.plate_contact
        if not c or c.hero~=hero or c.stage~=run.encounter or c.room~=run.airlock_at
            or t<c.at or t-c.at>0.48 or (pos-c.pos):Length2D()>105 then
            c={hero=hero,stage=run.encounter,room=run.airlock_at,pos=Vector(pos.x,pos.y,pos.z)}
            run.plate_contact=c
        end
        c.at=t
        if pad and (pos-pad):Length2D()<=98 then c.pad=pad end
        run.plate_spot,run.plate_spot_advance=c.pad or c.pos,nil
        run.plate_arrived,run.plate_lock_until=t,t+0.38
        run.plate_settled,run.plate_recheck,run.plate_watch=nil,nil,nil
        if NPC.IsRunning(hero) and t>=(c.retry or 0) and t>=(run.manual_until or 0) and not fight.busy(hero) then
            local stopped=order(ORDER.DOTA_UNIT_ORDER_STOP)
            c.retry=t+(stopped and 0.21 or 0.065)
            if stopped then
                run.path,run.progress,run.last_move,run.redirect_move=nil,nil,nil,nil
                if not c.reported then log("plate: stopped on local trigger"); c.reported=true end
            end
        end
    end
    run.plate_since,run.plate_direct_until=t,nil
    set_task("plate")
    return true
end

local function stand_on_plate(hero, max_anchor, max_radius)
	local t = now()
	local pos = Entity.GetAbsOrigin(hero)
	local peers, ready, team_c = plates.ally_info(hero)
	local entry = run.in_airlock and run.airlock_entry or nil
	local my_idx = Entity.GetIndex(hero)
	local function in_bounds(pt)
		if not pt then return false end
		if max_anchor and max_radius then
			return (pt - max_anchor):Length2D() <= max_radius
		end
		return true
	end
	if #ready ~= (run.plate_ready_cnt or 0) then
		run.plate_ready_cnt = #ready
		if #ready > 0 then
			run.plate_settled = nil
			run.plate_recheck = nil
		end
	end
	if run.plate_spot and not in_bounds(run.plate_spot) then
		run.plate_spot, run.plate_arrived = nil, nil
	end

	if run.plate_avoid then
		local kept = {}
		for _, av in ipairs(run.plate_avoid) do
			if t < av.until_t then kept[#kept + 1] = av end
		end
		run.plate_avoid = kept
	end
	local function is_avoided(pt)
		for _, av in ipairs(run.plate_avoid or {}) do
			if (av.pos - pt):Length2D() < 86 then return true end
		end
		return false
	end
	local near_btns = {}
	for _, e in ipairs(plates.get_scene_lists() or {}) do
		if Entities.Contains(e) and plates.is_button_model(plates.prop_model(e)) then
			local bo = Entity.GetAbsOrigin(e)
			if bo and (bo - pos):Length2D() <= 900 and math.abs((bo.z or pos.z) - pos.z) <= 90 then
				near_btns[#near_btns + 1] = bo
			end
		end
	end
	if run.plate_bypass then
		local step=run.plate_bypass
		if run.in_airlock and wants("StandOnPressurePlate") and t<step.until_t and t>=step.until_t-0.4
			and (pos-step.pt):Length2D()>36 and not NPC.HasModifier(hero,PLATE) then return true end
		run.plate_bypass=nil
	end
	if recover_plate(hero,pos,peers,ready,near_btns,t,in_bounds) then return true end
	local function nearest_btn(pt, max_r)
		local best_b, best_d = nil, max_r or 120
		for _, bo in ipairs(near_btns) do
			local d = (bo - pt):Length2D()
			if d < best_d then best_b, best_d = bo, d end
		end
		return best_b
	end
	local function plate_occupied(pt, rad)
		local r = rad or 86
		local pt_btn = nearest_btn(pt, 60)
		for _, pe in ipairs(peers) do
			if math.abs(pe.pos.z - pt.z) <= 65 then
				local pd = (pe.pos - pt):Length2D()
				local mine = (pos - pt):Length2D()
				if pd < r and (NPC.HasModifier(pe.unit, PLATE) or mine >= r or pd + 12 < mine
					or (math.abs(pd - mine) <= 12 and Entity.GetIndex(pe.unit) < my_idx)) then
					return true, pe
				end
				if pt_btn and NPC.HasModifier(pe.unit, PLATE) then
					local pe_btn = nearest_btn(pe.pos, 118)
					if pe_btn and (pe_btn - pt_btn):Length2D() < 28 then
						return true, pe
					end
				end
			end
		end
		return false, nil
	end
	local function ally_heading_to(pt)
		local my_d = (pt - pos):Length2D()
		for _, pe in ipairs(peers) do
			if NPC.IsRunning(pe.unit) then
				local pd = (pt - pe.pos):Length2D()
				local ahead = pd + 45 < my_d or (math.abs(pd - my_d) <= 45 and Entity.GetIndex(pe.unit) < my_idx)
				if ahead and pd < 320 and math.abs(pe.pos.z - pt.z) <= 65 then
					local fwd = Entity.GetRotation(pe.unit):GetForward()
					local dx, dy = (pt.x - pe.pos.x) / math.max(pd, 1), (pt.y - pe.pos.y) / math.max(pd, 1)
					if dx * fwd.x + dy * fwd.y > 0.86 then return true end
				end
			end
		end
		return false
	end

	local has_plate_mod = NPC.HasModifier(hero, PLATE)
	if has_plate_mod and wants("StandOnPressurePlate") then
		run.plate_unmet_since = run.plate_unmet_since or t
		local unmet_s = t - run.plate_unmet_since
		local far_ready_ally, far_allies = false, 0
		for _, pe in ipairs(peers) do
			local pd = (pe.pos - pos):Length2D()
			if pd > 420 and NPC.HasModifier(pe.unit, PLATE) then far_ready_ally = true end
			if pd > 500 then far_allies = far_allies + 1 end
		end
		local on_old_spot = plates.is_old_point(pos, (not run.in_airlock and not backstage_open()) and 520 or 320)
			or ((not run.in_airlock and not backstage_open() and plates.start_is_old()) and run.stage_start_pos ~= nil and (pos - run.stage_start_pos):Length2D() < 560)
			or (run.in_airlock and entry ~= nil and (pos - entry):Length2D() < 260)
		local stale_plate = false
		if not run.in_airlock then
			if on_old_spot or far_ready_ally or far_allies >= 2 then
				stale_plate = true
			end
		else
			if unmet_s >= 2.2 and (far_ready_ally or on_old_spot) then
				stale_plate = true
			end
		end
		if stale_plate then
			run.plate_avoid = run.plate_avoid or {}
			if not is_avoided(pos) then
				run.plate_avoid[#run.plate_avoid + 1] = {pos = Vector(pos.x, pos.y, pos.z), until_t = t + 14.0}
			end
			run.plate_spot, run.plate_arrived, run.plate_overlap_since, run.plate_entered_at = nil, nil, nil, nil
			run.plate_settled, run.plate_recheck, run.plate_unmet_since = nil, nil, nil
			run.plate_direct_until = nil
			if not run.stale_plate_log_at or t - run.stale_plate_log_at > 2.5 then
				run.stale_plate_log_at = t
				log("plate: ignoring stale PLATE (objective still incomplete)", string.format("old=%s far_r=%s far=%d", tostring(on_old_spot), tostring(far_ready_ally), far_allies))
			end
			has_plate_mod = false
		end
	else
		run.plate_unmet_since = nil
	end

	if has_plate_mod then
		run.plate_entered_at = run.plate_entered_at or t
		local my_pad = nearest_btn(pos, 120)
		local sharer, sharer_d = nil, 108
		for _, pe in ipairs(peers) do
			if NPC.HasModifier(pe.unit, PLATE) and math.abs(pe.pos.z - pos.z) <= 65 then
				local pd = (pe.pos - pos):Length2D()
				local same_pad = false
				if my_pad then
					local pe_pad = nearest_btn(pe.pos, 120)
					if pe_pad then
						same_pad = (pe_pad - my_pad):Length2D() < 28
					else
						same_pad = (pd < 105) and (not NPC.IsRunning(pe.unit) or pd < 88)
					end
				else
					same_pad = (pd < 105) and (not NPC.IsRunning(pe.unit) or pd < 88)
				end
				if same_pad and pd < 108 and (not sharer or Entity.GetIndex(pe.unit) < Entity.GetIndex(sharer.unit)) then
					sharer, sharer_d = pe, pd
				end
			end
		end
		if sharer then
			run.plate_overlap_since = run.plate_overlap_since or t
			local overlap_age = t - run.plate_overlap_since
			local sid = Entity.GetIndex(sharer.unit)
			local should_yield = my_idx > sid and overlap_age >= 0.35
			if should_yield then
				run.plate_contact=nil
				run.plate_avoid = run.plate_avoid or {}
				run.plate_avoid[#run.plate_avoid + 1] = {pos = Vector(pos.x, pos.y, pos.z), until_t = t + 10.0}
				if my_pad then
					run.plate_avoid[#run.plate_avoid + 1] = {pos = Vector(my_pad.x, my_pad.y, my_pad.z), until_t = t + 10.0}
				end
				run.plate_spot, run.plate_arrived, run.plate_overlap_since, run.plate_entered_at = nil, nil, nil, nil
				run.plate_direct_until = t + 3.5
				log("plate: yielding shared button to ally", string.format("d=%.0f overlap=%.1fs", sharer_d, overlap_age))
			else
				if my_idx<sid then return hold_button(hero,pos,my_pad,t) end
				run.plate_contact=nil
				run.plate_since = t
				set_task("plate")
				return true
			end
		else
			run.plate_overlap_since = nil
			return hold_button(hero,pos,my_pad,t)
		end
	else
		run.plate_entered_at = nil
		run.plate_overlap_since = nil
        local c=run.plate_contact
        run.plate_contact=nil
        if run.in_airlock and c and c.hero==hero and c.stage==run.encounter and c.room==run.airlock_at
            and t>=c.at and t-c.at<=0.38 and (c.pos-pos):Length2D()<86
            and in_bounds(c.pad or c.pos) and not is_avoided(c.pos)
            and not plate_occupied(c.pad or c.pos,94) then
            run.plate_contact=c
            set_task("plate_go","checking")
            return true
        end
	end

	if run.plate_spot and not run.plate_spot_advance then
		local pt = run.plate_spot
		local occ = plate_occupied(pt, 86)
		if occ or ally_heading_to(pt) or (is_avoided(pt) and t >= (run.plate_lock_until or 0)) then
			run.plate_spot, run.plate_arrived, run.plate_lock_until = nil, nil, nil
			run.path, run.last_move = nil, nil
		end
	end
	if run.plate_spot and ready[1] and (ready[1].pos - run.plate_spot):Length2D() > 580 then
		local any_near = false
		for _, rp in ipairs(ready) do
			if (rp.pos - run.plate_spot):Length2D() <= 950 then any_near = true break end
		end
		if not any_near then
			run.airlock, run.plate_spot, run.plate_arrived, run.plate_try = nil, nil, nil, 0
		end
	end
	if run.plate_spot and team_c and (team_c - run.plate_spot):Length2D() > 750
		and ((not run.in_airlock and (run.plate_try or 0) >= 2)
			or (entry and (team_c - entry):Length2D() > (run.plate_spot - entry):Length2D() + 400)) then
		run.airlock, run.plate_spot, run.plate_arrived, run.plate_try = nil, nil, nil, 0
	end
	if entry and run.plate_spot and (run.plate_spot - entry):Length2D() < 460
		and not (ready[1] and (ready[1].pos - entry):Length2D() < 560) then
		if run.airlock and Entities.Contains(run.airlock) and plates.is_entry_airlock(run.airlock) then
			run.bad_airlocks = run.bad_airlocks or {}
			run.bad_airlocks[Entity.GetIndex(run.airlock)] = true
		end
		run.airlock, run.plate_spot, run.plate_arrived, run.path = nil, nil, nil, nil
		run.nav_stick = nil
	end
	local airlock = find_airlock(hero)
	if airlock and not in_bounds(Entity.GetAbsOrigin(airlock)) then airlock = nil end
	if airlock and not run.in_airlock and not backstage_open() and plates.start_is_old() and run.stage_start_pos then
		if (Entity.GetAbsOrigin(airlock) - run.stage_start_pos):Length2D() < 1100 then
			airlock = nil
		end
	end
	if run.plate_settled and run.in_airlock and not max_anchor then
		if wants("StandOnPressurePlate") or #ready > 0 or t >= (run.plate_recheck or 0) then
			run.plate_settled, run.plate_recheck = nil, nil
		else
			set_task("wait", "backstage")
			return true
		end
	end
	if run.plate_spot and (run.plate_spot - pos):Length2D() < 48 then
		run.plate_arrived = run.plate_arrived or t
	end
	local confirm_limit = wants("StandOnPressurePlate") and 0.55 or 1.75
	local done_here = run.plate_arrived and t - run.plate_arrived > confirm_limit
	if not run.plate_spot or done_here or t - run.plate_since > 11.5 then
		if done_here and run.plate_spot then
			run.plate_avoid = run.plate_avoid or {}
			run.plate_avoid[#run.plate_avoid + 1] = {pos = Vector(run.plate_spot.x, run.plate_spot.y, run.plate_spot.z), until_t = t + 11.0}
		end
		run.plate_arrived = nil
		run.plate_spot = nil
		run.plate_spot_advance = nil
		run.plate_lock_until = nil
		local spots = {}
		if (run.plate_try or 0) >= 3 and not max_anchor then
			local avoid = entry or (airlock and Entity.GetAbsOrigin(airlock)) or pos
			if airlock and Entities.Contains(airlock) and entry
				and (Entity.GetAbsOrigin(airlock) - entry):Length2D() < 700 then
				run.bad_airlocks = run.bad_airlocks or {}
				run.bad_airlocks[Entity.GetIndex(airlock)] = true
			end
			run.airlock = nil
			spots = plates.find_cluster(hero, (ready[1] and ready[1].pos) or team_c or run.arrow, 4800, avoid, 620)
			if #spots == 0 then
				spots = plates.find_cluster(hero, (ready[1] and ready[1].pos) or team_c or run.arrow, 4800)
			end
		end
		if #spots == 0 then
			spots = plate_spots(hero, airlock)
		end
		local bounded, fallback_bounded = {}, {}
		if run.in_airlock and wants("StandOnPressurePlate") and #near_btns >= 2 then
			local anchor = (ready[1] and ready[1].pos) or spots[1] or pos
			local buttons = {}
			for _, pt in ipairs(near_btns) do
				if (pt - anchor):Length2D() <= 760 and (not entry or (pt - entry):Length2D() >= 260)
					and GridNav.IsTraversable(pt) and plates.point_visible(pt) ~= false then
					local duplicate = false
					for _, b in ipairs(buttons) do
						if (b - pt):Length2D() < 60 then duplicate = true break end
					end
					if not duplicate then buttons[#buttons + 1] = pt end
				end
			end
			if #buttons >= 2 then spots = buttons end
		end
		local skip_entry_r = (not run.in_airlock and not backstage_open()) and 560 or 220
		local plate_max_dz = (not run.in_airlock and wants("StandOnPressurePlate")) and 520 or 180
		for _, sp in ipairs(spots) do
			local near_start = (not run.in_airlock and not backstage_open() and plates.start_is_old() and run.stage_start_pos ~= nil)
				and (sp - run.stage_start_pos):Length2D() < 560
			if in_bounds(sp) and math.abs((sp.z or pos.z) - pos.z) <= plate_max_dz
				and not plates.is_old_point(sp, skip_entry_r) and not near_start then
				local sd = (sp - pos):Length2D()
				local max_out = (wants("StandOnPressurePlate") or #fight.enemies(hero, pos, 2000) == 0) and 3800 or 1600
				local far_outside = (not run.in_airlock) and (not ready[1]) and sd > max_out
				if not far_outside then
					local pok, plen = true, sd
					if sd > 140 then
						pok, plen = plates.near_path_ok(pos, sp, 95)
					end
					if pok and plen <= sd * 2.8 + 750 then
						bounded[#bounded + 1] = sp
					elseif pok then
						fallback_bounded[#fallback_bounded + 1] = sp
					end
				end
			end
		end
		spots = #bounded > 0 and bounded or fallback_bounded
		if not wants('StandOnPressurePlate') and run.in_airlock and not max_anchor and #ready == 0 and #spots > 0 and (run.plate_try or 0) >= math.max(6, #spots + 2) then
			run.plate_settled = true
			run.plate_recheck = t + 4.5
			run.plate_try = 0
			run.plate_spot = nil
			set_task("wait", "backstage")
			return true
		end
		local free_spots, backup_free, claimed = {}, {}, {}
		for _, sp in ipairs(spots) do
			local occupied, owner = plate_occupied(sp, 82)
			if occupied then
				claimed[owner.unit] = true
			else
				if not is_avoided(sp) and not ally_heading_to(sp) then
					free_spots[#free_spots + 1] = sp
				elseif not is_avoided(sp) then
					backup_free[#backup_free + 1] = sp
				end
			end
		end
		if #free_spots == 0 then free_spots = backup_free end
		if #free_spots == 0 then
			for _, sp in ipairs(spots) do
				if not plate_occupied(sp, 78) and (not done_here or (sp - pos):Length2D() > 80) then
					free_spots[#free_spots + 1] = sp
				end
			end
		end
		if #free_spots == 0 and #ready >= 3 then
			for i = 1, #ready do
				for j = i + 1, #ready do
					for k = j + 1, #ready do
						local pts = {ready[i].pos, ready[j].pos, ready[k].pos}
						for ci = 1, 3 do
							local c = pts[ci]
							local a = pts[ci % 3 + 1]
							local b = pts[(ci + 1) % 3 + 1]
							local ax, ay = a.x - c.x, a.y - c.y
							local bx, by = b.x - c.x, b.y - c.y
							local la, lb = math.sqrt(ax * ax + ay * ay), math.sqrt(bx * bx + by * by)
							if la >= 90 and la <= 1900 and lb >= 90 and lb <= 1900 then
								if math.abs((ax * bx + ay * by) / (la * lb)) <= 0.30 then
									local f = Vector(a.x + b.x - c.x, a.y + b.y - c.y, (a.z + b.z + c.z) / 3)
									if in_bounds(f) and not is_avoided(f) and not plate_occupied(f, 80) and GridNav.IsTraversable(f) then
										free_spots[#free_spots + 1] = f
									end
								end
							end
						end
					end
				end
			end
		end
		if #free_spots == 0 and #ready >= 2 then
			for i = 1, #ready do
				for j = i + 1, #ready do
					local dx, dy = ready[j].pos.x - ready[i].pos.x, ready[j].pos.y - ready[i].pos.y
					local sd = math.sqrt(dx * dx + dy * dy)
					if sd >= 95 and sd <= 520 then
						for _, cand in ipairs({
							Vector(ready[i].pos.x - dx, ready[i].pos.y - dy, ready[i].pos.z),
							Vector(ready[j].pos.x + dx, ready[j].pos.y + dy, ready[j].pos.z),
							Vector((ready[i].pos.x + ready[j].pos.x) * 0.5, (ready[i].pos.y + ready[j].pos.y) * 0.5, ready[i].pos.z),
						}) do
							if in_bounds(cand) and not is_avoided(cand) and not plate_occupied(cand, 80) and GridNav.IsTraversable(cand) then
								free_spots[#free_spots + 1] = cand
							end
						end
					end
				end
			end
		end

		if #free_spots > 0 then
			run.plate_spot = plates.assign_spot(hero, peers, free_spots, claimed)
			run.plate_lock_until = t + 2.2
		elseif ready[1] and in_bounds(ready[1].pos)
			and not plates.is_old_point(ready[1].pos, skip_entry_r)
			and not ((not run.in_airlock and not backstage_open() and plates.start_is_old() and run.stage_start_pos ~= nil) and (ready[1].pos - run.stage_start_pos):Length2D() < 560) then
			local rp = ready[1].pos
			local chosen
			for step_r = 1, 2 do
				local rad = step_r == 1 and 185 or 270
				for k = 0, 7 do
					local ang = math.rad(45 * ((run.plate_try + k) % 8))
					local cand = Vector(rp.x + math.cos(ang) * rad, rp.y + math.sin(ang) * rad, rp.z)
					if in_bounds(cand) and not plate_occupied(cand, 80) and not is_avoided(cand) and GridNav.IsTraversable(cand) then
						chosen = cand
						break
					end
				end
				if chosen then break end
			end
			if chosen then run.plate_spot = chosen end
		elseif team_c and in_bounds(team_c) and (team_c - pos):Length2D() > 300
			and not plates.is_old_point(team_c, skip_entry_r)
			and not ((not run.in_airlock and not backstage_open() and plates.start_is_old() and run.stage_start_pos ~= nil) and (team_c - run.stage_start_pos):Length2D() < 560)
			and (not entry or (team_c - entry):Length2D() > (pos - entry):Length2D() + 120) then
			run.plate_spot = team_c
			run.plate_spot_advance = (#ready == 0) or nil
		elseif airlock and (run.plate_try or 0) < 4 then
			local c = Entity.GetAbsOrigin(airlock)
			for k = 0, 7 do
				local angle = math.rad(45 * ((run.plate_try + k) % 8) + 22.5 * math.floor(run.plate_try / 8))
				local cand = Vector(c.x + math.cos(angle) * 195, c.y + math.sin(angle) * 195, c.z)
				if in_bounds(cand) and not plate_occupied(cand, 118) and not is_avoided(cand) and GridNav.IsTraversable(cand) then
					run.plate_spot = cand
					break
				end
			end
		elseif airlock and run.in_airlock and not max_anchor then
			run.plate_settled = true
			run.plate_recheck = t + 4.5
			run.plate_try = 0
			set_task("wait", "backstage")
			return true
		elseif run.in_airlock and not max_anchor then
			local dest = nil
			local my_de = entry and (pos - entry):Length2D() or 0
			if entry then
				local best_pd = math.max(460, my_de + 180)
				for _, pe in ipairs(peers) do
					local pd = (pe.pos - entry):Length2D()
					if pd > best_pd and not plates.is_old_point(pe.pos, 260) and plates.path_ok(pos, pe.pos) then
						dest, best_pd = pe.pos, pd
					end
				end
			end
			if not dest then
				local npc = nearest_npc(hero, function(name, n)
					if plates.is_old_npc(n) or plates.is_bad_npc(n) then return false end
					local idx = Entity.GetIndex(n)
					local is_shop = (name == SHOPKEEPER)
					local is_chest = (name == "npc_dota_dark_carnival_elite_chest")
					local is_ev = (name:find(NPC_PREFIX, 1, true) == 1)
					local is_prize = (name:find("door_prize", 1, true) ~= nil)
					if not (is_shop or is_chest or is_ev or is_prize) then return false end
					if is_shop and ((run.objectives and run.objectives.GoShopping == true) or run.talked[idx] or (run.visits and (run.visits[idx] or 0) > 0) or (run.shop_finishes and (run.shop_finishes[idx] or 0) > 0)) then
						return false
					end
					if is_chest and ((run.objectives and run.objectives.OpenEliteChest == true) or (run.opened_chests and run.opened_chests[idx])) then
						return false
					end
					if is_ev and (run.talked[idx] or (run.visits and (run.visits[idx] or 0) > 0)) then
						return false
					end
					local no = Entity.GetAbsOrigin(n)
					if entry and (no - entry):Length2D() <= math.max(380, my_de + 180) then return false end
					if plates.point_visible(no) == false then return false end
					return plates.path_ok(pos, no)
				end, 4800)
				if npc and (Entity.GetAbsOrigin(npc) - pos):Length2D() > 260 then
					dest = Entity.GetAbsOrigin(npc)
				end
			end
			if dest then
				run.plate_spot = dest
				run.plate_spot_advance = true
				log("plate: advancing into backstage", string.format("%.0f,%.0f", dest.x, dest.y))
			else
				return false
			end
		else
			return false
		end
		if not run.plate_spot then return false end
		run.plate_try = run.plate_try + 1
		run.plate_since = t
	end
	if not run.plate_spot then return false end
	local pd_spot = (run.plate_spot - pos):Length2D()
	if run.plate_spot_advance and pd_spot <= 130 then
		run.plate_spot, run.plate_arrived, run.plate_spot_advance = nil, nil, nil
		return false
	end
	if pd_spot <= 26 then
		set_task("plate_go", "checking")
		return true
	end
	set_task("plate_go")
	if pd_spot <= 420 then
		move_to(run.plate_spot, false)
		return true
	end
	if run.in_airlock and pd_spot > 320 and t - (run.plate_since or t) > 5.8 and stalled(pos, run.plate_spot, 4.8) then
		local ux, uy = (run.plate_spot.x - pos.x) / math.max(pd_spot, 1), (run.plate_spot.y - pos.y) / math.max(pd_spot, 1)
		learn_wall_cell(pos.x + ux * 85, pos.y + uy * 85, 35)
		learn_wall_cell(pos.x + ux * 145, pos.y + uy * 145, 35)
		run.plate_avoid = run.plate_avoid or {}
		run.plate_avoid[#run.plate_avoid + 1] = {pos = Vector(run.plate_spot.x, run.plate_spot.y, run.plate_spot.z), until_t = t + 16}
		if run.airlock and Entities.Contains(run.airlock) and (Entity.GetAbsOrigin(run.airlock) - run.plate_spot):Length2D() < 550 then
			run.bad_airlocks = run.bad_airlocks or {}
			run.bad_airlocks[Entity.GetIndex(run.airlock)] = true
			run.airlock = nil
		end
		log("plate: banned unreachable plate behind fence", string.format("d=%.0f", pd_spot))
		run.plate_spot, run.plate_arrived, run.plate_spot_advance, run.plate_direct_until, run.path, run.progress = nil, nil, nil, nil, nil, nil
		return false
	end
	if t < (run.plate_direct_until or 0) then
		move_to(run.plate_spot, false)
	elseif stalled(pos, run.plate_spot, 2.0) then
		run.plate_direct_until = t + 6
		run.progress = nil
		log("plate: own path stalled, letting engine walk around obstacle")
		move_to(run.plate_spot, false)
	else
		walk_to(run.plate_spot)
	end
	return true
end
