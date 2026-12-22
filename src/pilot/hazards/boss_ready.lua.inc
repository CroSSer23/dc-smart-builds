function H.clown_jump(npc,idx,p,t,start,impact)
	local id="clown_jump:"..idx
	local old=active[id]
	if old and old.src_ent==npc and old.t_exp>t then
		start=math.min(old.t0,start)
		impact=math.min(old.t_hit,impact)
	end
	local name="giga_clown_jump_smash"
	active["jump_ready:"..idx]=nil
	active[id]={id=id,layer="cast",sh="circle",label=name,ability_name=name,source_idx=idx,
		x=p.x,y=p.y,z=p.z or 0,r=KV_ABILITIES[name].r,src_ent=npc,
		t=TIER_LETHAL,dt="phys",bkb=true,dmax=4200,cc=true,guarded=true,
		landing="smash",jump_smash=true,eta=impact,t0=start,t_hit=impact,t_exp=impact+0.14,exact_tti=false}
	return true
end

function H.giant_ready(hero,npc,idx,p,me,t,casting)
	local id="smash_ready:"..idx
	active[id]=nil
	if casting or (p.x-me.x)^2+(p.y-me.y)^2>620^2 or not NPC.IsRanged(hero) then return end
	local range=(NPC.GetAttackRange(hero) or 0)+(NPC.GetAttackRangeBonus(hero) or 0)
	if range<475 or NPC.IsStunned(npc) or NPC.IsChannellingAbility(npc)
		or NPC.HasState(npc,Enum.ModifierState.MODIFIER_STATE_HEXED)
		or NPC.HasState(npc,Enum.ModifierState.MODIFIER_STATE_SILENCED) then return end
	local ab=NPC.GetAbility(npc,"giant_clown_melee_smash")
	if not ab or (Ability.GetLevel(ab) or 0)<=0 or Ability.IsHidden(ab)
		or (Ability.GetCooldown(ab) or 0)>0.25 then return end
	for _,h in pairs(active) do
		if h.landing=="smash" and h.source_idx==idx and t<h.t_exp then return end
	end
	active[id]={id=id,layer="guard",sh="zone",label="smash_ready",smash_ready=true,source_idx=idx,
		x=p.x,y=p.y,z=p.z or 0,r=math.min(435,range-50),t=TIER_HEAVY,dt="phys",bkb=true,dmax=0,cc=false,
		guarded=true,precaution=true,t0=t,t_hit=0,t_exp=t+0.18,exact_tti=false}
end

function H.clown_ready(hero,npc,idx,p,me,t,casting)
	local id="jump_ready:"..idx
	active[id]=nil
	if (p.x-me.x)^2+(p.y-me.y)^2>810^2 then return end
	local jump=active["clown_jump:"..idx]
	if jump and jump.src_ent==npc and t<jump.t_exp then
		jump.x,jump.y=p.x,p.y
		return
	end
	local ab=NPC.GetAbility(npc,"giga_clown_jump_smash")
	if not ab or (Ability.GetLevel(ab) or 0)<=0 or Ability.IsHidden(ab) then return end
	local cd=math.max(0,Ability.GetCooldown(ab) or 0)
	if cd>0.38 then
		local length=Ability.GetCooldownLength and Ability.GetCooldownLength(ab) or 0
		local age=length-cd
		if length>1 and age>=0 and age<0.92 then
			return H.clown_jump(npc,idx,p,t,t-age,t-age+1)
		end
		return
	end
	if casting or NPC.IsStunned(npc) or NPC.IsChannellingAbility(npc) or
		NPC.HasState(npc,Enum.ModifierState.MODIFIER_STATE_HEXED) or
		NPC.HasState(npc,Enum.ModifierState.MODIFIER_STATE_SILENCED) then return end
	if not NPC.IsRanged(hero) or (NPC.GetAttackRange(hero) or 0)<425 then return end
	active[id]={id=id,layer="cast",sh="circle",label="jump_ready",jump_ready=true,source_idx=idx,
		x=p.x,y=p.y,z=p.z or 0,r=387,t=TIER_HEAVY,dt="phys",bkb=true,dmax=0,cc=false,
		guarded=true,precaution=true,t0=t,t_hit=t+0.54+cd,t_exp=t+0.19,exact_tti=false}
end

function H.flop_ready(npc,idx,p,hpos,t)
	local id="flop_ready:"..idx
	active[id]=nil
	local dx,dy=hpos.x-p.x,hpos.y-p.y
	local d2=dx*dx+dy*dy
	if d2>860^2 or d2<160^2 or not NPC.IsRunning(npc) or NPC.IsStunned(npc)
		or NPC.HasState(npc,Enum.ModifierState.MODIFIER_STATE_SILENCED) then return end
	local fx,fy,known=ent_forward(npc)
	if not known or dx*fx+dy*fy<math.sqrt(d2)*0.84 then return end
	local ab=NPC.GetAbility(npc,"dark_carnival_undead_ogre_seal_flop")
	if not ab or (Ability.GetLevel(ab) or 0)<=0 or Ability.IsHidden(ab) or Ability.IsInAbilityPhase(ab) then return end
	local cd=math.max(0,Ability.GetCooldown(ab) or 0)
	if cd>0.27 then return end
	local lead=math.min(105,(NPC.GetMoveSpeed(npc) or 320)*(cd+0.12))
	active[id]={id=id,layer="cast",sh="circle",label="flop_ready",source_idx=idx,
		x=p.x+fx*(400+lead),y=p.y+fy*(400+lead),z=p.z or 0,r=372,
		t=TIER_HEAVY,dt="phys",cc=false,bkb=true,dmax=0,guarded=true,precaution=true,
		t0=t,t_hit=t+0.78+cd,t_exp=t+0.15,exact_tti=false,flop_ready=true}
end

function H.track_flop(npc,idx,p,t,windup)
	active["flop_ready:"..idx]=nil
	local key="cast:"..idx
	local cast=active[key]
	local prev=active["flop_next:"..idx]
	local track=prev and prev.track
	local fx,fy=ent_forward(npc)
	if not track or t<track.t or t-track.t>0.45 or (p.x-track.x)^2+(p.y-track.y)^2>600^2 then
		track={x=p.x,y=p.y,t=t,ux=fx,uy=fy,speed=550,step=400,progress=0}
	elseif windup then
		track.ux,track.uy=fx,fy
		track.x,track.y,track.t=p.x,p.y,t
	else
		local dx,dy,dt=p.x-track.x,p.y-track.y,t-track.t
		local ds=math.sqrt(dx*dx+dy*dy)
		if dt>0 and ds>=7 then
			local speed=ds/dt
			if speed>120 and speed<1800 then
				track.ux,track.uy=dx/ds,dy/ds
				track.speed=track.speed*0.55+speed*0.45
				track.progress=track.progress+ds
				while track.progress>=track.step do
					track.progress=track.progress-track.step
					track.step=math.max(100,track.step-50)
				end
			end
			track.x,track.y,track.t=p.x,p.y,t
		elseif dt>0.2 then
			track.x,track.y,track.t=p.x,p.y,t
		end
	end
	local remaining=track.step-track.progress
	local delay=windup and math.max(0,(cast and cast.t_hit or t+0.4)-t) or 0
	local eta=t+delay+remaining/track.speed
	local function landing(id,label,d,hit)
		active[id]={id=id,layer="guard",sh="circle",label=label,t=TIER_LETHAL,dt="phys",cc=true,
			r=360,guarded=true,x=p.x+track.ux*d,y=p.y+track.uy*d,z=p.z,landing="flop",eta=hit,
			t0=t,t_hit=hit,t_exp=t+0.28,dmax=1200,source_idx=idx,track=track,flop=true}
	end
	landing("flop_next:"..idx,"ogre_seal_landing",remaining,eta)
	local step=math.max(100,track.step-50)
	local second="flop_second:"..idx
	if track.step>100 and eta+step/track.speed-t<=1.62 then
		landing(second,"ogre_seal_followup",remaining+step,eta+step/track.speed)
	else active[second]=nil end
	if cast then
		cast.flop,cast.guarded=true,true
		cast.ux,cast.uy=track.ux,track.uy
		cast.dist=remaining+math.max(100,track.step-50)
		cast.spd=track.speed
		if not windup then cast.t_hit=math.min(t+0.18,eta) end
	end
end

function H.sven_ready(hero,npc,idx,np,p,t,casting)
	local id="cleave_ready:"..idx
	active[id]=nil
	if casting or NPC.IsStunned(npc) or NPC.IsChannellingAbility(npc)
		or NPC.HasState(npc,Enum.ModifierState.MODIFIER_STATE_HEXED)
		or NPC.HasState(npc,Enum.ModifierState.MODIFIER_STATE_SILENCED) then return end
	local dx,dy=p.x-np.x,p.y-np.y
	local d=math.sqrt(dx*dx+dy*dy)
	if d>815 then return end
	local fx,fy,known=ent_forward(npc)
	if not known then return end
	local ab=NPC.GetAbility(npc,"dark_carnival_sven_automaton_cleaving_strike")
	if not ab or (Ability.GetLevel(ab) or 0)<=0 or Ability.IsHidden(ab) or Ability.IsInAbilityPhase(ab) then return end
	local rage=NPC.HasModifier(npc,"modifier_dark_carnival_sven_automaton_gods_strength")
		or NPC.HasModifier(npc,"modifier_sven_gods_strength")
	local cd=math.max(0,Ability.GetCooldown(ab) or 0)
	if cd>(rage and 0.50 or 0.30) then return end
	local dot=(dx*fx+dy*fy)/math.max(1,d)
	local advancing=NPC.IsRunning and NPC.IsRunning(npc) and dot>0.67
	local lead=advancing and math.min(rage and 180 or 110,(NPC.GetMoveSpeed(npc) or 320)*(0.18+cd)) or 0
	if dot<(rage and 0.22 or 0.35) and d>65 then return end
	local reach=(rage and 552 or 512)+lead
	if d>reach+140 then return end
	local h={id=id,layer="cast",sh="cone",label="cleave_ready",cleave_ready=true,source_idx=idx,
		x=np.x,y=np.y,z=np.z or 0,r=reach,ang=rage and 1.37 or 1.23,fx=fx,fy=fy,
		t=TIER_HEAVY,dt="phys",bkb=true,dmax=0,cc=false,guarded=true,precaution=true,
		t0=t,t_hit=t+0.46+cd,t_exp=t+0.15,exact_tti=false}
	active[id]=h
end

function H.swipe_reach(hero,npc,idx,np,hpos,t)
	local key="swipe_reach:"..idx
	local dx,dy=hpos.x-np.x,hpos.y-np.y
	local d=math.sqrt(dx*dx+dy*dy)
	if d>1130 or NPC.IsStunned(npc) or NPC.HasState(npc,Enum.ModifierState.MODIFIER_STATE_HEXED)
		or NPC.HasState(npc,Enum.ModifierState.MODIFIER_STATE_SILENCED) then
		active[key]=nil
		return
	end
	local rage=false
	for _,id in ipairs(H.LS_RAGE_MODS) do
		if NPC.HasModifier(npc,id) and H.ls_rage(id,NPC.GetModifier and NPC.GetModifier(npc,id)) then
			rage=true
			break
		end
	end
	local fx,fy,known=ent_forward(npc)
	local dot=known and (dx*fx+dy*fy)/math.max(1,d) or nil
	local hp=Entity.GetHealth(hero)/math.max(1,Entity.GetMaxHealth(hero))
	local abname="dark_carnival_life_stealer_automaton_swipe"
	if not rage then
		local ab=NPC.GetAbility(npc,abname)
		if not ab or not dot or dot<0.48 or (hp>=0.48 and not NPC.IsRanged(hero))
			or (Ability.GetLevel(ab) or 0)<=0 or Ability.IsHidden(ab)
			or (Ability.GetCooldown(ab) or 0)>0.36 or NPC.IsChannellingAbility(npc) then
			active[key]=nil
			return
		end
	end
	local h=active[key]
	if not h or h.src_ent~=npc or t>h.t_exp or t<h.t0 then
		h={id=key,layer="cast",sh="moving_unit",swipe_reach=true,guarded=true,
			precaution=true,t=2,dt="phys",bkb=true,cc=false,dmax=0,source_idx=idx,
			src_ent=npc,vx=0,vy=0,sx=np.x,sy=np.y,sample=t,
			t_hit=0,exact_tti=false}
		active[key]=h
	end
	H.escape.sample_motion(h,np,t)
	local closing=(h.vx*dx+h.vy*dy)>75*d
	local flank=rage and NPC.IsRanged(hero) and H.ls_flank(d,dot,closing,hp)
	h.r=flank and 350 or (rage and 552 or 512)
	h.lead=rage and 0.43 or (closing and 0.37 or 0.27)
	h.label=rage and "rage_swipe" or "swipe_reach"
	h.x,h.y,h.z,h.t0,h.t_exp=np.x,np.y,np.z or 0,t,t+0.20
end

function H.tusk_windup(npc,idx,p,t)
	local name="dark_carnival_undead_tusk_bone_ball"
	local id="tusk_windup:"..idx
	local ab=NPC.GetAbility(npc,name)
	if not ab then active[id]=nil;return end
	local cd=Ability.GetCooldown(ab) or 0
	local phase=Ability.IsInAbilityPhase(ab)
	if not phase and cd<=0 then active[id]=nil;return end
	local kv=KV_ABILITIES[name]
	local length=Ability.GetCooldownLength and Ability.GetCooldownLength(ab) or 0
	if not length or length<=0 then length=21 end
	local age=phase and -kv.cp or length-cd
	local old=active[id]
	if age< -0.3 or age>=kv.dly+0.12 then active[id]=nil;return end
	local release=t+kv.dly-age
	if old and old.src_ent==npc and t>=old.t0 and math.abs(old.t_hit-release)<0.4 then
		release=math.min(old.t_hit,release)
		if t>=release+0.12 then active[id]=nil;return end
	end
	local h=old or {}
	h.id,h.layer,h.sh,h.bone_windup=id,"tusk","circle",true
	h.src_ent,h.source_idx,h.ability_name,h.label=npc,idx,name,"bone_windup"
	h.t,h.dt,h.cc,h.dmax,h.guarded=kv.t,kv.dt,true,kv.dmax,true
	h.x,h.y,h.z,h.r=p.x,p.y,p.z or 0,330+38
	h.t0,h.t_hit,h.t_exp,h.exact_tti=t,release,math.min(release+0.12,t+0.23),false
	active[id]=h
end
