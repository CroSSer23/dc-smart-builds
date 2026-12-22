local function can_cast_ab(ab, mana, t)
	if not (ab and Entity.IsAbility(ab)) then return false end
	local idx = Entity.GetIndex(ab)
	if escape_sent[idx] and t < escape_sent[idx] then return false end
	local ok_c, can = pcall(Ability.IsCastable, ab, mana)
	return ok_c and can == true
end

function D.ward_fatal(hero, ab)
	if (Ability.GetName(ab) or ""):find("^item_") then return false end
	local fight = __require("assets.dc_fight")
	return fight and fight.nether_ward and fight.nether_ward(hero, nil, ab)
end

local function mark_sent(ab, t)
	local idx = Entity.GetIndex(ab)
	escape_sent[idx] = t + 0.45
	last_escape_t = t
end

local forward_escapes = {
	{"item_dc_force_boots","push_length"}, {"item_force_boots","push_length"},
}

local function cookie_value(ab, key, fallback)
	local ok, v = pcall(Ability.GetLevelSpecialValueFor, ab, key)
	if ok and type(v) == "number" and v > 0 then return v end
	return fallback
end

local function astral_limits(ab, fallback)
	return cookie_value(ab, "min_travel_distance", 200), cookie_value(ab, "max_travel_distance", fallback or 800)
end

local function astral_escape(hero,ab,hpos,pos,dist,def,tti)
	local ms=Enum.ModifierState
	if def.tethered or (ms and ms.MODIFIER_STATE_ROOTED and NPC.HasState(hero,ms.MODIFIER_STATE_ROOTED))
		or (ms and ms.MODIFIER_STATE_SILENCED and NPC.HasState(hero,ms.MODIFIER_STATE_SILENCED))
		or (Ability.IsActivated and not Ability.IsActivated(ab)) or (Ability.IsHidden and Ability.IsHidden(ab)) then return end
	local ok,n=pcall(Ability.GetCurrentCharges,ab)
	if ok and n==0 then return end
	local cp=__require("assets.dc_fight").cast_delay(ab,0.2)
	local range=Ability.GetCastRange(ab) or 0
	local lo,hi=astral_limits(ab,range>0 and range or 800)
	if range>0 then hi=math.min(hi,range+(NPC.GetCastRangeBonus(hero) or 0)) end
	if dist<1 or math.max(lo,dist)>hi then return end
	if dist<lo then
		local k=lo/dist
		pos=Vector(hpos.x+(pos.x-hpos.x)*k,hpos.y+(pos.y-hpos.y)*k,hpos.z)
	end
	local delay=cp+face_time(hero,pos.x,pos.y,hpos.z or 0)+auto_latency()
	if tti>0 and delay>=tti then return end
	if not D.roshan_path(def,hpos.x,hpos.y,pos.x,pos.y) or not check_walkable(hpos.x,hpos.y,pos.x,pos.y,hpos.z or 0) then return end
	local land=HAZ.eval_segment(pos.x,pos.y,pos.x,pos.y,def.gt+delay,def.ms,nil,0,{hull=def.hull})
	if not land.outside_safe and land.end_danger==0 and not (land.imminent_mid or land.guarded or land.other_hit or land.wheel_hits)
		and not D.forecast_veto(pos.x,pos.y,pos.x,pos.y,def.gt+delay,def.ms,def.hull,nil,0,0) then return pos end
end

local function try_defensive_escape(hero, hpos, def, q, best_pt, items_allowed)
	if q.precaution_only and not q.outside_safe then return false end
	local t = os.clock()
	if last_escape_t > 0 and t - last_escape_t < 0.20 then return false, nil end
	local pri = q.primary
	local mana = NPC.GetMana(hero) or 0
	local tti = q.min_tti or 0
	if pri and pri.landing and pri.eta then tti = math.max(tti, pri.eta - def.gt) end

	local function cast(ab, fn, target)
		if not can_cast_ab(ab,mana,t) or D.ward_fatal(hero,ab) then return false end
		if shared.item_buff_active and shared.item_buff_active(hero,ab) then return false end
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

	if items_allowed and not (def.tethered or q.outside_safe or q.tracking_soon)
		and pri and pri.wheel and pri.ux and pri.uy and not pri.predicted
		and not (best_pt and best_pt.safe) and tti<=0.35 then
		for _,name in ipairs({"item_blink","item_arcane_blink","item_swift_blink","item_overwhelming_blink"}) do
			local ab=NPC.GetItem(hero,name,false)
			if can_cast_ab(ab,mana,t) then
				local limit=(Ability.GetCastRange(ab) or 0)-20
				local lanes,spawns=collect_wheels(def.gt,true)
				local first=math.max(420,tti*(pri.spd or 865)+def.hull+(pri.w or 70)+175)
				for _,d in ipairs({first,first+260,first+500}) do
					if d>limit then break end
					local x,y=hpos.x-pri.ux*d,hpos.y-pri.uy*d
					if D.roshan_path(def,hpos.x,hpos.y,x,y) and check_walkable(hpos.x,hpos.y,x,y,hpos.z or 0) then
						local s=HAZ.eval_segment(x,y,x,y,def.gt,def.ms,nil,0,{look=WHEEL_HORIZON})
						if s.end_danger==0 and not (s.outside_safe or s.imminent_mid or s.other_hit or s.guarded or s.wheel_hits)
							and wheel_future_risk(x,y,def.gt,def.gt,def.hull,lanes,spawns)<100
							and cast(ab,Ability.CastPosition,Vector(x,y,hpos.z)) then
							__require("assets.dc_fight").note_blink(hero,x,y)
							return true,"Blink"
						end
					end
				end
			end
		end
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
				if items_allowed then ab = NPC.GetItem(hero,name,false) end
				if can_cast_ab(ab,mana,t) and not D.ward_fatal(hero,ab) then
					local d = cookie_value(ab,key)
					if d then
						local lx,ly = hpos.x+fx*d,hpos.y+fy*d
						local clear = check_walkable(hpos.x,hpos.y,lx,ly,hpos.z or 0)
						local land = HAZ.eval_segment(lx,ly,lx,ly,def.gt,def.ms)
						if clear and D.roshan_path(def,hpos.x,hpos.y,lx,ly) and land.end_danger == 0 and not land.outside_safe and not land.imminent_mid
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
		if items_allowed and not (pri and (pri.wheel or pri.wheel_warning))
			and D.cyclone_self(hero,def,NPC.GetItem(hero,"item_wind_waker",false)) then return true,"WindWaker" end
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

local function issue_dodge_move(hero, pt, hx, hy, why, hold, def, filter_fn, forecast, ctx)
	if def and def.manual_roshan and (hold or not D.roshan_path(def, hx, hy, pt.x, pt.y)) then
		D.commit, D.last_preview = nil, nil
		return false
	end
	if not hold and forecast and def and forecast.primary and not (forecast.primary.pulverize or forecast.primary.trample) then D.note_escape(forecast.primary,def) end
	if forecast and forecast.primary and forecast.primary.chain_frost then HAZ.chain_hold = def.gt end
	if ctx and ctx.exit_shot and ctx.exit_shot(hero, def.gt, "dc_selfplay") then
		last_move_x, last_move_y = nil, nil
		return true
	end
	local player = Players and Players.GetLocal and Players.GetLocal() or nil
	if not player then return false end
	if not hold and D.try_shukuchi(hero, pt, hx, hy, def, forecast, ctx) then
		last_move_x, last_move_y = nil, nil
	end
	local t = os.clock()
	local dt = t - last_move_t

	local same_kind = last_hold == (hold == true)
	local running = NPC.IsRunning and NPC.IsRunning(hero) == true
	if last_move_x and same_kind then
		local dx, dy = pt.x - last_move_x, pt.y - last_move_y
		if dx * dx + dy * dy < 18 * 18 then

			local retry=not running and not hold and D.commit and D.commit.sent
				and not D.commit.retried and t>=D.commit.stall_t+0.14
				and (pt.x-hx)^2+(pt.y-hy)^2>32^2
			if dt < (running and 0.75 or 0.30) and not retry then return true end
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
	local hz = forecast and forecast.primary
	if D.edge and D.edge.chain then D.edge=nil end
	if not hold and def and hz and hz.chain_frost and hz.sh=="capsule" and hz.ux and hz.uy then
		local pad=(hz.w or 75)+def.hull+48
		D.edge={at=def.gt,until_t=def.gt+0.32,chain=hz,pad=pad,tx=pt.x,ty=pt.y}
		if hz.layer=="cast" then
			D.chain_exit={at=def.gt,until_t=def.gt+0.68,h=hz,hero=hero,pad=pad}
		end
	end
	if not hold and def and hz and (hz.pulverize or hz.trample) then
		D.note_escape(hz,def,hx,hy)
	end
	if not hold and def and D.lane_volley(hz) then
		D.watch_volley(hz,def.gt,hx,hy,pt.x,pt.y,face_time(hero,pt.x,pt.y,pt.z or 0),WHEEL_ORDER.lag or 0.08)
	else D.volley_path=nil end
	if not hold and D.commit then
		if D.commit.sent then D.commit.retried=true end
		D.commit.sent=true
		D.commit.wheel_sent=def and hz and hz.wheel and def.gt or nil
	elseif hold and D.commit then
		D.commit.wheel_sent=nil
	end
	if not hold and def and hz and (hz.cog_speed or hz.unicycle) then
		D.last_escape_step={hero=hero,at=def.gt,label="cog_unicycle",x=pt.x,y=pt.y}
	else D.last_escape_step=nil end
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

function D.objective_danger(hero, diff)
	if not shared.dc_dodger_native_active or (#HAZ.active_list() == 0 and #HAZ.safe_zones() == 0) then return nil end
	local p, def = Entity.GetAbsOrigin(hero), hero_defenses(hero)
	local mult = count_nearby_barrage(p.x, p.y)
	local q = HAZ.query(p.x, p.y, def.gt, function(hz, tti)
		return should_dodge(hz, tti, def, diff or 3, false, mult)
	end, 0)
	if should_break_channel(q, def) then
		return (q.primary and q.primary.label) or "unsafe"
	end
end

function D.air_tick(hero, t)
	local wind = NPC.HasModifier(hero, "modifier_wind_waker_cyclone")
	local eul = NPC.HasModifier(hero, "modifier_eul_cyclone")
	local cast = D.lift
	if cast and (hero ~= cast.hero or t < cast.at or t - cast.at > 3.1) then cast, D.lift = nil, nil end
	local mod
	if wind or eul then
		mod = NPC.GetModifier and NPC.GetModifier(hero, wind and "modifier_wind_waker_cyclone" or "modifier_eul_cyclone")
	elseif cast and (cast.wrapped or t - cast.at < 0.65) then
		for _, candidate in ipairs(NPC.GetModifiers(hero) or {}) do
			if (Modifier.GetName(candidate) or ""):find("cyclone", 1, true) then
				local ok, source = pcall(Modifier.GetAbility, candidate)
				if ok and source == cast.item then mod, cast.wrapped = candidate, true break end
			end
		end
	end
	if not wind and not eul and not mod then
		D.air = nil
		return false
	end
	if not wind then
		local ok, source = pcall(Modifier.GetAbility, mod)
		wind = ok and source and source == NPC.GetItem(hero, "item_wind_waker", false)
		if (not ok or not source) and cast and NPC.GetItem(hero, "item_wind_waker", false) == cast.item and (Ability.GetCooldown(cast.item) or 0) > 0 then wind = true end
	end
	D.commit = nil
	last_move_x, last_move_y = nil, nil
	if not wind then D.air = nil return true, "Eul" end
	local a = D.air
	if not a or a.hero ~= hero or t < a.at or t - a.at > 3.2 or t - (a.last or t) > 0.42 then
		a = {at = t, hero = hero}
		D.air = a
	end
	a.last = t
	if t < (a.next or 0) then return true, "WindWaker" end
	a.next = t + 0.085
	local ok, die = pcall(Modifier.GetDieTime, mod)
	local land = ok and type(die) == "number" and die >= t and die <= t + 3 and die or a.at + 2.5
	local p = Entity.GetAbsOrigin(hero)
	local z = p.z or 0
	if World and World.GetGroundZ then
		local valid, floor = pcall(World.GetGroundZ, p.x, p.y)
		if valid and type(floor) == "number" then z = floor end
	end
	local hull = NPC.GetHullRadius(hero) or 24
	local reach = math.min(570, math.max(0, land - t - auto_latency() - 0.05) * math.min(300, NPC.GetMoveSpeed(hero) or 300))
	local function other(h, tti)
		if h.landing and h.eta and h.eta < land - 0.18 then return false end
		if h.t_exp and h.t_exp < land - 0.14 and not h.landing then return false end
		return not (h.wheel and h.sh == "capsule") and tti <= 0.48
	end
	local function risk(x, y)
		local at = math.max(t, land - 0.14)
		local score = HAZ.query(x, y, at, other, 18, hero, hull).danger * 90
		if HAZ.wheel_impact(x, y, at, hull + 28, 0, 0, 0.68, nil, nil, true) then score = score + 1500 end
		for _, h in ipairs(HAZ.active_list()) do
			if h.bounce and h.eta and h.eta >= at and h.eta <= land + 0.5
				and (x - h.x) ^ 2 + (y - h.y) ^ 2 < ((h.r or 232) + hull + 32) ^ 2 then score = score + 900 end
		end
		return score
	end
	local here = risk(p.x, p.y)
	local x, y, score = p.x, p.y, here
	if a.x and (a.x - p.x) ^ 2 + (a.y - p.y) ^ 2 <= (reach + 24) ^ 2 and risk(a.x, a.y) == 0 then
		if (a.x - p.x) ^ 2 + (a.y - p.y) ^ 2 < 24 ^ 2 and here == 0 then
			if not NPC.IsRunning(hero) then return true, "WindWaker" end
		elseif NPC.IsRunning(hero) then return true, "WindWaker"
		else x, y, score = a.x, a.y, 0 end
	elseif here > 0 then
		for k = 1, 3 do
			local r = math.min(reach, k * 185)
			if r < 32 then break end
			for i = 0, 15 do
				local theta = i * math.pi / 8
				local cx, cy = p.x + r * math.cos(theta), p.y + r * math.sin(theta)
				local cost = risk(cx, cy)
				if cost < score then
					local valid, clear = check_walkable(p.x, p.y, cx, cy, z)
					if valid and clear then x, y, score = cx, cy, cost end
				end
			end
			if score == 0 or r == reach then break end
		end
	end
	local hold = x == p.x and y == p.y
	if hold and not a.x and not NPC.IsRunning(hero) then return true, "WindWaker" end
	local player = Players.GetLocal()
	if player and t >= (a.sent or 0) and humanizer_ready(os.clock()) then
		local accepted, result = pcall(Player.PrepareUnitOrders, player, hold and Enum.UnitOrder.DOTA_UNIT_ORDER_HOLD_POSITION or ORDER_MOVE,
			nil, Vector(x, y, z), nil, ISSUER, hero, false, false, false, true, DODGER_TAG)
		if accepted and result ~= false then
			a.sent = t + 0.145
			if hold then a.x, a.y = nil, nil else a.x, a.y = x, y end
		end
	end
	return true, "WindWaker"
end

function D.lich_step(hero, p, def, ctx, filter)
	local src, left = HAZ.lich_pull(def.gt)
	if not src or def.tethered or def.bkb_rem > left + 0.14 or (ctx and (ctx.manual_play or ctx.exit_run or ctx.exit_lane)) then return false end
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

function D.filter_order(hero, kind, target, pos, diff, context, active)
	D.prec_hit, D.why = false, nil
	local act, np = D.filter_order_core(hero, kind, target, pos, diff, context, active)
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

