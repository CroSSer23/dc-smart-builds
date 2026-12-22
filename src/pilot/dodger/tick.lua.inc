local burst_samples = {}
function D.tick(hero, ctx)
	D.cyclone_attempted = nil
	tick_scan.hero = nil
	D.issued_step = false
	D.step_order, D.step_dest = nil, nil
	if shared.auto_dodge_v4 and not shared.auto_dodge_v4:Get() then
		if D.running then D.reset() end
		return false
	end
	shared.dc_dodger_native_active = not shared.umbrella_hold or shared.umbrella_hold() ~= false
	D.running = true
	D.active = false
	D.pending = nil
	shared.dc_dodger_pending = nil

	if GameRules and GameRules.IsPaused and GameRules.IsPaused() then
		clear_motion()
		D.state = "idle"
		return false
	end

	local items_allowed = not ctx or ctx.items ~= false

	shared.dc_spotlight_active = false
	local can_run, can_walk, ctx_reason = check_context(hero, ctx)
	if not shared.dc_dodger_native_active then can_run, ctx_reason = false, "umbrella" end
	if not can_run then
		D.state = "idle"
		clear_motion()
		D.last_preview = nil
		D.last_reason = ctx_reason
		if ctx_reason=="disabled" then
			D.after_control=gt_now()+0.38
			D.edge,D.chain_exit=nil,nil
		end
		return false
	end

	if not can_walk then clear_motion() end

	local ok_p, hpos = pcall(Entity.GetAbsOrigin, hero)
	if not (ok_p and hpos) then clear_motion(); return false end
	local hx, hy, hz_z = hpos.x, hpos.y, hpos.z or 0
	D.motion(hero, gt_now())
	if #stall_dirs>0 and os.clock() >= stall_dirs[#stall_dirs].until_t then stall_dirs={} end
	if can_walk and not D.commit and not D.recentering and not D.cm_until and not D.cyclone_until and not (ctx and ctx.rush_door)
		and #HAZ.active_list() == 0 and #HAZ.safe_zones() == 0 and not HAZ.lich_pull(gt_now()) then
		local _, _, _, _, _, angry = collect_enemies(hero, hpos, false, gt_now(), tick_scan)
		if not angry then
			last_move_x, last_move_y, last_move_defer_t = nil, nil, 0
			stall_streak.yield_until, stall_streak.yield_hazard = 0, nil
			D.state, D.last_reason, D.last_preview = "clear", "", nil
			return false
		end
	end
	local def = hero_defenses(hero)
	if D.prec_free_until and def.gt < D.prec_free_until
		and ((tonumber(ctx and ctx.swing_rem) or 0) > 0 or (NPC.IsAttacking and NPC.IsAttacking(hero))) then
		D.prec_free_until = math.max(D.prec_free_until, def.gt + 1.5)
	end
	if D.commit and D.commit.obs_gt then
		local c=D.commit
		if def.gt<c.obs_gt or def.gt-c.obs_gt>0.60 or c.hero~=hero or c.stage~=(ctx and ctx.encounter or shared.run_stage) then
			clear_motion()
		elseif crossed_step(c,hx,hy,def.hull) then
			D.commit = nil
		else
			c.obs_x,c.obs_y,c.obs_gt=hx,hy,def.gt
		end
	end
	def.manual_roshan = D.manual_roshan(ctx, hx, hy, def.gt)
	if D.yield_manual(hero, ctx, def) then __require("assets.dc_grapple").cancel() return false end
	if __require("assets.dc_grapple").busy(hero, def.gt) then
		D.active, D.state = true, "escape"
		return true
	end
	if def.manual_roshan and D.commit and not D.roshan_path(def, hx, hy, D.commit.x, D.commit.y) then
		D.commit, last_move_x, last_move_y = nil, nil, nil
	end
	local diff = (ctx and ctx.diff) or 3
	D.difficulty = tonumber(diff)
	local rush_door = ctx and ctx.rush_door == true
	local intent = (#HAZ.safe_zones() > 0 or (not rush_door and HAZ.light_handoff(def.gt))) and "light"
		or (ctx and ctx.exit_x and "exit" or "fight")
	if D.intent and D.intent ~= intent then
		D.commit,D.volley_path,D.last_escape_step=nil,nil,nil
		D.chain_exit,D.edge=nil,nil
		last_move_x, last_move_y, last_move_defer_t = nil, nil, 0
		stall_streak.n, stall_streak.yield_until, stall_streak.yield_hazard = 0, 0, nil
		stall_dirs, detour_side, detour_until = {}, 0, 0
	end
	D.intent = intent
	local live_lat = auto_latency()
	local margin_s = math.max(0.13, math.min(0.26, live_lat + 0.08))
	WHEEL_ORDER.lag = math.max(WHEEL_DELAY, math.min(0.18, live_lat + 0.05))
	WHEEL_ORDER.other_ms = def.other_ms

	local tank_reason = nil
	local b_mult = count_nearby_barrage(hx, hy)

	local nearby_barrage = b_mult
	if b_mult > 1 and ctx and ctx.is_boss == false and not ctx.kiting and not rush_door
		and ctx.encounter ~= "bonus_player_battle" and def.hp_frac >= 0.52
		and ((tonumber(ctx.swing_rem) or 0) > 0 or (NPC.IsAttacking and NPC.IsAttacking(hero)))
		and NPC.IsRunning and not NPC.IsRunning(hero) and NPC.GetUnitName then
		local name = NPC.GetUnitName(hero)
		if name == "npc_dota_hero_axe" or name == "npc_dota_hero_axe_dc" then
			local incoming = HAZ.query(hx, hy, def.gt, function(h) return h.barrage == true end)
			if incoming.count == 1 then b_mult = 1 end
		end
	end
	local urgent, samples
	if #HAZ.active_list() >= 2 then
		samples = burst_samples
		local lethal, hits, _, cluster = D.burst(hero, diff, hpos, def, samples)
		if (lethal or (cluster and not rush_door and not (ctx and ctx.exit_run) and not NPC.IsChannellingAbility(hero))) and #hits > 1 then
			urgent = {}
			for _, hit in ipairs(hits) do urgent[hit.h] = true end
		end
	end
	local function filter_fn(hz, tti)
		if urgent and urgent[hz] and tti and tti >= 0 and tti <= 0.55
			and not (hz.roshan and ctx and ctx.exit_run and ctx.exit_roshan) then return true end
		if D.engage_shield(hz,ctx,def) then return false end
		local want, why = should_dodge(hz, tti, def, diff, rush_door, b_mult, ctx)
		if not want and not tank_reason then tank_reason = why end
		return want
	end

	if D.cyclone_until then
		if def.gt < D.cyclone_until and def.gt >= D.cyclone_until - 0.151 then
			D.state, D.active = "escape", true
			return true
		end
		if shared.cyclone_until == D.cyclone_until then shared.cyclone_until = nil end
		D.cyclone_until = nil
	end
	if D.cm_until then
		if def.gt < D.cm_until and def.gt > D.cm_until - 1 and not D.clone_failed(def.gt, hx, hy) then
			D.active, D.state = true, "escape"
			return true
		end
		D.cm_until, D.cm_probe = nil, nil
	end
	local cm = ctx and ctx.cm_enabled and ctx.cm_escape and can_walk and ctx_reason == "ok" and not rush_door
	local q = HAZ.query(hx, hy, def.gt, filter_fn, 0, hero, nil, samples, true)
	if q.danger <= 0 and not q.outside_safe and can_walk and not rush_door then
		local list = HAZ.active_list()
		for i = 1, #list do
			local h = list[i]
			if HAZ.is_meteor(h) and h.r and (h.x - hx)^2 + (h.y - hy)^2 < (h.r + def.hull + HAZ.METEOR_PAD)^2 then
				local padded = HAZ.query(hx, hy, def.gt, filter_fn, HAZ.METEOR_PAD, hero)
				if HAZ.is_meteor(padded.primary) then q = padded end
				break
			end
		end
	end

	if ctx and ctx.mirana_enabled and can_walk and D.mirana_stop(hero, q, def) then return true end
	if ctx and ctx.exit_shot and (q.outside_safe or q.spread or q.danger > 0)
		and ctx.exit_shot(hero, def.gt, "dc_selfplay") then
		D.commit, D.pending, last_move_x, last_move_y = nil, nil, nil, nil
		D.state, D.last_reason, D.active = "escape", ctx.exit_reason or "release_sharpshooter", true
		return true
	end
	local track = q.tracking_soon
	if track then
		local original = filter_fn
		filter_fn = function(hz,tti) return hz.sh ~= "tracking" and original(hz,tti) end
		q = HAZ.query(hx,hy,def.gt,filter_fn,0,hero,nil,samples,true)
		local h = track.hz
		if cm and track.tti <= q.min_tti and D.cm_evade(hero, hpos, def, {primary = h, min_tti = track.tti,
			outside_safe = q.outside_safe}, ctx, live_lat) then return true end
		if track.tti <= 0.11 and (h.cc or h.t >= TIER_HEAVY)
			and (track.tti <= q.min_tti or (h.cc and not q.has_cc)) then
			local threat = {primary=h,min_tti=track.tti,tracking_soon=track,max_tier=h.t,has_cc=h.cc}
			if not (ctx_reason == "pchan" or NPC.IsChannellingAbility(hero)) or should_break_channel(threat,def) then
				local used, name = try_defensive_escape(hero,hpos,def,threat,nil,items_allowed)
				if used then
					D.state, D.last_reason, D.active = "escape", name, true
					D.last_preview = {hx=hx,hy=hy,hz=hz_z,tag="ESCAPE: "..name,col=COL_ESC,t=os.clock()}
					return true
				end
			end
		end
	end
	b_mult = nearby_barrage
	local spot_sz, spot_d = nearest_spotlight(hx, hy)
	D.light_source = spot_sz
	if ctx and ctx.cookie_enabled and not rush_door then
		if D.cookie_until and def.gt < D.cookie_until then
			D.active, D.state = true, "escape"
			return true
		end
		if not (track or spot_sz or q.outside_safe or ctx_reason == "pchan" or NPC.IsChannellingAbility(hero))
			and #HAZ.active_list() > 0 and D.cookie_save(hero, hpos, def, q, ctx, live_lat) then return true end
	end

	local finishing_commit = false
	if q.primary and (q.primary.trample or q.primary.swipe_reach or (q.primary.pulverize and q.primary.precaution)) then
		D.trample_clear=def.gt+0.48
	elseif q.danger<=0 and not q.outside_safe and D.trample_clear
		and def.gt<D.trample_clear and def.gt>=D.trample_clear-0.48 then
		local padded=HAZ.query(hx,hy,def.gt,filter_fn,86)
		if padded.primary and (padded.primary.trample or padded.primary.swipe_reach or (padded.primary.pulverize and padded.primary.precaution)) then q,finishing_commit=padded,true end
	end
	if q.danger<=0 and not q.outside_safe and D.after_control and def.gt<=D.after_control then
		local padded=HAZ.query(hx,hy,def.gt,filter_fn,62)
		if padded.escape or (padded.primary and (padded.primary.charge or padded.primary.ranged_shot or padded.primary.flame or padded.primary.chain_frost or padded.primary.ice_shot)) then
			q,finishing_commit=padded,true
		end
	end
	if D.commit and q.danger <= 0 and not q.outside_safe then
		local cdx, cdy = D.commit.x - hx, D.commit.y - hy
		local cd = math.sqrt(cdx * cdx + cdy * cdy)
		if D.commit.escape and cd>16 and def.gt<D.commit.finish_by then
			local padded=HAZ.query(hx,hy,def.gt,filter_fn,48)
			if padded.escape or (padded.primary and (padded.primary.charge or padded.primary.ranged_shot or padded.primary.flame or padded.primary.chain_frost or padded.primary.ice_shot)) then
				q,finishing_commit=padded,true
			end
		elseif HAZ.is_active(D.commit.radial) and D.commit.radial.t_exp and cd>16 and cd<350 and D.commit.radial.t_exp>def.gt
			and def.gt<D.commit.finish_by and filter_fn(D.commit.radial,0) then
			local endseg=HAZ.eval_segment(hx,hy,D.commit.x,D.commit.y,def.gt,def.ms,filter_fn,
				face_time(hero,D.commit.x,D.commit.y,hz_z),WHEEL_ORDER)
			if not endseg.imminent_mid and endseg.end_danger==0 and not endseg.outside_safe then
				q.primary,q.danger,q.max_tier,q.min_tti,q.all_exact_tti=D.commit.radial,1,TIER_HEAVY,0,false
				finishing_commit=true
			end
		elseif cd > 40 and cd < 140 then
			local q_pad = HAZ.query(hx, hy, def.gt, filter_fn, 18)
			if q_pad.danger > 0 and (q_pad.max_tier >= TIER_HEAVY or q_pad.has_cc) then
				q = q_pad
				finishing_commit = true
			end
		end
	end

	local predictive_intercept = false
	do
		local c = D.commit
		local resume
		if c and c.continuation and can_walk and not (rush_door or track or spot_sz or q.outside_safe or q.spread)
			and (q.danger <= 0 or (q.primary and q.primary.wheel)) then
			resume = D.follow_wheel(hero, hpos, def, filter_fn, c)
			q.resume, q.resume_from = resume, c
			if not resume then c.continuation = nil
			elseif q.danger <= 0 then
				if not q.primary then
					local lanes = collect_wheels(def.gt)
					q.primary = lanes[1]
				end
				q.min_tti, q.danger, q.max_tier, q.all_exact_tti = resume.t_reach, 3, TIER_LETHAL, false
				finishing_commit = true
			end
		end
		if not resume and c and c.wheel_until and c.sent and def.gt < c.wheel_until and can_walk and not rush_door
			and not spot_sz and not track and q.danger <= 0 and not q.outside_safe and NPC.IsRunning(hero) then
			local left = (c.x - hx) ^ 2 + (c.y - hy) ^ 2
			if left > 38 ^ 2 and left < (c.remaining + 20) ^ 2 then
				local ft, lag = D.wheel_delay(c, hero, def.gt, face_time(hero, c.x, c.y, hz_z), WHEEL_ORDER.lag)
				local path = HAZ.eval_segment(hx, hy, c.x, c.y, def.gt, def.ms, filter_fn, ft,
					{lag = lag, other_ms = def.other_ms, forecast_hold = 0.55})
				if path.wheel_hits and path.first_hit and path.first_hit.wheel then
					q.primary, q.min_tti, q.danger = path.first_hit, path.min_tti, path.max_danger
					q.max_tier, q.all_exact_tti, predictive_intercept = path.max_tier, false, true
				elseif not path.outside_safe and not path.imminent_mid and path.end_danger == 0
					and not path.other_hit and not path.wheel_hits and (not path.wheel_gap or path.wheel_gap >= 12) then
					local lanes, spawns = collect_wheels(def.gt)
					local score = wheel_future_risk(c.x, c.y, def.gt + ft + math.sqrt(left) / def.ms, def.gt,
						def.hull, lanes, spawns, nil, nil, hx, hy, ft, lag)
					if score < 1800 then
						D.active, D.state, D.last_reason = true, "step", "wheel_finish"
						return true
					end
					c.wheel_until = nil
				end
			end
		end
	end
	if q.danger <= 0 and not q.outside_safe and can_walk and NPC.IsRunning(hero) then
		local fx, fy = hero_forward(hero)
		if fx and fy then
			local look_d = math.min(130, def.ms * 0.24)
			local route = HAZ.eval_segment(hx,hy,hx+fx*look_d,hy+fy*look_d,def.gt,def.ms,filter_fn,0,WHEEL_ORDER)
			local hit = route.first_hit
			local is_soft_zone = hit and hit.sh == "zone" and hit.t < TIER_LETHAL and not hit.cc and not hit.burn
			local tti_lim = (hit and (hit.nether_pre or hit.wheel or HAZ.escape.urgent(hit) or hit.pie_size or hit.whoopie or hit.ranged_shot)) and 0.85 or ((hit and hit.layer == "lin" and hit.t >= TIER_LETHAL) and 0.75 or 0.45)
			if hit and not is_soft_zone and route.min_tti <= tti_lim
				and (hit.t >= TIER_HEAVY or hit.cc or hit.wheel or hit.landing or hit.ranged_shot or hit.layer == "lin")
				and not (rush_door and hit.t < TIER_LETHAL and hit.landing ~= "smash" and not HAZ.escape.urgent(hit)) then
				q.primary, q.min_tti, q.danger = hit, route.min_tti, route.max_danger
				q.max_tier, q.has_cc, q.all_exact_tti = route.max_tier, hit.cc, false
				predictive_intercept = true
			end
		end
	end
	if can_walk and not (track or spot_sz or q.outside_safe or q.spread) and q.primary and q.primary.jelly
		and shared.goal and shared.goal.until_t and shared.goal.until_t >= def.gt and NPC.IsRunning(hero) then
		local goal = shared.goal
		local dx, dy = goal.x - hx, goal.y - hy
		local fx, fy = hero_forward(hero)
		if fx and dx * fx + dy * fy > 0.94 * math.sqrt(dx * dx + dy * dy)
			and D.jelly_path(hero, hpos, goal.x, goal.y, def, filter_fn) then
			D.commit, D.active, D.state, D.last_reason = nil, true, "step", "jelly_cross"
			return true
		end
	end

	local spotlight_drift = false
	shared.dc_spotlight_active = spot_sz ~= nil or (not rush_door and HAZ.light_handoff(def.gt))
	if spot_sz then
		local lx,ly = spotlight_lead(spot_sz)
		local core = light_core(spot_sz,hero)
		local moving = (spot_sz.vx or 0)^2+(spot_sz.vy or 0)^2 > 45^2
		local threshold = D.recentering and 32 or (moving and math.min(60,core) or core)
		if not moving then threshold = core - (D.recentering and 14 or 0) end
		local lead_d = math.sqrt((hx-lx)^2+(hy-ly)^2)
		if q.outside_safe or lead_d > threshold or (spot_d > core and lead_d > 25) then
			spotlight_drift = not q.outside_safe
			if D.commit and ((D.commit.x - lx)^2 + (D.commit.y - ly)^2 > 45 * 45) then
				local c=D.commit
				local dx,dy=c.x-hx,c.y-hy

				local dt=math.min(0.65,math.sqrt(dx*dx+dy*dy)/def.ms+WHEEL_ORDER.lag)
				local rx,ry=c.x-spot_sz.x-(spot_sz.vx or 0)*dt,c.y-spot_sz.y-(spot_sz.vy or 0)*dt
				if not c.progress or rx*rx+ry*ry>core^2 or dx*(lx-hx)+dy*(ly-hy)<=0 then
					D.commit = nil
				end
			end
		end
	end
	if spotlight_drift and q.danger<=0 and not q.spread and not q.outside_safe
		and ctx and (ctx.save_until or 0)>def.gt then
		local dt=ctx.save_until-def.gt+0.12
		local dx,dy=hx-spot_sz.x,hy-spot_sz.y
		local r=math.max(0,(spot_sz.r or 305)-90)
		if dt<=0.65 and dx*dx+dy*dy<r*r
			and (dx-(spot_sz.vx or 0)*dt)^2+(dy-(spot_sz.vy or 0)*dt)^2<r*r then spotlight_drift=false end
	end
	D.recentering = spotlight_drift or q.outside_safe
	D.moving_light = spot_sz ~= nil and (spot_sz.vx or 0)^2+(spot_sz.vy or 0)^2 > 45^2
	if spot_sz and D.recentering and ctx and ctx.exit_shot and ctx.exit_shot(hero, def.gt, "dc_selfplay") then
		D.commit, D.state, D.last_reason, D.active = nil, "escape", ctx.exit_reason or "release_sharpshooter", true
		return true
	end
	if spot_sz and ctx then
		D.light_until = def.gt + 0.40
		if D.recentering and ctx.stop_kisses and ctx.stop_kisses(hero, def.gt) then
			D.commit, last_move_x, last_move_y = nil, nil, nil
			D.state, D.last_reason, D.active, D.issued_step = "escape", "spotlight_stop_kisses", true, true
			return true
		end
	end

	if q.danger <= 0 and not q.outside_safe and can_walk then
		local flying_w, spawn_w, w_ax, w_ay = collect_wheels(def.gt)
		if #flying_w > 0 or #spawn_w > 0 then
			local clearance=330+math.max(0,math.min(125,(370-def.ms)*0.62))
			local near_sw, near_d2 = nil, clearance^2
			for i = 1, #spawn_w do
				local h = spawn_w[i]
				local sdx, sdy = hx - h.x, hy - h.y
				local d2 = sdx * sdx + sdy * sdy
				if d2 < near_d2 then near_sw, near_d2 = h, d2 end
			end
			if near_sw then
				q.primary, q.danger, q.max_tier, q.min_tti, q.all_exact_tti = near_sw, 3.0, TIER_LETHAL, 0.25, false
				if near_d2>=310^2 and #flying_w==0 then q.precaution_only=true end
			else
				local cur_wrisk, incoming = wheel_future_risk(hx, hy, def.gt, def.gt, def.hull, flying_w, spawn_w, w_ax, w_ay)
				local arrival = D.wheel_arrival(incoming, hx, hy, def.gt, def.hull)
				if arrival and ((arrival < 2.25 and (cur_wrisk >= 460 or (not incoming.predicted and cur_wrisk >= 275)))
					or (arrival < 3.10 and #flying_w >= 3 and not incoming.predicted and cur_wrisk >= 225)) then
					local ref_w = flying_w[1] or spawn_w[1]
					q.primary = incoming or {
						sh = "wheel_proj", wheel = true,
						x = ref_w.x, y = ref_w.y, ax = w_ax, ay = w_ay,
						t = TIER_LETHAL, dt = "pure", bkb = true, dmax = 2000,
						label = "wheel_pocket",
					}
					q.danger, q.max_tier, q.min_tti, q.all_exact_tti = 2.5, TIER_LETHAL, arrival or 0.55, false
					q.wheel_count = #flying_w
				end
			end
		end
	end

	if q.danger <= 0 and not q.outside_safe and can_walk and not rush_door then

		local enemies=collect_enemies(hero,hpos,false,def.gt,tick_scan)
		local closest=math.huge
		for i=1,enemies and #enemies or 0 do
			local e=enemies[i]
			if e.enraged and not e.is_anchor then
				local dx,dy=hx-e.x,hy-e.y
				local d=math.sqrt(dx*dx+dy*dy)
				local dot=e.fx and d>1 and (dx*e.fx+dy*e.fy)/d or nil
				local front=dot and dot>0.45
				local closing=d>1 and (dx*e.vx+dy*e.vy)/d>75
				local flank=e.ls_rage and NPC.IsRanged and NPC.IsRanged(hero)
					and HAZ.ls_flank(d,dot,closing,def.hp_frac)
				if d<closest and (d<460 or (d<580 and front)) and not flank then
					closest=d
					q.primary = {
						sh = front and "cone" or "circle",
						x = e.x, y = e.y, r = 610, ang = 0.72,
						fx = e.fx or 1, fy = e.fy or 0,
						t = TIER_HEAVY, dt = "phys", bkb = true, cc = false, dmax = 1200,
						label = "enraged_boss",
					}
					q.danger, q.max_tier, q.min_tti, q.all_exact_tti = 2.0, TIER_HEAVY, 0.22, false
					q.max_dout = math.max(120,610-d)
				end
			end
		end
	end

	if can_walk and track and (track.hz.anti_clump or 0) > 0 then
		local allies = ally_positions(hero)
		local gap = track.hz.anti_clump - nearest_ally_dist(allies,hx,hy)
		if gap > 0 and track.tti > 0.06 then
			q.spread = math.min(gap,def.ms*track.tti)
			q.anti_clump, q.track_tti, q.allies = track.hz.anti_clump, track.tti, allies
		end
	end
	if spot_sz and (D.moving_light or q.outside_safe) and D.recentering and can_walk and not (track or q.spread)
		and (q.danger<=0 or q.primary==spot_sz) then
		local x,y=spotlight_lead(spot_sz)
		local ok,straight=check_walkable(hx,hy,x,y,hz_z)
		if ok and straight and (x-hx)^2+(y-hy)^2>24^2 then
			local seg=HAZ.eval_segment(hx,hy,x,y,def.gt,def.ms,filter_fn,face_time(hero,x,y,hz_z),WHEEL_ORDER)
			if not seg.outside_safe and not seg.imminent_mid and not seg.guarded and not seg.wheel_hits
				and not seg.blast_hit and seg.end_danger==0 and seg.exposure==0 then
				D.commit,D.state,D.last_reason=nil,"step","spotlight_track"
				D.active=issue_dodge_move(hero,{x=x,y=y,z=hz_z,safe=true},hx,hy,D.last_reason,false,def,filter_fn,q,ctx)
				return D.active
			end
		end
	end
	if spot_sz and ctx and ctx.lifesteal and not (track or q.outside_safe or q.spread or (D.moving_light and D.recentering))
		and D.light_attack_ok(hero, spot_sz, hx, hy)
		and q.danger <= 0 and not (ctx_reason == "pchan" or NPC.IsChannellingAbility(hero))
		and ctx.lifesteal(hero, hpos, def.gt, spot_sz) then
		D.commit, last_move_x, last_move_y = nil, nil, nil
		D.state, D.last_reason, D.active = "lifesteal", "spotlight_satanic", true
		return true
	end
	if q.danger <= 0 and not q.outside_safe and not q.spread and not spotlight_drift then
		if not rush_door and can_walk and not spot_sz and D.edge_window(hpos,def.gt) then
			D.active,D.state,D.last_reason=true,"step","edge_clear"
			return true
		end
		if HAZ.gaze_at and not rush_door and intent ~= "light" and can_walk and ctx_reason == "ok"
			and D.lich_step(hero, hpos, def, ctx, filter_fn) then return true end
		D.commit = nil
		last_move_x, last_move_y, last_move_defer_t = nil, nil, 0
		stall_streak.yield_until, stall_streak.yield_hazard = 0, nil
		if tank_reason then
			D.state = "tank"
			D.last_reason = tank_reason
			D.last_preview = {hx = hx, hy = hy, hz = hz_z, tag = "TANK(" .. tank_reason .. ")", col = COL_TANK, t = os.clock()}
		else
			D.state = "clear"
			D.last_reason = ""
			D.last_preview = nil
		end
		return false
	end

	local mobile_field, steering = false, false
	if ctx and ctx.cm_mode then mobile_field, steering = ctx.cm_mode(hero) end
	if not mobile_field then
		D.field_walk = nil
		if should_break_channel(q, def) and D.end_field(hero, ctx, q) then return true end
	end
	if not mobile_field and (NPC.IsChannellingAbility(hero) or ctx_reason == "pchan") and not should_break_channel(q, def) then
		D.state = "tank"
		D.last_reason = "keep_channel"
		clear_motion()
		D.last_preview = {hx = hx, hy = hy, hz = hz_z, tag = "KEEP CHANNEL", col = COL_TANK, t = os.clock()}
		return false
	end

