local function retain_landing(hz, t)
	if not hz or not hz.landing or not hz.x or not hz.y then return end

	landing_seq = landing_seq + 1
	hz.id = "landing:" .. landing_seq
	hz.src_ent, hz.pt_idx = nil, nil
	hz.layer = "landing"
	if hz.landing ~= "pie" and not is_pie_marker(hz, t) then
		local boss_nm = shared.boss_active_name
		local guard = (boss_nm and boss_nm:find("cogliacci", 1, true)) and 0.26 or 0.15
		if hz.bounce then

			hz.t_exp = math.max(t, math.min(hz.eta or t, t+0.65)) + 0.15
		else
			hz.t_exp = math.min(hz.t_exp or (t + guard), t + guard)
		end
	else
		local until_hit = hz.eta or 0
		if hz.pie_size and not hz.eta then until_hit = hz.t0 + MAX_FLIGHT end
		hz.t_exp = math.max(t, until_hit) + LANDING_PAD
	end
	active[hz.id] = hz
end

function H.lich_room()
	return tostring(shared.boss_active_name or ""):find("lich_automaton",1,true)
		or tostring(shared.run_stage or ""):find("lich_automaton",1,true)
end

function H.ice_mark(hz,r)
	if hz.landing~="marker" or hz.label~="calldown_marker" or math.abs(r-275)>3 or not H.lich_room() then return r end
	hz.icicle_warning,hz.guarded,hz.t,hz.dmax=true,true,TIER_LETHAL,1350
	hz.ability_name,hz.linger="dark_carnival_lich_automaton_icicle_bomb",0.25
	return hz.icicle_burst and 275 or 655
end

function H.on_particle_create(data)
	if not (data and data.index) then return end
	if shared.in_airlock then return end
	local fn = data.fullName or data.name
	if not fn or fn == "" then return end
	local low = fn:lower()
	if low:find("ringmaster_whip_twirl",1,true) and in_cogliacci() then
		local owner = data.entity or data.entityForModifiers
		if not owner or not is_ally_npc(owner) then whip_start = gt_now() end
		return
	end
	if pt_ignored(low) then return end
	local rule = match_rule(PARTICLE_RULES, low)
	if not rule then return end
	if rule.pat=="calldown_marker" and low:find("calldown_marker_ring",1,true)
		and tostring(shared.boss_active_name or ""):find("morphling",1,true) then return end
	if rule.nether_pre or rule.pat=="morphling_automaton_ion_shell" then
		local stem = (low:match("([^/]+)$") or low):gsub("%.vpcf_c$", ""):gsub("%.vpcf$", "")
		if stem~=rule.pat then return end
	end
	local ent = data.entity or data.entityForModifiers
	if ent and is_ally_npc(ent) then
		if not (rule.icicle_warning and H.lich_room()) then return end
		ent = nil
	end
	local shrapnel = rule.pat == "sniper_shrapnel"
	local pending_shrapnel
	if shrapnel then
		local owner = data.entityForModifiers
		if is_ally_npc(owner) or H.allied_shrapnel_thinker(owner) or H.allied_shrapnel_thinker(ent) then return end
		if low:find("shrapnel_launch", 1, true) then
			if (safe_uname(ent) or ""):find("morphling_automaton", 1, true)
				or (safe_uname(owner) or ""):find("morphling_automaton", 1, true) then H.shrapnel_launch(gt_now()) end
			return
		end
		if low:find("shrapnel_slow", 1, true) or low:find("shrapnel_impact", 1, true) then return end
		if not ent and team_has_hero("sniper") and not H.shrapnel_recent(gt_now())
			and not (safe_uname(owner) or ""):find("morphling_automaton", 1, true) then
			if not H.morph_room() then return end
			pending_shrapnel = true
		end
	end
	if rule.enemy_only then
		if ent then
			if is_ally_npc(ent) then return end
		else

			if rule.ally_hero then
				if team_has_hero(rule.ally_hero) and not shrapnel and (not shared.boss_active_name
					or (rule.pat == "muerta_calling" and not H.morph_room())) then return end
			elseif not shared.boss_active_name then
				return
			end
		end
	end

	if rule.pat == "ringmaster_innate_whoopee_cushion" and ent and safe_uname(ent) == "npc_dota_dark_carnival_whoopie_clown" then
		return
	end
	local x, y, z = nil, nil, 0
	local fx, fy = 1, 0
	if ent and Entity.IsEntity(ent) then
		local ok_p, p = pcall(Entity.GetAbsOrigin, ent)
		if ok_p and p then x, y, z = p.x, p.y, p.z end
		if rule.sh == "cone" then fx, fy = ent_forward(ent) end
	end
	local t = gt_now()
	local id = "pt:" .. tostring(data.index)
	retain_strike(active[id], t)
	retain_landing(active[id], t)

	if (rule.nether_pre and safe_uname(ent)~="npc_dota_thinker") or rule.landing == "pie" or rule.sh == "wheel_proj" or (rule.cp_pos and rule.cp_pos ~= 0) then x, y = nil, nil end
	local dly = rule.dly or 0
	local series_end
	if rule.whip then
		if whip_start and t >= whip_start and t < whip_start + 2.82 then
			dly = math.max(0, whip_start + 1.66 - t)
			series_end = whip_start + 1.66 + 2 * 0.33 + 0.50
		else
			dly = 0.47
		end
	end
	local is_cog_marker = (rule.pat == "calldown_marker" and in_cogliacci() ~= nil)
	if is_cog_marker or rule.pat == "cogliacci_bounce_burn" then
		x,y,ent = nil,nil,nil
	end
	active[id] = {
		id = id, pt_idx = tostring(data.index), layer = "pt", sh = rule.sh,
		ability_name = rule.ability,
		burn = rule.pat=="cogliacci_bounce_burn", acid=rule.acid,
		guarded = rule.whip or rule.guarded or rule.pat=="cogliacci_bounce_burn", whip = rule.whip, series_end = series_end,
		icicle_warning=rule.icicle_warning, nether_pre = rule.nether_pre, pugna_warning = rule.pugna_warning, landing = rule.landing, wheel = (rule.sh == "wheel_proj") or (rule.wheel == true),
		t = is_cog_marker and TIER_LETHAL or rule.t, dt = rule.dt or "magic",
		bkb = rule.bkb == true, cc = is_cog_marker or (rule.cc == true),
		dmax = is_cog_marker and 2500 or (rule.dmax or 800),
		x = x, y = y, z = z,
		fx = fx, fy = fy, ux = 1, uy = 0, ang = rule.ang or 0.65,
		r = rule.r or 240, w = rule.w or 120, dist = rule.d or 1400,
		spd = rule.spd or 750, band = rule.band or 220,
		cp_pos = rule.cp_pos or 0,
		cp_rad = rule.cp_rad,
		cp_rad_any = rule.cp_rad_any == true,
		cp_dur = rule.cp_dur,
		cp_end = rule.cp_end,
		cp_spec = rule.cp_spec,
		cp_cone_spec = rule.cp_cone_spec,
		merge_calldown = rule.merge_calldown == true,
		static_beam = rule.static_beam == true,
		sharp_warning = rule.pat == "hoodwink_sharpshooter_range_finder",
		burn = rule.pat == "cogliacci_bounce_burn",
		follow_ent = rule.follow_ent == true,
		src_is_thinker = (ent ~= nil and safe_uname(ent) == "npc_dota_thinker"),
		exact_tti = rule.exact_tti == true,
		src_ent = ent,
		t0 = t,
		t_hit = (dly > 0 and (rule.sh == "circle" or rule.sh == "cone" or rule.sh == "wheel_proj" or rule.static_beam))
			and (t + dly) or 0,
		t_exp = series_end or t + (rule.nether_pre and dly + BLAST_TAIL or rule.ttl or 2.5),
		linger = rule.linger,
		label = short_label(fn),
	}
	if shrapnel then
		local a = active[id]
		a.ground_effect, a.pending_shrapnel = true, pending_shrapnel
		a.follow_ent = safe_uname(ent) == "npc_dota_thinker"
		if not a.follow_ent then
			local p = data.position
			a.x, a.y, a.src_ent = nil, nil, nil
			if p and (p.x ~= 0 or p.y ~= 0) then a.x, a.y, a.z = p.x, p.y, p.z or 0 end
		end
	end
	if active[id].wheel then wheel_until = t + 1.25 end
	if rule.sh == "wheel_proj" then
		if not wheel_batch or t-wheel_batch.spawn > 0.10 then
			wheel_batch = {spawn=t,n=0,lanes={},members={}}
		end
		wheel_batch.n = wheel_batch.n+1
		active[id].batch,active[id].ordinal = wheel_batch,wheel_batch.n
		wheel_batch.members[wheel_batch.n]={}
	end
	if rule.nether_pre then merge_blast(active[id]) end
	if rule.landing then update_landing(active[id], -1, {}) end
end

local function light_motion(cur,p,t)
	local dt=t-cur.vt
	if dt>=0.03 then
		local vx,vy=(p.x-(cur.sample_x or cur.x))/dt,(p.y-(cur.sample_y or cur.y))/dt
		if dt>0.60 or vx*vx+vy*vy>650^2 then
			cur.steady=nil
			cur.vx,cur.vy=0,0
		else
			local dot=cur.vx*vx+cur.vy*vy
			local same=dot>0 and dot*dot>.9999*(cur.vx^2+cur.vy^2)*(vx*vx+vy*vy)
			cur.steady=same and (cur.steady or t) or nil
			local blend=(cur.vx*vx+cur.vy*vy<=0) and 1 or 0.6
			cur.vx,cur.vy=cur.vx+(vx-cur.vx)*blend,cur.vy+(vy-cur.vy)*blend
		end
		cur.sample_x,cur.sample_y,cur.vt=p.x,p.y,t
	end
	cur.x,cur.y,cur.z=p.x,p.y,p.z or 0
end

local function update_spotlight_slot(hz, cp, p, t)
	local sid = "sp:" .. tostring(hz.pt_idx or hz.id) .. ":" .. tostring(cp)
	local pz = p.z or 0

	local near_ok = false
	if pz > 15 then
		local rx, ry = hz.ax or hero_x, hz.ay or hero_y
		if rx ~= 0 or ry ~= 0 then
			local dx, dy = (p.x or 0) - rx, (p.y or 0) - ry
			near_ok = (dx * dx + dy * dy) <= 3200 * 3200
		else
			near_ok = true
		end
	end
	if not near_ok then
		if active[sid] then
			local hold = 0.18
			for _, zone in ipairs(safe_zones) do
				if zone == active[sid] then hold = 0.60 break end
			end
			hz.handoff_t, hz.handoff_until, H.pending_light = t, t + hold, hz
			active[sid] = nil
		end
		return
	end
	H.pending_light = nil
	local cur = active[sid]
	if cur then
		light_motion(cur,p,t)
		cur.r = hz.r or cur.r or 305
		cur.t_exp = t + 1.5
	else
		active[sid] = {
			id = sid, layer = "pt", sh = "safe_zone",
			t = TIER_LETHAL, dt = "magic", bkb = false, cc = false, dmax = 2000,
			x = p.x, y = p.y, z = pz, vx = 0, vy = 0, vt = t, sample_x=p.x, sample_y=p.y,
			r = hz.r or 305,
			t0 = t, t_hit = 0, t_exp = t + 1.5,
			label = "SPOTLIGHT",
		}
	end
end

local function on_pt_cp(data)
	if not (data and data.index and data.position) then return end
	local hz = active["pt:" .. tostring(data.index)]
	if not hz then return end
	local cp = tonumber(data.controlPoint) or 0
	local p = data.position
	local t = gt_now()
	if hz.landing then
		update_landing(hz, cp, p)
		if hz.landing == "pie" or cp == 2 then return end
	end

	if hz.sh == "spotlight_arena" then
		if cp == 0 then
			hz.ax, hz.ay, hz.az = p.x, p.y, p.z or 0
		elseif cp == 7 then
			local nr = extract_radius(p, true)
			if nr then
				hz.r = nr
				local pref = "sp:" .. tostring(hz.pt_idx or hz.id) .. ":"
				for k = 1, 6 do
					local sp = active[pref .. k]
					if sp then sp.r = nr end
				end
			end
		elseif cp >= 1 and cp <= 6 then
			update_spotlight_slot(hz, cp, p, t)
		end
		return
	end

	if hz.wheel and hz.sh == "wheel_proj" or (hz.wheel and hz.layer == "pt" and hz.sh == "capsule") then
		if cp == 0 and not hz.x then
			hz.x, hz.y, hz.z = p.x, p.y, p.z or 0
			local origin=hz.batch.members[hz.ordinal]
			origin.x,origin.y=p.x,p.y
		elseif cp == 4 then
			hz.ax, hz.ay = p.x, p.y
		elseif cp == 1 then
			local vx, vy = p.x or 0, p.y or 0
			local speed = math.sqrt(vx*vx + vy*vy)
			if speed < 200 or speed > 3000 or (vx == hz.vx and vy == hz.vy) then return end
			observe_release(hz,t,vx,vy,speed)
			if hz.vx and hz.x then
				local elapsed = math.max(0,t-hz.t0)
				hz.x, hz.y = hz.x + hz.vx*elapsed, hz.y + hz.vy*elapsed
			end
			hz.vx, hz.vy, hz.spd = vx, vy, speed
			hz.ux, hz.uy = vx/speed, vy/speed
			hz.t0, hz.t_hit, hz.exact_tti = t, 0, true

			hz.t_exp = math.max(hz.t_exp,t+4.5)
			hz.dist = speed*(hz.t_exp-t)
			hz.sh = "capsule"
		end
		return
	end

	if cp == (hz.cp_pos or 0) then
		hz.x, hz.y, hz.z = p.x, p.y, p.z or hz.z or 0
		if hz.acid then H.escape.pool(active,hz) end
		if hz.nether_pre then merge_blast(hz) end

		if hz.merge_calldown then
			for oid, ohz in pairs(active) do
				if oid ~= hz.id and ohz.layer == "pt" and ohz.sh == "circle" and ohz.x and ohz.y and ohz.label == "calldown_marker" then
					local dx, dy = ohz.x - hz.x, ohz.y - hz.y
					if dx * dx + dy * dy <= 75 * 75 then
						if (hz.r or 0) > (ohz.r or 0) then ohz.r = hz.r end
						if (hz.t or 0) > (ohz.t or 0) then ohz.t = hz.t end
						if hz.cc then ohz.cc = true end
						if hz.linger and (hz.linger > (ohz.linger or 0)) then ohz.linger = hz.linger end
						if (hz.dmax or 0) > (ohz.dmax or 0) then ohz.dmax = hz.dmax end
						ohz.label, ohz.ability_name = hz.label, hz.ability_name
						if hz.icicle_warning then ohz.icicle_warning, ohz.guarded = true, true end
						active[hz.id] = nil
						return
					end
				end
			end
		elseif hz.label == "calldown_marker" then
			for oid, ohz in pairs(active) do
				if oid ~= hz.id and ohz.merge_calldown and ohz.x and ohz.y then
					local dx, dy = ohz.x - hz.x, ohz.y - hz.y
					if dx * dx + dy * dy <= 75 * 75 then
						if (ohz.r or 0) > (hz.r or 0) then hz.r = ohz.r end
						if (ohz.t or 0) > (hz.t or 0) then hz.t = ohz.t end
						if ohz.cc then hz.cc = true end
						if ohz.linger and (ohz.linger > (hz.linger or 0)) then hz.linger = ohz.linger end
						if (ohz.dmax or 0) > (hz.dmax or 0) then hz.dmax = ohz.dmax end
						hz.label, hz.ability_name = ohz.label, ohz.ability_name
						if ohz.icicle_warning then hz.icicle_warning, hz.guarded = true, true end
						active[oid] = nil
						break
					end
				end
			end
		end

		if hz.ex and hz.ey then
			local dx, dy = hz.ex - hz.x, hz.ey - hz.y
			local len = math.sqrt(dx * dx + dy * dy)
			if len > 25 then
				hz.ux, hz.uy = dx / len, dy / len
				if hz.static_beam or len > (hz.dist or 0) then hz.dist = len end
			end
		end
		return
	end

	if hz.cp_end and cp == hz.cp_end then
		hz.ex, hz.ey = p.x, p.y
		if hz.x and hz.y then
			local dx, dy = hz.ex - hz.x, hz.ey - hz.y
			local len = math.sqrt(dx * dx + dy * dy)
			if len > 25 then
				hz.ux, hz.uy = dx / len, dy / len
				if hz.static_beam then
					hz.dist = len
				elseif not hz.spec_set then
					hz.dist = len
				end
				if not hz.static_beam and (hz.spd or 0) >= 250 then
					hz.t_exp = (hz.t0 or t) + math.min(3.2, (hz.dist or len) / hz.spd + 0.18)
				end
			end
		end
		return
	end

	if hz.cp_spec and cp == hz.cp_spec then
		local sx, sy, sz = p.x or 0, p.y or 0, p.z or 0
		if sx >= 250 and sx <= 3000 then hz.spd = sx end
		if sy >= 200 and sy <= 4500 then hz.dist = sy; hz.spec_set = true end
		if sz >= 60 and sz <= 500 then hz.w = sz end
		if not hz.static_beam and (hz.spd or 0) >= 250 and (hz.dist or 0) > 25 then
			hz.t_exp = (hz.t0 or t) + math.min(3.2, hz.dist / hz.spd + 0.18)
		end
		return
	end

	if hz.cp_rad and cp == hz.cp_rad then
		local nr
		if hz.label and hz.label:find("razor_plasmafield", 1, true) then
			local ax, ay = math.abs(p.x or 0), math.abs(p.y or 0)
			if ax >= 220 and ax <= 950 and ay >= 220 and ay <= 950 then
				nr = math.max(ax, ay)
			elseif ax >= 220 and ax <= 950 then
				nr = ax
			elseif ay >= 220 and ay <= 950 then
				nr = ay
			end
		else
			nr = extract_radius(p, hz.cp_rad_any)
		end
		if nr then

			if hz.icicle_warning then
				nr = hz.icicle_burst and 275 or 655
			elseif hz.nether_pre then
				nr = math.max(nr, hz.r)
			elseif hz.label and hz.label:find("bounce_burn", 1, true) then
				nr = math.max(nr+16,215)
			elseif hz.label and hz.label:find("whip_aoe", 1, true) then
				nr = nr + 18
			elseif hz.label == "calldown_marker" and in_cogliacci() then
				if nr >= 174 and nr <= 201 then
					hz.bounce = true
					hz.ability_name = "dark_carnival_cogliacci_bounce_attack"
					nr = nr + 32
				else
					nr = nr + 20
				end
			elseif hz.label and hz.label:find("pugna_dc_decrepify_war", 1, true) then
				nr = math.max(nr, 680)
			elseif hz.label and hz.label:find("icicle_bomb", 1, true) then
				nr = math.max(nr, hz.icicle_burst and 275 or 655)
			end
			hz.r = H.ice_mark(hz,nr)
			if hz.landing then update_landing(hz, cp, p) end
		end
		return
	end

	if hz.cp_dur and cp == hz.cp_dur then
		local d = p.x or 0
		if d >= 0.30 and d <= 6.0 and math.abs(p.y or 0) <= 2 and math.abs(p.z or 0) <= 2 then
			hz.t_hit = (hz.t0 or t) + d
			hz.t_exp = math.max(hz.t_hit + 0.25, t + 0.35)
		end
		return
	end

	if hz.cp_cone_spec and cp == hz.cp_cone_spec then
		local cr, cdeg = p.x or 0, p.y or 0
		if cr >= 120 and cr <= 1400 then hz.r = cr end
		if cdeg >= 20 and cdeg <= 360 then hz.ang = math.rad(cdeg * 0.5) end
		if hz.src_ent and Entity.IsEntity(hz.src_ent) then
			hz.fx, hz.fy = ent_forward(hz.src_ent)
		end
		return
	end

	if cp == 1 and hz.sh == "cone" and hz.x then
		local is_param_tuple = (math.abs(p.z or 0) <= 1 and (p.x or 0) >= 100 and (p.x or 0) <= 1500 and (p.y or 0) >= 15 and (p.y or 0) <= 360)
		if not is_param_tuple then
			local dx, dy = (p.x or 0) - hz.x, (p.y or 0) - hz.y
			local l = math.sqrt(dx * dx + dy * dy)
			if l > 20 and l < 2400 then hz.fx, hz.fy = dx / l, dy / l end
		end
	end
end

H.on_particle_update = on_pt_cp
H.on_particle_update_fallback = on_pt_cp

