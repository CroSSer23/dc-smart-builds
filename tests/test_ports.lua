local f = assert(io.open(assert(arg[1]), "rb"))
local src = f:read("a"):gsub("\r\n","\n")
f:close()
local function cut(first, last)
	local i = assert(src:find(first, 1, true), first)
	return src:sub(i, assert(src:find(last, i + #first, true), last) - 1)
end
local function run(code, env)
	return assert(load(code, "test", "t", setmetatable(env, {__index=_G})))()
end
local function yes() return true end
local function no() return false end

do
	local items = run(cut('__loaders["assets.dc_item_ids"]', '__loaders["assets.dc_hero_plan"]') ..
		'return __loaders["assets.dc_item_ids"]()', {__loaders={}})
	assert(items.item_dark_carnival_affix_mars_arena_of_blood_dc_duration == 13375)
	assert(items.item_dark_carnival_affix_relic_wizards_staff_health_restoration_pct == 13329)
	for _, id in ipairs({13375,13329}) do
		local n = 0
		for _, v in pairs(items) do if v == id then n = n+1 end end
		assert(n == 1)
	end
	local function track(ids)
		local env = {M={load=yes, save=yes, souvenirs={}, pending_souvenirs={}},
			__require=function() return ids end, Log={Write=yes}}
		run(cut("local SV_VALID", "local function relic_counts") ..
			cut("local function clean_souvenir_key", "function M.commit_pending_souvenirs"),env)
		return env.M
	end
	local m = track(items)
	assert(m.mark_pending_souvenir("modifier_item_dark_carnival_relic_tailwind_stack"))
	assert(m.pending_souvenirs.tailwind and not m.mark_pending_souvenir("tailwind"))
	assert(not m.mark_pending_souvenir("internal_unknown"))
	assert(track({}).mark_pending_souvenir("fallback"))
end

do
	local roles = {axe="TANK_AURA", dazzle="SUPPORT_HEAL", sniper="CARRY_BOSS"}
	local env = {TEAM={BOT_TIER_BONUS={},hero_primary_role=function(n) return roles[n] end,role_score=function() return 0 end}}
	local select_hero = run(cut("local function role_ranked_order", "local function try_pick") ..
		"return function(order,picked_names,mode,d5)\n" .. cut('local mode_tag = "list"', "local detail, locked") ..
		"return order[1],mode_tag end",env)
	local order = {"sniper","dazzle","axe"}
	assert(select_hero(order,{},2)=="axe")
	assert(select_hero(order,{"axe"},2)=="dazzle")
	assert(select_hero(order,{},2,true)=="sniper")
	assert(select_hero(order,{},1)=="sniper")
	assert(select_hero({"sniper"},{},2)=="sniper")
end

print("catalog, souvenirs and role selection OK")

do
	local inventory = {"helm","stone"}
	local env = {B={}, buyer={gold=1200}, Heroes={GetLocal=yes}, Entities={Contains=yes},
		Ability={GetName=function(x) return x end}, Entity={GetIndex=function(x) return #x end},
		NPC={GetItemByIndex=function(_,slot) return inventory[slot+1] end}}
	local B, buyer = env.B, env.buyer
	B.count_owned=function(name) return name == inventory[1] and 1 or 0 end
	run(cut("function B.craft_signature()", "local function auto_buy()"),env)
	local receipt = B.purchase_receipt
	local ce = {sent=0, item="plate", before=0, price=200}
	buyer.craft_expect=ce
	assert(receipt(.3,1000)=="wait" and receipt(1.61,1000)=="unverified")
	assert(receipt(.94,1200)=="wait" and receipt(.96,1200)=="retry")
	inventory[1]="plate"
	assert(receipt(.1,1000)=="delivered" and receipt(.8,1200)=="wait" and receipt(1.61,1200)=="delivered")
	env.Entities.Contains=no
	assert(B.craft_signature()==nil)
	env.Entities.Contains=yes
	ce.unknown, ce.sig, ce.price=true, B.craft_signature(), 0
	inventory[1], inventory[2]=inventory[2], inventory[1]
	assert(receipt(1,1200)=="retry")
	inventory[1]="new"
	assert(receipt(.1,1200)=="delivered")
	buyer.craft_expect=nil
	buyer.active={item="finish",before_count=0,receipt={sent=0,item="new",before=0}}
	assert(receipt(.97,1200)=="wait" and receipt(1.4,1200)=="delivered" and not buyer.active.receipt)
	run(cut("function B.can_start_part", "function B.pick_partial_craft"),env)
	B.is_raw_component=yes
	B.part_priority=function() return 1 end
	local o, pt = {item="gear",pinned=true}, {price=330,item="gem"}
	assert(not B.can_start_part(o,pt,0,5,6,3,600,2600,"gear",false))
	assert(B.can_start_part(o,pt,1,5,6,3,600,2600,"gear",false))
	assert(B.can_start_part(o,pt,0,3,6,3,1000,2600,"gear",false))
end

do
	local env={B={affix_name=function(aug) return aug and aug.ability end}}
	run(cut("function B.socket_score", "local function socket_advice"),env)
	local s={{index=0,empty=true},{index=1,empty=true},{index=2,empty=true}}
	local adj, all={ability="item_dark_carnival_affix_support_adjacent"},{ability="item_dark_carnival_affix_support_all"}
	local score=env.B.socket_score
	assert(not score(500,adj,{s[1]},s[1]) and not score(500,all,{s[1]},s[1]))
	assert(score(500,adj,s,s[2])>score(500,adj,s,s[1]))
	assert(score(500,all,s,s[2])>score(500,all,{s[1],s[2]},s[2]))
	assert(score(500,{},s,s[1])>score(500,{},s,s[2]))
	s[2].ability,s[2].empty=adj.ability,false
	assert(score(500,{},s,s[1])>500)
end

print("craft receipts, component starts and amplifier locations OK")

do
	local env={fight={},Entities={Contains=function(u) return u~=0 end},Enum={},NPC={}}
	run(cut("function fight.can_heal","function hb.oracle"),env)
	assert(env.fight.can_heal(1) and not env.fight.can_heal(0))
	env.Enum.ModifierFunction={MODIFIER_PROPERTY_DISABLE_HEALING=7}
	env.NPC.GetModifierProperty=function(u,prop) assert(prop==7) return u==1 and 1 or 0 end
	assert(not env.fight.can_heal(1) and env.fight.can_heal(2))
	env.NPC.GetModifierProperty=error
	assert(env.fight.can_heal(1))
end

do
	local env={rd={},sent={[10]=1},Entity={GetIndex=function() return 10 end},Entities={Contains=yes},
		NPC={HasModifier=no},fight={is_ab=yes,has_relic=function(_,name) return name=="shukuchi" end}}
	run(cut("function rd.shukuchi_ready","function fight.reactive_defense_tick"),env)
	local ready=env.rd.shukuchi_ready
	assert(not ready(1,10,4.9) and ready(1,10,5))
	env.NPC.HasModifier=yes
	assert(not ready(1,10,6))
	env.NPC.HasModifier,env.NPC.GetModifier=no,yes
	env.Modifier={GetAbility=function() return 2 end}
	env.Ability={GetCooldown=function() return 1 end}
	assert(not ready(1,10,6))
end

do
	local env={rd={shared={}},origin=function() return 0,0 end, special=function() return 0 end,
		dist=function(x,y,a,b) return math.sqrt((x-a)^2+(y-b)^2) end,
		Entity={GetAbsOrigin=function() return {z=0} end,GetHealth=function() return 1 end,GetMaxHealth=function() return 1 end}, NPC={HasModifier=no},
		GameRules={GetGameTime=function() return 1 end},
		hb={find_ab=function(_,names) if names[1]=="ursa_earthshock" then return 1 end end,
			ready_ok=yes, hero_forward=function() return 1,0 end, unsafe=no, mc_open=yes, cast_nt=yes, contact=function() return 0,false end},
		fight={safe_dash=yes,has_relic=no,volley_target=yes,elite=no}}
	run(cut("function hb.ursa(","function hb.troll_warlord("),env)
	local c={units={{x=250,y=0},{x=550,y=0}},mana=1}
	local hop=env.hb.ursa
	assert(hop(1,c))
	env.rd.shared.dc_dodger_pending=true
	assert(not hop(1,c))
	env.rd.shared.dc_dodger_pending=false
	c.units[2].vx=400
	assert(not hop(1,c))
	env.fight.elite=yes
	assert(hop(1,c))
	c.kiting=true
	assert(not hop(1,c))
	c.kiting=false
	env.hb.mc_open=no
	assert(not hop(1,c))
	env.hb.mc_open,env.hb.hero_forward=yes,no
	assert(not hop(1,c))
end

print("heal immunity, Shukuchi cooldown and Earthshock prediction OK")

do
	local function vec(x,y,z)
		return setmetatable({x=x,y=y,z=z}, {__sub=function(a,b)
			return {Length2D=function() return math.sqrt((a.x-b.x)^2+(a.y-b.y)^2) end}
		end})
	end
	local act, accepted, t, calls, last, keep = "redirect", true, 1, 0, nil, false
	local dest, redirect = vec(500,0,0),vec(0,220,0)
	local env={now=function() return t end,Vector=vec,log=yes,hero_and_player=function() return 1,2 end,
		Heroes={GetLocal=yes}, Entities={Contains=yes}, Entity={GetAbsOrigin=function() return vec(0,0,0) end}, fight={largo_active=no},
		ext={mode=function() return 2 end,custom=yes,attackable=yes,swing_unsafe=no,block_orders={},PURSUIT={},
			can_keep=function() return keep end}, ui={ported_extra={Get=yes}}, shared={dc_dodger_native_active=true},
		run={task="backstage",encounter="room",_dodger={filter_order=function() return act, redirect end}},
		NPC={IsRunning=yes,IsStunned=no,GetUnitName=function() return "unit" end},
		ORDER={DOTA_UNIT_ORDER_MOVE_TO_POSITION=1,DOTA_UNIT_ORDER_ATTACK_MOVE=2,DOTA_UNIT_ORDER_ATTACK_TARGET=3,DOTA_UNIT_ORDER_HOLD_POSITION=4},
		Player={PrepareUnitOrders=function(_,kind,target,pos)
			calls, last=calls+1,{kind=kind,target=target,pos=pos}
			return accepted
		end}}
	local move,attack=run(cut("function ext.remember_walk", "local function stalled(") ..
		cut("local function attack(npc)", "local function objective_walk(") .. "return move_to, attack",env)
	local r, sh=env.run,env.shared
	move(dest,true)
	assert(last.kind==1 and last.pos==redirect and r.last_move.pos==redirect and not r.last_move.attack and sh.goal.y==220)
	r.redirect_move=nil
	attack(7)
	assert(last.kind==1 and not r.last_move.attack_target and not r.swing)
	act="allow"
	attack(7)
	assert(last.kind==3 and last.target==7 and r.last_move.attack_target==7)
	attack(7)
	assert(calls==3)
	move(dest)
	move(dest)
	assert(calls==4)
	r.encounter="new"
	move(dest)
	assert(calls==5)
	t, r.revived=1.1,1.1
	move(dest)
	assert(calls==6)
	t,sh.dodge_until=1.4,1.3
	move(dest)
	assert(calls==7)
	keep=true
	move(redirect)
	assert(calls==7 and r.last_move.pos==dest)
	keep,act=false,"block"
	move(redirect)
	assert(last.kind==4 and not sh.goal and not r.last_move)
	act,accepted="redirect",false
	attack(7)
	assert(not r.last_move and not sh.goal)
end

do
	local queries=0
	local danger=false
	local env={shared={},run={},plates={grid_ok=yes}, __require=function()
		return {query=function(x,y,t,filter,pad)
			queries=queries+1
			assert(pad==36 and x==150 and y==50 and filter({sh="circle"},.5) and not filter({sh="tracking"},.1))
			return {danger=danger and t>1.2 and 1 or 0}
		end}
	end}
	run(cut("function plates.blink_safe", "function plates.door_boost"),env)
	local p={x=150,y=50,z=0}
	assert(env.plates.blink_safe(p,1) and queries==2)
	danger=true
	assert(not env.plates.blink_safe(p,1) and queries==4)
	env.shared.dc_dodger_pending=true
	assert(not env.plates.blink_safe(p,1) and queries==4)
end

print("redirect, keep, block, rejection, room, revival and Blink OK")

do
	local env = {fight={volley_target=yes}, hb={hero_forward=function() return 1,0 end}, rd={shared={}},
		Entity={IsAlive=yes, IsDormant=no, GetAbsOrigin=function() return {x=0,y=0,z=0} end},
		Entities={Contains=function(n) return n==1 or not n.removed end}, special=function() return 0 end,
		origin=function(n) assert(not n.removed) return n.x,n.y end}
	run(cut("function hb.void_exit_plan","function hb.void_spirit("),env)
	local ctx={tag="dc_selfplay",hp=1,units={}}
	for _, y in ipairs({-175,0,175}) do
		local npc={x=520,y=y}
		ctx.units[#ctx.units+1]={npc=npc,x=520,y=y}
	end
	local function arm() return env.hb.void_exit_plan(1,ctx,1,1,1,275) end
	local function choose(safe, removed)
		local p=assert(arm())
		p.start=1
		assert(not env.fight.void_portal(p,1.6,safe))
		ctx.units[1].npc.removed=removed
		local x,y=env.fight.void_portal(p,1.8,safe)
		ctx.units[1].npc.removed=nil
		assert(not env.fight.void_portal(p,1.83,safe))
		return x,y
	end
	local x,y=choose(yes)
	assert(x==520 and y==0 and not choose(no) and not choose(yes,true))
	for _,k in ipairs({"kiting","boss_fight","exit_rush","dodge_only"}) do
		ctx[k]=true
		assert(not arm())
		ctx[k]=nil
	end
	env.log=function() end
	env.ext,env.run,env.ui,env.spot,env.shared={},{on=true},{fight={Get=yes}},{point_hazard=function() return 0 end},{}
	env.PILOT,env.wants,env.hp_frac,env.NPC={yielding=no},no,function() return 1 end,{HasModifier=no}
	env.plates,env.clear_line,env.ORDER={tree_blocked_pt=no,blink_safe=yes},yes,{DOTA_UNIT_ORDER_MOVE_TO_POSITION=5}
	local moves=0
	env.Vector=function(a,b,c) return {x=a,y=b,z=c} end
	local issued,redirected=true,false
	env.order=function(kind,_,p)
		assert(kind==5 and p.x==520 and p.y==0)
		moves=moves+1
		return issued,p,redirected
	end
	run(cut("function ext.void_phase_tick","local function selfplay_on_update_body"),env)
	local function tick(t) return env.ext.void_phase_tick(1,t) end
	env.fight.void_phase=arm()
	assert(not tick(1.57) and not env.fight.void_phase)
	env.NPC.HasModifier=yes
	env.fight.void_phase=arm()
	assert(tick(1.1) and tick(1.7) and tick(1.9) and tick(1.94) and moves==1)
	for _,pair in ipairs({{env.ext,"foreign_t",1.2},{env.PILOT,"yielding",yes},{env.run,"arrow",true}}) do
		env.fight.void_phase=arm()
		assert(tick(1.1) and tick(1.7))
		local prev=pair[1][pair[2]]
		pair[1][pair[2]]=pair[3]
		assert(not tick(1.9) and not env.fight.void_phase and moves==1)
		pair[1][pair[2]]=prev
	end
	local function start()
		moves=0
		env.fight.void_phase=assert(arm())
		assert(tick(1.1) and tick(1.7))
		return env.fight.void_phase
	end
	env.ext.reason,env.ext.last_trigger="manual",9
	local p=start()
	env.run.next_order,env.run.next_think=1.92,2
	assert(tick(1.87) and moves==0 and not p.done and env.run.next_think<=1.93)
	assert(tick(1.93) and moves==1 and p.done)
	assert(tick(1.98) and moves==1)
	env.ext.reason,env.ext.last_trigger,env.run.next_order=nil,nil,nil
	for _,safe in ipairs({true,false}) do
		p=start()
		local checks=0
		env.plates.blink_safe=function()
			checks=checks+1
			return checks==1 or safe
		end
		env.run.next_order,env.run.next_think=1.97,2.05
		assert(tick(1.95) and moves==0 and checks==1 and env.run.next_think<=1.97)
		assert(tick(1.97) and checks==2 and moves==(safe and 1 or 0))
		assert(not not p.done==safe)
	end
	env.run.next_order,env.plates.blink_safe=nil,yes
	for _,status in ipairs({false,"kept","nil"}) do
		p=start()
		issued=status
		if status=="nil" then issued=nil end
		local mob=ctx.units[1].npc
		mob.x=560
		assert(tick(1.87) and moves==1 and not p.done)
		assert(p.mobs[1].x==560 and p.mobs[1].px>600)
		assert(tick(1.91) and moves==1)
		issued,mob.x=true,570
		assert(tick(1.93) and moves==2 and p.done)
		local expected=570+(570-560)/0.06*0.17
		assert(p.mobs[1].x==570 and math.abs(p.mobs[1].px-expected)<0.001)
		assert(tick(1.97) and moves==2)
		mob.x=520
	end
	p=start()
	issued=false
	assert(tick(1.861) and tick(1.916) and tick(1.975) and moves==2 and not p.done)
	p=start()
	issued,redirected=true,true
	assert(tick(1.87) and tick(1.94) and moves==1 and not p.done)
	redirected=false
	p=start()
	env.run.next_order=1.99
	assert(tick(1.87) and tick(1.99) and moves==0)
	env.run.next_order=nil
	p=start()
	env.ext.reason,env.ext.last_trigger="manual",1.8
	assert(not tick(1.87) and not env.fight.void_phase and moves==0)
	table.remove(ctx.units)
	assert(not arm())
	run(cut("function hb.vs_pulled","function hb.slark("),env)
	local h,clock,ar,dis,casts=env.hb,0,{},{},0
	local invalid=0
	env.GameRules={GetGameTime=function() return clock end}
	env.origin=function() return 0,0 end
	env.dist=function(x,y,a,b) return math.sqrt((x-a)^2+(y-b)^2) end
	env.NPC.GetMana=function() return 500 end
	env.NPC.GetAbility=function(_,name) if name=="void_spirit_aether_remnant_dc" then return ar end end
	env.Ability={GetManaCost=function() return 25 end,GetCastPoint=function() return 0 end,
		GetCooldown=function(a) if a.removed then invalid=invalid+1 end return a.cd end,
		GetCurrentCharges=function(a) if a.removed then invalid=invalid+1 end return a.charges end}
	h.valid_ab=env.Entities.Contains
	h.find_ab=function(_,names)
		if names[1]=="void_spirit_dissimilate" then return dis end
		return env.NPC.GetAbility(1,names[1])
	end
	h.ready_ok,h.rlc,h.eliteu,h.cast_vec=yes,no,no,yes
	h.enemies_in=function() return 3 end
	h.ab_range=function() return 850 end
	h.cast_nt=function(a) assert(a==dis) casts=casts+1 return true end
	env.fight.best_circle,env.fight.elite=function() return 300,0,3,3 end,no
	local combo={tag="dc_selfplay",hp=1,units={}}
	for i=1,3 do combo.units[i]={npc={},x=300,y=i} end
	local function remnant(cd,charges,removed)
		clock,ar,casts=2,{cd=0,charges=2},0
		assert(h.void_spirit(1,combo) and h.void_pull)
		clock,ar.cd,ar.charges,ar.removed=2.3,cd,charges,removed
		assert(h.void_spirit(1,combo) and casts==1 and not h.void_pull)
		return env.fight.void_phase
	end
	assert(remnant(0,2))
	assert(remnant(8,2) and remnant(0,1))
	assert(remnant(8,1,true) and invalid==0)
	env.Ability.GetCooldown=nil
	assert(remnant(nil,1) and remnant(nil,2))
	env.Ability.GetCurrentCharges=nil
	assert(remnant(nil,nil))
	ar,casts=nil,0
	h.contact=function() return 3,false end
	env.fight.cast_delay=function() return 0 end
	assert(h.void_spirit(1,combo) and casts==1 and env.fight.void_phase)
end

print("Void Spirit portal timing, safe fallback and ownership OK")
