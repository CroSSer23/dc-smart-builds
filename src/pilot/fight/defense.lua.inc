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
	if fight.item_buff_active(target or hero, it) then return false end
	if target and target ~= hero then
		if has(beh, B_UNIT) then
			if not fight.cast_route_ok(tag, it, Entity.GetAbsOrigin(target)) then return false end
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
	if target and (pname:find("shallow_grave", 1, true) or pname:find("false_promise", 1, true)) and fight.save_protected(target) then return false end
	if (pname == "ursa_enrage" or pname == "ursa_enrage_dc")
		and (NPC.HasModifier(hero, "modifier_ursa_enrage") or NPC.HasModifier(hero, "modifier_ursa_enrage_dc")) then return false end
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
	if not fight.cast_route_ok(tag, ab, Entity.GetAbsOrigin(target)) then return false end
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
	local function unavailable(u)
		return NPC.HasState(u, INVULNERABLE) or NPC.HasState(u, OUT_OF_GAME) or NPC.HasState(u, UNTARGETABLE)
			or NPC.HasModifier(u, "modifier_eul_cyclone") or NPC.HasModifier(u, "modifier_wind_waker_cyclone")
			or NPC.HasModifier(u, "modifier_dark_carnival_mystery_box_in_box")
	end
	local wn, cy = rd.wind_next or 0, sh.ally_cyclone_until or 0
	if sh.in_airlock or sh.dc_dodger_pending or sh.dc_spotlight_active or t < (sh.cyclone_until or 0) or (t < cy and cy - t < 2)
		or not Entity.IsAlive(hero) then return false end
	if rd.wind_owner == hero and t >= (rd.wind_at or 0) and t < wn then return false end
	rd.wind_owner, rd.wind_at, rd.wind_next = hero, t, t + 0.12
	local item = NPC.GetItem(hero, "item_wind_waker", false)
	if not item then return false end
	local slotted = false
	for i = 0, 5 do
		if NPC.GetItemByIndex(hero, i) == item then slotted = true break end
	end
	if not slotted then return false end
	rd.wind_next = t + 0.03
	local ok, beh = rd.item_ready(hero, item, t, NPC.GetMana(hero))
	if not ok or not has(beh, B_UNIT) or NPC.IsStunned(hero) or NPC.HasState(hero, MUTED) or NPC.HasState(hero, HEXED)
		or unavailable(hero) or Entity.GetHealth(hero) < 0.35 * Entity.GetMaxHealth(hero) or fight.busy(hero) then return false end
	local targets = Ability.GetTargetTeam and Ability.GetTargetTeam(item) or 0
	if targets ~= 0 and not has(targets, 1) then return false end
	local range = Ability.GetCastRange(item) or 0
	if range <= 0 then return false end
	range = range + (NPC.GetCastRangeBonus(hero) or 0) - 12
	local H = __require("assets.dc_hazard")
	if not (H and H.query) then return false end
	local p, team = Entity.GetAbsOrigin(hero), Entity.GetTeamNum(hero)
	local cp = math.max(0, fight.cast_delay(item, 0) or 0)
	local window = __require("assets.dc_dodger").cyclone_window
	local lead = window and window(item, true) or math.max(0.12, math.min(0.35, cp + 0.12))
	local function wheel_q(x, y, unit, horizon, own)
		local running = NPC.IsRunning(unit) and not NPC.IsStunned(unit) and not NPC.HasState(unit, rd.ROOTED)
		local rot = running and Entity.GetRotation(unit)
		local f, ms = rot and rot:GetForward(), NPC.GetMoveSpeed(unit) or 0
		if f and ms > 0 then
			local eta, lane = H.wheel_impact(x, y, t, NPC.GetHullRadius(unit) or 24, f.x * ms, f.y * ms, horizon)
			if eta or not own then return eta, lane end
		end
		local q = H.query(x, y, t, function(hz, tti) return hz.wheel == true and hz.sh == "capsule" and tti <= horizon end, nil, unit, (NPC.GetHullRadius(unit) or 24) - (H.WHEEL_PAD or 0))
		if q.count > 0 and q.primary and q.primary.wheel then return q.min_tti, q.primary end
	end
	local own, _, _, watch = fight.box_eta(hero, t)
	if (own and own <= 1.1) or (not own and watch) then return false end
	if wheel_q(p.x, p.y, hero, 0.85, true) then return false end
	local best, score, hit, turn, why
	for _, a in ipairs(fight.heroes()) do
		if a ~= hero and Entity.IsAlive(a) and not Entity.IsDormant(a) and Entity.GetTeamNum(a) == team and not NPC.IsIllusion(a)
			and not unavailable(a) and not NPC.IsChannellingAbility(a) then
			local ap = Entity.GetAbsOrigin(a)
			local d = dist(p.x, p.y, ap.x, ap.y)
			if d <= range then
				local face = 0
				if NPC.GetTimeToFacePosition then
					local okf, ft = pcall(NPC.GetTimeToFacePosition, hero, ap)
					if okf and type(ft) == "number" then face = math.max(0, math.min(0.36, ft)) end
				elseif NPC.GetTimeToFace then
					face = math.max(0, math.min(0.36, NPC.GetTimeToFace(hero, a) or 0))
				end
				local eta, lane = wheel_q(ap.x, ap.y, a, lead + face)
				local stuck = NPC.IsStunned(a) or NPC.HasState(a, rd.ROOTED)
				local ms = stuck and 0 or (NPC.GetMoveSpeed(a) or 0)
				if eta and not (lane.ux and lane.uy and (stuck or math.abs((ap.x - lane.x) * lane.uy - (ap.y - lane.y) * lane.ux) + ms * eta
					< (lane.w or 70) + (NPC.GetHullRadius(a) or 24))) then eta = nil end
				local grab = fight.box_eta(a, t)
				if not grab or grab <= 0 or grab > lead + face + 0.15 then grab = nil end
				local when = eta or grab
				if when and when > face + cp and d + face * (NPC.IsRunning(a) and ms or 0) <= range then
					local hp = Entity.GetHealth(a) / math.max(1, Entity.GetMaxHealth(a))
					local value = (eta and 2 or 1) + (1 - hp) - when
					if not score or value > score then best, score, hit, turn, why = a, value, when, face, eta and "wheel" or "box" end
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
	log("reactive", "wind_ally", why, string.format("target=%d eta=%.3f", Entity.GetIndex(best), hit))
	return true
end

rd.box = {samples = {}}

function rd.box_final()
	local stage = rd.shared.run_stage
	return stage == "combat_15_cogliacci" or stage == "combat_16_cogliacci_transformed"
end

function rd.box_airborne(hero)
	if NPC.HasModifier(hero, "modifier_eul_cyclone") or NPC.HasModifier(hero, "modifier_wind_waker_cyclone") then return true end
	if NPC.IsStunned(hero) or NPC.HasState(hero, INVULNERABLE) then
		for _, mod in ipairs(NPC.GetModifiers(hero) or {}) do
			if (Modifier.GetName(mod) or ""):find("cyclone", 1, true) then return true end
		end
	end
	return false
end

function rd.box_lead()
	local lag = 0
	if NetChannel and NetChannel.GetAvgLatency then
		for i = 0, 1 do
			local ok, n = pcall(NetChannel.GetAvgLatency, i)
			if ok and type(n) == "number" and n > 0 then lag = lag + n end
		end
	end
	return 0.43 + math.min(lag, 0.22)
end

function fight.box_eta(unit, t)
	if not rd.box_final() or not unit or not Entity.IsAlive(unit) then return end
	local stage, id = rd.shared.run_stage, Entity.GetIndex(unit)
	local s = rd.box.samples[id]
	if not s or s.unit ~= unit or s.stage ~= stage or t < s.t then
		s = {unit = unit, tracks = {}, stage = stage}
		rd.box.samples[id] = s
	elseif t - s.t < 0.03 then return s.eta, s.box, s.d, s.threat end
	local h, team = Entity.GetAbsOrigin(unit), Entity.GetTeamNum(unit)
	local tracks, eta, box, dist_b, threat = s.tracks, nil, nil, nil, false
	for key, w in pairs(tracks) do
		if t - w.seen > 4 then tracks[key] = nil end
	end
	for _, u in ipairs(NPCs.InRadius(h, 1050, team, Enum.TeamType.TEAM_ENEMY) or {}) do
		if Entity.IsAlive(u) and not Entity.IsDormant(u) and NPC.GetUnitName(u) == "npc_dota_cogliacci_summon_box" then
			local key = Entity.GetIndex(u)
			if NPC.HasModifier(u, "modifier_dark_carnival_cogliacci_respawn_box") then
				tracks[key] = nil
			else
				local p = Entity.GetAbsOrigin(u)
				local d = (p - h):Length2D()
				local w = tracks[key]
				if not w or w.npc ~= u then
					w = {npc = u, start = t, x = p.x, y = p.y, d = d, at = t, speed = 0, closing = 0}
					tracks[key] = w
				end
				w.seen = t
				local dt = t - w.at
				if dt >= 0.035 then
					local dx, dy = p.x - w.x, p.y - w.y
					w.speed = math.sqrt(dx * dx + dy * dy) / dt
					w.closing = (dx * (h.x - p.x) + dy * (h.y - p.y)) / math.max(1, d * dt)
					w.relative, w.d = (w.d - d) / dt, d
					w.x, w.y, w.at = p.x, p.y, t
				end
				if d <= 125 then w.hit = w.hit or t end
				if (not w.hit or t - w.hit <= 0.55) and t - w.start < 3.6 and (t - w.start < 1.28 or w.speed > 60)
					and (d <= 215 or w.closing >= -60) then
					local mine = true
					for _, ally in ipairs(Heroes.InRadius(p, d, team, Enum.TeamType.TEAM_FRIEND, true, true) or {}) do
						if ally ~= unit and Entity.IsAlive(ally) and not NPC.IsIllusion(ally)
							and (Entity.GetAbsOrigin(ally) - p):Length2D() + 40 < d then mine = false break end
					end
					if mine then
						threat = true
						local rate = w.relative or 0
						local close = d <= 215 and not w.relative
						if (close or (w.closing > 80 and w.closing > w.speed * 0.68 and rate > 40)) and (not w.hit or t - w.hit <= 0.10) then
							local left = close and 0 or math.max(0, d - 100) / rate
							if not eta or left < eta then eta, box, dist_b = left, u, d end
						end
					end
				end
			end
		end
	end
	s.t, s.eta, s.box, s.d, s.threat = t, eta, box, dist_b, threat
	return eta, box, dist_b, threat
end

function fight.box_clear()
	local sh = rd.shared
	if rd.box.pending and sh.cyclone_until == rd.box.pending then sh.cyclone_until = nil end
	rd.box = {samples = {}}
end

function fight.box_self_save(hero, t, allowed, tag, push)
	local b, sh, final = rd.box, rd.shared, rd.box_final()
	if final and hero == b.hero and t >= b.at and t < (b.none_until or 0) and not rd.box_airborne(hero) then return false end
	if not final or not allowed or not hero or not Entity.IsAlive(hero) then
		if b.hero then fight.box_clear() end
		return false
	end
	if hero ~= b.hero or t < (b.at or -1) then
		fight.box_clear()
		b = rd.box
	end
	b.hero, b.at = hero, t
	if rd.box_airborne(hero) then
		if b.pending then log("box", "cyclone confirmed") end
		b.pending, b.failed = nil, nil
		return true
	end
	if b.pending then
		if t < b.pending then return true end
		log("box", "cyclone not confirmed")
		b.pending, b.failed = nil, t + 0.9
		return false
	end
	local restricted = Enum.ModifierState.MODIFIER_STATE_COMMAND_RESTRICTED
	if t < (b.failed or 0) or t < (sh.cyclone_until or 0) or t < (sh.ally_cyclone_until or 0)
		or NPC.IsStunned(hero) or NPC.IsChannellingAbility(hero) or NPC.HasModifier(hero, "modifier_dark_carnival_mystery_box_in_box")
		or NPC.HasState(hero, MUTED) or NPC.HasState(hero, HEXED) or NPC.HasState(hero, INVULNERABLE) or NPC.HasState(hero, OUT_OF_GAME)
		or (restricted and NPC.HasState(hero, restricted)) then return false end
	local item, beh, found
	for slot = 0, 5 do
		local it = NPC.GetItemByIndex(hero, slot)
		local name = it and Ability.GetName(it)
		if name == "item_cyclone" or name == "item_wind_waker" then
			found = true
			local ok, bh = rd.item_ready(hero, it, t, NPC.GetMana(hero))
			if ok and (name == "item_cyclone" or not item) then item, beh = it, bh end
		end
	end
	if not found then b.none_until = t + 0.18 end
	if not item then return false end
	local eta, box, d, threat = fight.box_eta(hero, t)
	if not threat or not eta or eta > rd.box_lead() then return false end
	if not rd.cast_item(hero, item, beh, hero, tag, push) then
		b.failed = t + 0.9
		return false
	end
	b.pending = t + 0.15
	sh.cyclone_until = b.pending
	log("box", Ability.GetName(item), string.format("box=%d d=%.0f eta=%.2f", Entity.GetIndex(box), d, eta))
	return true
end

