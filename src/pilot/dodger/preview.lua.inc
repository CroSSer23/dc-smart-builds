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
	D.air, D.lift, D.moving_light = nil, nil, false
	D.cm_probe, D.field_walk = nil, nil
	D.harp_at, D.intent = nil, nil
	D.force_next, D.cm_until, D.mirana_stopped, D.last_mirana, D.cyclone_attempted = nil, nil, nil, nil, nil
	D.cookie_guard, D.cookie_until, D.cookie_poll, D.light_until = nil, nil, nil, nil
	if shared.cyclone_until == D.cyclone_until then shared.cyclone_until = nil end
	D.cyclone_until = nil
	D.last_escape_step=nil
	D.volley_path=nil
	D.motion_sample, D.difficulty = nil, nil
	D.chain_exit=nil
	D.edge,D.meteor_exit=nil,nil
	D.turn_checked=nil
	D.trample_clear,D.after_control=nil,nil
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
	local limit=math.min(r,light_core(sz,hero)+48)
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
	local radius = math.max(24,light_core(sz,hero)-20)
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

function D.manual_roshan(ctx, hx, hy, t)
	if not (ctx and ctx.manual_play) then return end
	local nearest, limit = nil, 1250 ^ 2
	for _, h in ipairs(HAZ.active_list()) do
		if h.roshan and h.x and h.y and (not h.t_exp or t < h.t_exp) then
			local d = (hx - h.x) ^ 2 + (hy - h.y) ^ 2
			if d < limit then nearest, limit = h, d end
		end
	end
	return nearest
end

function D.roshan_path(def, hx, hy, x, y)
	local h = def and def.manual_roshan
	if not h then return true, 0 end
	local dx, dy = x - hx, y - hy
	local len = math.sqrt(dx * dx + dy * dy)
	if len < 1 then return false, 0 end
	local rx, ry = hx - h.x, hy - h.y
	local gap = math.sqrt(rx * rx + ry * ry)
	local radius = (h.r or 540) + (def.hull or 24) + 36
	local function closest(ux, uy)
		local f = math.max(0, math.min(1, -(rx * ux + ry * uy) / math.max(1, ux * ux + uy * uy)))
		return math.sqrt((rx + ux * f) ^ 2 + (ry + uy * f) ^ 2)
	end
	local floor = math.min(radius, gap)
	if closest(dx, dy) + 0.01 < floor then return false, 0 end
	local dt = math.min(h.lead or 0.45, len / math.max(1, def.ms))
	local walked = math.min(len, dt * def.ms) / len
	local vx, vy = (h.vx or 0) * dt, (h.vy or 0) * dt
	local mx, my = dx * walked - vx, dy * walked - vy
	if closest(mx, my) + 0.01 < math.min(floor, closest(-vx, -vy)) then return false, 0 end
	local gain = math.sqrt((rx + dx) ^ 2 + (ry + dy) ^ 2) - gap
	if gap <= radius and gain < math.min(16, len * 0.25) then return false, 0 end
	return true, math.min(350, gain) * 2
end

function D.yield_manual(hero, ctx, def)
	if not (ctx and ctx.manual_play) then return false end
	local held = Input and Input.IsKeyDown and Enum.ButtonCode and Enum.ButtonCode.KEY_MOUSE2
		and Input.IsKeyDown(Enum.ButtonCode.KEY_MOUSE2)
	if not held and not (shared.player_driving and shared.player_driving(hero, def.gt)) then
		if ctx.input_hero ~= hero or not ctx.input_at then return false end
		local age = def.gt - ctx.input_at
		if age < 0 or age > 2.5 then ctx.input_at, ctx.input_hero = nil, nil return false end
		if age > 0.55 and not (ctx.input_move and NPC.IsRunning(hero)) then return false end
	end
	local reason = def.manual_roshan and "manual_roshan" or "manual_input"
	if Log and Log.Write and (not ctx.last_yield or def.gt - ctx.last_yield >= 1 or def.gt < ctx.last_yield) then
		ctx.last_yield = def.gt
		Log.Write(string.format("[DC-Dodger] %s t=%.2f control=%s", reason, def.gt,
			held and "held" or ctx.input_move and "move" or "stop"))
	end
	D.commit,D.volley_path,D.last_escape_step,D.last_preview=nil,nil,nil,nil
	last_move_x, last_move_y, last_move_defer_t = nil, nil, 0
	stall_streak.n, stall_streak.yield_until, stall_streak.yield_hazard = 0, 0, nil
	stall_dirs, detour_side, detour_until = {}, 0, 0
	D.state, D.last_reason = "idle", reason
	return true
end

function D.grapple_exit(hero, pos, goal, t, rosh, harpoon, claw, tag)
	local ms = math.max(1, NPC.GetMoveSpeed(hero))
	local distance = (goal - pos):Length2D()
	if distance < 300 or ms < 100 then return false end
	local enemies = collect_enemies(hero, pos, false, t, tick_scan)
	return __require("assets.dc_grapple").try(hero, pos, t, {
		driver = D, tag = tag, ms = ms, hull = NPC.GetHullRadius(hero) or 24, lat = auto_latency(), face = face_time,
		goal = goal, distance = distance, harpoon = harpoon, claw = claw, enemies = enemies,
		rosh = D.manual_roshan({manual_play = true}, pos.x, pos.y, t) or (rosh and {x = rosh.x, y = rosh.y, r = 540})
	})
end

function D.harpoon_escape(hero, pos, def, q, lat, walk, walk_time)
	local h = q.primary
	if not h or q.precaution_only or h.sh == "tracking" or h.self_host or h.infest or h.break_tether
		or q.tracking_soon or def.tethered or (h.t < TIER_HEAVY and not h.cc)
		or NPC.IsChannellingAbility(hero) then return false end
	local t, clock = def.gt, os.clock()
	if (D.harp_at and t >= D.harp_at and t - D.harp_at < 0.12) or (last_escape_t > 0 and clock - last_escape_t < 0.20) then return false end
	local ab = NPC.GetItem(hero, "item_harpoon", false)
	if not ab or not can_cast_ab(ab, NPC.GetMana(hero), clock) then return false end
	local eta = q.min_tti or 0
	if h.landing and h.eta and q.count == 1 then eta = math.max(eta, h.eta - t) end
	local field = h.sh=="zone" or h.trample or h.burn or h.flame or h.acid
	if not field and (eta < lat + 0.12 or eta > 1.8) then return false end
	local stuck = stall_streak.n > 0 and clock - stall_streak.last_t < 0.45
	if not stuck and walk and walk.safe and (walk_time or 99) + lat + 0.08 <= (eta > 0 and eta or 0.62) then return false end
	D.harp_at = t
	local enemies = collect_enemies(hero, pos, false, t, tick_scan)
	local b = __require("assets.dc_grapple").try(hero, pos, t, {
		driver = D, tag = DODGER_TAG, ms = def.ms, hull = def.hull, lat = lat, face = face_time,
		harpoon = ab, impact = eta > 0 and eta or nil, enemies = enemies,
		rosh = def.manual_roshan or D.manual_roshan({manual_play = true}, pos.x, pos.y, t)
	})
	if not b then return false end
	mark_sent(ab, clock)
	D.commit, D.pending, D.active, D.issued_step, D.state = nil, nil, true, true, "escape"
	D.last_reason = "harpoon"
	D.last_preview = {hx = pos.x, hy = pos.y, hz = pos.z, gx = b.x, gy = b.y, gz = pos.z, tag = D.last_reason, col = COL_ESC, t = clock}
	last_move_x, last_move_y = nil, nil
	return true
end

function D.end_field(hero, ctx, q)
	if ctx and ctx.stop_field and ctx.stop_field(hero, "dc_selfplay", false) then
		local reported = D.last_reason == "stop_freezing_field"
		D.commit, D.pending, last_move_x, last_move_y = nil, nil, nil, nil
		D.state, D.last_reason, D.active = "escape", "stop_freezing_field", true
		if not reported and Log and Log.Write then Log.Write(string.format("[DC-Dodger] stop_freezing_field why=%s eta=%.0fms",
			tostring(q.primary and q.primary.label or (q.outside_safe and "spotlight" or "unknown")), (q.min_tti or 0) * 1000)) end
		return true
	end
	return false
end

function D.clone_failed(t, x, y)
	local p = D.cm_probe
	if not p or t < p.check or (x - p.x) ^ 2 + (y - p.y) ^ 2 > 24 ^ 2 then return false end
	if not Entity.IsAbility(p.ab) then return true end
	return (Ability.GetCooldown(p.ab) or 0) <= 0 and not Ability.IsInAbilityPhase(p.ab)
end

function D.cm_evade(hero, pos, def, q, ctx, lat, walk, walk_time)
	local h = q.primary
	if not h or q.outside_safe or def.tethered or h.infest or h.self_host or h.break_tether
		or (h.t < TIER_HEAVY and not h.cc) or (NPC.IsChannellingAbility(hero) and not (ctx.cm_mode and ctx.cm_mode(hero)))
		or NPC.HasState(hero, Enum.ModifierState.MODIFIER_STATE_SILENCED) then return false end
	local tracking = h.sh == "tracking"
	local tti = q.min_tti
	if tracking then
		if h.dodgeable ~= true or h.target_ent ~= hero or tti > lat + 0.20 then return false end
	else
		if h.landing and h.eta and q.count == 1 then tti = math.max(tti, h.eta - def.gt) end
		local stuck = stall_streak.n > 0 and os.clock() - stall_streak.last_t < 0.45
			and (pos.x - stall_streak.x) ^ 2 + (pos.y - stall_streak.y) ^ 2 < 55 ^ 2
		if tti <= 0 and (h.sh == "zone" or h.trample or h.flame or h.burn) then tti = lat + 0.39 end
		if tti > 1.25 or (not stuck and walk and walk.safe and walk_time + lat + 0.05 <= tti) then return false end
	end
	local t = os.clock()
	if tti <= lat + 0.025 or (last_escape_t > 0 and t - last_escape_t < 0.20) then return false end
	local ab = NPC.GetAbility(hero, "crystal_maiden_crystal_clone") or NPC.GetAbility(hero, "crystal_maiden_crystal_clone_dc")
	if not can_cast_ab(ab, NPC.GetMana(hero), t) or Ability.GetLevel(ab) < 1 or Ability.IsHidden(ab)
		or not ctx.cm_enabled(ab) or D.ward_fatal(hero, ab) then return false end
	local length = cookie_value(ab, "hop_distance", 275)
	local flight = cookie_value(ab, "hop_duration", 0.30)
	local start = lat + math.max(0, Ability.GetCastPoint(ab, false) or 0)
	if start + 0.025 >= tti then return false end
	local function avoid(hz) return hz.sh ~= "tracking" end
	local best, rank
	local enemies, blockers = collect_enemies(hero, pos, false, def.gt, tick_scan)
	enemies = enemies or {}
	local flying, spawns, ax, ay = collect_wheels(def.gt, true)
	local pad = HAZ.is_meteor(h) and 28 or 14
	local function check(ux, uy)
		local x, y = pos.x + ux * length, pos.y + uy * length
		local ok, clear = check_walkable(pos.x, pos.y, x, y, pos.z)
		if not ok or not clear or segment_bodyblocked(x - ux * 24, y - uy * 24, x, y, def.hull, blockers) then return end
		local arrival = def.gt + start + flight
		local land = HAZ.query(x, y, arrival, avoid, pad)
		if land.danger > 0 or land.outside_safe then return end
		local path = HAZ.eval_segment(pos.x, pos.y, x, y, def.gt, length / flight, avoid, start)
		if path.imminent_mid or path.end_danger > 0 or path.outside_safe or path.meteor_late then return end
		if not tracking then
			local f = math.min(1, (tti - start - 0.035) / flight)
			if f <= 0 then return end
			local hit = HAZ.query(pos.x + ux * length * f, pos.y + uy * length * f, def.gt + tti, avoid, pad)
			if hit.danger > 0 or hit.outside_safe then return end
		end
		if not HAZ.landing_in_light(x, y, start + flight) then return end
		local after = HAZ.query(x, y, arrival + 0.20, avoid, pad)
		if after.danger > 0 or after.outside_safe then return end
		local score = dead_end_penalty(x, y, pos.z)
		if #flying > 0 or #spawns > 0 then
			if path.wheel_hits or (path.wheel_gap and path.wheel_gap < 12) then return end
			local risk = wheel_future_risk(x, y, arrival, def.gt, def.hull, flying, spawns, ax, ay, pos.x, pos.y, start, 0)
			if risk >= 1800 then return end
			score = score - risk
		end
		if walk then score = score - math.sqrt((x - walk.x) ^ 2 + (y - walk.y) ^ 2) end
		if h.x and h.y then score = score + math.min(850, math.sqrt((x - h.x) ^ 2 + (y - h.y) ^ 2)) * 0.25 end
		for _, u in ipairs(enemies) do
			local d2 = (x - u.x) ^ 2 + (y - u.y) ^ 2
			if d2 < 320 ^ 2 then score = score - (320 - math.sqrt(d2)) * 1.6 end
		end
		if not rank or score > rank then best, rank = Vector(x, y, pos.z), score end
	end
	for i = 1, RAY_N do check(RAY_COS[i], RAY_SIN[i]) end
	if not best then return false end
	local hold = start + flight + 0.03
	if not ctx.cm_escape(hero, ab, best, DODGER_TAG, hold, ctx.cm_enabled) then
		escape_sent[Entity.GetIndex(ab)] = t + 0.12
		return false
	end
	mark_sent(ab, t)
	D.cm_until = def.gt + hold
	D.cm_probe = {ab = ab, x = pos.x, y = pos.y, check = def.gt + start + 0.12}
	D.commit, D.active, D.issued_step, D.state = nil, true, true, "escape"
	D.last_reason = tracking and "cm_clone_disjoint" or "cm_clone_dodge"
	if Log and Log.Write then Log.Write(string.format("[DC-Dodger] %s why=%s eta=%.0fms", D.last_reason, tostring(h.label or h.sh), tti * 1000)) end
	last_move_x, last_move_y = nil, nil
	D.last_preview = {hx = pos.x, hy = pos.y, hz = pos.z, gx = best.x, gy = best.y, gz = best.z, tag = D.last_reason, col = COL_ESC, t = t}
	return true
end

return D
end
