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

function rd.guard_charges(it)
	local ok, n = pcall(Ability.GetCurrentCharges, it)
	return ok and type(n) == "number" and n or 0
end

function rd.guard_reserved(kind, t)
	local prev = rd.guarded and rd.guarded[kind]
	if not prev then return false end
	local dt = t - prev.at
	if dt < 0 or dt >= prev.duration then
		rd.guarded[kind] = nil
		return false
	end
	if not prev.spent and Entities.Contains(prev.item) then
		prev.spent = (Ability.GetCooldown(prev.item) or 0) > prev.cd + 0.05 or rd.guard_charges(prev.item) < prev.charges
	end
	return prev.spent or dt < 0.7
end

function rd.magic_area(h, eta)
	return h.dt == "magic" and not (h.precaution or h.predicted) and eta <= 0.55
		and (h.whip or h.burn or h.bounce or h.ability_name == "dark_carnival_cogliacci_bounce_attack")
end

function rd.guard_need(a, kind, units, t)
	local p = Entity.GetAbsOrigin(a)
	local hp = Entity.GetHealth(a) / math.max(1, Entity.GetMaxHealth(a))
	local hurt = (1 - hp) * 3
	local hull = NPC.GetHullRadius(a) or 24
	if kind ~= "attack" then
		if kind == "magic" and NPC.HasState(a, MAGIC_IMMUNE) then return 0 end
		local ok, H = pcall(__require, "assets.dc_hazard")
		if not ok or type(H) ~= "table" or not H.query or not H.active_list then return 0 end
		local score = 0
		if #H.active_list() > 0 then
			for _, hit in ipairs(H.imminent_hits(a, p.x, p.y, t, hull) or {}) do
				local h = hit.h
				if h.dt == kind and ((hit.damage or 0) >= 100 or h.hp_pct or hp < 0.5 or h.cc) then
					score = 12 + hurt - hit.tti
					break
				end
			end
			if kind == "pure" then
				if H.wheel_impact(p.x, p.y, t, hull, 0, 0, 0.55) then score = math.max(score, 12 + hurt) end
			elseif H.query(p.x, p.y, t, rd.magic_area, 0, hull).count > 0 then
				score = math.max(score, 11 + hurt)
			end
		end
		if kind == "magic" and #H.safe_zones() > 0 then
			local outside = true
			for _, z in ipairs(H.safe_zones()) do
				if not z.x or not z.y or dist(p.x, p.y, z.x, z.y) <= (z.r or 305) then
					outside = false
					break
				end
			end
			if outside then score = math.max(score, 11 + hurt) end
		end
		return score
	end
	local swings, closing, big = 0, 0, false
	local hits = rd.shared and rd.shared.static_hits or {}
	for _, u in ipairs(units) do
		local e = u.npc
		if e and u.visible ~= false and not (u.attack_only or u.prio_destroy or u.decoy) then
			local dx, dy = p.x - u.x, p.y - u.y
			local reach = math.min(1200, u.reach or NPC.GetAttackRange(e) or 0) + (u.hull or 24) + hull + 36
			local d2 = dx * dx + dy * dy
			if d2 <= reach * reach and not NPC.IsStunned(e) and not NPC.HasState(e, rd.DISARMED) then
				local d = math.sqrt(d2)
				local hit = hits[Entity.GetIndex(e)]
				local swing
				if hit and hit.source == e and t >= hit.at and t - hit.at < 0.65 then
					swing = hit.unit == a
				elseif NPC.IsAttacking(e) then
					local fx, fy
					local okr, rot = pcall(Entity.GetRotation, e)
					if okr and rot and rot.GetForward then
						local okf, f = pcall(rot.GetForward, rot)
						if okf and f then fx, fy = f.x, f.y end
					end
					swing = not fx or d < 5 or dx * fx + dy * fy >= 0.76 * d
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
	if (swings > 0 and (big or swings + closing >= 2 or hp < 0.75)) or closing >= 3 then return 7 + hurt + math.min(2, swings) end
	return 0
end

function rd.flame_need(units, hx, hy, radius)
	local count = 0
	for _, u in ipairs(units) do
		if u.visible ~= false and not (u.attack_only or u.prio_destroy or u.decoy or u.immune)
			and dist(hx, hy, u.x, u.y) <= radius and not fight.transforming(u.npc, u.name, u.hp) then
			count = count + 1
			if u.big and fight.boss_available(u) then return 5 end
		end
	end
	return count >= 3 and 4 or 0
end

function rd.guard_step(hero, inv, units, t, push, tag)
	if t - (rd.guard_t or -99) < 0.065 and t >= (rd.guard_t or -99) or __hero_channel_like(hero) then return false end
	if t < (rd.guard_t or -99) then rd.guarded = nil end
	rd.guard_t = t
	local team = Entity.GetTeamNum(hero)
	local hx, hy = origin(hero)
	local best, best_score, best_kind, best_name, wide = nil, 0, nil, nil, nil
	for name, it in pairs(inv) do
		local spec = fight.ITEMS[name]
		local kind = spec and spec.guard
		if kind and not rd.guard_reserved(kind, t) and not Ability.IsHidden(it)
			and (not Ability.IsActivated or Ability.IsActivated(it) ~= false)
			and has(Ability.GetBehavior(it, true) or 0, B_NO_TARGET) and Ability.IsCastable(it, NPC.GetMana(hero)) then
			if kind == "attack" and not wide then
				if rd.shared then rd.shared.static_watch = t + 2 end
				wide = fight.enemies(hero, Entity.GetAbsOrigin(hero), 2600)
			end
			local radius = special(it, {kind == "attack" and "bonus_aoe_radius" or "barrier_radius"})
			if radius <= 0 then radius = 1200 end
			local score = 0
			for _, a in ipairs(fight.heroes()) do
				if a == hero or (Entity.IsAlive(a) and not Entity.IsDormant(a) and Entity.GetTeamNum(a) == team
					and not NPC.IsIllusion(a) and not NPC.HasState(a, INVULNERABLE) and not NPC.HasState(a, OUT_OF_GAME)
					and not NPC.HasModifier(a, "modifier_dark_carnival_mystery_box_in_box")) then
					local ax, ay = origin(a)
					if dist(hx, hy, ax, ay) <= radius and not rd.guard_covered(a, it, kind) then
						score = math.max(score, rd.guard_need(a, kind, wide or units, t))
					end
				end
			end
			if spec.flame and not rd.guard_covered(hero, it, kind) then score = math.max(score, rd.flame_need(wide, hx, hy, radius)) end
			if score > best_score or (score == best_score and score > 0 and spec.flame) then
				best, best_score, best_kind, best_name = it, score, kind, name
			end
		end
	end
	if not best or fight.busy(hero) or fight.kk_ship_pending(hero, tag) then return false end
	local attack = best_kind == "attack"
	local duration = special(best, {attack and "duration" or "barrier_duration"})
	local row = {item = best, at = t, charges = rd.guard_charges(best), cd = Ability.GetCooldown(best) or 0,
		duration = duration > 0 and duration or (attack and 7 or 8)}
	if Ability.CastNoTarget(best, false, push, true, tag) == false then return false end
	rd.guarded = rd.guarded or {}
	rd.guarded[best_kind] = row
	mark(best)
	log("reactive", "guard", best_name, best_kind)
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

