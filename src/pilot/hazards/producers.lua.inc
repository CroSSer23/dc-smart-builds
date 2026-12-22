function H.weight(h)
	local w=h.t==TIER_LETHAL and 3 or (h.t==TIER_HEAVY and 1.8 or 0.9)
	return h.cc and math.max(w,2.2) or w
end

H.BACKSTROKE="dark_carnival_tidehunter_automaton_backstroke"
H.leaps={}

function H.lich_shield(ent)
	return NPC.HasModifier(ent,"modifier_lich_frost_shield")
		or NPC.HasModifier(ent,"modifier_dark_carnival_lich_automaton_lich_frost_shield")
end


H.fire_tracks={}
function H.elite_fire(npc,idx,p,t)
    if not NPC.HasModifier(npc,"modifier_dark_carnival_elite_burning")
        and not NPC.HasModifier(npc,"modifier_dark_carnival_elite_burning_aura") then return end
    if is_ally_npc(npc) then return end
    if not H.fire_tracks[idx] and Log and Log.Write then
        Log.Write("[DC-Dodger] elite_burning "..idx.." "..(safe_uname(npc) or "?"))
    end
    H.escape.burning(active,H.fire_tracks,npc,idx,p,t)
end


function H.tide_slide(npc,idx,p,t,charging)
	local id="slide:"..tostring(idx)
	local old=active[id]
	if old and (old.src_ent~=npc or old.t_exp<=t) then active[id]=nil;old=nil end
	if not charging then
		if old or not NPC.HasModifier(npc,"modifier_"..H.BACKSTROKE) then return end
	elseif old and old.moved then return true end
	local fx,fy,known=ent_forward(npc)
	if not known then return false end
	local kv=KV_ABILITIES[H.BACKSTROKE]
	local launch=old and old.launch or t+(charging and kv.cp or 0)
	active[id]={id=id,layer="slide",sh="capsule",slide=true,src_ent=npc,
		x=p.x,y=p.y,z=p.z,ox=p.x,oy=p.y,ux=fx,uy=fy,dist=kv.d,range=kv.d,
		w=math.max(kv.w,KV_ABILITIES["dark_carnival_tidehunter_automaton_gush"].w)+36,spd=kv.spd,t=kv.t,dt=kv.dt,
		dmax=kv.dmax,launch=launch,t0=launch,t_hit=launch,guarded=true,
		t_exp=launch+kv.d/kv.spd+0.12,exact_tti=true,
		label="backstroke",ability_name=H.BACKSTROKE,source_idx=idx}
	return true
end


function H.track_slide(h,t)
	local npc=h.src_ent
	if not Entity.IsEntity(npc) or not Entity.IsAlive(npc) then active[h.id]=nil return end
	if t<h.launch-0.1 or Entity.IsDormant(npc) then return end
	local p=Entity.GetAbsOrigin(npc)
	local dx,dy=p.x-h.ox,p.y-h.oy
	local d=math.sqrt(dx*dx+dy*dy)
	if d>=36 and d<=h.range+100 and d>(h.moved or 0)+4 then
		h.ux,h.uy=dx/d,dy/d
		h.x,h.y,h.t0,h.moved=p.x,p.y,t,d
		h.dist=math.max(0,h.range-d)
		h.t_exp=t+h.dist/h.spd+0.12
	elseif d>h.range+100 or t-h.t0>0.24 then
		active[h.id]=nil
	end
end


function H.onslaught(npc,idx,p,t)
	local name="dark_carnival_primal_beast_boss_onslaught"
	local prefix="modifier_"..name
	local moving=NPC.HasModifier(npc,prefix.."_movement")
	local id="onslaught:"..idx
	local h=active[id]
	if not moving and not NPC.HasModifier(npc,prefix.."_windup") then
		active[id]=nil
		return
	end
	local fx,fy,known=ent_forward(npc)
	local spec=KV_ABILITIES[name]
	if not h or h.running~=moving or h.src_ent~=npc or t>=h.t_exp then
		local duration=moving and spec.dur or spec.dly
		local mod=NPC.GetModifier and NPC.GetModifier(npc,prefix..(moving and "_movement" or "_windup"))
		local stop=mod and Modifier.GetDieTime and Modifier.GetDieTime(mod)
		if type(stop)~="number" or stop<=t or stop>t+duration+0.5 then stop=t+duration end
		if not known and not h then return end
		h={id=id,layer="charge",sh="capsule",charge=true,guarded=true,running=moving,static_beam=not moving,
			t=TIER_LETHAL,dt="phys",cc=true,bkb=true,dmax=3120,src_ent=npc,source_idx=idx,
			w=spec.r+22,spd=spec.spd,ux=known and fx or h.ux,uy=known and fy or h.uy,
			label=moving and "primal_charge" or "primal_windup",ability_name=name,
			stop=stop,exact_tti=false,t_hit=moving and 0 or stop}
		active[id]=h
		if moving then
			for key,v in pairs(active) do
				if v.layer=="pt" and v.src_ent==npc and v.static_beam and v.label=="primal_beast_onslaught" then active[key]=nil end
			end
		end
	end
	if moving and h.x then
		local dx,dy=p.x-h.x,p.y-h.y
		local d=math.sqrt(dx*dx+dy*dy)
		local dt=t-h.t0
		if dt>0 and d>16 and d<dt*3200+64 then
			h.ux,h.uy=dx/d,dy/d
			local speed=d/dt
			if speed>850 and speed<2700 then h.spd=h.spd*0.65+speed*0.35 end
		end
	elseif known then
		h.ux,h.uy=fx,fy
	end
	h.x,h.y,h.z,h.t0=p.x,p.y,p.z,t
	h.dist=h.spd*(moving and math.max(0.06,h.stop-t) or spec.dur)
	h.t_exp=t+0.30
end


function H.archer_lane(npc,idx,p,t,channel)
	local key="archer:"..idx
	local name="jester_arrow_barrage"
	local kv=KV_ABILITIES[name]
	local fx,fy,known=ent_forward(npc)
	local h=active[key]
	if not known or not kv then return false end
	if not h or h.src_ent~=npc or t<h.t0 or t>h.t_exp then
		h={id=key,layer="cast",sh="capsule",static_beam=true,volley=true,guarded=true,
			src_ent=npc,source_idx=idx,ability_name=name,label="jester_barrage",
			t=2,dt="phys",bkb=true,w=kv.w,dist=kv.d,spd=kv.spd,dmax=3*kv.dmax,
			exact_tti=false,t0=t,t_hit=t+kv.cp}
		active[key]=h
	end
	if channel then h.t_hit=0 end
	h.ux,h.uy,h.x,h.y,h.z=fx,fy,p.x,p.y,p.z or 0
	h.t_exp=t+0.20
	return true
end


function H.bubble_lane(npc,idx,p,t,channel)
	local fx,fy,known=ent_forward(npc)
	if not known then return false end
	local id="bubble_lane:"..idx
	local h=active[id]
	if not h or h.src_ent~=npc or t<h.t0 or t>h.t_exp then
		local kv=KV_ABILITIES.dark_carnival_bubble_cannon
		h={id=id,layer="cast",sh="cone",bubble_lane=true,volley=true,guarded=true,
			src_ent=npc,source_idx=idx,label="bubble_volley",precaution=true,
			t=2,dt="magic",bkb=false,r=kv.d,ang=math.rad(15),sweep_pad=kv.w,
			dmax=0,exact_tti=false,t0=t,t_hit=t+kv.cp}
		active[id]=h
	end
	if channel then h.t_hit=0 end
	h.fx,h.fy,h.x,h.y,h.z=fx,fy,p.x,p.y,p.z or 0
	h.t_exp=t+0.20
	return true
end


function H.morph_field(npc,idx,np,t)
	if safe_uname(npc)~="npc_dota_morphling_automaton" or is_ally_npc(npc) then return false end
	local id="cast:"..idx
	local h=active[id]
	if not h or not h.morph_field or t<h.t0 or t>=h.t_exp then
		h={id=id,layer="cast",sh="zone",t=TIER_LETHAL,dt="magic",dmax=1400,guarded=true,
			src_ent=npc,source_idx=idx,label="morph_freezing_field",ability_name=MORPH.."crystal_maiden_freezing_field",
			t0=t,t_hit=0,morph_field=true,r=1175+320,exact_tti=false}
		active[id]=h
	end
	h.x,h.y,h.z,h.t_exp=np.x,np.y,np.z or 0,t+0.20
	return true
end
