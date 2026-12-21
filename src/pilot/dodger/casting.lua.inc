local function can_cast_ab(ab, mana, t)
	if not (ab and Entity.IsAbility(ab)) then return false end
	local idx = Entity.GetIndex(ab)
	if escape_sent[idx] and t < escape_sent[idx] then return false end
	local ok_c, can = pcall(Ability.IsCastable, ab, mana)
	return ok_c and can == true
end

local function mark_sent(ab, t)
	local idx = Entity.GetIndex(ab)
	escape_sent[idx] = t + 0.45
	last_escape_t = t
end

local forward_escapes = {
	{"item_dc_force_boots","push_length"}, {"item_force_boots","push_length"},
	{"mirana_leap","leap_distance"}, {"mirana_leap_dc","leap_distance"},
	{"slark_pounce","pounce_distance"}, {"slark_pounce_dc","pounce_distance"},
}

local function astral_limits(ab)
	local function read(key,fallback)
		local ok,v=pcall(Ability.GetLevelSpecialValueFor,ab,key)
		return ok and type(v)=="number" and v>0 and v or fallback
	end
	return read("min_travel_distance",200),read("max_travel_distance",800)
end

local function astral_escape(hero,ab,hpos,pos,dist,def,tti)
	local ms=Enum.ModifierState
	if def.tethered or (ms and ms.MODIFIER_STATE_ROOTED and NPC.HasState(hero,ms.MODIFIER_STATE_ROOTED))
		or (ms and ms.MODIFIER_STATE_SILENCED and NPC.HasState(hero,ms.MODIFIER_STATE_SILENCED))
		or (Ability.IsActivated and not Ability.IsActivated(ab)) or (Ability.IsHidden and Ability.IsHidden(ab)) then return end
	local ok,n=pcall(Ability.GetCurrentCharges,ab)
	if ok and n==0 then return end
	local cp=__require("assets.dc_fight").cast_delay(ab,0.2)
	local lo,hi=astral_limits(ab)
	local range=Ability.GetCastRange(ab) or 0
	if range>0 then hi=math.min(hi,range+(NPC.GetCastRangeBonus(hero) or 0)) end
	if dist>hi then return end
	if dist<lo then
		local k=lo/dist
		pos=Vector(hpos.x+(pos.x-hpos.x)*k,hpos.y+(pos.y-hpos.y)*k,hpos.z)
	end
	local delay=cp+face_time(hero,pos.x,pos.y,hpos.z or 0)+auto_latency()
	if tti>0 and delay>=tti then return end
	local land=HAZ.eval_segment(pos.x,pos.y,pos.x,pos.y,def.gt+delay,def.ms)
	if not land.outside_safe and land.end_danger==0 and not (land.imminent_mid or land.guarded or land.other_hit or land.wheel_hits)
		and not D.forecast_veto(pos.x,pos.y,pos.x,pos.y,def.gt+delay,def.ms,def.hull,nil,0,0)
		and check_walkable(hpos.x,hpos.y,pos.x,pos.y,hpos.z or 0) then return pos end
end

local function try_defensive_escape(hero, hpos, def, q, best_pt, items_allowed)
	local t = os.clock()
	if last_escape_t > 0 and t - last_escape_t < 0.20 then return false, nil end
	local pri = q.primary
	if q.precaution_only and pri and pri.precaution then return false, nil end
	local mana = NPC.GetMana(hero) or 0
	local tti = q.min_tti or 0
	if pri and pri.landing and pri.eta then tti = math.max(tti, pri.eta - def.gt) end

	local function cast(ab, fn, target)
		if not can_cast_ab(ab,mana,t) then return false end
		local ok, result
		if target then
			ok, result = pcall(fn,ab,target,false,false,true,DODGER_TAG)
		else
			ok, result = pcall(fn,ab,false,false,true,DODGER_TAG)
		end
		if not ok or result == false then return false end
		mark_sent(ab,t)
		return true
	end

	if best_pt and not q.tracking_soon and tti <= 0.38 then
		local x,y = best_pt.x,best_pt.y
		local dist = math.sqrt((x-hpos.x)^2+(y-hpos.y)^2)
		local landing = HAZ.eval_segment(x,y,x,y,def.gt,def.ms)
		if dist >= 100 and not landing.outside_safe and landing.end_danger == 0 and not landing.imminent_mid then
			local pos = Vector(x,y,best_pt.z)
			for _,nm in ipairs({"item_blink","item_arcane_blink","item_swift_blink","item_overwhelming_blink",
				"void_spirit_astral_step","void_spirit_astral_step_dc","morphling_waveform","morphling_waveform_dc",
				"faceless_void_time_walk","faceless_void_time_walk_dc"}) do
				local item = nm:sub(1,5) == "item_"
				local ab
				if item then if items_allowed then ab = NPC.GetItem(hero,nm,false) end else ab = NPC.GetAbility(hero,nm) end
				if ab and Entity.IsAbility(ab) then
					local dest
					if nm=="void_spirit_astral_step" or nm=="void_spirit_astral_step_dc" then
						dest=astral_escape(hero,ab,hpos,pos,dist,def,tti)
					elseif (Ability.GetCastRange(ab) or 0)>=dist then dest=pos end
					if dest and cast(ab,Ability.CastPosition,dest) then
						__require("assets.dc_fight").note_blink(hero,dest.x,dest.y)
						return true,item and "Blink" or nm
					end
				end
			end
		end
		local fx,fy = hero_forward(hero)
		if fx and dist > 0 and (fx*(x-hpos.x)+fy*(y-hpos.y)) > 0.90*dist then
			for i=1,#forward_escapes do
				local name,key = table.unpack(forward_escapes[i])
				local ab
				if i <= 2 then if items_allowed then ab = NPC.GetItem(hero,name,false) end else ab = NPC.GetAbility(hero,name) end
				if can_cast_ab(ab,mana,t) then
					local ok,d = pcall(Ability.GetLevelSpecialValueFor,ab,key)
					if ok and type(d) == "number" and d > 0 then
						local lx,ly = hpos.x+fx*d,hpos.y+fy*d
						local clear = check_walkable(hpos.x,hpos.y,lx,ly,hpos.z or 0)
						local land = HAZ.eval_segment(lx,ly,lx,ly,def.gt,def.ms)
						if clear and land.end_danger == 0 and not land.outside_safe and not land.imminent_mid
							and cast(ab,Ability.CastNoTarget) then return true,name end
					end
				end
			end
		end
	end
	if tti <= 0.11 and items_allowed and cast(NPC.GetItem(hero,"item_manta",false),Ability.CastNoTarget) then
		return true,"Manta"
	end
	if tti <= 0.18 then
		for _,name in ipairs({"void_spirit_dissimilate","void_spirit_dissimilate_dc"}) do
			if cast(NPC.GetAbility(hero,name),Ability.CastNoTarget) then return true,name end
		end
		if items_allowed and cast(NPC.GetItem(hero,"item_book_of_shadows",false),Ability.CastTarget,hero) then return true,"BookShadows" end
		if items_allowed and cast(NPC.GetItem(hero,"item_wind_waker",false),Ability.CastTarget,hero) then return true,"WindWaker" end
		if pri and pri.dt == "magic" and not pri.bkb and (q.max_tier >= TIER_LETHAL or q.has_cc or def.hp_frac < 0.55)
			and items_allowed and cast(NPC.GetItem(hero,"item_black_king_bar",false),Ability.CastNoTarget) then return true,"BKB" end
		if pri and pri.dt == "phys" and not pri.cc and (q.max_tier >= TIER_LETHAL or def.hp_frac < 0.50)
			and items_allowed and cast(NPC.GetItem(hero,"item_ghost",false),Ability.CastNoTarget) then return true,"Ghost" end
	end
	return false, nil
end

local function humanizer_ready(t)
	if not Humanizer then return true end

	if last_move_defer_t > 0 and (t - last_move_defer_t) >= 0.12 then
		return true
	end
	if Humanizer.OrdersCanBeCastedThisTick then
		local ok, n = pcall(Humanizer.OrdersCanBeCastedThisTick)
		if ok and type(n) == "number" and n <= 0 then return false end
	end
	if Humanizer.IsSafeToCastOrder then
		local ok, safe = pcall(Humanizer.IsSafeToCastOrder)
		if ok and safe == false then return false end
	end
	return true
end

local function issue_dodge_move(hero, pt, hx, hy, why, hold, def, filter_fn)
	local player = Players and Players.GetLocal and Players.GetLocal() or nil
	if not player then return false end
	local t = os.clock()
	local dt = t - last_move_t

	local same_kind = last_hold == (hold == true)
	local running = NPC.IsRunning and NPC.IsRunning(hero) == true
	if last_move_x and same_kind then
		local dx, dy = pt.x - last_move_x, pt.y - last_move_y
		if dx * dx + dy * dy < 18 * 18 then

			local c=D.commit
			local retry=not hold and c and c.sent and not c.retried and
				((not running and c.jump) or (c.watch and pt.safe and not c.progress))
				and t>=c.stall_t+0.14
			local advancing=c and c.watch and c.progress and t-c.stall_t<=0.10
			if dt < ((running or advancing) and 0.75 or 0.30) and not retry then return true end
		elseif dt < 0.095 then

			if hold or not pt.safe then return true end
			local turn = face_time(hero, last_move_x, last_move_y, pt.z or 0)
			local old = HAZ.eval_segment(hx,hy,last_move_x,last_move_y,def.gt,def.ms,filter_fn,turn,WHEEL_ORDER)
			if not old.outside_safe and not old.imminent_mid and old.end_danger == 0 then return true end
		end
	end

	if not humanizer_ready(t) then
		if last_move_defer_t == 0 then last_move_defer_t = t end
		return true
	end
	last_move_defer_t = 0
	local kind = hold and Enum.UnitOrder.DOTA_UNIT_ORDER_HOLD_POSITION or ORDER_MOVE
	local dest = hold and Vector(0,0,0) or Vector(pt.x, pt.y, pt.z or 0)
	local ok, err = pcall(Player.PrepareUnitOrders, player, kind, nil, dest, nil, ISSUER, hero, false, false, false, true, DODGER_TAG)
	if not ok or err == false then
		if Log and Log.Write then Log.Write("[DC-Dodger] PrepareUnitOrders ERR: " .. tostring(err)) end
		return false
	end
	if not hold and D.commit then

		if D.commit.sent then D.commit.retried=true end
		D.commit.sent=true
	end
	D.issued_step = true
	D.step_order, D.step_dest = kind, dest
	last_hold = hold == true
	last_move_t = t
	last_move_x, last_move_y = pt.x, pt.y
	if Log and Log.Write and (t - last_move_log_t >= 0.30) then
		last_move_log_t = t
		local d = (hx and hy) and math.sqrt((pt.x - hx) ^ 2 + (pt.y - hy) ^ 2) or 0
		Log.Write(string.format("[DC-Dodger] STEP (%.0f,%.0f)->(%.0f,%.0f) d=%.0f run=%s why=%s",
			hx or 0, hy or 0, pt.x, pt.y, d, running and "1" or "0", tostring(why or "")))
	end
	return true
end

local function count_nearby_barrage(hx, hy)
	local n = 0
	local list = HAZ.active_list()
	for i = 1, #list do
		local h = list[i]
		if h.barrage and h.x and h.y then
			local dx, dy = h.x - hx, h.y - hy
			if dx * dx + dy * dy <= 850 * 850 then
				n = n + 1
				if n >= 4 then return 4 end
			end
		end
	end
	return n
end

local function wheel_barrage(hx,hy,t,horizon)
	local count=0
	for _,h in ipairs(HAZ.active_list()) do
		if h.wheel and h.x then
			local pending=h.sh=="wheel_proj" and h.t0 and t-h.t0<2.8
			if h.sh=="capsule" and h.spd and h.t0 then
				local front=(hx-h.x)*h.ux+(hy-h.y)*h.uy-(t-h.t0)*h.spd
				pending=front>=-160 and front<=h.spd*(horizon or 2.15)
			end
			if pending then
				count=count+1
				if count>=3 then return true end
			end
		end
	end
	return false
end

function D.forecast_veto(hx,hy,x,y,t,ms,hull,filter,turn,lag)
	local dx,dy=x-hx,y-hy
	for _,h in ipairs(HAZ.active_list()) do
		if h.sh=="wheel_proj" and h.x and h.y then
			local lane=HAZ.wheel_forecast(h,t)
			if lane and (not filter or filter(lane,lane.t0-t)) and HAZ.forecast_crossing(lane,hx,hy,dx,dy,
				t,turn,math.sqrt(dx*dx+dy*dy)/ms,hull,lag,0.55) then return true end
		end
	end
	return false
end

local function order_segment(hx,hy,x,y,def,filter,turn)
	local seg=HAZ.eval_segment(hx,hy,x,y,def.gt,def.ms,filter,turn,WHEEL_ORDER)
	if seg.wheel_hits or seg.imminent_mid then return seg end
	if D.forecast_veto(hx,hy,x,y,def.gt,def.ms,def.hull,filter,turn,WHEEL_ORDER.lag) then seg.wheel_hits=1 end
	return seg
end

function D.engage_shield(h, ctx, def)
	if h.precaution and D.prec_free_until and def.gt < D.prec_free_until then return true end
	return ctx and ctx.attack_shields and def.hp_frac >= 0.55 and h.sh == "moving_unit"
		and h.ability_name == "dark_carnival_sven_automaton_warcry_orbit"
end

function D.breakout_clear(hero,dest,ctx)
	local enabled,mobile=check_context(hero,ctx)
	if not enabled or not mobile then return false end
	local p,def=Entity.GetAbsOrigin(hero),hero_defenses(hero)
	local barrage=count_nearby_barrage(p.x,p.y)
	local function filter(h,tti)
		return h.sh~="tracking" and not D.engage_shield(h,ctx,def) and should_dodge(h,tti,def,ctx and ctx.diff or 3,false,barrage)
	end
	local seg=order_segment(p.x,p.y,dest.x,dest.y,def,filter,face_time(hero,dest.x,dest.y,p.z))
	return seg.end_danger==0 and not (seg.imminent_mid or seg.wheel_hits or seg.bounce
		or seg.guarded or seg.outside_safe or seg.other_hit)
end

function D.lich_step(hero, p, def, ctx, filter)
	local src, left = HAZ.lich_pull(def.gt)
	if not src or def.tethered or def.bkb_rem > left + 0.14 or (ctx and (ctx.exit_x or ctx.rush_door)) then return false end
	local dx, dy = p.x - src.x, p.y - src.y
	local dist = math.sqrt(dx * dx + dy * dy)
	if dist < 1 or dist > 1700 then return false end
	local _, blockers = collect_enemies(hero, p, false, def.gt, tick_scan)
	local step = math.min(355, math.max(110, def.ms * (left + 0.12)))
	local ux, uy = dx / dist, dy / dist
	for _, a in ipairs({0, 0.64, -0.64, 1.14, -1.14}) do
		local c, s = math.cos(a), math.sin(a)
		local x, y = p.x + step * (ux * c - uy * s), p.y + step * (uy * c + ux * s)
		local ok, clear = check_walkable(p.x, p.y, x, y, p.z)
		if ok and clear and not segment_bodyblocked(p.x, p.y, x, y, def.hull, blockers) then
			local seg = HAZ.eval_segment(p.x, p.y, x, y, def.gt, def.ms, filter, face_time(hero, x, y, p.z), WHEEL_ORDER)
			if seg.end_danger == 0 and not (seg.guarded or seg.imminent_mid or seg.other_hit or seg.wheel_hits
				or seg.bounce or seg.blast_hit or seg.landing or seg.outside_safe) then
				D.commit, D.state, D.last_reason = nil, "step", "lich_impending_gaze"
				D.active = issue_dodge_move(hero, {x = x, y = y, z = p.z, safe = true}, p.x, p.y, D.last_reason, false, def, filter)
				return D.active
			end
		end
	end
	return false
end

function D.filter_order(hero, kind, target, pos, diff, context)
	D.prec_hit, D.why = false, nil
	local act, np = D.filter_order_core(hero, kind, target, pos, diff, context)
	if kind == ORDER_ATK then
		local now = gt_now()
		if act == "block" and D.prec_hit then
			if not D.prec_block_t or now - (D.prec_last or now) > 0.6 then D.prec_block_t = now end
			D.prec_last = now
			if now - D.prec_block_t >= 2.5 then D.prec_free_until, D.prec_block_t = now + 3.0, nil end
		elseif act ~= "block" then
			D.prec_block_t = nil
		end
	end
	return act, np
end

