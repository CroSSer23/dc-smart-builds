function H.sven_hammer(npc,idx,np,t,kv)
	local h=H.last_hammer
	if not h or h.idx~=idx or t<h.t or t-h.t>0.75 then
		h={t=t,idx=idx,x=np.x,y=np.y}
		H.last_hammer=h
		local m=H.hammer_marker
		if m and m.x and t>=m.t0 and t-m.t0<=0.20 then H.sven_mark(m,t) end
	end
	if h.mark or active.sven_aim or not hero_ref then return true end
	local p=Entity.GetAbsOrigin(hero_ref)
	local fx,fy,known=ent_forward(npc)
	if not p or not known then return true end
	local dx,dy=p.x-h.x,p.y-h.y
	local range=dx*fx+dy*fy
	local lateral=dx*fy-dy*fx
	if range<395 or range>1800 or math.abs(lateral)>153 then return true end
	local along=math.max(500,range)
	active.sven_aim={id="sven_aim",layer="cast",sh="circle",label="hammer_aim",
		ability_name="dark_carnival_sven_automaton_storm_hammer",source_idx=idx,
		x=h.x+fx*along,y=h.y+fy*along,z=p.z or 0,r=kv.r+12,
		t=TIER_HEAVY,dt="magic",dmax=0,cc=false,precaution=true,guarded=true,
		t0=h.t,t_hit=h.t+kv.cp+along/kv.spd,t_exp=h.t+kv.cp+0.20,exact_tti=false}
	return true
end

function H.sven_mark(hz,t)
	if not hz.x or not hz.y or not hz.r or math.abs(hz.r-275)>4 then return end
	local h=H.last_hammer
	if h and (t<h.t or t-h.t>1.3 or hz.t0<h.t-0.2) then h=nil end
	if not h and not tostring(shared.boss_active_name or ""):find("sven_automaton",1,true) then return end
	local name="dark_carnival_sven_automaton_storm_hammer"
	local kv=KV_ABILITIES[name]
	hz.label,hz.ability_name,hz.t,hz.dmax="storm_hammer",name,TIER_LETHAL,kv.dmax
	hz.cc,hz.guarded,hz.hammer,hz.exact_tti=true,true,true,false
	H.hammer_marker=hz
	if not h then return end
	local d=math.sqrt((hz.x-h.x)^2+(hz.y-h.y)^2)
	if d>5200 then return end
	h.mark,hz.source_idx=true,h.idx
	active.sven_aim=nil
	local eta=h.t+kv.cp+math.max(500,d)/kv.spd
	hz.eta=math.min(hz.eta or eta,eta)
	hz.t_hit,hz.t_exp=hz.eta,hz.eta+0.19
end

function H.morph_mark(hz,t)
	if math.abs(hz.r-300)<=5 and H.shrapnel_recent(hz.t0) then
		H.shrapnel_warning(hz)
		return
	end
	local recent,r=recent_area,hz.r
	local point=recent and morph_points[recent.name]
	local fresh=recent and hz.t0>=recent.t-0.10 and t>=recent.t
	if point and fresh and t-recent.t<point.window and math.abs(r-recent.r)<=2 then
		local kv=KV_ABILITIES[recent.name]
		hz.ability_name,hz.source_idx,hz.label=recent.name,recent.idx,point.label
		hz.t,hz.guarded,hz.cc,hz.dmax=kv.t,true,kv.cc,kv.dmax
		hz.morph_delay=point.delay
		return
	end
	if hz.morph_delay then return end
	if fresh and not point and t-recent.t<2.8 and math.abs(r-recent.r)<=3 then
		hz.ability_name,hz.source_idx=recent.name,recent.idx
	elseif math.abs(r-350)<=5 or math.abs(r-450)<=5 then
		hz.ability_name=MORPH..(r<400 and "agi_adaptive_strike" or "str_adaptive_strike")
	elseif math.abs(r-360)<=3 then
		hz.ability_name=MORPH.."dark_seer_ion_shell"
	end
	if not is_morph_spell(hz.ability_name) then return end
	local shell=hz.ability_name==MORPH.."dark_seer_ion_shell"
	hz.cc,hz.t,hz.guarded=true,TIER_LETHAL,true
	hz.eta=math.max(hz.eta or 0,hz.t0+(shell and 1 or 1.4))
	hz.t_hit=hz.eta
	if not shell then
		local agi=hz.ability_name==MORPH.."agi_adaptive_strike"
		hz.label=agi and "morph_agi_strike" or "morph_str_strike"
		hz.r=math.max(hz.r,agi and 350 or 450)
	end
end

local function retain_landing(hz, t)
	if not hz or not (hz.landing or hz.shrapnel_end) or not hz.x or not hz.y then return end

	landing_seq = landing_seq + 1
	hz.id = "landing:" .. landing_seq
	hz.src_ent, hz.pt_idx = nil, nil
	hz.layer = "landing"
	if hz.shrapnel_end then
		hz.t_exp = hz.shrapnel_end
		if hz.t_exp > t then active[hz.id] = hz end
		return
	end
	if not hz.rock and hz.landing ~= "pie" and not is_pie_marker(hz, t) then
		local boss_nm = shared.boss_active_name
		local guard = (boss_nm and boss_nm:find("cogliacci", 1, true)) and 0.26 or 0.15
		if hz.eta and hz.guarded and (hz.hammer or hz.lob or is_morph_spell(hz.ability_name)) then
			hz.t_exp = math.max(t, hz.eta) + 0.18
		elseif hz.bounce then

			hz.t_exp = math.max(t, math.min(hz.eta or t, t+1.50)) + 0.34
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

function H.bubble_impact(h,arc)
	local when=math.min(h.lob and h.eta or math.huge,math.min(h.t0,arc.t0)+1.50)
	h.r,h.t,h.cc=math.max(h.r or 0,275),TIER_LETHAL,true
	h.lob,h.guarded,h.landing,h.exact_tti=true,true,"marker",false
	h.source_idx,h.ability_name=arc.source_idx,"dark_carnival_frog_mystic_bubble_lob"
	h.eta,h.t_hit,h.t_exp=when,when,when+0.20
end

local function release_particle(idx_s,hz,t)
	if hz.icicle_warning then hz.removed=t end
	active["pt:"..idx_s]=nil
	if hz.label=="elite_meteoric_target" and hz.t_hit
		and t>=hz.t_hit-0.65 and t<hz.t_hit+0.25 then
		hz.linger=hz.t_hit+0.25-t
	end
	if hz.linger and hz.x and hz.y then
		landing_seq=landing_seq+1
		hz.id,hz.pt_idx,hz.src_ent="linger:"..landing_seq,nil,nil
		hz.layer=hz.landing and "landing" or "guard"
		local deadline=t+hz.linger
		if hz.pugna_warning or hz.icicle_burst then deadline=math.min(deadline,hz.t_exp) end
		hz.t_exp,hz.linger=deadline,nil
		if deadline>t then active[hz.id]=hz end
	elseif hz.sh=="spotlight_arena" then
		if H.pending_light==hz then H.pending_light=nil end
		local prefix="sp:"..idx_s..":"
		for k=1,6 do active[prefix..k]=nil end
	elseif hz.landing or hz.shrapnel_end then
		retain_landing(hz,t)
	else
		retain_strike(hz,t)
	end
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
	local idx_s = tostring(data.index)
	local id = "pt:" .. idx_s
	H.ice_index[idx_s] = nil
	if active[id] then release_particle(idx_s, active[id], gt_now()) end
	local fn = data.fullName or data.name
	if not fn or fn == "" then return end
	local low = fn:lower()
	if low:find("ringmaster_whip_twirl",1,true) and in_cogliacci() then
		local owner = data.entity or data.entityForModifiers
		if not owner or not is_ally_npc(owner) then whip_start = gt_now() end
		return
	end
	if low:match("undead_bone_ball$") then low = low .. ".vpcf" end
	if pt_ignored(low) and not low:find("dragon_slave_trail",1,true) then return end
	local rule = match_rule(PARTICLE_RULES, low)
	if not rule then return end
	local shell = rule.pat=="morphling_automaton_ion_shell"
	local calling = rule.pat=="muerta_calling"
	local center = calling and low:find("calling_aoe",1,true)
	local morph_mark = rule.pat=="calldown_marker" and H.morph_room()
	local marker = rule.pat=="calldown_marker" and (morph_mark
		or tostring(shared.boss_active_name or ""):find("sven_automaton",1,true) or H.lich_room())
	if rule.nether_pre or shell then
		local stem = (low:match("([^/]+)$") or low):gsub("%.vpcf_c$", ""):gsub("%.vpcf$", "")
		if stem~=rule.pat and not (shell and (stem==rule.pat.."_fallback_low" or stem==rule.pat.."_fallback_mid")) then return end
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
	local at = data.position
	if shell or calling or marker then
		local owner = safe_uname(ent) or ""
		if owner~="npc_dota_thinker" and not (calling and not center and owner:find("revenant",1,true)) then
			x,y,ent = nil,nil,nil
		end
		if at and (at.x~=0 or at.y~=0 or (at.z or 0)~=0) then x,y,z = at.x,at.y,at.z end
	elseif is_cog_marker or rule.pat == "cogliacci_bounce_burn" then
		x,y,ent = nil,nil,nil
	elseif rule.pat=="dragon_slave_trail" and safe_uname(ent)~="npc_dota_thinker" then
		x,y,ent = nil,nil,nil
		if at and (at.x~=0 or at.y~=0) then x,y,z = at.x,at.y,at.z end
	end
	active[id] = {
		id = id, pt_idx = idx_s, layer = "pt", sh = rule.sh,
		ability_name = rule.ability,
		acid=rule.acid, morph_mark=morph_mark, wheel_warning=rule.wheel_warning, hook=rule.pat=="cogliacci_spotlight_hook",
		rolling=rule.rolling, born=t, rock=rule.landing=="cluster" or rule.landing=="rock" or rule.landing=="frog",
		guarded = rule.whip or rule.guarded or rule.pat=="cogliacci_bounce_burn" or rule.cp_cone_spec~=nil, whip = rule.whip, series_end = series_end,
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
		cushion = rule.pat == "ringmaster_innate_whoopee_cushion",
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
	local a = active[id]
	if rule.pat=="primal_beast_onslaught_range_finder" and in_cogliacci() then
		a.ability_name = "dark_carnival_cogliacci_unicycle_move"
		local kv = KV_ABILITIES[a.ability_name]
		a.cog_speed,a.t_hit,a.w = H.escape.ride_speed(ent),t+kv.cp,kv.r
		a.label = "cog_unicycle_guide"
		a.x,a.y,a.z = nil,nil,nil
		if at and (at.x~=0 or at.y~=0) then a.x,a.y,a.z = at.x,at.y,at.z or 0 end
	elseif rule.pat=="cogliacci_unicycle_spawn" or (rule.pat=="ringmaster_wheel_aoe" and in_cogliacci()) then
		a.wheel_ring = rule.pat=="ringmaster_wheel_aoe"
		a.bike_spawn = not a.wheel_ring
		if a.wheel_ring then a.ability_name = "dark_carnival_cogliacci_wheel_of_wonder" end
		a.r = KV_ABILITIES[a.ability_name].r
		if not a.src_is_thinker then a.x,a.y,a.z = nil,nil,nil end
		if at and (at.x~=0 or at.y~=0) then a.x,a.y,a.z = at.x,at.y,at.z or 0 end
	end
	if calling or shell or shrapnel then
		a.ground_effect, a.pending_shrapnel = true, pending_shrapnel
		a.revenant = calling and not center
		a.follow_ent = a.revenant or safe_uname(ent) == "npc_dota_thinker"
		if shrapnel and not a.follow_ent then
			a.x, a.y, a.src_ent = nil, nil, nil
			if at and (at.x ~= 0 or at.y ~= 0) then a.x, a.y, a.z = at.x, at.y, at.z or 0 end
		end
		if a.revenant then a.r = 235 end
	end
	if rule.icicle_warning then
		a.x,a.y,a.z,a.ice_idx,a.ice_speed = nil,nil,nil,idx_s,1200
		H.ice_index[idx_s] = a
	end
	if rule.pat=="frog_mystic_bubble_lob" then
		a.x,a.y,a.z = nil,nil,nil
		a.lob,a.guarded = true,true
	end
	if rule.rolling and x then a.last_x,a.last_y,a.last_t = x,y,t end
	if active[id].wheel then wheel_until = t + 1.25 end
	if rule.sh == "wheel_proj" then
		if not wheel_batch or t-wheel_batch.spawn > 0.10 then
			wheel_batch = {spawn=t,n=0,version=0,lanes={},members={}}
		end
		wheel_batch.n = wheel_batch.n+1
		active[id].batch,active[id].ordinal = wheel_batch,wheel_batch.n
		wheel_batch.members[wheel_batch.n]={}
		a.x,a.y = nil,nil
	end
	if rule.nether_pre then merge_blast(active[id]) end
	if rule.landing then update_landing(active[id], -1, {}) end
end

local function light_motion(cur,p,t)
	if not cur.vt then
		cur.sample_x,cur.sample_y,cur.vt=p.x,p.y,t
		cur.vx,cur.vy=0,0
	end
	local dt=t-cur.vt
	if dt<0.10 and cur.sample_x==p.x and cur.sample_y==p.y then
		cur.x,cur.y,cur.z=p.x,p.y,p.z or 0
		return
	end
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
			id = sid, layer = "pt", sh = "safe_zone", arena_slot = true,
			t = TIER_LETHAL, dt = "magic", bkb = false, cc = false, dmax = 2000,
			x = p.x, y = p.y, z = pz, vx = 0, vy = 0, vt = t, sample_x=p.x, sample_y=p.y,
			r = hz.r or 305,
			t0 = t, t_hit = 0, t_exp = t + 1.5,
			label = "SPOTLIGHT",
		}
	end
end

local function bind_meteor(mark,th)
	mark.thinker_key=th.id
	if th.t_hit and th.t_hit>0 then
		mark.meteor_timer=th.t_hit
		mark.t_hit=math.min(mark.t_hit,th.t_hit)
		mark.t_exp=mark.t_hit+0.25
		mark.exact_tti=th.exact_tti
	end
	mark.source_idx=th.source_idx or mark.source_idx
	active[th.id]=nil
end

function H.meteor_marker(mark,t)
	if mark.thinker_key then return end
	local closest,d2=nil,48*48
	for _,th in pairs(active) do
		if th.layer=="think" and th.meteor and t<th.t_exp then
			local dist=(mark.x-th.x)^2+(mark.y-th.y)^2
			if dist<=d2 then closest,d2=th,dist end
		end
	end
	if closest then bind_meteor(mark,closest) end
end

function H.update_beam(h)
	if h.ex and h.x then
		local a,b=h.ex-h.x,h.ey-h.y
		local length=math.sqrt(a*a+b*b)
		h.beam_ready=length>25
		if h.beam_ready then
			h.ux,h.uy=a/length,b/length
			if not h.spec_set then h.dist=length end
		end
	end
	if not h.static_beam and h.spd>=250 and h.dist>25 then
		h.t_exp=h.t0+math.min(3.2,h.dist/h.spd+0.18)
	end
end

function H.merge_landing(h)
	if h.paired then return end
	local best,dist
	for _,other in pairs(active) do
		if other~=h and other.layer=="pt" and other.x and not other.paired
			and (not h.ability_name or not other.ability_name or h.ability_name==other.ability_name)
			and ((h.merge_calldown and other.label=="calldown_marker") or (h.label=="calldown_marker" and other.merge_calldown)) then
			local d=(other.x-h.x)^2+(other.y-h.y)^2
			if d<=75^2 and (not dist or d<dist or d==dist and other.id<best.id) then best,dist=other,d end
		end
	end
	if not best then return end
	local marker,shot=h,best
	if h.merge_calldown then marker,shot=best,h end
	marker.paired,marker.label,marker.ability_name=true,shot.label,shot.ability_name
	marker.source_idx=shot.source_idx or marker.source_idx
	marker.r,marker.t=math.max(marker.r,shot.r),math.max(marker.t,shot.t)
	marker.dmax,marker.cc=math.max(marker.dmax,shot.dmax),marker.cc or shot.cc
	marker.linger=shot.linger or marker.linger
	if shot.lob then H.bubble_impact(marker,shot) end
	if shot.icicle_warning then
		marker.x,marker.y,marker.z=shot.x,shot.y,shot.z
		marker.icicle_warning,marker.guarded,marker.ice_cp5=true,true,true
		marker.t_exp=math.max(marker.t_exp,shot.t_exp)
		marker.ice_idx,marker.ice_speed,marker.ice_range=shot.ice_idx,shot.ice_speed,shot.ice_range
		marker.ice_t0,marker.ice_eta=shot.t0,shot.ice_eta
		if H.ice_index[shot.ice_idx]==shot then H.ice_index[shot.ice_idx]=marker end
		if shot.ice_start then
			marker.ice_start,marker.ice_axis,marker.ice_seen=shot.ice_start,shot.ice_axis,shot.ice_seen
			marker.icicle_burst,marker.r,marker.ice_id,marker.t_exp=true,275,shot.ice_id,shot.t_exp
		end
	end
	active[shot.id]=nil
end

local function on_pt_cp(data)
	if not (data and data.index and data.position) then return end
	local index = tostring(data.index)
	local hz = active["pt:" .. index]
	local cp = tonumber(data.controlPoint) or 0
	local p = data.position
	local ice = H.ice_index[index]
	if ice and active[ice.id]==ice then
		if cp==1 and p.x and p.x>=600 and p.x<=2400 then ice.ice_speed=p.x end
		if cp==2 and math.abs((p.y or 0)-275)<=2 and p.x and p.x>=100 and p.x<=3000 then ice.ice_range=p.x end
		if ice.ice_range then
			ice.ice_eta=(ice.ice_t0 or ice.t0)+ice.ice_range/ice.ice_speed
			if not ice.ice_start then ice.t_exp=math.max(ice.t_exp,ice.ice_eta+0.25) end
		end
		if cp==5 and not ice.ice_start then
			ice.x,ice.y,ice.z,ice.ice_cp5=p.x,p.y,p.z or 0,true
		end
	end
	if not hz or (hz.ice_cp5 and cp==0) then return end
	local t = gt_now()
	if hz.landing then
		update_landing(hz, cp, p)
		if hz.rock or hz.landing == "pie" or cp == 2 then return end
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
			local batch=hz.batch
			local origin=batch.members[hz.ordinal]
			batch.version=batch.version+1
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
		if hz.sh=="safe_zone" then light_motion(hz,p,t) return end
		if hz.cog_speed or hz.bike_spawn or hz.wheel_ring then hz.world_origin=true end
		hz.x, hz.y, hz.z = p.x, p.y, p.z or hz.z or 0
		if hz.landing=="marker" and cp==0 then H.sven_mark(hz,t) end
		if hz.label=="elite_meteoric_target" then H.meteor_marker(hz,t) end
		if hz.acid then H.escape.pool(active,hz) end
		if hz.rolling then hz.ball_cp_t=t end
		if hz.nether_pre then merge_blast(hz) end
		if hz.lob then H.bubble_impact(hz,hz) end
		if hz.merge_calldown or hz.label=="calldown_marker" then H.merge_landing(hz) end
		if hz.ex then H.update_beam(hz) end
		return
	end

	if hz.cp_end and cp == hz.cp_end then
		hz.ex,hz.ey,hz.world_end = p.x,p.y,true
		H.update_beam(hz)
		return
	end

	if hz.cp_spec and cp == hz.cp_spec then
		local sx, sy, sz = p.x or 0, p.y or 0, p.z or 0
		if sx >= 250 and sx <= 3000 then hz.spd = sx end
		if sy >= 200 and sy <= 4500 then hz.dist = sy; hz.spec_set = true end
		if sz >= 60 and sz <= 500 then hz.w = sz end
		H.update_beam(hz)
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

			if hz.wheel_ring then
				nr = KV_ABILITIES.dark_carnival_cogliacci_wheel_of_wonder.r
			elseif hz.icicle_warning then
				nr = hz.icicle_burst and 275 or 655
			elseif hz.lob or hz.label == "elite_meteoric_target" then
				nr = math.max(275, nr)
			elseif hz.nether_pre then
				nr = math.max(nr, hz.r)
			elseif hz.acid then
				nr = math.max(nr, 330)
			elseif hz.burn then
				nr = math.max(nr+32,232)
			elseif hz.label and hz.label:find("whip_aoe", 1, true) then
				nr = nr + 18
			elseif hz.label == "calldown_marker" and in_cogliacci() then
				if nr >= 174 and nr <= 201 then
					hz.bounce,hz.cc,hz.t,hz.guarded = true,true,TIER_LETHAL,true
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
			hz.measured_radius = true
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

