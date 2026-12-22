function H.on_linear_destroy(data)
	if not (data and data.handle) then return end
	local id = "lin:"..tostring(data.handle)
	H.burn_lane(active[id],gt_now())
	active[id], ignored_linear[id] = nil, nil
end

local function sync_linear_projectiles(t)
	if not (LinearProjectiles and LinearProjectiles.GetAll) then return end
	local ok,list = pcall(LinearProjectiles.GetAll)
	if not ok or type(list)~="table" then return end
	local seen = {}
	for i=1,#list do
		local pr = list[i]
		if pr and pr.handle and pr.position and pr.velocity then
			local id = "lin:"..tostring(pr.handle)
			seen[id] = true
			local vx,vy = pr.velocity.x or 0, pr.velocity.y or 0
			local spd = math.sqrt(vx*vx+vy*vy)
			if spd>=25 and not ignored_linear[id] then
				local cur,p = active[id],pr.position
				local source = pr.source and Entity.IsEntity(pr.source) and Entity.GetIndex(pr.source) or nil
				if cur and source and cur.source_idx and cur.source_idx ~= source then
					active[id], cur = nil, nil
				end
				local start = pr.start_position
				local ox,oy = start and start.x or (cur and cur.ox) or p.x, start and start.y or (cur and cur.oy) or p.y
				local traveled = math.sqrt((p.x-ox)^2+(p.y-oy)^2)
				local name = pr.fullName or pr.name
				if cur and pr.source and is_ally_npc(pr.source) then
					active[id],ignored_linear[id]=nil,t
				elseif not cur or (not cur.classified and name and name~=cur.poll_name) then
					register_linear(id,pr,p,start or (cur and {x=ox,y=oy}) or p,t,vx,vy,spd,traveled,tostring(name or "lin_proj"),cur)
					cur = active[id]
					if cur then cur.polled,cur.poll_name,cur.no_start = true,name,not start end
				else
					cur.x,cur.y,cur.z = p.x,p.y,p.z or 0
					if source then cur.source_idx = source end
					if start then
						cur.ox,cur.oy=ox,oy
						if cur.no_start then cur.launch=math.min(cur.launch,t-traveled/spd) end
						cur.no_start=nil
					end
					cur.vx,cur.vy,cur.ux,cur.uy,cur.spd = vx,vy,vx/spd,vy/spd,spd
					if cur.pending_wave then refine_waveform(cur,pr) end
					if linear_range(pr.max_dist) then cur.unknown_range=nil end
					cur.range = linear_range(pr.max_dist) or cur.range
					cur.dist = math.max(0,cur.range-traveled)
					cur.t0 = t
					cur.t_exp = t+math.min(12,cur.dist/spd+0.25)
				end
			end
		end
	end
	for id,hz in pairs(active) do
		if hz.layer=="lin" and hz.handle~=nil and not seen[id] and t-hz.t0>0.08 then active[id]=nil end
	end
	for id in pairs(ignored_linear) do
		if not seen[id] then ignored_linear[id]=nil end
	end
end

local function on_track_proj(data)
	if not data then return end
	if data.isAttack then
		local w, a, src = shared.static_watch, data.target, data.source
		if w and gt_now() <= w and w - gt_now() <= 2.5 and a and src and Entity.IsEntity(a) and Entity.IsEntity(src) and Entity.IsHero(a)
			and is_ally_npc(a) and not is_ally_npc(src) then
			local hits = shared.static_hits or {}
			shared.static_hits = hits
			hits[Entity.GetIndex(src)] = {unit = a, target_id = Entity.GetIndex(a), source = src, at = gt_now()}
		end
		return
	end
	if shared.in_airlock then return end
	if data.source and is_ally_npc(data.source) then return end
	local tgt = data.target
	if not (tgt and Entity.IsEntity(tgt)) then return end
	if hero_ref and tgt ~= hero_ref then
		if not (Entity.IsHero(tgt) and is_ally_npc(tgt)) then return end
	end
	local spd = tonumber(data.moveSpeed) or 0
	local fn = tostring(data.fullName or data.name or "track")
	local rule = match_rule(TRACK_RULES, fn:lower())
	local brood = safe_uname(data.source) == "npc_dota_dark_carnival_broodmother"
	local named, ab = false, nil
	if brood and data.ability then named, ab = pcall(Ability.GetName, data.ability) end
	if not named then ab = nil end
	if spd < 50 and brood and (ab == "dark_carnival_broodmother_kidnap" or (not ab and rule and rule.pat == "broodmother_kidnap")) then
		spd = KV_ABILITIES.dark_carnival_broodmother_kidnap.spd
	end
	if not spd or spd < 50 or spd ~= spd then return end
	local sx, sy, sz
	if data.sourceLoc then
		sx, sy, sz = data.sourceLoc.x or 0, data.sourceLoc.y or 0, data.sourceLoc.z or 0
	elseif data.source and Entity.IsEntity(data.source) then
		local ok_p, p = pcall(Entity.GetAbsOrigin, data.source)
		if ok_p and p then sx, sy, sz = p.x, p.y, p.z end
	end
	if not sx or not sy then return end
	if not rule and brood then
		local pos = Entity.GetAbsOrigin(tgt)
		if ab == "dark_carnival_broodmother_kidnap" or (not ab and math.abs(spd - 1200) < 15 and pos and (pos.x - sx) ^ 2 + (pos.y - sy) ^ 2 <= 315 ^ 2) then
			rule = match_rule(TRACK_RULES, "broodmother_kidnap")
			fn = "broodmother_kidnap"
		end
	end
	local t = gt_now()
	local id = "trk:" .. tostring(data.handle or (math.floor(t * 1000) .. "_" .. math.floor(sx)))
	active[id] = {
		id = id, layer = "trk", sh = "tracking",
		t = (rule and rule.t) or TIER_HEAVY,
		dt = (rule and rule.dt) or "magic",
		bkb = rule and rule.bkb == true or false,
		cc = rule and rule.cc == true or false,
		dmax = (rule and rule.dmax) or 800,
		x = sx, y = sy, z = sz,
		spd = spd, r = 120,
		dodgeable = data.dodgeable == true,
		anti_clump = (rule and rule.anti_clump) or 0,
		target_ent = data.target,
		t0 = t, t_hit = 0, t_exp = t + 5.5,
		label = short_label(fn), ability_name = rule and rule.ability,
		source_idx = data.source and Entity.IsEntity(data.source) and Entity.GetIndex(data.source) or nil,
	}
end

H.on_projectile = on_track_proj
H.on_projectile_loc = on_track_proj

function H.on_target_projectile_destroy(data)
	if not (data and data.handle) then return end
	active["trk:" .. tostring(data.handle)] = nil
end

local PIE_SPEED = KV_ABILITIES.pie_catapult_pie_launch.spd
local PIE_RADIUS = KV_ABILITIES.pie_catapult_pie_launch.r
local MAX_FLIGHT = 5000 / PIE_SPEED + 0.25
local LANDING_PAD = 0.30
local landing_seq = 0
local wheel_batch

H.ice_index={}
H.ice_rows={}
function H.confirm_ice(start,ux,uy,speed,length,launch,t,explicit)
	if math.abs(speed-1200)>=100 or (length and math.abs(length-1500)>=50) then return end
	local h,cost
	for _,mark in pairs(active) do
		if mark.icicle_warning and mark.x and t<=mark.t_exp and launch>=mark.t0-0.02 then
			local d2=(start.x-mark.x)^2+(start.y-mark.y)^2
			local eta=mark.ice_start or mark.removed or mark.ice_eta or mark.marker_eta
			local dt=eta and math.abs(launch-eta)
			if d2<=48^2 and (length or explicit or (dt and dt<0.18)
				or (not dt and mark.ice_cp5 and d2<=8^2)) and (not mark.ice_start or dt<0.16) then
				local score=d2+((dt or 0.30)*160)^2
				if not cost or score<cost then h,cost=mark,score end
			end
		end
	end
	if not h then return end
	if not h.ice_start then
		landing_seq=landing_seq+1
		h.ice_start,h.icicle_burst,h.r,h.t_exp=launch,true,275,math.min(h.t_exp,t+0.25)
		h.ice_axis,h.ice_seen=math.atan(uy,ux),{}
		h.ice_id="ice:"..landing_seq..":"
		H.ice_rows[h.ice_id]=h
	end
	local slot=(math.atan(uy,ux)-h.ice_axis)/(math.pi*0.25)
	local nearest=math.floor(slot+0.5)
	if math.abs(slot-nearest)>0.12 then
		for k=0,7 do active[h.ice_id..k]=nil end
		H.ice_rows[h.ice_id]=nil
		return true
	end
	local k=nearest%8
	h.ice_seen[k]=true
	active[h.ice_id..k]=nil
	return true
end

function H.fill_ice(t)
	for prefix,h in pairs(H.ice_rows) do
		H.ice_rows[prefix]=nil
		for i=0,7 do
			if not h.ice_seen[i] and t<h.ice_start+1.25 then
				local a=h.ice_axis+i*math.pi*0.25
				local ux,uy=math.cos(a),math.sin(a)
				local id=prefix..i
				active[id]={id=id,layer="lin",sh="capsule",label="ice_spread",predicted=true,
					radial_ray=true,guarded=true,precaution=true,ability_name=h.ability_name,t=TIER_LETHAL,dt="magic",
					x=h.x,y=h.y,z=h.z,ox=h.x,oy=h.y,w=100,r=100,dist=1500,range=1500,
					ux=ux,uy=uy,vx=ux*1200,vy=uy*1200,spd=1200,source_idx=h.source_idx,
					t0=h.ice_start,t_hit=0,t_exp=h.ice_start+1.25,launch=h.ice_start,exact_tti=false}
			end
		end
	end
end

function H.wheel_slot(batch,lane,i)
	if lane.version~=batch.version then
		local slots,n={},0
		for k,p in ipairs(batch.members) do
			if p.x and math.abs((p.x-lane.x)*lane.ux+(p.y-lane.y)*lane.uy)<=110 then
				n=n+1
				slots[k]=n
			end
		end
		lane.slots,lane.version=slots,batch.version
	end
	return lane.slots[i]
end

local function observe_release(h,t,vx,vy,speed)
	local batch=h.batch
	if not batch or not h.x or h.vx then return end
	local ux,uy=vx/speed,vy/speed
	local b
	for _,lane in ipairs(batch.lanes) do
		local slot=H.wheel_slot(batch,lane,h.ordinal)
		if slot then
			if lane.ux*ux+lane.uy*uy>0.998 then b=lane; break end
			if (lane.x-h.x)^2+(lane.y-h.y)^2<110^2 then lane.invalid=true; return end
		end
	end
	if not b then
		b={x=h.x,y=h.y,ux=ux,uy=uy,seen=0}
		batch.lanes[#batch.lanes+1]=b
	end
	if b.invalid then return end
	if not b.first_id then
		b.first_id,b.start,b.vx,b.vy,b.speed=h.ordinal,t,vx,vy,speed
	elseif math.abs(speed-b.speed)>0.05*b.speed or h.ordinal<=b.last_id then
		b.invalid=true
		return
	end
	b.last_id,b.time,b.seen=h.ordinal,t,b.seen+1
end

function H.wheel_forecast(h,t)
	local b,slot=h.batch,h.ordinal
	if not b or h.sh~="wheel_proj" or not h.x then return end
	local first,last=b.first,b.last
	if b.lanes then
		local batch=b
		b=nil
		for _,lane in ipairs(batch.lanes) do
			if not lane.invalid and lane.last_id and h.ordinal>lane.last_id and t-lane.time<0.7 then
				local n=H.wheel_slot(batch,lane,h.ordinal)
				if n then
					if b then return end
					b,slot=lane,n
					first,last=b.slots[b.first_id],b.slots[b.last_id]
				end
			end
		end
	end
	if not b or b.invalid or not first or not last or slot<=last or b.time<=b.start then return end
	local span=last-first
	if b.seen==2 then
		if b.speed<1100 or span~=1 or slot~=last+1 or b.time-b.start>0.10 then return end
	elseif b.seen<3 or span<2 then return end
	local period=(b.time-b.start)/span
	if period<0.015 or period>0.12 then return end
	local launch = b.start+(slot-first)*period
	if launch < t-0.12 or launch > t+1.6 then return end
	return {sh="capsule",wheel=true,predicted=true,x=h.x,y=h.y,w=h.w,ax=h.ax,ay=h.ay,
		vx=b.vx,vy=b.vy,ux=b.vx/b.speed,uy=b.vy/b.speed,spd=b.speed,
		dist=4.5*b.speed,t0=math.max(t,launch),t=h.t,dt=h.dt,bkb=h.bkb,label=h.label}
end
local whip_start
local function in_cogliacci()
	return (shared.boss_active_name and shared.boss_active_name:find("cogliacci",1,true))
		or (type(shared.run_stage) == "string" and shared.run_stage:find("cogliacci",1,true)) or nil
end

local BLAST_TAIL = 0.08

local function merge_blast(h)
	if not h.x or h.matched then return end
	for _,other in pairs(active) do
		if other.nether_pre and other.x and other~=h and ((h.layer=="think")~=(other.layer=="think"))
			and math.abs(h.t0-other.t0)<0.25 and (h.x-other.x)^2+(h.y-other.y)^2<=24^2 then
			local th,pt=h,other
			if other.layer=="think" then th,pt=other,h end
			pt.t_hit=math.min(pt.t_hit,th.t_hit)
			pt.t_exp=pt.t_hit+BLAST_TAIL
			pt.source_idx,pt.matched=th.source_idx,true
			active[th.id]=nil
			return
		end
	end
end

local function retain_strike(h, t)
	if h and h.cog_speed then
		if not h.beam_ready or t<h.t_hit-0.18 then return end
		local fired=math.min(t,h.t_hit)
		local deadline=fired+h.dist/h.cog_speed
		if t>=deadline then return end
		landing_seq=landing_seq+1
		h.id,h.layer,h.pt_idx,h.src_ent="charge:"..landing_seq,"guard",nil,nil
		h.t0,h.t_hit,h.t_exp=fired,0,deadline+0.12
		h.static_beam,h.spd,h.predicted=false,h.cog_speed,true
		h.vx,h.vy=h.ux*h.spd,h.uy*h.spd
		active[h.id]=h
		return
	end
	if h and h.nether_pre and h.x and h.y then

		landing_seq = landing_seq + 1
		h.id,h.pt_idx,h.src_ent,h.layer = "blast:"..landing_seq,nil,nil,"guard"
		if h.t_exp>t then active[h.id]=h end
		return
	end

	if not h or h.ground_effect or h.landing or not h.guarded or not h.x or not h.y then return end
	landing_seq = landing_seq + 1
	h.id, h.pt_idx, h.src_ent = "strike:" .. landing_seq, nil, nil
	h.layer = "guard"

	if not h.series_end then h.t_hit = math.min(h.t_hit, t) end
	h.t_exp = h.burn and math.max(t+0.18,h.t0+3.50) or h.series_end or (t + (h.whip and 0.50 or 0.18))
	if h.t_exp > t then active[h.id] = h end
end
local pie_catapult_seen_t = -999
local scanned_live = false

local function is_pie_marker(hz, t)
	if not hz or hz.open_wounds or hz.lob or hz.hammer then return false end
	if hz.landing == "pie" then return true end
	if math.abs((hz.r or 0) - PIE_RADIUS) > 2 then return false end

	if shared.boss_active_name then return false end

	if scanned_live and (t - pie_catapult_seen_t) > 15.0 then
		return hz.eta~=nil and hz.eta-hz.t0>2.2
	end
	return true
end

local function rock_landing(hz, cp, p)
	if cp == 0 then
		hz.sx, hz.sy = hz.sx or p.x, hz.sy or p.y
		if hz.landing == "frog" and not hz.has_end then hz.x,hz.y,hz.z = p.x,p.y,p.z end
	elseif cp == 1 then
		hz.x,hz.y,hz.z,hz.has_end = p.x,p.y,p.z or 0,true
	elseif cp == 2 and p.x and p.x >= 0.3 and p.x <= 4 and math.abs(p.y or 0) <= 0.01 and math.abs(p.z or 0) <= 0.01 then
		hz.flight = p.x
	end
	local flight = hz.flight
	if not flight and hz.sx and hz.has_end then
		local d = math.sqrt((hz.x-hz.sx)^2+(hz.y-hz.sy)^2)
		if hz.landing == "cluster" then flight = math.max(0.8, math.min(4, d/700))
		elseif hz.landing == "frog" then flight = 0.65 + 1.1 * math.max(0,math.min(1,(d-550)/700))
		else flight = math.max(0.8, math.min(2, 0.8+(d-600)/1000)) end
	end
	hz.eta = hz.t0 + (flight or (hz.landing=="frog" and 1.75 or 2))
	hz.t_hit, hz.t_exp = hz.eta, hz.eta + LANDING_PAD
end

local function update_landing(hz, cp, p)
	if hz.rock then return rock_landing(hz, cp, p) end
	local t = gt_now()
	if hz.landing == "pie" then
		pie_catapult_seen_t = t
		if cp == 0 then

			if not hz.sx then hz.sx, hz.sy = p.x, p.y end
		elseif cp == 1 then
			hz.x, hz.y, hz.z = p.x, p.y, p.z or 0
		end
		if (cp == 0 or cp == 1) and hz.sx and hz.x then
			local distance = math.sqrt((hz.x-hz.sx)^2 + (hz.y-hz.sy)^2)
			if distance > 25 then
				hz.eta = hz.t0 + math.min(MAX_FLIGHT, distance / PIE_SPEED)
			end
		end
	elseif cp == 2 then

		local d = p.x or 0
		if d >= 0.1 and d <= 6 and math.abs(p.y or 0) <= 2 and math.abs(p.z or 0) <= 2 then
			hz.marker_eta = hz.t0 + d
			if hz.hammer then
				hz.eta = math.min(hz.eta or hz.marker_eta, hz.marker_eta)
				hz.t_hit = hz.eta
			else hz.eta = math.max(hz.eta or 0, hz.marker_eta) end
		end
	end
	if hz.landing=="marker" and cp==1 then H.sven_mark(hz,t) end
	if hz.landing=="marker" and cp==1 and (tostring(shared.boss_active_name or ""):find("life_stealer_automaton",1,true)
		or tostring(shared.run_stage or ""):find("life_stealer_automaton",1,true)) then
		local ability=H.wounds
		local kv=KV_ABILITIES[ability]
		if math.abs(hz.r-kv.w)<=2 then
			hz.open_wounds,hz.guarded,hz.cc=true,true,true
			hz.ability_name,hz.label,hz.dmax=ability,"open_wounds",kv.dmax
		end
	end
	if hz.landing=="marker" and cp==1 and hz.measured_radius and (hz.morph_mark or H.morph_room()) then H.morph_mark(hz,t) end
	if hz.morph_delay then
		hz.eta=hz.marker_eta or hz.t0+hz.morph_delay
		hz.t_hit,hz.t_exp=hz.eta,hz.eta+0.18
		return
	end
	hz.pie_size = is_pie_marker(hz, t)
	if hz.eta then

		if hz.shrapnel_end then H.shrapnel_warning(hz)
		else hz.t_exp = hz.eta + LANDING_PAD end
	else
		local timeout = hz.pie_size and MAX_FLIGHT or 2.2
		hz.t_exp = hz.t0 + timeout + LANDING_PAD
	end
end

