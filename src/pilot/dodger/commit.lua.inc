	local clock_tick = os.clock()

	local primary = q.primary
	local immediate = primary and (primary.elite or primary.whip or primary.roshan
		or primary.ability_name=="dark_carnival_morphling_automaton_hoodwink_sharpshooter"
		or primary.sharp_warning or primary.label == "gaoler_shock"
		or (primary.ability_name or ""):find("lich_automaton_icicle", 1, true))
	local urgent_step = can_walk and (immediate or q.outside_safe or (q.danger > 0
		and (q.has_cc or q.max_tier >= TIER_HEAVY) and q.min_tti <= 0.60))

	if urgent_step or stall_streak.yield_hazard ~= q.primary or clock_tick >= stall_streak.yield_until then
		stall_streak.yield_until, stall_streak.yield_hazard = 0, nil
	end
	if stall_streak.n > 0 then
		local sdx, sdy = hx - stall_streak.x, hy - stall_streak.y
		if (sdx * sdx + sdy * sdy) > 115 * 115 or (clock_tick - stall_streak.last_t) > 1.6 then
			stall_streak.n, stall_streak.yield_until, stall_streak.yield_hazard = 0, 0, nil
		end
	end

	local fast_commit = nil
	if D.commit and ((D.commit.x-hx)^2+(D.commit.y-hy)^2<=22^2 or (D.commit.finish_by and def.gt>D.commit.finish_by)) then
		D.commit=nil
		last_move_x,last_move_y=nil,nil
	end
	if D.commit then
		local t_now = clock_tick
		local remaining = math.sqrt((D.commit.x-hx)^2+(D.commit.y-hy)^2)
		local stall_wait = (def.tethered or def.ms <= 220) and 0.30 or 0.22
		if D.commit.escape and def.ms>220 and not def.tethered then
			stall_wait=math.max(0.16,math.min(0.25,live_lat+0.07))
		end
		local smash=q.primary and (q.primary.landing=="smash" or q.primary.landing=="frog")
		if smash and not def.tethered then
			local left=q.min_tti-remaining/math.max(1,def.ms)-live_lat
			stall_wait=math.max(0.13,math.min(stall_wait,left+0.07))
		end
		local backwards=(D.commit.progress or smash or D.commit.escape)
			and remaining>(D.commit.remaining or remaining)+28
			and (smash or D.commit.escape or q.has_cc) and not def.tethered
		local blocked_volley=can_walk and not spot_sz and D.volley_blocked(q.primary,def,hx,hy,D.commit)
		if not blocked_volley and remaining < (D.commit.remaining or math.huge) - math.min(16,def.ms*0.08) then
			D.commit.remaining, D.commit.stall_t, D.commit.progress = remaining, t_now, true
		elseif blocked_volley or (can_walk and D.commit.sent and t_now-D.commit.stall_t>(backwards and 0.075 or stall_wait)) then
			D.volley_path=nil

			if items_allowed and not def.tethered and NPC.GetItem then
				local mana_p = NPC.GetMana(hero) or 0
				for _, pnm in ipairs({"item_phase_boots", "item_spider_legs"}) do
					local pab = NPC.GetItem(hero, pnm, false)
					if can_cast_ab(pab, mana_p, t_now) and not (shared.item_buff_active and shared.item_buff_active(hero,pab)) then
						local ok_ph,accepted = pcall(Ability.CastNoTarget, pab, false, false, true, DODGER_TAG)
						if ok_ph and accepted~=false then mark_sent(pab, t_now); break end
					end
				end
			end

			local fdx, fdy = D.commit.x - hx, D.commit.y - hy
			local fl = math.sqrt(fdx * fdx + fdy * fdy)
			if fl > 20 then
				local alive = {}
				for si = 1, #stall_dirs do
					if t_now < stall_dirs[si].until_t then alive[#alive + 1] = stall_dirs[si] end
				end
				while #alive >= 4 do table.remove(alive, 1) end
				alive[#alive + 1] = {x=hx,y=hy,ux=fdx/fl,uy=fdy/fl,until_t=t_now+1.4, at=t_now,
					tx=D.commit.x,ty=D.commit.y,source=D.commit.source}
				stall_dirs = alive
			end
			local sdx, sdy = hx - stall_streak.x, hy - stall_streak.y
			if stall_streak.n > 0 and (sdx * sdx + sdy * sdy) <= 115 * 115 and (t_now - stall_streak.last_t) <= 1.5 then
				stall_streak.n = stall_streak.n + 1
			else
				stall_streak.n, stall_streak.x, stall_streak.y = 1, hx, hy
			end
			stall_streak.last_t = t_now
			local heavy_or_cc = (q.max_tier >= TIER_HEAVY or q.has_cc)
			local _, s_blockers = collect_enemies(hero, hpos, false, def.gt, tick_scan)
			local close_m = 0
			if s_blockers then
				for bi = 1, #s_blockers do
					local b = s_blockers[bi]
					local bdx, bdy = b.x - hx, b.y - hy
					if bdx * bdx + bdy * bdy <= 155 * 155 then close_m = close_m + 1 end
				end
			end

			local can_yield = def.tethered or close_m >= 2
			local yield_lim = def.tethered and 2 or ((q.max_tier >= TIER_LETHAL and q.min_tti <= 0.60) and 3 or 2)
			local shot=D.lane_volley(q.primary) and q.min_tti<=0.65 and not def.tethered
			local will_yield = not urgent_step and not shot and not spot_sz and can_yield and (stall_streak.n >= yield_lim)
			if Log and Log.Write then
				Log.Write(string.format("[DC-Dodger] STALL #%d at (%.0f,%.0f) toward (%.0f,%.0f) -> %s",
					stall_streak.n, hx, hy, D.commit.x, D.commit.y,
					will_yield and "yielding!" or (can_yield and "pivoting!" or "pivoting! (free)")))
			end
			D.commit = nil
			last_move_x, last_move_y = nil, nil
			if will_yield then
				if q.danger > 0 and (heavy_or_cc or q.outside_safe) then
					local used, esc_name = try_defensive_escape(hero, hpos, def, q, nil, items_allowed)
					if used then
						D.state, D.last_reason = "escape", esc_name or "escape"
						D.last_preview = {hx = hx, hy = hy, hz = hz_z, tag = "ESCAPE: " .. tostring(esc_name), col = COL_ESC, t = t_now}
						D.active = true; return true
					end
				end
				stall_streak.yield_hazard = q.primary
				stall_streak.yield_until = t_now + (def.tethered and 0.70 or (heavy_or_cc and 0.25 or 0.45))
				D.state, D.last_reason = "tank", "stall_yield"
				D.last_preview = {hx = hx, hy = hy, hz = hz_z, tag = "STALL YIELD", col = COL_TANK, t = t_now}
				return false
			elseif stall_streak.n >= 2 and q.danger > 0 and q.min_tti <= 0.35 and (heavy_or_cc or q.outside_safe) then
				local used, esc_name = try_defensive_escape(hero, hpos, def, q, nil, items_allowed)
				if used then
					D.state, D.last_reason = "escape", esc_name or "escape"
					D.last_preview = {hx = hx, hy = hy, hz = hz_z, tag = "ESCAPE: " .. tostring(esc_name), col = COL_ESC, t = t_now}
					D.active = true; return true
				end
			end
		end
		if D.commit and can_walk and not D.commit.blocked then
			local cdx, cdy = D.commit.x - hx, D.commit.y - hy
			local cd = math.sqrt(cdx * cdx + cdy * cdy)
			if cd >= 12 and cd <= ((q.escape and q.escape.gaoler) and 1240 or 720) and not q.spread then
				local ok_d, clear = check_walkable(hx, hy, D.commit.x, D.commit.y, hz_z)
				local _, c_blockers = collect_enemies(hero, hpos, false, def.gt, tick_scan)
				if ok_d and clear and not segment_bodyblocked(hx,hy,D.commit.x,D.commit.y,def.hull,c_blockers) then
					local ft = face_time(hero,D.commit.x,D.commit.y,hz_z)
					local lag = WHEEL_ORDER.lag
					if q.primary and q.primary.wheel then ft,lag=D.wheel_delay(D.commit,hero,def.gt,ft,lag) end
					local cseg = HAZ.eval_segment(hx, hy, D.commit.x, D.commit.y, def.gt, def.ms, filter_fn,ft,
						{lag=lag,look=volley_window(q),other_ms=def.other_ms,forecast_hold=0.55})
					local replan = cseg.forecast_hit
					if (q.primary and q.primary.wheel) or D.commit.wheel then
						local lanes,spawns,ax,ay = collect_wheels(def.gt)
						local score = wheel_future_risk(D.commit.x,D.commit.y,def.gt+ft+cd/def.ms,def.gt,
							def.hull,lanes,spawns,ax,ay,hx,hy,ft,lag)
						replan = replan or score >= 1800
					end
					if (q.primary and q.primary.frog_fan and cseg.fan_gap and cseg.fan_gap<22)
						or (cseg.bounce_gap and cseg.bounce_gap<0) or (cseg.bounce_slack and cseg.bounce_slack<0)
						or ((q.escape or D.commit.escape) and cseg.escape_gap and cseg.escape_gap<math.min(52,def.ms*0.10)) then replan=true end
					if (cseg.pie_slack and cseg.pie_slack<0) or (cseg.blast_hit and not D.commit.corner) then replan=true end
					if meteor(q.primary) and (cseg.meteor_late or (not D.commit.corner and
						(D.commit.x-q.primary.x)^2+(D.commit.y-q.primary.y)^2 < ((q.primary.r or 275)+def.hull+HAZ.METEOR_PAD)^2)) then replan=true end
					if not replan and D.commit.corner and q.count == 1 and q.primary == D.commit.hazard and cd > 22 then
						fast_commit = {x=D.commit.x,y=D.commit.y,z=hz_z,corner=true,safe=false,t_reach=cd/def.ms+ft}
					elseif not replan and cseg.end_danger == 0 and not cseg.outside_safe and not cseg.imminent_mid
						and (not cseg.wheel_gap or cseg.wheel_gap >= 12) then
						fast_commit = {
							x = D.commit.x, y = D.commit.y, z = D.commit.z or hz_z,
							safe = true, t_reach = cd / def.ms + ft,
						}
					end
				end
			end
		end
	end

	if clock_tick < stall_streak.yield_until and not spot_sz and not q.outside_safe then
		if q.danger > 0 and q.min_tti > 0 and q.min_tti <= 0.42 and (q.max_tier >= TIER_HEAVY or q.has_cc) then
			local used, esc_name = try_defensive_escape(hero, hpos, def, q, nil, items_allowed)
			if used then
				D.state, D.last_reason = "escape", esc_name or "escape"
				D.last_preview = {hx = hx, hy = hy, hz = hz_z, tag = "ESCAPE: " .. tostring(esc_name), col = COL_ESC, t = clock_tick}
				D.active = true; return true
			end
		end
		D.state, D.last_reason = "tank", "stall_yield"
		return false
	end

	local best_pt, t_reach = nil, 99
	local resume = q.resume
	if resume and (D.commit == q.resume_from or resume.second) and q.primary and q.primary.wheel then
		best_pt, t_reach = resume, resume.t_reach
	elseif fast_commit then
		best_pt, t_reach = fast_commit, fast_commit.t_reach
	elseif can_walk then
		best_pt, t_reach = find_best_escape(hero, hpos, def, q, filter_fn, ctx, spot_sz)
		if q.outside_safe and spot_sz and not q.spread and (not best_pt or (not best_pt.safe
			and (best_pt.x-spot_sz.x)^2+(best_pt.y-spot_sz.y)^2>(spot_d-18)^2)) then
			local route=D.light_entry(hero,hpos,spot_sz,def,filter_fn)
			if route then best_pt,t_reach=route,route.t_reach end
		end
	end

	if not def.manual_roshan and predictive_intercept and q.primary and (q.primary.roshan or q.primary.label=="gaoler_shock" or q.primary.nether_pre or q.primary.guarded or q.primary.bounce or q.primary.landing or q.primary.wheel or (q.primary.sh == "capsule" and q.primary.t >= TIER_HEAVY))
		and not spotlight_drift and (not best_pt or not best_pt.safe) then
		local stay = HAZ.eval_segment(hx,hy,hx,hy,def.gt,def.ms,filter_fn)
		if not stay.outside_safe and not stay.imminent_mid and stay.end_danger == 0 then
			D.commit, D.last_reason = nil, q.primary.wheel and "wheel_wait" or (q.primary.landing and "landing_wait" or "proj_wait")
			D.state = "step"
			D.last_preview = {hx=hx,hy=hy,hz=hz_z,tag=q.primary.wheel and "WAIT: wheel" or (q.primary.landing and "WAIT: landing" or "WAIT: proj"),col=COL_LAZY,t=os.clock()}
			D.active = issue_dodge_move(hero,hpos,hx,hy,D.last_reason,true)
			return D.active
		end
	end
	if q.spread and q.danger == 0 and not spotlight_drift and (not best_pt or not best_pt.safe
		or nearest_ally_dist(q.allies,best_pt.x,best_pt.y) <= nearest_ally_dist(q.allies,hx,hy)) then
		D.state, D.commit, D.last_preview = "clear", nil, nil
		return false
	end
	if best_pt and def.manual_roshan and (best_pt.hold or not D.roshan_path(def, hx, hy, best_pt.x, best_pt.y)) then
		best_pt, t_reach, D.commit = nil, 99, nil
	end
	if q.danger > 0 and not finishing_commit and not predictive_intercept then
		local walk, blocked = best_pt, false
		if mobile_field and steering and should_break_channel(q, def) then
			local last = D.field_walk
			local key = q.primary and (q.primary.id or q.primary.label or q.primary.sh)
			if not last or def.gt < last.t or def.gt - last.t > 0.46 or last.h ~= key then
				last = {x = hx, y = hy, t = def.gt, h = key}
				D.field_walk = last
			end
			blocked = def.gt - last.t > 0.16 and (hx - last.x) ^ 2 + (hy - last.y) ^ 2 < 10 ^ 2
			if blocked or q.min_tti < t_reach + live_lat + 0.26 then walk = nil end
		end
		local walk_only = q.precaution_only and not q.outside_safe
		if not walk_only and ctx and ctx.mirana_enabled and can_walk and not rush_door and ctx_reason == "ok"
			and D.mirana_escape(hero, hpos, def, q, live_lat, walk, t_reach, ctx.mirana_enabled) then return true end
		if not walk_only and cm and D.cm_evade(hero, hpos, def, q, ctx, live_lat, walk, t_reach) then return true end
		if not walk_only and items_allowed and can_walk and not rush_door and ctx_reason == "ok"
			and D.force_escape(hero, hpos, def, q, live_lat, walk, t_reach, mobile_field) then return true end
		if not walk_only and items_allowed and can_walk and not rush_door and ctx_reason == "ok"
			and D.harpoon_escape(hero, hpos, def, q, live_lat, walk, t_reach) then return true end
		if not walk_only and items_allowed and not D.cyclone_attempted and D.wheel_lift(hero, hpos, def, q, walk) then return true end
		if mobile_field and steering and should_break_channel(q, def) and (blocked or not walk or not walk.safe)
			and D.end_field(hero, ctx, q) then return true end
	elseif mobile_field and steering and q.outside_safe and D.end_field(hero, ctx, q) then
		return true
	end
	local t_escape = t_reach + margin_s

	local incoming_ray = q.primary and q.primary.radial_ray and q.min_tti<3.3
	local urgent_shot = q.escape or HAZ.escape.urgent(q.primary) or q.primary and (q.primary.hook or q.primary.bone_windup or q.primary.rolling or q.primary.slide or q.primary.gush or q.primary.flame or q.primary.charge
		or (q.primary.ranged_shot and q.min_tti <= 0.85))
	local allow_lazy = not meteor(q.primary) and q.all_exact_tti and not incoming_ray and not urgent_shot and not (q.primary and q.primary.wheel)
	local swing_rem = (ctx and tonumber(ctx.swing_rem)) or 0
	local finish_swing = not meteor(q.primary) and not urgent_shot and not incoming_ray and (swing_rem > 0 and swing_rem <= 0.18) and not (q.primary and q.primary.wheel)
		and q.min_tti > 0 and q.min_tti > t_escape + swing_rem + 0.04
	if (allow_lazy or finish_swing) and not D.commit and not q.spread and can_walk and best_pt and best_pt.safe
		and not q.outside_safe and not spotlight_drift and not finishing_commit and not predictive_intercept
		and q.min_tti > 0 and q.min_tti < 10 and (finish_swing or q.min_tti > t_escape + 0.14) then
		local fw = math.max(0.02, q.min_tti - t_escape)
		D.state = "lazy"
		D.pending = {tti = q.min_tti, free_window = fw, pt = best_pt, label = q.primary and q.primary.label or "?"}
		shared.dc_dodger_pending = D.pending
		D.last_reason = finish_swing and "swing" or "lazy"
		last_move_x, last_move_y = nil, nil
		D.last_preview = {
			hx = hx, hy = hy, hz = hz_z, gx = best_pt.x, gy = best_pt.y, gz = best_pt.z,
			tag = string.format("LAZY %dms (DPS!)", math.floor(fw * 1000)),
			col = COL_LAZY, t = os.clock(),
		}
		return false
	end

	local has_walk_out = best_pt and best_pt.safe
	local is_tether_break = (q.primary and q.primary.break_tether) == true
	local walk_too_late = (not can_walk)
		or (not has_walk_out and ((is_tether_break and def.hp_frac < 0.55) or (not is_tether_break and (q.min_tti <= 0.35 or q.outside_safe))))
		or (def.tethered and q.min_tti > 0 and q.min_tti <= 0.45 and t_escape > q.min_tti + 0.02)
		or (q.all_exact_tti and not (has_walk_out and q.primary and q.primary.wheel) and q.min_tti > 0 and q.min_tti <= 0.38 and t_escape > q.min_tti + 0.02)

	if walk_too_late and q.danger > 0 and not finishing_commit and not predictive_intercept
		and not (q.primary and q.primary.self_host)
		and (q.max_tier >= TIER_HEAVY or q.has_cc or q.outside_safe or not can_walk) then
		local used, esc_name = try_defensive_escape(hero, hpos, def, q, best_pt, items_allowed)
		if used then
			D.state = "escape"
			D.last_reason = esc_name or "escape"
			D.last_preview = {
				hx = hx, hy = hy, hz = hz_z,
				gx = best_pt and best_pt.x or nil, gy = best_pt and best_pt.y or nil, gz = best_pt and best_pt.z or nil,
				tag = "ESCAPE: " .. tostring(esc_name), col = COL_ESC, t = os.clock(),
			}
			do
				D.active = true
				return true
			end
		end
	end

	if def.tethered and not q.outside_safe and q.max_tier < TIER_LETHAL
		and (not has_walk_out or (q.min_tti > 0 and t_reach > q.min_tti + 0.14)) then
		D.state, D.last_reason, D.commit = "tank", "tether_dps", nil
		D.last_preview = {hx = hx, hy = hy, hz = hz_z, tag = "BREAK ANCHOR", col = COL_TANK, t = os.clock()}
		return false
	end

	if can_walk and best_pt then

		if spotlight_drift and q.danger <= 0 and not q.outside_safe then
			local bdx, bdy = best_pt.x - hx, best_pt.y - hy
			if bdx * bdx + bdy * bdy < 28 * 28 then
				D.state, D.commit, D.last_preview = "clear", nil, nil
				return false
			end
		end

		if best_pt.blocked and q.primary and not urgent_step and not spot_sz and not q.outside_safe and q.count==1 then
			local repeated,recent=0,false
			for i=1,#stall_dirs do
				local s=stall_dirs[i]
				if s.source==(q.primary.id or q.primary) and clock_tick<s.until_t
					and (hx-s.x)^2+(hy-s.y)^2<=16^2
					and (best_pt.x-s.tx)^2+(best_pt.y-s.ty)^2<=18^2 then
					repeated=repeated+1
					if clock_tick-s.at<0.58 then recent=true end
				end
			end
			if repeated>=2 and recent then
				D.commit,D.last_preview=nil,nil
				D.state,D.last_reason="tank","blocked_retry_wait"
				return false
			end
		end

		local same_commit,previous = false,D.commit
		if D.commit then
			local cdx, cdy = best_pt.x - D.commit.x, best_pt.y - D.commit.y
			same_commit = (cdx * cdx + cdy * cdy <= 16 * 16)
		end
		if same_commit then
			D.commit.continuation=best_pt.continuation
		else
			local t_now = os.clock()

			local prev = D.commit
			local stationary = prev and prev.sent and prev.start_x and (hx-prev.start_x)^2 + (hy-prev.start_y)^2 < 4^2
			D.commit = {
				obs_x=hx,obs_y=hy,obs_gt=def.gt,hero=hero,stage=ctx and ctx.encounter or shared.run_stage,
				watch=immediate or spotlight_drift or q.outside_safe or
					(q.primary and (q.primary.pie_size or q.primary.label=="razor_plasmafield")),
				source=q.primary and (q.primary.id or q.primary),
				sent = stationary and prev.sent, retried = stationary and prev.retried,
				continuation=best_pt.continuation,started=def.gt,initial_dist=math.sqrt((best_pt.x-hx)^2+(best_pt.y-hy)^2),
				escape = (q.escape or HAZ.escape.urgent(q.primary) or (q.primary and (q.primary.charge or q.primary.ranged_shot or q.primary.flame or q.primary.chain_frost or q.primary.ice_shot))) and true or nil,
				wheel_row = q.primary and q.primary.wheel and not best_pt.safe,
				wheel_until = q.primary and q.primary.wheel and best_pt.safe and def.gt+math.min(1.05,t_reach+0.12) or nil,
				start_x = stationary and prev.start_x or hx, start_y = stationary and prev.start_y or hy,
				x = best_pt.x, y = best_pt.y, z = best_pt.z,
				corner = best_pt.corner, hazard = best_pt.corner and q.primary or nil, blocked=best_pt.blocked,
				wheel = q.primary and q.primary.wheel,
				jump = q.primary and q.primary.open_wounds,
				radial = q.primary and (q.primary.radial_ray or q.primary.pugna_warning or q.primary.icicle_warning) and q.primary or nil,
				finish_by = def.gt + t_reach + 0.30,
				set_t = t_now, stall_t = stationary and prev.stall_t or t_now + face_time(hero,best_pt.x,best_pt.y,hz_z) + math.min(0.10, math.max(0, live_lat - 0.06)),
				remaining = math.sqrt((best_pt.x-hx)^2+(best_pt.y-hy)^2),
			}
		end
		local tag_txt = spotlight_drift and "SPOTLIGHT"
			or (predictive_intercept and "AVOID" or "v4 STEP")
		D.last_preview = {
			hx = hx, hy = hy, hz = hz_z, gx = best_pt.x, gy = best_pt.y, gz = best_pt.z,
			tag = tag_txt, col = COL_PREVIEW, t = os.clock(),
		}
		do
			D.state = "step"
			D.active = true
			D.last_reason = best_pt.pugna_path and "pugna_arc" or best_pt.light_route and "spotlight_entry" or spotlight_drift and "spotlight_track" or (q.primary and q.primary.label or "dodge")
			if best_pt.hold then
				D.last_reason=best_pt.pugna_path and "pugna_gap" or "wheel_gap"
				if not NPC.IsRunning(hero) then return true end
			end
			D.active = issue_dodge_move(hero, best_pt, hx, hy, D.last_reason, best_pt.hold, def, filter_fn, q, ctx)

			if not D.issued_step and not same_commit then D.commit=previous end
			if not D.active and q.danger > 0 and items_allowed and not D.cyclone_attempted and not NPC.IsRunning(hero)
				and D.wheel_lift(hero, hpos, def, q, nil) then return true end
			return D.active
		end
	end

	return false
end

