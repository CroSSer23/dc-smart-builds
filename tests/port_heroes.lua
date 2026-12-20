local file = assert(io.open(assert(arg[1]), "rb"))
local src = file:read("a"):gsub("\r\n", "\n")
file:close()
local function cut(first, last)
	local i = assert(src:find(first, 1, true), first)
	return src:sub(i, assert(src:find(last, i + #first, true), last) - 1)
end
local function yes() return true end
local function no() return false end
local function valid(e) return e and not e.invalid end
local hero, hb, fight = {}, {}, {}
local env = setmetatable({
	hb=hb, fight=fight, Entities={Contains=valid},
	Entity={IsAlive=valid, GetAbsOrigin=function() return {z=0} end,
		GetHealth=function(e) return e.hp end},
	GameRules={GetGameTime=function() return 10 end},
	NPC={GetCastRangeBonus=function() return 0 end,
		GetMana=function(e) assert(valid(e)) return e.mana end},
	Ability={}, invoker_mem={}, origin=function() return 0, 0 end,
	dist=function(x,y,a,b) return math.sqrt((x-a)^2 + (y-b)^2) end,
	special=function(ab, keys) return ab[keys[1]] or 0 end,
	B_VECTOR=1, B_UNIT=2, B_POINT=4, TEAM_FRIENDLY_BIT=1, TEAM_ENEMY_BIT=2,
	has=function(bits, flag) return bits & flag ~= 0 end
}, {__index=_G})
local function unit(x, weight)
	return {npc={hp=100,mana=0}, x=x,y=0,vx=0,vy=0,hull=0,weight=weight or 1}
end
fight.nearest = function(_,_,units) return units[1] end
fight.volley_target = function(u) return valid(u.npc) and not u.immune end
hb.ready_ok, hb.has_mod, hb.unsafe = yes, no, no
hb.ab_range = function(_,_,fallback) return fallback end
local eval = assert(load(
	cut("function fight.best_circle(", "function fight.best_line(") ..
	cut("function hb.magic_hit(", "function hb.cone_aim(") ..
	cut("function hb.mu_rico(", "function hb.hoodwink(") ..
	cut("function hb.aw_clone_order(", "function hb.aw_clone_mark_cast(") ..
	cut("function hb.arc_warden_micro_clone(", "function fight.aw_clone_tick(") ..
	cut("function hb.arc_warden(", "hb.DISPATCH.arc_warden") ..
	cut("local function inv_eval_cast(", "function fight.invoker_auto_orbs(") ..
	"return inv_eval_cast", "heroes", "t", env))()

do
	local u, shot = unit(500), {damage=200,speed=1000}
	local ctx = {units={u}, hp=0.60}
	hb.find_ab = function(_, names)
		if names[2] == "muerta_dead_shot_dc" then return shot end
		if names[1] == "muerta_the_calling" then return {} end
	end
	hb.rlc = no
	hb.ab_beh = function() return 3 end
	hb.castvt = function(ab, target, x, y)
		assert(ab == shot and target == u.npc and x == 1000 and y == 0)
		return "shot"
	end
	hb.cast_pos = function() return "calling" end
	hb.future_hits = function() return 1 end
	u.weight = 3
	fight.cast_delay = function() return 0.2 end
	fight.expected_health = function(_, hp, _, eta)
		assert(math.abs(eta - 0.7) < 1e-6)
		return hp
	end
	env.NPC.GetHealthRegen = function() return 10 end
	env.NPC.GetBarriers = function() return {magic={current=35}} end
	assert(hb.muerta(hero,ctx) == "shot")
	u.npc.hp = 101
	assert(hb.muerta(hero,ctx) == "calling")
	u.npc.hp = 100
	for _, key in ipairs({"on_me","hits_to_kill","boss_fight","kiting","dodge_pending","dodge_only","peel"}) do
		local obj = (key == "on_me" or key == "hits_to_kill") and u or ctx
		obj[key] = key == "hits_to_kill" and 1 or true
		assert(hb.muerta(hero,ctx) == "calling")
		obj[key] = nil
	end
	local attempts, now = 0, 11
	env.GameRules.GetGameTime = function() return now end
	hb.eliteu = no
	hb.castvt = function()
		attempts = attempts + 1
		return false
	end
	assert(hb.muerta(hero,ctx) == "calling" and attempts == 1)
	u.weight = 1
	assert(not hb.muerta(hero,ctx) and attempts == 1)
	now = 12
	assert(not hb.muerta(hero,ctx) and attempts == 2)
	now = 13
	hb.castvt = function() return true, 0.25, false end
	local fired, cp, instant = hb.muerta(hero,ctx)
	assert(fired and cp == 0.25 and instant == false)
	env.GameRules.GetGameTime = function() return 10 end
	u.npc.invalid = true
	assert(not hb.muerta(hero,ctx))
end

do
	local a,b,c = unit(-900,10),unit(700),unit(850)
	local ctx = {units={a,b,c},focus=a,mana=1}
	local emp = {area_of_effect=200}
	fight.is_ab = yes
	env.Ability.GetCastRange = function() return 950 end
	env.inv_clamp_pos = function(_,_,x,y) return {x=x,y=y} end
	env.inv_record_cast, env.mark = yes, yes
	local pos
	env.inv_safe_cast_pos = function(_,_,p) pos=p return true end
	assert(eval(hero,"invoker_emp",emp,ctx,true))
	assert(pos.x >= 650 and pos.x <= 900 and a.weight == 10)
	b.immune, c.npc.invalid = true, true
	a.weight, ctx.mana = 1, 0.5
	assert(not eval(hero,"invoker_emp",emp,ctx,false))
	a.npc.mana = 1
	assert(eval(hero,"invoker_emp",emp,ctx,false))
	a.x, a.hull = 1150, 40
	pos = nil
	assert(eval(hero,"invoker_emp",emp,ctx,true) and pos.x == 930)
	a.x, pos = 1151, nil
	assert(not eval(hero,"invoker_emp",emp,ctx,true) and not pos)
	a.x, a.hull = -900, 0
	ctx.mana = 1
	assert(not eval(hero,"invoker_emp",emp,ctx,false))
	env.invoker_mem.tornado_at = 9
	assert(eval(hero,"invoker_emp",nil,ctx,false))
end

do
	local u, flux = unit(300), {}
	local ctx = {units={u},hp=0.5}
	hb.find_ab = function(_,names) if names[1] == "arc_warden_flux_dc" then return flux end end
	local team = 1
	env.Ability.GetTargetTeam = function() return team end
	env.Ability.GetName = function() return "arc_warden_flux_dc" end
	hb.cast_tgt = function(_,target) return target end
	fight.kite_unit = function() return u end
	fight.can_heal = no
	assert(not hb.arc_warden(hero,ctx))
	for _, mask in ipairs({0, 2, 3}) do
		team = mask
		assert(hb.arc_warden(hero,ctx) == u.npc)
	end
	fight.can_heal = yes
	for _, mask in ipairs({0, 1, 3}) do
		team = mask
		assert(hb.arc_warden(hero,ctx) == hero)
	end
	team = 2
	assert(hb.arc_warden(hero,ctx) == u.npc)

	local clone, marks, busy, orders, accepted = {}, 0, 0, 0, false
	ctx.player = {}
	env.Enum = {PlayerOrderIssuer={DOTA_ORDER_ISSUER_PASSED_UNIT_ONLY=1}, UnitOrder={DOTA_UNIT_ORDER_CAST_TARGET=6}}
	env.Vector = function() return {} end
	env.Player = {PrepareUnitOrders=function(_, _, target, _, ab)
		assert(target == u.npc and ab == flux)
		orders = orders + 1
		return accepted
	end}
	env.mark = function(ab) assert(ab == flux) marks = marks + 1 end
	hb.aw_clone_mark_cast = function(c, ab) assert(c == clone and ab == flux) busy = busy + 1 end
	local function order()
		return hb.aw_clone_order(ctx.player, clone, 6, u.npc, nil, flux, ctx)
	end
	assert(order() == false and marks == 0 and busy == 0)
	accepted = nil
	assert(order() == true and marks == 1 and busy == 1)
	accepted = true
	assert(order() == true and marks == 2 and busy == 2)
	fight.heroes = function() return {clone} end
	fight.best_unit = function() return u end
	hb.aw_is_my_double, hb.aw_clone_in_cast_phase, hb.aw_clone_use_items = yes, no, no
	env.NPC.IsStunned, env.NPC.HasState, env.__hero_channel_like = no, no, no
	env.ready, env.Ability.IsCastable = yes, yes
	for _, mask in ipairs({1, 0, 2, 3}) do
		team, orders = mask, 0
		hb.clone_micro_t, hb.clone_atk_t = -99, 10
		assert(hb.arc_warden_micro_clone(hero, ctx))
		assert(orders == (mask == 1 and 0 or 1), mask)
	end
end

print("Muerta, Invoker and Arc Warden OK")
