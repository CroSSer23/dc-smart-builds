function plates.blink_safe(dest, t)
	if shared.dc_dodger_pending or shared.dc_spotlight_active or t < (run.hazard_hold or 0) then return false end
	if not plates.grid_ok(dest.x, dest.y, dest.z) or (shared.blocked_at and shared.blocked_at(dest.x, dest.y, t)) then return false end
	if shared.hazard_off then return true end
	local hz = __require("assets.dc_hazard")
	local function imminent(h, time)
		return h.sh ~= "tracking" and time <= 0.60
	end
	for _, dt in ipairs({0.12, 0.22}) do
		local q = hz.query(dest.x, dest.y, t + dt, imminent, 36)
		if q.outside_safe or q.danger > 0 then return false end
	end
	return true
end

function plates.door_boost(hero, pos, goal, dist, t)
	if not (hero and Entity.IsAlive(hero) and not NPC.IsStunned(hero)) or shared.dc_dodger_pending
		or shared.dc_spotlight_active or t < (shared.dodge_until or 0) then return false end
	local through_pt = plates.door_through_pt(hero, goal, run.exit_route and run.exit_route.step or 0)
	local is_stalled = stalled(pos, goal, 1.2)
	local mana = NPC.GetMana(hero) or 0
	local cb = ext.enabled()
	if ui.items:Get() and not NPC.HasState(hero, Enum.ModifierState.MODIFIER_STATE_MUTED) then
		if dist >= 320 and through_pt and (through_pt - pos):Length2D() <= 1150 then
			for _, nm in ipairs({"item_blink", "item_overwhelming_blink", "item_swift_blink", "item_arcane_blink"}) do
				local ab = NPC.GetItem(hero, nm, true)
				if ab and Ability.IsCastable(ab, mana) and (Ability.GetCooldown(ab) or 0) <= 0.05
					and spot.landing_safe(hero, through_pt.x, through_pt.y, 0.12, false, true)
					and Ability.CastPosition(ab, through_pt, false, cb, true, TAG) ~= false then
					fight.note_blink(hero, through_pt.x, through_pt.y)
					log("door mobility", nm)
					return true
				end
			end
		end
		if dist > 120 or is_stalled then
			if dist >= 280 and (is_stalled or dist >= 500) then
				local fb = NPC.GetItem(hero, "item_dc_force_boots", true) or NPC.GetItem(hero, "item_force_boots", true)
				if fb and Ability.IsCastable(fb, mana) then
					local ok_r, rot = pcall(Entity.GetRotation, hero)
					local fwd = ok_r and rot and rot.GetForward and rot:GetForward() or nil
					if fwd and through_pt then
						local dx, dy = through_pt.x - pos.x, through_pt.y - pos.y
						local dl = math.max(1, math.sqrt(dx * dx + dy * dy))
						local fl = math.max(0.001, math.sqrt(fwd.x * fwd.x + fwd.y * fwd.y))
						local dc = Ability.GetName(fb) == "item_dc_force_boots"
						local lvl = math.max(1, Ability.GetLevel(fb) or 1)
						local len = Ability.GetLevelSpecialValueFor(fb, "push_length", lvl) or 0
						if len <= 0 then len = Ability.GetLevelSpecialValueFor(fb, "push_distance", lvl) or 0 end
						local duration = Ability.GetLevelSpecialValueFor(fb, "push_duration", lvl) or 0
						if len <= 0 then len = dc and 750 or 600 end
						if duration <= 0 then duration = dc and 0.50 or 0.40 end
						if (dx * fwd.x + dy * fwd.y) / (dl * fl) >= 0.82
							and spot.landing_safe(hero, pos.x + fwd.x * len / fl, pos.y + fwd.y * len / fl, duration) then
							local flags = Ability.GetBehavior(fb, false) or 0
							local sent
							if flags % 16 >= 8 then
								sent = Ability.CastTarget(fb, hero, false, cb, true, TAG) ~= false
							elseif flags % 8 >= 4 then
								sent = Ability.CastNoTarget(fb, false, cb, true, TAG) ~= false
							end
							if sent then
								log("door mobility", Ability.GetName(fb), is_stalled and "stalled" or string.format("d=%.0f", dist))
								return true
							end
						end
					end
				end
			end
			for _, nm in ipairs({"item_phase_boots", "item_dc_boots_of_bearing", "item_boots_of_bearing", "item_ancient_janggo", "item_dc_mistwoods_striders", "item_spider_legs"}) do
				local sb = NPC.GetItem(hero, nm, true)
				if sb and not Ability.IsPassive(sb) and Ability.IsCastable(sb, mana) and not fight.item_buff_active(hero, sb) then
					if Ability.CastNoTarget(sb, false, cb, true, TAG) ~= false then return false end
				end
			end
			if fight.shukuchi(hero, TAG, cb) then return false end
		end
	end
	if ui.fight:Get() and not NPC.HasState(hero, Enum.ModifierState.MODIFIER_STATE_SILENCED) and (dist > 200 or is_stalled) then
		for _, nm in ipairs({"windrunner_windrun_dc", "windrunner_windrun", "hoodwink_scurry", "spirit_breaker_bulldoze", "dark_seer_surge_dc", "dark_seer_surge"}) do
			local ab = NPC.GetAbility(hero, nm)
			if nm == "hoodwink_scurry" and NPC.HasModifier(hero, "modifier_hoodwink_scurry_active") then ab = nil end
			if ab and (Ability.GetLevel(ab) or 0) > 0 and not Ability.IsHidden(ab) and spell_user_enabled(ab)
				and Ability.IsCastable(ab, mana) and not fight.nether_ward(hero, hero, ab) then
				if nm:find("surge", 1, true) then Ability.CastTarget(ab, hero, false, cb, true, TAG)
				else Ability.CastNoTarget(ab, false, cb, true, TAG) end
				break
			end
		end
	end
	return false
end

function plates.exit_farm(hero, route, roshan, rpos, t, left)
	if route.farm_done or not (ui.exit_farm:Get() and ui.fight:Get() and roshan and rpos) or fight.brawl
		or route.phase == "inside" or (route.depth or -1000) >= -40 or run.in_vestibule or run.in_airlock
		or run.minigame or run.objectives.GetBackstage == true or run.objectives.StandOnPressurePlate == false
		or shared.dc_dodger_pending or shared.dc_spotlight_active or spot.active or t < (shared.dodge_until or 0)
		or NPC.IsStunned(hero) or NPC.IsChannellingAbility(hero) or fight.largo_active(hero)
		or fight.kk_ship_pending(hero, TAG) or hp_frac(hero) < 0.75
		or NPC.GetMana(hero) < 0.35 * NPC.GetMaxMana(hero) then return false end
	local pos, gate = Entity.GetAbsOrigin(hero), route.goal
	local distance = (gate - pos):Length2D()
	local gap = math.min((pos - rpos):Length2D(), (gate - rpos):Length2D())
	local speed = NPC.GetMoveSpeed(hero)
	if speed <= 0 or distance > 700 or gap < 1900 or (route.farm_hp and hp_frac(hero) < route.farm_hp - 0.09)
		or not clear_line(pos, gate) or spot.point_hazard(pos.x, pos.y, t) >= 0.5
		or spot.point_hazard(gate.x, gate.y, t) >= 0.5
		or spot.point_hazard((gate.x + pos.x) / 2, (gate.y + pos.y) / 2, t) >= 0.5 then return false end
	local range = (NPC.GetAttackRange(hero) or 150) + (NPC.GetAttackRangeBonus(hero) or 0)
	local point = attack_point(hero)
	local nearby, close, best, score = 0, 0
	for _, u in ipairs(fight.enemies(hero, pos, math.max(800, range))) do
		local d = fight.dist(pos.x, pos.y, u.x, u.y)
		if u.npc ~= roshan and (u.big or u.hero or u.prio_destroy or fight.elite(u)) then return false end
		if d < 550 then nearby = nearby + 1 end
		if d < 260 then close = close + 1 end
		if close >= 3 or nearby >= 6 then return false end
		if u.npc and u.npc ~= roshan and u.visible ~= false and not u.decoy and not u.attack_only
			and u.hp > 0 and d <= range - 8 and Entity.IsAlive(u.npc) and not Entity.IsDormant(u.npc) and clear_line(pos, Vector(u.x, u.y, u.z or pos.z)) then
			local cost = (u.name == "npc_dota_creature_bonus_chicken" and ui.chicken:Get() and not u.decoy) and -1 or u.hp + 0.15 * d
			if not score or cost < score then best, score = u.npc, cost end
		end
	end
	if not best then return false end
	local approach = math.max(450, NPC.GetMoveSpeed(roshan) or 0)
	if route.gap_at and t > route.gap_at and t - route.gap_at < 0.7 then
		approach = math.max(approach, (route.gap - gap) / (t - route.gap_at))
	end
	route.gap_at, route.gap = t, gap
	local need = (distance + 260) / speed + point + face_time(hero, best) + 0.85 + 1.25 * (shared.memory_level and shared.memory_level("exit") or 0)
	if (left and left > 0 and left <= need + 1) or gap < 900 + need * approach then return false end
	local anim, sw = run.anim, run.swing
	local swinging = anim and t < anim.t + anim.point + 0.03
	if not swinging and type(ZHelpers) == "table" and type(ZHelpers.get_attack_phase_left_time) == "function" then
		local ok_zh, zl = pcall(ZHelpers.get_attack_phase_left_time, hero)
		swinging = ok_zh and type(zl) == "number" and zl > 0 and zl < 1.5
	end
	local ready = not anim or t >= anim.t + attack_interval(hero) - 0.05
	if sw then
		local st, held = sw.target, false
		if (not anim or anim.t < sw.t) and t < (sw.release or 0) and (t < (sw.ack or (sw.release or 0) - point) or NPC.IsAttacking(hero))
			and st and Entity.IsEntity(st) and Entity.IsAlive(st) and not Entity.IsDormant(st) then
			local sp = Entity.GetAbsOrigin(st)
			held = sp ~= nil and fight.dist(pos.x, pos.y, sp.x, sp.y) <= range + (NPC.GetHullRadius(st) or 24) + 95
		end
		if held then swinging, ready = true, false else run.swing = nil end
	end
	if not swinging and ready then
		local issued, _, redirected = order(ORDER.DOTA_UNIT_ORDER_ATTACK_TARGET, best)
		if not issued then run.swing = nil return false end
		if redirected then
			run.swing = nil
			route.farm_done = true
			return true
		end
		local ack = t + face_time(hero, best) + 0.18
		run.swing = {target = best, t = t, in_range = true, ack = ack, release = ack + point}
		run.last_shot, run.last_move = t, nil
		ext.swing_note(hero, best, t)
	elseif not swinging and NPC.IsRunning(hero) then
		return false
	end
	if not route.farm_at then
		route.farm_at, route.farm_hp = t, hp_frac(hero)
		log("exit farm", string.format("gate=%.0f roshan=%.0f need=%.1f", distance, gap, need))
	end
	route.progress = t
	run.exit_push, run.mv, run.spot, shared.goal = nil, nil, nil, nil
	set_task("fight", "exit farm")
	return true
end

function plates.escort_live(hero)
	if carrying_crystal(hero) then return true end
	local v = run.escort_vip
	if not v or not Entities.Contains(v) or not Entity.IsAlive(v) then return false end
	if now() - (run.escort_since or 0) >= 90 then return false end
	return (Entity.GetAbsOrigin(v) - Entity.GetAbsOrigin(hero)):Length2D() <= 900
end

