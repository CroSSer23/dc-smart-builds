function D.filter_order_core(hero, kind, target, pos, diff, context)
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
		local want = should_dodge(hz, tti, def, diff or 3, rush_door, b_mult)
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
		local hulls = 0
		if not NPC.IsRanged(hero) and Entity.IsNPC(target) then hulls = (NPC.GetHullRadius(hero) or 24) + (NPC.GetHullRadius(target) or 24) end
		if dx * dx + dy * dy <= math.max(1, atk_r + hulls - 8) ^ 2 then
			if not D.light_attack_ok(hero, nearest_spotlight(hx, hy), hx, hy) then D.why = "light_atk" return "block", nil end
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
		if not inside.live_area and not (inside.primary and (inside.primary.nether_pre or inside.primary.guarded or inside.primary.pie_size or inside.primary.whoopie)) then return "allow", pos end
	end
	local dx, dy = dest_x - hx, dest_y - hy
	local dl = math.sqrt(dx * dx + dy * dy)
	if dl < 1 then return "allow", pos end

	local check_d = math.min(dl, kind == ORDER_ATK and 1200 or math.max(200, math.min(480, def.ms*0.75)))
	if inside.primary and (inside.primary.nether_pre or inside.primary.landing == "smash" or inside.primary.pie_size) then

		check_d = math.min(dl,math.max(check_d,2*(inside.primary.r+def.hull)+1))
	end
	if inside.live_area then
		check_d=math.min(dl,math.max(check_d,2*((inside.live_area.r or 0)+def.hull)+1))
	end
	local cx, cy = hx + (dx / dl) * check_d, hy + (dy / dl) * check_d
	local seg = order_segment(hx,hy,cx,cy,def,filter_fn,face_time(hero,cx,cy,hz_z))
	local imminent = seg.live_area or seg.blast_hit or (kind == ORDER_ATK and seg.other_hit) or seg.bounce or seg.guarded or seg.wheel_hits or seg.outside_safe or seg.imminent_mid or (seg.end_danger > 0 and (seg.end_tti or 0) <= 0.55)

	local unsafe_return = false
	if #stall_dirs>0 and not rush_door and not light and inside.danger<=0 and not inside.outside_safe
		and seg.max_tier>=TIER_HEAVY and (seg.imminent_mid or seg.end_danger>0) then
		local _,back = stall_lane(hx,hy,cx-hx,cy-hy,check_d,os.clock())
		unsafe_return = back
	end
	if not unsafe_return and (not imminent or (kind ~= ORDER_ATK and dl < 30 and not seg.live_area and not seg.blast_hit and not seg.bounce and not seg.guarded and not seg.landing and not seg.wheel_hits)) then
		return "allow", pos
	end

	local ux, uy = dx / dl, dy / dl
	local best_sx, best_sy, best_side
	local best_sc = -math.huge
	local enemies, blockers, close_melee, _, pack_info = collect_enemies(hero, hpos, false, def.gt)
	local is_boss_f = (context and context.is_boss) == true
	local kiting_f = (context and context.kiting) == true
	local atk_r_h = (context and context.attack_range) or (NPC.GetAttackRange and NPC.GetAttackRange(hero)) or 180
	local is_ranged_h = (NPC.IsRanged and NPC.IsRanged(hero)) == true or atk_r_h >= 320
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
			if not sseg.guarded and not sseg.wheel_hits and sseg.end_danger == 0 and not sseg.imminent_mid and not sseg.outside_safe then
				local cpen = (not seg.wheel_hits) and creep_crowd_penalty(sx, sy, hx, hy, enemies, is_ranged_h, def.hp_frac, pack_info, kiting_f, is_boss_f) or 0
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

