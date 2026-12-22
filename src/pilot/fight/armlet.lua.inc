function rd.toggle(ability, t, push, tag)
	local last = sent[Entity.GetIndex(ability)]
	if last and t >= last and t - last < 0.5 or Ability.Toggle(ability, false, push, true, tag) == false then return false end
	mark(ability)
	return true
end

function rd.armlet_toggle(arm, t, push, tag)
	if Ability.Toggle(arm, false, push, true, tag) == false then return false end
	mark(arm)
	rd.armlet_toggle_t = t
	return true
end

function rd.restore(hero, t, push, tag)
	local p = rd.rearm
	if not p then return false end
	if p.hero ~= hero or t < p.start or t - p.start > 1 or rd.ext_armlet_active(p.name, t) or NPC.GetItem(hero, p.name, true) ~= p.item then
		rd.rearm = nil
		return false
	end
	if t < p.due then return false end
	if Ability.GetToggleState(p.item) then
		if p.sent or t - p.start > 0.22 then rd.rearm = nil end
		return false
	end
	if NPC.IsStunned(hero) or NPC.HasState(hero, MUTED) or NPC.HasState(hero, HEXED)
		or (Ability.GetCooldown(p.item) or 0) > 0 then return false end
	if rd.armlet_toggle(p.item, t, push, tag) then
		p.sent, p.due = true, t + 0.12
		return true
	end
	p.due = t + 0.05
	return false
end

function rd.armlet(hero, arm, t, hp, near, melee, burst, invuln, nunits, push, tag)
	local name = Ability.GetName(arm) or ""
	if rd.rearm or invuln or rd.ext_armlet_active(name, t) or t - rd.armlet_toggle_t < 0.6 or (Ability.GetCooldown(arm) or 0) > 0 then return false end
	local on = Ability.GetToggleState(arm)
	if __hero_channel_like(hero) then return false end
	if not on then
		if near > 0 and (hp < 0.30 or melee > 0 or name == "item_berserkers_sabatons")
			and Ability.IsCastable(arm, NPC.GetMana(hero)) then return rd.armlet_toggle(arm, t, push, tag) end
		return false
	end
	local sh = rd.shared
	local pos = Entity.GetAbsOrigin(hero)
	local unsafe = sh and (sh.dc_dodger_pending or (sh.dodge_until or 0) > t
		or (sh.danger_at and (sh.danger_at(pos.x, pos.y) or 0) > 0))
	local drain = special(arm, {"unholy_health_drain_per_second"})
	if unsafe or burst * Entity.GetMaxHealth(hero) > math.max(45, drain) * rd.WINDOW + 3 or melee > 1 then return false end
	if near == 0 then
		if nunits == 0 and hp < 0.92 then return rd.armlet_toggle(arm, t, push, tag) end
		return false
	end
	local str = special(arm, {"unholy_bonus_strength"})
	if str <= 0 then str = name == "item_armlet" and 25 or 30 end
	if hp > 0.32 or Entity.GetHealth(hero) > str * 22 * 0.88 or t < (rd.next_cycle or 0) then return false end
	local cd = special(arm, {"toggle_cooldown"})
	if cd > 0.12 then return false end
	if rd.armlet_toggle(arm, t, push, tag) then
		rd.rearm = {hero = hero, item = arm, name = name, start = t, due = t + math.max(cd, 0.04)}
		rd.next_cycle = t + 1.4
		log("reactive", "armlet_cycle", name, string.format("hp=%.2f", hp))
		return true
	end
	return false
end

function rd.guard_covered(a, it, kind)
	if kind == "attack" then
		return NPC.HasModifier(a, "modifier_item_crimson_guard_extra") or NPC.HasModifier(a, "modifier_item_dc_vermillion_robe_active")
			or NPC.HasModifier(a, "modifier_item_dc_vermillion_robe_extra")
	elseif kind == "pure" then
		return NPC.HasModifier(a, "modifier_item_dc_arcanists_armor_barrier")
	end
	return fight.item_buff_active(a, it)
end

function rd.guard_target(a, team)
	return Entity.IsEntity(a) and Entity.IsAlive(a) and not Entity.IsDormant(a) and Entity.GetTeamNum(a) == team and not NPC.IsIllusion(a)
		and not NPC.HasState(a, INVULNERABLE) and not NPC.HasState(a, OUT_OF_GAME)
		and not NPC.HasModifier(a, "modifier_dark_carnival_mystery_box_in_box")
end

function rd.guard_reserved(kind, t)
	local prev = rd.guard_last[kind]
	if not prev then return false end
	local dt = t - prev.at
	if dt < 0 or dt >= prev.duration then
		rd.guard_last[kind] = nil
		return false
	end
	if not prev.spent and Entity.IsEntity(prev.item) then
		prev.spent = (Ability.GetCooldown(prev.item) or 0) > prev.cd + 0.05 or receipt_charges(prev.item) < prev.charges
	end
	return prev.spent or dt < 0.7
end

function rd.magic_area(h, eta)
	return h.dt == "magic" and not (h.precaution or h.predicted) and eta <= 0.55
		and (h.whip or h.burn or h.bounce or h.ability_name == "dark_carnival_cogliacci_bounce_attack")
end

function rd.guard_score(hero, item, spec, t, units)
	local kind = spec.guard
	local attacks = kind == "attack"
	local r = special(item, {attacks and "bonus_aoe_radius" or "barrier_radius"})
	if r <= 0 then r = 1200 end
	local pos, team = Entity.GetAbsOrigin(hero), Entity.GetTeamNum(hero)
	local score, why = 0, nil
	local function offer(points, reason)
		if points > score then score, why = points, reason end
	end
	local H = not attacks and __require("assets.dc_hazard")
	if H and #H.active_list() == 0 and (kind ~= "magic" or #H.safe_zones() == 0) then return 0 end
	if attacks and #units == 0 then return 0 end
	local area = false
	if kind == "magic" then
		for _, h in ipairs(H.active_list()) do
			if rd.magic_area(h, 0) then area = true break end
		end
	end
	local static = rd.shared.static_hits
	local function consider(a)
		if not rd.guard_target(a, team) then return end
		local p = Entity.GetAbsOrigin(a)
		if (p.x - pos.x) ^ 2 + (p.y - pos.y) ^ 2 > r * r or rd.guard_covered(a, item, kind) then return end
		local hp = Entity.GetHealth(a) / math.max(1, Entity.GetMaxHealth(a))
		local extra = (1 - hp) * 3
		local hull = NPC.GetHullRadius(a) or 24
		if not attacks then
			if kind == "magic" and NPC.HasState(a, MAGIC_IMMUNE) then return end
			if #H.active_list() > 0 then
				for _, hit in ipairs(H.imminent_hits(a, p.x, p.y, t, hull) or {}) do
					local h = hit.h
					if h.dt == kind and ((hit.damage or 0) >= 100 or h.hp_pct or hp < 0.5 or h.cc) then
						offer(12 + extra - hit.tti, kind .. (a == hero and "_self" or "_ally"))
						break
					end
				end
				if kind == "pure" and H.wheel_impact(p.x, p.y, t, hull, 0, 0, 0.55) then
					offer(12 + extra, "wheel")
				elseif area and H.query(p.x, p.y, t, rd.magic_area, 0, a, hull).count > 0 then
					offer(11 + extra, "magic_area")
				end
			end
			if kind == "magic" and #H.safe_zones() > 0 then
				local outside = true
				for _, z in ipairs(H.safe_zones()) do
					if not z.x or not z.y or (p.x - z.x) ^ 2 + (p.y - z.y) ^ 2 <= (z.r or 305) ^ 2 then outside = false break end
				end
				if outside then offer(11 + extra, "spotlight") end
			end
			return
		end
		local swings, closing, big = 0, 0, false
		for _, u in ipairs(units) do
			local e = u.npc
			if e and u.visible ~= false and not (u.attack_only or u.prio_destroy or u.decoy) then
				local dx, dy = p.x - u.x, p.y - u.y
				local reach = math.min(1200, u.reach or NPC.GetAttackRange(e) or 0) + (u.hull or 24) + hull + 36
				local d2 = dx * dx + dy * dy
				if d2 <= reach * reach and not NPC.IsStunned(e) and not NPC.HasState(e, rd.DISARMED) then
					local d = math.sqrt(d2)
					local hit = static and static[Entity.GetIndex(e)]
					local swing = false
					if hit and hit.source == e and t >= hit.at and t - hit.at < 0.65 then
						swing = hit.unit == a
					elseif NPC.IsAttacking(e) then
						local rot = Entity.GetRotation(e)
						local f = rot and rot:GetForward()
						swing = not f or d < 5 or dx * f.x + dy * f.y >= 0.76 * d
					elseif (u.vx or 0) * dx + (u.vy or 0) * dy > 65 * d then
						closing = closing + 1
					end
					if swing then
						swings = swings + 1
						big = big or u.big or u.elite or (NPC.GetMinDamage(e) or 0) >= Entity.GetMaxHealth(a) * 0.08
					end
				end
			end
		end
		if (swings > 0 and (big or swings + closing >= 2 or hp < 0.75)) or closing >= 3 then
			offer(7 + extra + math.min(2, swings), a == hero and "attacks_self" or "attacks_ally")
		end
	end
	consider(hero)
	for _, a in ipairs(fight.heroes()) do
		if a ~= hero then consider(a) end
	end
	if spec.flame and not rd.guard_covered(hero, item, kind) then
		local count = 0
		for _, u in ipairs(units) do
			if u.visible ~= false and not (u.attack_only or u.prio_destroy or u.decoy or u.immune)
				and (u.x - pos.x) ^ 2 + (u.y - pos.y) ^ 2 <= r * r and not fight.transforming(u.npc, u.name, u.hp) then
				count = count + 1
				if u.big and fight.boss_available(u) then offer(5, "flame_boss") end
			end
		end
		if count >= 3 then offer(4, "flame_pack") end
	end
	return score, why
end

function rd.guard_step(hero, inv, units, t, push, tag)
	local room = rd.shared.run_stage
	if rd.guard_hero ~= hero or rd.guard_room ~= room or t < (rd.guard_t or -99) then
		rd.guard_hero, rd.guard_room, rd.guard_t, rd.guard_last = hero, room, -99, {}
	end
	if t - rd.guard_t < 0.065 or __hero_channel_like(hero) or not rd.guard_target(hero, Entity.GetTeamNum(hero)) then return false end
	rd.guard_t = t
	local best, score, reason, chosen, bname, wide = nil, 0
	for name, it in pairs(inv) do
		local spec = fight.ITEMS[name]
		local kind = spec and spec.guard
		if kind and not rd.guard_reserved(kind, t) and not Ability.IsHidden(it)
			and (not Ability.IsActivated or Ability.IsActivated(it) ~= false)
			and has(Ability.GetBehavior(it, true) or 0, B_NO_TARGET) and Ability.IsCastable(it, NPC.GetMana(hero)) then
			if kind == "attack" and not wide then
				rd.shared.static_watch = t + 2
				for key, hit in pairs(rd.shared.static_hits or {}) do
					if hit.at > t or t - hit.at > 0.9 then rd.shared.static_hits[key] = nil end
				end
				wide = fight.enemies(hero, Entity.GetAbsOrigin(hero), 2600)
			end
			local points, why = rd.guard_score(hero, it, spec, t, wide or units)
			if points > score or (points == score and points > 0 and spec.flame) then
				best, score, reason, chosen, bname = it, points, why, spec, name
			end
		end
	end
	if not best or fight.busy(hero) or fight.kk_ship_pending(hero, tag) then return false end
	local attack = chosen.guard == "attack"
	local duration = special(best, {attack and "duration" or "barrier_duration"})
	local row = {item = best, at = t, charges = receipt_charges(best), cd = Ability.GetCooldown(best) or 0,
		duration = duration > 0 and duration or (attack and 7 or 8)}
	if Ability.CastNoTarget(best, false, push, true, tag) == false then return false end
	rd.guard_last[chosen.guard] = row
	mark(best)
	log("reactive", "guard", bname, reason)
	return true
end

function fight.guard_step(hero, t, tag, push)
	if NPC.IsStunned(hero) or NPC.HasState(hero, MUTED) or NPC.HasState(hero, HEXED) or NPC.HasState(hero, INVULNERABLE)
		or NPC.HasState(hero, OUT_OF_GAME) or fight.busy(hero) then return false end
	return rd.guard_step(hero, rd.scan_inv(hero), fight.enemies(hero, Entity.GetAbsOrigin(hero), 1150), t, push == true, tag)
end

function rd.sample(idx, t, hp_frac, ignore_burst)
	local b = rd.hist[idx]
	if not b then
		b = {t = {}, hp = {}, head = 0, count = 0}
		rd.hist[idx] = b
	end
	local head = (b.head % rd.CAP) + 1
	b.head = head
	b.t[head] = t
	b.hp[head] = hp_frac
	if b.count < rd.CAP then b.count = b.count + 1 end
	if ignore_burst then return 0, 99.0 end

	local peak_hp, peak_t = hp_frac, t
	local n = b.count
	for i = 1, n do
		local st = b.t[i]
		local dt = t - st
		if dt >= 0.005 and dt <= rd.WINDOW then
			local shp = b.hp[i]
			if shp > peak_hp + 0.0001 or (shp >= peak_hp - 0.0001 and st < peak_t) then
				peak_hp, peak_t = shp, st
			end
		end
	end
	local burst = peak_hp - hp_frac
	if burst <= 0.001 then return 0, 99.0 end
	local dt_drop = math.max(0.05, t - peak_t)
	local dps = burst / dt_drop
	local ttk = (dps > 0.02) and (hp_frac / dps) or 99.0
	return burst, ttk
end

function rd.scan_inv(hero)
	local inv = {}
	for slot = 0, 5 do
		local it = NPC.GetItemByIndex(hero, slot)
		if it and Entities.Contains(it) then
			local ok_n, name = pcall(Ability.GetName, it)
			if ok_n and type(name) == "string" and name ~= "" and not inv[name] and (not fight.brain_item_enabled or fight.brain_item_enabled(name)) and not (fight.ITEMS[name] and fight.ITEMS[name].dodge) then
				inv[name] = it
			end
		end
	end
	local neut = NPC.GetItemByIndex(hero, 16)
	if neut and Entities.Contains(neut) then
		local ok_n, name = pcall(Ability.GetName, neut)
		if ok_n and type(name) == "string" and name ~= "" and not inv[name] and (not fight.brain_item_enabled or fight.brain_item_enabled(name)) and not (fight.ITEMS[name] and fight.ITEMS[name].dodge) then
			inv[name] = neut
		end
	end
	return inv
end

function rd.get_spells(hero)
	local idx = Entity.GetIndex(hero)
	local tc = os.clock()
	local sc = rd.spell_c
	if sc and sc.idx == idx and tc < sc.until_t then return sc.list end
	local list = {}
	for i = 0, 15 do
		local ab = NPC.GetAbilityByIndex(hero, i)
		if ab and Entities.Contains(ab) and fight.is_ab(ab) then
			local ok_n, name = pcall(Ability.GetName, ab)
			if ok_n and type(name) == "string" and name ~= "" and not name:find("^special_bonus") then
				list[#list + 1] = {ab = ab, name = name:lower()}
			end
		end
	end
	rd.spell_c = {idx = idx, until_t = tc + 0.45, list = list}
	return list
end

