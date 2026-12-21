function rd.find_spell(spells, kw)
	for i = 1, #spells do
		local e = spells[i]
		if e.name:find(kw, 1, true) then
			local ab = e.ab
			if ab and Entities.Contains(ab) and fight.is_ab(ab) and (not rd.allow_spell or rd.allow_spell(ab)) then
				return ab, e.name
			end
		end
	end
	return nil, nil
end

function rd.item_ready(hero, it, t, mana, min_charges)
	if not it or not Entities.Contains(it) then return false end
	local ok_e = fight.is_ab(it)
	if not ok_e then return false end
	local idx = Entity.GetIndex(it)
	local last = sent[idx]
	if last then
		local dt = t - last
		if dt < 0 then sent[idx] = nil elseif dt < 0.35 then return false end
	end
	local active, beh = item_is_active(it)
	if not active then return false end
	if not Ability.IsCastable(it, mana) then return false end
	if min_charges and item_charges(it) < min_charges then return false end
	return true, beh
end

function rd.cast_item(hero, it, beh, target, tag, push)
	if target and target ~= hero then
		if has(beh, B_UNIT) then
			if Ability.CastTarget(it, target, false, push, true, tag) == false then return false end
			mark(it)
			return true
		end
		return false
	end
	if has(beh, B_NO_TARGET) then
		if Ability.CastNoTarget(it, false, push, true, tag) == false then return false end
		mark(it)
		return true
	elseif has(beh, B_UNIT) then
		if Ability.CastTarget(it, hero, false, push, true, tag) == false then return false end
		mark(it)
		return true
	elseif has(beh, B_POINT) then
		if Ability.CastPosition(it, Entity.GetAbsOrigin(hero), false, push, true, tag) == false then return false end
		mark(it)
		return true
	end
	return false
end

function fight.reactive_cast_until(hero, t)
	if rd.cast_hero == hero and rd.cast_at and t >= rd.cast_at and t < rd.cast_until then return rd.cast_until end
	return 0
end

function rd.save_sent(hero, ab)
	mark(ab)
	local cp = fight.cast_delay(ab, 0)
	if cp > 0.03 then
		local t = GameRules.GetGameTime()
		rd.cast_hero, rd.cast_at, rd.cast_until = hero, t, t + cp
	end
end

function rd.cast_spell_on(hero, ab, target, max_dist, cur_dist, tag, push, dispel)
	if not ready(hero, ab) or fight.nether_ward(hero, nil, ab) then return false end
	local pname = Ability.GetName(ab)
	if (pname == "legion_commander_press_the_attack_dc" or pname == "legion_commander_press_the_attack") and fight.press_target then
		local cc = fight.press_target(ab, target)
		if not cc or (dispel and cc == 0) or (target ~= hero and fight.is_double(target)) then return false end
	end
	local beh = Ability.GetBehavior(ab, false) or Ability.GetBehavior(ab) or 0
	if has(beh, B_TOGGLE) then return false end
	local at_unit = has(beh, B_UNIT)
	if has(beh, B_NO_TARGET) and not at_unit then
		if max_dist and cur_dist and cur_dist > max_dist then return false end
		if Ability.CastNoTarget(ab, false, push, true, tag) == false then return false end
		rd.save_sent(hero, ab)
		return true
	end
	if not at_unit and not has(beh, B_POINT) then return false end
	local base_rng = Ability.GetCastRange(ab) or 0
	local rng = base_rng > 0 and (base_rng + (NPC.GetCastRangeBonus(hero) or 0)) or 0
	if target ~= hero and rng > 0 and cur_dist and cur_dist > rng then return false end
	local issued
	if at_unit then
		issued = Ability.CastTarget(ab, target, false, push, true, tag)
	else
		issued = Ability.CastPosition(ab, Entity.GetAbsOrigin(target), false, push, true, tag)
	end
	if issued == false then return false end
	rd.save_sent(hero, ab)
	return true
end

function rd.try_item_self(hero, inv, name, t, mana, tag, push, reason, min_charges)
	local it = inv[name]
	if not it or not Entities.Contains(it) then return false end
	local ok, beh = rd.item_ready(hero, it, t, mana, min_charges)
	if not ok then return false end
	if rd.cast_item(hero, it, beh, hero, tag, push) then
		log("reactive", reason, name)
		if rd.shared and rd.shared.think_log then
			rd.shared.think_log("SAVE", "self:" .. name, string.format("60Hz Сейв %s | %s", name:gsub("^item_", ""), tostring(reason)), 1.0)
		end
		return true
	end
	return false
end

function rd.try_item_ally(hero, inv, name, ally, t, mana, tag, push, reason)
	local it = inv[name]
	if not it or not Entities.Contains(it) then return false end
	local ok, beh = rd.item_ready(hero, it, t, mana)
	if not ok or not has(beh, B_UNIT) then return false end
	local base_rng = Ability.GetCastRange(it) or 0
	local rng = base_rng > 0 and (base_rng + (NPC.GetCastRangeBonus(hero) or 0)) or 0
	if rng > 0 and ally.d > rng then return false end
	if rd.cast_item(hero, it, beh, ally.npc, tag, push) then
		log("reactive", reason, name, string.format("ally_hp=%.2f", ally.hp))
		if rd.shared and rd.shared.think_log then
			rd.shared.think_log("SAVE", "ally:" .. name, string.format("60Hz Сейв союзника (hp=%d%%) -> %s", math.floor(ally.hp * 100), name:gsub("^item_", "")), 1.0)
		end
		return true
	end
	return false
end

function fight.wind_ally(hero, t, tag, push)
	local sh = rd.shared
	local wn, cy = rd.wind_next or 0, sh.ally_cyclone_until or 0
	if sh.in_airlock or sh.dc_spotlight_active or t < (sh.cyclone_until or 0) or (t < wn and wn - t < 1) or (t < cy and cy - t < 2) then return false end
	rd.wind_next = t + 0.12
	local item = NPC.GetItem(hero, "item_wind_waker", false)
	if not item then return false end
	local slotted = false
	for i = 0, 5 do
		if NPC.GetItemByIndex(hero, i) == item then slotted = true break end
	end
	if not slotted then return false end
	local ok, beh = rd.item_ready(hero, item, t, NPC.GetMana(hero))
	if not ok or not has(beh, B_UNIT) or NPC.IsStunned(hero) or NPC.HasState(hero, MUTED) or NPC.HasState(hero, HEXED)
		or Entity.GetHealth(hero) < 0.35 * Entity.GetMaxHealth(hero) or fight.busy(hero) then return false end
	local range = Ability.GetCastRange(item) or 0
	if range <= 0 then return false end
	range = range + (NPC.GetCastRangeBonus(hero) or 0) - 12
	local H = __require("assets.dc_hazard")
	if not (H and H.query) then return false end
	local p, team = Entity.GetAbsOrigin(hero), Entity.GetTeamNum(hero)
	local cp = math.max(0, fight.cast_delay(item, 0) or 0)
	local lead = math.max(0.12, math.min(0.35, cp + 0.12))
	local function wheel_q(x, y, unit, horizon)
		local q = H.query(x, y, t, function(hz, tti) return hz.wheel == true and hz.sh == "capsule" and tti <= horizon end, nil, unit, NPC.GetHullRadius(unit) or 24)
		if q.count > 0 and q.primary and q.primary.wheel then return q.min_tti, q.primary end
	end
	if wheel_q(p.x, p.y, hero, 0.85) then return false end
	local best, score, hit, turn
	for _, a in ipairs(fight.heroes()) do
		if a ~= hero and Entity.IsAlive(a) and not Entity.IsDormant(a) and Entity.GetTeamNum(a) == team and not NPC.IsIllusion(a)
			and not NPC.HasState(a, INVULNERABLE) and not NPC.HasState(a, OUT_OF_GAME) and not NPC.IsChannellingAbility(a)
			and not NPC.HasModifier(a, "modifier_eul_cyclone") and not NPC.HasModifier(a, "modifier_wind_waker_cyclone")
			and not NPC.HasModifier(a, "modifier_dark_carnival_mystery_box_in_box") then
			local ap = Entity.GetAbsOrigin(a)
			local d = dist(p.x, p.y, ap.x, ap.y)
			if d <= range then
				local face = 0
				if NPC.GetTimeToFacePosition then
					local okf, ft = pcall(NPC.GetTimeToFacePosition, hero, ap)
					if okf and type(ft) == "number" then face = math.max(0, math.min(0.36, ft)) end
				end
				local eta, lane = wheel_q(ap.x, ap.y, a, lead + face)
				if eta and lane.ux and lane.uy then
					local stuck = NPC.IsStunned(a) or NPC.HasState(a, rd.ROOTED)
					local ms = stuck and 0 or (NPC.GetMoveSpeed(a) or 0)
					local lateral = math.abs((ap.x - lane.x) * lane.uy - (ap.y - lane.y) * lane.ux)
					local hull = NPC.GetHullRadius(a) or 24
					if (stuck or lateral + ms * eta < (lane.w or 70) + hull) and eta > face + cp
						and d + face * (NPC.IsRunning(a) and ms or 0) <= range then
						local hp = Entity.GetHealth(a) / math.max(1, Entity.GetMaxHealth(a))
						local value = 2 + (1 - hp) - eta
						if not score or value > score then best, score, hit, turn = a, value, eta, face end
					end
				end
			end
		end
	end
	if not best then return false end
	if not rd.cast_item(hero, item, beh, best, tag, push) then
		rd.wind_next = t + 0.09
		return false
	end
	sh.ally_cyclone_until = t + turn + math.max(0.15, lead)
	log("reactive", "wind_ally", "wheel", string.format("target=%d eta=%.3f", Entity.GetIndex(best), hit))
	return true
end

