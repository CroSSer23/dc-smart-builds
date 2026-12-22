function H.on_modifier_update(npc, mod)
	H.on_modifier_create(npc, mod, true)
end

function H.on_modifier_destroy(npc, mod)
	if not (npc and mod) then return end
	if H.wheel_anchors[npc] then
		local ok_w, wname = pcall(Modifier.GetName, mod)
		if ok_w and wname == H.wheel_marker then H.wheel_anchors[npc] = nil return end
	end
	if H.infest_zones and next(H.infest_zones) then H.infest_next = 0 end
	local f = carriers[npc]
	if f then
		local ok, name = pcall(Modifier.GetName, mod)
		local k = ok and eliteByMod[name]
		if k and f[k] then
			f[k] = nil
			if k == "explosive" or k == "shock" then
				local ok_a, alive = pcall(Entity.IsAlive, npc)
				local ok_h, hp = pcall(Entity.GetHealth, npc)
				local dying = (ok_a and alive == false) or (ok_h and type(hp) == "number" and hp <= 0)
				f["lost_" .. k] = gt_now() + (dying and 0.70 or 0.12)
			end
			return
		end
	end
	local valid,index=pcall(Entity.GetIndex,npc)
	if valid and index then
		if active["hw_aim:"..index] then
			local ok,name=pcall(Modifier.GetName,mod)
			if ok and (name==H.hw_wind or name==H.hw_aim) then active["hw_aim:"..index]=nil end
		end
		local id="barrel:"..tostring(index)
		local barrel=active[id]
		if barrel and barrel.mod==mod and gt_now()<barrel.t_hit-0.1 then active[id]=nil end
	end
	local un = safe_uname(npc)
	if un ~= "npc_dota_thinker" then return end
	local ok_m, mn = pcall(Modifier.GetName, mod)
	if not (ok_m and type(mn) == "string" and mn ~= "") then return end
	local rule = thinker_rule(mod,mn)
	if not rule or (rule.pat=="shrapnel" and H.allied_shrapnel_thinker(npc)) then return end
	local ok_i, idx = pcall(Entity.GetIndex, npc)
	if ok_i and idx then
		local id = "th:" .. tostring(idx) .. ":" .. rule.pat
		local hz = active[id]
		if hz and hz.mod and hz.mod~=mod then return end
		if hz and hz.nether_pre then retain_strike(hz,gt_now()) end
		if hz and hz.landing == "smash" then

			landing_seq = landing_seq+1
			hz.id = "landing:" .. landing_seq
			hz.layer = "landing"
			active[hz.id] = hz
		end
		active[id] = nil
	end
end

local function match_moving_spec(ent)
	local un = safe_uname(ent)
	if un and MOVING_UNITS[un] then return un, MOVING_UNITS[un] end
	if Entity.GetClassName then
		local ok_c, cn = pcall(Entity.GetClassName, ent)
		if ok_c and cn == "C_DOTA_Unit_Cogliacci_HowlingMass" then
			return "npc_dota_cogliacci_howling_mass", MOVING_UNITS.npc_dota_cogliacci_howling_mass
		end
	end
	return nil, nil
end

local function register_moving_ent(ent,shield)
	if not (ent and Entity.IsEntity(ent) and Entity.IsNPC(ent)) then return end
	if is_ally_npc(ent) then return end
	local un, spec = match_moving_spec(ent)
	if not spec and shield then un,spec=safe_uname(ent),MOVING_UNITS.npc_dota_lich_automaton end
	if not spec then return end
	local idx = Entity.GetIndex(ent)
	local ok_p, p = pcall(Entity.GetAbsOrigin, ent)
	if not (ok_p and p) then return end
	local t = gt_now()
	moving_ents[idx] = {
		ent = ent, spec = spec, name = un,
		px = p.x, py = p.y, pt = t, ball_z=spec.ground_only and p.z or nil,
		vx = 0, vy = 0,
	}
end

local slot_cache = setmetatable({}, {__mode = "k"})
local function slot_abilities(npc, t)
	local c = slot_cache[npc]
	if c and t < c.exp and c.exp - t <= 0.5 then return c end
	c = {exp = t + 0.5}
	for slot = 0, H.EXTRA_SLOTS[safe_uname(npc)] or 9 do
		local ok_a, ab = pcall(NPC.GetAbilityByIndex, npc, slot)
		if ok_a and ab and Entity.IsAbility(ab) and not Ability.IsPassive(ab) then c[#c + 1] = slot end
	end
	slot_cache[npc] = c
	return c
end
H.slot_abilities = slot_abilities

function H.on_entity_create(ent)
	if shared.in_airlock then return end
	register_moving_ent(ent)
end

function H.on_entity_destroy(ent)
	if ent then carriers[ent] = nil; slot_cache[ent] = nil end
	if not (ent and Entity.IsEntity(ent)) then return end
	local ok_i, idx = pcall(Entity.GetIndex, ent)
	if not ok_i or not idx then return end
	if H.leaps[idx] and H.leaps[idx].unit==ent then H.leaps[idx]=nil end
	if moving_ents[idx] and moving_ents[idx].ent~=ent then return end
	if moving_ents[idx] then
		moving_ents[idx] = nil
		active["unit:" .. tostring(idx)] = nil
	end
	active["cast:" .. tostring(idx)] = nil
	active["aura:"..tostring(idx)]=nil
	active["song:"..tostring(idx)]=nil
	active["drain:"..idx],active["kidnap:"..idx]=nil,nil
	active["flame:"..idx],active["onslaught:"..idx]=nil,nil
end

function H.barrel_radius(ab)
	if not ab then return end
	for _,key in ipairs({"explosion_radius", "blast_radius", "radius"}) do
		local ok,r = pcall(Ability.GetLevelSpecialValueFor, ab, key)
		if ok and type(r)=="number" and r>0 and r<=3000 then return r,key end
	end
	local ok,r = pcall(Ability.GetAOERadius, ab)
	if ok and type(r)=="number" and r>0 and r<=3000 then return r,"aoe" end
end

local function cast_spec(anm, ab, npc)
	if anm and anm:find(MORPH.."morph_",1,true)==1 then
		H.release_form(npc)
		return
	end
	if anm=="aghsfort_explosive_barrel" then
		local radius = H.barrel_radius(ab)
		if radius then
			return {t=TIER_HEAVY, sh="circle", pbaoe=true, dt="none", r=radius, no_lazy=true}
		end
	elseif anm and not CAST_SKIP[anm] then
		return KV_ABILITIES[anm]
	end
end

function H.flame_lane(npc, idx, p, t, channel)
	local fx, fy, known = ent_forward(npc)
	if not known then return false end
	local id = "flame:" .. idx
	local h = active[id]
	local name = "dark_carnival_flamethrower"
	local kv = KV_ABILITIES[name]
	if not h or h.src_ent ~= npc or t >= h.t_exp then
		h = {id = id, layer = "cast", sh = "capsule", static_beam = true, flame = true, guarded = true,
			t = TIER_LETHAL, dt = "magic", dmax = kv.dmax * 12, source_idx = idx, src_ent = npc,
			w = 195, dist = kv.r, spd = 800, exact_tti = false, ability_name = name, label = "flamethrower",
			t0 = t, t_hit = t + kv.cp}
		active[id] = h
	end
	if channel then h.t_hit = 0 end
	h.ew = h.w + h.dist * (channel and 0.4142 or 0.17)
	h.x, h.y, h.z, h.ux, h.uy = p.x, p.y, p.z, fx, fy
	h.t_exp = t + 0.40
	return true
end

local function register_cast_hazard(npc, idx, np, anm, kv, in_ch, t)
	if anm==MORPH.."sniper_shrapnel" then
		H.shrapnel_launch(t)
		return true
	end
	if anm == "dark_carnival_lich_automaton_impending_gaze" then
		if not H.gaze_at or t < H.gaze_at - 4.4 or t > H.gaze_at + 2.1 then
			H.gaze_at, H.gaze_source = t + (kv and kv.cp or 0.3) + (kv and kv.dly or 4), npc
		end
		return false
	end
	if anm==MORPH.."crystal_maiden_freezing_field" then return H.morph_field(npc,idx,np,t) end
	if anm=="dark_carnival_primal_beast_pulverize" then
		return H.escape.pulverize(active,npc,idx,np,t,in_ch)
	end
	if anm=="dark_carnival_primal_beast_trample" then
		return H.escape.trample(active,npc,idx,np,t,true)
	end
	if anm==MORPH.."hoodwink_sharpshooter" and active["hw_aim:"..idx] then return true end
	if anm=="dark_carnival_sven_automaton_storm_hammer" then return H.sven_hammer(npc,idx,np,t,kv) end
	if anm=="giga_clown_jump_smash" then return H.clown_jump(npc,idx,np,t,t,t+1) end
	if anm=="dark_carnival_bubble_cannon" then return H.bubble_lane(npc,idx,np,t,in_ch) end
	if anm=="jester_arrow_barrage" then return H.archer_lane(npc,idx,np,t,in_ch) end
	if anm == "dark_carnival_flamethrower" then return H.flame_lane(npc, idx, np, t, in_ch) end
	if not (kv and kv.sh ~= "buff" and kv.sh ~= "passive" and kv.sh ~= "summon") then return false end
	local ck = tostring(idx) .. ":" .. anm
	local t0 = cast_seen[ck]
	local cast_id = "cast:"..tostring(idx)
	if kv.sh=="donut" then cast_id=cast_id..":"..anm end
	local last = active[cast_id]
	if last and last.series_until and last.ability_name==anm and t>=last.t_hit and t<last.series_until then return true end
	if not last or last.ability_name~=anm or (last.t_exp and t>=last.t_exp) then t0=nil end
	if not t0 or (t - t0) > math.max(3.0, (kv.cp or 0) + (kv.ch or 0) + 1.2) then
		t0 = t
		cast_seen[ck] = t0
	end
	local cp = kv.cp or 0.6
	local ch = kv.ch or 0
	local dly = kv.dly or 0
	local sh = kv.sh
	local r = kv.r or 0
	local id = cast_id

	if morph_points[anm] or anm==MORPH.."agi_adaptive_strike" or anm==MORPH.."str_adaptive_strike" then
		if not recent_area or anm~=recent_area.name or idx~=recent_area.idx or t<recent_area.t or t-recent_area.t>2.8 then
			recent_area={t=t,name=anm,idx=idx,r=r}
			if morph_points[anm] then
				for _,mark in pairs(active) do
					if mark.morph_mark and mark.landing=="marker" and mark.measured_radius
						and not mark.morph_delay and not mark.source_idx and mark.t0>=t-0.10
						and mark.t0<=t and math.abs(mark.r-r)<=2 then
						update_landing(mark,1)
					end
				end
			end
		end
		return true
	end
	if anm==SONG then morph_song(npc,t) return true end
	if anm==MORPH.."axe_culling_blade" then

		local fx,fy,known=ent_forward(npc)
		if not known then return false end
		local key=id..":"..anm
		local prev=active[key]
		if not prev or prev.t_exp<=t then
			active[key]={id=key,layer="guard",sh="circle",t=kv.t,dt=kv.dt,bkb=kv.bkb,
				x=np.x+fx*kv.d,y=np.y+fy*kv.d,z=np.z,r=r,t0=t,t_hit=t+dly,t_exp=t+dly+0.1,
				dmax=kv.dmax,ability_name=anm,source_idx=idx,label="axe_culling_blade"}
		end
		return true
	end
	local kick=anm=="dark_carnival_undead_tusk_walrus_kick"
	if kick or anm=="dark_carnival_undying_clown_zombie_bite" then
		local fx,fy,known=ent_forward(npc)
		local offset=kv.offset or 150
		local step=known and offset or 0
		local hit=t0+cp
		active[id]={id=id,layer="cast",sh="circle",bite=not kick,kick=kick,guarded=true,
			x=np.x+fx*step,y=np.y+fy*step,z=np.z or 0,r=r+offset-step+25,
			t=kv.t,dt=kv.dt,dmax=kv.dmax,src_ent=npc,source_idx=idx,
			label=kick and "walrus_kick" or "zombie_bite",ability_name=anm,exact_tti=false,
			cc=kv.cc,bkb=kv.bkb,
			t0=t0,t_hit=hit,t_exp=math.min(t+0.36,hit+0.14)}
		return true
	end
	local exact_cast = (not in_ch) and (not kv.no_lazy) and ((dly >= 1.1) or (cp >= 1.1))
	if sh == "cone" then

		local rad = (r >= 100) and math.min(r, 1400) or ((kv.d and kv.d >= 100) and math.min(kv.d, 1400) or 500)
		local fx, fy, known = ent_forward(npc)
		if is_morph_spell(anm) and not known then return false end
		local swing=anm=="dark_carnival_frog_shaman_swing"
		local swipe=anm=="dark_carnival_life_stealer_automaton_swipe"
		local cleave=swipe or anm=="dark_carnival_sven_automaton_cleaving_strike"
		if swipe then active["swipe_reach:"..idx]=nil end
		if swing then rad=400 end
		active[id] = {
			id = id, layer = "cast", sh = "cone",
			sweep_pad=swing and 115 or swipe and 28 or cleave and 10 or nil, guarded=swing or cleave or nil,
			t = kv.t, dt = kv.dt or "magic",
			bkb = kv.bkb == true, cc = kv.cc == true,
			dmax = kv.dmax or 1000,
			x = np.x, y = np.y, z = np.z or 0,
			fx = fx, fy = fy, ang = kv.ang or 0.68,
			r = rad, src_ent = npc,
			exact_tti = exact_cast,
			t0 = t0,
			t_hit = (in_ch and 0) or (t0 + math.max(0.25, cp)),
			t_exp = (swing or cleave) and math.min(t+0.3,t0+cp+0.13) or t+0.45,
			label = short_label(anm), ability_name = anm, source_idx = idx,
		}
		return true
	elseif sh == "capsule" then

		local impale=anm=="dark_carnival_nyx_assassin_impale"
		if impale or anm=="dark_carnival_sven_automaton_cleave_wave" then
			if impale and t-(cast_seen["impale:"..idx] or -99)<0.45 then return false end
			local fx,fy,known=ent_forward(npc)
			if not known then return false end
			local launch=t0+cp
			active[id]={id=id,layer="cast",sh="capsule",nyx_aim=impale or nil,sven_wave=not impale or nil,
				windup=true,guarded=true,cc=impale or nil,
				x=np.x,y=np.y,z=np.z or 0,ux=fx,uy=fy,w=kv.w+(impale and 56 or 14),dist=kv.d,spd=kv.spd,
				t=kv.t,dt=kv.dt,dmax=kv.dmax,source_idx=idx,label=impale and "impale_aim" or "cleave_wave",ability_name=anm,
				t0=launch,t_hit=launch,launch=launch,exact_tti=false,
				t_exp=impale and math.min(t+0.20,launch+0.15) or math.min(t+0.25,launch+0.14)}
			return true
		end
		if anm==WHOOPIE or anm==RANGED_ATTACK then
			if t-(cast_seen["shot:"..tostring(idx)] or -99)<0.35 then return false end
			local prev=active[id]
			local launch=(prev and prev.windup and prev.ability_name==anm and prev.t_exp>t and prev.launch) or t+cp
			local fx,fy,known=ent_forward(npc)
			if not known then return false end
			active[id]={id=id,layer="cast",sh="capsule",windup=true,caster_idx=idx,
				whoopie=anm==WHOOPIE,ranged_shot=anm==RANGED_ATTACK,guarded=true,bkb=kv.bkb,
				x=np.x,y=np.y,z=np.z or 0,ux=fx,uy=fy,dist=kv.d,spd=kv.spd,w=kv.w,
				t=kv.t,dt=kv.dt,dmax=kv.dmax,launch=launch,t0=launch,t_hit=launch,
				t_exp=math.min(t+0.18,launch+0.2),exact_tti=false,
				label=anm==WHOOPIE and "whoopie_blast" or "clown_windup",ability_name=anm,source_idx=idx}
			return true
		end
		if anm==H.BACKSTROKE then return H.tide_slide(npc,idx,np,t,true) end
		if anm=="dark_carnival_frogmen_tendrils_of_the_deep" or anm=="dark_carnival_frog_shaman_fish_hex" then
			local fx,fy,known=ent_forward(npc)
			return H.tendrils_aim(idx,np,fx,fy,known,kv,t,anm)
		end

		local bomb = anm == "dark_carnival_lich_automaton_icicle_bomb"
		local chain = anm == "dark_carnival_lich_automaton_chain_frost_linear"
		if chain and t-(cast_seen["lich_wave:"..idx] or -99)<0.62 then return true end
		local direct = anm == "dark_carnival_lich_automaton_icicle"
		if direct and t-(cast_seen["lich_shot:"..idx] or -99)<0.25 then return false end
		local ice = chain or bomb or direct
		local dist = (kv.d and kv.d >= 120) and math.min(kv.d, (chain or is_morph_spell(anm)) and 3000 or ice and 2500 or 1800) or (r >= 120 and r or 750)
		local fx, fy, known = ent_forward(npc)
		if (ice or anm == GUSH or is_morph_spell(anm)) and not known then return false end
		active[id] = {
			id = id, layer = "cast", sh = "capsule",
			t = kv.t, dt = kv.dt or "magic",
			bkb = kv.bkb == true, cc = kv.cc == true,
			dmax = kv.dmax or 1000,
			x = np.x, y = np.y, z = np.z or 0,
			ux = fx, uy = fy,
			dist = dist, w = bomb and math.max(275, r) or chain and math.max(75, r) + 32 or (kv.w and kv.w > 0) and kv.w or 140, ew = kv.ew,
			ice_aim = ice, chain_frost = chain or nil, guarded = ice or anm == GUSH, gush = anm == GUSH,
			series_until=morph_series[anm] and t0+cp+morph_series[anm]+0.08,
			ice_direct = direct, windup = direct, launch = direct and t0 + cp or nil,
			ox = direct and np.x or nil, oy = direct and np.y or nil,
			spd = kv.spd or 1200,
			src_ent = npc,
			exact_tti = exact_cast,
			t0 = direct and t0 + cp or t0,
			t_hit = (in_ch and 0) or (t0 + math.max(0.25, cp)),
			t_exp = t + 0.45,
			label = short_label(anm), ability_name = anm, source_idx = idx,
		}
		return true
	elseif sh == "donut" then

		local prev = active[id]
		local tide = anm==RAVAGE
		local wave_delay = (in_ch and tide and 0 or math.max(0, cp)) + (tide and ch or 0)
		local wave_t0 = (prev and prev.cast_start == t0) and prev.t0 or (t0 + wave_delay)
		active[id] = {
			id = id, layer = "cast", sh = tide and t<wave_t0 and "circle" or "donut", cast_start = t0, ravage = tide,
			t = kv.t, dt = kv.dt or "magic",
			bkb = kv.bkb == true, cc = kv.cc == true,
			dmax = kv.dmax or 1000,
			x = np.x, y = np.y, z = np.z or 0,
			r = (tide and t<wave_t0) and 680 or ((r >= 300) and math.min(r, 20000) or 1400),
			spd = (kv.spd and kv.spd >= 150) and kv.spd or 700,
			band = (kv.band and kv.band >= 100) and kv.band or 220,
			src_ent = npc,
			exact_tti = false,
			t0 = wave_t0,
			t_hit = (tide and t<wave_t0) and wave_t0 or 0,
			t_exp = math.max(t + 0.45, wave_t0 + math.max(2.4, r/math.max(150,kv.spd or 700)+0.25)),
			label = short_label(anm), ability_name = anm, source_idx = idx,
		}
		return true
	elseif kv.pbaoe and ((r >= 120 and r <= 1100) or anm=="aghsfort_explosive_barrel") then

		if anm == "dark_carnival_gaoler_shock" then
			return H.escape.shock(active,npc,idx,np,t,in_ch)
		end
		local is_zone = (sh == "zone") or (in_ch and ch >= 3.0 and dly == 0)
		local hit_delay = (dly > 0) and dly or ((ch > 0 and ch <= 2.5) and ch or math.max(0.25, cp))
		active[id] = {
			id = id, layer = "cast",
			sh = is_zone and "zone" or "circle",
			t = kv.t, dt = kv.dt or "magic",
			bkb = kv.bkb == true, cc = kv.cc == true,
			dmax = kv.dmax or 1000,
			x = np.x, y = np.y, z = np.z or 0,
			r = r,
			src_ent = npc,
			exact_tti = (not is_zone) and not kv.no_lazy and (hit_delay >= 1.15),
			t0 = t0,
			t_hit = is_zone and 0 or (t0 + hit_delay),
			series_until=morph_series[anm] and t0+hit_delay+morph_series[anm]+0.08,
			t_exp = t + 0.45,
			label = short_label(anm), ability_name = anm, source_idx = idx,
		}
		return true
	end
	return false
end

