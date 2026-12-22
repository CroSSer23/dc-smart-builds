local function match_rule(list, low)
	for i = 1, #list do
		if low:find(list[i].pat, 1, true) then return list[i] end
	end
	return nil
end

H.PARTICLE_RULES = PARTICLE_RULES
H.LINEAR_RULES = LINEAR_RULES
H.TRACK_RULES = TRACK_RULES
H.MOVING_UNITS = MOVING_UNITS
H.THINKER_MOD_RULES = THINKER_MOD_RULES

local shared = __require("assets.dc_shared")

local active = {}
local active_list = {}
local safe_zones = {}
local moving_ents = {}
local cast_seen = {}
local ally_heroes = {}
local next_scan_t = 0
local next_prune_t = 0
local next_ally_t = 0
local hero_ref, hero_team, hero_hull = nil, nil, 24
local hero_x, hero_y, hero_z = 0, 0, 0
local last_gt = 0

local function gt_now()
	if GameRules and GameRules.GetGameTime then
		local ok, t = pcall(GameRules.GetGameTime)
		if ok and type(t) == "number" and t > 0 then last_gt = t; return t end
	end
	return last_gt
end
H.gt_now = gt_now

local seen_hits = {}
local wheel_until
function shared.wheels_busy()
	if not wheel_until then return false end
	local t = gt_now()
	for _, h in pairs(active) do
		if h.wheel and h.t_exp and h.t_exp >= t then wheel_until = t + 1.25; return true end
	end
	if t < wheel_until then return true end
	wheel_until = nil
	return false
end

local function safe_uname(ent)
	if not (ent and Entity.IsEntity(ent)) then return nil end
	if Entity.IsNPC(ent) then
		local ok, nm = pcall(NPC.GetUnitName, ent)
		if ok and type(nm) == "string" and nm ~= "" then return nm end
	end
	return nil
end

local function ent_forward(ent)
	if not (ent and Entity.IsEntity(ent)) then return 1, 0 end
	local ok_r, rot = pcall(Entity.GetRotation, ent)
	if ok_r and rot and rot.GetForward then
		local ok_f, fwd = pcall(rot.GetForward, rot)
		if ok_f and fwd then
			local l = math.sqrt(fwd.x * fwd.x + fwd.y * fwd.y)
			if l > 0.001 then return fwd.x / l, fwd.y / l, true end
		end
	end
	return 1, 0
end

local function is_ally_npc(ent)
	if not (ent and hero_team and Entity.IsEntity(ent)) then return false end
	local ok_t, tm = pcall(Entity.GetTeamNum, ent)
	if not ok_t or tm ~= hero_team then return false end

	local un = safe_uname(ent)
	if un == "npc_dota_thinker" then return false end
	return true
end

local function refresh_ally_heroes(t)
	if t < next_ally_t or not hero_team then return end
	next_ally_t = t + 3.0
	ally_heroes = {}
	local ok_h, list = pcall(Heroes.GetAll)
	if not (ok_h and type(list) == "table") then return end
	for i = 1, #list do
		local h = list[i]
		if h and Entity.IsEntity(h) and not NPC.IsIllusion(h) and Entity.GetTeamNum(h) == hero_team then
			local un = safe_uname(h)
			if un then ally_heroes[un:lower()] = true end
		end
	end
end

local function team_has_hero(sub)
	if not sub or sub == "" then return false end
	for nm in pairs(ally_heroes) do
		if nm:find(sub, 1, true) then return true end
	end
	return false
end

local function extract_radius(p, any_y)
	local x = p.x or 0
	if x < 40 or x > 2400 then return nil end
	if any_y then return x end
	local ay, az = math.abs(p.y or 0), math.abs(p.z or 0)
	if ay <= 6 and az <= 6 then return x end
	if math.abs(ay - x) <= 6 and math.abs(az - x) <= 6 then return x end
	return nil
end

local function short_label(s)
	if not s or s == "" then return "?" end
	local tail = s:match("([^/]+)$") or s
	tail = tail:gsub("%.vpcf$", ""):gsub("^dark_carnival_", ""):gsub("^cogliacci_", "cog_"):gsub("^morphling_automaton_", "morph_")
	if #tail > 22 then tail = tail:sub(1, 22) end
	return tail
end

local function rebuild_dense(t)
	local n, sn, light_rank = 0, 0, 0
	local wheel_shot, wheel_fx, estimates, markers
	for id, hz in pairs(active) do

		local hit_key = hz.ability_name or (hz.whip and "dark_carnival_cogliacci_whip") or (hz.wheel and "dark_carnival_cogliacci_wheel_of_wonder")
		if hit_key then
			local s = seen_hits[hit_key]
			if not s or t - s.last > 0.6 then seen_hits[hit_key] = {first = t, last = t} else s.last = t end
		end
		if hz.sh == "tracking" then
			local x, y = hero_x, hero_y
			local unit = hz.target_ent
			if not unit or unit ~= hero_ref then
				local ok, pos = false, nil
				if unit and Entity.IsEntity(unit) and Entity.IsAlive(unit) and not Entity.IsDormant(unit) then
					ok, pos = pcall(Entity.GetAbsOrigin, unit)
				end
				if ok and pos and type(pos.x) == "number" and type(pos.y) == "number" then x, y = pos.x, pos.y
				else hz.t_exp = t; x, y = hz.x, hz.y end
			end
			local dx, dy = x - hz.x, y - hz.y
			local d = math.sqrt(dx * dx + dy * dy)
			local step = math.max(0, t - (hz.updated or hz.t0)) * hz.spd
			if step >= d then
				hz.t_exp = t
			else
				hz.x, hz.y = hz.x + dx * step / d, hz.y + dy * step / d
				hz.updated, hz.impact = t, t + (d - step) / hz.spd
			end
		end
		if hz.t_exp and t >= hz.t_exp then
			active[id] = nil
		elseif hz.pending_shrapnel or (hz.shrapnel_end and H.shrapnel_ground(hz, t)) then
		elseif hz.sharp_warning and not (hz.x and hz.y and hz.ex and hz.ey
			and (hz.ex-hz.x)^2+(hz.ey-hz.y)^2>25^2) then

		elseif hz.sh == "spotlight_arena" then

		elseif hz.sh == "safe_zone" then
			local rank = hz.arena_slot and 3 or (hz.layer == "pt" and 2 or 1)
			local retry = H.light_retry
			if retry and t < retry.expires and t >= retry.at and hz.x and hz.y then
				local suspect = (hz.x - retry.x) ^ 2 + (hz.y - retry.y) ^ 2 <= retry.radius ^ 2
				if suspect then rank = 0
				elseif hz.layer == "think" and hz.t_exp and hz.t_exp - t > 0.39 then rank = 4 end
			end
			if hz.x and hz.y and rank >= light_rank then
				if rank > light_rank then light_rank, sn = rank, 0 end
				if hz.vt and t - hz.vt > 0.20 then hz.vx, hz.vy = 0, 0 end
				sn = sn + 1
				safe_zones[sn] = hz
			end
		elseif hz.label=="razor_plasmafield" and H.escape.shock_ring(active,hz,t) then
		elseif hz.cog_speed and not hz.beam_ready then
		else
			n = n + 1
			active_list[n] = hz
			if hz.wheel and hz.sh=="capsule" and hz.x then
				if hz.layer=="lin" then wheel_shot=true elseif hz.layer=="pt" then wheel_fx=true end
			end
			if hz.bounce and hz.landing=="marker" and hz.eta then
				if hz.layer=="unit" then estimates=true else markers=true end
			end
		end
	end
	if estimates and markers then n=H.escape.merge_landings(active_list,n) end
	if wheel_fx and wheel_shot then n=H.escape.merge_wheels(active_list,n,t) end
	for i = n + 1, #active_list do active_list[i] = nil end
	for i = sn + 1, #safe_zones do safe_zones[i] = nil end
end

local linear_seq = 0

local WHOOPIE = "dark_carnival_whoopie_blast"
local function whoopie_shot(src,rule,x,y,ux,uy,t)
	local caster = src and safe_uname(src) == "npc_dota_dark_carnival_whoopie_clown"
	if not caster and not (rule and rule.whoopie) then return false end
	local idx = caster and Entity.GetIndex(src)
	if not idx then
		local best = 260^2
		for _,h in pairs(active) do
			if h.whoopie and h.layer=="cast" and h.ux*ux+h.uy*uy>0.85 then
				local d2=(h.x-x)^2+(h.y-y)^2
				if d2<best then best,idx=d2,h.caster_idx end
			end
		end
	end
	if idx then
		local id="cast:"..tostring(idx)
		if active[id] and active[id].whoopie then active[id]=nil end
		cast_seen["shot:"..tostring(idx)]=t
	end
	return true
end

local recent_adaptive
local MORPH = "dark_carnival_morphling_automaton_"
local function is_morph_spell(name)
	return name and name:sub(1,#MORPH)==MORPH
end

local SONG = MORPH.."largo_bullbelly_blitz"
H.SONG_SOUND = "DarkCarnival.MorphlingAutomaton.BullbellyBlitz.Song"
local function morph_song(npc,t)
	if safe_uname(npc)~="npc_dota_morphling_automaton" or is_ally_npc(npc) then return end
	local idx=Entity.GetIndex(npc)
	local id="song:"..tostring(idx)
	if active[id] and active[id].t_exp>t then return end
	local p,kv=Entity.GetAbsOrigin(npc),KV_ABILITIES[SONG]
	if not p then return end
	active[id]={id=id,layer="song",sh="zone",t=kv.t,dt=kv.dt,dmax=kv.dmax,
		x=p.x,y=p.y,z=p.z,r=kv.r,t0=t,t_hit=0,t_exp=t+kv.pulse*kv.pulses+0.12,
		src_ent=npc,source_idx=idx,label="bullbelly_blitz",ability_name=SONG}
end
function H.on_start_sound(data)
	if not data or shared.in_airlock or not data.source then return end
	if data.name==H.SONG_SOUND then
		morph_song(data.source,gt_now())
	elseif data.name=="Hero_Morphling.ReplicateEnd" and safe_uname(data.source)=="npc_dota_morphling_automaton" then
		active["song:"..tostring(Entity.GetIndex(data.source))]=nil
	end
end

local WHOOPIE_RULE = match_rule(LINEAR_RULES, "whoopie_blast")
local RANGED_RULE = match_rule(LINEAR_RULES, "ranged_tower_good_linear")
local GUSH = "dark_carnival_tidehunter_automaton_gush"
do
	local ability="dark_carnival_frogmen_tendrils_of_the_deep"
	local unit="npc_dota_dark_carnival_stun_frog"
	local hex,shaman="dark_carnival_frog_shaman_fish_hex","npc_dota_dark_carnival_frog_shaman"
	local wave=match_rule(LINEAR_RULES,"hex_shockwave")
	local rule=match_rule(LINEAR_RULES,"frogmen_arm_of_the_deep")
	local co,si=math.cos(math.rad(17)),math.sin(math.rad(17))
	function H.clear_tendrils(idx)
		local id="cast:"..idx
		if active[id] and active[id].tendril then active[id]=nil end
		active[id..":left"],active[id..":right"]=nil,nil
	end
	function H.tendrils_shot(source,src,name,p,ux,uy,speed,t)
		local is_hex=name==hex or (not name and math.abs(speed-900)<=35)
		if not is_hex and name~=ability and math.abs(speed-400)>40 then return end
		local kind=is_hex and hex or ability
		local idx=source==(is_hex and shaman or unit) and src and Entity.GetIndex(src)
		if not idx and (name==kind or not src) then
			local best=140^2
			for _,h in pairs(active) do
				if h.tendril and h.ability_name==kind and h.ux*ux+h.uy*uy>0.92 and math.abs(t-h.launch)<0.32 then
					local d=(h.x-p.x)^2+(h.y-p.y)^2
					if d<best then best,idx=d,h.caster_idx end
				end
			end
		end
		if not idx then return end
		H.clear_tendrils(idx)
		cast_seen["shot:"..idx]=t
		return is_hex and wave or rule
	end
	function H.tendrils_aim(idx,p,fx,fy,known,kv,t,kind)
		if not known or t-(cast_seen["shot:"..idx] or -99)<0.4 then return false end
		local id="cast:"..idx
		local old=active[id]
		if old and old.tendril and old.ability_name~=kind then H.clear_tendrils(idx);old=nil end
		local launch=(old and old.tendril and t<old.t_exp and old.launch) or t+(kv.cp or 0.75)
		if t>launch+0.12 then return false end
		local function lane(key,ux,uy)
			local h=active[key]
			if not h or not h.tendril then
				h={id=key,layer="cast",sh="capsule",tendril=true,frog_fan=kind==ability,windup=true,guarded=true,cc=true,
					t=TIER_HEAVY,dt="magic",dmax=kind==hex and 300 or 240,label=kind==hex and "hex_windup" or "tendrils_windup",ability_name=kind,
					caster_idx=idx,source_idx=idx,exact_tti=false,dist=kv.d,spd=kv.spd,w=kv.w or kv.r}
				active[key]=h
			end
			h.x,h.y,h.z,h.ux,h.uy=p.x,p.y,p.z or 0,ux,uy
			h.launch,h.t0,h.t_hit,h.t_exp=launch,launch,launch,math.min(t+0.18,launch+0.12)
		end
		lane(id,fx,fy)
		if kind==hex then return true end
		lane(id..":left",fx*co-fy*si,fy*co+fx*si)
		lane(id..":right",fx*co+fy*si,fy*co-fx*si)
		return true
	end
end
local ignored_linear = {}
local function linear_range(d)
	if type(d) == "number" and d > 50 and d <= 20000 then return d end
end

local function waveform_form(data, low, check_cast)
	if low:find("agi_waveform",1,true) then return "agi_waveform" end
	if low:find("str_waveform",1,true) then return "str_waveform" end
	local src=check_cast and data.source
	local prev=src and Entity.IsEntity(src) and active["cast:"..tostring(Entity.GetIndex(src))]
	if prev and prev.ability_name==MORPH.."agi_waveform" then return "agi_waveform" end
	if prev and prev.ability_name==MORPH.."str_waveform" then return "str_waveform" end
	local range=linear_range(data.distance) or linear_range(data.max_dist)
	if range then return range<1200 and "agi_waveform" or "str_waveform" end
end

local function refine_waveform(h,data)
	local form=waveform_form(data,tostring(data.fullName or data.name or ""):lower(),false)
	if not form then return end
	local rule=match_rule(LINEAR_RULES,form)
	h.pending_wave,h.ability_name,h.r,h.w=nil,rule.ability,rule.w,rule.w
	h.range=linear_range(data.distance) or linear_range(data.max_dist) or rule.d
end

local function register_linear(id, data, p, start, t, vx, vy, spd, traveled, name, previous)
	local low = name:lower()
	local rule = match_rule(LINEAR_RULES, low)
	local source = safe_uname(data.source) or ""
	if not rule and source == "npc_dota_lich_automaton" and math.abs(spd - 1200) <= 15 then
		local precursor = active["cast:" .. Entity.GetIndex(data.source)]
		if precursor and precursor.ice_direct and (precursor.x - start.x) ^ 2 + (precursor.y - start.y) ^ 2 <= 180 ^ 2 then
			rule = match_rule(LINEAR_RULES, "lich_icicle")
		end
	end
	if not rule and math.abs(spd - 700) <= 14 and (source == "npc_dota_lich_automaton" or source:find("lich_ice_spire", 1, true)) then
		rule = match_rule(LINEAR_RULES, "chain_frost")
	end
	if not rule and source == "npc_dota_dark_carnival_nyx_assassin" and math.abs(spd - 500) <= 12 then
		rule = match_rule(LINEAR_RULES, "nyx_assassin_impale")
	end
	if not rule and source == "npc_dota_dark_carnival_morphling_venomancer_plague_ward" and math.abs(spd - 1200) <= 15 then
		rule = match_rule(LINEAR_RULES, "venomous_gale")
	end
	local pending_wave
	if rule and rule.pat=="waveform" then
		local form=waveform_form(data,low,true)
		if form then rule=match_rule(LINEAR_RULES,form) else pending_wave=true end
	end
	if (rule and rule.ignore) or (data.source and is_ally_npc(data.source)) then
		active[id] = nil
		if data.handle and LinearProjectiles and LinearProjectiles.GetAll then ignored_linear[id] = t end
		return
	end
	local ux, uy = vx/spd, vy/spd
	if not rule or rule.ability=="dark_carnival_frogmen_tendrils_of_the_deep" or rule.ability=="dark_carnival_frog_shaman_fish_hex" then
		rule=H.tendrils_shot(safe_uname(data.source),data.source,rule and rule.ability,start,ux,uy,spd,t) or rule
	end
	local whoopie = whoopie_shot(data.source, rule, start.x, start.y, ux, uy, t)
	if whoopie then rule = WHOOPIE_RULE end
	local fow = data.fowRadius or data.fow_radius
	local w = (rule and rule.w) or (type(fow)=="number" and fow>=50 and fow<=350 and fow) or 115
	local reported = linear_range(data.distance) or linear_range(data.max_dist)
	local range = reported or (rule and rule.d) or (rule and rule.wheel and rule.ttl*spd) or 1400
	local dist = math.max(0,range-traveled)
	if rule and rule.wheel then wheel_until = t + 1.25 end
	local launch = t-traveled/spd
	if previous then launch = math.min(previous.launch, launch) end
	local source_idx = data.source and Entity.IsEntity(data.source) and Entity.GetIndex(data.source) or nil
	if not data.source and previous and previous.source_idx and data.handle and previous.handle == data.handle
		and t >= previous.t0 and t < previous.t_exp and previous.ux*ux + previous.uy*uy > 0.95
		and math.abs(previous.spd - spd) <= spd * 0.05 then
		local dt = t - previous.t0
		local dx, dy = p.x - previous.x, p.y - previous.y
		local sx, sy = previous.ox - start.x, previous.oy - start.y
		local same_start = sx*sx + sy*sy < 32^2 or (previous.no_start and sx*ux + sy*uy >= 0 and math.abs(sx*uy - sy*ux) < 32)
		if same_start and (p == previous or (dx*ux + dy*uy >= 0
			and (dx - previous.vx*dt)^2 + (dy - previous.vy*dt)^2 < 32^2)) then
			source_idx = previous.source_idx
		end
	end
	active[id] = {
		id=id, layer="lin", sh="capsule", handle=data.handle, wheel=rule and rule.wheel,
		whoopie=whoopie, ranged_shot=rule==RANGED_RULE, barrage=rule and rule.barrage==true, radial_ray=rule and rule.radial_ray, chain_frost=rule and rule.pat=="chain_frost" or nil,
		frog_fan=rule and rule.ability=="dark_carnival_frogmen_tendrils_of_the_deep",
		ice_shot=rule and (rule.pat=="icicle_bomb" or rule.pat=="lich_icicle"),ice_aim=rule and rule.pat=="lich_icicle",volley=rule and rule.volley, gush=rule and rule.ability==GUSH, guarded=rule and (rule.nyx or rule.ability==GUSH or rule.ability=="dark_carnival_sven_automaton_cleave_wave" or rule==RANGED_RULE or rule.volley or rule.whoopie or rule.pat=="hex_shockwave" or rule.ability=="dark_carnival_frogmen_tendrils_of_the_deep" or rule.pat=="mini_rosh_fire" or rule.pat=="chain_frost" or rule.pat=="icicle_bomb" or rule.pat=="lich_icicle"),
		launch=launch, ox=start.x, oy=start.y, range=range, classified=rule~=nil, pending_wave=pending_wave,
		t=(rule and rule.t) or TIER_HEAVY, dt=(rule and rule.dt) or "magic",
		bkb=rule and rule.bkb==true or false, cc=rule and rule.cc==true or false,
		dmax=(rule and rule.dmax) or 750, ability_name=rule and rule.ability,
		hp_pct=rule and rule.hp_pct, blocked_by_immunity=rule and rule.blocked_by_immunity,
		x=p.x, y=p.y, z=p.z or 0, ux=ux, uy=uy, vx=vx, vy=vy, spd=spd, dist=dist,
		w=w, ew=rule and rule.ew, depth=rule and rule.depth, r=w, exact_tti=true, source_idx=source_idx,
		t0=t, t_hit=0, t_exp=t+math.min(12,dist/spd+0.45), label=short_label(name),
	}
end

function H.linear_missing(data)
	if not data.handle or (data.origin and data.velocity and data.source) then return data end
	local lib = LinearProjectilesManager
	if type(lib) ~= "table" or type(lib.get_by_handle) ~= "function" then return data end
	local ok, obj = pcall(lib.get_by_handle, lib, data.handle)
	if not ok or type(obj) ~= "table" or (obj.handle and obj.handle ~= data.handle) then return data end
	if obj.source and data.source and obj.source ~= data.source then return data end
	local source = data.source or obj.source
	if not source and data.origin and data.velocity then return data end
	if source and not Entity.IsEntity(source) then return data end
	local origin, velocity = data.origin or obj.origin, data.velocity or obj.velocity
	local function valid(v)
		if type(v) ~= "table" and type(v) ~= "userdata" then return false end
		local x, y = v.x, v.y
		return type(x) == "number" and type(y) == "number" and math.abs(x) < 100000 and math.abs(y) < 100000
	end
	if not valid(origin) or not valid(velocity) then return data end
	local merged = {}
	for k, v in pairs(data) do merged[k] = v end
	merged.origin, merged.velocity, merged.source = origin, velocity, source
	return merged
end

function H.on_linear_create(data)
	if type(data) == "table" and not shared.in_airlock then
		local ok, merged = pcall(H.linear_missing, data)
		if ok then data = merged end
	end
	if not (data and data.origin and data.velocity) or shared.in_airlock then return end
	local vx,vy = data.velocity.x or 0, data.velocity.y or 0
	local spd = math.sqrt(vx*vx+vy*vy)
	if spd < 25 then return end
	linear_seq = linear_seq+1
	local id = "lin:" .. tostring(data.handle or ("anon:"..linear_seq))
	ignored_linear[id] = nil
	local t, p = gt_now(), data.origin
	local prev, traveled = active[id], 0

	if prev and prev.polled and t-prev.t0<=0.10 and prev.ux*vx+prev.uy*vy>0.95*spd
		and ((prev.ox-p.x)^2+(prev.oy-p.y)^2<32^2 or (prev.no_start
			and math.abs((prev.x-p.x)*prev.uy-(prev.y-p.y)*prev.ux)<32
			and (prev.x-p.x)*prev.ux+(prev.y-p.y)*prev.uy>=0)) then
		if prev.classified then
			if data.source and is_ally_npc(data.source) then
				active[id],ignored_linear[id]=nil,t
			elseif data.source and Entity.IsEntity(data.source) then
				prev.source_idx=Entity.GetIndex(data.source)
			end
			if prev.no_start or linear_range(data.distance) or prev.pending_wave then
				if prev.pending_wave then refine_waveform(prev,data) end
				local elapsed=math.sqrt((prev.x-p.x)^2+(prev.y-p.y)^2)
				prev.no_start,prev.ox,prev.oy=nil,p.x,p.y
				prev.range=linear_range(data.distance) or prev.range
				prev.dist=math.max(0,prev.range-elapsed)
				prev.launch=math.min(prev.launch,prev.t0-elapsed/spd)
				prev.t_exp=prev.t0+prev.dist/spd+0.45
			end
			return
		end
		traveled = math.sqrt((prev.x-p.x)^2+(prev.y-p.y)^2)
		p = prev
	else
		prev = nil
	end
	register_linear(id,data,p,data.origin,t,vx,vy,spd,traveled,tostring(data.fullName or data.name or "linear"),prev)
end

