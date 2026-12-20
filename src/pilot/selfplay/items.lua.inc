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
	if not u or not u.big or fight.brawl or not u.npc or not Entity.IsAlive(u.npc) then return true end
	if hp < 0.30 then return false end
	local d = fight.dist(pos.x, pos.y, u.x, u.y)
	local hull = NPC.GetHullRadius(hero) or 24
	if d < (u.hull or 48) + hull + 18 then return false end
	local f = Entity.GetRotation(u.npc):GetForward()
	local facing = d < 5 or (pos.x - u.x) * f.x + (pos.y - u.y) * f.y >= 0.30 * d
	if facing and d < 450 + hull and NPC.IsChannellingAbility(u.npc) then return false end
	if ranged and not u.ranged then
		local reach = (NPC.GetAttackRange(u.npc) or 150) + (u.hull or 48) + hull
		if facing and NPC.IsAttacking(u.npc) and d < reach + 45 then return false end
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
	local reach = ult and Ability.GetCastRange(ult) or 0
	if reach <= 0 then reach = 3000 end
	local x, y = fight.best_circle(pos.x, pos.y, fight.enemies(hero, pos, reach + 400), 275, reach, 1.0)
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
	run.frontline = false
	if not (ui.arena_tactics and ui.arena_tactics:Get()) or rush or hp < 0.40 or fight.brawl or spot.active or run.in_airlock
		or backstage_open() or (run.encounter or ""):find("^bonus_") then return nil end
	run.frontline = ext.FRONTLINE[(hero_key(hero):gsub("_dc$", ""))] == true
	local arena = ext.lc_arena(hero, t)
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

local REVIVE_RINGS = {0, 260, 560, 950, 1450, 2100, 2900, 3600}
local function revive_goal(hero)
	if run.arrow and backstage_open() then return run.arrow, true end
	local exit = exit_spot(hero)
	if exit then
		if backstage_open() then return exit, true end
		return hold_spot(exit), false
	end
	if run.hold and run.hold.pos then return run.hold.pos, false end
	local hint = hint_spot(hero)
	if hint then return hint, false end
	if spot.active and spot.best then return spot.best, false end
	return nil, false
end

local function revive_spot(hero, center, rings, goal, goal_w, units)
	units = units or fight.enemies(hero, center, 4500)
	local best, best_c
	local z = center.z or Entity.GetAbsOrigin(hero).z
	for _, r in ipairs(rings) do
		for _, a in ipairs(r == 0 and {0} or RING) do
			local x, y = center.x + math.cos(a) * r, center.y + math.sin(a) * r
			if GridNav.IsTraversable(Vector(x, y, z)) and not shared.blocked_at(x, y) then
				local c = closed_cost(x, y, z)
				if shared.danger_at then c = c + (shared.danger_at(x, y) or 0) * 5 end
				for _, u in ipairs(units) do
					local d = fight.dist(x, y, u.x, u.y)
					if d < 950 then c = c + (u.weight or 1) * (950 - d) / 340 end
				end
				if goal then c = c + fight.dist(x, y, goal.x, goal.y) / (goal_w or 120) end
				if not best_c or c < best_c then best, best_c = Vector(x, y, z), c end
			end
		end
	end
	return best, best_c
end

local function pick_revive(hero)
	local ab = NPC.GetAbility(hero, "dark_carnival_respawn")
	if not ab or Ability.IsHidden(ab) or Ability.GetCooldown(ab) > 0 then return end
	local t = now()
	if run.revive_cast == "done" then
		if t - (run.revive_done_at or run.revive_at or t) < 12 then return end
		run.revive_cast = nil
		run.revive_step = 0
		log("revive: still dead after 12s, retrying toward exit")
	end
	local rt = run.revive_target
	if rt and run.revive_cast and run.revive_cast ~= "done" then
		local cur = Entity.GetAbsOrigin(hero)
		if (cur - rt.from):Length2D() > 300 and (cur - rt.to):Length2D() < 260 then
			run.revive_cast, run.revive_done_at, run.revive_target = "done", t, nil
			log("revive: body moved to the chosen spot, treating as used")
			return
		end
	end
	if run.revive_cast and t - (run.revive_at or t) < 1.75 then return end

	local fell = Entity.GetAbsOrigin(hero)
	local goal, gate_open = revive_goal(hero)
	local enc_r = string.lower(run.encounter or "")
	local enc_boss = false
	for _, kw in ipairs({"boss", "cogliacci", "automaton", "puppet", "finale", "ringmaster", "king"}) do
		if enc_r:find(kw, 1, true) then enc_boss = true break end
	end
	local live_b = spot.boss and Entity.IsEntity(spot.boss) and Entity.IsAlive(spot.boss) and spot.is_boss_unit(NPC.GetUnitName(spot.boss), nil)
	local boss_mode = (wants("DefeatBoss") or enc_boss or live_b) and not gate_open and not (wants("Survive") and not wants("DefeatBoss"))
	local boss_mid = boss_mode and spot.arena_center(hero, fell) or nil
	if boss_mid then
		goal = boss_mid
		log("revive: boss stage -> anchoring to arena center", string.format("%.0f,%.0f", boss_mid.x, boss_mid.y))
	end
	local step = (run.revive_step or 0) + 1
	if step > 6 then step = 1 end
	run.revive_step = step

	local team = Entity.GetTeamNum(hero)
	local fwd_ally, fwd_score = nil, math.huge
	for _, u in ipairs(fight.heroes()) do
		if u ~= hero and Entity.IsAlive(u) and Entity.GetTeamNum(u) == team and NPC.IsHero(u) and not NPC.IsIllusion(u) then
			local up = Entity.GetAbsOrigin(u)
			local sc = goal and (up - goal):Length2D() or -(up - fell):Length2D()
			if sc < fwd_score then fwd_ally, fwd_score = up, sc end
		end
	end

	local best, best_c, tag_name
	local function try_step(s)
		if s == 1 and goal then
			local anchor = goal
			if not gate_open and (goal - fell):Length2D() > 350 then
				local d = (fell - goal):Length2D()
				anchor = Vector(goal.x + (fell.x - goal.x) / d * 240, goal.y + (fell.y - goal.y) / d * 240, goal.z)
			end
			local rings = gate_open and {0, 140, 280, 460, 680, 950} or {160, 340, 560, 820, 1150}
			local b, bc = revive_spot(hero, anchor, rings, goal, gate_open and 65 or 95)
			return b, bc, "exit"
		elseif s == 2 and goal and (goal - fell):Length2D() > 900 then
			local d = (fell - goal):Length2D()
			local inset = math.min(1150, d * 0.35)
			local mid = Vector(goal.x + (fell.x - goal.x) / d * inset, goal.y + (fell.y - goal.y) / d * inset, goal.z)
			local b, bc = revive_spot(hero, mid, {0, 240, 520, 850, 1250}, goal, 95)
			return b, bc, "exit_near"
		elseif s == 3 and fwd_ally then
			local b, bc = revive_spot(hero, fwd_ally, {180, 380, 650, 980}, goal or fwd_ally, 110)
			return b, bc, "ally_fwd"
		elseif s == 4 and goal and (goal - fell):Length2D() > 1200 then
			local half = Vector((fell.x + goal.x) * 0.5, (fell.y + goal.y) * 0.5, fell.z)
			local b, bc = revive_spot(hero, half, {0, 280, 600, 1000, 1450}, goal, 105)
			return b, bc, "half_exit"
		elseif s == 5 then
			local b, bc = revive_spot(hero, fell, REVIVE_RINGS, goal, 100)
			return b, bc, "far_to_exit"
		else
			local b, bc = revive_spot(hero, fell, {0, 220, 460, 760}, goal, 140)
			return b, bc, "near"
		end
	end

	for off = 0, 5 do
		local s = ((step - 1 + off) % 6) + 1
		best, best_c, tag_name = try_step(s)
		if best then
			run.revive_step = s
			break
		end
	end
	if not best then return end
	if order(ORDER.DOTA_UNIT_ORDER_CAST_POSITION, nil, best, ab) == false then return end
	run.revive_cast, run.revive_at = tag_name, t
	run.revive_target = {from = fell, to = best}
	local goal_lbl = boss_mid and "arena" or "exit"
	local dex = goal and string.format(", %.0f from %s", (best - goal):Length2D(), goal_lbl) or ""
	log("revive spot", string.format("[%s] %.0f,%.0f (%.0f from body%s, cost %.1f)",
		tag_name, best.x, best.y, (best - fell):Length2D(), dex, best_c))
end

function ext.marci_follow(hero, t)
	if not ui.fight:Get() or run.in_airlock or run.dialog or spot.active or backstage_open()
		or not NPC.HasModifier(hero, "modifier_marci_grapple_dc_holding") then return false end
	local ab = NPC.GetAbility(hero, "marci_grapple_throw_dc")
	if not ab or Ability.IsHidden(ab) or (Ability.GetLevel(ab) or 0) <= 0 or not Ability.IsCastable(ab, NPC.GetMana(hero)) then return false end
	local pos = Entity.GetAbsOrigin(hero)
	if #fight.enemies(hero, pos, 1350) > 0 then return false end
	if t < (run.marci_throw_at or 0) then return true end
	local fx, fy = 1, 0
	local ok_r, rot = pcall(Entity.GetRotation, hero)
	if ok_r and rot then
		local fw = rot:GetForward()
		if fw and (fw.x ~= 0 or fw.y ~= 0) then fx, fy = fw.x, fw.y end
	end
	local dest = pos
	for _, dd in ipairs({435, 245}) do
		local p = Vector(pos.x + fx * dd, pos.y + fy * dd, pos.z)
		if GridNav.IsTraversable(p) then
			dest = p
			break
		end
	end
	run.marci_throw_at = t + 0.42
	Ability.CastPosition(ab, dest, false, ext.enabled(), true, TAG)
	log("marci: throw without visible units")
	set_task("fight", "marci throw")
	return true
end

function ext.supernova_wait(hero, t)
	local ms = Enum.ModifierState
	local egg = NPC.HasModifier(hero, "modifier_item_dark_carnival_relic_supernova_egg")
	local removed = not egg and ms and ((ms.MODIFIER_STATE_OUT_OF_GAME and NPC.HasState(hero, ms.MODIFIER_STATE_OUT_OF_GAME))
		or (ms.MODIFIER_STATE_INVULNERABLE and NPC.HasState(hero, ms.MODIFIER_STATE_INVULNERABLE)
			and ms.MODIFIER_STATE_COMMAND_RESTRICTED and NPC.HasState(hero, ms.MODIFIER_STATE_COMMAND_RESTRICTED)))
	local enc = run.encounter or ""
	local expected = not (run.in_airlock or run.in_vestibule or (run.dialog and run.dialog.npc == SHOPKEEPER)
		or enc:find("^bonus_") or enc:find("^sideshow_") or enc:find("^minigame_"))
		and (egg or (removed and ext.has_relic(hero, "supernova"))) and Entity.IsAlive(hero)
	local gate = run.supernova_gate
	if not expected then
		run.supernova_gate = nil
	elseif not gate or gate.hero ~= hero or t < gate.at or (egg and not gate.confirmed) then
		gate = {hero = hero, at = t, confirmed = egg}
		run.supernova_gate = gate
	end
	if expected and t - gate.at <= 6.5 then
		if run.supernova ~= hero then
			ext.release_dodge()
			run.supernova, run.last_move, run.path, run.progress = hero, nil, nil, nil
			set_task("hold", egg and "Supernova egg" or "Supernova state")
		end
		return true
	end
	if run.supernova then
		run.supernova, run.next_think, run.last_move, run.progress, run.path = nil, 0, nil, nil, nil
	end
	return false
end

function side.uni_note(data)
	if not (data and data.identifier == "dark_carnival_unicycle" and run.on and run._ui_en and ui.sideshows:Get()
		and data.order == ORDER.DOTA_UNIT_ORDER_MOVE_TO_POSITION and (not data.npc or data.npc == Heroes.GetLocal())) then return end
	local t = now()
	local w = side.uni_watch
	if not w or t < w.last or t - w.last > 1.4 then
		w = {orders = 0, last = t}
		side.uni_watch = w
	end
	w.last, w.orders = t, w.orders + 1
	local p = data.position
	if p and (p.x ~= 0 or p.y ~= 0) then w.target = Vector(p.x, p.y, p.z or 0) end
end

function side.uni_block(data)
	local w = side.uni_watch
	local t = now()
	return w ~= nil and w.goal ~= nil and w.tick ~= nil and t >= w.tick and t - w.tick < 0.3
		and run.on and ui.sideshows:Get() and (not ui.uni_unstick or ui.uni_unstick:Get()) and data ~= nil
		and data.identifier == "dark_carnival_unicycle" and data.order == ORDER.DOTA_UNIT_ORDER_MOVE_TO_POSITION
		and t < w.until_t and not combo_held()
		and not Input.IsKeyDown(Enum.ButtonCode.KEY_MOUSE1) and not Input.IsKeyDown(Enum.ButtonCode.KEY_MOUSE2)
end

function side.uni_unyield(t)
	local y = ext.uni_yield
	if y and shared.dodge_until == y and t < y and t >= (ext.other_yield or 0) then
		shared.dodge_until = t
	end
end

function side.uni_unstick(hero, t)
	local w = side.uni_watch
	if not w then return false end
	if t < w.last or t - w.last > 1.4 or run.in_airlock or side.uni_done
		or not ui.sideshows:Get() or (ui.uni_unstick and not ui.uni_unstick:Get()) or (ui.ported_extra and not ui.ported_extra:Get())
		or not Entity.IsAlive(hero) or hero_restricted(hero)
		or Input.IsKeyDown(Enum.ButtonCode.KEY_MOUSE1) or Input.IsKeyDown(Enum.ButtonCode.KEY_MOUSE2) then
		side.uni_watch = nil
		return false
	end
	local pos = Entity.GetAbsOrigin(hero)
	if w.goal and t < w.until_t then
		side.uni_unyield(t)
		local drive = (pos - w.goal):Length2D() > 65 and t >= (shared.dodge_until or 0) and t >= (shared.cog_until or 0)
		w.tick = drive and t or nil
		if drive and t >= w.next then
			w.next = t + 0.18
			run.last_move = nil
			move_to(w.goal, false)
		end
		return true
	end
	if w.goal or not w.base or (pos - w.base):Length2D() > 155 then
		w.base, w.since, w.goal, w.orders = pos, t, nil, 0
		return false
	end
	if t - w.since < 3.2 or w.orders < 6 then return false end
	w.since, w.orders = t, 0
	local dest = w.target
	if not dest or (dest - pos):Length2D() < 60 then dest = exit_spot(hero) end
	if not dest then return false end
	local a = math.atan(dest.y - pos.y, dest.x - pos.x)
	w.sign = -(w.sign or -1)
	for _, angle in ipairs({1.35, -1.35, 1.95, -1.95, 2.6, -2.6}) do
		local dir = a + angle * w.sign
		local x, y = pos.x + 320 * math.cos(dir), pos.y + 320 * math.sin(dir)
		if walkable(x, y, pos.z, pos.x, pos.y, t)
			and (not shared.danger_at or (shared.danger_at(x, y) or 0) <= 0) then
			w.goal, w.until_t, w.next, w.tick = Vector(x, y, pos.z), t + 0.9, t + 0.18, t
			run.last_move = nil
			side.uni_unyield(t)
			log("unicycle: wall detour", math.floor(x), math.floor(y))
			move_to(w.goal, false)
			return true
		end
	end
	return false
end

function ext.invoker_upgrade(hero, t)
	if not ui.fight:Get() or not ui.items:Get() or run.dialog
		or spot.active or shared.dc_spotlight_active or shared.dc_dodger_pending or t < (shared.dodge_until or 0)
		or (run.swing and t < (run.swing.release or 0)) or t < (run.next_order or 0) or hero_restricted(hero) then return false end
	local ok, _, delay = pcall(fight.invoker_pick_aghanim, hero, TAG)
	if not ok or not delay then return false end
	run.next_order, run.last_move = t + delay, nil
	return true
end

local function think(hero)
	if not Entity.IsAlive(hero) then
		set_task("dead")
		run.was_dead = true
		if ui.fight:Get() or ui.objectives:Get() then pick_revive(hero) end
		return
	end
	if run.was_dead then
		run.was_dead, run.revived, run.revive_cast, run.revive_step, run.revive_done_at = false, now(), nil, 0, nil
	end
	if ui.level:Get() and level_up(hero) then return end
	if outpost_chan_guard(hero) then return end
	if fight.busy(hero) then return end
	if run._is_invoker and ext.invoker_upgrade(hero, now()) then return end
	if ui.exp_tactics:Get() and ext.marci_follow(hero, now()) then return end
	if ui.fight:Get() and fight.recall_chakram(hero, TAG, ext.enabled()) then
		log("recall chakram")
		return
	end
	if handle_dialog(hero) then return end
	if Entity.IsAlive(hero) and not run.in_airlock and not run.in_vestibule and not backstage_open() and ui.fight:Get() and wants("DefeatBoss") and not run.survive_boss
		and (now() - (run.last_order_t or 0)) > 4.0 and #fight.enemies(hero, Entity.GetAbsOrigin(hero), 3400) == 0 then
		local pos_w = Entity.GetAbsOrigin(hero)
		local step_w = spot.arena_center(hero, pos_w) or hint_spot(hero)
		if step_w and (step_w - pos_w):Length2D() > 120 then
			log("anti-afk watchdog: 4s without orders on a quiet boss room, stepping in")
			set_task("approach")
			walk_to(step_w, false)
		end
	end
	if run.in_airlock then
		run.safe, run.hold = nil, nil
		if hero_key(hero):lower():find("largo", 1, true) ~= nil and fight.largo_idle then
			fight.largo_idle(hero, TAG, ext.enabled())
		end
		if not airlock_step(hero) then set_task("idle") end
	else
		stage_step(hero)
	end
end

function selfplay.OnUpdateEx()
	ext.tick_session()
end

local function selfplay_on_update_body()
	if not ui.enable:Get() then
		ext.release_dodge()
		ext.chg_dodger(false)
		run._ui_en = false
		run.route_grid = nil
		run.on, run.armed = false, false
		shared.sp_on = false
		ext.leave_countdown_at, ext.sess_want_leave = nil, false
		set_task("off")
		return
	end
	run._ui_en = true
	if not run.armed then run.on, run.armed = true, true end
	if ui.key:IsPressed() then
		run.on = not run.on
		if not run.on and (ext.leave_countdown_at or ext.sess_safe or ext.sess_want_leave) then
			ext.leave_countdown_at = nil
			ext.sess_safe = false
			ext.sess_want_leave = false
			Log.Write("[SelfPlay] Авто-выход отменён пользователем (пауза).")
		end
	end
	shared.sp_on = run.on
	if not run.on or not in_mode() then
		ext.release_dodge()
		ext.chg_dodger(false)
		ext.wr_post, run.combat_approach = nil, nil
		run.route_grid = nil
		set_task("off")
		return
	end
	local hero = Heroes.GetLocal()
	if not hero or not Entities.Contains(hero) then return end
	local t = now()
	if run.route_grid and t >= run.route_until then run.route_grid = nil end
	local hidx = Entity.GetIndex(hero)
	if run._hero_idx and (run._hero_idx ~= hidx or t < (run._hero_gt or t) - 5) then
		log("new match or hero detected, resetting run state")
		selfplay.OnGameEnd()
		run._hero_idx, run._hero_gt = hidx, t
		return
	end
	run._hero_idx, run._hero_gt = hidx, t
	if run._is_largo_idx ~= hidx then
		run._is_largo_idx = hidx
		local hkl = hero_key(hero):lower()
		run._is_largo = hkl:find("largo", 1, true) ~= nil
		run._is_invoker = hkl:find("invoker", 1, true) ~= nil
		run._is_bex = hkl:find("bex", 1, true) ~= nil
	end
	local alive = Entity.IsAlive(hero)
	local globe = alive and shared.globe_active(hero)
	local wheels = alive and not globe and shared.cog_wheels(hero, t)
	if (globe and true or false) ~= (run.globe_was == true) then
		local gp = Entity.GetAbsOrigin(hero)
		if globe then
			run.globe_was, run.globe_from, run.globe_at = true, gp, t
			log("globe", "mount", NPC.HasModifier(hero, "modifier_dark_carnival_rolling_globe_on_ball") and "ball" or "dash")
		else
			log("globe", "dismount", string.format("%.1fs moved %.0f", t - (run.globe_at or t), run.globe_from and (gp - run.globe_from):Length2D() or 0))
			run.globe_was, run.globe_from, run.globe_at = nil, nil, nil
			run.path, run.progress, run.walk_detour = nil, nil, nil
		end
	end
	if alive and not globe and not combo_held() and ui.fight:Get() and (wheels or PILOT.yielding(t)) and ext.reason ~= "manual"
		and (type(DODGER_SLEEPS) ~= "table" or (tonumber(DODGER_SLEEPS.ALL) or 0) <= t)
		and (Entity.GetHealth(hero) or 0) < 0.35 * math.max(1, Entity.GetMaxHealth(hero) or 1) then
		local ro = run._rd_opts or {}
		run._rd_opts = ro
		ro.items = ui.items:Get()
		ro.allow_spell = spell_user_enabled
		ro.in_airlock = run.in_airlock
		ro.burst_guard = false
		ro.self_only = true
		local used = fight.reactive_defense_tick(hero, TAG, ext.enabled(), ro)
		ro.self_only = nil
		if used then return end
	end
	ext.custom_live = ext.custom() and alive and not globe and not combo_held() and not run.in_airlock and not ext.charging(hero, t)
		and not (ext.reason == "manual" and t < (shared.dodge_until or 0)) and (t >= (ext.dc_mg_until or 0) or ext.dc_mg_until - t > 1)
	if not ext.custom_live then ext.release_dodge() end
	if alive and not globe and not wheels and not combo_held() then
		local yld = PILOT.yielding(t)
		if not yld and t >= (shared.cog_until or 0) and t >= (shared.dodge_until or 0) and ui.fight:Get()
			and (t >= (run.next_order or 0) or (Entity.GetHealth(hero) or 0) < 0.35 * math.max(1, Entity.GetMaxHealth(hero) or 1)) then
			local ro = run._rd_opts or {}
			run._rd_opts = ro
			ro.items = ui.items:Get()
			ro.allow_spell = spell_user_enabled
			ro.in_airlock = run.in_airlock
			ro.burst_guard = not fight.brawl
			ro.ally_wind = ui.ally_wind:Get()
			if fight.reactive_defense_tick(hero, TAG, ext.enabled(), ro) then
				run.next_order = math.max(run.next_order or 0, t + 0.1)
				return
			end
		end
		if ext.custom_live then
			local dd = run._dodger
			if not dd then dd = __require("assets.dc_dodger") run._dodger = dd end
			local dctx = run._dctx
			if not dctx then dctx = {} run._dctx = dctx end
			local sb = shared.stage_boss
			dctx.is_boss = sb ~= nil and Entity.IsEntity(sb) and Entity.IsAlive(sb)
			dctx.attack_shields = ui.fight:Get() and not run.survive_boss and (wants("DefeatBoss") or (run.encounter or ""):find("sven_automaton", 1, true) ~= nil)
			dctx.items = ui.items:Get()
			dctx.encounter = run.encounter
			dctx.in_airlock = run.in_airlock
			dctx.in_vestibule = run.in_vestibule == true
			dctx.finale_commit = t < (run.finale_commit_until or 0)
			dctx.dialog = run.dialog
			dctx.diff = math.min(5, math.max(1, tonumber(STATS.read_difficulty()) or 1))
			dctx.attack_range = (NPC.GetAttackRange(hero) or 180) + (NPC.GetAttackRangeBonus(hero) or 0)
			dctx.save_until = fight.reactive_cast_until and fight.reactive_cast_until(hero, t) or 0
			dctx.rush_door, dctx.exit_x, dctx.exit_y = false, nil, nil
			if (run.backstage_since or run.backstage_event) and backstage_open() and ui.objectives:Get() then
				local door = run.arrow or run.exit_last
				if door then
					dctx.exit_x, dctx.exit_y = door.x, door.y
					if (door - Entity.GetAbsOrigin(hero)):Length2D() <= 540 and hp_frac(hero) > 0.25 then dctx.rush_door = true end
				end
			end
			local an, sw = run.anim, run.swing
			if an and t < an.t + an.point then
				dctx.swing_rem = an.t + an.point - t
			elseif sw and sw.in_range and t < (sw.release or 0) then
				dctx.swing_rem = sw.release - t
			else
				dctx.swing_rem = 0
			end
			local kiting = run.task == "kite" or t < (shared.kiting_until or 0)
			dctx.kiting, dctx.kite_x, dctx.kite_y = kiting, nil, nil
			if kiting then
				local kp = (run.last_move and run.last_move.pos) or run.spot
				if kp and kp.x and kp.y then dctx.kite_x, dctx.kite_y = kp.x, kp.y end
			end
			local te = spot.boss
			if not (te and Entity.IsEntity(te) and Entity.IsAlive(te)) then
				te = not kiting and sw and sw.target or nil
				if te and not (Entity.IsEntity(te) and Entity.IsAlive(te)) then te = nil end
			end
			dctx.target_x, dctx.target_y = nil, nil
			if te then
				local ok_bp, bp = pcall(Entity.GetAbsOrigin, te)
				if ok_bp and bp then dctx.target_x, dctx.target_y = bp.x, bp.y end
			end
			local took = dd.tick(hero, dctx)
			if dd.last_reason == "minigame" or dd.last_reason == "minigame_mod" then
				ext.dc_mg_until = t + 1
				ext.release_dodge()
			else
				ext.chg_dodger(true)
				if took then
					if dd.issued_step and ext.kisses_stop(hero, t) and dd.step_dest then
						order(dd.step_order or ORDER.DOTA_UNIT_ORDER_MOVE_TO_POSITION, nil, dd.step_dest, nil, true)
					end
					ext.dodge_step(t, dd.issued_step)
					if (dd.issued_step or NPC.IsRunning(hero)) and (ui.ported_extra == nil or ui.ported_extra:Get()) then ext.abyss_step(hero, t, dd.issued_step) end
					if not run._was_dc_dodge then run.next_dodge_cast = math.max(run.next_dodge_cast or 0, t + 0.12) end
					run._was_dc_dodge = true
					set_task("dodge", dd.last_reason)
					if ui.fight:Get() and t >= (run.next_dodge_cast or 0) and NPC.IsRunning(hero) then
						run.next_dodge_cast = t + 0.16
						dodge_cast(hero)
					end
					return
				elseif run._was_dc_dodge then
					ext.resume_after_dodge(t)
				end
			end
		end
		ext.port_clock(t)
		if not yld and ui.fight:Get() and not run.in_airlock and not run.dialog then
			if (ui.ported_extra == nil or ui.ported_extra:Get()) then
				ext.abyss_step(hero, t, false)
				if ext.kisses_step(hero, t) then return end
			end
		end
		if run._is_largo and fight.largo_beat_tick then
			if not yld then fight.largo_beat_tick(hero, TAG, ext.enabled()) end
		elseif run._is_invoker and fight.invoker_fast_tick then
			if not yld then fight.invoker_fast_tick(hero, TAG, ext.enabled()) end
		elseif run._is_bex and fight.bex_check_shriek_stop and NPC.IsChannellingAbility(hero) then
			local pos_b = Entity.GetAbsOrigin(hero)
			fight.bex_check_shriek_stop(hero, fight.enemies(hero, pos_b, 1050), TAG, ext.enabled(), shared.danger_at)
		elseif ui.fight:Get() and NPC.IsChannellingAbility(hero) then
			fight.check_channel_stop(hero, TAG, ext.enabled(), shared.danger_at, spell_user_enabled)
		end
	end
	if alive and not globe and not wheels and not combo_held() and ui.fight:Get() and t >= (run.next_order or 0) and not PILOT.yielding(t)
		and NPC.GetUnitName(hero):find("crystal_maiden", 1, true) and ui.exp_tactics:Get() and plates.cm_cycle(hero, t) then return end
	if fight.aw_clone_tick and not globe and not run.in_airlock and not combo_held() and ui.fight:Get()
		and (not alive or wheels or PILOT.yielding(t)) then
		fight.aw_clone_tick(hero, TAG, ext.enabled(), PILOT.spell_ok, PILOT.brain_item_ok)
	end
	if fight.meteor_wait(hero, t) and not (run.in_airlock or backstage_open()) then shared.boss_active_at = os.clock() return end
	if t < run.next_think then return end
	run.next_think = t + 0.1
	run._ui_debug = ui.debug:Get()
	do
		local bh = Entity.GetHealth(hero) or 0
		if Entity.IsAlive(hero) and run.burst_hp and bh < run.burst_hp then
			local blost = run.burst_hp - bh
			if blost > (run.burst_v or 0) or t - (run.burst_t or -99) > 10 then run.burst_v, run.burst_t = blost, t end
			run.hit_at = t
		end
		run.burst_hp = Entity.IsAlive(hero) and bh or nil
	end
	if run.jr then
		local jr, jp = run.jr, Entity.GetAbsOrigin(hero)
		local jdt = t - (jr.tick_at or t)
		jr.tick_at = t
		if jdt > 0 and jdt < 1 and alive and (run.task == "fight" or run.task == "boss" or run.task == "kite" or run.task == "strafe") then
			jr.combat = (jr.combat or 0) + jdt
			local age = t - (fight.last_cast_at or -99)
			if age >= 0 and age < 0.5 then jr.casting = (jr.casting or 0) + jdt
			elseif not NPC.IsAttacking(hero) and not NPC.IsChannellingAbility(hero) then jr.quiet = (jr.quiet or 0) + jdt end
		end
		if jdt > 0 and jdt < 1 and jr.px and (jp.x - jr.px) ^ 2 + (jp.y - jr.py) ^ 2 < 100 and not NPC.IsAttacking(hero) then
			jr.idle = jr.idle + jdt
			jr.it = jr.it or {}
			local itk = run.task or "?"
			jr.it[itk] = (jr.it[itk] or 0) + jdt
		end
		jr.px, jr.py = jp.x, jp.y
		local jalive = Entity.IsAlive(hero)
		local jhp = Entity.GetHealth(hero) or 0
		if jalive and jr.hp and jhp < jr.hp then
			local lost = jr.hp - jhp
			if not jr.ev then
				jr.dmg = jr.dmg + lost
				local jt = run.task or "?"
				jr.src[jt] = (jr.src[jt] or 0) + lost
			end
		end
		local hp_before = jr.hp
		jr.hp = jalive and jhp or nil
		if jr.alive and not jalive then
			jr.deaths = jr.deaths + 1
			log("j_death", run.encounter or "", "task", run.task, run.detail or "", "focus", run.j_focus_nm or "-",
				string.format("room_dmg %.0f", jr.dmg),
				string.format("hp_before %.2f", (hp_before or 0) / math.max(1, Entity.GetMaxHealth(hero) or 1)),
				run.arrow_hide_at and t - run.arrow_hide_at <= 0.3 and "gate" or "")
			if (run.encounter or ""):lower():find("tight_?rope") then run.rope_skip_until = now() + 20 end
		end
		jr.alive = jalive
	end
	run._ui_side_or_obj = ui.sideshows:Get() or ui.objectives:Get()
	run._ui_spot = (ui.spotlight and ui.spotlight:Get()) == true
	if combo_held() then
		ext.release_dodge()
		ext.chg_dodger(false)
		ext.wr_post = nil
		ext.leave_countdown_at = nil
		set_task("paused")
		return
	end
	ext.check_hopeless_solo(hero, t, spot.boss)
	if ext.check_auto_leave(hero, t) then return end
	read_hud()
	survey_optional(hero)
	if (ui.ported_extra == nil or ui.ported_extra:Get()) and ext.supernova_wait(hero, t) then return end
	if side.uni_unstick(hero, t) then return end
	if Entity.IsAlive(hero) then spot.scan(hero, t) else spot.active, spot.aim, spot.best = false, nil, nil end
	do
		local bn, b = nil, spot.boss
		if not run.in_airlock and b and Entity.IsEntity(b) and Entities.Contains(b) and Entity.IsAlive(b) then
			local ok_bn, nm = pcall(NPC.GetUnitName, b)
			if ok_bn and type(nm) == "string" and nm ~= "" and spot.is_boss_unit(nm, b) then bn = nm end
		end
		shared.boss_active_name, shared.boss_active_at, shared.stage_boss = bn, os.clock(), bn and b or nil
	end
	if ext.enabled() then
		ext.tick(hero, t)
		if globe or not alive then ext.wr_post = nil
		else ext.post_dodge(hero, t, wheels or t < (shared.dodge_until or 0)) end
	end
	if ui.debug:Get() and t >= (run.next_beat or 0) and Entity.IsAlive(hero) then
		run.next_beat = t + 1
		local hp = Entity.GetHealth(hero) / math.max(1, Entity.GetMaxHealth(hero))
		local near = fight.enemies(hero, Entity.GetAbsOrigin(hero), 650)
		local exit = exit_spot(hero)
		log("beat", string.format("hp %.0f%% (%d) crowd %.1f limit %.1f lvl %d left %s exit %s", hp * 100, math.floor(Entity.GetHealth(hero) or 0),
			crowd_weight(hero, near, 650), engage_limit(hero, hp), math.floor(NPC.GetCurrentLevel(hero) or 0), tostring(phase_left()),
			exit and string.format("%.0f at %.0f,%.0f me %.0f,%.0f", (exit - Entity.GetAbsOrigin(hero)):Length2D(), exit.x, exit.y,
				Entity.GetAbsOrigin(hero).x, Entity.GetAbsOrigin(hero).y) or "-"))
		log("combat", string.format("think %.1fms swings %d xp %.0f ", run.think_ms or 0, run.attacks or 0, Hero.GetCurrentXP(hero)) .. (run.dbg or ""))
		run.think_ms, run.dbg, run.attacks = 0, nil, 0
		if run.hurt then
			local rows = {}
			for k, v in pairs(run.hurt) do rows[#rows + 1] = {k, v} end
			table.sort(rows, function(a, b) return a[2] > b[2] end)
			local parts = {}
			for i = 1, math.min(4, #rows) do parts[i] = string.format("%s %.0f", rows[i][1], rows[i][2]) end
			log("hurt", table.concat(parts, ", "))
			run.hurt = nil
		end
	end
	if ui.debug:Get() then
		local seen = {}
		for kind, done in pairs(run.objectives) do seen[#seen + 1] = kind .. (done and "+" or "-") end
		table.sort(seen)
		local key = table.concat(seen, " ") .. (run.in_airlock and " [airlock]" or "")
		if key ~= run.last_objectives then
			run.last_objectives = key
			log("objectives", key)
		end
	end
	if globe then
		shared.goal = nil
		run.last_move, run.mv, run.spot, run.flee_lock, run.swing = nil, nil, nil, nil, nil
		run.wd, run.walk_osc = nil, nil
		if side.globe then
			if not side.globe.open then plates.clear_nav_cache() end
			side.globe.open, side.globe.mounted_ever = true, true
			local left = phase_left()
			if left and left > 0 then side.globe.min_left = math.min(side.globe.min_left or left, left) end
		end
		set_task("sideshow", "globe")
		return
	end
	if wheels then
		shared.goal = nil
		run.last_move, run.mv, run.spot, run.flee_lock, run.swing = nil, nil, nil, nil, nil
		if run.task ~= "dodge_ext" then set_task("dodge_ext") end
		PILOT.cog_hit(hero, t)
		return
	end
	if fight.reactive_cast_until then
		local defensive_until = fight.reactive_cast_until(hero, t)
		if defensive_until and defensive_until > t then
			run.next_order = math.max(run.next_order or 0, defensive_until)
		end
	end
	if t < run.next_order then return end
	local xr = Entity.IsAlive(hero) and ext.reason ~= "manual" and t >= (shared.cog_until or 0)
		and t >= (run.greedy_until or 0)
		and (run.backstage_since ~= nil or run.backstage_open or run.arrow ~= nil) and backstage_open()
		and hp_frac(hero) > 0.34
	if xr then
		local enc_l = (run.encounter or ""):lower()
		if enc_l:find("boss", 1, true) or enc_l:find("cogliacci", 1, true) then xr = false end
	end
	if not xr or t - (ext.xr_last or -100) > 1.5 or t < (ext.xr_last or -100) or t < (ext.xr_t or -100) then
		ext.xr_t, ext.xr_d, ext.xr_last = nil, nil, nil
	end
	local ycap = xr and 0.8 or 2.5
	if (shared.dodge_until or 0) > t + ycap then shared.dodge_until = t + ycap end
	if t < (shared.dodge_until or 0) and ext.reason ~= "manual" and ext.safe_no_dodge(t) then
		ext.clear_dodge()
	end
	if t < (shared.dodge_until or 0) and ext.reason ~= "manual" and t < (run.finale_commit_until or 0)
		and Entity.IsAlive(hero) and hp_frac(hero) > 0.34 then
		local door = run.arrow or exit_spot(hero)
		if door and (door - Entity.GetAbsOrigin(hero)):Length2D() <= 440 then ext.clear_dodge() end
	end
	if t < (shared.dodge_until or 0) then
		local broke_stuck = false
		if xr then
			local door = run.arrow or exit_spot(hero)
			if door then
				local dd = (door - Entity.GetAbsOrigin(hero)):Length2D()
				ext.xr_last = t
				if not ext.xr_t or dd <= ext.xr_d - 150 or hero_restricted(hero) then
					ext.xr_t, ext.xr_d = t, dd
				elseif t - ext.xr_t >= (run.arrow and 1.0 or 3.0) then
					log("exit yield breaker", string.format("%.0f -> %.0f in %.1fs", ext.xr_d, dd, t - ext.xr_t))
					ext.xr_t, ext.xr_d = nil, nil
					ext.clear_dodge()
					ext.ignore_until = t + 1.5
					broke_stuck = true
				end
			end
		end
		if not broke_stuck and Entity.IsAlive(hero) and ext.reason ~= "manual" and not hero_restricted(hero) then
			local hpos = Entity.GetAbsOrigin(hero)
			if not ext.stuck_pos or (hpos - ext.stuck_pos):Length2D() > 45 then
				ext.stuck_pos = hpos
				ext.stuck_since = t
			elseif t - (ext.stuck_since or t) >= (((run.encounter or ""):find("cogliacci", 1, true)
				and (not shared.danger_at or (shared.danger_at(hpos.x, hpos.y, true) or 0) <= 0)
				and (type(DODGER_SLEEPS) ~= "table" or (tonumber(DODGER_SLEEPS.ALL) or 0) <= t)) and 1.5 or 4.0) then
				ext.break_n = t - (ext.break_last or -100) <= 30 and (ext.break_n or 0) + 1 or 1
				ext.break_last = t
				local ign = (run.encounter or ""):find("cogliacci", 1, true) and 1.0 or (ext.break_n >= 2 and 6.0 or 2.0)
				Log.Write(string.format("[SelfPlay] Сброс зависшей уступки доджеру Umbrella (герой стоял >4с), пауза %.0fс.", ign))
				ext.clear_dodge()
				ext.ignore_until = t + ign
				broke_stuck = true
			end
		else
			ext.stuck_pos = nil
		end
		if not broke_stuck then
			local dtask = ext.enabled() and (ext.reason == "manual" and "dodge_manual" or "dodge_ext") or "dodge"
			if run.task ~= dtask then log("yield to dodger", dtask) end
			run.last_move = nil
			set_task(dtask)
			if ext.reason ~= "manual" and ui.fight:Get() and not PILOT.cog_hit(hero, t) and t >= (run.next_dodge_cast or 0) then
				run.next_dodge_cast = t + 0.22
				dodge_cast(hero)
			end
			return
		end
	else
		ext.stuck_pos = nil
	end
	local c0 = os.clock()
	if t >= (run.next_ground or 0) then
		run.next_ground = t + 0.3
		mark_ground(hero)
	end
	think(hero)
	if ext.leave_countdown_at then
		set_task("leaving", math.max(1, math.ceil(ext.leave_countdown_at - t)))
	end
	local enc_now = (run.encounter or ""):lower()
	if Entity.IsAlive(hero) and not hero_restricted(hero) and not run.dialog
		and not sready.has_ready_mod(hero)
		and not NPC.HasModifier(hero, "modifier_dark_carnival_mystery_box_in_box")
		and not __hero_channel_like(hero)
		and not (run.task == "sideshow" and tostring(run.detail):sub(1, 7) == "mystery")
		and not enc_now:find("tight_rope", 1, true) and not enc_now:find("rope", 1, true)
		and run.task ~= "hold" and run.task ~= "spotlight_in" and run.task ~= "dodge_manual" and run.task ~= "dodge_ext" then
		local hpos = Entity.GetAbsOrigin(hero)
		local moving = NPC.IsRunning(hero) or fight.busy(hero) or ext.busy_at_rest(hero, t)
			or ((run.task == "fight" or run.task == "optional" or run.task == "kite" or run.task == "evade" or run.task == "breakout" or run.task == "retreat") and ((run.anim and t >= run.anim.t and t - run.anim.t < 1) or NPC.IsAttacking(hero)))
		local wd = run.wd
		if moving or not wd or (hpos - wd.pos):Length2D() > 55 then
			run.wd = {pos = hpos, since = t, nudged = 0}
		elseif t - wd.since > 6.5 and t - (wd.last_reset or 0) > 6.0 then
			wd.last_reset = t
			wd.nudged = (wd.nudged or 0) + 1
			ext.clear_dodge()
			run.last_move, run.path, run.mv, run.progress = nil, nil, nil, nil
			run.plate_spot, run.plate_arrived = nil, nil
			run.plate_direct_until = t + 4.5
			run.walk_direct = nil
			run.explore_pt, run.explore_next, run.explore_steps, run.plate_settled, run.plate_recheck, run.plate_ready_cnt = nil, nil, 0, nil, nil, 0
			sready.cur, sready.arrived = nil, nil
			if side.globe then
				side.globe.tgt, side.globe.explore_pt, side.globe.mount_id, side.globe.mount_since = nil, nil, nil, nil
			end
			run.next_order = 0
			if ui.debug:Get() or wd.nudged == 1 then
				Log.Write(string.format("[SelfPlay] Watchdog: сброс застревания (task=%s, airlock=%s, enc=%s)",
					tostring(run.task), tostring(run.in_airlock), tostring(run.encounter)))
			end
			if run.task == "idle" or ((run.task == "plate" or run.task == "plate_go") and wd.nudged >= 2) then
				local _, rpeers, team_c = plates.ally_info(hero)
				local dest = (rpeers[1] and rpeers[1].pos) or team_c or run.arrow
				if dest and (dest - hpos):Length2D() > 260 then
					move_to(dest, false)
				end
			end
		end
	else
		run.wd = nil
	end
	local spent = (os.clock() - c0) * 1000
	if spent > (run.think_ms or 0) then run.think_ms = spent end
end

function plates.cm_cycle(hero, t)
	local cyc = run.cm_cycle
	local field = NPC.HasModifier(hero, "modifier_crystal_maiden_freezing_field") or NPC.HasModifier(hero, "modifier_crystal_maiden_freezing_field_dc")
	local riding = NPC.HasModifier(hero, "modifier_item_dark_carnival_relic_unicycle_ride")
	local enc = run.encounter or ""
	local mg = enc:find("^bonus_") or enc:find("^sideshow_") or enc:find("^minigame_")
	if not field or mg or run.in_airlock or run.backstage_since then
		run.cm_cycle = nil
		if cyc and cyc.auto and riding and not mg and (cyc.seen or t - cyc.start < 0.7) and t - cyc.start < 13 and not shared.dc_dodger_pending then
			return order(ORDER.DOTA_UNIT_ORDER_STOP) ~= false
		end
		return false
	end
	local scep = NPC.HasModifier(hero, "modifier_item_ultimate_scepter_consumed") or NPC.HasModifier(hero, "modifier_item_ultimate_scepter")
		or (NPC.HasScepter and NPC.HasScepter(hero))
	if not scep or plates.relic_on(hero, "arctic_coat") or run.dialog then return false end
	if not riding and not cyc and not (ui.items:Get() and plates.relic_on(hero, "unicycle")) then return false end
	if not cyc or t < cyc.start or t - cyc.start > 13 then
		cyc = {start = t, auto = false}
		run.cm_cycle = cyc
	end
	if not riding and (cyc.auto or cyc.seen) then
		if cyc.seen or t - (cyc.mount or cyc.start) > 0.7 then cyc.auto, cyc.seen = false, true end
		return false
	end
	if cyc.next and t < cyc.next then return false end
	cyc.next = t + 0.16
	if riding then cyc.seen = true end
	if hp_frac(hero) < 0.40 or shared.dc_dodger_pending or shared.dc_spotlight_active or t < (shared.dodge_until or 0) or backstage_open() then return false end
	local p = Entity.GetAbsOrigin(hero)
	local bodies, best_a, nearest = {}, nil, nil
	for _, u in ipairs(fight.enemies(hero, p, 1550)) do
		if u.npc and u.visible ~= false and not (u.attack_only or u.decoy) and (u.hp or 1) > 0 then
			local dx, dy = u.x - p.x + (u.vx or 0) * 0.32, u.y - p.y + (u.vy or 0) * 0.32
			local d2 = dx * dx + dy * dy
			if d2 < 1550 * 1550 then
				local w = (u.big or u.hero) and 4 or 1
				bodies[#bodies + 1] = {dx = dx, dy = dy, w = w}
				if not nearest or d2 / w < nearest then nearest, best_a = d2 / w, math.atan(dy, dx) end
				if #bodies >= 36 then break end
			end
		end
	end
	if not best_a then return false end
	local len, rad, hp, last = 410, 745, hp_frac(hero), cyc.last
	local frac = math.min(1, 750 * 0.52 / len)
	local cands = {}
	for i = 0, 15 do
		local ang = best_a + math.pi * i / 8
		local ux, uy = math.cos(ang), math.sin(ang)
		local nx, ny = ux * len * frac, uy * len * frac
		local score, hits, body = 0, 0, 0
		for _, b in ipairs(bodies) do
			local d2 = (b.dx - nx) ^ 2 + (b.dy - ny) ^ 2
			if d2 < rad * rad then
				hits = hits + 1
				score = score + b.w * (1.15 - math.abs(d2 - 425 * 425) / (rad * rad) * 0.36)
			end
			local along = b.dx * ux + b.dy * uy
			if along >= 70 and along <= len + 85 and math.abs(b.dx * uy - b.dy * ux) < 100 and b.w < 3 then
				score = score + (hp >= 0.65 and 1.24 or -0.75)
			end
			if (b.dx - ux * len) ^ 2 + (b.dy - uy * len) ^ 2 < 175 * 175 then body = body + b.w end
		end
		if hits > 0 then
			score = score - body * (hp >= 0.65 and 0.30 or 1.05)
			if last and t - last.t < 0.7 then score = score + 0.78 * (last.ux * ux + last.uy * uy) end
			cands[#cands + 1] = {x = p.x + ux * len, y = p.y + uy * len, ux = ux, uy = uy, score = score, hits = hits, t = t}
		end
	end
	table.sort(cands, function(a, b) return a.score > b.score end)
	local pick
	for _, c in ipairs(cands) do
		local dest = Vector(c.x, c.y, p.z)
		local ok = GridNav.IsTraversable(dest) and clear_line(p, dest)
		if ok and shared.danger_at then
			for k = 1, 3 do
				if (shared.danger_at(p.x + (c.x - p.x) * k / 3, p.y + (c.y - p.y) * k / 3) or 0) > 0 then ok = false break end
			end
		end
		if ok then pick = c break end
	end
	if not pick then return false end
	if not riding then
		if not ui.items:Get() or (Enum.ModifierState.MODIFIER_STATE_MUTED and NPC.HasState(hero, Enum.ModifierState.MODIFIER_STATE_MUTED)) then return false end
		local an = "item_dark_carnival_souvenir_activator"
		local it = NPC.GetItemByIndex(hero, 16)
		if not it or Ability.GetName(it) ~= an then it = NPC.GetItem(hero, an, false) end
		if not it or Ability.GetName(it) ~= an or not Ability.IsCastable(it, NPC.GetMana(hero)) then return false end
		local mod = NPC.GetModifier and NPC.GetModifier(hero, "modifier_item_dark_carnival_relic_unicycle")
		local relic = mod and Modifier.GetAbility and Modifier.GetAbility(mod)
		if relic and Entity.IsAbility(relic) and (Ability.GetCooldown(relic) or 0) > 0 then return false end
		if Ability.CastNoTarget(it, false, ext.enabled(), true, TAG) == false then return false end
		cyc.auto, cyc.next, cyc.mount = true, t + 0.055, t
		run.next_order, run.last_move = t + 0.1, nil
		set_task("fight", "unicycle")
		log("cm_cycle mount")
		return true
	end
	if last and t - last.t < 0.30 and last.ux * pick.ux + last.uy * pick.uy > 0.95 then return false end
	if order(ORDER.DOTA_UNIT_ORDER_MOVE_TO_POSITION, nil, Vector(pick.x, pick.y, p.z)) then
		cyc.last = pick
		run.last_move = nil
		set_task("fight", "unicycle")
		run.jl("j_cm_cycle", 0.65, "hits", pick.hits)
		return true
	end
	return false
end

function selfplay.OnUpdate()
	local ok, err = pcall(selfplay_on_update_body)
	if ok then
		if run.err_since and os.clock() - (run.err_last or 0) > 1.0 then run.err_since = nil end
		return
	end
	local key = tostring(err)
	if ext.chg_off then pcall(ext.chg_dodger, false) end
	run.err_seen = run.err_seen or {}
	if not run.err_seen[key] then
		run.err_seen[key] = true
		log("OnUpdate error (suppressed after first):", key)
	end
	local rt = os.clock()
	run.err_last = rt
	run.err_since = run.err_since or rt
	if rt - run.err_since >= 3 then
		run.err_since = rt
		Log.Write("[SelfPlay] OnUpdate падает каждый тик, сброс навигации: " .. key)
		pcall(function()
			ext.clear_dodge()
			run.last_move, run.path, run.mv, run.spot, run.progress, run.wd = nil, nil, nil, nil, nil, nil
			run.plate_spot, run.plate_arrived, run.walk_direct = nil, nil, nil
			run.explore_pt, run.explore_next, run.explore_steps = nil, nil, 0
			sready.cur, sready.arrived = nil, nil
			run.next_order = 0
		end)
	end
end

function selfplay.OnPrepareUnitOrders(data)
	if side.uni_block(data) then return false end
	if data and data.order == ORDER.DOTA_UNIT_ORDER_CAST_POSITION and data.position and data.npc and data.ability
		and in_mode()
		and Entity.IsEntity(data.npc) and Entities.Contains(data.npc) and data.npc == Heroes.GetLocal()
		and Entity.IsAlive(data.npc) and Entity.IsEntity(data.ability) and Entities.Contains(data.ability)
		and Entity.IsAbility(data.ability) and Ability.GetOwner(data.ability) == data.npc then
		local name = (Ability.GetName(data.ability) or ""):gsub("_dc$", "")
		if PILOT.BLINK_ITEMS[name] or PILOT.BLINK_SPELLS[name] then
			fight.note_blink(data.npc, data.position.x, data.position.y)
		end
	end
	if data and data.npc and data.npc == Heroes.GetLocal() then
		if data.order == ORDER.DOTA_UNIT_ORDER_CAST_TARGET and data.ability then
			local ok_n, an = pcall(Ability.GetName, data.ability)
			if ok_n and type(an) == "string" and an:find("^spirit_breaker_charge_of_darkness") then ext.chg_t = now() end
		elseif ext.chg_stop[data.order] and type(data.identifier) == "string" and data.identifier ~= ""
			and ext.charging(data.npc, now())
			and not Input.IsKeyDown(Enum.ButtonCode.KEY_MOUSE1) and not Input.IsKeyDown(Enum.ButtonCode.KEY_MOUSE2) then
			ext.sent_pending = false
			return false
		end
	end
	ext.on_order("prep", data)
	return true
end

function selfplay.OnUnitOrderAdded(data)
	side.uni_note(data)
	ext.on_order("added", data)
end

function selfplay.OnParticleCreate(data)
	if not run._ui_en or not run._in_mode_v then return end
	if run._is_largo and fight.largo_on_particle then fight.largo_on_particle(data) end
	local raw_nm = data and (data.fullName or data.name)
	if not raw_nm or raw_nm == "" then return end
	if run._ui_side_or_obj then
		local enc = run.encounter or ""
		if run.in_airlock or enc:find("^bonus_") or raw_nm:find("globe", 1, true) or raw_nm:find("Globe", 1, true) then
			side.on_particle_create(data)
		end
	end
	if run.on and run._ui_spot then
		local fn = data.fullName
		if fn and (fn:find("cogliacci_spotlight", 1, true) or fn:find("Cogliacci", 1, true)) then
			spot.on_particle_create(data)
		end
	end
end

function selfplay.OnParticleUpdate(data)
	if not run._ui_en or not run._in_mode_v then return end
	if next(side.hazards) or next(side.rewards) or next(side.pads)
		or (side.globe and side.globe.fx_spots and next(side.globe.fx_spots)) then
		side.on_particle_update(data)
	end
	if run._ui_spot and next(spot.particles) then
		spot.on_particle_update(data)
	end
end

selfplay.OnParticleUpdateFallback = selfplay.OnParticleUpdate

function selfplay.OnParticleUpdateEntity(data)
	if not run._ui_en or not run._in_mode_v then return end
	if next(side.rewards) or next(side.hazards)
		or (side.globe and side.globe.fx_spots and next(side.globe.fx_spots)) then
		side.on_particle_update_ent(data)
	end
end

function selfplay.OnEntityCreate(entity)
	if fight.invalidate_world then fight.invalidate_world(entity) end
end

function selfplay.OnEntityDestroy(entity)
	if fight.invalidate_world then fight.invalidate_world(entity) end
	if next(side.rewards) or next(side.hazards)
		or (side.globe and side.globe.fx_spots and next(side.globe.fx_spots)) then
		side.on_entity_destroy(entity)
	end
end

function selfplay.OnParticleDestroy(data)
	if not run._ui_en or not run._in_mode_v then return end
	if next(side.hazards) or next(side.rewards) or next(side.pads)
		or (side.globe and side.globe.fx_spots and next(side.globe.fx_spots)) then
		side.on_particle_destroy(data)
	end
	if run._ui_spot and next(spot.particles) then
		spot.on_particle_destroy(data)
	end
end

local route_colors = {
	safe = Color(80, 224, 150, 230), caution = Color(255, 200, 68, 235),
	danger = Color(255, 84, 88, 245), unknown = Color(184, 198, 208, 190),
	goal = Color(69, 176, 255, 255), kite = Color(202, 127, 255, 255),
	outline = Color(10, 13, 22, 185),
}

local function draw_route(hero)
	local cmd = ext.last_cmd
	if not cmd or cmd.id ~= TAG or cmd.hero ~= hero or not cmd.pos then return end
	if cmd.kind ~= ORDER.DOTA_UNIT_ORDER_MOVE_TO_POSITION and cmd.kind ~= ORDER.DOTA_UNIT_ORDER_ATTACK_MOVE then return end
	local t = now()
	if t < cmd.t or t - cmd.t > 2 or cmd.t <= (ext.last_trigger or -10) then return end
	if t < math.max(shared.cog_until or 0, shared.dodge_until or 0) then return end
	if shared.globe_active(hero) then return end
	if run.task == "paused" or run.task == "dodge_ext" or run.task == "dodge_manual" then return end
	if not hero or not Entities.Contains(hero) or not Entity.IsAlive(hero) then return end
	local start = Entity.GetAbsOrigin(hero)
	local dest = cmd.pos
	local path = run.path
	local kite = run.task == "kite" or run.task == "evade" or run.task == "retreat" or run.task == "breakout"
	local index = path and path.idx
	local follow = not kite and index and path.points and path.points[index] and t < path.until_t
		and (path.points[index] - dest):Length2D() < 100
	local function marker(point, color)
		local at, visible = Render.WorldToScreen(point)
		if visible and at then
			Render.Circle(at, 7, route_colors.outline, 5)
			Render.Circle(at, 7, color, 2.5)
		end
	end
	local remaining = 22
	local function segment(a, b)
		local distance = (b - a):Length2D()
		if distance < 5 then return end
		local steps = math.max(1, math.ceil(distance / 145))
		local prev, visible = Render.WorldToScreen(a)
		for i = 1, math.min(steps, remaining) do
			local ratio = i / steps
			local x, y = a.x + (b.x - a.x) * ratio, a.y + (b.y - a.y) * ratio
			local point = Vector(x, y, a.z + (b.z - a.z) * ratio)
			local next_pt, shown = Render.WorldToScreen(point)
			if prev and visible and next_pt and shown then
				local risk = run.route_grid and t < (run.route_until or 0) and run.route_risk(x, y)
				local color = not risk and route_colors.unknown or risk >= 0.65 and route_colors.danger
					or risk >= 0.3 and route_colors.caution or route_colors.safe
				Render.Line(prev, next_pt, route_colors.outline, 4.5)
				Render.Line(prev, next_pt, color, 2.3)
			end
			prev, visible = next_pt, shown
			remaining = remaining - 1
		end
	end
	segment(start, dest)
	if follow then
		local previous = dest
		for i = index + 1, math.min(#path.points, index + 12) do
			if remaining <= 0 then break end
			segment(previous, path.points[i])
			previous = path.points[i]
		end
	end
	marker(follow and path.goal or dest, kite and route_colors.kite or route_colors.goal)
end

function selfplay.OnDraw()
	local in_m = in_mode()
	if in_m and run.on and ui.route:Get() then
		draw_route(Heroes.GetLocal())
	end
	local tc = os.clock()
	if tc >= (ext._cam_next or 0) then
		ext._cam_next = tc + 0.10
		ext.update_camera(in_m and Heroes.GetLocal() or nil)
	end
	if run._ui_debug and run._dodger and ext.custom() then run._dodger.draw_preview() end
	if ext.umb_note then ext.draw_umb_note() end
end

function selfplay.OnGameEnd()
	TEAM.reset()
	run.party_shape, run.party_t, run.door_boost_at = nil, nil, nil
	if run.jr_room then pcall(run.jr_room, run.encounter or "", "") end
	if shared.dbg_ring then shared.dbg_ring.flush_at = 0 pcall(log, "trace flush: game end") end
	run._in_mode_t, run._is_largo_idx, run._is_largo, run._is_invoker, run._is_bex, run._draw_c = nil, nil, nil, nil, nil, nil
	fight.last_blink, run.last_hero_pos = nil, nil
	run._hero_idx, run._ui_en, run._ui_debug, run._ui_side_or_obj, run._ui_spot = nil, nil, nil, nil, nil
	run._map_tree_chunks, run.tree_cache, run.gnav_fast, run.pickup_meta = nil, nil, nil, nil
	run._unit_stat_c, run._obj_hud_next = nil, nil
	run.ally_c, run.attacks = nil, 0
	PILOT.stat, PILOT.stat_n = {}, 0
	__reset_pchan()
	run.on, run.armed = false, false
	run.arrow, run.hints, run.dialog, run.talked, run.visits, run.talk_retries, run.talk_watch, run.airlock = nil, {}, nil, {}, {}, {}, nil, nil
	run.shop_finishes, run.shop_closed, run.talk_direct_until, run.walk_direct = {}, nil, nil, nil
	run.airlock_at, run.last_dialog_end, run.backstage_since, run.plate_direct_until = nil, nil, nil, nil
	run.backstage_open, run.timed_stage, run.ten_left, run.stage_start_at, run.stage_start_pos = false, nil, nil, nil, nil
	run.airlock_entry, run.entry_airlocks, run.old_npcs, run.old_airlocks, run.bad_airlocks = nil, {}, {}, {}, {}
	run.old_npc_pts, run.old_al_pts, run.old_plate_pts, run.bad_airlock_npcs, run.cur_airlock_seen = {}, {}, {}, {}, {npcs = {}, als = {}}
	run.nav_cache, run.nav_cache_n, run.path_ok_cache, run.ent_cache, run.walk_detour, run.walk_osc = nil, 0, nil, nil, nil, nil
	run.had_boss_obj, run.had_survive_obj, run.boss_killed, run.backstage_event = false, false, false, false
	run.escort_vip, run.escort_since, run.escort_rocks, run.escort_watch, run.escort_roam = nil, nil, nil, nil, nil
	run.approach_watch, run.explore_pt, run.explore_next, run.last_al_pos, run.next_al_track = nil, nil, nil, nil, nil
	run.barrier_cache, run.barrier_locked, run.barrier_tgt, run.in_vestibule, run.exit_commit_until, run.cap_peel_until = nil, nil, nil, nil, nil, nil
	run.to_exit_lock, run.flee_lock, run.breakout, run.body_jam, run.body_trapped_until, run.body_trapped_pos, run.exit_jam = nil, nil, nil, nil, nil, nil, nil
	run.plate_unmet_since, run.shop_click_at = nil, nil
	run.stage_chest_at, run.pickup_skip, run.spot_mv, run.len_path, run.roshan_steer, run.died_at = nil, nil, nil, nil, nil, nil
	rope_pad_offset = nil
	run.marci_throw_at, rope.block, rope.detour, rope.detour_after = nil, nil, nil, nil
	run.explore_steps, run.plate_settled, run.plate_recheck, run.plate_ready_cnt = 0, nil, nil, 0
	run.revive_cast, run.revive_step, run.revive_at, run.revive_done_at, run.next_fast_dodge_cast = nil, 0, nil, nil, nil
	run.next_think, run.next_order, run.revived, run.outpost_abort_at, run.anim, run.swing, run.last_order_t = 0, 0, nil, nil, nil, nil, nil
	run.spot, run.mv, run.stuck_dirs, run.ground, run.last_move, run.buff_check = nil, nil, nil, nil, nil, nil
	run.next_beat, run.next_ground, run.next_dodge_cast, run.next_pickup_scan, run.boss_walk_next = nil, nil, nil, nil, nil
	run.rush_commit_until, run.rush_blk_at, run.door_hyst, run.last_boss_pos, run.last_boss_seen, run.boss_killed_at = nil, nil, nil, nil, nil, nil
	run.next_gm_scan, run.gamemode, run.roshan_cache, run.hazard_hold, run.hazard_slide, run.chest_stick = nil, nil, nil, nil, nil, nil
	run.last_train, run.train_fails, run.train_blocked, run.walk, run.nav_stick, run.pickup_watch, run.boss_samples, run.boss_hopeless = nil, nil, {}, nil, nil, nil, nil, nil
	run.survive_boss, run.rope_skip_until, run.boss_block_until, run.no_shoot_until = nil, nil, nil, nil
	run.boss_appr, run.coffin_hp, run.coffin_tgt = nil, nil, nil
	run.cog_hit_next, run.cog_hit_log, run.cog_since, run.cog_pos, run.cog_release_until = nil, nil, nil, nil, nil
	run.crystal_click_t, run.crystal_yield_until, run.had_crystal_at = nil, nil, nil
	run.channel_wait, run.nav_far_log, run.skirt, run.exit_min_dist, run.finale_commit_until = nil, nil, nil, nil, nil
	run.route_grid, run.exit_blocked_goal, run.route_deadline = nil, nil, nil
	run.exit_push, run.exit_push_ban, run.combat_since = nil, nil, nil
	run.globe_was, run.globe_from, run.globe_at, run.j_exit_path = nil, nil, nil, nil
	run.final_transition, run.cog_chase, run.supernova, run.supernova_gate, run.crystal_wait, run.crystal_budget = nil, nil, nil, nil, nil, nil
	run.support_next, run.cm_cycle, run.lane_watch, run.exit_side, run.peel, run.revive_target = nil, nil, nil, nil, nil, nil
	run.shop_premature, run.shop_retry_used, run.chest_detour, run.chest_loot_until, side.uni_watch = nil, nil, nil, nil, nil
	ext.abyss_until, ext.abyss_probe, ext.kisses_stop_until, ext.kisses_next, ext.kisses_aim = nil, nil, nil, nil, nil
	shared.dodge_until, shared.kiting_until, shared.goal, shared.cog_until = 0, 0, nil, 0
	Config.WriteString("dc_shared", "shop_done", "")
	run.wall_cells, run.walls, run.path, run.progress, run.hold_override, run.goal_stuck, run.safe, run.hold = nil, nil, nil, nil, nil, nil, nil, nil
	run.exit_cache, run.exit_last, run.wall_reset_at, run.bad_targets, run.wd = nil, nil, nil, nil, nil
	run.plate_avoid, run.plate_entered_at, run.plate_overlap_since, run.plate_peer_t, run.plate_stop_at, run.skill_prize = nil, nil, nil, nil, nil, nil
	ext.last_ds_all, ext.cb_dodger_next, ext.sess_reconn_tries, ext._cam_next = 0, 0, 0, nil
	shared.in_airlock = nil
	if STATS and STATS.check_version then STATS.check_version(false) end
	shared.shop_entindex = nil
	side.reset_fx()
	spot.reset()
	sready.reset("")
	ext.release_dodge()
	ext.reset()
	ext.release_camera()
	fight.forget()
end

function selfplay.OnPreReload()
	pcall(ext.release_dodge)
	pcall(ext.chg_dodger, false)
	if shared.dbg_ring then shared.dbg_ring.flush_at = 0 pcall(log, "trace flush: reload") end
	ext.release_camera()
end

return selfplay
end)()}

