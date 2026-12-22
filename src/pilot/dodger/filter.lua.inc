function D.filter_order_core(hero, kind, target, pos, diff, context, active)
	if shared.auto_dodge_v4 and not shared.auto_dodge_v4:Get() then return "allow", pos end
	if not check_context(hero, context) then return "allow", pos end
	if kind ~= ORDER_MOVE and kind ~= ORDER_AMOVE and kind ~= ORDER_ATK then return "allow", pos end
	local ok_hp, hpos = pcall(Entity.GetAbsOrigin, hero)
	if not (ok_hp and hpos) then return "allow", pos end
	local hx, hy, hz_z = hpos.x, hpos.y, hpos.z or 0

	local def = hero_defenses(hero)
	local rush_door = context and context.rush_door == true
	local b_mult = count_nearby_barrage(hx, hy)
	local function filter_fn(hz, tti)
		if hz.sh == "tracking" then return false end
		if D.engage_shield(hz,context,def) then return false end
		local want = should_dodge(hz, tti, def, diff or 3, rush_door, b_mult, context)
		if want and hz.precaution then D.prec_hit = true end
		return want
	end

	local inside = HAZ.query(hx, hy, def.gt, filter_fn)
	if not rush_door and kind ~= ORDER_MOVE and HAZ.light_handoff(def.gt) then return "block", nil end

	local dest_x, dest_y, dest_z = nil, nil, hz_z
	if kind == ORDER_ATK and target and Entity.IsEntity(target) then
		local ok_tp, tp = pcall(Entity.GetAbsOrigin, target)
		if not (ok_tp and tp) then return "allow", pos end
		local atk_r = ((NPC.GetAttackRange and NPC.GetAttackRange(hero)) or 180)
			+ (NPC.GetAttackRangeBonus and NPC.GetAttackRangeBonus(hero) or 0)

		local dx, dy = tp.x - hx, tp.y - hy
		if dx * dx + dy * dy <= math.max(1, atk_r + melee_hulls(hero, target) - 8) ^ 2 then
			if not D.light_attack_ok(hero, nearest_spotlight(hx, hy), hx, hy) then D.why = "light_atk" return "block", nil end
			if inside.primary and (inside.primary.ravage or meteor(inside.primary) or inside.primary.ice_aim or inside.primary.spire or inside.primary.frost_aura or inside.primary.wheel
				or (inside.primary.guarded and inside.primary.sh=="capsule")) then return "block",nil end
			return "allow", pos
		end
		local dl = math.sqrt(dx * dx + dy * dy)
		local step_d = math.min(dl, math.max(32, dl - atk_r + 25))
		dest_x = hx + (dx / dl) * step_d
		dest_y = hy + (dy / dl) * step_d
		dest_z = tp.z or hz_z
	elseif pos then
		dest_x, dest_y, dest_z = pos.x, pos.y, pos.z or hz_z
	else
		return "allow", pos
	end

	local cog=tostring((context and context.encounter) or shared.run_stage):find("cogliacci",1,true)
	if inside.danger<=0 and not rush_door and not (context and (context.exit_x or (context.kiting and kind~=ORDER_ATK))) then
		if (cog or (context and context.is_boss)) and wheel_barrage(hx,hy,def.gt) then D.why = "wheel" return "block",nil end
	end
	if not rush_door and D.returns_to_hazard(hero,hpos,dest_x,dest_y,def,filter_fn) then return "block",nil end
	if (kind==ORDER_ATK or kind==ORDER_AMOVE) and HAZ.ball_ahead(hx,hy,dest_x,dest_y,def.gt,def.ms,
		def.hull,face_time(hero,dest_x,dest_y,hz_z),WHEEL_ORDER.lag) then return "block",nil end
	local light = nearest_spotlight(hx,hy)
	if light then

		if kind==ORDER_ATK or kind==ORDER_AMOVE then D.why = "light_atk" return "block",nil end
		local radius = light_core(light, hero)
		local dt = math.min(0.55,math.sqrt((dest_x-hx)^2+(dest_y-hy)^2)/def.ms+0.12)
		local rx,ry = dest_x-light.x,dest_y-light.y
		if rx*rx+ry*ry>radius^2 or (rx-(light.vx or 0)*dt)^2+(ry-(light.vy or 0)*dt)^2>radius^2 then
			D.why = "light"
			return "block",nil
		end
	end
	if inside.danger > 0 then

		if kind == ORDER_ATK then D.why = "atk" return "block", nil end
		if not inside.live_area and not (inside.primary and (inside.primary.wheel or inside.primary.nether_pre or inside.primary.guarded or inside.primary.pie_size or inside.primary.whoopie or inside.primary.ranged_shot)) then return "allow", pos end
	end
	local dx, dy = dest_x - hx, dest_y - hy
	local dl = math.sqrt(dx * dx + dy * dy)
	if dl < 1 then return "allow", pos end

	local check_d = math.min(dl, kind == ORDER_ATK and 1200 or math.max(200, math.min(480, def.ms*0.75)))
	if inside.primary and (inside.primary.nether_pre or inside.primary.landing == "smash" or inside.primary.pie_size) then

		check_d = math.min(dl,math.max(check_d,2*(inside.primary.r+def.hull)+1))
	end
	if HAZ.infest_zones and next(HAZ.infest_zones) then check_d=math.min(dl,1200) end
	if inside.live_area then
		check_d=math.min(dl,math.max(check_d,2*((inside.live_area.r or 0)+def.hull)+1))
	end
	local cx, cy = hx + (dx / dl) * check_d, hy + (dy / dl) * check_d
	local seg = order_segment(hx,hy,cx,cy,def,filter_fn,face_time(hero,cx,cy,hz_z))
	local imminent = seg.live_area or seg.blast_hit or (kind == ORDER_ATK and seg.other_hit) or seg.bounce or seg.guarded or seg.wheel_hits or seg.outside_safe or seg.imminent_mid or (seg.end_danger > 0 and (seg.end_tti or 0) <= 0.55)
	if seg.jelly_slack then
		if kind~=ORDER_MOVE then return "block",nil end
		if not imminent and not D.jelly_path(hero,hpos,dest_x,dest_y,def,filter_fn) then return "block",nil end
	end

	local unsafe_return = false
	if #stall_dirs>0 and not rush_door and not light and inside.danger<=0 and not inside.outside_safe
		and seg.max_tier>=TIER_HEAVY and (seg.imminent_mid or seg.end_danger>0) then
		local _,back = stall_lane(hx,hy,cx-hx,cy-hy,check_d,os.clock())
		unsafe_return = back
	end
	if not unsafe_return and (not imminent or (kind ~= ORDER_ATK and dl < 30 and not seg.live_area and not seg.blast_hit and not seg.bounce and not seg.guarded and not seg.landing and not seg.wheel_hits)) then
		return "allow", pos
	end
	if kind==ORDER_MOVE and seg.first_hit and seg.first_hit.jelly and not light and
		D.jelly_path(hero,hpos,dest_x,dest_y,def,filter_fn) then return "allow",pos end

	local ux, uy = dx / dl, dy / dl
	local best_sx, best_sy, best_side
	local best_sc = -math.huge
	local enemies, blockers, close_melee, _, pack_info = collect_enemies(hero, hpos, false, def.gt)
	local is_boss_f = (context and context.is_boss) == true
	local kiting_f = (context and context.kiting) == true
	local atk_r_h = (context and context.attack_range) or (NPC.GetAttackRange and NPC.GetAttackRange(hero)) or 180
	local is_ranged_h = (NPC.IsRanged and NPC.IsRanged(hero)) == true or atk_r_h >= 320
	if active and not light and inside.danger==0 and not (rush_door or seg.wheel_hits or seg.bounce or seg.blast_hit)
		and D.keep_sidestep(active,hero,hpos,dest_x,dest_y,def,blockers,filter_fn) then
		return "reuse",active.pos
	end
	local angles = (seg.blast_hit or seg.landing) and {0.55,-0.55,0.95,-0.95,1.30,-1.30,1.57,-1.57,1.92,-1.92}
		or (seg.guarded or seg.wheel_hits) and {0.55,-0.55,0.95,-0.95,1.30,-1.30,1.57,-1.57}
		or (seg.imminent_mid and {0.70,-0.70,1.15,-1.15,1.55,-1.55} or {0.90,-0.90,1.50,-1.50})
	for _, ang in ipairs(angles) do
		local ca, sa = math.cos(ang), math.sin(ang)
		local rx, ry = ux * ca - uy * sa, ux * sa + uy * ca
		local step = (seg.blast_hit or seg.landing) and math.min(380,math.max(185,check_d)) or 185
		local sx, sy = hx + rx * step, hy + ry * step
		local ok_d, ok_l = check_walkable(hx, hy, sx, sy, hz_z)
		if ok_d and ok_l and not segment_bodyblocked(hx,hy,sx,sy,def.hull,blockers) then
			local sseg = order_segment(hx,hy,sx,sy,def,filter_fn,face_time(hero,sx,sy,hz_z))
			if not (sseg.guarded or sseg.wheel_hits or sseg.blast_hit or sseg.bounce or sseg.imminent_mid or sseg.outside_safe) and sseg.end_danger==0
				and not (D.chain_exit and not rush_door and D.chain_return(hero,hpos,sx,sy,def,filter_fn)) then
				local cpen = seg.wheel_hits and D.melee_pressure(sx,sy,enemies,def.hp_frac)
					or creep_crowd_penalty(sx, sy, hx, hy, enemies, is_ranged_h, def.hp_frac, pack_info, kiting_f, is_boss_f)
				local sc = 200 - math.abs(ang) * 100 + cpen * 0.45
				if sseg.wheel_gap then sc = sc - (HAZ.WHEEL_GAP-sseg.wheel_gap)*5 end
				if def.gt < detour_until and ang*detour_side > 0 then sc = sc + 85 end
				if seg.guarded or seg.landing or seg.blast_hit then

					local nx,ny = dest_x-sx,dest_y-sy
					local frac = math.min(1,step/math.max(1,math.sqrt(nx*nx+ny*ny)))
					local arrive=def.gt+face_time(hero,sx,sy,hz_z)+step/def.ms
					local next_leg = HAZ.eval_segment(sx,sy,sx+nx*frac,sy+ny*frac,arrive,def.ms,filter_fn,0.10,WHEEL_ORDER)
					if next_leg.guarded or next_leg.landing or next_leg.blast_hit then sc = sc - 180 end
				end
				if sc > best_sc then best_sc = sc; best_sx, best_sy = sx, sy; best_side = ang end
			end
		end
	end
	if best_sx then

		if best_sc < -420 and kind ~= ORDER_ATK and not seg.live_area and not seg.blast_hit and not seg.guarded and seg.max_tier < TIER_LETHAL and not seg.wheel_hits and not seg.landing then
			return "allow", pos
		end
		detour_side, detour_until = best_side, def.gt + 0.38
		return "redirect", Vector(best_sx, best_sy, dest_z)
	end

	if seg.live_area or unsafe_return or seg.blast_hit or seg.bounce or seg.guarded or seg.outside_safe or (kind == ORDER_ATK and seg.other_hit) then return "block", nil end
	if (seg.landing or seg.wheel_hits or (seg.imminent_mid and seg.max_tier >= TIER_HEAVY))
		and not rush_door and (seg.wheel_hits or (close_melee or 0) < 2) then
		return "block", nil
	end
	return "allow", pos
end

function D.force_escape(hero, pos, def, q, lat, walk, walk_time, field)
	local h = q.primary
	local ms = Enum.ModifierState
	if not h or h.sh == "tracking" or h.self_host or h.infest or def.tethered
		or (h.t < TIER_HEAVY and not h.cc) or q.tracking_soon
		or (NPC.IsChannellingAbility(hero) and not field)
		or (ms and ms.MODIFIER_STATE_MUTED and NPC.HasState(hero, ms.MODIFIER_STATE_MUTED))
		or NPC.HasModifier(hero, "modifier_item_forcestaff_active")
		or NPC.HasModifier(hero, "modifier_item_force_staff_active") then return false end
	local t = os.clock()
	local staff = NPC.GetItem(hero, "item_force_staff", false)
	if not staff or (D.force_next and def.gt < D.force_next and def.gt > D.force_next - 1.6)
		or (last_escape_t > 0 and t - last_escape_t < 0.20) or not can_cast_ab(staff, NPC.GetMana(hero), t)
		or (shared.item_buff_active and shared.item_buff_active(hero, staff)) then return false end
	local fx, fy = hero_forward(hero)
	if not fx then return false end
	local length = cookie_value(staff, "push_length", 600)
	local flight = cookie_value(staff, "push_time", 0.5)
	if length < 100 or length > 1800 or flight < 0.05 or flight > 1.5 then return false end
	local start = lat + math.max(0, Ability.GetCastPoint(staff, false) or 0)
	local eta = q.min_tti or 0
	if h.landing and h.eta and q.count == 1 then eta = math.max(eta, h.eta - def.gt) end
	local dot = h.sh == "zone" or h.acid_pool or h.burn or h.ability_name == "dark_carnival_flamethrower"
	if not dot and (eta <= start + 0.035 or eta > 1.35) then return false end
	local stuck = stall_streak.n > 0 and t - stall_streak.last_t < 0.45
	if not stuck and walk and walk.safe and (walk_time or 99) + lat + 0.08 <= (eta > 0 and eta or flight) then return false end
	local x, y = pos.x + fx * length, pos.y + fy * length
	if not D.roshan_path(def, pos.x, pos.y, x, y) then return false end
	local traversable, clear = check_walkable(pos.x, pos.y, x, y, pos.z)
	if not traversable or not clear then return false end
	local function avoid(hz) return hz.sh ~= "tracking" end
	local arrival = def.gt + start + flight
	if not HAZ.landing_in_light(x, y, start + flight) then return false end
	local land = HAZ.query(x, y, arrival, avoid, 24)
	if land.danger > 0 or land.outside_safe then return false end
	local later = HAZ.query(x, y, arrival + 0.24, avoid, 24)
	if later.danger > 0 or later.outside_safe then return false end
	local seg = HAZ.eval_segment(pos.x, pos.y, x, y, def.gt, length / flight, avoid, start)
	if seg.imminent_mid or seg.end_danger > 0 or seg.outside_safe or seg.meteor_late or seg.wheel_hits then return false end
	if eta > 0 and eta < 2 then
		local fraction = math.min(1, (eta - start - 0.035) / flight)
		if fraction <= 0 then return false end
		local at = HAZ.query(pos.x + fx * length * fraction, pos.y + fy * length * fraction, def.gt + eta, avoid, 15)
		if at.danger > 0 or at.outside_safe then return false end
	end
	local enemies, blockers = collect_enemies(hero, pos, false, def.gt, tick_scan)
	if segment_bodyblocked(x - fx * 22, y - fy * 22, x, y, def.hull, blockers) then return false end
	local near = 0
	for _, u in ipairs(enemies or {}) do
		if (x - u.x) ^ 2 + (y - u.y) ^ 2 < 190 ^ 2 then near = near + 1 end
	end
	if near >= 3 then return false end
	local ok, sent = pcall(Ability.CastTarget, staff, hero, false, false, true, DODGER_TAG)
	if not ok or sent == false then return false end
	mark_sent(staff, t)
	D.force_next, D.cm_until = def.gt + math.max(0.9, start + flight + 0.3), arrival + 0.04
	D.commit, D.pending, D.active, D.issued_step, D.state = nil, nil, true, true, "escape"
	D.last_reason = "force_staff"
	D.last_preview = {hx = pos.x, hy = pos.y, hz = pos.z, gx = x, gy = y, gz = pos.z, tag = D.last_reason, col = COL_ESC, t = t}
	last_move_x, last_move_y = nil, nil
	return true
end

function D.mirana_stop(hero, q, def)
	local h = q.primary
	local urgent = q.outside_safe or (h and not q.precaution_only and (q.danger or 0) > 0
		and (q.min_tti or 99) <= 0.95 and (q.has_cc or (q.max_tier or h.t or 0) >= TIER_HEAVY
			or h.bounce or h.wheel or h.hook or h.finale_center or h.whip
			or (h.dmax or 0) >= (Entity.GetHealth(hero) or 1) * 0.25))
	if not urgent and NPC.IsChannellingAbility(hero) then urgent = HAZ.finale_channel_unsafe(hero, def.gt) end
	if not urgent or (D.mirana_stopped and def.gt >= D.mirana_stopped and def.gt - D.mirana_stopped < 0.22) then return false end
	local cast = false
	for _, key in ipairs({"mirana_starfall_dc", "mirana_starfall", "mirana_arrow", "mirana_arrow_dc", "mirana_solar_flare", "mirana_solar_flare_dc"}) do
		local a = NPC.GetAbility(hero, key)
		if a and Entity.IsAbility(a) and not Ability.IsHidden(a)
			and (Ability.IsInAbilityPhase(a) or (key:find("starfall", 1, true) and NPC.IsChannellingAbility(hero)
				and (not Ability.IsChannelling or Ability.IsChannelling(a)))) then cast = true break end
	end
	if not cast then return false end
	local player = Players.GetLocal()
	if not player or Player.PrepareUnitOrders(player, Enum.UnitOrder.DOTA_UNIT_ORDER_STOP, nil, Vector(0, 0, 0), nil,
		ISSUER, hero, false, false, false, true, DODGER_TAG) == false then return false end
	D.mirana_stopped, D.commit, D.pending, last_move_x, last_move_y = def.gt, nil, nil, nil, nil
	D.state, D.last_reason, D.active, D.issued_step = "escape", "stop_mirana", true, true
	return true
end

function D.mirana_escape(hero, pos, def, q, lat, walk, walk_time, allow)
	local h = q.primary
	local ms = Enum.ModifierState
	if not allow or not h or q.precaution_only or h.sh == "tracking" or h.self_host or h.infest or def.tethered
		or q.tracking_soon or NPC.IsChannellingAbility(hero)
		or NPC.HasState(hero, ms.MODIFIER_STATE_SILENCED) or NPC.HasState(hero, ms.MODIFIER_STATE_ROOTED) then return false end
	local fx, fy = hero_forward(hero)
	if not fx then return false end
	local t = os.clock()
	if last_escape_t > 0 and t - last_escape_t < 0.20 then return false end
	local ab
	for _, key in ipairs({"mirana_leap_dc", "mirana_leap"}) do
		local a = NPC.GetAbility(hero, key)
		if a and Entity.IsAbility(a) and not Ability.IsHidden(a) and Ability.GetLevel(a) > 0
			and (not Ability.IsActivated or Ability.IsActivated(a) ~= false) then ab = a break end
	end
	if not ab or not allow(ab) or not can_cast_ab(ab, NPC.GetMana(hero), t) or D.ward_fatal(hero, ab) then return false end
	local start = lat + math.max(0, Ability.GetCastPoint(ab, false) or 0)
	local len = cookie_value(ab, "leap_distance", 650)
	local speed = cookie_value(ab, "leap_speed", 1300)
	local flight = len / speed
	if len < 100 or len > 1800 or flight < 0.05 or flight > 1.3 then return false end
	local eta = q.min_tti or 0
	if h.landing and h.eta and q.count == 1 then eta = math.max(eta, h.eta - def.gt) end
	local dot = h.sh == "zone" or h.acid_pool or h.burn or h.ability_name == "dark_carnival_flamethrower"
	if not dot and (eta <= start or eta > 1.35) then return false end
	local stalled = stall_streak.n > 0 and t - stall_streak.last_t < 0.45
	if walk and walk.safe and not stalled and (walk_time or 99) + lat + 0.10 < (eta > 0 and eta or flight) then return false end
	if D.last_mirana and def.gt >= D.last_mirana and def.gt - D.last_mirana < 1.35
		and not (q.has_cc or (q.max_tier or 0) >= TIER_LETHAL) then return false end
	local x, y = pos.x + fx * len, pos.y + fy * len
	local arrival = def.gt + start + flight
	local function avoid(hz) return hz.sh ~= "tracking" end
	if not check_walkable(pos.x, pos.y, x, y, pos.z) or not HAZ.landing_in_light(x, y, start + flight)
		or (shared.blocked_at and shared.blocked_at(x, y)) then return false end
	for _, dt in ipairs({0, 0.24, 0.45, math.max(0, eta - start - flight)}) do
		local land = HAZ.query(x, y, arrival + dt, avoid, 24)
		if land.danger > 0 or land.outside_safe then return false end
	end
	local saddle = NPC.HasModifier(hero, "modifier_item_dark_carnival_relic_moonstrider_saddle")
		or NPC.HasModifier(hero, "modifier_dark_carnival_relic_moonstrider_saddle")
		or NPC.GetItem(hero, "item_dark_carnival_relic_moonstrider_saddle", true)
	if not saddle then
		local seg = HAZ.eval_segment(pos.x, pos.y, x, y, def.gt, speed, avoid, start)
		if seg.imminent_mid or seg.end_danger > 0 or seg.outside_safe or seg.meteor_late or seg.wheel_hits then return false end
		if eta > 0 and eta < start + flight then
			local f = math.max(0, (eta - start - 0.035) / flight)
			local at = HAZ.query(pos.x + fx * len * f, pos.y + fy * len * f, def.gt + eta, avoid, 15)
			if at.danger > 0 or at.outside_safe then return false end
		end
	end
	local enemies, blockers = collect_enemies(hero, pos, false, def.gt, tick_scan)
	if segment_bodyblocked(x - fx * 22, y - fy * 22, x, y, def.hull, blockers) then return false end
	local near = 0
	for _, u in ipairs(enemies or {}) do
		local d2 = (x - u.x) ^ 2 + (y - u.y) ^ 2
		if d2 < 155 ^ 2 or (u.heavy and d2 < 315 ^ 2) then return false end
		if d2 < 340 ^ 2 then near = near + 1 end
	end
	if near >= 3 then return false end
	local sent
	if (Ability.GetBehavior(ab, false) or 0) & 16 ~= 0 then
		sent = Ability.CastPosition(ab, Vector(x, y, pos.z), false, false, true, DODGER_TAG)
	else
		sent = Ability.CastNoTarget(ab, false, false, true, DODGER_TAG)
	end
	if sent == false then return false end
	mark_sent(ab, t)
	D.cm_until = arrival + 0.035
	D.commit, D.pending, D.active, D.issued_step, D.state = nil, nil, true, true, "escape"
	D.last_reason, D.last_mirana = "mirana_leap", def.gt
	D.last_preview = {hx = pos.x, hy = pos.y, hz = pos.z, gx = x, gy = y, gz = pos.z, tag = D.last_reason, col = COL_ESC, t = t}
	last_move_x, last_move_y = nil, nil
	return true
end

function D.cyclone_window(ab, ally)
	local frame = 1 / 30
	if GlobalVars and GlobalVars.GetAbsFrameTime then
		local ok, dt = pcall(GlobalVars.GetAbsFrameTime)
		if ok and type(dt) == "number" and dt > 0 then frame = math.min(0.10, dt) end
	end
	local cp = ab and Ability.GetCastPoint(ab, false) or 0
	if ally then return math.max(0.12, math.min(0.35, auto_latency() + math.max(0, cp) + frame + 0.055)) end
	return math.max(0.235, math.min(0.35, auto_latency() + math.max(0, cp) + 2 * frame + 0.135))
end

function D.cyclone_self(hero, def, ab, eta)
	local gt, t = def.gt, os.clock()
	local ms = Enum.ModifierState
	if not ab or (last_escape_t > 0 and t - last_escape_t < 0.20)
		or (shared.ally_cyclone_until and gt < shared.ally_cyclone_until)
		or (shared.cyclone_until and gt < shared.cyclone_until)
		or not can_cast_ab(ab, NPC.GetMana(hero) or 0, t)
		or (Ability.IsHidden and Ability.IsHidden(ab))
		or (Ability.IsActivated and not Ability.IsActivated(ab))
		or (ms and ms.MODIFIER_STATE_MUTED and NPC.HasState(hero, ms.MODIFIER_STATE_MUTED))
		or (shared.item_buff_active and shared.item_buff_active(hero, ab))
		or (eta and eta > D.cyclone_window(ab))
		or NPC.HasModifier(hero, "modifier_eul_cyclone")
		or NPC.HasModifier(hero, "modifier_wind_waker_cyclone") then return false end
	local slotted = false
	for i = 0, 5 do if NPC.GetItemByIndex(hero, i) == ab then slotted = true break end end
	if not slotted then return false end
	D.cyclone_attempted = true
	local ok, accepted = pcall(Ability.CastTarget, ab, hero, false, false, true, DODGER_TAG)
	if not ok or accepted == false then return false end
	mark_sent(ab, t)
	D.cyclone_until, shared.cyclone_until = gt + 0.15, gt + 0.15
	D.lift = {at = gt, hero = hero, item = ab}
	D.commit = nil
	last_move_x, last_move_y = nil, nil
	D.issued_step = true
	return true
end

function D.wheel_lift(hero, p, def, q, walk)
	if not q.wheel_count or q.wheel_count < 1 then return false end
	local gt, hull = def.gt, def.hull
	local eta = HAZ.wheel_impact(p.x, p.y, gt, hull, 0, 0, 0.35)
	if not eta then return false end
	if walk and not walk.hold then
		local dx, dy = walk.x - p.x, walk.y - p.y
		local len = math.sqrt(dx * dx + dy * dy)
		if len > 1 then
			local ux, uy = dx / len, dy / len
			local delay = face_time(hero, walk.x, walk.y, p.z or 0) + WHEEL_ORDER.lag
			if NPC.IsRunning(hero) then
				local fx, fy = hero_forward(hero)
				if fx and fx * ux + fy * uy > 0.98 then delay = 0 end
			end
			local ms = math.max(1, def.ms)
			eta = HAZ.wheel_impact(p.x, p.y, gt, hull, ux * ms, uy * ms, 0.35, delay, len / ms)
			if not eta then return false end
		end
	end
	local name
	if D.cyclone_self(hero, def, NPC.GetItem(hero, "item_cyclone", false), eta) then name = "Eul"
	elseif D.cyclone_self(hero, def, NPC.GetItem(hero, "item_wind_waker", false), eta) then name = "WindWaker"
	else return false end
	D.state, D.last_reason, D.active = "escape", name, true
	D.last_preview = {hx = p.x, hy = p.y, hz = p.z, tag = "ESCAPE: " .. name, col = COL_ESC, t = os.clock()}
	return true
end

function D.wheel_pressure(pos, t)
	for _, h in ipairs(HAZ.active_list()) do
		if h.wheel and h.x and h.y and (not h.t_exp or t < h.t_exp) then
			local dt = math.max(0, t - (h.t0 or t))
			local vx, vy = h.vx or 0, h.vy or 0
			local dx, dy = h.x + vx * dt - pos.x, h.y + vy * dt - pos.y
			local speed2 = vx * vx + vy * vy
			if speed2 > 0 then
				local left = h.dist and h.dist / (h.spd or math.sqrt(speed2)) - dt or 1.25
				if left >= 0 then
					local lead = math.min(1.25, left, math.max(0, -(dx * vx + dy * vy) / speed2))
					dx, dy = dx + vx * lead, dy + vy * lead
					if dx * dx + dy * dy <= 440 ^ 2 then return true end
				end
			elseif dx * dx + dy * dy <= 880 ^ 2 then return true end
		end
	end
	return false
end

function D.primal_close(hero, t)
	if not shared.dc_dodger_native_active then return false end
	local p = Entity.GetAbsOrigin(hero)
	for _, h in ipairs(HAZ.active_list()) do
		if (h.label == "primal_trample" or h.ability_name == "dark_carnival_primal_beast_pulverize")
			and h.x and h.y and (not h.t_exp or t < h.t_exp) then
			local dx, dy = h.x - p.x, h.y - p.y
			local vx, vy = h.vx or 0, h.vy or 0
			local dt = math.min(0.85, math.max(0, -(vx * dx + vy * dy) / math.max(1, vx * vx + vy * vy)))
			if (dx + vx * dt) ^ 2 + (dy + vy * dt) ^ 2 < ((h.r or 330) + 155) ^ 2 then return true end
		end
	end
	return false
end
