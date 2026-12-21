function ext.in_main_slots(hero, item)
	for slot = 0, 5 do
		if NPC.GetItemByIndex(hero, slot) == item then return true end
	end
	return false
end

ext.DIFF_TABLE = {
	{engage = 1, buffer = 1},
	{engage = 1, buffer = 1},
	{engage = 0.78, buffer = 1.25},
	{engage = 0.62, buffer = 1.45},
	{engage = 0.52, buffer = 1.60},
}

function ext.diff_cfg()
	local d = math.floor(tonumber(STATS.read_difficulty and STATS.read_difficulty()) or 1)
	return ext.DIFF_TABLE[math.min(5, math.max(1, d))]
end

ext.TRUE_TANKS = {axe = true, shredder = true, largo = true, mars = true, legion_commander = true, dawnbreaker = true, kunkka = true, spirit_breaker = true, dark_seer = true}
ext.FRONTLINE = {axe = true, legion_commander = true, mars = true, shredder = true}

function ext.is_melee_brawler(hero)
	if not hero or NPC.IsRanged(hero) then return false end
	local hk = string.lower(hero_key(hero))
	for k in pairs(ext.TRUE_TANKS) do
		if hk == k or hk:find(k, 1, true) then return true end
	end
	return false
end

function ext.attackable(target)
	return target ~= nil and Entity.IsEntity(target) and Entity.IsAlive(target) and not Entity.IsDormant(target)
end

function ext.swing_unsafe(hero, target)
	local p = shared.dc_dodger_pending
	if not p then return false end
	if type(p) ~= "table" then return true end
	return (p.free_window or 0) < face_time(hero, target) + attack_point(hero) + 0.05
end

ext.PURSUIT = {approach = true, hunt = true, pull = true, boss = true}

function ext.can_keep(hero, t, kind, target, pos)
	local prev = run.recent_dispatch
	if not prev or prev.hero ~= hero or prev.kind ~= kind or prev.room ~= run.encounter
		or prev.stage ~= run.stage_start_at or prev.revive ~= run.revived
		or prev.at < (run.manual_until or -1) or prev.at < (shared.dodge_until or -1) or prev.at < (run.hazard_hold or -1)
		or t < prev.at or t - prev.at >= 0.24 or run.in_airlock or run.backstage_since
		or shared.dc_dodger_pending or shared.dc_spotlight_active or t < (shared.dodge_until or 0)
		or tostring(run.task or ""):find("dodge", 1, true) then return false end
	if kind == ORDER.DOTA_UNIT_ORDER_ATTACK_TARGET then
		return target ~= nil and prev.target == target and t - prev.at < 0.08 and ext.dodger_allows(hero, kind, target, pos)
	end
	if kind ~= ORDER.DOTA_UNIT_ORDER_MOVE_TO_POSITION or not pos or not prev.pos
		or not ext.PURSUIT[prev.task] or not ext.PURSUIT[run.task]
		or (t - prev.at >= 0.09 and not NPC.IsRunning(hero)) then return false end
	local from = Entity.GetAbsOrigin(hero)
	local ax, ay = prev.pos.x - from.x, prev.pos.y - from.y
	local bx, by = pos.x - from.x, pos.y - from.y
	local aa, bb = ax * ax + ay * ay, bx * bx + by * by
	if aa < 32400 or bb < 32400 or math.abs((prev.pos.z or 0) - (pos.z or 0)) > 96 then return false end
	if ax * bx + ay * by <= 0 or aa > 4 * bb or bb > 4 * aa then return false end
	local cross = ax * by - ay * bx
	if cross * cross > 0.10 * aa * bb then return false end
	return ext.dodger_allows(hero, kind, target, pos)
end

function ext.dodger_allows(hero, kind, target, pos)
	local dd = run._dodger
	if not (dd and dd.filter_order and shared.dc_dodger_native_active and run.encounter ~= "bonus_tight_rope" and ext.custom()) then return true end
	return dd.filter_order(hero, kind, target, pos, run._dctx and run._dctx.diff or 3, run._dctx) == "allow"
end

function ext.port_clock(t)
	local last = ext.port_t
	ext.port_t = t
	if not last or t >= last - 1 then return end
	ext.abyss_until, ext.abyss_probe = nil, nil
	ext.kisses_stop_until, ext.kisses_next, ext.kisses_aim, ext.satanic_t, ext.jam_retry = nil, nil, nil, nil, nil
	ext.arena, ext.arena_check = nil, nil
	shared.ally_cyclone_until = nil
	run.recent_dispatch, run.lane_watch, run.frontline = nil, nil, nil
end

function ext.busy_at_rest(hero, t)
	if run.task == "sideshow" then
		if run.detail == "cannonball" and side.cannon_mounted then return true end
		if run.detail == "globe" then
			if NPC.HasModifier(hero, "modifier_dark_carnival_rolling_globe_on_ball") then return true end
			local dash = NPC.GetAbility(hero, "dark_carnival_rolling_globe_mad_dash")
			return dash ~= nil and not Ability.IsHidden(dash) and Ability.IsActivated(dash) == true
		end
	end
	if run.task ~= "fight" and run.task ~= "boss" and run.task ~= "optional" and run.task ~= "arena"
		and run.task ~= "kite" and run.task ~= "evade" and run.task ~= "breakout" and run.task ~= "retreat" then return false end
	local a, sw = shared.last_attack_t, run.swing
	return NPC.IsAttacking(hero) or (a ~= nil and t >= a and t - a < 0.7)
		or (sw ~= nil and sw.t ~= nil and sw.release ~= nil and t >= sw.t and t <= sw.release)
end

function ext.abyss_step(hero, t, moving)
	if run.in_airlock or run.in_vestibule or run.dialog or not ui.fight:Get() or not ui.items:Get() or not Entity.IsAlive(hero) then return false end
	local prev = ext.abyss_probe
	if prev and t >= prev and t - prev < 0.09 then return false end
	ext.abyss_probe = t
	if t < (ext.abyss_until or 0) or not (moving or NPC.IsRunning(hero) or NPC.IsAttacking(hero)) or NPC.IsStunned(hero) or fight.busy(hero) then return false end
	local it = NPC.GetItem(hero, "item_slippers_of_the_abyss", false) or NPC.GetItem(hero, "item_dc_slippers_of_the_abyss", false)
	if not it or Ability.IsHidden(it) or not ext.in_main_slots(hero, it) or not Ability.IsCastable(it, NPC.GetMana(hero)) then return false end
	if Ability.CastNoTarget(it, false, ext.enabled(), true, TAG) == false then return false end
	ext.abyss_until = t + 0.6
	log("item", "item_slippers_of_the_abyss", moving and "dodge" or (NPC.IsRunning(hero) and "travel" or "attack"))
	return true
end

function ext.boss_attack_safe(hero, u, pos, hp, ranged)
	if not u or not u.big or u.visible == false or u.decoy or u.prio_destroy or fight.brawl
		or not u.npc or not Entity.IsAlive(u.npc)
		or not spot.is_stage_boss(u.npc, u.name) or run.survive_boss then return false end
	local st, prof = u.boss_state or {}, u.boss_prof or {}
	local d = fight.dist(pos.x, pos.y, u.x, u.y)
	local hull = NPC.GetHullRadius(hero) or 24
	local on_me = u.on_me
	if on_me == nil then
		local f = Entity.GetRotation(u.npc):GetForward()
		on_me = (d < 5 or (pos.x - u.x) * f.x + (pos.y - u.y) * f.y >= 0.30 * d) and NPC.IsAttacking(u.npc)
	end
	if not ranged and not u.caster_boss and on_me and hp < 0.55 then return false end
	if (st.enraged and not u.rage_flank) or hp < 0.30 or (prof.cull_hp and hp < prof.cull_hp and d < (prof.cull_r or 450)) then return false end
	if (st.aura_r or 0) > 0 and d < st.aura_r + hull + 35 then return false end
	if (st.cast_r or 0) > 0 and d < st.cast_r + hull + 45
		and (not st.cast_cone or spot.boss_front_dot(u.npc, pos.x, pos.y) > 0.30) then return false end
	if d < (u.hull or 48) + hull + 18 then return false end
	if ranged and not u.caster_boss and not u.ranged then
		local reach = (NPC.GetAttackRange(u.npc) or 150) + (u.hull or 48) + hull
		if (on_me and d < reach + 45) or (u.closing and d < reach + 135) then return false end
	end
	return true
end

function ext.kisses_active(hero)
	return NPC.HasModifier(hero, "modifier_snapfire_mortimer_kisses") or NPC.HasModifier(hero, "modifier_snapfire_mortimer_kisses_dc")
end

function ext.kisses_stop(hero, t)
	if not ext.kisses_active(hero) or t < (ext.kisses_stop_until or 0) then return false end
	if not order(ORDER.DOTA_UNIT_ORDER_STOP, nil, nil, nil, true) then return false end
	ext.kisses_stop_until, ext.kisses_aim, ext.kisses_next = t + 0.35, nil, nil
	run.swing, run.anim, run.last_move, run.mv = nil, nil, nil, nil
	run.next_order, run.next_think = t, t
	log("stop Mortimer Kisses")
	return true
end

function ext.kisses_step(hero, t)
	if not ext.kisses_active(hero) then
		ext.kisses_aim = nil
		return false
	end
	local pos = Entity.GetAbsOrigin(hero)
	if shared.dc_dodger_pending or shared.dc_spotlight_active or spot.active or backstage_open() or hp_frac(hero) < 0.40
		or (shared.danger_at and (shared.danger_at(pos.x, pos.y) or 0) >= 1) then
		ext.kisses_stop(hero, t)
		return true
	end
	if t < (ext.kisses_next or 0) then return true end
	ext.kisses_next = t + 0.14
	local ult = NPC.GetAbility(hero, "snapfire_mortimer_kisses") or NPC.GetAbility(hero, "snapfire_mortimer_kisses_dc")
	if not ult then
		ext.kisses_stop(hero, t)
		return true
	end
	local x, y = fight.kisses_aim(hero, fight.enemies(hero, pos, math.max(2400, Ability.GetCastRange(ult) or 0) + 400), ult, true)
	if not x then
		ext.kisses_stop(hero, t)
		return true
	end
	local aim = Vector(x, y, pos.z)
	if not ext.kisses_aim or (ext.kisses_aim - aim):Length2D() > 95 then
		if order(ORDER.DOTA_UNIT_ORDER_MOVE_TO_POSITION, nil, aim, nil, true) then ext.kisses_aim = aim end
	end
	return true
end

function ext.satanic_step(hero, t, target)
	if not ui.items:Get() or shared.dc_dodger_pending or hp_frac(hero) >= 0.62 or t < (ext.satanic_t or -99) + 0.45 then return false end
	local lc = ext.last_cmd
	if not target or not target.npc or not lc or lc.target ~= target.npc or t - (lc.t or -99) > 0.1 then return false end
	if NPC.HasModifier(hero, "modifier_item_satanic_unholy") or NPC.HasModifier(hero, "modifier_item_satanic_active") then return false end
	local ms = Enum.ModifierState
	if NPC.IsStunned(hero) or NPC.HasState(hero, ms.MODIFIER_STATE_MUTED) or NPC.HasState(hero, ms.MODIFIER_STATE_DISARMED) then return false end
	local it = NPC.GetItem(hero, "item_satanic", false)
	if not it or not ext.in_main_slots(hero, it) or not Ability.IsCastable(it, NPC.GetMana(hero)) then return false end
	if Ability.CastNoTarget(it, false, ext.enabled(), true, TAG) == false then return false end
	ext.satanic_t = t
	log("item", "item_satanic", "paired swing")
	return true
end

function ext.jam_breakout(hero, t, units, range, no_hit)
	if not ui.fight:Get() or t < (ext.jam_retry or 0) then return false end
	ext.jam_retry = t + 0.65
	if ui.items:Get() then
		for _, nm in ipairs({"item_phase_boots", "item_spider_legs"}) do
			local it = NPC.GetItem(hero, nm, false)
			if it and ext.in_main_slots(hero, it) and not NPC.HasModifier(hero, "modifier_" .. nm .. "_active")
				and Ability.IsCastable(it, NPC.GetMana(hero)) and Ability.CastNoTarget(it, false, ext.enabled(), true, TAG) ~= false then
				log("jam breakout", nm)
				return false
			end
		end
	end
	if no_hit then return false end
	local p = Entity.GetAbsOrigin(hero)
	local reach = math.min(240, range)
	local best, bhp
	for _, u in ipairs(units) do
		if u.npc and u.visible ~= false and not u.decoy and fight.dist(p.x, p.y, u.x, u.y) <= reach + (u.hull or 24)
			and (not bhp or (u.hp or 0) < bhp) then
			best, bhp = u, u.hp or 0
		end
	end
	if best and order(ORDER.DOTA_UNIT_ORDER_ATTACK_TARGET, best.npc) then
		log("jam breakout", "make gap")
		return true
	end
	return false
end

function ext.lc_arena(hero, t)
	if ext.arena_check and t < ext.arena_check and t >= ext.arena_check - 0.12 then return ext.arena end
	ext.arena_check = t + 0.12
	local team = Entity.GetTeamNum(hero)
	for _, mate in ipairs(fight.heroes()) do
		if Entity.IsAlive(mate) and Entity.GetTeamNum(mate) == team and not NPC.IsIllusion(mate)
			and (NPC.GetUnitName(mate) or ""):find("legion_commander", 1, true)
			and (NPC.HasModifier(mate, "modifier_legion_commander_gladiators_unite") or NPC.HasModifier(mate, "modifier_dark_carnival_gladiators_unite")) then
			if not ext.arena or ext.arena.owner ~= mate then
				local ab = NPC.GetAbility(mate, "legion_commander_gladiators_unite") or NPC.GetAbility(mate, "legion_commander_gladiators_unite_dc")
				local r = ab and Ability.GetLevelSpecialValueFor(ab, "radius", math.max(1, Ability.GetLevel(ab))) or 0
				local c = Entity.GetAbsOrigin(mate)
				ext.arena = {owner = mate, x = c.x, y = c.y, r = r > 150 and r or 700}
			end
			return ext.arena
		end
	end
	ext.arena = nil
	return nil
end

function ext.formation_focus(hero, units, pos, hp, t, rush, range)
	run.frontline, run.guard_zone = false, nil
	local own = fight.lc_arena
	if own and (own.owner ~= hero or t >= (own.until_t or 0) or (own.started and t < own.started)) then own = nil end
	if not (ui.arena_tactics and ui.arena_tactics:Get()) or rush or hp < (own and 0.30 or 0.40) or fight.brawl or spot.active or run.in_airlock
		or backstage_open() or (run.encounter or ""):find("^bonus_") then return nil end
	local left = phase_left()
	if left and left > 0 and left < (own and 3 or 8) then return nil end
	if own and fight.dist(pos.x, pos.y, own.x, own.y) <= own.r + 620 then run.guard_zone, run.frontline = own, true end
	run.frontline = run.frontline or ext.FRONTLINE[(hero_key(hero):gsub("_dc$", ""))] == true
	local arena = ext.lc_arena(hero, t)
	if arena and run.frontline and not run.guard_zone and fight.dist(pos.x, pos.y, arena.x, arena.y) <= arena.r + 320 then run.guard_zone = arena end
	if arena and fight.dist(pos.x, pos.y, arena.x, arena.y) <= arena.r + 320 then
		local best, cost
		for _, u in ipairs(units) do
			if u.npc and u.visible ~= false and not (u.decoy or u.attack_only or u.prio_destroy) and Entity.IsAlive(u.npc)
				and fight.dist(arena.x, arena.y, u.x, u.y) <= arena.r - 8 then
				local d = fight.dist(pos.x, pos.y, u.x, u.y)
				local walk = math.max(0, d - range - (u.hull or 24))
				local hits = math.min(10, math.max(1, (u.hp or 1) / 160))
				local s = walk * 1.35 + d * 0.18 + hits * 68
				if walk < 1 then s = s - 260 end
				if arena.victim == u.npc then s = s - 132 end
				if hits <= 1.15 then s = s - 178 end
				if not cost or s < cost then best, cost = u, s end
			end
		end
		arena.victim = best and best.npc
		if best then return best end
	end
	if not run.frontline then return nil end
	local best, bd
	for _, u in ipairs(units) do
		local d = fight.dist(pos.x, pos.y, u.x, u.y)
		if d < 1450 and u.big and u.visible ~= false and not u.decoy and (not bd or d < bd) then best, bd = u, d end
	end
	return best
end

function plates.approach_lane(hero, pos, goal, anchor, t)
	if not goal or (goal - pos):Length2D() < 420 or run.backstage_since or run.in_airlock
		or shared.dc_dodger_pending or shared.dc_spotlight_active or t < (shared.dodge_until or 0) + 0.25
		or NPC.IsStunned(hero) or NPC.IsChannellingAbility(hero) then
		run.lane_watch = nil
		return nil
	end
	local a = run.lane_watch
	if not a or a.enc ~= run.encounter or a.hero ~= hero or t < a.last or t - a.last > 0.62 then
		run.lane_watch = {enc = run.encounter, hero = hero, from = pos, since = t, last = t, goal = goal}
		return nil
	end
	a.last = t
	if a.pt then
		if (pos - a.pt):Length2D() > 75 and t < a.expires and ((goal - a.goal):Length2D() < 990 or (a.pt - goal):Length2D() < (pos - goal):Length2D())
			and plates.clear_line_wide(pos, a.pt, 20)
			and (not shared.danger_at or (shared.danger_at(a.pt.x, a.pt.y) or 0) <= 0) then
			return a.pt
		end
		a.pt, a.from, a.since = nil, pos, t
		return nil
	end
	local moved = (pos - a.from):Length2D()
	if moved > 370 or ((a.from - goal):Length2D() - (pos - goal):Length2D() > 250 and moved > 250) then
		a.from, a.since, a.goal = pos, t, goal
		return nil
	end
	if t - a.since < 1.55 then return nil end
	local function usable(p)
		if not p then return nil end
		local d = (p - pos):Length2D()
		if d < 195 or d > 640 or (a.rejected and (p - a.rejected):Length2D() < 105) or not plates.clear_line_wide(pos, p, 20) then return nil end
		if shared.danger_at and (shared.danger_at(p.x, p.y) or 0) > 0 then return nil end
		return p
	end
	local function on_route(dest)
		if not dest or (dest - pos):Length2D() < 360 then return nil end
		local best
		for _, p in ipairs(GridNav.BuildPath(pos, dest, false) or {}) do
			local d = (p - pos):Length2D()
			if d > 640 then
				local s = math.min(1, 420 / d)
				best = best or usable(Vector(pos.x + (p.x - pos.x) * s, pos.y + (p.y - pos.y) * s, pos.z))
				break
			end
			if usable(p) then best = p end
		end
		return best
	end
	a.from, a.since, a.goal = pos, t, goal
	local pt = on_route(goal) or on_route(anchor or run.exit_last)
	if not pt then
		a.side = -(a.side or 1)
		pt = usable(pick_skirt_detour(pos, goal, a.side))
	end
	if not pt then return nil end
	run.walk_direct, run.walk_detour, run.nav_stick, run.walk_osc, run.path = nil, nil, nil, nil, nil
	a.pt, a.rejected = pt, pt
	a.expires = t + math.max(0.9, math.min(1.95, (pt - pos):Length2D() / math.max(160, NPC.GetMoveSpeed(hero) or 300) + 0.30))
	log("approach detour", string.format("%.0f,%.0f via %.0f,%.0f", pos.x, pos.y, pt.x, pt.y))
	return pt
end

