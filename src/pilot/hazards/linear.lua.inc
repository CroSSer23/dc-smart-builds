function H.on_linear_destroy(data)
	if not (data and data.handle) then return end
	local id = "lin:"..tostring(data.handle)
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

local function observe_release(h,t,vx,vy,speed)
	local batch=h.batch
	if not batch or not h.x or not h.y then return end
	local ux,uy=vx/speed,vy/speed
	local b
	for _,lane in ipairs(batch.lanes) do
		local dx,dy=h.x-lane.x,h.y-lane.y
		if math.abs(dx*lane.ux+dy*lane.uy)<=110 then
			if ux*lane.ux+uy*lane.uy>0.998 then b=lane; break end
			if dx*dx+dy*dy<110^2 then lane.invalid=true; return end
		end
	end
	if not b then
		b={x=h.x,y=h.y,ux=ux,uy=uy,seen=0}
		batch.lanes[#batch.lanes+1]=b
	end
	if b.invalid then return end
	local slot=0
	for i=1,h.ordinal do
		local p=batch.members[i]
		if p.x and math.abs((p.x-b.x)*ux+(p.y-b.y)*uy)<=110 then slot=slot+1 end
	end
	if not b.first then
		b.first,b.start,b.vx,b.vy,b.speed = slot,t,vx,vy,speed
	elseif math.abs(speed-b.speed)>0.05*b.speed or slot<=b.last then
		b.invalid = true
		return
	end
	b.last,b.time,b.seen,b.ordinal = slot,t,b.seen+1,h.ordinal
end

function H.wheel_forecast(h,t)
	local batch=h.batch
	if not batch or h.sh~="wheel_proj" or not h.x then return end
	local b
	for _,lane in ipairs(batch.lanes) do

		local pair=lane.seen==2 and lane.speed>=1100 and lane.last==lane.first+1
			and lane.time>lane.start and lane.time-lane.start<=0.10
		if not lane.invalid and (lane.seen>=3 or pair) and h.ordinal>lane.ordinal and t-lane.time<0.7
			and math.abs((h.x-lane.x)*lane.ux+(h.y-lane.y)*lane.uy)<=110 then
			if b then return end
			b=lane
		end
	end
	if not b then return end
	local slot=b.last
	for i=b.ordinal+1,h.ordinal do
		local p=batch.members[i]
		if p.x and math.abs((p.x-b.x)*b.ux+(p.y-b.y)*b.uy)<=110 then slot=slot+1 end
	end

	local span = b.last-b.first
	if b.seen==2 and slot~=b.last+1 then return end
	local period = b.seen==2 and b.time-b.start or (b.time-b.start+6*0.042)/(span+6)
	if period < 0.015 or period > 0.12 then return end
	local launch = b.start+(slot-b.first)*period
	if launch < t-0.20 then return end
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
	if h and h.nether_pre and h.x and h.y then

		landing_seq = landing_seq + 1
		h.id,h.pt_idx,h.src_ent,h.layer = "blast:"..landing_seq,nil,nil,"guard"
		if h.t_exp>t then active[h.id]=h end
		return
	end

	if not h or h.landing or not h.guarded or not h.x or not h.y then return end
	landing_seq = landing_seq + 1
	h.id, h.pt_idx, h.src_ent = "strike:" .. landing_seq, nil, nil
	h.layer = "guard"

	if not h.series_end then h.t_hit = math.min(h.t_hit, t) end
	h.t_exp = h.series_end or (t + (h.whip and 0.50 or 0.18))
	if h.t_exp > t then active[h.id] = h end
end
local pie_catapult_seen_t = -999
local scanned_live = false

local function is_pie_marker(hz, t)
	if not hz or hz.open_wounds then return false end
	if hz.landing == "pie" then return true end
	if math.abs((hz.r or 0) - PIE_RADIUS) > 2 then return false end

	if shared.boss_active_name then return false end

	if scanned_live and (t - pie_catapult_seen_t) > 15.0 then
		return hz.eta~=nil and hz.eta-hz.t0>2.2
	end
	return true
end

local function update_landing(hz, cp, p)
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
			hz.eta = math.max(hz.eta or 0, hz.t0 + d)
		end
	end
	if hz.landing=="marker" and cp==1 and tostring(shared.boss_active_name or ""):find("life_stealer_automaton",1,true) then
		local ability="dark_carnival_life_stealer_automaton_open_wounds"
		local kv=KV_ABILITIES[ability]
		if math.abs(hz.r-kv.w)<=2 then
			hz.open_wounds,hz.guarded,hz.cc=true,true,true
			hz.ability_name,hz.label,hz.dmax=ability,"open_wounds",kv.dmax
		end
	end
	if hz.landing=="marker" and cp==1 and tostring(shared.boss_active_name or ""):find("morphling",1,true) then

		local recent=recent_adaptive
		if recent and t>=recent.t and t-recent.t<2.8 and math.abs(hz.r-recent.r)<=2 then
			hz.ability_name,hz.source_idx=recent.name,recent.idx
			hz.cc,hz.t,hz.guarded=true,TIER_LETHAL,true
		end
	end
	hz.pie_size = is_pie_marker(hz, t)
	if hz.eta then

		hz.t_exp = hz.eta + LANDING_PAD
	else
		local timeout = hz.pie_size and MAX_FLIGHT or 2.2
		hz.t_exp = hz.t0 + timeout + LANDING_PAD
	end
end

